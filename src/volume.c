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

#include <string.h>

#include "volume.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

#define FAT_START 1u
#define FAT_COPIES 2u
#define ROOT_START (FAT_START + FAT_COPIES)
#define ROOT_SECTORS 4u
#define DATA_START (ROOT_START + ROOT_SECTORS)
#define CLUSTER_COUNT (ML_SECTORS - DATA_START)
#define FAT_EOC 0xfffu

/****************************************************************************
 * Private Data
 ****************************************************************************/

static uint8_t g_disk[ML_SECTORS][ML_SECTOR_SIZE];
static const char g_config_name[] = "CONFIG  TXT";

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void le16(uint8_t *p, uint16_t value)
{
  p[0] = value;
  p[1] = value >> 8;
}

static uint16_t get16(const uint8_t *p)
{
  return p[0] | ((uint16_t)p[1] << 8);
}

static void fat_init(void)
{
  for (unsigned i = 0; i < FAT_COPIES; i++) {
    uint8_t *fat = g_disk[FAT_START + i];

    fat[0] = 0xf8;
    fat[1] = 0xff;
    fat[2] = 0xff;
    fat[3] = 0xff;
    fat[4] = 0x0f;
  }
}

static const uint8_t *config_entry(void)
{
  for (unsigned sector = ROOT_START; sector < DATA_START; sector++) {
    for (unsigned offset = 0; offset < ML_SECTOR_SIZE; offset += 32) {
      const uint8_t *entry = g_disk[sector] + offset;

      if (entry[0] == 0) {
        return NULL;
      }
      if (!(entry[11] & 0x18) && !memcmp(entry, g_config_name, 11)) {
        return entry;
      }
    }
  }

  return NULL;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void ml_volume_init(const char *text, size_t length)
{
  uint8_t *boot = g_disk[0];
  uint8_t *root = g_disk[ROOT_START];
  uint8_t *entry = root + 32;

  memset(g_disk, 0, sizeof(g_disk));
  memcpy(boot, "\xeb\x3c\x90MSDOS5.0", 11);
  le16(boot + 11, ML_SECTOR_SIZE);
  boot[13] = 1;
  le16(boot + 14, FAT_START);
  boot[16] = FAT_COPIES;
  le16(boot + 17, ROOT_SECTORS * ML_SECTOR_SIZE / 32);
  le16(boot + 19, ML_SECTORS);
  boot[21] = 0xf8;
  le16(boot + 22, 1);
  le16(boot + 24, 1);
  le16(boot + 26, 1);
  boot[36] = 0x80;
  boot[38] = 0x29;
  le16(boot + 39, 0x5a4d);
  memcpy(boot + 43, "MIMICZ     FAT12   ", 19);
  le16(boot + 510, 0xaa55);
  fat_init();

  memcpy(root, "MIMICZ     ", 11);
  root[11] = 0x08;
  memcpy(entry, g_config_name, 11);
  entry[11] = 0x20;
  entry[12] = 0x18;
  le16(entry + 26, 2);
  le16(entry + 28, length);
  memcpy(g_disk[DATA_START], text, length);
}

uint8_t *ml_volume_sector(uint32_t lba)
{
  return lba < ML_SECTORS ? g_disk[lba] : NULL;
}

size_t ml_volume_read_config(char text[ML_CONFIG_TXT_MAX])
{
  const uint8_t *entry = config_entry();
  const uint8_t *fat = g_disk[FAT_START];

  if (!entry || get16(entry + 30)) {
    return 0;
  }

  size_t length = get16(entry + 28);
  unsigned cluster = get16(entry + 26);
  size_t copied = 0;

  if (length > ML_CONFIG_TXT_MAX) {
    return 0;
  }

  while (copied < length) {
    if (cluster < 2 || cluster >= CLUSTER_COUNT + 2) {
      return 0;
    }

    size_t amount = length - copied;
    if (amount > ML_SECTOR_SIZE) {
      amount = ML_SECTOR_SIZE;
    }
    memcpy(text + copied, g_disk[DATA_START + cluster - 2], amount);
    copied += amount;

    unsigned next = get16(fat + cluster + cluster / 2);
    cluster = cluster & 1 ? next >> 4 : next & FAT_EOC;
  }

  return cluster >= 0xff8 ? length : 0;
}
