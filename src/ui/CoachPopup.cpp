#include "CoachPopup.hpp"
#include "../data/NlwNet.hpp"
#include "../data/WebSearchNet.hpp"
#include "../brain/Backend.hpp"
#include "../util/Settings.hpp"
#include "../util/Text.hpp"
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelBrowserLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <algorithm>
#include <cstdio>

using namespace geode::prelude;
using namespace i18n;

namespace {

constexpr float W = 520.f, H = 300.f;
constexpr float X0 = 112.f, Y0 = 34.f, CW = 396.f, CH = 208.f;     // content area

std::string num(double v, int d) { char b[40]; std::snprintf(b, sizeof b, "%.*f", d, v); return b; }

void setButton(CCMenuItemSpriteExtra* btn, std::string const& label, char const* bg, float fontScale, float sprScale) {
    if (!btn) return;
    auto spr = ButtonSprite::create(label.c_str(), "goldFont.fnt", bg, fontScale);
    spr->setScale(sprScale);
    btn->setNormalImage(spr);
    auto sz = spr->getScaledContentSize();
    btn->setContentSize(sz);
    spr->setPosition(sz / 2.f);
}

CCMenuItemSpriteExtra* makeButton(CCMenu* menu, std::string const& label, char const* bg, float fontScale,
                                  float sprScale, CCPoint pos, std::function<void()> cb) {
    auto spr = ButtonSprite::create(label.c_str(), "goldFont.fnt", bg, fontScale);
    spr->setScale(sprScale);
    auto btn = CCMenuItemExt::createSpriteExtra(spr, [cb](CCObject*) { cb(); });
    btn->setPosition(pos);
    menu->addChild(btn);
    return btn;
}

CCLabelBMFont* makeLabel(std::string const& text, char const* font, float scale, CCPoint pos, CCPoint anchor = {0.5f, 0.5f}) {
    auto l = CCLabelBMFont::create(text.c_str(), font);
    l->setScale(scale);
    l->setAnchorPoint(anchor);
    l->setPosition(pos);
    return l;
}

} // namespace

// ------------------------------------------------------------------------------------------------
// lifecycle
// ------------------------------------------------------------------------------------------------

void CoachPopup::open(LevelFocus focus) {
    if (auto scene = CCDirector::sharedDirector()->getRunningScene()) {
        if (scene->getChildByID("gd-coach-popup"_spr)) return;     // never stack popups
    }
    auto p = new CoachPopup();
    p->m_focus = std::move(focus);
    if (p->init()) {
        p->autorelease();
        p->show();
        return;
    }
    delete p;
}

CoachPopup::~CoachPopup() {
    lists::abortLoading();
    if (nlw::state() == nlw::State::Loading) nlw::setState(nlw::State::Idle);
    saveHistory();
    (void)Mod::get()->saveData();
}

bool CoachPopup::init() {
    if (!Popup::init(W, H)) return false;
    m_ui = cfg::uiLang();
    this->setTitle("GD Coach");
    this->setID("gd-coach-popup"_spr);
    m_profile = profile::scan();
    buildChrome();
    loadHistory();
    startListsLoad();
    showTab(Tab::Chat);
    this->schedule(schedule_selector(CoachPopup::tick), 0.2f);
    return true;
}

void CoachPopup::keyDown(cocos2d::enumKeyCodes key, double p1) {
    if (key == cocos2d::KEY_Enter && m_tab == Tab::Chat && m_input && !m_waiting && !m_input->getString().empty()) {
        this->onSendOrStop();
        return;
    }
    Popup::keyDown(key, p1);
}

void CoachPopup::defer(std::function<void()> fn) {
    m_deferred.push_back(std::move(fn));
    this->scheduleOnce(schedule_selector(CoachPopup::runDeferred), 0.f);
}

void CoachPopup::runDeferred(float) {
    auto work = std::move(m_deferred);
    m_deferred.clear();
    for (auto& f : work) f();
}

void CoachPopup::tick(float dt) {
    if (m_clearArmed) {
        m_clearTimer -= dt;
        if (m_clearTimer <= 0.f) {
            m_clearArmed = false;
            setButton(m_clearBtn, tr(S::BTN_CLEAR, m_ui), "GJ_button_06.png", 0.5f, 0.55f);
        }
    }
    if (!m_waiting) return;
    m_elapsed += dt;
    m_dotTimer += dt;
    if (m_dotTimer >= 0.4f) {
        m_dotTimer = 0.f;
        m_dots = (m_dots + 1) % 4;
        if (m_typingLbl) m_typingLbl->setString((std::string(tr(S::THINKING, m_ui)) + std::string(m_dots, '.')).c_str());
    }
    if (m_elapsed > static_cast<float>(cfg::timeoutSeconds())) {
        int rid = m_reqId;
        this->finishOnline(rid, false, tr(S::ERR_TIMEOUT, m_ui));
    }
}

// ------------------------------------------------------------------------------------------------
// chrome
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildChrome() {
    auto sz = m_mainLayer->getContentSize();

    auto sep = CCLayerColor::create({255, 255, 255, 40}, 1.f, 216.f);
    sep->setPosition({X0 - 6.f, Y0});
    m_mainLayer->addChild(sep);

    m_status = makeLabel("", "chatFont.fnt", 0.5f, {X0 + CW / 2.f, sz.height - 40.f});
    m_status->setColor({180, 215, 240});
    m_mainLayer->addChild(m_status);

    m_content = CCNode::create();
    m_content->setContentSize(sz);
    m_content->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_content);

    m_tabMenu = CCMenu::create();
    m_tabMenu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_tabMenu, 5);

    for (int i = 0; i < 4; ++i) {
        m_tabBtns[i] = makeButton(m_tabMenu, "", "GJ_button_04.png", 0.5f, 0.7f, {54.f, sz.height - 78.f - i * 34.f},
                                  [this, i] { this->showTab(static_cast<Tab>(i)); });
    }
    m_settingsBtn = makeButton(m_tabMenu, tr(S::BTN_SETTINGS, m_ui), "GJ_button_05.png", 0.5f, 0.55f, {54.f, 58.f},
                               [] { openSettingsPopup(Mod::get()); });
    m_clearBtn = makeButton(m_tabMenu, tr(S::BTN_CLEAR, m_ui), "GJ_button_06.png", 0.5f, 0.55f, {54.f, 30.f},
                            [this] { this->onClear(); });
}

