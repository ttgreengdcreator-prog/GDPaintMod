#pragma once

#include <Geode/Geode.hpp>
#include "core/Document.hpp"

class PainterCanvas;

// Popup vẽ icon. Logic nằm trong painter::Document; popup chỉ hiển thị và nhận input.
class PainterPopup : public geode::Popup<> {
public:
    static PainterPopup* create();

protected:
    bool setup() override;

private:
    void buildControls();
    void queueRebuild();
    void onRebuild(float);
    void refreshCanvas();
    void onCanvasInput(int x, int y, int phase);

    void onMode(CCObject*);
    void onView(CCObject*);
    void onAll(CCObject*);
    void onBrush(CCObject*);
    void onSize(CCObject*);
    void onColor(CCObject*);
    void onUndo(CCObject*);
    void onRedo(CCObject*);
    void onClear(CCObject*);
    void onExport(CCObject*);

    painter::Document m_doc;
    PainterCanvas* m_canvas = nullptr;
    CCNode* m_controls = nullptr;
    bool m_rebuildQueued = false;
};
