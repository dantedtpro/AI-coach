#pragma once
// Pure C++ (no Geode): language handling + string table.
#include <initializer_list>
#include <string>
#include <string_view>

enum class Lang { ES, EN, PT, FR, DE };

enum class S : int {
#define X(k, es, en, pt, fr, de) k,
#include "StringTable.inc"
#undef X
    COUNT_
};

namespace i18n {
Lang parseLang(std::string_view code, Lang fallback);   // "auto"/unknown -> fallback
const char* code(Lang l);
Lang systemLang();                                      // from OS locale, EN if unknown
Lang detect(std::string_view text, Lang fallback);      // heuristic language of a question
const char* tr(S key, Lang lang);                       // falls back to EN when a translation is missing
// Replaces "{}" sequentially. Never throws (unlike fmt::runtime with a bad translation).
std::string fill(std::string_view pattern, std::initializer_list<std::string> args);
inline std::string trf(S key, Lang lang, std::initializer_list<std::string> args) {
    return fill(tr(key, lang), args);
}
}
