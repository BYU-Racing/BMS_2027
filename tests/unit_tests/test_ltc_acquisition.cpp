#include <catch2/catch_test_macros.hpp>
#include <cstring>

#include "app_bridge.h"
#include "bms_data.h"
#include "ltc6811.h"

extern PackReadings packData;

namespace {
  size_t transfer_count = 0 
}