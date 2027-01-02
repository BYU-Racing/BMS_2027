#include "cmsis_os2.h"
#include <mutex>
#include <new>

// creates mutex 
osMutexId_t osMutexNew(const osMutexAttr_t *attr){
  // Checks whether caller supplies settings, default settings means attr == nullptr
  if (attr != nullptr){
    // It is also defualt if members of attr is not initialized, AKA everything is 0 
    // eg. osMutexAttr_t attribute{}, and the address gets passed into osMutexNew(&attributes)
    if (attr->attr_bits != 0 ||
        attr->cb_mem != nullptr ||
        attr->cb_size != 0){
          // currently don't work with non-default settings so return nullptr
          return nullptr;
        }
  }
  //if it fails, std::nothrow returns nullptr on failure instead of exception
  // if success, returns the mutex
  return new (std::nothrow) std::mutex;
}

osStatus_t osMutexAcquire(osMutexId_t mutex_id, uint32_t timeout){
  if (mutex_id == nullptr){
    return osErrorParameter;
  }
  // converts generic mutex handle to c++ mutex, originially it was mutex_id (void *) so that we can use lock()
  auto *mutex = static_cast<std::mutex *> (mutex_id);

  if (timeout == osWaitForever){
    mutex->lock();
    return osOK;
  }

  if (timeout == 0){
    return mutex->try_lock() ? osOK : osErrorResource;
  }

  // We typically use waitforever so finite not implemented yet.
  return osErrorParameter;

}

osStatus_t osMutexRelease(osMutexId_t mutex_id){
  if (mutex_id == nullptr){
    return osErrorParameter;
  }

  auto *mutex = static_cast<std::mutex *> (mutex_id);
  mutex -> unlock();

  return osOK;
}

osStatus_t osMutexDelete(osMutexId_t mutex_id){
    if (mutex_id == nullptr){
        return osErrorParameter;
    }

    auto *mutex = static_cast<std::mutex *>(mutex_id);
    delete mutex;

    return osOK;
}