#include "mjcanfd.h"
#include "serial.h"
#include "util.h"
#include <stdio.h>

Serial serial;

bool test(void);

int main(void) { return test() ? 0 : -1; }

bool test(void)
{
    ExitOnFail(serial.open("/dev/ttyACM0"));

    ExitMsgOnFail(MJCanFD::begin(), "MJCanFD::begin() fail");

    ExitMsgOnFail(MJCanFD::configure("mjcan_settings.txt"),
                  "MJCanFD::configure() fail");

    return true;
}