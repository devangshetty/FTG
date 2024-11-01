#include "driver/sdmmc_host.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filesystem.h"

static const char *TAG = "Filesystem";

/* Handle of the wear levelling library instance */
static wl_handle_t s_wl_handle = WL_INVALID_HANDLE;

/* Mount path for the partition */
static const char * const base_path_internal = FS_MOUNT_POINT_INTERNAL;
static const char * const base_path_sdcard = FS_MOUNT_POINT_SDCARD;
static const char *base_path = NULL;

sdmmc_card_t *card = NULL;

static bool filesystem_is_mounted = false;

/**
 * Mount the FAT filesystem on the SD Card.
 * 
 * @returns ESP_OK on success, or the error code on an error
 */
static esp_err_t filesystem_mount_sdcard() {
  esp_vfs_fat_sdmmc_mount_config_t mount_config = {
      .format_if_mount_failed = true,
      .max_files = 5,
      .allocation_unit_size = 16 * 1024
  };

  ESP_LOGI(TAG, "Initializing SD card");

  sdmmc_host_t host = SDMMC_HOST_DEFAULT();

  /* TODO: Set CD card detect pin */
  sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();

  slot_config.width = 1;  /* currently can't get 4-bit mode working */
  slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

  ESP_LOGI(TAG, "Mounting SD Card filesystem");
  esp_err_t ret = esp_vfs_fat_sdmmc_mount(base_path_sdcard, &host, &slot_config,
                                          &mount_config, &card);

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to mount sdcard: %s", esp_err_to_name(ret));
    return ret;
  }

  ESP_LOGI(TAG, "SD Card Filesystem mounted @ %s", base_path_sdcard);
  sdmmc_card_print_info(stdout, card);

  filesystem_is_mounted = true;

  return ESP_OK;
}


/**
 * Mount the FAT filesystem from the "internal" spi connected FLASH. Technically
 * this uses the spi connected FLASH, but it is internal to the ESP modules.
 * 
 * @returns ESP_OK on success or ESP_FAIL if there was an error
 */
static esp_err_t filesystem_mount_internal() {
  ESP_LOGI(TAG, "Mounting Internal FAT Filesystem");
  
  const esp_vfs_fat_mount_config_t mount_config = {
    .max_files = 4,
    .format_if_mount_failed = true,
    .allocation_unit_size = CONFIG_WL_SECTOR_SIZE
  };

  esp_err_t ret = esp_vfs_fat_spiflash_mount_rw_wl(
      base_path_internal, FS_INTERNAL_PARTITION, &mount_config, &s_wl_handle);

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to mount FATFS (%s)", esp_err_to_name(ret));
    return ESP_FAIL;
  }

  ESP_LOGI(TAG, "Internal Filesystem mounted @ %s", base_path_internal);

  filesystem_is_mounted = true;

  return ESP_OK;
}



esp_err_t filesystem_mount() {
  /* attempt to mount the sd-card first */
  esp_err_t ret = filesystem_mount_sdcard();
  if (ret != ESP_OK) {
    ESP_LOGI(TAG, "Could not mount sdcard filesystem: %s", esp_err_to_name(ret));
  }
  else {  /* the SD Card was mounted */
    base_path = base_path_sdcard;
  }

  /* mount the internal filesystem regardless, so that it can be searched */

  ESP_LOGI(TAG, "Using Internal filesystem");
  ret = filesystem_mount_internal();
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Could not mount internal filesystem: %s",
             esp_err_to_name(ret));
    return ret;
  } else if (base_path == NULL) {
    /* Use the internal FLASH if the SD Card could not be mounted */
    base_path = base_path_internal;
  }

  return ESP_OK;
}



static esp_err_t get_filename_with_mount(const char *base, const char *filename, char *name_buf, size_t buf_length) {
  snprintf(name_buf, buf_length, "%s/%s", base, filename);
  ESP_LOGI(TAG, "%s", name_buf);                 
  // char *ptr = stpncpy(name_buf, base, buf_length);
  // if ((ptr - name_buf) >= buf_length-1) {
  //   ESP_LOGE(TAG, "Mount Point too long: %s", base);
  //   /* The mount point is too long */
  //   return ESP_FAIL;
  // }

  // *ptr = '/';
  // ptr += 1;

  // char *ptr2 = stpncpy(
  //     ptr, filename,
  //     strnlen(filename, MAX_FILE_PATH_LEN - strnlen(base_path, buf_length)));
  // if ((ptr2 - name_buf) >= MAX_FILE_PATH_LEN) {
  //   ESP_LOGE(TAG, "Filename too long: %s", filename);
  //   return ESP_FAIL;
  // };

  // *ptr2 = '\0'; /* NULL terminate just in case */
  return ESP_OK;
}


