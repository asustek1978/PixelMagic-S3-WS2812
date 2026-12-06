#pragma once
inline uint32_t esp_cpu_get_ccount(){static uint32_t x=0;return ++x;}
