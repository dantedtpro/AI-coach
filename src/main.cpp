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

			auto btn = CCMenuItemSpriteExtra::create(
				btnSpr,
				this,
				menu_selector(AICoachMenuLayer::onOpenAICoach)
			);
			btn->setID("ai-coach-menu-btn"_spr);

			menu->addChild(btn);
			menu->updateLayout();
		}

		return true;
	}

	void onOpenAICoach(CCObject*) {
		AIChatPopup::create()->show();
	}
};

class $modify(AICoachLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;

		if (auto menu = this->getChildByID("left-side-menu")) {
			auto btnSpr = ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_01.png", 0.8f);
			btnSpr->setScale(0.70f);

			auto btn = CCMenuItemSpriteExtra::create(
				btnSpr,
				this,
				menu_selector(AICoachLevelInfoLayer::onOpenLevelAI)
			);
			btn->setID("ai-coach-level-btn"_spr);

			menu->addChild(btn);
			menu->updateLayout();
		}

		return true;
	}

	void onOpenLevelAI(CCObject*) {
		auto ctx = ProfileScanner::fromLevel(this->m_level);
		AIChatPopup::create(ctx)->show();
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

			auto btn = CCMenuItemSpriteExtra::create(
				btnSpr,
				this,
				menu_selector(AICoachEditorPauseLayer::onOpenEditorAI)
			);
			btn->setID("ai-coach-editor-btn"_spr);

			targetMenu->addChild(btn);
			targetMenu->updateLayout();
		}

		return true;
	}

	void onOpenEditorAI(CCObject*) {
		auto editor = LevelEditorLayer::get() ? LevelEditorLayer::get() : this->m_editorLayer;
		AIChatPopup::create(ProfileScanner::fromEditor(editor))->show();
	}
};
