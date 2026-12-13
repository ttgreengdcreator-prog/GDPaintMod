#pragma once
// Xuất các mode có nét vẽ thành PNG + pack.json. Không phụ thuộc Geode.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include "Config.hpp"
#include "Document.hpp"
#include "PngWriter.hpp"

namespace painter {

struct ExportResult {
    int written = 0;
    std::string error;
};

inline ExportResult exportPack(const Document& doc, const std::filesystem::path& dir,
                               int size, const std::string& packName) {
    ExportResult res;
    if (size < 1 || size > 4096) {
        res.error = "bad export size";
        return res;
    }

    bool any = false;
    for (int m = 0; m < MODE_COUNT; ++m)
        if (!doc.layers[m].empty()) any = true;
    if (!any) {
        res.error = "nothing painted";
        return res;
    }

    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec) {
        res.error = "cannot create export folder";
        return res;
    }

    std::string frames;
    for (int m = 0; m < MODE_COUNT; ++m) {
        const Layer& layer = doc.layers[m];
        if (layer.empty()) continue;
        const std::string file = std::string(FRAME_NAMES[m]) + ".png";
        const auto px = layer.scaled(size);
        if (!png::writeFile(dir / file, px.data(), uint32_t(size), uint32_t(size))) {
            res.error = "write failed: " + file;
            return res;
        }
        if (res.written > 0) frames += ",\n";
        frames += "    {\"mode\": \"" + std::string(MODE_LABELS[m]) + "\", \"file\": \"" + file + "\"}";
        ++res.written;
    }

    std::ofstream manifest(dir / "pack.json");
    manifest << "{\n  \"name\": \"" << packName << "\",\n  \"size\": " << size
             << ",\n  \"frames\": [\n" << frames << "\n  ]\n}\n";
    if (!manifest) res.error = "cannot write pack.json";
    return res;
}

}  // namespace painter
