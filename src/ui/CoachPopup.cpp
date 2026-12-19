#include "CoachPopup.hpp"
#include <unordered_map>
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
#include <ctime>

using namespace geode::prelude;
using namespace i18n;

namespace {

constexpr float W = 520.f, H = 300.f;
constexpr float X0 = 112.f, Y0 = 34.f, CW = 396.f, CH = 208.f;     // content area
constexpr long long kCacheTtl = 6 * 3600;                           // reuse an online answer for 6 h

std::string num(double v, int d) { char b[40]; std::snprintf(b, sizeof b, "%.*f", d, v); return b; }
long long nowSec() { return static_cast<long long>(std::time(nullptr)); }
std::string ageText(long long sec) {
    if (sec < 60) sec = 60;
    if (sec < 3600) return std::to_string(sec / 60) + " min";
    if (sec < 48 * 3600) return std::to_string(sec / 3600) + " h";
    return std::to_string(sec / (24 * 3600)) + " d";
}

void setButton(CCMenuItemSpriteExtra* btn, std::string const& label, char const* bg, float fontScale, float sprScale) {
    if (!btn) return;
    auto spr = ButtonSprite::create(label.c_str(), "goldFont.fnt", bg, fontScale);
    spr->setScale(sprScale);
    btn->setNormalImage(spr);
    btn->updateSprite();     // Geode helper: scaled content size, sprite anchor/position and hit area
}

CCMenuItemSpriteExtra* makeButton(CCMenu* menu, std::string const& label, char const* bg, float fontScale,
                                  float sprScale, CCPoint pos, std::function<void()> cb) {
    auto spr = ButtonSprite::create(label.c_str(), "goldFont.fnt", bg, fontScale);
    spr->setScale(sprScale);
    auto btn = CCMenuItemExt::createSpriteExtra(spr, [cb](CCObject*) { cb(); });
    btn->updateSprite();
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


float wordWidth(std::string const& w) {
    static std::unordered_map<std::string, float> cache;
    if (auto it = cache.find(w); it != cache.end()) return it->second;
    auto l = CCLabelBMFont::create(w.c_str(), "chatFont.fnt");
    float width = l ? l->getContentSize().width : 8.f * static_cast<float>(w.size());
    if (cache.size() > 6000) cache.clear();
    cache[w] = width;
    return width;
}

// Word-wraps with real font metrics so the height of a label is known exactly (no TextArea guessing).
std::string wrapText(std::string const& text, float scale, float maxW) {
    float limit = maxW / scale * 0.96f;
    static float spaceW = -1.f;
    if (spaceW < 0.f) spaceW = std::max(4.f, wordWidth("x x") - 2.f * wordWidth("x"));
    std::string out;
    size_t p = 0;
    while (true) {
        size_t e = text.find('\n', p);
        if (e == std::string::npos) e = text.size();
        std::string para = text.substr(p, e - p);
        if (para.empty()) {
            out += '\n';
        } else {
            std::string line; float lw = 0.f;
            size_t i = 0;
            while (i < para.size()) {
                size_t sp = para.find(' ', i);
                if (sp == std::string::npos) sp = para.size();
                std::string w = para.substr(i, sp - i);
                i = sp + 1;
                if (w.empty()) continue;
                float ww = wordWidth(w);
                if (ww > limit) {                                   // very long word: split by characters
                    if (!line.empty()) { out += line; out += '\n'; line.clear(); lw = 0.f; }
                    std::string piece; float pw = 0.f;
                    size_t k = 0;
                    while (k < w.size()) {
                        size_t len = 1;
                        while (k + len < w.size() && (static_cast<unsigned char>(w[k + len]) & 0xC0) == 0x80) ++len;
                        std::string ch = w.substr(k, len);
                        float cw = wordWidth(ch);
                        if (pw + cw > limit && !piece.empty()) { out += piece; out += '\n'; piece.clear(); pw = 0.f; }
                        piece += ch; pw += cw; k += len;
                    }
                    line = piece; lw = pw;
                    continue;
                }
                float add = line.empty() ? ww : spaceW + ww;
                if (lw + add > limit && !line.empty()) { out += line; out += '\n'; line = w; lw = ww; }
                else { if (!line.empty()) line += ' '; line += w; lw += add; }
            }
            if (!line.empty()) { out += line; out += '\n'; }
        }
        if (e >= text.size()) break;
        p = e + 1;
    }
    while (!out.empty() && out.back() == '\n') out.pop_back();
    return out;
}

CCLabelBMFont* wrapLabel(std::string const& text, float scale, float maxW, ccColor3B col) {
    auto l = CCLabelBMFont::create(wrapText(text, scale, maxW).c_str(), "chatFont.fnt");
    l->setScale(scale);
    l->setColor(col);
    l->setAnchorPoint({0.f, 1.f});
    return l;
}
float labelH(CCLabelBMFont* l) { return std::max(10.f, l->getContentSize().height * l->getScale()); }

// Vertical stack with manual positions (no Layout classes). Newest at the bottom when toBottom, else top-aligned.
void stackLayout(ScrollLayer* sc, float gap, float pad, bool toBottom) {
    if (!sc) return;
    auto layer = sc->m_contentLayer;
    float viewH = sc->getContentSize().height, w = sc->getContentSize().width;
    if (!layer->getChildren() || layer->getChildrenCount() == 0) {
        layer->setContentSize({w, viewH});
        layer->setPositionY(0.f);
        return;
    }
    float total = pad * 2.f;
    int n = 0;
    for (auto* node : CCArrayExt<CCNode*>(layer->getChildren())) { total += node->getContentSize().height; ++n; }
    if (n > 1) total += gap * static_cast<float>(n - 1);
    float contentH = std::max(total, viewH);
    layer->setContentSize({w, contentH});
    float cur = contentH - pad;
    for (auto* node : CCArrayExt<CCNode*>(layer->getChildren())) {
        float h = node->getContentSize().height;
        cur -= h;
        node->setAnchorPoint({0.f, 0.f});
        node->setPosition({(w - node->getContentSize().width) / 2.f, cur});
        cur -= gap;
    }
    if (toBottom) layer->setPositionY(0.f); else sc->moveToTop();
}

ScrollLayer* makeStack(CCNode* parent, std::vector<CCNode*> const& nodes, float x, float y, float w, float h, float gap, bool toBottom) {
    auto bg = CCLayerColor::create({0, 0, 0, 105}, w, h);
    bg->setPosition({x, y});
    parent->addChild(bg);
    auto sc = ScrollLayer::create({w - 8.f, h - 4.f});
    sc->ignoreAnchorPointForPosition(false);
    sc->setAnchorPoint({0.5f, 0.5f});
    sc->setPosition({x + w / 2.f, y + h / 2.f});
    for (auto* n : nodes) sc->m_contentLayer->addChild(n);
    stackLayout(sc, gap, 4.f, toBottom);
    parent->addChild(sc);
    return sc;
}

// Card with an optional gold title and a wrapped body.
CCNode* textCard(std::string const& title, std::string const& body, float w, ccColor4B bgc, ccColor3B col = {245, 245, 245}) {
    constexpr float pad = 8.f;
    float titleH = title.empty() ? 0.f : 18.f;
    auto lbl = wrapLabel(body, 0.62f, w - pad * 2.f, col);
    float h = titleH + labelH(lbl) + pad * 2.f;
    auto node = CCNode::create();
    node->setContentSize({w, h});
    node->addChild(CCLayerColor::create(bgc, w, h));
    if (!title.empty()) node->addChild(makeLabel(title, "goldFont.fnt", 0.45f, {pad, h - pad - 5.f}, {0.f, 0.5f}));
    lbl->setPosition({pad, h - pad - titleH});
    node->addChild(lbl);
    return node;
}

// One list row: two text lines, optional right-side text and an "Open" button.
CCNode* levelRow(float w, std::string const& t1, std::string const& t2, std::string const& right, bool done, int id,
                 std::string const& openLabel, std::function<void()> onOpen) {
    constexpr float rowH = 32.f;
    auto row = CCNode::create();
    row->setContentSize({w, rowH});
    row->addChild(CCLayerColor::create(done ? ccColor4B{20, 70, 30, 130} : ccColor4B{28, 32, 46, 160}, w, rowH));
    float rightEdge = w - 6.f - (id > 0 ? 50.f : 0.f);
    auto l1 = makeLabel(txt::truncateUtf8(t1, 34), "chatFont.fnt", 0.6f, {8.f, rowH - 10.f}, {0.f, 0.5f});
    row->addChild(l1);
    auto l2 = makeLabel(txt::truncateUtf8(t2, 64), "chatFont.fnt", 0.42f, {8.f, 8.f}, {0.f, 0.5f});
    l2->setColor({170, 190, 215});
    row->addChild(l2);
    if (!right.empty()) {
        auto r = makeLabel(right, "chatFont.fnt", 0.5f, {rightEdge, rowH / 2.f}, {1.f, 0.5f});
        if (done) r->setColor({140, 240, 150});
        row->addChild(r);
    }
    if (id > 0) {
        auto rm = CCMenu::create();
        rm->setPosition({0.f, 0.f});
        row->addChild(rm);
        makeButton(rm, openLabel, "GJ_button_04.png", 0.5f, 0.5f, {w - 28.f, rowH / 2.f}, std::move(onOpen));
    }
    return row;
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
    loadAnswerCache();
    startListsLoad();
    showTab(Tab::Chat);
    this->schedule(schedule_selector(CoachPopup::tick), 0.05f);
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
    while (!m_deferred.empty()) {          // a deferred fn may defer more; scheduleOnce would drop those
        auto work = std::move(m_deferred);
        m_deferred.clear();
        for (auto& f : work) f();
    }
}

void CoachPopup::tick(float dt) {
    if (!m_deferred.empty()) this->runDeferred(0.f);   // safety net in case scheduleOnce was dropped
    guardScroll();                                     // rows scrolled out of view must never keep live buttons
    Lang wantUi = cfg::uiLang();                       // pick up a language change from Settings without reopening
    if (wantUi != m_ui) {
        m_ui = wantUi;
        rebuild();
    }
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
        this->finishOnline(rid, false, tr(S::ERR_TIMEOUT, m_ui), false);
    }
    // NUEVO: Actualizar label de término GD detectado cada tick
    updateGDTermLabel();
}

// ------------------------------------------------------------------------------------------------
// chrome
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildChrome() {
    auto sz = m_mainLayer->getContentSize();

    auto sep = CCLayerColor::create({255, 255, 255, 40}, 1.f, 216.f);
    sep->setPosition({X0 - 6.f, Y0});
    m_mainLayer->addChild(sep);

    m_content = CCNode::create();
    m_content->setContentSize(sz);
    m_content->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_content);

