#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <stdint.h>
#include <unistd.h>
#include <vector>

#include "boot_api.h"
#include "can_bus_defs.h"
#include "mjcanfd.h"
#include "prog_api.h"
#include "serial.h"
#include "util.h"

Serial serial;

using namespace CAN_Programmer;

bool upload(FILE *f);
bool program(FILE *f, uint32_t start_addr, long file_size);
bool verify(FILE *f, uint32_t start_addr, long file_size);

int main(int argc, char *argv[])
{

    if (argc != 4)
    {
        std::cerr << "Usage:\nupload_tool USB <serial port or tty> <path to "
                     ".bin>\nOR\nupload_tool CAN <path to .bin>"
                  << std::endl;
        return -1;
    }

    if (!serial.open(argv[2]))
    {
        std::cerr << "Failed to open serial port: '" << argv[2] << "'"
                  << std::endl;
        return -1;
    }

    if (strcmp(argv[1], "USB") == 0)
    {
        Prog_API::cmd_medium = Prog_API::medium_t::USB;
    }
    else if (strcmp(argv[1], "MJCANFD") == 0)
    {
        Prog_API::cmd_medium = Prog_API::medium_t::MJCANFD;
        if (!MJCanFD::begin())
        {
            std::cerr << "MJCanFD failed to begin()" << std::endl;
            return -1;
        }

        if (!MJCanFD::configure("./mjcan_settings.txt"))
        {
            std::cerr << "MJCanFD failed to configure()" << std::endl;
            return -1;
        }

        if (!MJCanFD::bus_on())
        {
            std::cerr << "MJCanFD failed to enter BusOn state" << std::endl;
            return -1;
        }
    }
    else
    {
        std::cerr << "ERROR: Only mediums USB and MJCANFD are supported"
                  << std::endl;
        return -1;
    }

    FILE *f = fopen(argv[3], "rb");

    if (f == nullptr)
    {
        std::cerr << "Error: '" << argv[3] << "' not found" << std::endl;
        serial.close();
        return -1;
    }

    upload(f);

    fclose(f);
    serial.close();
    return 0;
}

bool upload(FILE *f)
{
    // Determine file size
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (file_size <= 0)
    {
        std::cerr << "Invalid or empty file" << std::endl;
        return false;
    }

    ExitOnFail(Prog_API::enter_bootloader());

    std::cout << "Target reset into bootloader" << std::endl;

    ExitOnFail(Boot_API::sync_frame());

    std::cout << "SYNC frame achieved!" << std::endl;

    std::cout << "Removing write protection" << std::endl;

    ExitOnFail(Boot_API::write_unprotect());

    std::cout << "Write protection removed" << std::endl;

    std::cout << "Erasing bank 1" << std::endl;

    ExitOnFail(Boot_API::bank1_erase());

    std::cout << "Erased bank 1" << std::endl;

    constexpr uint32_t bank1_start = 0x08000000;

    ExitOnFail(program(f, bank1_start, file_size));

    std::cout << "\nProgram complete" << std::endl;

    std::cout << "\nVerifying..." << std::endl;

    ExitOnFail(verify(f, bank1_start, file_size));

    std::cout << "\nVerification complete" << std::endl;

    // If we made it this far (upload success), then we can safely enter
    // application firmware
    Prog_API::enter_app();

    std::cout << "Target reset into application firmware" << std::endl;

    return true;
}

bool program(FILE *f, uint32_t start_addr, long file_size)
{
    rewind(f);

    uint32_t write_addr = start_addr;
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
                std::cerr << "\nGot error when reading from file:" << ferror(f)
                          << std::endl;
                return false;
            }
            break;
        }

        ExitMsgOnFail(Boot_API::write_memory(write_addr, tmp, read_count),
                      "program(): Boot_API::write_memory() failed");

        write_addr += read_count;

        long bytes_written = static_cast<long>(write_addr - start_addr);
        int percent = static_cast<int>((bytes_written * 100LL) / file_size);

        if (percent >= next_milestone)
        {
            // Snap to nearest 5% step in case a chunk jumps past a milestone
            int display_percent = (percent / 5) * 5;
            int filled = (display_percent * bar_width) / 100;

            std::cout << "\r[" << std::string(filled, '#')
                      << std::string(bar_width - filled, '-') << "] "
                      << std::setw(3) << display_percent << "% ("
                      << bytes_written << "/" << file_size << " bytes)"
                      << std::flush;

            next_milestone = display_percent + 5;
        }

        if (read_count != sizeof(tmp))
        {
            // check for eof
            if (!feof(f))
            {
                std::cerr << "\nGot error when reading from file:" << ferror(f)
                          << std::endl;
                return false;
            }
            // we have reached end of file
            break;
        }
    }

    return true;
}

bool verify(FILE *f, uint32_t start_addr, long file_size)
{
    rewind(f);

    uint32_t read_addr = start_addr;
    uint8_t file_buf[256];
    uint8_t flash_buf[256];

    constexpr int bar_width = 20; // 20 chars = 1 char per 5%
    int next_milestone = 0;

    for (;;)
    {
        size_t read_count = fread(file_buf, 1, sizeof(file_buf), f);

        if (read_count == 0)
        {
            if (!feof(f))
            {
                std::cerr << "\nGot error when reading from file:" << ferror(f)
                          << std::endl;
                return false;
            }
            break;
        }

        ExitMsgOnFail(Boot_API::read_memory(read_addr, flash_buf, read_count),
                      "verify(): Boot_API::read_memory() failed");

        if (memcmp(file_buf, flash_buf, read_count) != 0)
        {
            for (size_t i = 0; i < read_count; ++i)
            {
                if (file_buf[i] != flash_buf[i])
                {
                    std::cerr << "\nVerification failed at 0x" << std::hex
                              << (read_addr + i) << ": expected 0x"
                              << static_cast<unsigned>(file_buf[i])
                              << ", got 0x"
                              << static_cast<unsigned>(flash_buf[i]) << std::dec
                              << std::endl;
                    break;
                }
            }
            return false;
        }

        read_addr += read_count;

        long bytes_verified = static_cast<long>(read_addr - start_addr);
        int percent = static_cast<int>((bytes_verified * 100LL) / file_size);

        if (percent >= next_milestone)
        {
            int display_percent = (percent / 5) * 5;
            int filled = (display_percent * bar_width) / 100;

            std::cout << "\r[" << std::string(filled, '#')
                      << std::string(bar_width - filled, '-') << "] "
                      << std::setw(3) << display_percent << "% ("
                      << bytes_verified << "/" << file_size << " bytes)"
                      << std::flush;

            next_milestone = display_percent + 5;
        }

        if (read_count != sizeof(file_buf))
        {
            if (!feof(f))
            {
                std::cerr << "\nGot error when reading from file:" << ferror(f)
                          << std::endl;
                return false;
            }
            break;
        }
    }

    return true;
}
