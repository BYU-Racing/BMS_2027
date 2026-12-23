#pragma once
#include <stdint.h>
typedef void *osThreadId_t;
#ifdef __cplusplus
extern "C"
#endif
uint32_t osThreadFlagsSet(osThreadId_t thread, uint32_t flags);
