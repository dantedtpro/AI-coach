#pragma once
#include <Geode/Geode.hpp>
#include "../i18n/Strings.hpp"

namespace cfg {
inline Lang uiLang() {
    auto code = geode::Mod::get()->getSettingValue<std::string>("language");
    return i18n::parseLang(code, i18n::systemLang());
}
inline bool concise() { return geode::Mod::get()->getSettingValue<bool>("concise"); }
inline bool shareProfile() { return geode::Mod::get()->getSettingValue<bool>("share-profile"); }
inline int timeoutSeconds() { return static_cast<int>(geode::Mod::get()->getSettingValue<int64_t>("timeout-seconds")); }
// 0 = never asked, 1 = allowed, 2 = declined
inline int consent() { return geode::Mod::get()->getSavedValue<int>("online-consent", 0); }
inline void setConsent(int v) { geode::Mod::get()->setSavedValue<int>("online-consent", v); }
}