    m_tabMenu = CCMenu::create();
    m_tabMenu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_tabMenu, 5);

    for (int i = 0; i < 4; ++i) {
        m_tabBtns[i] = makeButton(m_tabMenu, "", "GJ_button_04.png", 0.5f, 0.7f, {54.f, sz.height - 78.f - i * 34.f},
                                  [this, i] { this->defer([this, i] { this->showTab(static_cast<Tab>(i)); }); });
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
    setButton(m_settingsBtn, tr(S::BTN_SETTINGS, m_ui), "GJ_button_05.png", 0.5f, 0.55f);
    setButton(m_clearBtn, tr(m_clearArmed ? S::BTN_CONFIRM : S::BTN_CLEAR, m_ui), "GJ_button_06.png", 0.5f, 0.55f);
}

void CoachPopup::showTab(Tab t) {
    m_tab = t;
    if (t != Tab::Library) { m_libCat = -1; m_libEntry = nullptr; }
    rebuild();
}

void CoachPopup::rebuild() {
    if (m_input) m_draft = m_input->getString();
    m_scrollGuards.clear();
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
    collectScrollGuards();
    guardScroll();
    refreshChrome();
}

void CoachPopup::collectScrollGuards() {
    m_scrollGuards.clear();
    if (!m_scroll || !m_scroll->m_contentLayer) return;
    auto* sc = m_scroll;
    for (auto* row : CCArrayExt<CCNode*>(sc->m_contentLayer->getChildren())) {
        if (!row) continue;
        std::vector<CCNode*> pending{row};
        while (!pending.empty()) {
            auto* n = pending.back();
            pending.pop_back();
            if (!n) continue;
            if (auto* item = typeinfo_cast<CCMenuItem*>(n)) m_scrollGuards.push_back({sc, row, item});
            if (auto* ch = n->getChildren()) for (auto* c : CCArrayExt<CCNode*>(ch)) pending.push_back(c);
        }
    }
}

