#include <iostream>
#include <unistd.h>
#include <stdint.h>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <iomanip>

#include "can_bus_defs.h"
#include "util.h"
#include "prog_api.h"
#include "boot_api.h"
#include "serial.h"

Serial serial;

using namespace CAN_Programmer;

bool program(FILE* f);

int main(int argc, char* argv[])
{
    if (argc != 4)
    {
        std::cerr << "Usage:\nupload_tool USB <serial port or tty> <path to .bin>\nOR\nupload_tool CAN <path to .bin>" << std::endl;
        return -1;
    }

    if (strcmp(argv[1], "USB") != 0)
    {
        std::cerr << "Only USB upload is currently supported" << std::endl;
        return -1;
    }

    FILE* f = fopen(argv[3], "rb");

    if (f == nullptr)
    {
        std::cerr << "Error: '" << argv[3] << "' not found" << std::endl;
        return -1;
    }

    if (!serial.open(argv[2]))
    {
        std::cerr << "Failed to open serial port: '" << argv[3] << "'" << std::endl;
        fclose(f);
        return -1;
    }

    program(f);

    fclose(f);
    serial.close();
    return 0;
}

bool program(FILE* f)
{
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET); // Restore original position

    if (file_size <= 0)
    {
        std::cerr << "Invalid or empty file" << std::endl;
        return false;
    }

    ExitOnFail(Prog_API::enter_bootloader());

    std::cout << "Target reset into bootloader" << std::endl;

    ExitOnFail(Boot_API::sync_frame());

    std::cout << "SYNC frame achieved!" << std::endl;

    std::cout << "Erasing bank 1" << std::endl;

    ExitOnFail(Boot_API::bank1_erase());

    std::cout << "Erased bank 1" << std::endl;

    constexpr uint32_t bank1_start = 0x08000000;
    uint32_t write_addr = bank1_start;
    uint8_t tmp[256];

    constexpr int bar_width = 20; // 20 chars = 1 char per 5%
    int next_milestone = 0;

    for (;;)
    {
        size_t read_count = fread(tmp, 1, sizeof(tmp), f);

        if (read_count == 0)
        {
            if (!feof(f))
            {
                std::cerr << "\nGot error when reading from file:" << ferror(f) << std::endl;
                return false;
            }
            break;
        }

        ExitMsgOnFail(Boot_API::write_memory(write_addr, tmp, read_count), "program(): Boot_API::write_memory() failed");

        write_addr += read_count;

        long bytes_written = static_cast<long>(write_addr - bank1_start);
        int percent = static_cast<int>((bytes_written * 100LL) / file_size);

        if (percent >= next_milestone)
        {
            // Snap to nearest 5% step in case a chunk jumps past a milestone
            int display_percent = (percent / 5) * 5;
            int filled = (display_percent * bar_width) / 100;

            std::cout << "\r["
                      << std::string(filled, '#')
                      << std::string(bar_width - filled, '-')
                      << "] " << std::setw(3) << display_percent << "% ("
                      << bytes_written << "/" << file_size << " bytes)"
                      << std::flush;

            next_milestone = display_percent + 5;
        }

        if (read_count != sizeof(tmp))
        {
            // check for eof
            if (!feof(f))
            {
                std::cerr << "\nGot error when reading from file:" << ferror(f) << std::endl;
                return false;
            }
            // we have reached end of file
            break;
        }
    }

    std::cout << "\nProgram complete" << std::endl;

    // If we made it this far (upload success), then we can safely enter application firmware
    Prog_API::enter_app();

    std::cout << "Target reset into application firmware" << std::endl;

    return true;
}
