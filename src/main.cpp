#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include "AIChatPopup.hpp"

using namespace geode::prelude;

// PERFORMANCE NOTE:
// PlayLayer and GJBaseGameLayer are NEVER hooked.
// While playing any level, this mod uses 0% CPU and 0% network.

class $modify(AICoachMenuLayer, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;

		if (auto menu = this->getChildByID("right-side-menu")) {
			auto btnSpr = ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_01.png", 0.8f);
			btnSpr->setScale(0.75f);

			auto btn = CCMenuItemExt::createSpriteExtra(btnSpr, [](CCObject*) {
				AIChatPopup::create()->show();
			});
			btn->setID("ai-coach-menu-btn"_spr);

			menu->addChild(btn);
			menu->updateLayout();
		}

		return true;
	}
};

class $modify(AICoachLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;

		if (auto menu = this->getChildByID("left-side-menu")) {
			auto btnSpr = ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_01.png", 0.8f);
			btnSpr->setScale(0.70f);

			auto btn = CCMenuItemExt::createSpriteExtra(btnSpr, [this](CCObject*) {
				auto ctx = ProfileScanner::fromLevel(this->m_level);
				AIChatPopup::create(ctx)->show();
			});
			btn->setID("ai-coach-level-btn"_spr);

			menu->addChild(btn);
			menu->updateLayout();
		}

		return true;
	}
};

class $modify(AICoachEditorPauseLayer, EditorPauseLayer) {
	bool init(LevelEditorLayer* editor) {
		if (!EditorPauseLayer::init(editor)) return false;

		CCNode* targetMenu = this->getChildByID("guidelines-menu");
		if (!targetMenu) targetMenu = this->getChildByID("info-menu");
		if (!targetMenu) targetMenu = this->getChildByID("small-actions-menu");

		if (targetMenu) {
			auto btnSpr = ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_01.png", 0.7f);
			btnSpr->setScale(0.65f);

			auto btn = CCMenuItemExt::createSpriteExtra(btnSpr, [this](CCObject*) {
				auto ed = LevelEditorLayer::get() ? LevelEditorLayer::get() : this->m_editorLayer;
				AIChatPopup::create(ProfileScanner::fromEditor(ed))->show();
			});
			btn->setID("ai-coach-editor-btn"_spr);

			targetMenu->addChild(btn);
			targetMenu->updateLayout();
		}

		return true;
	}
};
