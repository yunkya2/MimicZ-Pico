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

#include <assert.h>
#include <string.h>

#include "config_store.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint8_t g_slots[ML_CONFIG_SLOTS][ML_CONFIG_SLOT_SIZE];

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static const uint8_t *read_slot(int index)
{
  return g_slots[index];
}

static int write_slot(int index, const uint8_t *data, size_t size)
{
  memset(g_slots[index], 0xff, ML_CONFIG_SLOT_SIZE);
  memcpy(g_slots[index], data, size);
  return 0;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  const char input[] = "\xef\xbb\xbf[MimicZ-Pico Configuration]\r\n"
                       "MIMICNAME: Desk\r\nMIMICPAD=1\nUSBID: 1\n";
  const struct ml_config base = { .usbid = "0", .mimic_pad = "0" };
  const struct ml_config_flash_ops flash = { read_slot, write_slot };
  struct ml_config cfg;
  struct ml_config loaded = base;
  const char *error;
  char text[512];
  uint32_t sequence;

  size_t length = ml_config_to_text(&base, "v1.2.3", text, sizeof(text) - 1);
  assert(length > 0);
  text[length] = '\0';
  assert(strstr(text, "# このファイルを編集して保存すると、設定を反映して再起動します\r\n"));
  assert(strstr(text, "# バージョン: v1.2.3\r\n"));
  assert(strstr(text, "MIMICNAME: MimicZ-Pico\r\n"));
  assert(ml_config_from_text(text, length, &base, &loaded, &error));
  assert(!memcmp(&loaded, &base, sizeof(base)));

  assert(ml_config_from_text(input, sizeof(input) - 1, &base, &cfg, &error));
  assert(!strcmp(ml_config_mimic_name(&cfg), "Desk"));
  assert(ml_config_mimic_pad_enabled(&cfg));
  assert(!strcmp(cfg.usbid, "1"));
  length = ml_config_to_text(&cfg, "v1.2.3", text, sizeof(text));
  assert(length > 0);
  assert(ml_config_from_text(text, length, &base, &loaded, &error));
  assert(!memcmp(&loaded, &cfg, sizeof(cfg)));

  const char invalid[] = "MIMICNAME: Changed\nUSBID: 2\n";
  assert(!ml_config_from_text(invalid, sizeof(invalid) - 1, &cfg, &loaded, &error));
  assert(!memcmp(&loaded, &cfg, sizeof(cfg)));

  assert(ml_config_save(&flash, &base, -1, 0) == 0);
  assert(!memcmp(g_slots[0], "MimicZPicoConfig", 16));
  assert(g_slots[0][28] == 1);
  assert(g_slots[0][31] == 2);
  assert(g_slots[0][34] == 3);
  assert(ml_config_save(&flash, &cfg, 0, 1) == 1);
  assert(ml_config_load(&flash, &loaded, &sequence) == 1);
  assert(sequence == 2 && !memcmp(&loaded, &cfg, sizeof(cfg)));
  g_slots[1][28] ^= 1;
  assert(ml_config_load(&flash, &loaded, &sequence) == 0);
  assert(sequence == 1 && !memcmp(&loaded, &base, sizeof(base)));
  assert(!strcmp(ml_config_mimic_name(&loaded), "MimicZ-Pico"));

  return 0;
}
