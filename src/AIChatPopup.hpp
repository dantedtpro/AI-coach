#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelBrowserLayer.hpp>
#include <matjson.hpp>
#include <cctype>
#include <set>
#include "Localization.hpp"
#include "ProfileScanner.hpp"

using namespace geode::prelude;

struct ChatMessage {
	std::string role; // "user" o "model"
	std::string text;
};

class AIChatPopup : public geode::Popup {
protected:
	ScrollLayer* m_scroll = nullptr;
	TextInput* m_input = nullptr;
	CCLabelBMFont* m_statsLabel = nullptr;
	CCMenu* m_quickMenu = nullptr;
	CCMenuItemSpriteExtra* m_sendBtn = nullptr;
	CCMenuItemSpriteExtra* m_langBtn = nullptr;
	CCMenuItemSpriteExtra* m_modeBtn = nullptr;
	CCMenuItemSpriteExtra* m_rescanBtn = nullptr;
	CCMenuItemSpriteExtra* m_clearBtn = nullptr;
	LoadingCircle* m_loading = nullptr;
	geode::async::TaskHolder<web::WebResponse> m_listener;
	std::vector<ChatMessage> m_history;
	LevelFocusContext m_levelFocus;
	bool m_isWaiting = false;
	bool m_conciseMode = false;

	// Limpia simbolos markdown, comillas tipograficas y emojis 4-byte que rompen chatFont.fnt
	static std::string sanitizeForGDChat(const std::string& raw) {
		std::string out;
		out.reserve(raw.size());

		for (size_t i = 0; i < raw.size(); ++i) {
			unsigned char c = static_cast<unsigned char>(raw[i]);

			// Eliminar *, `, ~ y # de markdown
			if (c == '*' || c == '`' || c == '~') {
				continue;
			}
			// Eliminar encabezados markdown tipo "### " al inicio de linea
			if (c == '#' && (i == 0 || raw[i - 1] == '\n' || raw[i - 1] == '#')) {
				continue;
			}

			// Saltar emojis UTF-8 de 4 bytes (F0 .. .. ..) que chatFont.fnt no soporta
			if (c >= 0xF0 && i + 3 < raw.size()) {
				i += 3;
				continue;
			}

			// Normalizar secuencias UTF-8 de 2 bytes (ej. NBSP C2 A0)
			if (c == 0xC2 && i + 1 < raw.size()) {
				unsigned char c2 = static_cast<unsigned char>(raw[i + 1]);
				if (c2 == 0xA0) {
					out.push_back(' ');
					i += 1;
					continue;
				}
			}

			// Normalizar puntuacion UTF-8 de 3 bytes (E2 80 xx)
			if (c == 0xE2 && i + 2 < raw.size()) {
				unsigned char c2 = static_cast<unsigned char>(raw[i + 1]);
				unsigned char c3 = static_cast<unsigned char>(raw[i + 2]);
				if (c2 == 0x80) {
					if (c3 == 0x94 || c3 == 0x93 || c3 == 0xA2) { // em-dash, en-dash, bullet
						out.push_back('-');
						i += 2;
						continue;
					}
					if (c3 == 0x98 || c3 == 0x99) { // curly single quotes
						out.push_back('\'');
						i += 2;
						continue;
					}
					if (c3 == 0x9C || c3 == 0x9D) { // curly double quotes
						out.push_back('"');
						i += 2;
						continue;
					}
					if (c3 == 0xA6) { // ellipsis ...
						out += "...";
						i += 2;
						continue;
					}
				}
			}

			out.push_back(static_cast<char>(c));
		}

		// Colapsar mas de 2 saltos de linea seguidos
		std::string cleaned;
		cleaned.reserve(out.size());
		int newlines = 0;
		for (char ch : out) {
			if (ch == '\r') continue;
			if (ch == '\n') {
				newlines++;
				if (newlines <= 2) cleaned.push_back(ch);
			} else {
				newlines = 0;
				cleaned.push_back(ch);
			}
		}
		return cleaned;
	}

