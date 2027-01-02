#pragma once
#include <stdint.h>
typedef void *osThreadId_t;
typedef void *osMutexId_t;

// Deterine Error
typedef enum {
  osOK = 0, 
  osErrorTimeout = -2,
  // resource was unavailble 
  osErrorResource = -3,
  // invalid argument
  osErrorParameter = -4
} osStatus_t;

typedef struct {
  const char *name;
  uint32_t attr_bits;
  //possibly won't use these. These are for manually allocating memory for the mutex, usually handled automatically by 
  // osMutexNew(nullptr);
  void*cb_mem;
  uint32_t cb_size;
} osMutexAttr_t;

// This value represents indefinite wait 
#define osWaitForever 0xFFFFFFFFU

#ifdef __cplusplus
extern "C" {
#endif

uint32_t osThreadFlagsSet(osThreadId_t thread, uint32_t flags);

// Make new mutex
osMutexId_t osMutexNew(const osMutexAttr_t *attr);
// Lock mutex
osStatus_t osMutexAcquire(osMutexId_t mutex_id, uint32_t timeout);
// Relases/ unlock mutex
osStatus_t osMutexRelease(osMutexId_t mutex_id);
osStatus_t osMutexDelete(osMutexId_t mutex_id);

#ifdef __cplusplus
}
#endif 