void CoachPopup::refreshChrome() {
    S keys[4] = {S::TAB_CHAT, S::TAB_PROFILE, S::TAB_DISCOVER, S::TAB_LIBRARY};
    for (int i = 0; i < 4; ++i) {
        bool active = static_cast<int>(m_tab) == i;
        setButton(m_tabBtns[i], tr(keys[i], m_ui), active ? "GJ_button_01.png" : "GJ_button_04.png", 0.5f, 0.7f);
    }

    std::string s;
    if (m_focus.active) {
        std::string n = txt::truncateUtf8(m_focus.name, 28);
        s += m_focus.source == LevelFocus::Source::Editor
            ? std::string(tr(S::CTX_EDITOR, m_ui)) + (n.empty() ? "" : ": " + n)
            : trf(S::CTX_LEVEL_FMT, m_ui, {n});
        s += "  |  ";
    }
    s += (brain::available() && cfg::consent() != 2) ? tr(S::MODE_ONLINE, m_ui) : tr(S::MODE_LOCAL, m_ui);
    switch (lists::state(ListId::AREDL)) {
        case lists::State::Loading: s += std::string("  |  ") + tr(S::LISTS_LOADING, m_ui); break;
        case lists::State::Failed:  s += std::string("  |  ") + tr(S::LISTS_FAIL, m_ui); break;
        case lists::State::Ready:   s += "  |  AREDL " + std::to_string(lists::all(ListId::AREDL).size()); break;
        default: break;
    }
    if (m_status) m_status->setString(s.c_str());
}

void CoachPopup::showTab(Tab t) {
    m_tab = t;
    if (t != Tab::Library) { m_libCat = -1; m_libEntry = nullptr; }
    rebuild();
}

void CoachPopup::rebuild() {
    if (m_input) m_draft = m_input->getString();
    m_content->removeAllChildren();
    m_scroll = nullptr;
    m_input = nullptr;
    m_sendBtn = nullptr;
    m_typingCard = nullptr;
    m_typingLbl = nullptr;
    switch (m_tab) {
        case Tab::Chat: buildChat(); break;
        case Tab::Profile: buildProfile(); break;
        case Tab::Discover: buildDiscover(); break;
        case Tab::Library: buildLibrary(); break;
    }
    refreshChrome();
}

void CoachPopup::startListsLoad() {
    lists::load(ListId::AREDL, m_listHolderA, [this](bool) { this->onListsChanged(); });
    lists::load(ListId::PC, m_listHolderP, [this](bool) { this->onListsChanged(); });
    nlw::load(m_nlwHolder, [this](bool) { this->onListsChanged(); });
}

void CoachPopup::onListsChanged() {
    if (!m_content) return;
    if (m_tab == Tab::Discover || m_tab == Tab::Profile) rebuild();
    else refreshChrome();
}

void CoachPopup::openLevel(int id) {
    auto so = GJSearchObject::create(SearchType::Search, std::to_string(id));
    if (!so) return;
    auto scene = LevelBrowserLayer::scene(so);
    if (!scene) return;
    this->onClose(nullptr);
    CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.4f, scene));
}

// ------------------------------------------------------------------------------------------------
// history
// ------------------------------------------------------------------------------------------------

std::string CoachPopup::historyKey() const {
    switch (m_focus.source) {
        case LevelFocus::Source::Editor: return "chat2-editor";
        case LevelFocus::Source::Level: return "chat2-level";
        default: return "chat2-menu";
    }
}

void CoachPopup::addGreeting() {
    ChatMessage g;
    g.text = tr(S::GREET, m_ui);
    m_history.push_back(std::move(g));
}

void CoachPopup::loadHistory() {
    auto saved = Mod::get()->getSavedValue<matjson::Value>(historyKey(), matjson::Value::array());
    if (saved.isArray()) {
        if (auto arr = saved.asArray()) {
            for (auto const& item : arr.unwrap()) {
                ChatMessage m;
                m.kind = item["r"].asString().unwrapOr("c") == "u" ? ChatMessage::Kind::User : ChatMessage::Kind::Coach;
                m.text = item["t"].asString().unwrapOr("");
                auto ids = item["i"];
                if (ids.isArray()) {
                    if (auto ia = ids.asArray()) for (auto& v : ia.unwrap()) m.ids.push_back(static_cast<int>(v.asInt().unwrapOr(0)));
                }
                if (!m.text.empty()) m_history.push_back(std::move(m));
            }
        }
    }
    if (m_history.empty()) addGreeting();
}

void CoachPopup::saveHistory() {
    bool anyUser = false;
    for (auto const& m : m_history) if (m.kind == ChatMessage::Kind::User) anyUser = true;
    auto arr = matjson::Value::array();
    if (anyUser) {
        std::vector<ChatMessage const*> keep;
        for (auto const& m : m_history) if (m.kind != ChatMessage::Kind::Consent) keep.push_back(&m);
        size_t start = keep.size() > 30 ? keep.size() - 30 : 0;
        for (size_t i = start; i < keep.size(); ++i) {
            auto ids = matjson::Value::array();
            for (int id : keep[i]->ids) ids.push(id);
            arr.push(matjson::makeObject({{"r", keep[i]->kind == ChatMessage::Kind::User ? "u" : "c"},
                                          {"t", keep[i]->text}, {"i", ids}}));
        }
    }
    Mod::get()->setSavedValue(historyKey(), arr);
}

