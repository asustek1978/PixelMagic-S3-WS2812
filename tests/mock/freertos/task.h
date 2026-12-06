#pragma once
using TaskHandle_t=void*;
inline void* xTaskGetIdleTaskHandleForCPU(unsigned n){return (void*)(uintptr_t)(n+1);}
inline void* xTaskGetCurrentTaskHandleForCPU(unsigned n){return xTaskGetIdleTaskHandleForCPU(n);}
