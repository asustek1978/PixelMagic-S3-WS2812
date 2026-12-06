#pragma once
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
inline uint32_t heap_caps_get_largest_free_block(int){return 100000;}
