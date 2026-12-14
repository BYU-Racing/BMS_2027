#include "app_bridge.h"
#include "can_buses.h"
#include "can_bus.h"
#include "can_parser.hpp"
#include "control.hpp"
#include <utility>

CanParser parser;
ControlLogic control;
BmsInputs inputs;
BmsOutputs outputs;

namespace
{
  std::unordered_map<uint32_t, SignalMap> receivedMessages;
}

extern "C" void app_init()
{
  parser = CanParser();
  receivedMessages.clear();
  control = ControlLogic();
}

#if defined(FW_BMS)
#include "can_buses.h"
#endif

extern "C" void app_ControlTask()
{
  control.control_step(inputs, outputs);

#if defined(FW_BMS)
    can_bus_service(&DataCAN);
#endif
}

extern "C" void app_DataAcquisitionTask()
{
}

extern "C" void app_ReadCANLines()
{
  CAN_message_t rmsg;
  while (can_bus_read(&MotorCAN, &rmsg))
  {
    auto res = parser.parse_frame(rmsg);
    if (res.has_value())
    {
      receivedMessages.insert_or_assign(rmsg.id, std::move(*res));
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
