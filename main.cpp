#include "mve_decoder.h"

#include <iostream>
#include <iomanip>  // For hex output

int main() {
    // Hardcoded synthetic sample chunk data (without chunk length/type headers).
    // Based on typical video init opcodes from documentation:
    // - Opcode 0x0A (ver 0): 640x480, flags 0
    // - Opcode 0x05 (ver 2): 640x480, count 1, true_color false
    // - Opcode 0x0C (ver 0): Palette start 0, count 2, entries red (255,0,0) and green (0,255,0)
    // - Opcode 0x15 (ver 0): Unknown data {0x01,0x02,0x03,0x04}
    std::vector<uint8_t> chunk_data = {
        0x08, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x80, 0x02, 0xE0, 0x01, 0x00, 0x00,  // Opcode 0x0A
        0x0A, 0x00, 0x00, 0x00, 0x05, 0x02, 0x80, 0x02, 0xE0, 0x01, 0x01, 0x00, 0x00, 0x00,  // Opcode 0x05
        0x0C, 0x00, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x00, 0x02, 0x00, 0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00,  // Opcode 0x0C
        0x06, 0x00, 0x00, 0x00, 0x15, 0x00, 0x01, 0x02, 0x03, 0x04  // Opcode 0x15
    };

    try {
        VideoInitResult result = process_video_init_chunk(chunk_data);

        std::cout << "Video Initialization Results:" << std::endl;
        std::cout << "Width: " << result.width << std::endl;
        std::cout << "Height: " << result.height << std::endl;
        std::cout << "Buffer Count: " << result.buffer_count << std::endl;
        std::cout << "True Color: " << (result.true_color ? "Yes" : "No") << std::endl;
        std::cout << "Video Flags: " << result.video_flags << std::endl;
        std::cout << "Palette Entries (first 2 shown, others default zeroed):" << std::endl;
        for (size_t i = 0; i < 2; ++i) {
            std::cout << "  Index " << i << ": R=" << static_cast<int>(result.palette[i].r)
                      << ", G=" << static_cast<int>(result.palette[i].g)
                      << ", B=" << static_cast<int>(result.palette[i].b) << std::endl;
        }
        std::cout << "Unknown 0x15 Data: ";
        for (uint8_t byte : result.unknown_0x15_data) {
            std::cout << "0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte) << " ";
        }
        std::cout << std::dec << std::endl;  // Reset to decimal.
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}