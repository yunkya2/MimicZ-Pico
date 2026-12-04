/*
 * Copyright (c) 2026 Yuichi Nakamura (@yunkya2)
 *
 * The MIT License (MIT)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "pico/time.h"

#include "config_file.h"
#include "mimic_z_pico_version.h"
#include "storage.h"
#include "volume.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define CONFIG_IDLE_MS 2000

/****************************************************************************
 * Private Data
 ****************************************************************************/

static char g_text[ML_CONFIG_TXT_MAX];
static bool g_dirty;
static absolute_time_t g_apply_at;

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void ml_storage_init(void)
{
  const struct ml_config *cfg = ml_config_get();
  size_t length = ml_config_to_text(cfg, GIT_REPO_VERSION, g_text, ML_SECTOR_SIZE);

  ml_volume_init(g_text, length);
}

void ml_storage_mark_dirty(void)
{
  g_dirty = true;
  g_apply_at = make_timeout_time_ms(CONFIG_IDLE_MS);
}

void ml_storage_poll(void)
{
  if (!g_dirty || !time_reached(g_apply_at)) {
    return;
  }

  g_dirty = false;
  size_t length = ml_volume_read_config(g_text);
  if (!length) {
    return;
  }

  const struct ml_config *current = ml_config_get();
  struct ml_config next;
  const char *error;

  if (!ml_config_from_text(g_text, length, current, &next, &error)) {
    printf("config.txt ignored: %s\n", error);
    return;
  }
  if (memcmp(&next, current, sizeof(next)) == 0) {
    return;
  }
  if (ml_config_flash_save(&next) != 0) {
    puts("config.txt not saved: flash write failed");
    return;
  }

  puts("config.txt saved; restarting");
  ml_config_reboot();
}