// ------------------------------------------------------------------------------------------------
// chat tab
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildChat() {
    float scrollH = CH - 60.f;
    auto bg = CCLayerColor::create({0, 0, 0, 105}, CW, scrollH);
    bg->setPosition({X0, Y0 + 60.f});
    m_content->addChild(bg);

    m_scroll = ScrollLayer::create({CW - 8.f, scrollH - 4.f});
    m_scroll->ignoreAnchorPointForPosition(false);
    m_scroll->setAnchorPoint({0.5f, 0.5f});
    m_scroll->setPosition({X0 + CW / 2.f, Y0 + 60.f + scrollH / 2.f});
    auto layout = ColumnLayout::create();
    layout->setAxisReverse(true);
    layout->setAxisAlignment(AxisAlignment::End);
    layout->setAutoGrowAxis(scrollH - 4.f);
    layout->setGap(6.f);
    m_scroll->m_contentLayer->setLayout(layout);
    m_content->addChild(m_scroll);

    size_t start = m_history.size() > 30 ? m_history.size() - 30 : 0;
    for (size_t i = start; i < m_history.size(); ++i) m_scroll->m_contentLayer->addChild(createCard(m_history[i]));
    m_scroll->m_contentLayer->updateLayout();
    scrollToBottom();

    // suggestion chips (tap = send immediately)
    std::vector<std::string> chips;
    if (m_focus.source == LevelFocus::Source::Level && m_focus.active)
        chips = {tr(S::CHIP_L1, m_ui), tr(S::CHIP_L2, m_ui), tr(S::CHIP_L3, m_ui), tr(S::CHIP_L4, m_ui)};
    else if (m_focus.source == LevelFocus::Source::Editor)
        chips = {tr(S::CHIP_E1, m_ui), tr(S::CHIP_E2, m_ui), tr(S::CHIP_E3, m_ui), tr(S::CHIP_E4, m_ui)};
    else
        chips = {tr(S::CHIP_M1, m_ui), tr(S::CHIP_M2, m_ui), tr(S::CHIP_M3, m_ui), tr(S::CHIP_M4, m_ui)};

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_content->addChild(menu);

    std::vector<ButtonSprite*> sprs;
    float total = 0.f;
    for (auto& c : chips) {
        auto spr = ButtonSprite::create(c.c_str(), "goldFont.fnt", "GJ_button_04.png", 0.5f);
        spr->setScale(0.42f);
        sprs.push_back(spr);
        total += spr->getScaledContentSize().width;
    }
    float gap = 5.f;
    total += gap * (chips.size() - 1);
    float k = std::min(1.f, (CW - 8.f) / total);
    total *= k;
    float cursor = X0 + CW / 2.f - total / 2.f;
    for (size_t i = 0; i < chips.size(); ++i) {
        sprs[i]->setScale(sprs[i]->getScale() * k);
        auto w = sprs[i]->getScaledContentSize().width;
        std::string text = chips[i];
        auto btn = CCMenuItemExt::createSpriteExtra(sprs[i], [this, text](CCObject*) { this->submit(text); });
        btn->setPosition({cursor + w / 2.f, Y0 + 46.f});
        menu->addChild(btn);
        cursor += w + gap * k;
    }

    // input row
    m_input = TextInput::create(300.f, "");
    m_input->setCommonFilter(CommonFilter::Any);
    m_input->setPlaceholder(tr(S::PLACEHOLDER, m_ui));
    m_input->setPosition({X0 + 152.f, Y0 + 18.f});
    m_input->setString(m_draft);
    m_input->setCallback([this](std::string const& str) {
        if (m_inInputCb) return;
        if (!str.empty() && (str.back() == '\n' || str.back() == '\r')) {
            std::string clean = str;
            while (!clean.empty() && (clean.back() == '\n' || clean.back() == '\r')) clean.pop_back();
            m_inInputCb = true;
            m_input->setString(clean);
            m_inInputCb = false;
            if (!clean.empty() && !m_waiting) this->onSendOrStop();
        }
    });
    m_content->addChild(m_input);

    auto sendMenu = CCMenu::create();
    sendMenu->setPosition({0.f, 0.f});
    m_content->addChild(sendMenu);
    m_sendBtn = makeButton(sendMenu, tr(m_waiting ? S::BTN_STOP : S::BTN_SEND, m_ui), m_waiting ? "GJ_button_06.png" : "GJ_button_01.png",
                           0.7f, 0.7f, {X0 + CW - 44.f, Y0 + 18.f}, [this] { this->onSendOrStop(); });

    if (m_waiting) showTyping();
}

