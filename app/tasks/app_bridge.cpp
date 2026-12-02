#include "app_bridge.h"
#include "can_buses.h"
#include "can_bus.h"
#include "can_parser.hpp"

CanParser parser;

extern "C" void app_init()
{
  parser = CanParser();
}

extern "C" void app_ControlTask()
{
}

extern "C" void app_DataAcquisitionTask()
{
}

extern "C" void app_ReadCANLines()
{
  CAN_message_t rmsg;
  while (can_bus_read(&MotorCAN, &rmsg))
  {
    //TODO: Process messages
    auto res = parser.parse_frame(rmsg);
    if (res.has_value())
    {
      SignalMap sigs = *(res);
    }
  }
}

extern "C" void app_WriteCANLines()
{
  const uint32_t id = 0;
  const std::unordered_map<std::string, double> signals;
  auto res = parser.create_frame(id, signals);
  if (res.has_value())
  {
    CAN_message_t wmsg = *(res);
    if (!can_bus_write(&MotorCAN, &wmsg))
    {
    }
  }
}