void CoachPopup::guardScroll() {
    if (!m_scroll || m_scrollGuards.empty()) return;
    CCPoint a = m_scroll->convertToWorldSpace({0.f, 0.f});
    CCSize scSize = m_scroll->getContentSize();
    CCPoint b = m_scroll->convertToWorldSpace({scSize.width, scSize.height});
    float minX = std::min(a.x, b.x), maxX = std::max(a.x, b.x);
    float minY = std::min(a.y, b.y), maxY = std::max(a.y, b.y);
    for (auto& g : m_scrollGuards) {
        if (!g.row || !g.item) continue;
        auto sz = g.item->getContentSize();
        CCPoint c = g.item->convertToWorldSpace({sz.width * 0.5f, sz.height * 0.5f});
        bool inView = g.row->isVisible() && c.x >= minX && c.x <= maxX && c.y >= minY && c.y <= maxY;
        if (inView) {
            if (!g.item->isEnabled()) g.item->setEnabled(true);
            if (!g.item->isVisible()) g.item->setVisible(true);
        } else {
            if (g.item->isEnabled()) g.item->setEnabled(false);
            if (g.item->isVisible()) g.item->setVisible(false);
        }
    }
}

// --- NUEVO: Actualiza el label visual del término GD detectado ---
void CoachPopup::updateGDTermLabel() {
    if (!m_gdTermLabel) return;
    // Limpiar label si no hay término detectado o si el término cambió
    if (m_detectedGDTerm.empty()) {
        m_gdTermLabel->setString("");
        m_gdTermLabel->setVisible(false);
        return;
    }
    // Mostrar el término con un formato corto
    std::string display = "Modo: " + m_detectedGDTerm;
    m_gdTermLabel->setString(display.c_str());
    // Posicionar debajo del input (aproximadamente)
    // El label ya fue posicionado en buildChat(), solo actualizamos el texto
    m_gdTermLabel->setVisible(true);
}
// -----------------------------------------------------------

void CoachPopup::scrollToBottom() {
    if (m_scroll) m_scroll->scrollToBottom();
}

void CoachPopup::startListsLoad(bool force) {
    auto relevant = [this](bool isNlw, ListId id) {
        if (!m_content) return false;
        if (m_tab == Tab::Profile) return !isNlw;                       // Profile only reads AREDL / PC
        if (m_tab == Tab::Discover) return isNlw ? m_dNlw : (!m_dNlw && m_dSrc == id);
        return false;                                                   // Chat / Library do not show list data
    };
    lists::load(ListId::AREDL, m_listHolderA, [this, relevant](bool ok) {
        if (relevant(false, ListId::AREDL)) this->onListsChanged();
        if (ok) lists::loadTags(m_listHolderA, [this](bool) {
            if (m_content && m_tab == Tab::Discover && !m_dNlw && m_dSrc == ListId::AREDL) this->onListsChanged();
        });
    }, force);
    lists::load(ListId::PC, m_listHolderP, [this, relevant](bool) {
        if (relevant(false, ListId::PC)) this->onListsChanged();
    }, force);
    nlw::load(m_nlwHolder, [this, relevant](bool) {
        if (relevant(true, ListId::AREDL)) this->onListsChanged();
    }, force);
}