CCNode* CoachPopup::createCard(ChatMessage const& msg) {
    bool isUser = msg.kind == ChatMessage::Kind::User;
    bool isConsent = msg.kind == ChatMessage::Kind::Consent;
    std::string clean = isUser ? msg.text : txt::sanitizeForChat(msg.text);

    constexpr float cardW = 384.f, headerH = 16.f, padX = 8.f, padY = 5.f;
    auto area = TextArea::create(clean, "chatFont.fnt", 0.62f, cardW - padX * 2.f, {0.f, 1.f}, 12.f, false, 0);
    area->setColor(isUser ? ccColor3B{215, 242, 255} : ccColor3B{245, 245, 245});
    float textH = std::max(12.f, area->getContentHeight());
    float totalH = headerH + textH + padY * 2.f;

    auto card = CCNode::create();
    card->setContentSize({cardW, totalH});
    ccColor4B bgc = isUser ? ccColor4B{24, 62, 102, 165} : isConsent ? ccColor4B{70, 50, 20, 190} : ccColor4B{28, 32, 46, 185};
    auto bg = CCLayerColor::create(bgc, cardW, totalH);
    card->addChild(bg);

    auto who = makeLabel(isUser ? tr(S::YOU, m_ui) : "GD Coach", "goldFont.fnt", 0.4f, {padX, totalH - headerH / 2.f - 1.f}, {0.f, 0.5f});
    card->addChild(who);

    auto menu = CCMenu::create();
    menu->setPosition({cardW - padX, totalH - headerH / 2.f - 1.f});
    menu->setAnchorPoint({1.f, 0.5f});
    menu->setContentSize({280.f, 16.f});
    auto rl = RowLayout::create();
    rl->setGap(4.f);
    rl->setAxisAlignment(AxisAlignment::End);
    menu->setLayout(rl);

    auto addAct = [&](std::string const& label, char const* bgSpr, std::function<void()> cb) {
        auto spr = ButtonSprite::create(label.c_str(), "goldFont.fnt", bgSpr, 0.45f);
        spr->setScale(0.34f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [cb](CCObject*) { cb(); });
        menu->addChild(btn);
    };

    if (isConsent) {
        addAct(tr(S::BTN_YES, m_ui), "GJ_button_01.png", [this] { this->onConsent(true); });
        addAct(tr(S::BTN_NO, m_ui), "GJ_button_06.png", [this] { this->onConsent(false); });
    } else if (!isUser) {
        if (msg.canAskOnline && !msg.question.empty()) {
            std::string q = msg.question;
            addAct(tr(S::BTN_ONLINE, m_ui), "GJ_button_02.png", [this, q] { this->submit(q, true); });
        }
        for (int id : msg.ids) {
            if (id <= 0) continue;
            addAct(txt::trim(trf(S::BTN_OPEN_FMT, m_ui, {std::to_string(id)})), "GJ_button_04.png", [this, id] { this->openLevel(id); });
        }
        addAct(tr(S::BTN_COPY, m_ui), "GJ_button_05.png", [clean] { geode::utils::clipboard::write(clean); });
    }
    menu->updateLayout();
    card->addChild(menu);

    area->setAnchorPoint({0.f, 1.f});
    area->setPosition({padX, totalH - headerH - padY + 2.f});
    card->addChild(area);
    return card;
}

void CoachPopup::scrollToBottom() {
    if (!m_scroll) return;
    m_scroll->m_contentLayer->updateLayout();
    float contentH = m_scroll->m_contentLayer->getContentSize().height;
    float viewH = m_scroll->getContentSize().height;
    if (contentH > viewH + 1.f) m_scroll->m_contentLayer->setPositionY(0.f);
    else m_scroll->moveToTop();
}

void CoachPopup::appendMessage(ChatMessage m) {
    m_history.push_back(std::move(m));
    if (m_history.size() > 80) m_history.erase(m_history.begin());
    if (m_tab == Tab::Chat && m_scroll) {
        m_scroll->m_contentLayer->addChild(createCard(m_history.back()));
        scrollToBottom();
    }
}

void CoachPopup::showTyping() {
    if (m_typingCard || !m_scroll) return;
    m_typingCard = CCNode::create();
    m_typingCard->setContentSize({384.f, 20.f});
    m_typingCard->addChild(CCLayerColor::create({28, 32, 46, 150}, 384.f, 20.f));
    m_typingLbl = makeLabel(std::string(tr(S::THINKING, m_ui)) + "...", "chatFont.fnt", 0.6f, {10.f, 10.f}, {0.f, 0.5f});
    m_typingCard->addChild(m_typingLbl);
    m_scroll->m_contentLayer->addChild(m_typingCard);
    scrollToBottom();
}

void CoachPopup::hideTyping() {
    if (m_typingCard) {
        m_typingCard->removeFromParent();
        m_typingCard = nullptr;
        m_typingLbl = nullptr;
        if (m_scroll) scrollToBottom();
    }
}

void CoachPopup::setWaiting(bool w) {
    m_waiting = w;
    m_elapsed = 0.f;
    m_dotTimer = 0.f;
    m_dots = 0;
    if (m_sendBtn) setButton(m_sendBtn, tr(w ? S::BTN_STOP : S::BTN_SEND, m_ui), w ? "GJ_button_06.png" : "GJ_button_01.png", 0.7f, 0.7f);
    if (w) showTyping(); else hideTyping();
}

void CoachPopup::onSendOrStop() {
    if (m_waiting) {
        ++m_reqId;                 // late replies are ignored
        setWaiting(false);
        m_hasPending = false;
        return;
    }
    if (m_input) this->submit(m_input->getString());
}

void CoachPopup::submit(std::string text, bool forceOnline) {
    text = txt::trim(text);
    if (text.empty() || m_waiting) return;
    text = txt::truncateUtf8(text, 500);
    if (m_input) { m_inInputCb = true; m_input->setString(""); m_inInputCb = false; }
    m_draft.clear();

    if (!forceOnline) {
        ChatMessage u;
        u.kind = ChatMessage::Kind::User;
        u.text = text;
        appendMessage(std::move(u));
    }

    RouterCtx ctx;
    ctx.ui = m_ui;
    ctx.focus = &m_focus;
    ctx.profile = &m_profile;
    bool online = brain::available() && cfg::consent() != 2;
    ctx.onlineAvailable = online;
    LocalAnswer la = router::answer(text, ctx);

    bool wantOnline = online && (forceOnline || la.confidence < 0.55f || websearch::wants(text));
    if (!wantOnline) {
        respondLocal(la, text, online);
        return;
    }
    if (cfg::consent() == 0) {
        askConsent(text, la);
        return;
    }
    startOnline(text, la);
}

