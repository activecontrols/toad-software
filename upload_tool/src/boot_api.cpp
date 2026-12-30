#include "boot_api.h"
#include "prog_api.h"
#include "util.h"
#include <cstring>


static bool write_word(uint32_t x)
{
    uint8_t data[5] = {static_cast<uint8_t>((x >> 24) & 0xFF),
                       static_cast<uint8_t>((x >> 16) & 0xFF),
                       static_cast<uint8_t>((x >> 8) & 0xFF),
                       static_cast<uint8_t>(x & 0xFF)};

    data[4] = data[0] ^ data[1] ^ data[2] ^ data[3];

    return Prog_API::spi_transfer(data, nullptr, sizeof(data));
}

namespace Boot_API
{
// start-of-frame bytes
constexpr uint8_t MOSI_SOF = 0x5A;
constexpr uint8_t MISO_SOF = 0xA5;

constexpr uint8_t NULL_BYTE = 0x00;
constexpr uint8_t ACK = 0x79;
constexpr uint8_t NACK = 0x1F;

bool bank1_erase(void)
{
    static constexpr uint8_t command[3] = {MOSI_SOF, 0x44, 0xBB};

    ExitOnFail(Prog_API::spi_transfer(command, nullptr, sizeof(command)));

    ExitOnFail(Prog_API::get_ack());

    // AN[25] erase bank 1
    constexpr uint16_t n_pages = 0xFFFE;

    uint8_t mosi_data[3] = {(n_pages >> 8) & 0xFF, n_pages & 0xFF};

    mosi_data[2] = mosi_data[0] ^ mosi_data[1];

    ExitOnFail(Prog_API::spi_transfer(mosi_data, nullptr, sizeof(mosi_data)));

    // Wait for ACK or NACK
    ExitMsgOnFail(Prog_API::get_ack(),
                  "bank1_erase(): bootloader rejected bank erase with NACK");

    return true;
}

bool write_unprotect(void)
{
    static constexpr uint8_t command[3] = {MOSI_SOF, 0x73, 0x8C};

    ExitOnFail(Prog_API::spi_transfer(command, nullptr, sizeof(command)));

    ExitOnFail(Prog_API::get_ack());
    ExitOnFail(Prog_API::get_ack());

    return true;
}

bool sync_frame(void)
{
    uint8_t res = 0;
    ExitOnFail(Prog_API::spi_transfer(&MOSI_SOF, &res, sizeof(MOSI_SOF)));

    ExitOnFail(res == MISO_SOF);

    ExitOnFail(Prog_API::get_ack());

    return true;
}

bool write_memory(uint32_t addr, uint8_t *data, uint16_t len)
{
    ExitMsgOnFail(addr % 2 == 0,
                  "write_memory(): addr must be a multiple of 2");
    ExitMsgOnFail(len != 0, "write_memory(): len must be nonzero");
    ExitMsgOnFail(len <= 256,
                  "write_memory(): len must be no greater than 256 bytes");

    uint16_t byte_count_to_write = len;

    if (len % 2 != 0)
    {
        // pad with 1 byte so the data length is a multiple of 2 (RM[22])
        byte_count_to_write = len + 1;
    }

    constexpr uint8_t start_data[] = {MOSI_SOF, 0x31, 0xCE};

    ExitOnFail(Prog_API::spi_transfer(start_data, nullptr, sizeof(start_data)));

    ExitOnFail(Prog_API::get_ack());

    ExitOnFail(write_word(addr));

    ExitOnFail(Prog_API::get_ack());

    // maximum required length is (1 byte for length) + (up to 256 bytes data) +
    // (1 byte checksum) = 258 bytes
    uint8_t mosi_data[258];
    size_t put_idx = 0;
    memset(mosi_data, 0xFF, sizeof(mosi_data));

    mosi_data[put_idx++] =
        (byte_count_to_write -
         1); // first byte is 1 less than the number of bytes to write

    // next len bytes are the data
    memcpy(mosi_data + put_idx, data, len);
    put_idx += len;

    // last byte is checksum over all data
    uint8_t checksum = 0;
    for (uint16_t i = 0; i < put_idx; ++i)
    {
        checksum = (checksum ^ mosi_data[i]);
    }
    mosi_data[put_idx++] = checksum;

    ExitOnFail(Prog_API::spi_transfer(mosi_data, nullptr, put_idx));

    ExitOnFail(Prog_API::get_ack());
    return true;
}

bool read_memory(uint32_t addr, uint8_t *out, uint16_t len)
{
    ExitMsgOnFail(out != nullptr, "read_memory(): out must not be null");
    ExitMsgOnFail(len != 0, "read_memory(): len must be nonzero");
    ExitMsgOnFail(len <= 256,
                  "read_memory(): len must be no greater than 256 bytes");

    constexpr uint8_t start_bytes[] = {MOSI_SOF, 0x11, 0xEE};

    ExitOnFail(
        Prog_API::spi_transfer(start_bytes, nullptr, sizeof(start_bytes)));

    ExitOnFail(Prog_API::get_ack());

    ExitOnFail(write_word(addr));

    ExitOnFail(Prog_API::get_ack());

    uint8_t n = static_cast<uint8_t>(len - 1);
    uint8_t len_bytes[2] = {n, static_cast<uint8_t>(n ^ 0xFF)};

    ExitOnFail(Prog_API::spi_transfer(len_bytes, nullptr, sizeof(len_bytes)));

    ExitOnFail(Prog_API::get_ack());

    // Leading dummy synchronization byte before clocked read data
    uint8_t sync_byte = 0x00;
    ExitOnFail(Prog_API::spi_transfer(&sync_byte, nullptr, sizeof(sync_byte)));

    uint8_t dummy[256] = {};
    ExitOnFail(Prog_API::spi_transfer(dummy, out, len));

    return true;
}

bool get_commands(uint8_t &version, std::vector<uint8_t> &commands)
{
    constexpr uint8_t start_bytes[] = {MOSI_SOF, 0x00, 0xFF};

    ExitOnFail(
        Prog_API::spi_transfer(start_bytes, nullptr, sizeof(start_bytes)));

    ExitOnFail(Prog_API::get_ack());

    // Dummy byte followed by N (number of bytes to follow minus 1)
    uint8_t hdr_mosi[2] = {0x00, 0x00};
    uint8_t hdr_miso[2] = {};
    ExitOnFail(Prog_API::spi_transfer(hdr_mosi, hdr_miso, sizeof(hdr_mosi)));

    uint8_t n = hdr_miso[1];
    size_t payload_len = static_cast<size_t>(n) + 1;

    std::vector<uint8_t> dummy(payload_len, 0x00);
    std::vector<uint8_t> payload(payload_len, 0x00);
    ExitOnFail(
        Prog_API::spi_transfer(dummy.data(), payload.data(), payload_len));

    ExitOnFail(Prog_API::get_ack());

    version = payload[0];
    commands.assign(payload.begin() + 1, payload.end());

    return true;
}

} // namespace Boot_API
