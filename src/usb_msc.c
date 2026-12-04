/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2019 Ha Thach (tinyusb.org)
 * Copyright (c) 2026 Yuichi Nakamura (@yunkya2)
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
 *
 */

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <string.h>

#include "tusb.h"

#include "storage.h"
#include "volume.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

static bool g_ejected;

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static bool valid_io(uint8_t lun, uint32_t lba, uint32_t offset, uint32_t size)
{
  if (!tud_msc_test_unit_ready_cb(lun)) {
    return false;
  }
  if (lba >= ML_SECTORS || offset >= ML_SECTOR_SIZE ||
      size > ML_SECTOR_SIZE - offset) {
    tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x21, 0);
    return false;
  }
  return true;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void tud_mount_cb(void)
{
  g_ejected = false;
}

void tud_msc_inquiry_cb(uint8_t lun, uint8_t vendor[8], uint8_t product[16],
                        uint8_t revision[4])
{
  (void)lun;
  memcpy(vendor, "MimicZ  ", 8);
  memcpy(product, "MimicZ-Pico     ", 16);
  memcpy(revision, "1.0 ", 4);
}

bool tud_msc_test_unit_ready_cb(uint8_t lun)
{
  if (lun == 0 && !g_ejected) {
    return true;
  }
  tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3a, 0);
  return false;
}

void tud_msc_capacity_cb(uint8_t lun, uint32_t *count, uint16_t *size)
{
  (void)lun;
  *count = ML_SECTORS;
  *size = ML_SECTOR_SIZE;
}

bool tud_msc_start_stop_cb(uint8_t lun, uint8_t power, bool start, bool eject)
{
  (void)lun;
  (void)power;
  if (eject) {
    g_ejected = !start;
  }
  return true;
}

int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset,
                          void *buffer, uint32_t size)
{
  if (!valid_io(lun, lba, offset, size)) {
    return -1;
  }
  memcpy(buffer, ml_volume_sector(lba) + offset, size);
  return (int32_t)size;
}

int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset,
                           uint8_t *buffer, uint32_t size)
{
  if (!valid_io(lun, lba, offset, size)) {
    return -1;
  }
  memcpy(ml_volume_sector(lba) + offset, buffer, size);
  ml_storage_mark_dirty();
  return (int32_t)size;
}

int32_t tud_msc_scsi_cb(uint8_t lun, const uint8_t cmd[16], void *buffer,
                        uint16_t size)
{
  (void)buffer;
  (void)size;
  if (cmd[0] == SCSI_CMD_PREVENT_ALLOW_MEDIUM_REMOVAL || cmd[0] == 0x35) {
    return 0;
  }
  tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0);
  return -1;
}
