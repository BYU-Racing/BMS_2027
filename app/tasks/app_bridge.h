#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

  void app_init();

  void app_ControlTask();
  void app_DataAcquisitionTask();
  void app_ReadCANLines();
  void app_WriteCANLines();

#ifdef __cplusplus
}
#endif