void CoachPopup::onListsChanged() {
    if (!m_content || m_listsRebuildQueued) return;
    if (m_tab != Tab::Discover && m_tab != Tab::Profile) return;
    m_listsRebuildQueued = true;
    this->defer([this] {                    // coalesces bursts and never rebuilds during a touch callback
        m_listsRebuildQueued = false;
        if (!m_content) return;
        if (m_tab == Tab::Discover || m_tab == Tab::Profile) rebuild();
    });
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

void CoachPopup::loadAnswerCache() {
    m_answerCache.clear();
    auto saved = Mod::get()->getSavedValue<matjson::Value>("answer-cache", matjson::Value::array());
    if (!saved.isArray()) return;
    auto arr = saved.asArray();
    if (!arr) return;
    long long now = nowSec();
    for (auto const& item : arr.unwrap()) {
        ocache::Entry e;
        e.key = item["k"].asString().unwrapOr("");
        e.answer = item["a"].asString().unwrapOr("");
        e.at = static_cast<long long>(item["t"].asInt().unwrapOr(0));
        if (e.key.empty() || e.answer.empty()) continue;
        if (now - e.at > kCacheTtl || e.at > now + 300) continue;   // expired or clock-skewed
        m_answerCache.push_back(std::move(e));
    }
}

void CoachPopup::saveAnswerCache() {
    auto arr = matjson::Value::array();
    for (auto const& e : m_answerCache) {
        arr.push(matjson::makeObject({{"k", e.key}, {"a", e.answer}, {"t", e.at}}));
    }
    Mod::get()->setSavedValue("answer-cache", arr);
}

bool CoachPopup::tryCachedAnswer(std::string const& question, LocalAnswer const& la, bool canOnline) {
    long long now = nowSec();
    auto* e = ocache::find(m_answerCache, ocache::keyOf(question), now, kCacheTtl);
    if (!e) return false;
    long long age = std::max(0LL, now - e->at);
    ChatMessage c;
    c.text = trf(S::CACHE_AGED_FMT, m_ui, {ageText(age)}) + "\n\n" + e->answer;
    c.ids = verifiedIds(e->answer, la);
    c.canAskOnline = canOnline;       // "Online" bypasses the cache and asks for a fresh reply
    c.question = question;
    appendMessage(std::move(c));
    if (la.gddlLookup > 0) startGddl(la.gddlLookup, la.lang);
    return true;
}

// ------------------------------------------------------------------------------------------------
// chat tab
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildChat() {
    float scrollH = CH - 40.f;
    std::vector<CCNode*> cards;
    size_t start = m_history.size() > 30 ? m_history.size() - 30 : 0;
    for (size_t i = start; i < m_history.size(); ++i) cards.push_back(createCard(m_history[i]));
    m_scroll = makeStack(m_content, cards, X0, Y0 + 40.f, CW, scrollH, 6.f, true);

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

    // --- NUEVO: Label de contexto GD detectado ---
    m_gdTermLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_gdTermLabel->setScale(0.45f);
    m_gdTermLabel->setColor({170, 190, 215});
    m_gdTermLabel->setPosition({X0 + 152.f, Y0 + 2.f});
    m_gdTermLabel->setVisible(false);
    m_content->addChild(m_gdTermLabel);
    // Actualizar inmediatamente (quedará vacío hasta que haya un término detectado)
    updateGDTermLabel();
    // -----------------------------------------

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
    std::string clean = isUser ? msg.text : isConsent ? tr(S::CONSENT, m_ui) : txt::sanitizeForChat(msg.text);

    constexpr float cardW = CW - 16.f, headerH = 18.f, padX = 8.f, padY = 6.f;
    auto lbl = wrapLabel(clean, 0.62f, cardW - padX * 2.f, isUser ? ccColor3B{215, 242, 255} : ccColor3B{245, 245, 245});
    float totalH = headerH + labelH(lbl) + padY * 2.f;

    auto card = CCNode::create();
    card->setContentSize({cardW, totalH});
    ccColor4B bgc = isUser ? ccColor4B{24, 62, 102, 165} : isConsent ? ccColor4B{70, 50, 20, 190} : ccColor4B{28, 32, 46, 185};
    card->addChild(CCLayerColor::create(bgc, cardW, totalH));

    float headY = totalH - padY - headerH / 2.f;
    card->addChild(makeLabel(isUser ? tr(S::YOU, m_ui) : "GD Coach", "goldFont.fnt", 0.4f, {padX, headY}, {0.f, 0.5f}));

    auto menu = CCMenu::create();
    menu->setPosition({0.f, headY});
    std::vector<CCMenuItemSpriteExtra*> acts;
    auto addAct = [&](std::string const& label, char const* bgSpr, std::function<void()> cb) {
        auto spr = ButtonSprite::create(label.c_str(), "goldFont.fnt", bgSpr, 0.45f);
        spr->setScale(0.34f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [cb](CCObject*) { cb(); });
        btn->updateSprite();     // so getContentSize() below is the real scaled size
        menu->addChild(btn);
        acts.push_back(btn);
    };
    if (isConsent) {
        addAct(tr(S::BTN_YES, m_ui), "GJ_button_01.png", [this] { this->defer([this] { this->onConsent(true); }); });
        addAct(tr(S::BTN_NO, m_ui), "GJ_button_06.png", [this] { this->defer([this] { this->onConsent(false); }); });
    } else if (!isUser) {
        if (msg.canAskOnline && !msg.question.empty()) {
            std::string q = msg.question;
            addAct(tr(S::BTN_ONLINE, m_ui), "GJ_button_02.png", [this, q] { this->defer([this, q] { this->submit(q, true); }); });
        }
        for (int id : msg.ids) {
            if (id <= 0) continue;
            addAct(txt::trim(trf(S::BTN_OPEN_FMT, m_ui, {std::to_string(id)})), "GJ_button_04.png", [this, id] { this->openLevel(id); });
        }
        addAct(tr(S::BTN_COPY, m_ui), "GJ_button_05.png", [clean] { geode::utils::clipboard::write(clean); });
    }
    float x = cardW - padX;
    for (auto it = acts.rbegin(); it != acts.rend(); ++it) {     // right-aligned, placed by hand
        float bw = (*it)->getContentSize().width;
        (*it)->setPosition({x - bw / 2.f, 0.f});
        x -= bw + 4.f;
    }
    card->addChild(menu);

    lbl->setPosition({padX, totalH - padY - headerH});
    card->addChild(lbl);
    return card;
}

void CoachPopup::scrollToBottom() {
    if (m_scroll) stackLayout(m_scroll, 6.f, 4.f, true);
    collectScrollGuards();       // cards/typing indicator may have been added or re-parented
    guardScroll();
}

void CoachPopup::appendMessage(ChatMessage m) {
    m_history.push_back(std::move(m));
    if (m_history.size() > 80) m_history.erase(m_history.begin());
    if (m_tab == Tab::Chat && m_scroll) {
        Ref<CCNode> typing = m_typingCard;                 // keep it alive while it is re-parented
        if (typing) typing->removeFromParent();
        m_scroll->m_contentLayer->addChild(createCard(m_history.back()));
        if (typing) m_scroll->m_contentLayer->addChild(typing);   // typing indicator stays last
        scrollToBottom();
    }
}

void CoachPopup::showTyping() {
    if (m_typingCard || !m_scroll) return;
    m_typingCard = CCNode::create();
    m_typingCard->setContentSize({CW - 16.f, 22.f});
    m_typingCard->addChild(CCLayerColor::create({28, 32, 46, 150}, CW - 16.f, 22.f));
    m_typingLbl = makeLabel(std::string(tr(S::THINKING, m_ui)) + "...", "chatFont.fnt", 0.6f, {10.f, 11.f}, {0.f, 0.5f});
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
        m_chatHolder.cancel();     // and the requests are aborted
        m_searchHolder.cancel();
        setWaiting(false);
        m_hasPending = false;
        m_pendingHits.clear();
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

    // --- NUEVO: Extraer información de nivel de la pregunta para contexto GD ---
    // Usar el knowledge base para detectar términos GD conocidos en el texto
    std::string gdTerm;
    std::string levelContext;
    // Buscar en el knowledge base (kb::search usa tokens y devuelve hits)
    auto hits = kb::search({txt::split(text, ' ')}, 3);
    for (auto const& hit : hits) {
        if (hit.entry) {
            // Los IDs de entrada tienen nombres como "cube", "wave", "fluke", etc.
            // Recolectar términos que coincidan
            std::string kw = hit.entry->keywords;
            if (!kw.empty()) {
                // Simple check: if any keyword appears in text
                std::vector<std::string> tokens = txt::split(text, ' ');
                for (auto const& tok : tokens) {
                    if (kw.find(tok) != std::string::npos || tok.find(kw) != std::string::npos) {
                        gdTerm = tok;
                        break;
                    }
                }
            }
            if (!gdTerm.empty()) break;
        }
    }
    // Si no se detectó término KB, buscar términos GD básicos en el texto
    if (gdTerm.empty()) {
        std::vector<std::string> gdTerms = {
            "cube", "ship", "fluke", "wave", "jump", "speed", "slow", "reverse",
            "double", "test", "coin", "key", "block", "spike"
        };
        std::vector<std::string> tokens = txt::split(text, ' ');
        for (auto const& tok : tokens) {
            for (auto const& gd : gdTerms) {
                if (tok == gd) {
                    gdTerm = gd;
                    break;
                }
            }
            if (!gdTerm.empty()) break;
        }
    }
    levelContext = gdTerm.empty() ? "" : gdTerm;
    // -----------------------------------------------------------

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
    bool onlineAllowed = brain::available();
    bool online = onlineAllowed && cfg::consent() != 2;   // auto use: declined users are not asked again automatically
    ctx.onlineAvailable = online;
    LocalAnswer la = router::answer(text, ctx);

    // --- NUEVO: Si hay término GD detectado, enriquecer el contexto del profile ---
    // Agregamos el término GD al profile summary para que la IA sepa de qué tipo de nivel habla
    if (!gdTerm.empty()) {
        std::string profSummary = router::compactProfile(m_profile);
        if (!profSummary.empty()) profSummary += " ";
        profSummary += " (tema del jugador: " + gdTerm + ")";
        ctx.profileSummary = profSummary;  // sobreescribimos el summary existente
    }
    // -----------------------------------------------------------

    // Explicit "Online" button (forceOnline) may re-ask for consent after an earlier "No".
    bool wantOnline = onlineAllowed && (forceOnline || (cfg::consent() != 2 && (!la.data || websearch::wants(text))));
    if (!wantOnline) {
        respondLocal(la, text, onlineAllowed);
        return;
    }
    // Explicit "Online" always asks for a fresh reply; ordinary questions reuse a recent answer first.
    if (!forceOnline && tryCachedAnswer(text, la, onlineAllowed)) return;
    if (cfg::consent() != 1) {          // 0 = never asked, 2 = declined before: ask/confirm on explicit request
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
    bool wasPending = m_hasPending;
    m_hasPending = true;
    m_pendingQuestion = question;
    m_pendingLocal = la;
    if (wasPending) return;     // reuse the Yes/No card already on screen; it answers the latest pending question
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
        else respondLocal(la, q, brain::available());   // keeps the bubble's Online button, which can re-ask consent
    });
}

