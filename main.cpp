#include "mve_decoder.h"

#include <iostream>
#include <iomanip>  // For hex output
#include <fstream>
#include <string>
#include <algorithm>  // For std::equal
#include <sstream>    // For std::ostringstream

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
        std::vector<uint8_t> header(20);
        file.read(reinterpret_cast<char*>(header.data()), 20);
        if (file.gcount() != 20) {
            throw std::runtime_error("Failed to read full header: file too short or read error");
        }

        const uint8_t expected_header[20] = {
            'I', 'n', 't', 'e', 'r', 'p', 'l', 'a', 'y', ' ',
            'M', 'V', 'E', ' ', 'F', 'i', 'l', 'e', 0x1A, 0x00
        };

        if (!std::equal(header.begin(), header.end(), expected_header)) {
            // Print hex dump for debug
            std::cerr << "Read header hex dump: ";
            for (uint8_t byte : header) {
                std::cerr << "0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte) << " ";
            }
            std::cerr << std::dec << std::endl;
            throw std::runtime_error("Invalid MVE file header");
        }

        // Read and skip the 6-byte parameters (3 words: 001a 0100 1133)
        std::vector<uint8_t> params(6);
        read_bytes(file, params, 6);

        // Loop through all chunks in the file
        while (true) {
            // Read chunk size; break on failure/EOF
            uint16_t chunk_size;
            try {
                chunk_size = read_u16_le(file);
            } catch (...) {
                break;  // End of file reached
            }
            uint16_t chunk_type = read_u16_le(file);

            std::cout << "Found chunk - size: " << chunk_size << ", type: 0x" << std::hex << chunk_type << std::dec << std::endl;

            std::vector<uint8_t> chunk_data(chunk_size);
            read_bytes(file, chunk_data, chunk_size);

            // Process if it's the video init chunk (type 0x0002); can add other handlers later
            if (chunk_type == 0x0002) {
                VideoInitResult result = process_video_init_chunk(chunk_data);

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
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}