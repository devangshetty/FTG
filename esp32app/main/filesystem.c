#include "esp_log.h"
#include "esp_system.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filesystem.h"

static const char *TAG = "Filesystem";

/* Handle of the wear levelling library instance */
static wl_handle_t s_wl_handle = WL_INVALID_HANDLE;

/* Mount path for the partition */
const char *base_path = FS_MOUNT_POINT;


esp_err_t filesystem_mount() {
  ESP_LOGI(TAG, "Mounting FAT Filesystem");
  
  const esp_vfs_fat_mount_config_t mount_config = {
    .max_files = 4,
    .format_if_mount_failed = true,
    .allocation_unit_size = CONFIG_WL_SECTOR_SIZE
  };

  esp_err_t ret = esp_vfs_fat_spiflash_mount_rw_wl( base_path, "storage",
                      &mount_config, &s_wl_handle );

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Failed to mount FATFS (%s)", esp_err_to_name(ret));
    return ESP_FAIL;
  }

  ESP_LOGI(TAG, "Mounted FAT Filesystem: %s", base_path);
  return ESP_OK;
}



static esp_err_t get_filename_with_mount(const char *filename, char *name_buf, size_t buf_length) {
  char *ptr = stpncpy(name_buf, FS_MOUNT_POINT, buf_length);
  if ((ptr - name_buf) >= buf_length-1) {
    ESP_LOGE(TAG, "Mount Point too long: %s", FS_MOUNT_POINT);
    /* The mount point is too long */
    return ESP_FAIL;
  }

  *ptr = '/';
  ptr += 1;

  char *ptr2 = stpncpy(ptr, filename,
                      strnlen(filename, 64 - strnlen(FS_MOUNT_POINT, buf_length)));
  if ((ptr2 - name_buf) >= 64) {
    ESP_LOGE(TAG, "Filename too long: %s", filename);
    return ESP_FAIL;
  };

  *ptr2 = '\0'; /* NULL terminate just in case */
  return ESP_OK;
}




esp_err_t write_file(const char *filename, const uint8_t *data, size_t length) {
  ESP_LOGI(TAG, "Opening file: %s", filename);

  char filepath[64];
  esp_err_t ret = get_filename_with_mount(filename, filepath, 64);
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



esp_err_t read_file(const char *filename, uint8_t *data, size_t *length) {
  ESP_LOGI(TAG, "Opening file: %s", filename);

  char filepath[64];
  esp_err_t ret = get_filename_with_mount(filename, filepath, 64);
  if (ret != ESP_OK) return ret;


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


void filesystem_unmount() {
  ESP_LOGI(TAG, "Unmounting FAT filesystem");
  esp_vfs_fat_spiflash_unmount_rw_wl(base_path, s_wl_handle);
  ESP_LOGI(TAG, "Done");
}

