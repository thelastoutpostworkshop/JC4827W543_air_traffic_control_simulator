#pragma once
// Only the ESP-IDF NVS surface used by Logbook.cpp, for the desktop suite.
#include <cstddef>
#include <cstdint>

using esp_err_t=int;
using nvs_handle_t=uint32_t;
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
constexpr int ESP_OK=0, ESP_FAIL=-1, ESP_ERR_NVS_NOT_FOUND=1;

esp_err_t nvs_open(const char* name,nvs_open_mode_t mode,nvs_handle_t* handle);
void nvs_close(nvs_handle_t handle);
esp_err_t nvs_get_blob(nvs_handle_t handle,const char* key,void* data,size_t* size);
esp_err_t nvs_set_blob(nvs_handle_t handle,const char* key,const void* data,size_t size);
esp_err_t nvs_commit(nvs_handle_t handle);