void CoachPopup::respondLocal(LocalAnswer const& la, std::string const& question, bool canOnline) {
    ChatMessage c;
    c.text = la.text;
    c.ids = la.ids;
    c.canAskOnline = canOnline && la.confidence < 0.95f;
    c.question = question;
    appendMessage(std::move(c));
    if (la.gddlLookup > 0) startGddl(la.gddlLookup, la.lang);
}

void CoachPopup::askConsent(std::string const& question, LocalAnswer const& la) {
    m_hasPending = true;
    m_pendingQuestion = question;
    m_pendingLocal = la;
    ChatMessage c;
    c.kind = ChatMessage::Kind::Consent;
    c.text = tr(S::CONSENT, m_ui);
    appendMessage(std::move(c));
}

void CoachPopup::onConsent(bool yes) {
    defer([this, yes] {
        cfg::setConsent(yes ? 1 : 2);
        m_history.erase(std::remove_if(m_history.begin(), m_history.end(),
                                       [](ChatMessage const& m) { return m.kind == ChatMessage::Kind::Consent; }),
                        m_history.end());
        if (m_tab == Tab::Chat) rebuild(); else refreshChrome();
        if (!m_hasPending) return;
        m_hasPending = false;
        auto q = m_pendingQuestion;
        auto la = m_pendingLocal;
        if (yes) startOnline(q, la);
        else respondLocal(la, q, false);
    });
}

std::vector<int> CoachPopup::verifiedIds(std::string const& text, LocalAnswer const& la) const {
    std::vector<int> out;
    for (int id : txt::extractIDs(text, 6)) {
        bool ok = lists::isKnown(id) || id == m_focus.id ||
                  std::find(la.ids.begin(), la.ids.end(), id) != la.ids.end();
        if (ok && out.size() < 3) out.push_back(id);      // never offer an ID the model may have invented
    }
    return out;
}

void CoachPopup::startOnline(std::string const& question, LocalAnswer const& la) {
    m_pendingQuestion = question;
    m_pendingLocal = la;
    int rid = ++m_reqId;
    setWaiting(true);
    if (websearch::wants(question)) {            // songs / Newgrounds / "search the web": add unverified web results as context
        websearch::run(m_searchHolder, websearch::makeQuery(question), [this, rid, question, la](bool ok, std::vector<SearchHit> hits) {
            if (rid != m_reqId || !m_waiting) return;
            LocalAnswer la2 = la;
            if (ok) la2.grounding += "\nWEB RESULTS (unverified, from a web search):\n" + websearch::format(hits);
            this->sendAsk(rid, question, la2);
        });
        return;
    }
    sendAsk(rid, question, la);
}

void CoachPopup::sendAsk(int rid, std::string const& question, LocalAnswer const& la) {
    std::vector<Turn> turns;
    std::vector<ChatMessage const*> recent;
    for (auto const& m : m_history) if (m.kind != ChatMessage::Kind::Consent) recent.push_back(&m);
    size_t from = recent.size() > 8 ? recent.size() - 8 : 0;
    for (size_t i = from; i < recent.size(); ++i) {
        bool user = recent[i]->kind == ChatMessage::Kind::User;
        if (turns.empty() && !user) continue;           // conversations must start with the user
        turns.push_back({user ? "user" : "assistant", recent[i]->text});
    }
    if (turns.empty() || turns.back().role != "user") turns.push_back({"user", question});

    std::string profileSummary = cfg::shareProfile() ? router::compactProfile(m_profile) : std::string();
    std::string sys = brain::systemPrompt(la.lang, cfg::concise(), la.grounding, m_focus, profileSummary);
    brain::ask(m_chatHolder, std::move(sys), std::move(turns), [this, rid](bool ok, std::string out) {
        this->finishOnline(rid, ok, std::move(out));
    });
}

void CoachPopup::finishOnline(int rid, bool ok, std::string out) {
    if (rid != m_reqId || !m_waiting) return;           // cancelled, timed out or superseded
    ++m_reqId;
    setWaiting(false);
    auto la = m_pendingLocal;
    auto q = m_pendingQuestion;
    if (ok) {
        ChatMessage c;
        c.text = out;
        c.ids = verifiedIds(out, la);
        appendMessage(std::move(c));
        return;
    }
    ChatMessage e;
    e.text = trf(S::ERR_ONLINE_FMT, m_ui, {out});
    appendMessage(std::move(e));
    respondLocal(la, q, false);
}

void CoachPopup::startGddl(int id, Lang L) {
    lists::gddl(m_gddlHolder, id, [this, L](bool ok, double tier, double enj, bool hasEnj) {
        ChatMessage c;
        if (!ok) c.text = tr(S::L_GDDL_NONE, L);
        else if (hasEnj) c.text = trf(S::L_GDDL_FMT, L, {num(tier, 0), num(enj, 1)});
        else c.text = trf(S::L_GDDL_NOENJ_FMT, L, {num(tier, 0)});
        this->appendMessage(std::move(c));
    });
}

void CoachPopup::onClear() {
    if (!m_clearArmed) {
        m_clearArmed = true;
        m_clearTimer = 3.f;
        setButton(m_clearBtn, tr(S::BTN_CONFIRM, m_ui), "GJ_button_06.png", 0.5f, 0.55f);
        return;
    }
    m_clearArmed = false;
    setButton(m_clearBtn, tr(S::BTN_CLEAR, m_ui), "GJ_button_06.png", 0.5f, 0.55f);
    ++m_reqId;
    m_waiting = false;
    m_hasPending = false;
    m_history.clear();
    Mod::get()->setSavedValue(historyKey(), matjson::Value::array());
    addGreeting();
    this->defer([this] { this->showTab(Tab::Chat); });
}

