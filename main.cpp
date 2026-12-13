#include <Geode/Geode.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include "PainterPopup.hpp"

using namespace geode::prelude;

// Thêm nút "Paint" vào màn garage (chọn icon).
class $modify(PainterGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Paint"), this, menu_selector(PainterGarageLayer::onPaint));
        auto menu = CCMenu::createWithItem(btn);
        const auto win = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({win.width - 60.f, 40.f});  // chỉnh vị trí nếu đè nút khác
        this->addChild(menu, 10);
        return true;
    }

    void onPaint(CCObject*) {
        if (auto popup = PainterPopup::create()) popup->show();
    }
};
