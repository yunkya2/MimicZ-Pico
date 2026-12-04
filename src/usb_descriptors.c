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

#include <stdio.h>
#include <string.h>
#include "tusb.h"
#include "pico/unique_id.h"

#include "config_file.h"
#include "mimic_bridge.h"
#define MIMIC_Z_PICO_USB_VID 0xcafe
#define MIMIC_Z_PICO_USB_PID 0x4025
#define X68000Z_KEYBOARD_USB_VID 0x33dd
#define X68000Z_KEYBOARD_USB_PID 0x0011

enum {
  ITF_NUM_MSC,
  ITF_NUM_HID_KEYBOARD,
  ITF_NUM_HID_ZKBD,
  ITF_NUM_HID_MOUSE,
  ITF_NUM_HID_GAMEPAD,
  ITF_NUM_TOTAL,
};

#define CONFIG_DESC_LEN(hid_count) \
  (TUD_CONFIG_DESC_LEN + TUD_MSC_DESC_LEN + (hid_count) * TUD_HID_DESC_LEN)

#define STORAGE_DESCRIPTOR   TUD_MSC_DESCRIPTOR(ITF_NUM_MSC, 4, 0x01, EPNUM_MSC_IN, 64)

#define MIMIC_DESCRIPTORS \
  TUD_HID_DESCRIPTOR(ITF_NUM_HID_KEYBOARD, 5, HID_ITF_PROTOCOL_KEYBOARD, \
                     sizeof(hid_keyboard_report_descriptor), EPNUM_HID_KEYBOARD_IN, 8, 1), \
  TUD_HID_DESCRIPTOR(ITF_NUM_HID_ZKBD, 6, HID_ITF_PROTOCOL_NONE, \
                     sizeof(hid_zkbd_extended_descriptor), EPNUM_HID_ZKBD_IN, 16, 1), \
  TUD_HID_DESCRIPTOR(ITF_NUM_HID_MOUSE, 7, HID_ITF_PROTOCOL_MOUSE, \
                     sizeof(hid_mouse_report_descriptor), EPNUM_HID_MOUSE_IN, 16, 2)

#define EPNUM_HID_KEYBOARD_IN 0x81
#define EPNUM_HID_ZKBD_IN     0x82
#define EPNUM_MSC_IN          0x85
#define EPNUM_HID_MOUSE_IN    0x86
#define EPNUM_HID_GAMEPAD_IN  0x87

enum {
  REPORT_ID_MOUSE = 2,
};

static const uint8_t hid_keyboard_report_descriptor[] =
    {TUD_HID_REPORT_DESC_KEYBOARD()};
/* Match the X68000Z extended report descriptor length with balanced Push/Pop items. */
static const uint8_t hid_zkbd_extended_descriptor[] = {
  0x06, 0x00, 0xff, 0x09, 0x01, 0xa1, 0x01, 0x85, ML_ZKBD_LED_REPORT_ID,
  0x15, 0x00, 0x26, 0xff, 0x00, 0x09, 0x00, 0x75, 0x08, 0x95, 0x40, 0xb1, 0x02,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xa4, 0xb4, 0xa4, 0xb4, 0xa4, 0xb4,
  0xc0,
};

_Static_assert(sizeof(hid_zkbd_extended_descriptor) == 125, "X68000Z extended report descriptor size");

static const uint8_t hid_mouse_report_descriptor[] =
    {TUD_HID_REPORT_DESC_MOUSE(HID_REPORT_ID(REPORT_ID_MOUSE))};

/* JOYCARD: two button bytes, followed by unsigned X and Y axes. */
static const uint8_t hid_gamepad_report_descriptor[] = {
  0x05, 0x01, 0x09, 0x04, 0xa1, 0x01, 0x15, 0x00,
  0x25, 0x01, 0x35, 0x00, 0x45, 0x01, 0x75, 0x01,
  0x95, 0x0c, 0x05, 0x09, 0x19, 0x01, 0x29, 0x0c,
  0x81, 0x02, 0x95, 0x04, 0x81, 0x01, 0x05, 0x01,
  0x26, 0xff, 0x00, 0x46, 0xff, 0x00, 0x09, 0x30,
  0x09, 0x31, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
  0xc0,
};

