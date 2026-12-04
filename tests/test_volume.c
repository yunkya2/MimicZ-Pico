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

#include "volume.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  const char initial[] = "USBID: 0";
  char text[ML_CONFIG_TXT_MAX];

  ml_volume_init(initial, sizeof(initial) - 1);
  assert(!memcmp(ml_volume_sector(0) + 43, "MIMICZ     ", 11));
  assert(!memcmp(ml_volume_sector(3), "MIMICZ     ", 11));
  assert(ml_volume_read_config(text) == sizeof(initial) - 1);
  assert(!memcmp(text, initial, sizeof(initial) - 1));
  assert(!ml_volume_sector(ML_SECTORS));

  /* Simulate a save through a temporary file renamed over config.txt. */
  uint8_t *old_entry = ml_volume_sector(3) + 32;
  uint8_t *new_entry = ml_volume_sector(3) + 64;
  memcpy(new_entry, old_entry, 32);
  old_entry[0] = 0xe5;
  new_entry[26] = 5;
  new_entry[28] = 1;
  new_entry[29] = 2;

  /* The replacement spans nonconsecutive clusters 5 and 8. */
  uint8_t *fat = ml_volume_sector(1);
  fat[7] = 0x80;
  fat[8] = 0;
  fat[12] = 0xff;
  fat[13] = 0x0f;
  memset(ml_volume_sector(10), 'a', ML_SECTOR_SIZE);
  ml_volume_sector(13)[0] = 'b';

  assert(ml_volume_read_config(text) == ML_SECTOR_SIZE + 1);
  assert(text[0] == 'a' && text[ML_SECTOR_SIZE - 1] == 'a');
  assert(text[ML_SECTOR_SIZE] == 'b');

  fat[12] = 5;
  fat[13] = 0;
  assert(ml_volume_read_config(text) == 0);

  return 0;
}
