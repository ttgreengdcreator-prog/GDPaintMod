#pragma once
// Lõi vẽ, KHÔNG phụ thuộc Geode/cocos2d nên test được độc lập.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <vector>

namespace painter {

constexpr int CANVAS_SIZE = 128;  // độ phân giải vẽ
constexpr int MODE_COUNT = 8;
constexpr size_t MAX_UNDO = 40;

enum ModeId : int { CUBE = 0, SHIP, BALL, UFO, WAVE, ROBOT, SPIDER, SWING };

enum class Brush { Pixel, Round, Soft, Erase };

struct Rgba {
    uint8_t r = 0, g = 0, b = 0, a = 0;
};

inline uint8_t clampByte(float v) {
    return static_cast<uint8_t>(std::clamp(v, 0.f, 255.f) + 0.5f);
}

// Một layer = một icon. RGBA, alpha thẳng (không premultiplied).
class Layer {
public:
    using Pixels = std::vector<uint8_t>;

    Layer() : m_px(size_t(CANVAS_SIZE) * CANVAS_SIZE * 4, 0) {}

    static bool inside(int x, int y) {
        return x >= 0 && y >= 0 && x < CANVAS_SIZE && y < CANVAS_SIZE;
    }

    Rgba get(int x, int y) const {
        const uint8_t* p = &m_px[index(x, y)];
        return Rgba{p[0], p[1], p[2], p[3]};
    }

    void set(int x, int y, Rgba c) {
        uint8_t* p = &m_px[index(x, y)];
        p[0] = c.r; p[1] = c.g; p[2] = c.b; p[3] = c.a;
    }

    // Alpha-composite src lên pixel. k nhân với alpha của src (0..1).
    void blend(int x, int y, Rgba src, float k) {
        uint8_t* p = &m_px[index(x, y)];
        const float sa = (src.a / 255.f) * k;
        if (sa <= 0.f) return;
        const float da = p[3] / 255.f;
        const float oa = sa + da * (1.f - sa);  // > 0 vì sa > 0
        const uint8_t sc[3] = {src.r, src.g, src.b};
        for (int c = 0; c < 3; ++c)
            p[c] = clampByte((sc[c] * sa + p[c] * da * (1.f - sa)) / oa);
        p[3] = clampByte(oa * 255.f);
    }

    // Tẩy: giảm alpha theo k (1 = xóa hẳn).
    void erase(int x, int y, float k) {
        uint8_t* p = &m_px[index(x, y)];
        p[3] = clampByte(p[3] * (1.f - k));
    }

    void clear() { std::fill(m_px.begin(), m_px.end(), uint8_t(0)); }

    bool empty() const {
        for (size_t i = 3; i < m_px.size(); i += 4)
            if (m_px[i] != 0) return false;
        return true;
    }

    // Ảnh RGBA opaque để hiển thị: nền ô vuông xám để thấy vùng trong suốt.
    Pixels preview() const {
        Pixels out(m_px.size());
        for (int y = 0; y < CANVAS_SIZE; ++y)
            for (int x = 0; x < CANVAS_SIZE; ++x) {
                const size_t i = index(x, y);
                const float bg = (((x / 8) + (y / 8)) % 2 == 0) ? 200.f : 140.f;
                const float a = m_px[i + 3] / 255.f;
                for (size_t c = 0; c < 3; ++c)
                    out[i + c] = clampByte(m_px[i + c] * a + bg * (1.f - a));
                out[i + 3] = 255;
            }
        return out;
    }

    // Scale nearest-neighbour về size x size để xuất file.
    Pixels scaled(int size) const {
        Pixels out(size_t(size) * size * 4);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                const size_t src = index(x * CANVAS_SIZE / size, y * CANVAS_SIZE / size);
                const size_t dst = (size_t(y) * size + size_t(x)) * 4;
                std::copy_n(&m_px[src], 4, &out[dst]);
            }
        return out;
    }

private:
    static size_t index(int x, int y) {
        return (size_t(y) * CANVAS_SIZE + size_t(x)) * 4;
    }
    Pixels m_px;
};