std::vector<int> CoachPopup::verifiedIds(std::string const& text, LocalAnswer const& la) const {
    std::vector<int> out;
    auto add = [&](int id) {
        if (id <= 0 || out.size() >= 3) return;
        if (std::find(out.begin(), out.end(), id) != out.end()) return;
        out.push_back(id);
    };
    for (int id : la.ids) add(id);                 // IDs already verified by the local data layer
    for (int id : txt::extractIDs(text, 6)) {
        bool ok = lists::isKnown(id) || id == m_focus.id ||
                  std::find(la.ids.begin(), la.ids.end(), id) != la.ids.end();
        if (ok) add(id);                           // never offer an ID the model may have invented
    }
    return out;
}

void CoachPopup::startOnline(std::string const& question, LocalAnswer const& la) {
    m_pendingQuestion = question;
    m_pendingLocal = la;
    m_pendingHits.clear();
    int rid = ++m_reqId;
    setWaiting(true);
    // Always ground open-ended answers with fresh keyless web results; if the search fails we still ask with local grounding.
    websearch::run(m_searchHolder, websearch::makeQuery(question), [this, rid, question, la](bool ok, std::vector<SearchHit> hits) {
        if (rid != m_reqId || !m_waiting) return;
        LocalAnswer la2 = la;
        if (ok && !hits.empty()) {
            m_pendingHits = hits;        // kept so a failed/rate-limited AI answer can still show them
            la2.grounding += "\nWEB RESULTS (live web search, unverified - may be wrong or outdated; use only if relevant):\n" +
                             websearch::format(hits);
        }
        // NUEVO: Iniciar carga de listas en paralelo mientras la IA responde
        // Esto permite que los datos de AREDL/PC/NLW estén disponibles para el siguiente step
        if (!m_listsRebuildQueued) {
            this->defer([this] {
                // Cargar listas solo si no estamos en tab de Chat con listas ya cargadas
                // Pero siempre asegurarnos de que el profile tenga datos recientes
                if (m_tab != Tab::Chat || m_listsRebuildQueued) return;
                m_profile = profile::scan();
                startListsLoad(false);  // force=false: keeps existing data if load fails
            });
        }
        this->sendAsk(rid, question, la2);
    });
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

    m_elapsed = 0.f;      // web search time does not eat the AI timeout
    std::string profileSummary = cfg::shareProfile() ? router::compactProfile(m_profile) : std::string();
    
    // --- NUEVO: Enriquecer profileSummary con el término GD detectado en la pregunta ---
    // Esto ayuda a la IA a entender de qué tipo de nivel habla el jugador (wave, fluke, cube, etc.)
    // y a proporcionar una respuesta más precisa en contexto.
    // Revisamos los últimos mensajes del chat en busca de términos GD
    for (auto const& m : recent) {
        std::string txt = m->text;
        // Buscar términos GD simples
        if (txt.find("wave") != std::string::npos || txt.find("fluke") != std::string::npos ||
            txt.find("jump") != std::string::npos || txt.find("cube") != std::string::npos) {
            // Ya fue añadido en submit(), pero por si acaso, lo agregamos aquí también
            if (profileSummary.find("tema del jugador") == std::string::npos) {
                profileSummary += " (tema del jugador: nivel detectado en chat)";
            }
            break;
        }
    }
    // -----------------------------------------------------------
    
    std::string sys = brain::systemPrompt(la.lang, cfg::concise(), la.grounding, m_focus, profileSummary);
    brain::ask(m_chatHolder, std::move(sys), std::move(turns), [this, rid](bool ok, std::string out, bool rateLimited) {
        this->finishOnline(rid, ok, std::move(out), rateLimited);
    });
}

