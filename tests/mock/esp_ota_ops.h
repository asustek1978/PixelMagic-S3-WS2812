#pragma once
#include <cstddef>
struct esp_partition_t{size_t size=6553600;};inline const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*){static esp_partition_t p;return &p;}
enum esp_ota_img_states_t{ESP_OTA_IMG_PENDING_VERIFY};inline const esp_partition_t* esp_ota_get_running_partition(){return esp_ota_get_next_update_partition(nullptr);}inline int esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t*){return -1;}inline int esp_ota_mark_app_valid_cancel_rollback(){return 0;}inline int esp_ota_mark_app_invalid_rollback_and_reboot(){return 0;}
