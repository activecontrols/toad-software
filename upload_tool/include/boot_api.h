#pragma once

#include <cstdint>
#include <vector>

/*
Bootloader API
*/
namespace Boot_API
{
bool bank1_erase(void);
bool write_unprotect(void);
bool sync_frame(void);

// AN[22] - addr must be 16-bit aligned
// len does not need to be a multiple of 16 bytes - will be automatically padded
// len must be no greater than 256 bytes
bool write_memory(uint32_t addr, uint8_t *data, uint16_t len);

// len must be nonzero and no greater than 256 bytes
bool read_memory(uint32_t addr, uint8_t *out, uint16_t len);

// Get command - get a list of commands supported by the bootloader
bool get_commands(uint8_t &version, std::vector<uint8_t> &commands);
} // namespace Boot_API