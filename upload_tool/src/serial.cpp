#include "serial.h"
#include "util.h"

#define SP_ExitOnFail(x) ExitOnFail((x) == SP_OK)

Serial::Serial() {};

Serial::~Serial() { close(); };

bool Serial::open(const char *fp, int baudrate)
{
    SP_ExitOnFail(sp_get_port_by_name(fp, &port));

    SP_ExitOnFail(sp_open(port, SP_MODE_READ_WRITE));

    _is_open = true;
    SP_ExitOnFail(sp_set_baudrate(port, baudrate));
    SP_ExitOnFail(sp_set_bits(port, 8));
    SP_ExitOnFail(sp_set_parity(port, SP_PARITY_NONE));
    SP_ExitOnFail(sp_set_stopbits(port, 1));
    SP_ExitOnFail(sp_set_flowcontrol(port, SP_FLOWCONTROL_NONE));

    return true;
}

bool Serial::close(void)
{
    if (!is_open())
    {
        return false;
    }

    SP_ExitOnFail(sp_close(port));

    _is_open = false;
    return true;
}

size_t Serial::write(const char *data, size_t len)
{
    if (!is_open())
        return 0;

    sp_return res = sp_blocking_write(port, data, len, 1000);

    if (res >= 0)
    {
        return (size_t)res;
    }
    return 0;
}

size_t Serial::read(char *out, size_t len)
{
    if (!is_open())
        return 0;

    sp_return res = sp_blocking_read(port, out, len, 10000);

    if (res >= 0)
    {
        return (size_t)res;
    }

    return 0;
}

bool Serial::is_open() { return _is_open; }

size_t Serial::available()
{
    return static_cast<size_t>(sp_input_waiting(this->port));
}