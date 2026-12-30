#include "mjcanfd.h"
#include "serial.h"
#include "util.h"
#include <stdio.h>

Serial serial;

bool test(const char *port);

int main(int argc, char *argv[])
{
    const char *port = (argc > 1) ? argv[1] : "/dev/ttyACM1";
    bool ok = test(port);
    serial.close();
    return ok ? 0 : -1;
}

bool test(const char *port)
{
    ExitOnFail(serial.open(port));

    ExitMsgOnFail(MJCanFD::begin(), "MJCanFD::begin() fail");

    ExitMsgOnFail(MJCanFD::configure("mjcan_settings.txt"),
                  "MJCanFD::configure() fail");

    return true;
}