// ------------------------------------------------------------------------------------------------
// shared: scrollable text block
// ------------------------------------------------------------------------------------------------

void CoachPopup::addTextScroll(std::string const& text, float x, float y, float w, float h) {
    auto bg = CCLayerColor::create({0, 0, 0, 105}, w, h);
    bg->setPosition({x, y});
    m_content->addChild(bg);

    auto scroll = ScrollLayer::create({w - 8.f, h - 4.f});
    scroll->ignoreAnchorPointForPosition(false);
    scroll->setAnchorPoint({0.5f, 0.5f});
    scroll->setPosition({x + w / 2.f, y + h / 2.f});

    auto area = TextArea::create(txt::sanitizeForChat(text), "chatFont.fnt", 0.64f, w - 28.f, {0.f, 1.f}, 12.f, false, 0);
    float contentH = std::max(h - 4.f, area->getContentHeight() + 16.f);
    scroll->m_contentLayer->setContentSize({w - 8.f, contentH});
    area->setAnchorPoint({0.f, 1.f});
    area->setPosition({10.f, contentH - 8.f});
    scroll->m_contentLayer->addChild(area);
    m_content->addChild(scroll);
    scroll->moveToTop();
}

// ------------------------------------------------------------------------------------------------
// profile tab
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildProfile() {
    addTextScroll(router::profileText(m_profile, m_ui), X0, Y0 + 30.f, CW, CH - 30.f);
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_content->addChild(menu);
    makeButton(menu, tr(S::BTN_REFRESH, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + 50.f, Y0 + 14.f}, [this] {
        this->defer([this] {
            m_profile = profile::scan();
            startListsLoad();
            rebuild();
        });
    });
}

// ------------------------------------------------------------------------------------------------
// discover tab
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildDiscover() {
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_content->addChild(menu);

    float top = Y0 + CH - 12.f;
    makeButton(menu, m_dNlw ? "NLW" : (m_dSrc == ListId::AREDL ? "AREDL" : "Pointercrate"), "GJ_button_05.png", 0.5f, 0.6f, {X0 + 46.f, top}, [this] {
        this->defer([this] {
            if (m_dNlw) { m_dNlw = false; m_dSrc = ListId::AREDL; }
            else if (m_dSrc == ListId::AREDL) m_dSrc = ListId::PC;
            else m_dNlw = true;
            m_dStart = 1;
            m_dMode = 0;
            rebuild();
        });
    });
    if (m_dNlw) { buildDiscoverNlw(menu, top); return; }
    S modeKeys[4] = {S::D_NEXT, S::D_SAME, S::D_WARM, S::D_BROWSE};
    for (int i = 0; i < 4; ++i) {
        makeButton(menu, tr(modeKeys[i], m_ui), m_dMode == i ? "GJ_button_01.png" : "GJ_button_04.png", 0.5f, 0.6f,
                   {X0 + 128.f + i * 66.f, top}, [this, i] {
                       this->defer([this, i] { m_dMode = i; rebuild(); });
                   });
    }

    float listTop = top - 18.f;
    if (m_dMode == 3) {
        makeButton(menu, "-20", "GJ_button_04.png", 0.5f, 0.55f, {X0 + 30.f, top - 26.f}, [this] {
            this->defer([this] { m_dStart = std::max(1, m_dStart - 20); rebuild(); });
        });
        makeButton(menu, "+20", "GJ_button_04.png", 0.5f, 0.55f, {X0 + 90.f, top - 26.f}, [this] {
            this->defer([this] { m_dStart += 20; rebuild(); });
        });
        m_content->addChild(makeLabel("#" + std::to_string(m_dStart) + " - #" + std::to_string(m_dStart + 19), "chatFont.fnt", 0.6f, {X0 + 60.f + 80.f, top - 26.f}));
        listTop = top - 40.f;
    }
    float listH = listTop - Y0;

    auto st = lists::state(m_dSrc);
    if (st != lists::State::Ready) {
        std::string msg = st == lists::State::Failed ? tr(S::LISTS_FAIL, m_ui) : tr(S::LISTS_LOADING, m_ui);
        m_content->addChild(makeLabel(msg, "chatFont.fnt", 0.7f, {X0 + CW / 2.f, Y0 + CH / 2.f}));
        if (st == lists::State::Failed || st == lists::State::Idle) {
            makeButton(menu, tr(S::BTN_REFRESH, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + CW / 2.f, Y0 + CH / 2.f - 28.f}, [this] {
                this->defer([this] { startListsLoad(); rebuild(); });
            });
        }
        return;
    }

    std::vector<ListLevel const*> rows;
    switch (m_dMode) {
        case 0: rows = router::pickBucket(m_dSrc, Bucket::Step, 12); break;
        case 1: rows = router::pickBucket(m_dSrc, Bucket::Same, 12); break;
        case 2: rows = router::pickBucket(m_dSrc, Bucket::Warm, 12); break;
        default:
            for (auto const& l : lists::all(m_dSrc)) if (l.pos >= m_dStart && l.pos < m_dStart + 20) rows.push_back(&l);
    }

    auto bg = CCLayerColor::create({0, 0, 0, 105}, CW, listH);
    bg->setPosition({X0, Y0});
    m_content->addChild(bg);
    if (rows.empty()) {
        m_content->addChild(makeLabel(tr(S::D_EMPTY, m_ui), "chatFont.fnt", 0.7f, {X0 + CW / 2.f, Y0 + listH / 2.f}));
        return;
    }

    m_scroll = ScrollLayer::create({CW - 8.f, listH - 4.f});
    m_scroll->ignoreAnchorPointForPosition(false);
    m_scroll->setAnchorPoint({0.5f, 0.5f});
    m_scroll->setPosition({X0 + CW / 2.f, Y0 + listH / 2.f});
    auto layout = ColumnLayout::create();
    layout->setAxisReverse(true);
    layout->setAxisAlignment(AxisAlignment::End);
    layout->setAutoGrowAxis(listH - 4.f);
    layout->setGap(3.f);
    m_scroll->m_contentLayer->setLayout(layout);

    for (auto* l : rows) {
        constexpr float rowW = CW - 12.f, rowH = 24.f;
        auto row = CCNode::create();
        row->setContentSize({rowW, rowH});
        bool done = profile::completed(l->gdId);
        row->addChild(CCLayerColor::create(done ? ccColor4B{20, 70, 30, 120} : ccColor4B{28, 32, 46, 150}, rowW, rowH));
        std::string t = "#" + std::to_string(l->pos) + "  " + txt::truncateUtf8(l->name, 30);
        if (l->hasTier) t += "   T" + num(l->tier, 0);
        row->addChild(makeLabel(t, "chatFont.fnt", 0.6f, {8.f, rowH / 2.f}, {0.f, 0.5f}));
        auto rm = CCMenu::create();
        rm->setPosition({0.f, 0.f});
        row->addChild(rm);
        int id = l->gdId;
        makeButton(rm, txt::trim(trf(S::BTN_OPEN_FMT, m_ui, {""})), "GJ_button_04.png", 0.5f, 0.5f, {rowW - 34.f, rowH / 2.f},
                   [this, id] { this->openLevel(id); });
        m_scroll->m_contentLayer->addChild(row);
    }
    m_content->addChild(m_scroll);
    m_scroll->m_contentLayer->updateLayout();
    m_scroll->moveToTop();
}

