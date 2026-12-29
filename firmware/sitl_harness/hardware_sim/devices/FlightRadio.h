#pragma once

#include "minicoro.h"

namespace FlightRadio {
void flight_radio_task(mco_coro *co);
} // namespace FlightRadio