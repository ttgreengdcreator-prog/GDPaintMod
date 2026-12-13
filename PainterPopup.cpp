#include "PainterPopup.hpp"

#include "core/Config.hpp"
#include "core/Exporter.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>

using namespace geode::prelude;

namespace {
constexpr float POP_W = 440.f;
constexpr float POP_H = 300.f;
constexpr float CANVAS_DISPLAY = 200.f;  // kích thước canvas trên màn hình
constexpr float CANVAS_X = 120.f;
constexpr float CANVAS_Y = 150.f;
constexpr float RIGHT_X = 250.f;         // cột điều khiển bên phải
constexpr int N = painter::CANVAS_SIZE;

constexpr float colX(int i) { return RIGHT_X + 22.f + float(i) * 45.f; }
}  // namespace

// Canvas nhận touch riêng, ưu tiên hơn popup (-501) nhưng chỉ nuốt touch khi chạm vào canvas.
class PainterCanvas : public CCLayer {
public:
    using InputFn = std::function<void(int, int, int)>;  // phase: 0 bắt đầu, 1 di chuyển, 2 kết thúc

    static PainterCanvas* create(float display, InputFn input) {
        auto ret = new PainterCanvas();
        if (ret && ret->init(display, std::move(input))) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void setPixels(const painter::Layer::Pixels& rgba) {
        auto tex = new CCTexture2D();
        tex->initWithData(rgba.data(), kCCTexture2DPixelFormat_RGBA8888, N, N, CCSizeMake(N, N));
        tex->setAliasTexParameters();
        if (!m_sprite) {
            m_sprite = CCSprite::createWithTexture(tex);
            m_sprite->setScale(m_display / N);
            m_sprite->setPosition({CANVAS_X, CANVAS_Y});
            this->addChild(m_sprite);
        } else {
            m_sprite->setTexture(tex);
        }
        tex->release();  // sprite đã giữ tham chiếu
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) {
        int x, y;
        if (!toPixel(touch, x, y)) return false;
        m_input(x, y, 0);
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) {
        int x, y;
        if (toPixel(touch, x, y)) m_input(x, y, 1);
    }

    void ccTouchEnded(CCTouch*, CCEvent*) { m_input(0, 0, 2); }
    void ccTouchCancelled(CCTouch*, CCEvent*) { m_input(0, 0, 2); }

private:
    bool init(float display, InputFn input) {
        if (!CCLayer::init()) return false;
        m_display = display;
        m_input = std::move(input);
        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -501, true);
    }

    bool toPixel(CCTouch* touch, int& x, int& y) {
        if (!m_sprite) return false;
        const CCPoint p = m_sprite->convertTouchToNodeSpaceAR(touch);
        const float half = N / 2.f;
        if (std::fabs(p.x) > half || std::fabs(p.y) > half) return false;
        x = std::clamp(int(std::floor(p.x + half)), 0, N - 1);
        y = std::clamp(int(std::floor(half - p.y)), 0, N - 1);
        return true;
    }

    CCSprite* m_sprite = nullptr;
    float m_display = 200.f;
    InputFn m_input;
};

