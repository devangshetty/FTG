/**
 * @file filesystem.h
 *
 * Manages the filesystems used on the ESP board. A FAT filesystem on the SD
 * Card is the primary filesystem. If the SD Card cannot be mounted, then the
 * internal FLASH of the ESP module is used as a fallback.
 *
 * WARNING: The internal FLASH partition is quite small, and as such cannot
 * handle a lot of files. If there is not enough room to hold a mew file, older
 * files are deleted to make room.
 */

#ifndef _FUZZTRAP_FILESYSTEM
#define _FUZZTRAP_FILESYSTEM

#include "esp_system.h"
#include <dirent.h>

#define FS_MOUNT_POINT_INTERNAL "/spiflash"
#define FS_MOUNT_POINT_SDCARD   "/sdcard"
#define FS_INTERNAL_PARTITION   "storage"

#define MAX_FILE_NAME_LEN   24
#define MAX_FILE_PATH_LEN   36

/**
 * Holds information about a directory entry.
 */
typedef struct fs_file_info {
  char *name;       /**< Name of the file */
  off_t size;       /**< Size of the file */
} fs_file_info_t;


/**
 * An opaque structure used to iterate through directory entries. Do not
 * modify this structure, just pass it to the functions in order to get all
 * the files in a directory.
 */
typedef struct fs_itr {
  DIR *dir;
  struct dirent *entry;
} fs_itr_t;


/**
 * Mount the filesystem. This must be done once before any operations on the file
 * system can occur. It will attempt to mount the FAT filesystem from the SD
 * Card. If the SD Card is present, but a FAT filesystem could not be found, the
 * SD Card will be formatted. If the SD Card filesystem still cannot be mounted,
 * then the internal FLASH storage will be used as a fallback. 
 * 
 * @return ESP_OK if the filesystem mounted, or ESP_FAIL if there was an error
 */
esp_err_t filesystem_mount();


/**
 * Unmount the filesystems. This should be done before the SD Card is removed.
 * Both SD Card and internal filesystems are unmounted.
*/
void filesystem_unmount();


/**
 * Opens a file on the filesystem for reading. An attempt will be made to find
 * the file on the SD card if present, and then the internal FLASH. The file
 * pointer returned must be closed with filesystem_close in order for system
 * resources to be freed.
 * 
 * @param filename      The name of the file
 * @param file_size     A pointer to size_t that will be set to the file's size
 *                      (in bytes)
 * @returns A file pointer for the file, or NULL if the file couldn't be found
 */
FILE *filesystem_open_to_read(const char *filename, size_t *file_size);


/**
 * Read len bytes from the file f into buffer data. An internal cursor is
 * incremented with each call on a file.
 * 
 * @param f     The file to read from
 * @param data  The buffer to place the data in
 * @param len   The number of bytes to read
 * @returns The number of bytes read
 */
int filesystem_read(FILE *f, uint8_t *data, size_t len);


/**
 * Closes a file that was opened for reading
 * @param f     The file to close
 */
void filesystem_close(FILE *f);


/**
 * Create a file and write the data to the filesystem. If there is not enough
 * free space available, the oldest file(s) are deleted until enough free space
 * is available. If the SD Card is mounted the file will be written there,
 * otherwise the internal storage will be used.
 * 
 * @param filename  The name of the file
 * @param data      A buffer holding the data to write to the filesystem
 * @param length    The number of bytes to write
 * @returns ESP_OK on success, or an error code on Failure
 */
esp_err_t filesystem_write(const char *filename, const uint8_t *data, size_t length);


/**
 * Initialise an iterator to get all the files in the filesystem. Call this
 * function to intialise the iterator. Then use filesystem_next_file to
 * iterate through all of the files. If the SD Card is present, it will be
 * iterated over, otherwise it will iterate through the internal FlASH storage.
 * Once the iteration is completed, the iterator will need to be re-initialised.
 * 
 * NOTE: If you do not complete the iteration over all the files, internal memory
 * must be free with a call to filesystem_stop_iterator
 * 
 * @param iterator  A pointer to the opaque iterator type to initialise
 * @returns ESP_OK on success, or ESP_FAIL on failure
 */
esp_err_t filesystem_get_iterator(fs_itr_t *iterator);


/**
 * Get information about the next file on the filesystem, and progress the
 * iterator. This function should be called repeatedly to iterate through all
 * of the files on the filesystem. When there are no more files to iterate over
 * ESP_ERR_NOT_FOUND is returned. If you wish to stop the iteration before this
 * point, filesystem_top_iterator needs to be called to free internal resources.
 * 
 * NOTE: The values set in the file_info are only valid until another call to
 * this function, even if a different file info structure is used.
 * 
 * @param iterator  The iterator to use
 * @param file_info A pointer to a structure to hold the information about the file
 * @returns ESP_OK if the next file info was obtained, ESP_ERR_NOT_FOUND if there
 *          are no more files, or another error code if an error occurred.
 */
esp_err_t filesystem_next_file(fs_itr_t *iterator, fs_file_info_t *file_info);


/**
 * Stop the iterator and free resources. This only needs to be called if the
 * iterator did not complete.
 * 
 * @param iterator The iterator to stop
 */
void filesystem_stop_iterator(fs_itr_t *iterator);


/**
 * Write a file to the filesystem. The SD Card is used if available, otherwise
 * the internal FLASH is used. If there is not enough space in the internal
 * FLASH, then older files are deleted to make space
 * 
 * @deprecated Use filesystem_write instead
 * 
 * @param filename The name of the file
 * @param data The file's data (bytes)
 * @param length The number of bytes to write
 * @return ESP_OK if the file wrote successfully, ESP_FAIL if there was an error
 */
esp_err_t write_file(const char *filename, const uint8_t *data, size_t length);


/**
 * Read a file from the filesystem. First the SD Card is searched for the file,
 * then the internal FLASH storage
 * 
 * @deprecated Use filesystem_open_to_read, filesystem_read, and filesystem_close
 * 
 * @param filename The name of the file
 * @param data Where to place the file's data (bytes)
 * @param data_size The size of the buffer where to place the data
 * @param length The number of bytes read
 * @return ESP_OK if the file read successfully, ESP_FAIL if there was an error
 */
esp_err_t read_file(const char *filename, uint8_t *data, size_t data_size, size_t *length);

#endif