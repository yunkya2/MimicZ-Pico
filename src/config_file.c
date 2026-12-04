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

#include <stdio.h>
#include <string.h>

#include "hardware/flash.h"
#include "hardware/watchdog.h"
#include "pico/flash.h"
#include "pico/async_context.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"

#include "config_file.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* The settings use the last two sectors of the flash */
#define CONFIG_FLASH_OFFSET(i) \
  (PICO_FLASH_SIZE_BYTES - (ML_CONFIG_SLOTS - (i)) * ML_CONFIG_SLOT_SIZE)

#define FLASH_LOCK_TIMEOUT_MS 1000
#define REBOOT_DELAY_MS 300

struct write_param {
  uint32_t offset;
  const uint8_t *data;
  size_t size;
};

/****************************************************************************
 * Private Data
 ****************************************************************************/

static struct ml_config g_config;
static int g_active = -1;
static uint32_t g_sequence;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static const uint8_t *flash_slot(int index)
{
  return (const uint8_t *)(XIP_BASE + CONFIG_FLASH_OFFSET(index));
}

static void do_write(void *arg)
{
  struct write_param *p = arg;

  flash_range_erase(p->offset, ML_CONFIG_SLOT_SIZE);
  flash_range_program(p->offset, p->data, p->size);
}

static int flash_write_slot(int index, const uint8_t *data, size_t size)
{
  struct write_param p = { CONFIG_FLASH_OFFSET(index), data, size };

  return flash_safe_execute(do_write, &p, FLASH_LOCK_TIMEOUT_MS) == PICO_OK ? 0 : -1;
}

static const struct ml_config_flash_ops g_flash_ops = {
  flash_slot,
  flash_write_slot,
};

static void set_defaults(struct ml_config *cfg)
{
  memset(cfg, 0, sizeof(*cfg));
  strcpy(cfg->usbid, "0");
  strcpy(cfg->mimic_pad, "0");
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void ml_config_init(void)
{
  set_defaults(&g_config);

  g_active = ml_config_load(&g_flash_ops, &g_config, &g_sequence);
  if (g_active >= 0) {
    puts("Settings loaded from flash");
  } else {
    puts("No settings in flash: using defaults");
  }
}

const struct ml_config *ml_config_get(void)
{
  return &g_config;
}

int ml_config_flash_save(const struct ml_config *cfg)
{
  uint32_t next = (g_active < 0) ? 1 : g_sequence + 1;
  async_context_t *context = cyw43_arch_async_context();

  /* BTstack can write pairing records from the CYW43 task. */
  if (context) {
    async_context_acquire_lock_blocking(context);
  }
  int slot = ml_config_save(&g_flash_ops, cfg, g_active, g_sequence);
  if (context) {
    async_context_release_lock(context);
  }

  if (slot < 0) {
    return -1;
  }

  g_active = slot;
  g_sequence = next;
  return 0;
}

void ml_config_reboot(void)
{
  watchdog_reboot(0, 0, REBOOT_DELAY_MS);
}
