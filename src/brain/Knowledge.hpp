#pragma once
// Pure C++ (no Geode): curated offline knowledge base + keyword retrieval.
#include <string>
#include <string_view>
#include <vector>
#include "../i18n/Strings.hpp"

enum class KbCat { Triggers, Deco, Editor, Game, Practice, Community };

struct KbEntry {
    const char* id;
    KbCat cat;
    const char* titleEs;
    const char* titleEn;
    const char* keywords;   // space separated, mixed languages, accents optional
    const char* es;
    const char* en;
};

struct KbHit {
    const KbEntry* entry;
    float score;
};

namespace kb {
const std::vector<KbEntry>& all();
std::vector<const KbEntry*> byCat(KbCat cat);
const KbEntry* find(std::string_view id);
std::vector<KbHit> search(const std::vector<std::string>& queryTokens, size_t maxHits = 3);
// Only ES and EN are written by hand; other languages use EN.
const char* title(const KbEntry& e, Lang l);
const char* body(const KbEntry& e, Lang l);
}
