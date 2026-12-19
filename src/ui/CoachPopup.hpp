#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <array>
#include <functional>
#include <string>
#include <vector>
#include "../brain/Knowledge.hpp"
#include "../brain/Router.hpp"
#include "../data/Lists.hpp"
#include "../data/Profile.hpp"
#include "../data/WebSearch.hpp"
#include "../i18n/Strings.hpp"
#include "../util/OnlineCache.hpp"

struct ChatMessage {
    enum class Kind { User, Coach, Consent } kind = Kind::Coach;
    std::string text;
    std::vector<int> ids;        // verified level IDs -> "Open" buttons
    bool canAskOnline = false;
    std::string question;        // original question (for the "Online" button)
};

class CoachPopup : public geode::Popup {
public:
    static void open(LevelFocus focus = {});
    ~CoachPopup() override;
    void tick(float dt);
    void runDeferred(float dt);

protected:
    enum class Tab { Chat = 0, Profile = 1, Discover = 2, Library = 3 };

    bool init() override;
    void keyDown(cocos2d::enumKeyCodes key, double p1) override;

    // chrome / tabs
    void buildChrome();
    void showTab(Tab t);
    void rebuild();
    void refreshChrome();
    void defer(std::function<void()> fn);

    // chat
    void buildChat();
    cocos2d::CCNode* createCard(ChatMessage const& m);
    void appendMessage(ChatMessage m);
    void scrollToBottom();
    void submit(std::string text, bool forceOnline = false);
    bool tryCachedAnswer(std::string const& question, LocalAnswer const& la, bool canOnline);
    void loadAnswerCache();
    void saveAnswerCache();
    void respondLocal(LocalAnswer const& la, std::string const& question, bool canOnline);
    void askConsent(std::string const& question, LocalAnswer const& la);
    void onConsent(bool yes);
    void sendAsk(int rid, std::string const& question, LocalAnswer const& la);
    void startOnline(std::string const& question, LocalAnswer const& la);
    void finishOnline(int reqId, bool ok, std::string out, bool rateLimited = false);
    void startGddl(int id, Lang lang);
    void onSendOrStop();
    void onClear();
    void setWaiting(bool w);
    void showTyping();
    void hideTyping();
    std::vector<int> verifiedIds(std::string const& text, LocalAnswer const& la) const;

    // other tabs
    void buildProfile();
    void buildDiscover();
    void buildLibrary();
    void addTextScroll(std::string const& text, float x, float y, float w, float h);

    // helpers
    void startListsLoad(bool force = false);
    void onListsChanged();
    void collectScrollGuards();
    void guardScroll();
    void openLevel(int id);
    std::string historyKey() const;
    void loadHistory();
    void saveHistory();
    void addGreeting();

    LevelFocus m_focus;
    Lang m_ui = Lang::EN;
    Tab m_tab = Tab::Chat;
    ProfileSnapshot m_profile;

    cocos2d::CCNode* m_content = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    cocos2d::CCMenu* m_tabMenu = nullptr;
    std::array<CCMenuItemSpriteExtra*, 4> m_tabBtns{};
    CCMenuItemSpriteExtra* m_clearBtn = nullptr;
    CCMenuItemSpriteExtra* m_settingsBtn = nullptr;

    // chat state
    geode::ScrollLayer* m_scroll = nullptr;
    geode::TextInput* m_input = nullptr;
    CCMenuItemSpriteExtra* m_sendBtn = nullptr;
    cocos2d::CCNode* m_typingCard = nullptr;
    cocos2d::CCLabelBMFont* m_typingLbl = nullptr;
    std::string m_draft;
    std::vector<ChatMessage> m_history;
    bool m_waiting = false;
    int m_reqId = 0;
    float m_elapsed = 0.f, m_dotTimer = 0.f;
    int m_dots = 0;
    bool m_clearArmed = false;
    float m_clearTimer = 0.f;
    bool m_hasPending = false;
    std::string m_pendingQuestion;
    LocalAnswer m_pendingLocal;
    std::vector<SearchHit> m_pendingHits;   // live web hits fetched for the current online question
    std::vector<ocache::Entry> m_answerCache;   // recent online answers, reused on repeat questions
    bool m_inInputCb = false;
    bool m_listsRebuildQueued = false;
    int m_gddlGen = 0;     // bumps on Clear so a late GDDL reply cannot land in a fresh chat

    // discover / library state
    ListId m_dSrc = ListId::AREDL;
    bool m_dNlw = false;   // Discover shows the Non-Listworthy sheet instead of AREDL/Pointercrate
    int m_dMode = 0;       // 0 step up, 1 same, 2 warm-up, 3 browse
    int m_dStart = 1;
    int m_libCat = -1;
    KbEntry const* m_libEntry = nullptr;

    // Nuevos: contexto de término GD detectado en la pregunta
    std::string m_detectedGDTerm;   // ej: "wave", "fluke", "cube", etc.
    cocos2d::CCLabelBMFont* m_gdTermLabel = nullptr;  // label visual pequeño debajo del input

    // Buttons that live inside a ScrollLayer row/card. Geode hides rows outside the viewport but
    // their CCMenuItems stay tappable unless we disable them ourselves (they could steal taps
    // meant for the fixed controls outside the scroll area).
    struct ScrollGuard {
        geode::ScrollLayer* scroll = nullptr;
        cocos2d::CCNode* row = nullptr;
        cocos2d::CCMenuItem* item = nullptr;
    };
    std::vector<ScrollGuard> m_scrollGuards;

    // discover / library state
    ListId m_dSrc = ListId::AREDL;
    bool m_dNlw = false;   // Discover shows the Non-Listworthy sheet instead of AREDL/Pointercrate
    int m_dMode = 0;       // 0 step up, 1 same, 2 warm-up, 3 browse
    int m_dStart = 1;
    int m_libCat = -1;
    KbEntry const* m_libEntry = nullptr;

    std::vector<std::function<void()>> m_deferred;
    lists::Holder m_chatHolder, m_listHolderA, m_listHolderP, m_gddlHolder, m_nlwHolder, m_searchHolder;
};
