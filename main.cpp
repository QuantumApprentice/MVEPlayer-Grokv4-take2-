// main.cpp
#include "mve_decoder.h"

#include <iostream>
#include <iomanip>  // For hex output
#include <fstream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <mve_file_path>" << std::endl;
        return 1;
    }

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) {
        std::cerr << "Error: Could not open file " << argv[1] << std::endl;
        return 1;
    }

    try {
        // Read and verify header (20 bytes)
        std::string header_str(20, '\0');
        file.read(&header_str[0], 20);
        if (header_str != "Interplay MVE File\x1A\x00") {
            throw std::runtime_error("Invalid MVE file header");
        }

        // Read and verify/skip the 6-byte parameters (3 words: 001a 0100 1133 LE)
        std::vector<uint8_t> params(6);
        read_bytes(file, params, 6);
        // Optional: Verify if (params == {0x1A, 0x00, 0x00, 0x01, 0x33, 0x11}) but skip for now

        // Find the video init chunk (type 0x0002)
        std::vector<uint8_t> init_chunk_data;
        bool found = false;
        while (file) {
            uint16_t chunk_size;
            file.read(reinterpret_cast<char*>(&chunk_size), sizeof(uint16_t));  // Direct read for simplicity
            if (file.eof()) break;
            if (!file) throw std::runtime_error("Failed to read chunk size");

            // Since read_u16_le uses istream, but to handle direct:
            chunk_size = (static_cast<uint16_t>(reinterpret_cast<uint8_t*>(&chunk_size)[0]) |
                          (static_cast<uint16_t>(reinterpret_cast<uint8_t*>(&chunk_size)[1]) << 8));  // LE fix if needed, but on LE system ok

            uint16_t chunk_type = read_u16_le(file);

            std::vector<uint8_t> chunk_data(chunk_size);
            read_bytes(file, chunk_data, chunk_size);

            if (chunk_type == 0x0002) {
                init_chunk_data = std::move(chunk_data);
                found = true;
                break;  // Assuming first one; process only this for now
            }
        }

        if (!found) {
            throw std::runtime_error("Video init chunk (type 0x0002) not found in file");
        }

        VideoInitResult result = process_video_init_chunk(init_chunk_data);

        std::cout << "Video Initialization Results:" << std::endl;
        std::cout << "Width: " << result.width << std::endl;
        std::cout << "Height: " << result.height << std::endl;
        std::cout << "Buffer Count: " << result.buffer_count << std::endl;
        std::cout << "True Color: " << (result.true_color ? "Yes" : "No") << std::endl;
        std::cout << "Video Flags: " << result.video_flags << std::endl;
        std::cout << "Palette Size: " << result.palette.size() << std::endl;
        if (!result.palette.empty()) {
            std::cout << "First Palette Entry: R=" << static_cast<int>(result.palette[0].r)
                      << ", G=" << static_cast<int>(result.palette[0].g)
                      << ", B=" << static_cast<int>(result.palette[0].b) << std::endl;
            std::cout << "Last Palette Entry: R=" << static_cast<int>(result.palette.back().r)
                      << ", G=" << static_cast<int>(result.palette.back().g)
                      << ", B=" << static_cast<int>(result.palette.back().b) << std::endl;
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