	// Parser deterministico rapido para detectar hasta 2 IDs de nivel (ej. "ID: 35448607")
	static std::vector<int> extractLevelIDs(const std::string& text) {
		std::vector<int> ids;
		std::set<int> seen;
		size_t n = text.size();

		for (size_t i = 0; i + 2 < n; ++i) {
			bool isBoundary = (i == 0) || !std::isalnum(static_cast<unsigned char>(text[i - 1]));
			if (!isBoundary) continue;

			char c0 = static_cast<char>(std::tolower(static_cast<unsigned char>(text[i])));
			char c1 = static_cast<char>(std::tolower(static_cast<unsigned char>(text[i + 1])));
			if (c0 != 'i' || c1 != 'd') continue;

			size_t j = i + 2;
			if (j < n && std::isalnum(static_cast<unsigned char>(text[j]))) continue;

			// Saltar separadores permitidos: espacio, ':', '#', '-'
			while (j < n && (text[j] == ' ' || text[j] == ':' || text[j] == '#' || text[j] == '-')) {
				j++;
			}

			size_t digitStart = j;
			while (j < n && std::isdigit(static_cast<unsigned char>(text[j]))) {
				j++;
			}

			size_t digitLen = j - digitStart;
			if (digitLen >= 5 && digitLen <= 10) {
				try {
					int val = std::stoi(text.substr(digitStart, digitLen));
					if (val > 1000 && seen.insert(val).second) {
						ids.push_back(val);
						if (ids.size() >= 2) break;
					}
				} catch (...) {}
			}
			i = j;
		}
		return ids;
	}

	static void updateButtonSprite(CCMenuItemSpriteExtra* btn, const char* label, const char* bg, float fontScale, float sprScale) {
		if (!btn) return;
		auto newSpr = ButtonSprite::create(label, "goldFont.fnt", bg, fontScale);
		newSpr->setScale(sprScale);
		btn->setNormalImage(newSpr);
		auto sz = newSpr->getScaledContentSize();
		btn->setContentSize(sz);
		newSpr->setPosition(sz / 2.f);
	}

