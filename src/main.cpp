#include <unicorn/unicorn.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

namespace {
constexpr std::uint64_t kPageSize = 0x1000;

bool parse_number(const std::string& text, std::uint64_t& value) {
    try {
        std::size_t used = 0;
        value = std::stoull(text, &used, 0);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

void print_usage(const char* program) {
    std::cerr << "Usage: " << program
              << " <firmware.bin> --base <address> [--entry <address>] [--steps <count>]\n";
}
}

int main(int argc, char** argv) {
    if (argc < 4) {
        print_usage(argv[0]);
        return 2;
    }

    const std::string firmware_path = argv[1];
    std::uint64_t base = 0;
    std::uint64_t entry = 0;
    std::uint64_t steps = 1000;
    bool have_base = false;

    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if ((arg == "--base" || arg == "--entry" || arg == "--steps") && i + 1 >= argc) {
            print_usage(argv[0]);
            return 2;
        }

        std::uint64_t parsed = 0;
        if (arg == "--base") {
            if (!parse_number(argv[++i], base)) {
                std::cerr << "Invalid base address.\n";
                return 2;
            }
            have_base = true;
        } else if (arg == "--entry") {
            if (!parse_number(argv[++i], entry)) {
                std::cerr << "Invalid entry address.\n";
                return 2;
            }
        } else if (arg == "--steps") {
            if (!parse_number(argv[++i], steps) || steps == 0) {
                std::cerr << "Invalid instruction limit.\n";
                return 2;
            }
        } else {
            print_usage(argv[0]);
            return 2;
        }
    }

    if (!have_base) {
        std::cerr << "A load address is required; the SGH-A777 memory map is not yet established.\n";
        return 2;
    }
    if (entry == 0) {
        entry = base;
    }

    std::ifstream input(firmware_path, std::ios::binary);
    if (!input) {
        std::cerr << "Could not open firmware: " << firmware_path << '\n';
        return 1;
    }
    std::vector<std::uint8_t> firmware(
        std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    if (firmware.empty()) {
        std::cerr << "Firmware image is empty.\n";
        return 1;
    }

    const std::uint64_t map_base = base & ~(kPageSize - 1);
    const std::uint64_t offset = base - map_base;
    const std::uint64_t map_size = (offset + firmware.size() + kPageSize - 1) & ~(kPageSize - 1);
    if (map_size == 0 || map_base + map_size > (std::uint64_t{1} << 32) ||
        entry >= (std::uint64_t{1} << 32)) {
        std::cerr << "Firmware mapping is outside the 32-bit ARM address space.\n";
        return 1;
    }

    uc_engine* uc = nullptr;
    uc_err error = uc_open(UC_ARCH_ARM, UC_MODE_ARM | UC_MODE_LITTLE_ENDIAN, &uc);
    if (error != UC_ERR_OK) {
        std::cerr << "uc_open: " << uc_strerror(error) << '\n';
        return 1;
    }

    error = uc_ctl_set_cpu_model(uc, UC_CPU_ARM_926);
    if (error == UC_ERR_OK) {
        error = uc_mem_map(uc, map_base, map_size, UC_PROT_ALL);
    }
    if (error == UC_ERR_OK) {
        error = uc_mem_write(uc, base, firmware.data(), firmware.size());
    }

    if (error != UC_ERR_OK) {
        std::cerr << "Memory/CPU setup: " << uc_strerror(error) << '\n';
        uc_close(uc);
        return 1;
    }

    std::cout << "A777EMU boot probe 0.1.0\n"
              << "CPU: ARM926EJ-S (Unicorn ARM926 model)\n"
              << "Image: " << firmware_path << " (" << firmware.size() << " bytes)\n"
              << "Load address: 0x" << std::hex << base
              << " | Entry: 0x" << entry << std::dec << '\n'
              << "Instruction limit: " << steps << '\n'
              << "Note: only the firmware image is mapped; RAM and device regions are not implemented yet.\n";

    error = uc_emu_start(uc, entry, std::numeric_limits<std::uint32_t>::max(), 0, steps);

    std::uint32_t pc = 0;
    const uc_err read_error = uc_reg_read(uc, UC_ARM_REG_PC, &pc);
    if (read_error == UC_ERR_OK) {
        std::cout << "Stopped at PC=0x" << std::hex << pc << std::dec << '\n';
    }
    if (error != UC_ERR_OK) {
        std::cout << "Execution stopped: " << uc_strerror(error) << '\n';
    } else {
        std::cout << "Execution stopped at the configured instruction limit or end address.\n";
    }

    uc_close(uc);
    return 0;
}
