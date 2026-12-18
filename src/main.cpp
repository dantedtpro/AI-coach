#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include "ui/CoachPopup.hpp"

using namespace geode::prelude;

// PERFORMANCE: PlayLayer and GJBaseGameLayer are never hooked. While you play a level this mod costs nothing.
// Nothing is scanned or requested until the popup is opened.

class $modify(CoachMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (auto menu = this->getChildByID("right-side-menu")) {
            auto spr = ButtonSprite::create("Coach", "goldFont.fnt", "GJ_button_01.png", 0.7f);
            spr->setScale(0.7f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [](CCObject*) { CoachPopup::open(); });
            btn->updateSprite();
            btn->setID("coach-menu-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
};

class $modify(CoachLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        if (auto menu = this->getChildByID("left-side-menu")) {
            auto spr = ButtonSprite::create("Coach", "goldFont.fnt", "GJ_button_01.png", 0.7f);
            spr->setScale(0.62f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this](CCObject*) {
                CoachPopup::open(profile::fromLevel(this->m_level));
            });
            btn->updateSprite();
            btn->setID("coach-level-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
};

class $modify(CoachEditorPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor)) return false;
        CCNode* target = this->getChildByID("guidelines-menu");
        if (!target) target = this->getChildByID("info-menu");
        if (!target) target = this->getChildByID("small-actions-menu");
        if (target) {
            auto spr = ButtonSprite::create("Coach", "goldFont.fnt", "GJ_button_01.png", 0.6f);
            spr->setScale(0.6f);
            auto btn = CCMenuItemExt::createSpriteExtra(spr, [this](CCObject*) {
                auto ed = LevelEditorLayer::get() ? LevelEditorLayer::get() : this->m_editorLayer;
                CoachPopup::open(profile::fromEditor(ed));
            });
            btn->updateSprite();
            btn->setID("coach-editor-btn"_spr);
            target->addChild(btn);
            target->updateLayout();
        }
        return true;
    }
};