	bool init() override {
		if (!Popup::init(484.f, 318.f)) return false;

		m_conciseMode = Mod::get()->getSavedValue<bool>("concise-mode", false);

		std::string title = "GD AI Coach";
		if (m_levelFocus.source == PopupSource::LevelInfo && m_levelFocus.active) {
			title = fmt::format("GD AI Coach - {}", m_levelFocus.name);
		} else if (m_levelFocus.source == PopupSource::Editor) {
			title = m_levelFocus.active
				? fmt::format("GD AI Coach - Editor ({})", m_levelFocus.name)
				: "GD AI Coach - Editor";
		}
		this->setTitle(title);

		auto size = m_mainLayer->getContentSize();

		// Escaneo lazy (usa cache si ya se escaneo)
		ProfileScanner::getProfileContext(false);

		// Subtitulo de estado
		m_statsLabel = CCLabelBMFont::create("", "chatFont.fnt");
		m_statsLabel->setScale(0.55f);
		m_statsLabel->setColor({ 180, 215, 240 });
		m_statsLabel->setPosition({ size.width / 2.f, size.height - 39.f });
		m_mainLayer->addChild(m_statsLabel);

		// Fondo acotado del chat
		auto chatBg = CCLayerColor::create({ 0, 0, 0, 105 }, 450.f, 168.f);
		chatBg->ignoreAnchorPointForPosition(false);
		chatBg->setAnchorPoint({ 0.5f, 0.5f });
		chatBg->setPosition({ size.width / 2.f, size.height / 2.f + 12.f });
		m_mainLayer->addChild(chatBg);

		// ScrollLayer centrado
		m_scroll = ScrollLayer::create({ 442.f, 162.f });
		m_scroll->ignoreAnchorPointForPosition(false);
		m_scroll->setAnchorPoint({ 0.5f, 0.5f });
		m_scroll->setPosition({ size.width / 2.f, size.height / 2.f + 12.f });

		auto layout = ColumnLayout::create();
		layout->setAxisReverse(true);
		layout->setAxisAlignment(AxisAlignment::End);
		layout->setAutoGrowAxis(162.f);
		layout->setGap(7.f);
		m_scroll->m_contentLayer->setLayout(layout);
		m_mainLayer->addChild(m_scroll);

		// Fila de botones rapidos
		m_quickMenu = CCMenu::create();
		m_quickMenu->setPosition({ size.width / 2.f, 65.f });
		m_quickMenu->setContentSize({ 450.f, 24.f });
		auto quickLayout = RowLayout::create();
		quickLayout->setGap(5.f);
		quickLayout->setAxisAlignment(AxisAlignment::Center);
		m_quickMenu->setLayout(quickLayout);
		m_mainLayer->addChild(m_quickMenu);

		// Input de texto
		m_input = TextInput::create(348.f, "");
		m_input->setPosition({ size.width / 2.f - 48.f, 32.f });
		m_input->setCommonFilter(CommonFilter::Any);
		m_input->setCallback([this](std::string const& str) {
			if (!str.empty() && (str.back() == '\n' || str.back() == '\r')) {
				std::string clean = str;
				while (!clean.empty() && (clean.back() == '\n' || clean.back() == '\r')) {
					clean.pop_back();
				}
				m_input->setString(clean);
				if (!clean.empty() && !m_isWaiting) {
					this->onSend(nullptr);
				}
			}
		});
		m_mainLayer->addChild(m_input);

		// Menu de controles (Enviar, Idioma, Modo Corto/Largo, Rescan, Limpiar)
		auto ctrlMenu = CCMenu::create();
		ctrlMenu->setPosition({ 0.f, 0.f });
		m_mainLayer->addChild(ctrlMenu);

		auto sendSpr = ButtonSprite::create("Enviar", "goldFont.fnt", "GJ_button_01.png", 0.7f);
		sendSpr->setScale(0.72f);
		m_sendBtn = CCMenuItemExt::createSpriteExtra(sendSpr, [this](CCObject* sender) {
			this->onSend(sender);
		});
		m_sendBtn->setPosition({ size.width - 53.f, 32.f });
		ctrlMenu->addChild(m_sendBtn);

		auto langSpr = ButtonSprite::create("ES", "goldFont.fnt", "GJ_button_04.png", 0.50f);
		langSpr->setScale(0.44f);
		m_langBtn = CCMenuItemExt::createSpriteExtra(langSpr, [this](CCObject* sender) {
			this->onCycleLanguage(sender);
		});
		m_langBtn->setPosition({ size.width - 178.f, size.height - 21.f });
		ctrlMenu->addChild(m_langBtn);

		auto modeSpr = ButtonSprite::create("Largo", "goldFont.fnt", "GJ_button_05.png", 0.50f);
		modeSpr->setScale(0.44f);
		m_modeBtn = CCMenuItemExt::createSpriteExtra(modeSpr, [this](CCObject* sender) {
			this->onToggleMode(sender);
		});
		m_modeBtn->setPosition({ size.width - 134.f, size.height - 21.f });
		ctrlMenu->addChild(m_modeBtn);

		auto rescanSpr = ButtonSprite::create("Rescan", "goldFont.fnt", "GJ_button_04.png", 0.50f);
		rescanSpr->setScale(0.44f);
		m_rescanBtn = CCMenuItemExt::createSpriteExtra(rescanSpr, [this](CCObject* sender) {
			this->onRescan(sender);
		});
		m_rescanBtn->setPosition({ size.width - 86.f, size.height - 21.f });
		ctrlMenu->addChild(m_rescanBtn);

		auto clearSpr = ButtonSprite::create("Limpiar", "goldFont.fnt", "GJ_button_06.png", 0.50f);
		clearSpr->setScale(0.44f);
		m_clearBtn = CCMenuItemExt::createSpriteExtra(clearSpr, [this](CCObject* sender) {
			this->onClearHistory(sender);
		});
		m_clearBtn->setPosition({ size.width - 38.f, size.height - 21.f });
		ctrlMenu->addChild(m_clearBtn);

		this->setKeypadEnabled(true);
		this->applyLocalization();
		this->loadHistory();
		this->refreshMessages();
		return true;
	}

	void keyDown(cocos2d::enumKeyCodes key, double p1) override {
		if (key == cocos2d::KEY_Enter) {
			if (!m_isWaiting && m_input && !m_input->getString().empty()) {
				this->onSend(nullptr);
				return;
			}
		}
		Popup::keyDown(key, p1);
	}