void CoachPopup::finishOnline(int rid, bool ok, std::string out, bool rateLimited) {
    if (rid != m_reqId || !m_waiting) return;           // cancelled, timed out or superseded
    ++m_reqId;
    setWaiting(false);
    auto la = m_pendingLocal;
    auto q = m_pendingQuestion;
    auto hits = std::move(m_pendingHits);
    m_pendingHits.clear();
    if (ok) {
        ocache::put(m_answerCache, ocache::keyOf(q), out, nowSec());
        saveAnswerCache();
        ChatMessage c;
        c.text = out;
        c.ids = verifiedIds(out, la);
        appendMessage(std::move(c));
        if (la.gddlLookup > 0) startGddl(la.gddlLookup, la.lang);
        return;
    }
    // One single coach bubble: friendly notice + the local answer (+ live web hits we already fetched), never two stacked messages.
    std::string note = rateLimited ? std::string(tr(S::ERR_RATE_LIMIT, m_ui)) : trf(S::ERR_ONLINE_FMT, m_ui, {out});
    std::string localText = txt::trim(la.text);
    std::string web = websearch::formatShort(hits);
    if (!web.empty()) web = std::string(tr(S::WEB_UNVERIFIED, m_ui)) + "\n" + web;
    ChatMessage e;
    e.kind = ChatMessage::Kind::Coach;
    e.text = localText.empty() || localText == note ? note : note + "\n\n" + localText;
    if (!web.empty()) e.text += "\n\n" + web;
    e.ids = la.ids;
    e.canAskOnline = true;             // any failed online attempt can be retried from the bubble
    e.question = q;
    appendMessage(std::move(e));
    if (la.gddlLookup > 0) startGddl(la.gddlLookup, la.lang);
}

