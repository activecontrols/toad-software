#pragma once

#include <cstdint>
#include <optional>

/*
Programmer MCU API
*/
namespace Prog_API
{
enum class medium_t
{
    USB,
    MJCANFD
};
extern medium_t cmd_medium;
bool enter_bootloader(void);
bool enter_app(void);
bool get_ack(void);

// Note: miso may be nullptr, in which case it is ignored
bool spi_transfer(const uint8_t *mosi, uint8_t *miso, size_t len);
} // namespace Prog_API