FILE *filesystem_open_to_read(const char *filename, size_t *file_size) {
  ESP_LOGI(TAG, "Trying to open: %s", filename);

  char filepath[MAX_FILE_PATH_LEN];
  esp_err_t ret = ESP_FAIL;

  const char *base_list[] = {base_path_sdcard, base_path_internal, NULL};
  char **bases = (char **) base_list;

  if (base_path != base_path_sdcard) {
    bases += 1;   /* skip the SD Card if not mounted */
  }

  struct stat stat_info;
  int sret = -1;
  while (*bases != NULL) {
    ret = get_filename_with_mount(*bases, filename, filepath, MAX_FILE_PATH_LEN);
    if (ret != ESP_OK) {
      return NULL; /* The filepath is too long */
    }

    ESP_LOGI(TAG, "Attempting to stat: %s", filepath);

    sret = stat(filepath, &stat_info);
    if (sret == 0) {
      break;
    }
    else {
      ESP_LOGI(TAG, "Could not stat %s", filepath);
    }

    bases += 1;
  }

  if (sret != 0) {
    return NULL;
  }

  if (file_size != NULL) *file_size = (size_t) stat_info.st_size;
  return fopen(filepath, "r");
}


inline int filesystem_read(FILE *f, uint8_t *data, size_t len) {
  return fread(data, 1, len, f);
}


inline void filesystem_close(FILE *f) {
  fclose(f);
}


esp_err_t read_file(const char *filename, uint8_t *data,
                    size_t data_size, size_t *length) {
  ESP_LOGI(TAG, "Opening file: %s", filename);

  char filepath[64];
  esp_err_t ret = get_filename_with_mount(base_path, filename, filepath, 64);
  if (ret != ESP_OK)
    return ret;

  struct stat stat_info;

  int sret = stat(filepath, &stat_info);
  if (sret != 0) {
    ESP_LOGE(TAG, "Could Not stat %s", filepath);
    return ESP_FAIL;
  }

  FILE *f = fopen(filepath, "r");
  int bytes_read = fread(data, 1, stat_info.st_size, f);
  if (bytes_read != stat_info.st_size) {
    ESP_LOGE(TAG, "Could not read file: %s", filepath);
    fclose(f);
    return ESP_FAIL;
  }

  *length = bytes_read;

  fclose(f);
  ESP_LOGI(TAG, "File Read: %s", filepath);
  return ESP_OK;
}


esp_err_t filesystem_write(const char *filename, const uint8_t *data, size_t length) {
  ESP_LOGI(TAG, "Writing file %s", filename);

  /* See how much space is available on the filesystem */
  uint64_t total_bytes;
  uint64_t free_bytes;
  esp_err_t ret = esp_vfs_fat_info(base_path, &total_bytes, &free_bytes);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Could not get info of filesystem: %s", base_path);
    return ret;
  }

  char filepath[MAX_FILE_PATH_LEN];

  // while ( free_bytes < length ) {

  //   ESP_LOGI(TAG, "Freeing Space");

  //   /* There isn't enough space available, time to delete old files */
  //   DIR *dir = opendir(base_path);
  //   if (dir == NULL) {
  //     ESP_LOGE(TAG, "Failed to open directory: %s", base_path);
  //     return ESP_FAIL;
  //   }

  //   struct dirent *entry;
  //   struct stat stat_info;
    
  //   char earliest_filepath[MAX_FILE_PATH_LEN];
  //   time_t earliest_time = 0;
  //   off_t earliest_size = 0;

  //   while((entry = readdir(dir)) != NULL) {
  //     if (entry->d_type == DT_REG) {

  //       int sret = snprintf(filepath, MAX_FILE_PATH_LEN, "%s/%s",
  //                base_path, entry->d_name);
  //       if (sret >= MAX_FILE_PATH_LEN) {
  //         ESP_LOGE(TAG, "Filepath too long: %s", filepath);
  //         continue;
  //       }

  //       sret = stat(filepath, &stat_info);
  //       if (sret != 0) {
  //         ESP_LOGE(TAG, "Could Not stat %s", filepath);
  //         return ESP_FAIL;
  //       }

  //       if (earliest_time == 0 || stat_info.st_ctim.tv_sec < earliest_time) {
  //         earliest_time = stat_info.st_ctim.tv_sec;
  //         memcpy(earliest_filepath, filepath, MAX_FILE_PATH_LEN);
  //         earliest_size = stat_info.st_size;
  //       }
  //     }
  //   }
    
  //   closedir(dir);

  //   if (earliest_time == 0) {
  //     ESP_LOGE(TAG, "Could not find a file to delete");
  //     return ESP_FAIL;
  //   }

  //   int uret = unlink(earliest_filepath);
  //   if(uret < 0) {
  //     ESP_LOGE(TAG, "Could not delete file: %s", earliest_filepath);
  //     return ESP_FAIL;
  //   }

  //   free_bytes += (uint64_t) earliest_size;
  // }

  /* Ensured there is enough space. Now we can write */

  ESP_LOGI(TAG, "Opening file: %s", filename);

  ret = get_filename_with_mount(base_path, filename, filepath, MAX_FILE_PATH_LEN);
  if (ret != ESP_OK)
    return ret;

  ESP_LOGI(TAG, "using filepath: %s", filepath);

  FILE *f = fopen(filepath, "w");
  if (f == NULL) return ESP_ERR_INVALID_STATE;

  ESP_LOGI(TAG, "writing: %zu bytes", length);

  size_t bytes_written = fwrite(data, 1, length, f);
  if (bytes_written != length) {
    ESP_LOGE(TAG, "Could not write file: %s", filepath);
    fclose(f);
    return ESP_FAIL;
  }

  fclose(f);
  ESP_LOGI(TAG, "File written: %s", filepath);
  return ESP_OK;
}


