// mve_decoder.h
#ifndef MVE_DECODER_H
    #define MVE_DECODER_H
    
    #include <cstdint>
    #include <vector>
    #include <istream>
    
    struct RGB {
        uint8_t r, g, b;
    };
    
    struct VideoInitResult {
        uint16_t width = 0;
        uint16_t height = 0;
        uint16_t buffer_count = 1;  // Default 1 if not set.
        bool true_color = false;
        std::vector<RGB> palette;  // Up to 256 entries.
        uint16_t video_flags = 0;  // From opcode 0x0A.
        std::vector<uint8_t> unknown_0x15_data;  // 4 bytes if present.
    };
    
    uint16_t read_u16_le(std::istream& is);
    uint32_t read_u32_le(std::istream& is);
    void read_bytes(std::istream& is, std::vector<uint8_t>& buf, size_t n);
    
    VideoInitResult process_video_init_chunk(const std::vector<uint8_t>& chunk_data);
    
    #endif  // MVE_DECODER_H