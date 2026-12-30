#pragma once
#include <optional>
#include <stdint.h>
#include <string.h>

namespace MJCanFD
{
struct msg_t
{
    msg_t() {};
    msg_t(uint32_t id, uint8_t len, const uint8_t *data)
    {
        this->len = len;
        this->id = id;
        memcpy(this->data, data, len);
    }
    uint8_t len = 0;
    uint32_t id = 0;
    uint8_t data[64];
};
bool begin(void);
bool configure(const char *settings_fp);
bool bus_on(void);

enum class poll_status_t
{
    NO_CHANGE,
    NEW_BUS_MSG,
    NEW_STATUS_MSG
};
poll_status_t poll(bool allow_refresh = true);

bool write(const msg_t &msg);

bool read(msg_t &out, unsigned long timeout_ms = 1000);
}; // namespace MJCanFD