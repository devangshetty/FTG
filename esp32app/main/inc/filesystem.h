#ifndef _FUZZTRAP_FILESYSTEM
#define _FUZZTRAP_FILESYSTEM

#include "esp_system.h"

#define FS_MOUNT_POINT  "/spiflash"

/**
 * Mount the filesystem. This must be done once before any operations on the file
 * system can occur.
 * 
 * @return ESP_OK if the filesystem mounted, or ESP_FAIL if there was an error
 */
esp_err_t filesystem_mount();


/**
 * Unmount the filesystem
*/
void filesystem_unmount();


/**
 * Write a file to the filesystem
 * @param filename The name of the file
 * @param data The file's data (bytes)
 * @param length The number of bytes to write
 * @return ESP_OK if the file wrote successfully, ESP_FAIL if there was an error
 */
esp_err_t write_file(const char *filename, const uint8_t *data, size_t length);


/**
 * Read a file from the filesystem
 * @param filename The name of the file
 * @param data Where to place the file's data (bytes)
 * @param length The number of bytes read
 * @return ESP_OK if the file read successfully, ESP_FAIL if there was an error
 */
esp_err_t read_file(const char *filename, uint8_t *data, size_t *length);

#endif