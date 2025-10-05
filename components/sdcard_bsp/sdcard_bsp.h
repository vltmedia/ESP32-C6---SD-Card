#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/spi_common.h"

// ---- Pin/host defaults (you can override these before including this header) ----
#ifndef SDSPI_MOSI_PIN
#define SDSPI_MOSI_PIN   ((gpio_num_t)4)
#endif
#ifndef SDSPI_MISO_PIN
#define SDSPI_MISO_PIN   ((gpio_num_t)5)
#endif
#ifndef SDSPI_CLK_PIN
#define SDSPI_CLK_PIN    ((gpio_num_t)11)
#endif
#ifndef SDSPI_CS_PIN
#define SDSPI_CS_PIN     ((gpio_num_t)15)
#endif
#ifndef SD_SPI
#define SD_SPI           SPI2_HOST
#endif
// -------------------------------------------------------------------------------

#ifndef SDCARD_MOUNT_POINT
#define SDCARD_MOUNT_POINT "/sdcard"
#endif

/**
 * Initialize SPI bus, mount FAT on the SD card at SDCARD_MOUNT_POINT,
 * and print basic card info to the log.
 */
esp_err_t sdcard_mount(void);

/**
 * Unmount /sdcard and free SPI bus.
 */
void sdcard_unmount(void);

/**
 * List a directory (non-recursive or recursive). Path may be absolute ("/sdcard/...")
 * or relative to SDCARD_MOUNT_POINT (e.g. "mydir").
 */
esp_err_t sdcard_list_dir(const char *path, bool recursive);

/**
 * Read an entire file into a malloc'd buffer.
 * Caller must free(*out_data) on success.
 */
esp_err_t sdcard_read_file(const char *path, void **out_data, size_t *out_len);

/**
 * Write raw bytes to a file (append = true to append, false to overwrite).
 * Creates the file if it doesn't exist.
 */
esp_err_t sdcard_write_bytes(const char *path, const void *data, size_t len, bool append);

/**
 * Convenience: write a C string (zero-terminator is NOT written unless included in len).
 */
static inline esp_err_t sdcard_write_text(const char *path, const char *text, bool append) {
    const char *p = (text ? text : "");
    size_t n = 0;
    while (p[n] != '\0') ++n;
    return sdcard_write_bytes(path, p, n, append);
}

#ifdef __cplusplus
}
#endif
