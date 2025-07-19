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
        // Compute and print file size for diagnosis
        std::streampos original_pos = file.tellg();
        file.seekg(0, std::ios::end);
        std::streampos file_size = file.tellg();
        file.seekg(original_pos, std::ios::beg);
        file.clear();  // Clear any EOF/fail flags after seeking to end
        std::cout << "File size: " << file_size << " bytes" << std::endl;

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
        std::cout << "Header matched successfully." << std::endl;
        std::cout << "Position after header: " << file.tellg() << std::endl;

        // Read and skip the 6-byte parameters (3 words: 001a 0100 1133)
        std::vector<uint8_t> params(6);
        read_bytes(file, params, 6);
        std::cout << "Params read successfully." << std::endl;
        std::cout << "Position after params: " << file.tellg() << std::endl;

        // Find the video init chunk (type 0x0002)
        std::vector<uint8_t> init_chunk_data;
        bool found = false;
        while (true) {
            uint8_t size_b0, size_b1;
            file.read(reinterpret_cast<char*>(&size_b0), 1);
            file.read(reinterpret_cast<char*>(&size_b1), 1);
            if (!file) throw std::runtime_error("Failed to read chunk size bytes");
            uint16_t chunk_size = size_b0 | (static_cast<uint16_t>(size_b1) << 8);
            std::cout << "Chunk size bytes: 0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(size_b0)
                      << " 0x" << std::setw(2) << std::setfill('0') << static_cast<int>(size_b1) << std::dec << std::endl;

            uint8_t type_b0, type_b1;
            file.read(reinterpret_cast<char*>(&type_b0), 1);
            file.read(reinterpret_cast<char*>(&type_b1), 1);
            if (!file) throw std::runtime_error("Failed to read chunk type bytes");
            uint16_t chunk_type = type_b0 | (static_cast<uint16_t>(type_b1) << 8);
            std::cout << "Chunk type bytes: 0x" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(type_b0)
                      << " 0x" << std::setw(2) << std::setfill('0') << static_cast<int>(type_b1) << std::dec << std::endl;

            std::cout << "Found chunk - size: " << chunk_size << ", type: 0x" << std::hex << chunk_type << std::dec << std::endl;
            std::cout << "Position before reading chunk data: " << file.tellg() << std::endl;

            std::vector<uint8_t> chunk_data(chunk_size);
            file.read(reinterpret_cast<char*>(chunk_data.data()), chunk_size);
            std::streamsize read_count = file.gcount();
            if (read_count != static_cast<std::streamsize>(chunk_size)) {
                std::ostringstream oss;
                oss << "Unexpected EOF in chunk data read: requested " << chunk_size << ", read " << read_count;
                throw std::runtime_error(oss.str());
            }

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