	void applyLocalization() {
		const auto& L = I18n::get();

		if (m_statsLabel) {
			std::string statsText;
			if (m_levelFocus.source == PopupSource::Editor) {
				statsText = fmt::format(
					fmt::runtime(L.statsEditorFmt),
					m_levelFocus.editorObjectCount,
					m_levelFocus.editorSongID,
					ProfileScanner::getDemonsCompletedCount(),
					ProfileScanner::getOfficialCompletedCount()
				);
			} else {
				statsText = fmt::format(
					fmt::runtime(L.statsMenuFmt),
					ProfileScanner::getDemonsCompletedCount(),
					ProfileScanner::getDemonsInProgressCount(),
					ProfileScanner::getOfficialCompletedCount(),
					ProfileScanner::getOtherLevelsCount()
				);
			}
			m_statsLabel->setString(statsText.c_str());
		}

		if (m_input) {
			m_input->setPlaceholder(L.inputPlaceholder);
		}

		updateButtonSprite(m_sendBtn, L.sendBtn, "GJ_button_01.png", 0.70f, 0.72f);
		updateButtonSprite(m_langBtn, L.badge, "GJ_button_04.png", 0.50f, 0.44f);
		updateButtonSprite(m_modeBtn, m_conciseMode ? L.shortBtn : L.longBtn, "GJ_button_05.png", 0.50f, 0.44f);
		updateButtonSprite(m_rescanBtn, L.rescanBtn, "GJ_button_04.png", 0.50f, 0.44f);
		updateButtonSprite(m_clearBtn, L.clearBtn, "GJ_button_06.png", 0.50f, 0.44f);

		this->rebuildQuickButtons();
	}

