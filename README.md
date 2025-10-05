# SD Card Read/Write Example for ESP32-C6 (Specifically Waveshare ESP32-C6-Touch-AMOLED-1.43)

This example demonstrates how to read and write files to an SD card using the ESP32-C6 microcontroller via SPI interface.

This example works of of the box for the [ESP32-C6-Touch-AMOLED](https://www.waveshare.com/wiki/ESP32-C6-Touch-AMOLED-1.43) . Please set your board via the Espressiff compiler/plugin you are using.

## Features

- SD card mounting via SPI interface
- File read and write operations
- Long filename (LFN) support
- Directory listing
- Proper error handling and logging

## Hardware Requirements

- ESP32-C6 development board
- SD card (formatted as FAT32)
- SD card module or SD card slot

## Pin Configuration

The SD card is connected via SPI with the following pins:

| SD Card Pin | ESP32-C6 GPIO |
| ----------- | ------------- |
| MOSI        | GPIO 4        |
| MISO        | GPIO 5        |
| CLK         | GPIO 11       |
| CS          | GPIO 15       |

You can modify these pins in `components/sdcard_bsp/sdcard_bsp.h`.

## Important Configuration

This example requires specific FatFS configuration settings to work properly with SD cards. The following settings **must** be configured in menuconfig:

### Required menuconfig Settings

Run `idf.py menuconfig` and configure:

1. **Component config → FAT Filesystem support → Long filename support**

   - Set to: `Long filename buffer in heap`
   - (`CONFIG_FATFS_LFN_HEAP=y`)
2. **Component config → FAT Filesystem support → Max long filename length**

   - Set to: `255`
   - (`CONFIG_FATFS_MAX_LFN=255`)
3. **Component config → FAT Filesystem support → Sector size**

   - Set to: `512 bytes` (default for SD cards)
   - (`CONFIG_FATFS_SECTOR_512=y`)

Without these settings, file operations will fail with errors like:

- `errno 22` (Invalid argument) when trying to write files
- Files appearing only in 8.3 format (e.g., `WRITET~1.TXT` instead of `writeTest.txt`)

## Building and Flashing

```bash
# Configure the project
idf.py menuconfig

# Build the project
idf.py build

# Flash to ESP32-C6
idf.py flash monitor
```

## Code Structure

```
04_SD_Card/
├── components/
│   ├── sdcard_bsp/          # SD card driver
│   │   ├── sdcard_bsp.c     # Mount, read, write functions
│   │   └── sdcard_bsp.h     # API definitions
│   └── user_app/            # Application code
│       └── user_app.c       # Example read/write loop
└── main/
    └── main.c               # Entry point
```

## API Usage

### Mount SD Card

```c
esp_err_t err = sdcard_mount();
if (err != ESP_OK) {
    // Handle mount error
}
```

### Write to File

```c
const char *data = "Hello, SD card!";
esp_err_t err = sdcard_write_text("/sdcard/test.txt", data, false);
// Set last parameter to true for append mode
```

### Read from File

```c
void *buf = NULL;
size_t len = 0;
esp_err_t err = sdcard_read_file("/sdcard/test.txt", &buf, &len);
if (err == ESP_OK && buf) {
    // Use the data
    free(buf);  // Don't forget to free!
}
```

### List Directory

```c
sdcard_list_dir("/sdcard", false);  // Non-recursive
sdcard_list_dir("/sdcard", true);   // Recursive
```

### Unmount SD Card

```c
sdcard_unmount();
```

## Expected Output

```
I (89) sdcard: Mounting SD card at /sdcard ...
Name: SC16G
Type: SDHC/SDXC
Speed: 20.00 MHz (limit: 20.00 MHz)
Size: 15193MB
I (102) sdcard: SD mounted.
rtest: sdcard_writeTest : 1
rtest: sdcard_writeTest : 2
rtest: sdcard_writeTest : 3
...
```

## Troubleshooting

### errno 22 (Invalid argument) on file operations

- **Cause**: Wrong sector size or missing LFN support
- **Solution**: Configure `CONFIG_FATFS_SECTOR_512=y` and `CONFIG_FATFS_LFN_HEAP=y` in menuconfig

### Files only appear in 8.3 format (WRITET~1.TXT)

- **Cause**: Long filename support is disabled
- **Solution**: Enable `CONFIG_FATFS_LFN_HEAP=y` and set `CONFIG_FATFS_MAX_LFN=255`

### Mount fails

- Check SD card is properly formatted as FAT32
- Verify pin connections
- Ensure SD card is inserted
- Try a different SD card (some cards have compatibility issues)

### Stack overflow on mount

- The main task stack size may be too small
- Increase stack size in menuconfig: `Component config → ESP System Settings → Main task stack size`

## Differences from Arduino

This ESP-IDF implementation differs from Arduino SD library:

1. **VFS Layer**: ESP-IDF uses a Virtual File System (VFS) layer
2. **LFN Configuration**: Must be explicitly enabled in menuconfig
3. **Error Handling**: Uses `esp_err_t` instead of boolean returns
4. **Paths**: Must include mount point prefix (e.g., `/sdcard/file.txt`)
5. **Memory Management**: Read operations allocate memory that must be freed

## License

This example is provided as-is for educational purposes.

## References

- [ESP-IDF SD/MMC/SDIO Driver](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/storage/sdmmc.html)
- [ESP-IDF FAT Filesystem](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/storage/fatfs.html)
