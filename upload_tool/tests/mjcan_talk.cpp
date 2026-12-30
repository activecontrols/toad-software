#include "mjcanfd.h"
#include "serial.h"
#include "util.h"
#include <iostream>
#include <stdio.h>
#include <time.h>

Serial serial;

bool test(const char *port)
{
    ExitOnFail(serial.open(port));

    ExitOnFail(MJCanFD::begin());

    ExitOnFail(MJCanFD::configure("mjcan_settings.txt"));

    ExitOnFail(MJCanFD::bus_on());

    MJCanFD::msg_t msg(0x123, 16, (const uint8_t*)"HELLO01234567890");

    for (int i = 0; i < 100; ++i)
    {
        printf("Writing message\n");
        ExitMsgOnFail(MJCanFD::write(msg), "MJCanFD::write() failed");

        MJCanFD::msg_t rcv_msg;

        printf("Reading message\n");
        ExitMsgOnFail(MJCanFD::read(rcv_msg), "MJCanFD::read() failed");

        printf("Received message:\nID: %04X\nDATA: %.*s\n", rcv_msg.id, rcv_msg.len, rcv_msg.data);

        constexpr timespec spec = {
            .tv_sec = 0,
            .tv_nsec = 100 * (1'000'000) // 100 milliseconds
        };
        nanosleep(&spec, NULL);
    }

    return true;
}

int main(int argc, char *argv[])
{
    const char *port = (argc > 1) ? argv[1] : "/dev/ttyACM1";
    bool ok = test(port);
    serial.close();
    return ok ? 0 : -1;
}