#include <stdio.h>
#include <string.h>
#include "user_app.h"

#include "sdcard_bsp.h"

#define sdcard_write_Test

static  void sdcard_loop_task(void *arg);

void user_app_init(void)
{
  ESP_ERROR_CHECK(sdcard_mount());   // aborts if mount fails

  vTaskDelay(pdMS_TO_TICKS(1000)); // Wait for SD card to be ready
  xTaskCreatePinnedToCore(sdcard_loop_task, "sdcard_loop_task", 5 * 1024, NULL , 2, NULL,0); //sd card test
}

static void sdcard_loop_task(void *arg)
{
    uint32_t value = 1;
    char test[45] = {0};
    char rtest[45] = {0};

    for (;;)
    {
#ifdef sdcard_write_Test
        // Prepare a line and OVERWRITE the file each cycle (append=false)
        // If you prefer to grow the file, pass append=true instead.
        snprintf(test, sizeof(test), "sdcard_writeTest : %lu\n", (unsigned long)value);
        ESP_ERROR_CHECK(sdcard_write_text("/sdcard/writeTest.txt", test, /*append=*/false));

        vTaskDelay(pdMS_TO_TICKS(200));

        // Read back the file (sdcard_read_file mallocs a buffer; we copy into rtest)
        void *buf = NULL;
        size_t n = 0;
        esp_err_t err = sdcard_read_file("/sdcard/writeTest.txt", &buf, &n);
        if (err == ESP_OK && buf)
        {
            size_t copy = (n < sizeof(rtest) - 1) ? n : (sizeof(rtest) - 1);
            memcpy(rtest, buf, copy);
            rtest[copy] = '\0';
            free(buf);

            printf("rtest: %s", rtest);
        }
        else
        {
            printf("read failed: %s\n", esp_err_to_name(err));
        }

        vTaskDelay(pdMS_TO_TICKS(500));
        value++;
#else
        vTaskDelay(pdMS_TO_TICKS(500));
#endif
    }
}