// Non-Listworthy sheet browser: fun / short / long / browse. No IDs in the sheet, so rows have no "Open" button.
void CoachPopup::buildDiscoverNlw(CCMenu* menu, float top) {
    S keys[4] = {S::D_NLW_FUN, S::D_NLW_SHORT, S::D_NLW_LONG, S::D_BROWSE};
    for (int i = 0; i < 4; ++i) {
        makeButton(menu, tr(keys[i], m_ui), m_dMode == i ? "GJ_button_01.png" : "GJ_button_04.png", 0.5f, 0.6f,
                   {X0 + 128.f + i * 66.f, top}, [this, i] {
                       this->defer([this, i] { m_dMode = i; m_dStart = 1; rebuild(); });
                   });
    }
    float listTop = top - 18.f;
    if (m_dMode == 3) {
        makeButton(menu, "-20", "GJ_button_04.png", 0.5f, 0.55f, {X0 + 30.f, top - 26.f}, [this] {
            this->defer([this] { m_dStart = std::max(1, m_dStart - 20); rebuild(); });
        });
        makeButton(menu, "+20", "GJ_button_04.png", 0.5f, 0.55f, {X0 + 90.f, top - 26.f}, [this] {
            this->defer([this] { if (m_dStart + 20 <= (int)nlw::all().size()) m_dStart += 20; rebuild(); });
        });
        listTop = top - 40.f;
    }
    float listH = listTop - Y0;
    if (nlw::state() != nlw::State::Ready) {
        bool failed = nlw::state() == nlw::State::Failed;
        m_content->addChild(makeLabel(failed ? tr(S::N_FAIL, m_ui) : tr(S::LISTS_LOADING, m_ui), "chatFont.fnt", 0.6f, {X0 + CW / 2.f, Y0 + CH / 2.f}));
        if (failed || nlw::state() == nlw::State::Idle) {
            makeButton(menu, tr(S::BTN_REFRESH, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + CW / 2.f, Y0 + CH / 2.f - 28.f}, [this] {
                this->defer([this] { nlw::setState(nlw::State::Idle); nlw::load(m_nlwHolder, [this](bool) { this->onListsChanged(); }); rebuild(); });
            });
        }
        return;
    }
    std::vector<NlwLevel const*> rows;
    if (m_dMode == 3) {
        auto const& all = nlw::all();
        for (int i = m_dStart - 1; i < (int)all.size() && i < m_dStart + 19; ++i) rows.push_back(&all[i]);
    } else {
        NlwQuery q; q.n = 30;
        if (m_dMode == 0) q.minEnjoyment = 70;
        if (m_dMode == 1) q.maxLenSec = 75;
        if (m_dMode == 2) q.minLenSec = 150;
        rows = nlw::query(q);
    }
    auto bg = CCLayerColor::create({0, 0, 0, 105}, CW, listH);
    bg->setPosition({X0, Y0});
    m_content->addChild(bg);
    if (rows.empty()) {
        m_content->addChild(makeLabel(tr(S::D_EMPTY, m_ui), "chatFont.fnt", 0.7f, {X0 + CW / 2.f, Y0 + listH / 2.f}));
        return;
    }
    m_scroll = ScrollLayer::create({CW - 8.f, listH - 4.f});
    m_scroll->ignoreAnchorPointForPosition(false);
    m_scroll->setAnchorPoint({0.5f, 0.5f});
    m_scroll->setPosition({X0 + CW / 2.f, Y0 + listH / 2.f});
    auto layout = ColumnLayout::create();
    layout->setAxisReverse(true);
    layout->setAxisAlignment(AxisAlignment::End);
    layout->setAutoGrowAxis(listH - 4.f);
    layout->setGap(3.f);
    m_scroll->m_contentLayer->setLayout(layout);
    for (auto* l : rows) {
        constexpr float rowW = CW - 12.f, rowH = 28.f;
        auto row = CCNode::create();
        row->setContentSize({rowW, rowH});
        row->addChild(CCLayerColor::create(ccColor4B{28, 32, 46, 150}, rowW, rowH));
        row->addChild(makeLabel(txt::truncateUtf8(l->name, 28) + "  - " + txt::truncateUtf8(l->creator, 22), "chatFont.fnt", 0.55f, {8.f, rowH - 8.f}, {0.f, 0.5f}));
        row->addChild(makeLabel(txt::truncateUtf8(l->tier + " | " + l->skillsRaw, 60), "chatFont.fnt", 0.42f, {8.f, 7.f}, {0.f, 0.5f}));
        std::string right = (l->lengthText.empty() ? "?" : l->lengthText) + "   enj " + (l->enjoyment >= 0 ? std::to_string(l->enjoyment) : "?");
        row->addChild(makeLabel(right, "chatFont.fnt", 0.55f, {rowW - 8.f, rowH / 2.f}, {1.f, 0.5f}));
        m_scroll->m_contentLayer->addChild(row);
    }
    m_content->addChild(m_scroll);
    m_scroll->m_contentLayer->updateLayout();
    m_scroll->moveToTop();
}