PainterPopup* PainterPopup::create() {
    auto ret = new PainterPopup();
    if (ret && ret->initAnchored(POP_W, POP_H)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool PainterPopup::setup() {
    // Chữ trong game dùng font không có tiếng Việt có dấu, nên UI dùng tiếng Anh không dấu.
    auto title = CCLabelBMFont::create("GD Painter", "bigFont.fnt");
    title->setScale(0.6f);
    title->setPosition({POP_W / 2.f, POP_H - 22.f});
    m_mainLayer->addChild(title);

    m_canvas = PainterCanvas::create(CANVAS_DISPLAY, [this](int x, int y, int phase) {
        this->onCanvasInput(x, y, phase);
    });
    m_mainLayer->addChild(m_canvas, 2);

    m_controls = CCNode::create();
    m_mainLayer->addChild(m_controls, 3);

    refreshCanvas();
    buildControls();
    return true;
}

void PainterPopup::refreshCanvas() {
    if (m_canvas) m_canvas->setPixels(m_doc.layers[m_doc.view].preview());
}

void PainterPopup::onCanvasInput(int x, int y, int phase) {
    if (phase == 0) {
        m_doc.beginStroke();
        m_doc.strokeTo(x, y);
    } else if (phase == 1) {
        m_doc.strokeTo(x, y);
    } else {
        m_doc.endStroke();
    }
    refreshCanvas();
}

// Dựng lại toàn bộ nút điều khiển theo trạng thái hiện tại.
// Gọi qua scheduleOnce để không xóa nút ngay trong callback của chính nút đó.
void PainterPopup::queueRebuild() {
    if (m_rebuildQueued) return;
    m_rebuildQueued = true;
    this->scheduleOnce(schedule_selector(PainterPopup::onRebuild), 0.f);
}

void PainterPopup::onRebuild(float) {
    m_rebuildQueued = false;
    buildControls();
}

void PainterPopup::buildControls() {
    m_controls->removeAllChildren();

    auto menu = CCMenu::create();
    menu->setPosition(CCPointZero);
    m_controls->addChild(menu);

    auto button = [&](const std::string& text, float x, float y, float scale, SEL_MenuHandler sel, int tag) {
        auto spr = ButtonSprite::create(text.c_str());
        spr->setScale(scale);
        auto item = CCMenuItemSpriteExtra::create(spr, this, sel);
        item->setTag(tag);
        item->setPosition({x, y});
        menu->addChild(item);
    };

    auto text = [&](const std::string& s, float x, float y, float scale) {
        auto lbl = CCLabelBMFont::create(s.c_str(), "bigFont.fnt");
        lbl->setScale(scale);
        lbl->setPosition({x, y});
        m_controls->addChild(lbl);
    };

    // Mode: 2 hàng x 4 cột, [x] = nhận nét vẽ
    for (int i = 0; i < painter::MODE_COUNT; ++i) {
        const std::string label = std::string(m_doc.targets[i] ? "[x] " : "[ ] ") + painter::MODE_LABELS[i];
        button(label, colX(i % 4), 246.f - float(i / 4) * 26.f, 0.42f, menu_selector(PainterPopup::onMode), i);
    }

    button(std::string("View: ") + painter::MODE_LABELS[m_doc.view], 340.f, 194.f, 0.42f,
           menu_selector(PainterPopup::onView), 0);
    button("All", colX(3), 194.f, 0.42f, menu_selector(PainterPopup::onAll), 0);

    // Brush
    for (int i = 0; i < 4; ++i) {
        const bool sel = int(m_doc.brush) == i;
        const std::string label = sel ? std::string("[") + painter::BRUSH_LABELS[i] + "]"
                                      : std::string(painter::BRUSH_LABELS[i]);
        button(label, colX(i), 168.f, 0.42f, menu_selector(PainterPopup::onBrush), i);
    }

    // Kích thước nét
    button("-", colX(0), 142.f, 0.42f, menu_selector(PainterPopup::onSize), 0);
    text("Size " + std::to_string(m_doc.brushSize), 340.f, 142.f, 0.4f);
    button("+", colX(3), 142.f, 0.42f, menu_selector(PainterPopup::onSize), 1);

    // Bảng màu: 2 hàng x 8 ô, ô được chọn có viền trắng
    for (int i = 0; i < int(painter::PALETTE.size()); ++i) {
        const auto& c = painter::PALETTE[i];
        const bool sel = c.r == m_doc.color.r && c.g == m_doc.color.g && c.b == m_doc.color.b;
        const float x = RIGHT_X + 22.f + float(i % 8) * 22.f;
        const float y = i < 8 ? 116.f : 94.f;

        auto hl = CCLayerColor::create(ccc4(sel ? 255 : 70, sel ? 255 : 70, sel ? 255 : 70, 255), 20, 20);
        hl->setPosition({x - 10.f, y - 10.f});
        m_controls->addChild(hl, -1);

        auto swatch = CCLayerColor::create(ccc4(c.r, c.g, c.b, 255), 16, 16);
        auto item = CCMenuItemSpriteExtra::create(swatch, this, menu_selector(PainterPopup::onColor));
        item->setTag(i);
        item->setPosition({x, y});
        menu->addChild(item);
    }

    text("Draw on canvas", CANVAS_X, 28.f, 0.4f);
    text("Targets: " + std::to_string(m_doc.targetCount()), 340.f, 70.f, 0.4f);

    button("Undo", colX(0), 44.f, 0.42f, menu_selector(PainterPopup::onUndo), 0);
    button("Redo", colX(1), 44.f, 0.42f, menu_selector(PainterPopup::onRedo), 0);
    button("Clear", colX(2), 44.f, 0.42f, menu_selector(PainterPopup::onClear), 0);
    button("Export", colX(3), 44.f, 0.42f, menu_selector(PainterPopup::onExport), 0);
}

void PainterPopup::onMode(CCObject* sender) {
    const int i = static_cast<CCNode*>(sender)->getTag();
    m_doc.targets[i] = !m_doc.targets[i];
    queueRebuild();
}

void PainterPopup::onView(CCObject*) {
    m_doc.view = (m_doc.view + 1) % painter::MODE_COUNT;
    refreshCanvas();
    queueRebuild();
}

void PainterPopup::onAll(CCObject*) {
    const bool all = m_doc.targetCount() == painter::MODE_COUNT;
    m_doc.targets.fill(!all);
    queueRebuild();
}

void PainterPopup::onBrush(CCObject* sender) {
    m_doc.brush = static_cast<painter::Brush>(static_cast<CCNode*>(sender)->getTag());
    queueRebuild();
}

void PainterPopup::onSize(CCObject* sender) {
    const int delta = static_cast<CCNode*>(sender)->getTag() == 0 ? -1 : 1;
    m_doc.brushSize = std::clamp(m_doc.brushSize + delta, 1, 32);
    queueRebuild();
}

void PainterPopup::onColor(CCObject* sender) {
    m_doc.color = painter::PALETTE[static_cast<CCNode*>(sender)->getTag()];
    queueRebuild();
}

void PainterPopup::onUndo(CCObject*) {
    m_doc.undo();
    refreshCanvas();
    queueRebuild();
}

void PainterPopup::onRedo(CCObject*) {
    m_doc.redo();
    refreshCanvas();
    queueRebuild();
}

void PainterPopup::onClear(CCObject*) {
    m_doc.clearTargets();
    refreshCanvas();
    queueRebuild();
}

void PainterPopup::onExport(CCObject*) {
    const auto dir = geode::Mod::get()->getSaveDir() / "export" / "GDPainter_Pack";
    const auto res = painter::exportPack(m_doc, dir, painter::EXPORT_SIZE, "GDPainter Pack");
    if (res.error.empty()) {
        log::info("GD Painter: exported {} frame(s) to {}", res.written, dir.string());
        FLAlertLayer::create("GD Painter", "Export done. Path is in the Geode log.", "OK")->show();
    } else {
        log::warn("GD Painter: export failed: {}", res.error);
        FLAlertLayer::create("GD Painter", res.error.c_str(), "OK")->show();
    }
}
