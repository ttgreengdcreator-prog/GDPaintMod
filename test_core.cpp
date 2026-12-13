// Test phần lõi (không cần Geode). Chạy:
//   g++ -std=c++17 -Wall -Wextra tests/test_core.cpp -o test_core && ./test_core
#include "../src/core/Exporter.hpp"

#include <cstdio>
#include <filesystem>

using namespace painter;

static int failures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);                  \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

int main() {
    // 1. Pixel brush vẽ đường liền mạch, chỉ ảnh hưởng mode được chọn
    {
        Document d;
        d.targets[CUBE] = true;
        d.brush = Brush::Pixel;
        d.brushSize = 1;
        d.color = {255, 0, 0, 255};
        d.beginStroke();
        d.strokeTo(5, 5);
        d.strokeTo(5, 40);
        d.endStroke();
        for (int y = 5; y <= 40; ++y) {
            const Rgba c = d.layers[CUBE].get(5, y);
            CHECK(c.r == 255 && c.a == 255);
        }
        CHECK(d.layers[UFO].empty());
    }

    // 2. Nhiều mode cùng lúc với round brush
    {
        Document d;
        d.targets[CUBE] = d.targets[UFO] = true;
        d.brush = Brush::Round;
        d.brushSize = 10;
        d.color = {0, 128, 255, 255};
        d.beginStroke();
        d.strokeTo(60, 60);
        d.endStroke();
        CHECK(d.layers[CUBE].get(60, 60).a == 255);
        CHECK(d.layers[UFO].get(60, 60).a == 255);
        CHECK(d.layers[UFO].get(60, 60).g == 128);
        CHECK(d.layers[SHIP].empty());
        CHECK(d.layers[CUBE].get(66, 60).a == 0);  // ngoài bán kính 5
    }

    // 3. Soft brush có viền mờ
    {
        Document d;
        d.targets[WAVE] = true;
        d.brush = Brush::Soft;
        d.brushSize = 10;
        d.color = {255, 255, 255, 255};
        d.beginStroke();
        d.strokeTo(60, 60);
        d.endStroke();
        const Rgba center = d.layers[WAVE].get(60, 60);
        const Rgba edge = d.layers[WAVE].get(64, 60);
        CHECK(center.a == 255);
        CHECK(edge.a > 0 && edge.a < 255);
    }

    // 4. Tẩy + undo/redo
    {
        Document d;
        d.targets[CUBE] = true;
        d.brush = Brush::Round;
        d.brushSize = 6;
        d.color = {10, 20, 30, 255};
        d.beginStroke();
        d.strokeTo(30, 30);
        d.endStroke();
        CHECK(d.layers[CUBE].get(30, 30).a == 255);

        d.brush = Brush::Erase;
        d.beginStroke();
        d.strokeTo(30, 30);
        d.endStroke();
        CHECK(d.layers[CUBE].get(30, 30).a == 0);

        d.undo();
        CHECK(d.layers[CUBE].get(30, 30).a == 255);
        d.undo();
        CHECK(d.layers[CUBE].empty());
        d.redo();
        CHECK(d.layers[CUBE].get(30, 30).a == 255);
    }

    // 5. Không target thì không vẽ, không tạo undo
    {
        Document d;
        d.beginStroke();
        d.strokeTo(10, 10);
        d.endStroke();
        CHECK(!d.canUndo());
        CHECK(d.layers[CUBE].empty());
    }

    // 6. Xuất pack
    {
        Document d;
        d.targets[CUBE] = d.targets[SWING] = true;
        d.brush = Brush::Pixel;
        d.brushSize = 1;
        d.color = {255, 0, 0, 255};
        d.beginStroke();
        d.strokeTo(10, 10);
        d.endStroke();

        const auto dir = std::filesystem::temp_directory_path() / "gdpainter_test" / "pack";
        std::filesystem::remove_all(dir);
        const auto res = exportPack(d, dir, 128, "test");
        CHECK(res.error.empty());
        CHECK(res.written == 2);
        CHECK(std::filesystem::exists(dir / "player_01.png"));
        CHECK(std::filesystem::exists(dir / "swing_01.png"));
        CHECK(!std::filesystem::exists(dir / "ship_01.png"));
        CHECK(std::filesystem::exists(dir / "pack.json"));
        std::printf("exported to %s\n", dir.string().c_str());

        Document empty;
        CHECK(!exportPack(empty, dir, 128, "x").error.empty());
    }

    std::printf(failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