esp_err_t write_file(const char *filename, const uint8_t *data, size_t length) {

  ESP_LOGI(TAG, "Opening file: %s", filename);

  char filepath[200];
  esp_err_t ret = get_filename_with_mount(base_path, filename, filepath, 200);
  if (ret != ESP_OK) return ret;

  ESP_LOGI(TAG, "using filepath: %s", filepath);
  
  FILE *f = fopen(filepath, "w");
  if (f == NULL) return ESP_ERR_INVALID_STATE;

  ESP_LOGI(TAG, "writing: %zu bytes", length);

  size_t bytes_written = fwrite(data, 1, length,  f );
  if (bytes_written != length) {
     ESP_LOGE(TAG, "Could not write file: %s", filepath);
     fclose(f);
     return ESP_FAIL;
   }

  fclose(f);
  ESP_LOGI(TAG, "File written: %s", filepath);
  return ESP_OK;
}










esp_err_t filesystem_next_file( fs_itr_t *iterator, fs_file_info_t *file_info ) {

  if (iterator == NULL) {
    return ESP_FAIL;
  }
  else if (iterator->dir == NULL) {
    return ESP_ERR_NOT_FOUND;
  }


  uint8_t file_type = DT_UNKNOWN;
  
  /* find the next regular file */
  while (file_type != DT_REG) {
    /* get the entry */
    iterator->entry = readdir(iterator->dir);
    if (iterator->entry == NULL) {
      /* no more entries, close the directory */
      closedir(iterator->dir);
      iterator->dir = NULL;
      iterator->entry = NULL;
      return ESP_ERR_NOT_FOUND;
    }

    file_type = iterator->entry->d_type;
  }

  /* got a file, now get its size */
  struct stat stat_info;
  char filepath[MAX_FILE_PATH_LEN];

  int sret = snprintf(filepath, MAX_FILE_PATH_LEN, "%s/%s", base_path, iterator->entry->d_name);
  if (sret >= MAX_FILE_PATH_LEN) {
    ESP_LOGE(TAG, "Filepath is too long: %s", filepath);
    return ESP_FAIL;
  }

  sret = stat(filepath, &stat_info);
  if (sret != 0) {
    ESP_LOGE(TAG, "Could Not stat %s", filepath);
    return ESP_FAIL;
  }

  /* set the name and size fields */
  file_info->name = iterator->entry->d_name;
  file_info->size = stat_info.st_size;

  return ESP_OK;
}


void filesystem_stop_iterator(fs_itr_t *iterator) {
  if (iterator != NULL) {
    closedir(iterator->dir);
    iterator->dir = NULL;
    iterator->entry = NULL;
  }
}


esp_err_t filesystem_get_iterator(fs_itr_t *iterator) {

  if (iterator == NULL) {
    return ESP_FAIL;
  }

  //struct dirent *entry;
  //struct stat entry_stat;

  DIR *dir = opendir(base_path);
  if (dir == NULL) {
    ESP_LOGE(TAG, "Failed to open directory: %s", base_path);
    return ESP_FAIL;
  }

  iterator->dir = dir;
  iterator->entry = NULL;

  return ESP_OK;
}

void filesystem_unmount() {
  if (base_path == base_path_sdcard) {
    ESP_LOGI(TAG, "Unmounting SD Card FAT filesystem");
    esp_vfs_fat_sdcard_unmount(base_path_sdcard, card);
  }

  ESP_LOGI(TAG, "Unmounting internal FAT filesystem");
  esp_vfs_fat_spiflash_unmount_rw_wl(base_path, s_wl_handle);

  base_path = NULL;
  filesystem_is_mounted = false;
  ESP_LOGI(TAG, "Unmounting Done");
}


