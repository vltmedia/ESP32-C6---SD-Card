#include "sdcard_bsp.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

// Handle ESP-IDF header path differences
#if __has_include("driver/sdspi_host.h")
  #include "driver/sdspi_host.h"
#else
  #include "sdmmc/sdspi_host.h"
#endif


static const char *TAG = "sdcard";

static sdmmc_card_t *s_card = NULL;
static bool s_bus_inited = false;

static bool is_abs_path(const char *p) {
    return p && p[0] == '/';
}

static void build_full_path(char *dst, size_t dst_sz, const char *in) {
    if (!in || !*in) {
        snprintf(dst, dst_sz, "%s", SDCARD_MOUNT_POINT);
    } else if (is_abs_path(in)) {
        snprintf(dst, dst_sz, "%s", in);
    } else {
        snprintf(dst, dst_sz, "%s/%s", SDCARD_MOUNT_POINT, in);
    }
}

esp_err_t sdcard_mount(void)
{
    if (s_card) {
        ESP_LOGI(TAG, "Already mounted at %s", SDCARD_MOUNT_POINT);
        return ESP_OK;
    }

    // Configure SPI bus
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = SDSPI_MOSI_PIN,
        .miso_io_num = SDSPI_MISO_PIN,
        .sclk_io_num = SDSPI_CLK_PIN,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,                                 
        .max_transfer_sz = 4000, // tune if you like
        .flags = 0,
        .intr_flags = 0
    };

            esp_err_t err = spi_bus_initialize((spi_host_device_t)SD_SPI, &bus_cfg, SPI_DMA_CH_AUTO);
                                                                                                                                                                                 
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "spi_bus_initialize failed: %s", esp_err_to_name(err));
        return err;
    }
    s_bus_inited = true;

    // SDSPI host + device configuration
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = (int)SD_SPI;               // bind host to our SPI instance
    // You can tune bus speed; default is fine for most modules.
    // host.max_freq_khz = SDMMC_FREQ_DEFAULT;

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = SDSPI_CS_PIN;
    slot_config.host_id = (spi_host_device_t)SD_SPI;

    // VFS mount configuration
    esp_vfs_fat_sdmmc_mount_config_t mount_cfg = {
        .format_if_mount_failed = false,
        .max_files = 8,
        .allocation_unit_size = 16 * 1024,
#if ESP_IDF_VERSION_MAJOR >= 5
        .disk_status_check_enable = true,
#endif
    };

    ESP_LOGI(TAG, "Mounting SD card at %s ...", SDCARD_MOUNT_POINT);
    err = esp_vfs_fat_sdspi_mount(SDCARD_MOUNT_POINT, &host, &slot_config, &mount_cfg, &s_card);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_vfs_fat_sdspi_mount failed: %s", esp_err_to_name(err));
        // Clean up bus if mount failed
        if (s_bus_inited) {
            spi_bus_free((spi_host_device_t)SD_SPI);
            s_bus_inited = false;
        }
        return err;
    }

    // Print card info
    sdmmc_card_print_info(stdout, s_card);
    ESP_LOGI(TAG, "SD mounted.");
    return ESP_OK;
}

void sdcard_unmount(void)
{
    if (s_card) {
        ESP_LOGI(TAG, "Unmounting %s ...", SDCARD_MOUNT_POINT);
        esp_vfs_fat_sdcard_unmount(SDCARD_MOUNT_POINT, s_card);
        s_card = NULL;
    }

    if (s_bus_inited) {
        spi_bus_free((spi_host_device_t)SD_SPI);
        s_bus_inited = false;
    }
}

static esp_err_t list_dir_internal(const char *full_path, bool recursive, int depth)
{
    DIR *dir = opendir(full_path);
    if (!dir) {
        ESP_LOGE(TAG, "opendir('%s') failed: errno=%d", full_path, errno);
        return ESP_FAIL;
    }

    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;

        char path[512];
        snprintf(path, sizeof(path), "%s/%s", full_path, ent->d_name);

        struct stat st;
        if (stat(path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                ESP_LOGI(TAG, "%*s[DIR]  %s", depth * 2, "", ent->d_name);
                if (recursive) {
                    list_dir_internal(path, true, depth + 1);
                }
            } else {
                ESP_LOGI(TAG, "%*s[FILE] %s (%ld bytes)", depth * 2, "", ent->d_name, (long)st.st_size);
            }
        } else {
            ESP_LOGW(TAG, "%*s[?]    %s (stat failed, errno=%d)", depth * 2, "", ent->d_name, errno);
        }
    }

    closedir(dir);
    return ESP_OK;
}

esp_err_t sdcard_list_dir(const char *path, bool recursive)
{
    char full[512];
    build_full_path(full, sizeof(full), path);
    return list_dir_internal(full, recursive, 0);
}

esp_err_t sdcard_read_file(const char *path, void **out_data, size_t *out_len)
{
    if (!out_data || !out_len) return ESP_ERR_INVALID_ARG;

    char full[512];
    build_full_path(full, sizeof(full), path);

    FILE *f = fopen(full, "rb");
    if (!f) {
        ESP_LOGE(TAG, "fopen('%s','rb') failed: errno=%d", full, errno);
        return ESP_FAIL;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return ESP_FAIL;
    }
    long sz = ftell(f);
    if (sz < 0) {
        fclose(f);
        return ESP_FAIL;
    }
    rewind(f);

    void *buf = malloc((size_t)sz);
    if (!buf) {
        fclose(f);
        return ESP_ERR_NO_MEM;
    }

    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);

    if (rd != (size_t)sz) {
        free(buf);
        ESP_LOGE(TAG, "fread short: %u/%ld", (unsigned)rd, sz);
        return ESP_FAIL;
    }

    *out_data = buf;
    *out_len = (size_t)sz;
    return ESP_OK;
}

esp_err_t sdcard_write_bytes(const char *path, const void *data, size_t len, bool append)
{
    if (!data && len != 0) return ESP_ERR_INVALID_ARG;

    char full[512];
    build_full_path(full, sizeof(full), path);

    const char *mode = append ? "ab" : "wb";
    FILE *f = fopen(full, mode);
    if (!f) {
        ESP_LOGE(TAG, "fopen('%s','%s') failed: errno=%d", full, mode, errno);
        return ESP_FAIL;
    }

    size_t wr = fwrite(data, 1, len, f);
    fclose(f);

    if (wr != len) {
        ESP_LOGE(TAG, "fwrite short: %u/%u", (unsigned)wr, (unsigned)len);
        return ESP_FAIL;
    }

    return ESP_OK;
}
