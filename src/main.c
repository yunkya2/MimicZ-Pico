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

#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tusb.h"

#include "config_file.h"
#include "mimic_bridge.h"
#include "mimic_z_pico_version.h"
#include "storage.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static void usb_task(void *unused)
{
  (void)unused;

  const bool mimic_ready = ml_mimic_init();
  if (!mimic_ready) {
    puts("MimicZ-Pico BLE initialization failed");
  }
  ml_storage_init();
  if (!tusb_init(0, NULL)) {
    panic("USB initialization failed");
  }

  while (1) {
    tud_task_ext(0, false);
    if (mimic_ready) {
      ml_mimic_poll();
    }
    ml_storage_poll();
    vTaskDelay(1);
  }
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int main(void)
{
  stdio_init_all();
  printf("MimicZ-Pico %s (%s)\n", GIT_REPO_VERSION, MIMIC_Z_PICO_BOARD);
  ml_config_init();

  if (xTaskCreate(usb_task, "usb", 4096, NULL, 1, NULL) != pdPASS) {
    panic("USB task allocation failed");
  }
  vTaskStartScheduler();
  return 0;
}
