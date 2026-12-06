#pragma once
using esp_err_t=int;
#ifndef ESP_ERR_INVALID_STATE
#define ESP_ERR_INVALID_STATE 0x103
#endif
inline int esp_task_wdt_init(int,bool){return 0;}inline int esp_task_wdt_status(void*){return 0;}inline int esp_task_wdt_add(void*){return 0;}inline int esp_task_wdt_reset(){return 0;}
