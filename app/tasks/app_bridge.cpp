#include "app_bridge.h"
#include "can_buses.h"
#include "can_bus.h"
#include "control.hpp"
#include <utility>

ControlLogic control;
BmsInputs inputs;
BmsOutputs outputs;


extern "C" void app_init()
{
  control = ControlLogic();
}

extern "C" void app_ControlTask()
{
  control.control_step(inputs, outputs);
}

extern "C" void app_DataAcquisitionTask()
{
}

extern "C" void app_ReadCANLines()
{
  CAN_message_t rmsg;
  while (can_bus_read(&MotorCAN, &rmsg))
  {
    // Parse CAN frames
  }
}

extern "C" void app_WriteCANLines()
{
  // const uint32_t id = 0;
  // const std::unordered_map<std::string, double> signals;
  // auto res = parser.create_frame(id, signals);
  // if (res.has_value())
  // {
  //   CAN_message_t wmsg = *(res);
  //   if (!can_bus_write(&MotorCAN, &wmsg))
  //   {
  //   }
  // }
}
