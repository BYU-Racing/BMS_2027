#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void app_init(); // Init the variables
void app_rtos_init(); //Init rtos resources
void app_activateLogging(); // Activates error logging writes to CAN lines
void app_deactivateLogging(); // Deactives error logging writes

void app_ControlTask(); // Runs Control Task
void app_DataAcquisitionTask();
void app_ReadCANLines(); // Reads in data from CAN lines to data structs
void app_WriteCANLines(); // Write telemetry and error logging to CAN lines

#ifdef __cplusplus
}
#endif