static const tusb_desc_device_t device_descriptor = {
  .bLength = sizeof(tusb_desc_device_t),
  .bDescriptorType = TUSB_DESC_DEVICE,
  .bcdUSB = 0x0200,
  .bDeviceClass = 0,
  .bDeviceSubClass = 0,
  .bDeviceProtocol = 0,
  .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
  .idVendor = MIMIC_Z_PICO_USB_VID,
  .idProduct = MIMIC_Z_PICO_USB_PID,
  .bcdDevice = 0x0400,
  .iManufacturer = 1,
  .iProduct = 2,
  .iSerialNumber = 3,
  .bNumConfigurations = 1
};

static const uint8_t configuration_descriptor[] = {
  TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_DESC_LEN(4), 0, 100),
  STORAGE_DESCRIPTOR,
  MIMIC_DESCRIPTORS,
  TUD_HID_DESCRIPTOR(ITF_NUM_HID_GAMEPAD, 8, HID_ITF_PROTOCOL_NONE,
                     sizeof(hid_gamepad_report_descriptor), EPNUM_HID_GAMEPAD_IN, 64, 1),
};

static const uint8_t no_pad_configuration_descriptor[] = {
  TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL - 1, 0, CONFIG_DESC_LEN(3), 0, 100),
  STORAGE_DESCRIPTOR,
  MIMIC_DESCRIPTORS,
};

bool ml_usb_x68000z_keyboard(void) {
  /* This setting is loaded before USB starts and only changes on reboot. */
  const struct ml_config *cfg = ml_config_get();
  return cfg->usbid[0] == '1';
}

uint8_t const *tud_descriptor_device_cb(void) {
  static tusb_desc_device_t active_descriptor;
  const struct ml_config *cfg = ml_config_get();

  active_descriptor = device_descriptor;
  if (ml_usb_x68000z_keyboard()) {
    active_descriptor.idVendor = X68000Z_KEYBOARD_USB_VID;
    active_descriptor.idProduct = X68000Z_KEYBOARD_USB_PID;
  }
  if (!ml_config_mimic_pad_enabled(cfg)) {
    active_descriptor.bcdDevice = 0x0401;
  }

  return (uint8_t const *)&active_descriptor;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index) {
  (void)index;
  const struct ml_config *cfg = ml_config_get();
  const uint8_t *descriptor = configuration_descriptor;

  if (!ml_config_mimic_pad_enabled(cfg)) {
    descriptor = no_pad_configuration_descriptor;
  }
#if ML_BLE_TRACE
  printf("USB configuration descriptor: interfaces=%u bytes=%u\n",
         (unsigned)descriptor[4], (unsigned)(descriptor[2] | descriptor[3] << 8));
#endif
  return descriptor;
}

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance) {
#if ML_BLE_TRACE
  printf("USB HID report descriptor: instance=%u\n", (unsigned)instance);
#endif
  if (instance == ML_HID_KEYBOARD) {
    return hid_keyboard_report_descriptor;
  }
  if (instance == ML_HID_ZKBD_FEATURE) {
    return hid_zkbd_extended_descriptor;
  }
  if (instance == ML_HID_MOUSE) {
    return hid_mouse_report_descriptor;
  }
  if (instance == ML_HID_GAMEPAD) {
    return hid_gamepad_report_descriptor;
  }
  return NULL;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t language_id) {
  (void)language_id;
  static uint16_t descriptor[33];
  static const char *strings[] = {NULL, "MimicZ-Pico", "MimicZ-Pico", NULL,
                                  "Configuration storage",
                                  "HID Keyboard interface", "HID ZKBD interface",
                                  "HID Mouse interface", "HID Gamepad interface"};
  if (index == 0) {
    descriptor[0] = (TUSB_DESC_STRING << 8) | 4;
    descriptor[1] = 0x0409;
    return descriptor;
  }
  if (index >= sizeof(strings) / sizeof(strings[0])) {
    return NULL;
  }
  char serial[PICO_UNIQUE_BOARD_ID_SIZE_BYTES * 2 + 1];
  if (index == 3) {
    pico_get_unique_board_id_string(serial, sizeof(serial));
  }
  const char *source = index == 3 ? serial : strings[index];
  size_t length = strlen(source);
  if (length > 32) {
    length = 32;
  }
  descriptor[0] = (TUSB_DESC_STRING << 8) | (uint16_t)(2 + length * 2);
  for (size_t i = 0; i < length; ++i) {
    descriptor[i + 1] = (uint8_t)source[i];
  }
  return descriptor;
}
