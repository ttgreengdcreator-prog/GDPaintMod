#pragma once
// Bộ ghi PNG RGBA 8-bit tối giản, không nén, không phụ thuộc thư viện ngoài.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

namespace painter::png {

inline uint32_t crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

inline uint32_t adler32(const uint8_t* data, size_t len) {
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < len; ++i) {
        a = (a + data[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

inline void put32(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back(uint8_t(v >> 24));
    out.push_back(uint8_t(v >> 16));
    out.push_back(uint8_t(v >> 8));
    out.push_back(uint8_t(v));
}

inline void putChunk(std::vector<uint8_t>& out, const char (&type)[5], const std::vector<uint8_t>& data) {
    put32(out, uint32_t(data.size()));
    std::vector<uint8_t> body;
    body.reserve(4 + data.size());
    for (int i = 0; i < 4; ++i) body.push_back(uint8_t(type[i]));
    body.insert(body.end(), data.begin(), data.end());
    out.insert(out.end(), body.begin(), body.end());
    put32(out, crc32(body.data(), body.size()));
}

inline std::vector<uint8_t> encodeRGBA(const uint8_t* rgba, uint32_t w, uint32_t h) {
    const size_t stride = size_t(w) * 4;
    std::vector<uint8_t> raw;
    raw.reserve((stride + 1) * h);
    for (uint32_t y = 0; y < h; ++y) {
        raw.push_back(0);  // filter type: none
        raw.insert(raw.end(), rgba + y * stride, rgba + (y + 1) * stride);
    }

    // zlib: header + stored deflate blocks + adler32
    std::vector<uint8_t> z = {0x78, 0x01};
    size_t pos = 0;
    do {
        const size_t n = std::min<size_t>(65535, raw.size() - pos);
        const bool last = (pos + n == raw.size());
        const uint16_t len = uint16_t(n);
        const uint16_t nlen = uint16_t(~len);
        z.push_back(last ? 1 : 0);
        z.push_back(uint8_t(len));
        z.push_back(uint8_t(len >> 8));
        z.push_back(uint8_t(nlen));
        z.push_back(uint8_t(nlen >> 8));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
        pos += n;
    } while (pos < raw.size());
    put32(z, adler32(raw.data(), raw.size()));

    std::vector<uint8_t> file = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::vector<uint8_t> ihdr;
    put32(ihdr, w);
    put32(ihdr, h);
    const uint8_t fmt[5] = {8, 6, 0, 0, 0};  // depth 8, RGBA, compression 0, filter 0, interlace 0
    ihdr.insert(ihdr.end(), fmt, fmt + 5);
    putChunk(file, "IHDR", ihdr);
    putChunk(file, "IDAT", z);
    putChunk(file, "IEND", {});
    return file;
}

inline bool writeFile(const std::filesystem::path& path, const uint8_t* rgba, uint32_t w, uint32_t h) {
    const auto bytes = encodeRGBA(rgba, w, h);
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    return static_cast<bool>(f);
}

}  // namespace painter::png
