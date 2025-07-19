#ifndef MVE_DECODER_H
    #define MVE_DECODER_H
    
    #include <cstdint>
    #include <vector>
    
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
    
    VideoInitResult process_video_init_chunk(const std::vector<uint8_t>& chunk_data);
    
    #endif  // MVE_DECODER_H