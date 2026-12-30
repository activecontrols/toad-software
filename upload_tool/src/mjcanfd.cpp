#include "mjcanfd.h"
#include "util.h"
#include <chrono>
#include <cstring>
#include <fstream>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>

#include "serial.h"

namespace MJCanFD
{

// Queue for receiving the bus messages
// The MJCANFD can sporatically emit received messages, therefore this queue
// holds them until they are processed
static std::queue<msg_t> receive_queue;

static std::string last_message = "";
static std::string current_msg = "";

static std::string receive_status(unsigned long timeout_ms = 100);

bool begin(void)
{
    // Check that the mjcanfd is connected and responsive

    serial.print("can off\n");

    // status may not be OK if the CAN is already in busoff mode
    auto status = receive_status();

    ExitOnFail((status == "ERR already in BusOff") || (status == "OK"));

    return true;
}

bool configure(const char *settings_fp)
{
    serial.print("can off\n");

    // status may not be OK if the CAN is already in busoff mode
    {
        auto status = receive_status();

        ExitOnFail((status == "ERR already in BusOff") || (status == "OK"));
    }

    // reset settings to their defaults
    serial.print("conf default\n");
    ExitOnFail(receive_status() == "OK");

    // The configuration file contains settings in the format
    // <field> <value>
    // <field> <value>
    // ... and so on
    std::ifstream file(settings_fp);

    // Verify the file opened successfully
    if (!file.is_open())
    {
        std::cerr << "Error: Could not open file.\n";
        return false;
    }

    std::string line;

    // Write configuration line by line
    while (std::getline(file, line))
    {
        if (line.empty())
        {
            continue;
        }
        serial.print("conf set ");
        serial.print(line.c_str());
        serial.write('\n');

        ExitOnFail(receive_status() == "OK");
    }

    return true;
}

uint8_t parse_hex_nybble(char in)
{
    if (in >= '0' && in <= '9')
    {
        return in - '0';
    }
    else if (in >= 'A' && in <= 'F')
    {
        return in - 'A' + 10;
    }
    else
    {
        return in - 'a' + 10;
    }
}

bool read_hex(const char **data, void *out, unsigned int max_size,
              unsigned int &bytes_written)
{
    bytes_written = 0;
    while ((max_size) && (**data))
    {
        char c_high = (*((*data)++));

        // break on space (but skip it) or if next character is null terminator
        if ((c_high == ' ') || (**data == 0))
        {
            break;
        }

        char c_low = (*((*data)++));

        if (c_low == ' ')
        {
            break;
        }

        uint8_t val =
            (parse_hex_nybble(c_high) << 4) | (parse_hex_nybble(c_low));

        *((uint8_t *)out) = val;
        out = ((uint8_t *)out) + 1;

        --max_size;
        (bytes_written)++;
    }

    if (!max_size)
        return false;
    return true;
}

poll_status_t poll(bool allow_refresh)
{
    static auto last_status_time = std::chrono::steady_clock::now();

    auto now = std::chrono::steady_clock::now();
    if (allow_refresh && std::chrono::duration_cast<std::chrono::milliseconds>(
                             now - last_status_time)
                                 .count() >= 500)
    {
        // The MJCanFD has a weird quirk where the firmware stops emitting
        // received messages if you haven't sent any commands over USB for over
        // 1 second
        // This code emits a "can status" every 500ms to make sure the
        // connection never goes quiet

        last_status_time = now;
        serial.print("can status\n");
        receive_status();
    }

    if (!serial.available())
    {
        return poll_status_t::NO_CHANGE;
    }

    char c;
    serial.read(&c, sizeof(c));

    if (c == '\r')
    {
        return poll_status_t::NO_CHANGE;
    }

    if (c == '\n')
    {
        // current_msg contains a new message
        last_message = current_msg;
        current_msg.clear();

        const char *msg_str = last_message.c_str();
        uint8_t data[sizeof(msg_t::data)];

        if ((last_message.length() > 4) && (strncmp(msg_str, "rcv ", 4) == 0))
        {
            unsigned int bytes_written = 0;

            msg_str += 4; // skip past the "rcv "

            // parse the hex id (big endian)
            uint32_t id_little_endian = 0;
            while (*msg_str)
            {
                // If space is found, skip over it
                if (*msg_str == ' ')
                {
                    ++msg_str;
                    break;
                }

                id_little_endian =
                    (id_little_endian << 4) | parse_hex_nybble(*msg_str);
                ++msg_str;
            }

            read_hex(&msg_str, data, sizeof(data), bytes_written);

            receive_queue.push(msg_t(id_little_endian, bytes_written, data));

            return poll_status_t::NEW_BUS_MSG;
        }
        else
        {
            return poll_status_t::NEW_STATUS_MSG;
        }
    }
    else
    {
        current_msg += c;
    }

    return poll_status_t::NO_CHANGE;
}

static std::string receive_status(unsigned long timeout_ms)
{
    auto start = std::chrono::steady_clock::now();
    while (poll(false) != poll_status_t::NEW_STATUS_MSG)
    {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);
        if (elapsed.count() >= static_cast<long>(timeout_ms))
        {
            return "";
        }
    }

#if defined(DEBUG)
    printf("STATUS: %s\n", last_message.c_str());
#endif
    return last_message;
}

bool write(const msg_t &msg)
{
    constexpr auto print_hex_nybble = [](uint8_t nybble)
    {
        constexpr char LUT[] = "0123456789ABCDEF";
        char c = LUT[nybble & 0xF];
        serial.write(c);
    };

    serial.print("can std ");

    // print id in big endian
    for (int i = sizeof(msg.id) * 2 - 1; i >= 0; --i)
    {
        print_hex_nybble((msg.id >> (i * 4)) & 0xF);
    }

    serial.print(" ");

    for (unsigned int i = 0; i < msg.len; ++i)
    {
        uint8_t v = msg.data[i];

        print_hex_nybble((v >> 4) & 0xF);
        print_hex_nybble(v & 0xF);
    }

    // require bitrate switching, required fdcan frame, disable remote frame
    serial.print(" BFr\n");

    // wait for "OK" from the mjcanfd
    std::string status = receive_status(1000);

    return (status == "OK");
}

bool read(msg_t &out, unsigned long timeout_ms)
{
    // wait for a message to be received, with timeout
    auto start = std::chrono::steady_clock::now();
    while (receive_queue.empty())
    {
        poll();

        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);
        if (elapsed.count() >= static_cast<long>(timeout_ms))
        {
            return false;
        }
    }

    out = receive_queue.front();
    receive_queue.pop();
    return true;
}

bool bus_on(void)
{
    serial.print("can on\n");

    auto response = receive_status();

    return response == "OK";
}
}; // namespace MJCanFD