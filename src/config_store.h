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

#ifndef ML_CONFIG_STORE_H
#define ML_CONFIG_STORE_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions and Types
 ****************************************************************************/

/* Two flash slots are used alternately. See docs/config-flash-design.md. */
#define ML_CONFIG_SLOT_SIZE 4096
#define ML_CONFIG_SLOTS 2

#define ML_CONFIG_MIMICNAME_MAX 29
#define ML_CONFIG_MIMICNAME_DEFAULT "MimicZ-Pico"

struct ml_config {
  char usbid[2];
  char mimic_pad[2];
  char mimic_name[ML_CONFIG_MIMICNAME_MAX + 1];
};

/* Flash access, replaceable for host tests */
struct ml_config_flash_ops {
  /* Returns a pointer to the readable contents of the slot */
  const uint8_t *(*slot)(int index);
  /* Erases the slot and programs size bytes (a multiple of 256). Returns 0 on success. */
  int (*write)(int index, const uint8_t *data, size_t size);
};

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/* Builds the image of a slot (header and body) into slot[ML_CONFIG_SLOT_SIZE].
 * Returns the number of bytes to write, or 0 if it does not fit.
 */
size_t ml_config_encode(const struct ml_config *cfg, uint32_t sequence,
                        uint8_t *slot);

/* Validates a slot and applies its items over *cfg. Items that are unknown
 * are skipped. Returns false (and leaves *cfg unchanged) for a bad magic,
 * CRC or item. The sequence number is stored in *sequence.
 */
bool ml_config_decode(const uint8_t *slot, struct ml_config *cfg,
                      uint32_t *sequence);

/* Reads the newest valid slot over *cfg. Returns the slot index, or -1 if
 * there is no valid configuration (*cfg is unchanged).
 */
int ml_config_load(const struct ml_config_flash_ops *ops, struct ml_config *cfg,
                   uint32_t *sequence);

/* Saves cfg to the slot that is not in use (active, or -1 if none) with the
 * next sequence number and verifies it. Returns the new active slot, or -1
 * on failure.
 */
int ml_config_save(const struct ml_config_flash_ops *ops,
                   const struct ml_config *cfg, int active, uint32_t sequence);

/* Returns the text length, or 0 if it does not fit. */
size_t ml_config_to_text(const struct ml_config *cfg, const char *version,
                         char *buf, size_t size);

/* Parses settings over base. On failure, out is unchanged. */
bool ml_config_from_text(const char *text, size_t length,
                         const struct ml_config *base, struct ml_config *out,
                         const char **error);

bool ml_config_mimic_pad_enabled(const struct ml_config *cfg);

/* BLE device name to advertise; the default name if none is set. */
const char *ml_config_mimic_name(const struct ml_config *cfg);

#endif
