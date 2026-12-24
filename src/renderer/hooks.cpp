#include "Geode/cocos/CCDirector.h"
#include "Renderer.hpp"
#include "../cl.hpp"
#include "OverdrawView.hpp"
#include "../HotKey.hpp"

using namespace geode::prelude;

static bool newPlayLayer = false;

#include <Geode/modify/PlayLayer.hpp>
class $modify(MyPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        newPlayLayer = true;
        PlayLayer::setupHasCompleted();
        newPlayLayer = false;
    }

    bool init(GJGameLevel *level, bool useReplay, bool dontCreateObjects) {
        bool ret = PlayLayer::init(level, useReplay, dontCreateObjects);

        if (ret && m_objectLayer) {
            auto view = OverdrawView::create();
            if (view) {
                if (view->getPreDrawNode())
                    m_objectLayer->addChild(view->getPreDrawNode(), -10000);
                m_objectLayer->addChild(view, 10000);
                if (view->getText())
                    addChild(view->getText(), 10000);
            }
        }
        return ret;
    }

    void resetLevel() {
        if (newPlayLayer) {
            auto batchLayer = this->m_objectLayer;
            if (!batchLayer) {
                log::error("failed to attach renderer: batch layer not found");
                return;
            }

            auto renderer = Renderer::create(this, m_objects);
            if (renderer)
                batchLayer->addChild(renderer, -100000);
        }

        auto renderer = Renderer::get();
        if (renderer)
            renderer->reset();

        PlayLayer::resetLevel();
    }

    void updateVisibility(float dt) {
        auto renderer = Renderer::get();
        if (renderer)
            renderer->update(dt);

        PlayLayer::updateVisibility(dt);

        if (renderer && m_player1)
            Renderer::get()->audioScale = m_player1->m_audioScale;
    }
};
