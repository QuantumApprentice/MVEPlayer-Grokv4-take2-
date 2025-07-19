#include "mve_decoder.h"

#include <stdexcept>
#include <sstream>
#include <iostream>
#include <iomanip>

uint16_t read_u16_le(std::istream& is) {
    uint8_t b0, b1;
    if (!is.read(reinterpret_cast<char*>(&b0), 1) || !is.read(reinterpret_cast<char*>(&b1), 1)) {
        throw std::runtime_error("Unexpected EOF in read_u16_le");
    }
    return static_cast<uint16_t>(b0) | (static_cast<uint16_t>(b1) << 8);
}

uint32_t read_u32_le(std::istream& is) {
    uint16_t low = read_u16_le(is);
    uint16_t high = read_u16_le(is);
    return static_cast<uint32_t>(low) | (static_cast<uint32_t>(high) << 16);
}

void read_bytes(std::istream& is, std::vector<uint8_t>& buf, size_t n) {
    buf.resize(n);
    is.read(reinterpret_cast<char*>(buf.data()), n);
    std::streamsize read_count = is.gcount();
    if (read_count != static_cast<std::streamsize>(n)) {
        std::ostringstream oss;
        oss << "Unexpected EOF in read_bytes: requested " << n << ", read " << read_count;
        throw std::runtime_error(oss.str());
    }
}

VideoInitResult process_video_init_chunk(const std::vector<uint8_t>& chunk_data) {
    std::istringstream iss(std::string(chunk_data.begin(), chunk_data.end()));
    VideoInitResult result;

    size_t processed = 0;
    while (processed < chunk_data.size()) {
        uint32_t op_length = read_u32_le(iss);
        if (op_length < 2) {
            throw std::runtime_error("Invalid opcode length");
        }
        uint8_t op_type = static_cast<uint8_t>(iss.get());
        uint8_t op_ver = static_cast<uint8_t>(iss.get());
        size_t data_size = op_length - 2;
        processed += 4 + op_length;  // Track total processed (for validation).

        // Debug print for opcode details
        std::cout << "Opcode: 0x" << std::hex << static_cast<int>(op_type)
                  << ", Version: " << static_cast<int>(op_ver)
                  << ", Length: " << op_length << std::dec << std::endl;

        std::vector<uint8_t> op_data;
        read_bytes(iss, op_data, data_size);

        std::istringstream op_iss(std::string(op_data.begin(), op_data.end()));

        switch (op_type) {
            case 0x0A: {  // Initialize Video Mode
                if (data_size != 6) throw std::runtime_error("Invalid data size for 0x0A");
                uint16_t x_res = read_u16_le(op_iss);
                uint16_t y_res = read_u16_le(op_iss);
                result.video_flags = read_u16_le(op_iss);
                // Doc: Flags historical; we store but ignore for now.
                // Could set width/height here, but 0x05 overrides.
                break;
            }
            case 0x05: {  // Initialize Video Buffer(s)
                if (op_ver == 0) {
                    if (data_size != 4) throw std::runtime_error("Invalid data size for 0x05 v0");
                    result.width = read_u16_le(op_iss);
                    result.height = read_u16_le(op_iss);
                } else if (op_ver == 1) {
                    if (data_size != 6) throw std::runtime_error("Invalid data size for 0x05 v1");
                    result.width = read_u16_le(op_iss);
                    result.height = read_u16_le(op_iss);
                    result.buffer_count = read_u16_le(op_iss);
                } else if (op_ver == 2) {
                    if (data_size != 8) throw std::runtime_error("Invalid data size for 0x05 v2");
                    result.width = read_u16_le(op_iss);
                    result.height = read_u16_le(op_iss);
                    result.buffer_count = read_u16_le(op_iss);
                    result.true_color = (read_u16_le(op_iss) != 0);
                } else {
                    throw std::runtime_error("Unsupported version for 0x05");
                }
                // Buffer size would be 2 * width * height * buffer_count bytes (16-bit per pixel?),
                // but we don't allocate; just store params.
                break;
            }
            case 0x0C: {  // Set Palette
                if (data_size < 4) throw std::runtime_error("Invalid data size for 0x0C");
                uint16_t pal_start = read_u16_le(op_iss);
                uint16_t pal_count = read_u16_le(op_iss);
                size_t expected_rgb_size = pal_count * 3;
                if (data_size != 4 + expected_rgb_size) throw std::runtime_error("Palette data mismatch");
                if (pal_start + pal_count > 256) throw std::runtime_error("Palette overflow");
                result.palette.resize(256);  // Fixed size for simplicity.
                for (uint16_t i = 0; i < pal_count; ++i) {
                    uint8_t r = static_cast<uint8_t>(op_iss.get());
                    uint8_t g = static_cast<uint8_t>(op_iss.get());
                    uint8_t b = static_cast<uint8_t>(op_iss.get());
                    result.palette[pal_start + i] = {r, g, b};
                }
                break;
            }
            case 0x15: {  // Unknown
                if (data_size != 4) throw std::runtime_error("Invalid data size for 0x15");
                result.unknown_0x15_data = op_data;  // Store raw.
                break;
            }
            default: {
                // Skip unknown opcodes (as per doc, for robustness).
                break;
            }
        }
    }

    if (processed != chunk_data.size()) {
        throw std::runtime_error("Chunk data not fully processed");
    }

    return result;
}