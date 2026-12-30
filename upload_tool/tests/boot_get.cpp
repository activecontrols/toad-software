#include "boot_api.h"
#include "prog_api.h"
#include "serial.h"
#include "util.h"
#include <cstdint>
#include <cstdio>
#include <vector>

Serial serial;

bool test(const char *port);

int main(int argc, char *argv[])
{
    const char *port = (argc > 1) ? argv[1] : "/dev/ttyACM0";
    bool ok = test(port);
    serial.close();
    return ok ? 0 : -1;
}

bool test(const char *port)
{
    ExitOnFail(serial.open(port));

    Prog_API::cmd_medium = Prog_API::medium_t::USB;

    ExitMsgOnFail(Prog_API::enter_bootloader(),
                  "Prog_API::enter_bootloader() fail");

    ExitMsgOnFail(Boot_API::sync_frame(), "Boot_API::sync_frame() fail");

    uint8_t version = 0;
    std::vector<uint8_t> commands;
    ExitMsgOnFail(Boot_API::get_commands(version, commands),
                  "Boot_API::get_commands() fail");

    std::printf("Bootloader version: 0x%02X\n", version);
    std::printf("Supported commands (%zu):", commands.size());
    for (uint8_t cmd : commands)
    {
        std::printf(" 0x%02X", cmd);
    }
    std::printf("\n");

    return true;
}