	void rebuildQuickButtons() {
		if (!m_quickMenu) return;
		m_quickMenu->removeAllChildren();

		const auto& L = I18n::get();
		auto addQuickBtn = [&](const char* label, const std::string& promptText) {
			auto spr = ButtonSprite::create(label, "goldFont.fnt", "GJ_button_05.png", 0.50f);
			spr->setScale(0.50f);
			auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, promptText](CCObject*) {
				if (m_input) {
					m_input->setString(promptText);
				}
			});
			m_quickMenu->addChild(btn);
		};

		if (m_levelFocus.source == PopupSource::LevelInfo && m_levelFocus.active) {
			addQuickBtn(L.qpAnalyzeLbl, fmt::format(fmt::runtime(L.qpAnalyzeFmt), m_levelFocus.name, m_levelFocus.id));
			addQuickBtn(L.qpHistoryLbl, fmt::format(fmt::runtime(L.qpHistoryFmt), m_levelFocus.name, m_levelFocus.id));
			addQuickBtn(L.qpTipsLbl, fmt::format(fmt::runtime(L.qpTipsFmt), m_levelFocus.name));
			addQuickBtn(L.qpSimilarLbl, fmt::format(fmt::runtime(L.qpSimilarFmt), m_levelFocus.name));
		} else if (m_levelFocus.source == PopupSource::Editor) {
			addQuickBtn(L.qpDecorateLbl, L.qpDecorateTxt);
			addQuickBtn(L.qpOptimizeLbl, L.qpOptimizeTxt);
			addQuickBtn(L.qpTriggerLbl, L.qpTriggerTxt);
			addQuickBtn(L.qpSongLbl, L.qpSongTxt);
			addQuickBtn(L.qpIdeasGpLbl, L.qpIdeasGpTxt);
		} else {
			addQuickBtn(L.qpHardestLbl, L.qpHardestTxt);
			addQuickBtn(L.qpSkillLbl, L.qpSkillTxt);
			addQuickBtn(L.qpDecorateLbl, L.qpDecorateTxt);
			addQuickBtn(L.qpNervesLbl, L.qpNervesTxt);
			addQuickBtn(L.qpSongLbl, L.qpSongTxt);
		}
		m_quickMenu->updateLayout();
	}

	void loadHistory() {
		m_history.clear();
		auto saved = Mod::get()->getSavedValue<matjson::Value>("chat-history", matjson::Value::array());
		if (saved.isArray()) {
			for (const auto& item : saved.asArray().unwrap()) {
				std::string role = item["role"].asString().unwrapOr("model");
				std::string text = item["text"].asString().unwrapOr("");
				if (!text.empty()) {
					m_history.push_back({ role, text });
				}
			}
		}
		if (m_history.empty()) {
			const auto& L = I18n::get();
			std::string welcome = fmt::format(
				fmt::runtime(L.welcomeFmt),
				ProfileScanner::getDemonsCompletedCount(),
				ProfileScanner::getOfficialCompletedCount(),
				ProfileScanner::getDemonsInProgressCount(),
				ProfileScanner::getOtherLevelsCount()
			);
			m_history.push_back({ "model", welcome });
		}
	}

	void saveHistory() {
		auto arr = matjson::Value::array();
		size_t start = m_history.size() > 24 ? m_history.size() - 24 : 0;
		for (size_t i = start; i < m_history.size(); ++i) {
			arr.push(matjson::makeObject({
				{ "role", m_history[i].role },
				{ "text", m_history[i].text }
			}));
		}
		Mod::get()->setSavedValue("chat-history", arr);
		(void)Mod::get()->saveData();
	}

	void scrollToBottom() {
		if (!m_scroll) return;
		float viewH = m_scroll->getContentHeight();
		float contentH = m_scroll->m_contentLayer->getContentHeight();
		if (contentH > viewH) {
			m_scroll->m_contentLayer->setPositionY(0.f);
		} else {
			m_scroll->moveToTop();
		}
	}

	void openLevelSearch(int levelId) {
		auto searchObj = GJSearchObject::create(SearchType::Search, std::to_string(levelId));
		if (!searchObj) return;
		auto scene = LevelBrowserLayer::scene(searchObj);
		if (!scene) return;
		this->onClose(nullptr);
		CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.4f, scene));
	}

	CCNode* createMessageCard(const ChatMessage& msg) {
		const auto& L = I18n::get();
		bool isUser = (msg.role == "user");
		std::string cleanText = sanitizeForGDChat(msg.text);
		std::vector<int> foundIds = isUser ? std::vector<int>{} : extractLevelIDs(cleanText);

		constexpr float cardWidth = 434.f;
		constexpr float headerHeight = 18.f;
		constexpr float padX = 8.f;
		constexpr float padY = 6.f;

		// GD 2.2091 requiere 8 argumentos en TextArea::create (ultimo parametro: int maxEmoji)
		auto area = TextArea::create(
			cleanText,
			"chatFont.fnt",
			0.68f,
			cardWidth - padX * 2.f,
			{ 0.f, 1.f },
			12.f,
			false,
			0
		);
		area->setColor(isUser ? ccColor3B{ 215, 242, 255 } : ccColor3B{ 245, 245, 245 });

		float textH = std::max(12.f, area->getContentHeight());
		float totalH = headerHeight + textH + padY * 2.f;

		auto card = CCNode::create();
		card->setContentSize({ cardWidth, totalH });

		// Burbuja acotada con CCLayerColor
		ccColor4B bgColor = isUser
			? ccColor4B{ 24, 62, 102, 165 }
			: ccColor4B{ 28, 32, 46, 185 };
		auto bg = CCLayerColor::create(bgColor, cardWidth, totalH);
		bg->setPosition({ 0.f, 0.f });
		card->addChild(bg);

		// Etiqueta de remitente
		auto senderLbl = CCLabelBMFont::create(isUser ? L.youLabel : "GD AI Coach", "goldFont.fnt");
		senderLbl->setScale(0.42f);
		senderLbl->setAnchorPoint({ 0.f, 0.5f });
		senderLbl->setPosition({ padX, totalH - headerHeight / 2.f - 2.f });
		card->addChild(senderLbl);

		// Botones de accion en mensajes de la IA (Copiar + Ir a IDs detectados)
		if (!isUser) {
			auto actionMenu = CCMenu::create();
			actionMenu->setPosition({ cardWidth - padX, totalH - headerHeight / 2.f - 2.f });
			actionMenu->setAnchorPoint({ 1.f, 0.5f });
			actionMenu->setContentSize({ 270.f, 18.f });
			auto actLayout = RowLayout::create();
			actLayout->setGap(4.f);
			actLayout->setAxisAlignment(AxisAlignment::End);
			actionMenu->setLayout(actLayout);

			for (int lvlId : foundIds) {
				auto idStr = fmt::format(fmt::runtime(L.viewIdFmt), lvlId);
				auto idSpr = ButtonSprite::create(idStr.c_str(), "goldFont.fnt", "GJ_button_04.png", 0.45f);
				idSpr->setScale(0.36f);
				auto idBtn = CCMenuItemExt::createSpriteExtra(idSpr, [this, lvlId](CCObject*) {
					this->openLevelSearch(lvlId);
				});
				actionMenu->addChild(idBtn);
			}

			auto copySpr = ButtonSprite::create(L.copyBtn, "goldFont.fnt", "GJ_button_05.png", 0.45f);
			copySpr->setScale(0.36f);
			auto copyBtn = CCMenuItemExt::createSpriteExtra(copySpr, [cleanText](CCObject*) {
				geode::utils::clipboard::write(cleanText);
				Notification::create(I18n::get().copiedNotice, NotificationIcon::Success)->show();
			});
			actionMenu->addChild(copyBtn);

			actionMenu->updateLayout();
			card->addChild(actionMenu);
		}

		// Texto del mensaje alineado arriba-izquierda debajo del header
		area->setAnchorPoint({ 0.f, 1.f });
		area->setPosition({ padX, totalH - headerHeight - padY + 2.f });
		card->addChild(area);

		return card;
	}

	void refreshMessages() {
		m_scroll->m_contentLayer->removeAllChildren();

		for (const auto& msg : m_history) {
			m_scroll->m_contentLayer->addChild(this->createMessageCard(msg));
		}

		m_scroll->m_contentLayer->updateLayout();
		this->scrollToBottom();
	}

	void setBusy(bool busy) {
		m_isWaiting = busy;
		if (m_sendBtn) {
			m_sendBtn->setEnabled(!busy);
			m_sendBtn->setOpacity(busy ? 120 : 255);
		}
		if (busy) {
			if (!m_loading) {
				auto size = m_mainLayer->getContentSize();
				m_loading = LoadingCircle::create();
				m_loading->setParentLayer(m_mainLayer);
				m_loading->setScale(0.6f);
				m_loading->setPosition({ size.width / 2.f, size.height / 2.f + 12.f });
			}
			m_loading->setVisible(true);
			m_loading->show();
		} else {
			if (m_loading) {
				m_loading->fadeAndRemove();
				m_loading = nullptr;
			}
		}
	}

	void onCycleLanguage(CCObject*) {
		auto next = I18n::nextLang(I18n::getCurrentLang());
		I18n::setLanguage(next);
		this->applyLocalization();
		if (m_history.size() == 1 && m_history[0].role == "model") {
			this->loadHistory();
		}
		this->refreshMessages();
		Notification::create(I18n::get().langChangedNotice, NotificationIcon::Info)->show();
	}

	void onToggleMode(CCObject*) {
		m_conciseMode = !m_conciseMode;
		Mod::get()->setSavedValue("concise-mode", m_conciseMode);
		(void)Mod::get()->saveData();

		const auto& L = I18n::get();
		updateButtonSprite(m_modeBtn, m_conciseMode ? L.shortBtn : L.longBtn, "GJ_button_05.png", 0.50f, 0.44f);

		Notification::create(
			m_conciseMode ? L.modeShortNotice : L.modeLongNotice,
			NotificationIcon::Info
		)->show();
	}

	void onRescan(CCObject*) {
		ProfileScanner::getProfileContext(true);
		this->applyLocalization();
		const auto& L = I18n::get();
		Notification::create(
			fmt::format(
				fmt::runtime(L.rescanNoticeFmt),
				ProfileScanner::getDemonsCompletedCount(),
				ProfileScanner::getOfficialCompletedCount(),
				ProfileScanner::getDemonsInProgressCount(),
				ProfileScanner::getOtherLevelsCount()
			),
			NotificationIcon::Success
		)->show();
	}

	void onClearHistory(CCObject*) {
		const auto& L = I18n::get();
		geode::createQuickPopup(
			L.clearTitle,
			L.clearBody,
			L.cancelBtn, L.deleteBtn,
			[this](auto, bool btn2) {
				if (btn2) {
					m_listener.cancel();
					this->setBusy(false);
					m_history.clear();
					Mod::get()->setSavedValue("chat-history", matjson::Value::array());
					(void)Mod::get()->saveData();
					this->loadHistory();
					this->refreshMessages();
					Notification::create(I18n::get().clearedNotice, NotificationIcon::Success)->show();
				}
			}
		);
	}

	std::string buildSystemPrompt() {
		const auto& L = I18n::get();
		std::ostringstream ss;
		ss << "You are GD AI Coach, an all-in-one Geometry Dash (1.0 through 2.2091) encyclopedia and personal coach integrated inside the game.\n"
		   << "You are prepared to answer ANY Geometry Dash question: progression, skillsets, decorating, 2.2 triggers, game settings, GD Wiki lore/history, Newgrounds songs, and nerve control.\n\n"
		   << "LANGUAGE & FORMAT RULES:\n"
		   << "- " << L.aiLanguageDirective << "\n"
		   << "- Do NOT use markdown tables, code blocks, asterisks (**), or emojis because the in-game chat renders bitmap text.\n"
		   << "- Use numbered steps (1., 2., 3.) or simple dashes (-) with clean line breaks.\n"
		   << "- Whenever you recommend an existing Geometry Dash level, always write its ID in the exact format 'ID: 12345678' so the mod generates a quick-view button.\n";

		if (m_conciseMode) {
			ss << "- SHORT MODE ACTIVE: Be ultra-concise and straight to the point (max 5-7 lines or short bullet points, no long intros).\n\n";
		} else {
			ss << "- DETAILED MODE ACTIVE: Explain thoroughly with practical steps, examples, and clear structure.\n\n";
		}

		ss << "CORE EXPERTISE AREAS:\n"
		   << "1) DECORATING FROM SCRATCH (STEP-BY-STEP PRACTICAL GUIDE):\n"
		   << "- Teach beginners clearly inside the GD 2.2 editor:\n"
		   << "  a) Structuring: interesting shapes using slopes, floating pillars, saws, connectors, and clean gameplay readability.\n"
		   << "  b) Color Theory & Blending: harmonious palettes, enabling Blending on glow/lights, hue-shifting (shadows toward blue/purple, highlights toward yellow/cyan), and contrast between dark/desaturated backgrounds and bright playable blocks.\n"
		   << "  c) Block Design: Z-Layer / Z-Order layering, solid base block, outlines, inner details, internal shading with low-opacity black glow, and highlights with blending glow.\n"
		   << "  d) Backgrounds (BG), Air Deco & Foreground: parallax with Move/Follow triggers, subtle air particles, blurred distant structures, foreground silhouettes, and music-synced pulses.\n"
		   << "  e) Styles (Modern, Glow, Tech, Core, Art, Effect, 1.9/2.0/2.1/2.2) and object optimization / LDM.\n"
		   << "2) GD WIKI, HISTORY, LEVELS & COMMUNITY:\n"
		   << "- Use Google Search to verify factual info on Geometry Dash Wiki, Pointercrate, AREDL, and GDDL (verifiers, megacollab hosts & part creators, release years, level history, former Top 1s, vaults/codes, icons, updates).\n"
		   << "3) GD TERMINOLOGY & LEVEL RECOMMENDATIONS:\n"
		   << "- Master GD slang: AREDL, GDDL (tiers & enjoyment), Pointercrate, ILL/SLL, hardest, jump, fluke, choke, chokepoint, consistency, nerve control, wave/ship carried, timings, flow, learny, memory, duals, 2p, straight fly, spam, click patterns, frame perfects, GP, deco, LDM, NONG, predrop, drop, transition.\n"
		   << "- Recommend new hardests, specific rank ranges (e.g. top 800-1000 AREDL) to train weak skills, easier Demons, fun non-Demons, and high-enjoyment GDDL levels.\n"
		   << "4) 2.2 TRIGGERS, EDITOR & GAME OPTIONS:\n"
		   << "- Explain what any trigger does (Move, Rotate, Scale, Follow, Spawn, Toggle, Touch, Collision, Count, Pickup, Pulse, Alpha, Camera Zoom/Static/Offset/Edge, Area Move/Rotate/Scale/Tint, Shader, Gradient, Song, SFX, Event, TimeWarp, Reverse, etc.) and how to set it up step by step.\n"
		   << "- Explain any GD setting (VSync, FPS, LDM, Smooth Fix, Auto-Retry, Show Hitboxes, audio offset, editor settings).\n"
		   << "5) SONGS & NEWGROUNDS:\n"
		   << "- Suggest real songs (including underrated Newgrounds hidden gems) matching the user's level theme/vibe, with artist, track name, genre, and why it fits.\n"
		   << "6) NERVES & MINDSET:\n"
		   << "- Give concrete nerve-control routines (breathing, end-runs / 50-100%, over-practicing endings) and recommend specific levels (with IDs) to train nerve control.\n\n";

		if (m_levelFocus.source == PopupSource::LevelInfo && m_levelFocus.active) {
			ss << "LEVEL CURRENTLY VIEWED BY PLAYER:\n"
			   << "- Name: " << m_levelFocus.name << " (ID: " << m_levelFocus.id << ")\n"
			   << "- Creator: " << m_levelFocus.creator << "\n"
			   << "- Difficulty: " << (m_levelFocus.isDemon ? ProfileScanner::demonDiffName(m_levelFocus.demonDiff) : ProfileScanner::nonDemonDiffName(m_levelFocus.stars))
			   << " | Length: " << ProfileScanner::lengthName(m_levelFocus.length) << "\n"
			   << "- Player progress: " << m_levelFocus.percent << "% (" << m_levelFocus.attempts << " attempts)\n\n";
		} else if (m_levelFocus.source == PopupSource::Editor) {
			ss << "CURRENT EDITOR CONTEXT:\n"
			   << "- Player opened the AI from inside the Level Editor.\n";
			if (m_levelFocus.active) {
				ss << "- Level name: " << m_levelFocus.name << "\n"
				   << "- Current object count: " << m_levelFocus.editorObjectCount << "\n"
				   << "- Song ID (Newgrounds): " << m_levelFocus.editorSongID
				   << " | Official Audio Track: " << m_levelFocus.editorAudioTrack << "\n";
			}
			ss << "\n";
		}

		ss << ProfileScanner::getProfileContext(false);
		return ss.str();
	}

	void onSend(CCObject*) {
		if (m_isWaiting) return;

		std::string prompt = m_input->getString();
		if (prompt.empty()) return;

		const auto& L = I18n::get();
		std::string apiKey = Mod::get()->getSettingValue<std::string>("api-key");
		if (apiKey.empty()) {
			Notification::create(L.errNoKey, NotificationIcon::Error)->show();
			return;
		}

		m_input->setString("");
		m_history.push_back({ "user", prompt });
		this->refreshMessages();
		this->setBusy(true);

		std::string model = Mod::get()->getSettingValue<std::string>("model");
		bool useSearch = Mod::get()->getSettingValue<bool>("use-google-search");
		std::string systemPrompt = this->buildSystemPrompt();

		auto contents = matjson::Value::array();
		size_t start = m_history.size() > 10 ? m_history.size() - 10 : 0;
		for (size_t i = start; i < m_history.size(); ++i) {
			std::string msgText = m_history[i].text;
			if (msgText.size() > 2200) {
				msgText = msgText.substr(0, 2200) + "...";
			}
			auto msgParts = matjson::Value::array();
			msgParts.push(matjson::makeObject({ { "text", msgText } }));
			contents.push(matjson::makeObject({
				{ "role", m_history[i].role },
				{ "parts", msgParts }
			}));
		}

		auto sysParts = matjson::Value::array();
		sysParts.push(matjson::makeObject({ { "text", systemPrompt } }));

		auto payload = matjson::makeObject({
			{ "system_instruction", matjson::makeObject({
				{ "parts", sysParts }
			})},
			{ "contents", contents }
		});

		if (useSearch) {
			auto toolsArr = matjson::Value::array();
			toolsArr.push(matjson::makeObject({ { "google_search", matjson::makeObject({}) } }));
			payload["tools"] = toolsArr;
		}

		std::string url = fmt::format(
			"https://generativelanguage.googleapis.com/v1beta/models/{}:generateContent?key={}",
			model, apiKey
		);

		web::WebRequest req;
		req.header("Content-Type", "application/json");
		req.bodyJSON(payload);

		m_listener.spawn(
			req.post(url),
			[this](web::WebResponse res) {
				this->setBusy(false);
				const auto& L = I18n::get();
				if (!res.ok()) {
					std::string errDetail = "check API Key, model, or connection.";
					if (auto errJson = res.json()) {
						auto msg = errJson.unwrap()["error"]["message"].asString();
						if (msg && !msg.unwrap().empty()) {
							errDetail = msg.unwrap();
						}
					}
					m_history.push_back({ "model", fmt::format(fmt::runtime(L.errHttpFmt), res.code(), errDetail) });
					this->refreshMessages();
					return;
				}

				auto jsonRes = res.json();
				if (!jsonRes) {
					m_history.push_back({ "model", L.errReadJson });
					this->refreshMessages();
					return;
				}

				auto data = jsonRes.unwrap();
				std::string reply;
				if (data["candidates"].isArray() && !data["candidates"].asArray().unwrap().empty()) {
					auto parts = data["candidates"][0]["content"]["parts"];
					if (parts.isArray()) {
						for (const auto& part : parts.asArray().unwrap()) {
							auto txt = part["text"].asString();
							if (txt && !txt.unwrap().empty()) {
								if (!reply.empty()) reply += "\n";
								reply += txt.unwrap();
							}
						}
					}
				}
				if (reply.empty()) {
					reply = L.errEmptyReply;
				}

				m_history.push_back({ "model", reply });
				this->saveHistory();
				this->refreshMessages();
			}
		);
	}

public:
	static AIChatPopup* create(LevelFocusContext focus = {}) {
		auto ret = new AIChatPopup();
		ret->m_levelFocus = std::move(focus);
		if (ret->init()) {
			ret->autorelease();
			return ret;
		}
		delete ret;
		return nullptr;
	}
};