class Document {
public:
    using Snapshot = std::array<Layer, MODE_COUNT>;

    Snapshot layers;
    std::array<bool, MODE_COUNT> targets{};  // mode nào nhận nét vẽ
    int view = CUBE;                         // mode đang hiển thị trên canvas
    Brush brush = Brush::Pixel;
    int brushSize = 4;
    Rgba color{255, 255, 255, 255};

    bool hasTarget() const {
        return std::any_of(targets.begin(), targets.end(), [](bool b) { return b; });
    }
    int targetCount() const {
        return int(std::count(targets.begin(), targets.end(), true));
    }

    void beginStroke() {
        m_active = hasTarget();
        m_hasLast = false;
        if (m_active) pushUndo();
    }

    void strokeTo(int x, int y) {
        if (!m_active) return;
        if (!m_hasLast) {
            stampAll(x, y);
        } else {
            // Nội suy giữa hai điểm để nét vẽ nhanh không bị đứt.
            const float dx = float(x - m_lastX), dy = float(y - m_lastY);
            const float len = std::sqrt(dx * dx + dy * dy);
            const float spacing = std::max(1.f, brushSize / 4.f);
            const int steps = std::max(1, int(std::ceil(len / spacing)));
            for (int i = 1; i <= steps; ++i) {
                const float t = float(i) / float(steps);
                stampAll(int(std::lround(m_lastX + dx * t)), int(std::lround(m_lastY + dy * t)));
            }
        }
        m_lastX = x;
        m_lastY = y;
        m_hasLast = true;
    }

    void endStroke() {
        m_active = false;
        m_hasLast = false;
    }

    bool canUndo() const { return !m_undo.empty(); }
    bool canRedo() const { return !m_redo.empty(); }

    void undo() {
        if (m_undo.empty()) return;
        m_redo.push_back(layers);
        layers = m_undo.back();
        m_undo.pop_back();
    }

    void redo() {
        if (m_redo.empty()) return;
        m_undo.push_back(layers);
        layers = m_redo.back();
        m_redo.pop_back();
    }

    void clearTargets() {
        if (!hasTarget()) return;
        pushUndo();
        for (int m = 0; m < MODE_COUNT; ++m)
            if (targets[m]) layers[m].clear();
    }

private:
    void pushUndo() {
        m_undo.push_back(layers);
        if (m_undo.size() > MAX_UNDO) m_undo.pop_front();
        m_redo.clear();
    }

    void stampAll(int x, int y) {
        for (int m = 0; m < MODE_COUNT; ++m)
            if (targets[m]) stamp(layers[m], x, y);
    }

    void stamp(Layer& L, int cx, int cy) const {
        const int s = std::max(1, brushSize);
        if (brush == Brush::Pixel) {
            const int x0 = cx - s / 2, y0 = cy - s / 2;
            for (int y = y0; y < y0 + s; ++y)
                for (int x = x0; x < x0 + s; ++x)
                    if (Layer::inside(x, y)) L.set(x, y, color);
            return;
        }
        const float r = s / 2.f;
        const int R = s / 2 + 1;
        for (int dy = -R; dy <= R; ++dy)
            for (int dx = -R; dx <= R; ++dx) {
                const float d = std::sqrt(float(dx * dx + dy * dy));
                if (d > r) continue;
                const int x = cx + dx, y = cy + dy;
                if (!Layer::inside(x, y)) continue;
                switch (brush) {
                    case Brush::Round: L.set(x, y, color); break;
                    case Brush::Soft:  L.blend(x, y, color, 1.f - d / r); break;
                    case Brush::Erase: L.erase(x, y, 1.f); break;
                    default: break;
                }
            }
    }

    std::deque<Snapshot> m_undo, m_redo;
    bool m_active = false, m_hasLast = false;
    int m_lastX = 0, m_lastY = 0;
};

}  // namespace painter