void CoachPopup::startGddl(int id, Lang L) {
    int gen = m_gddlGen;
    lists::gddl(m_gddlHolder, id, [this, L, gen](bool ok, double tier, double enj, bool hasEnj) {
        if (gen != m_gddlGen) return;      // chat was cleared meanwhile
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
    ++m_gddlGen;
    m_chatHolder.cancel();
    m_searchHolder.cancel();
    m_gddlHolder.cancel();     // no stale GDDL bubble after Clear
    m_waiting = false;
    m_hasPending = false;
    m_pendingLocal = LocalAnswer{};
    m_pendingQuestion.clear();
    m_pendingHits.clear();
    m_history.clear();
    Mod::get()->setSavedValue(historyKey(), matjson::Value::array());
    addGreeting();
    this->defer([this] { this->showTab(Tab::Chat); });
}

// ------------------------------------------------------------------------------------------------
// shared: scrollable text block
// ------------------------------------------------------------------------------------------------

void CoachPopup::addTextScroll(std::string const& text, float x, float y, float w, float h) {
    std::vector<CCNode*> nodes{textCard("", txt::sanitizeForChat(text), w - 16.f, {28, 32, 46, 150})};
    makeStack(m_content, nodes, x, y, w, h, 6.f, false);
}

// ------------------------------------------------------------------------------------------------
// profile tab: summary / completed / in progress / next targets, all as cards
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildProfile() {
    constexpr float cw = CW - 16.f;
    std::vector<CCNode*> nodes;
    for (auto const& sec : router::profileSections(m_profile, m_ui))
        nodes.push_back(textCard(sec.title, sec.body, cw, {28, 32, 46, 170}));

    // next targets: real levels one step above your hardest (verified list data only)
    if (lists::state(ListId::AREDL) == lists::State::Ready) {
        auto picks = router::pickBucket(ListId::AREDL, Bucket::Step, 3);
        if (!picks.empty()) {
            nodes.push_back(textCard(tr(S::PF_NEXT, m_ui), "", cw, {40, 52, 80, 170}));
            for (auto const* l : picks) {
                std::string t2 = l->hasTier ? "T" + num(l->tier, 0) : "";
                if (l->edel >= 0) t2 += std::string(t2.empty() ? "" : " | ") + "EDEL " + num(l->edel, 0);
                int id = l->gdId;
                nodes.push_back(levelRow(cw, "#" + std::to_string(l->pos) + "  " + l->name, t2, "", false, id,
                                         txt::trim(trf(S::BTN_OPEN_FMT, m_ui, {""})), [this, id] { this->openLevel(id); }));
            }
        }
    }
    makeStack(m_content, nodes, X0, Y0 + 30.f, CW, CH - 30.f, 6.f, false);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_content->addChild(menu);
    makeButton(menu, tr(S::BTN_REFRESH, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + 50.f, Y0 + 14.f}, [this] {
        this->defer([this] {
            m_profile = profile::scan();
            startListsLoad(true);
            rebuild();
        });
    });
}

// ------------------------------------------------------------------------------------------------
// discover tab: source (AREDL / Pointercrate / NLW) -> mode -> list
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildDiscover() {
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_content->addChild(menu);

    float top = Y0 + CH - 12.f;
    int cur = m_dNlw ? 2 : (m_dSrc == ListId::AREDL ? 0 : 1);
    char const* names[3] = {"AREDL", "Pointercrate", "NLW"};
    float sx[3] = {X0 + 34.f, X0 + 118.f, X0 + 190.f};
    for (int i = 0; i < 3; ++i) {
        makeButton(menu, names[i], cur == i ? "GJ_button_01.png" : "GJ_button_04.png", 0.5f, 0.55f, {sx[i], top}, [this, i] {
            this->defer([this, i] {
                m_dNlw = i == 2;
                if (i < 2) m_dSrc = i == 0 ? ListId::AREDL : ListId::PC;
                m_dStart = 1;
                m_dMode = 0;
                rebuild();
            });
        });
    }

    S aModes[4] = {S::D_NEXT, S::D_SAME, S::D_WARM, S::D_BROWSE};
    S nModes[4] = {S::D_NLW_FUN, S::D_NLW_SHORT, S::D_NLW_LONG, S::D_BROWSE};
    float row2 = top - 24.f;
    for (int i = 0; i < 4; ++i) {
        makeButton(menu, tr(m_dNlw ? nModes[i] : aModes[i], m_ui), m_dMode == i ? "GJ_button_01.png" : "GJ_button_04.png", 0.5f, 0.55f,
                   {X0 + 34.f + i * 66.f, row2}, [this, i] { this->defer([this, i] { m_dMode = i; m_dStart = 1; rebuild(); }); });
    }
    size_t total = m_dNlw ? (nlw::state() == nlw::State::Ready ? nlw::all().size() : 0) : lists::all(m_dSrc).size();
    if (m_dMode == 3) {
        if (total == 0 || static_cast<size_t>(m_dStart) > total) m_dStart = 1;
        size_t last = total == 0 ? 0 : std::min<size_t>(static_cast<size_t>(m_dStart) + 19, total);
        makeButton(menu, "-20", "GJ_button_04.png", 0.5f, 0.5f, {X0 + 284.f, row2}, [this] {
            this->defer([this] { m_dStart = std::max(1, m_dStart - 20); rebuild(); });
        });
        makeButton(menu, "+20", "GJ_button_04.png", 0.5f, 0.5f, {X0 + 372.f, row2}, [this, total] {
            this->defer([this, total] { if (total > 0 && static_cast<size_t>(m_dStart) + 20 <= total) m_dStart += 20; rebuild(); });
        });
        std::string range = total == 0 ? std::string("-") : std::to_string(m_dStart) + "-" + std::to_string(last);
        m_content->addChild(makeLabel(range, "chatFont.fnt", 0.5f, {X0 + 328.f, row2}));
    }

    float listTop = row2 - 18.f;
    float listH = listTop - Y0;
    constexpr float rw = CW - 16.f;
    std::string openLbl = txt::trim(trf(S::BTN_OPEN_FMT, m_ui, {""}));
    std::vector<CCNode*> rows;

    if (m_dNlw) {
        if (nlw::state() != nlw::State::Ready) {
            bool failed = nlw::state() == nlw::State::Failed;
            m_content->addChild(makeLabel(failed ? tr(S::N_FAIL, m_ui) : tr(S::LISTS_LOADING, m_ui), "chatFont.fnt", 0.6f, {X0 + CW / 2.f, Y0 + listH / 2.f + 10.f}));
            if (failed || nlw::state() == nlw::State::Idle) {
                makeButton(menu, tr(S::BTN_REFRESH, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + CW / 2.f, Y0 + listH / 2.f - 22.f}, [this] {
                    this->defer([this] { nlw::setState(nlw::State::Idle); nlw::load(m_nlwHolder, [this](bool) { if (m_tab == Tab::Discover && m_dNlw) this->onListsChanged(); }); rebuild(); });
                });
            }
            return;
        }
        std::vector<NlwLevel const*> found;
        if (m_dMode == 3) {
            auto const& all = nlw::all();
            for (int i = m_dStart - 1; i < static_cast<int>(all.size()) && i < m_dStart + 19; ++i) found.push_back(&all[i]);
        } else {
            NlwQuery q; q.n = 30;
            if (m_dMode == 0) q.minEnjoyment = 70;
            if (m_dMode == 1) q.maxLenSec = 75;
            if (m_dMode == 2) q.minLenSec = 150;
            found = nlw::query(q);
        }
        for (auto* l : found) {
            std::string right = (l->lengthText.empty() ? "?" : l->lengthText) + "  enj " + (l->enjoyment >= 0 ? std::to_string(l->enjoyment) : "?");
            rows.push_back(levelRow(rw, l->name + " - " + l->creator, l->tier + " | " + l->skillsRaw, right, false, 0, "", nullptr));
        }
    } else {
        auto st = lists::state(m_dSrc);
        if (st != lists::State::Ready) {
            m_content->addChild(makeLabel(st == lists::State::Failed ? tr(S::LISTS_FAIL, m_ui) : tr(S::LISTS_LOADING, m_ui), "chatFont.fnt", 0.7f, {X0 + CW / 2.f, Y0 + listH / 2.f + 10.f}));
            if (st == lists::State::Failed || st == lists::State::Idle) {
                makeButton(menu, tr(S::BTN_REFRESH, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + CW / 2.f, Y0 + listH / 2.f - 22.f}, [this] {
                    this->defer([this] { startListsLoad(); rebuild(); });
                });
            }
            return;
        }
        std::vector<ListLevel const*> found;
        switch (m_dMode) {
            case 0: found = router::pickBucket(m_dSrc, Bucket::Step, 12); break;
            case 1: found = router::pickBucket(m_dSrc, Bucket::Same, 12); break;
            case 2: found = router::pickBucket(m_dSrc, Bucket::Warm, 12); break;
            default:
                for (auto const& l : lists::all(m_dSrc)) if (l.pos >= m_dStart && l.pos < m_dStart + 20) found.push_back(&l);
        }
        for (auto const* l : found) {
            std::string t2;
            auto add = [&](std::string const& part) { if (!part.empty()) t2 += (t2.empty() ? "" : " | ") + part; };
            if (l->hasTier) add("T" + num(l->tier, 0));
            if (l->edel >= 0) add("EDEL " + num(l->edel, 0));
            if (!l->nlwTier.empty()) add("NLW " + l->nlwTier);
            add(txt::join(l->tags, ", "));
            bool done = profile::completed(l->gdId);
            int id = l->gdId;
            rows.push_back(levelRow(rw, "#" + std::to_string(l->pos) + "  " + l->name, t2, done ? tr(S::D_DONE, m_ui) : "", done, id, openLbl,
                                    [this, id] { this->openLevel(id); }));
        }
    }

    if (rows.empty()) {
        auto emptyBg = CCLayerColor::create({0, 0, 0, 105}, CW, listH);
        emptyBg->setPosition({X0, Y0});
        m_content->addChild(emptyBg);
        m_content->addChild(makeLabel(tr(S::D_EMPTY, m_ui), "chatFont.fnt", 0.7f, {X0 + CW / 2.f, Y0 + listH / 2.f}));
        return;
    }
    m_scroll = makeStack(m_content, rows, X0, Y0, CW, listH, 4.f, false);
}

// ------------------------------------------------------------------------------------------------
// library tab: categories -> entries -> one entry
// ------------------------------------------------------------------------------------------------

void CoachPopup::buildLibrary() {
    struct Cat { KbCat cat; S name; };
    static const Cat cats[6] = {{KbCat::Triggers, S::C_TRIGGERS}, {KbCat::Deco, S::C_DECO}, {KbCat::Editor, S::C_EDITOR},
                                {KbCat::Game, S::C_GAME}, {KbCat::Practice, S::C_PRACTICE}, {KbCat::Community, S::C_COMMUNITY}};
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_content->addChild(menu);
    Lang KL = m_ui == Lang::ES ? Lang::ES : Lang::EN;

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

    if (m_libEntry) {
        std::string title = kb::title(*m_libEntry, KL);
        m_content->addChild(makeLabel(txt::truncateUtf8(title, 40), "goldFont.fnt", 0.5f, {X0 + CW / 2.f + 20.f, Y0 + CH - 12.f}));
        addTextScroll(kb::body(*m_libEntry, KL), X0, Y0 + 30.f, CW, CH - 56.f);
        makeButton(menu, tr(S::BTN_ASK, m_ui), "GJ_button_01.png", 0.6f, 0.6f, {X0 + CW / 2.f, Y0 + 14.f}, [this, title] {
            this->defer([this, title] { m_tab = Tab::Chat; rebuild(); this->submit(title); });
        });
        return;
    }

    m_content->addChild(makeLabel(tr(cats[m_libCat].name, m_ui), "goldFont.fnt", 0.5f, {X0 + CW / 2.f + 20.f, Y0 + CH - 12.f}));
    std::vector<CCNode*> rows;
    for (auto* e : kb::byCat(cats[m_libCat].cat)) {
        constexpr float rowW = CW - 16.f, rowH = 28.f;
        auto row = CCNode::create();
        row->setContentSize({rowW, rowH});
        row->addChild(CCLayerColor::create({28, 32, 46, 150}, rowW, rowH));
        auto rm = CCMenu::create();
        rm->setPosition({0.f, 0.f});
        row->addChild(rm);
        auto spr = ButtonSprite::create(txt::truncateUtf8(kb::title(*e, KL), 44).c_str(), "goldFont.fnt", "GJ_button_04.png", 0.5f);
        spr->setScale(0.6f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [this, e](CCObject*) {
            this->defer([this, e] { m_libEntry = e; rebuild(); });
        });
        btn->updateSprite();
        btn->setPosition({btn->getContentSize().width / 2.f + 6.f, rowH / 2.f});
        rm->addChild(btn);
        rows.push_back(row);
    }
    m_scroll = makeStack(m_content, rows, X0, Y0, CW, CH - 30.f, 4.f, false);
}