// ------------------------------------------------------------------------------------------------
// library tab
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildLibrary() {
    struct Cat { KbCat cat; S name; };
    static const Cat cats[6] = {{KbCat::Triggers, S::C_TRIGGERS}, {KbCat::Deco, S::C_DECO}, {KbCat::Editor, S::C_EDITOR},
                                {KbCat::Game, S::C_GAME}, {KbCat::Practice, S::C_PRACTICE}, {KbCat::Community, S::C_COMMUNITY}};
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_content->addChild(menu);
    Lang KL = m_ui == Lang::ES ? Lang::ES : Lang::EN;

    // level 0: categories
    if (m_libCat < 0) {
        for (int i = 0; i < 6; ++i) {
            int c = i % 3, r = i / 3;
            makeButton(menu, tr(cats[i].name, m_ui), "GJ_button_04.png", 0.7f, 0.85f,
                       {X0 + CW / 2.f + (c - 1) * 125.f, Y0 + CH - 55.f - r * 55.f}, [this, i] {
                           this->defer([this, i] { m_libCat = i; m_libEntry = nullptr; rebuild(); });
                       });
        }
        return;
    }

    makeButton(menu, tr(S::BTN_BACK, m_ui), "GJ_button_06.png", 0.5f, 0.6f, {X0 + 30.f, Y0 + CH - 12.f}, [this] {
        this->defer([this] {
            if (m_libEntry) m_libEntry = nullptr; else m_libCat = -1;
            rebuild();
        });
    });

    // level 2: one entry
    if (m_libEntry) {
        std::string title = kb::title(*m_libEntry, KL);
        m_content->addChild(makeLabel(title, "goldFont.fnt", 0.5f, {X0 + CW / 2.f + 20.f, Y0 + CH - 12.f}));
        addTextScroll(kb::body(*m_libEntry, KL), X0, Y0 + 30.f, CW, CH - 56.f);
        makeButton(menu, tr(S::BTN_ASK, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + CW / 2.f, Y0 + 14.f}, [this, title] {
            this->defer([this, title] { m_tab = Tab::Chat; rebuild(); this->submit(title); });
        });
        return;
    }

    // level 1: entries of the category
    auto entries = kb::byCat(cats[m_libCat].cat);
    m_content->addChild(makeLabel(tr(cats[m_libCat].name, m_ui), "goldFont.fnt", 0.5f, {X0 + CW / 2.f + 20.f, Y0 + CH - 12.f}));
    float listH = CH - 30.f;
    auto bg = CCLayerColor::create({0, 0, 0, 105}, CW, listH);
    bg->setPosition({X0, Y0});
    m_content->addChild(bg);

    m_scroll = ScrollLayer::create({CW - 8.f, listH - 4.f});
    m_scroll->ignoreAnchorPointForPosition(false);
    m_scroll->setAnchorPoint({0.5f, 0.5f});
    m_scroll->setPosition({X0 + CW / 2.f, Y0 + listH / 2.f});
    auto layout = ColumnLayout::create();
    layout->setAxisReverse(true);
    layout->setAxisAlignment(AxisAlignment::End);
    layout->setAutoGrowAxis(listH - 4.f);
    layout->setGap(3.f);
    m_scroll->m_contentLayer->setLayout(layout);
    for (auto* e : entries) {
        constexpr float rowW = CW - 12.f, rowH = 26.f;
        auto row = CCNode::create();
        row->setContentSize({rowW, rowH});
        row->addChild(CCLayerColor::create({28, 32, 46, 150}, rowW, rowH));
        auto rm = CCMenu::create();
        rm->setPosition({0.f, 0.f});
        row->addChild(rm);
        std::string label = txt::truncateUtf8(kb::title(*e, KL), 40);
        auto spr = ButtonSprite::create(label.c_str(), "goldFont.fnt", "GJ_button_04.png", 0.5f);
        spr->setScale(0.6f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, e](CCObject*) {
            this->defer([this, e] { m_libEntry = e; rebuild(); });
        });
        btn->setPosition({btn->getContentSize().width / 2.f + 6.f, rowH / 2.f});
        rm->addChild(btn);
        m_scroll->m_contentLayer->addChild(row);
    }
    m_content->addChild(m_scroll);
    m_scroll->m_contentLayer->updateLayout();
    m_scroll->moveToTop();
}
