#include "Profile.hpp"
#include <algorithm>
#include <cstdlib>
#include <unordered_map>

using namespace geode::prelude;

namespace profile {

namespace {
template <class F>
void forEachLevel(CCDictionary* dict, F&& fn) {
    if (!dict || dict->count() == 0) return;
    CCArray* keys = dict->allKeys();
    if (!keys) return;
    for (unsigned int i = 0; i < keys->count(); ++i) {
        CCObject* keyObj = keys->objectAtIndex(i);
        CCObject* valObj = nullptr;
        if (auto strKey = typeinfo_cast<CCString*>(keyObj)) {
            valObj = dict->objectForKey(strKey->getCString());
        } else if (auto intKey = typeinfo_cast<CCInteger*>(keyObj)) {
            valObj = dict->objectForKey(intKey->getValue());
        }
        if (auto level = typeinfo_cast<GJGameLevel*>(valObj)) fn(level);
    }
}
}

bool completed(int id) {
    auto* gsm = GameStatsManager::sharedState();
    return gsm && id > 0 && gsm->hasCompletedOnlineLevel(id);
}

ProfileSnapshot scan() {
    ProfileSnapshot s;
    if (auto* gsm = GameStatsManager::sharedState()) {
        s.valid = true;
        s.jumps = gsm->getStat("1");
        s.attempts = gsm->getStat("2");
        s.demons = gsm->getStat("5");
        s.stars = gsm->getStat("6");
    }
    std::unordered_map<int, GJGameLevel*> cache;
    if (auto* glm = GameLevelManager::sharedState())
        forEachLevel(glm->m_onlineLevels, [&](GJGameLevel* l) { cache[l->m_levelID.value()] = l; });
    // Completed list: GameStatsManager::m_completedLevels keys are "n_<levelID>" for online levels. VERIFY member name/key format.
    if (auto* gsm = GameStatsManager::sharedState(); gsm && gsm->m_completedLevels && gsm->m_completedLevels->count() > 0) {
        if (CCArray* keys = gsm->m_completedLevels->allKeys()) {
            for (unsigned int i = 0; i < keys->count(); ++i) {
                auto* k = typeinfo_cast<CCString*>(keys->objectAtIndex(i));
                if (!k) continue;
                std::string key = k->getCString();
                if (key.size() < 3 || key.compare(0, 2, "n_") != 0) continue;
                int id = std::atoi(key.c_str() + 2);
                if (id <= 0) continue;
                CompletedInfo ci; ci.id = id;
                if (auto it = cache.find(id); it != cache.end()) {
                    GJGameLevel* l = it->second;
                    ci.cached = true; ci.name = std::string(l->m_levelName);
                    ci.stars = l->m_stars.value(); ci.attempts = l->m_attempts.value();
                    if (ci.stars == 10) ci.demonDiff = l->m_demonDifficulty;
                }
                s.completedAll.push_back(std::move(ci));
            }
        }
        s.completedSummary = completed::summarize(s.completedAll);
    }
    if (auto* glm = GameLevelManager::sharedState()) {
        forEachLevel(glm->m_onlineLevels, [&](GJGameLevel* l) {
            int id = l->m_levelID.value();
            int pct = l->m_normalPercent.value();
            int att = l->m_attempts.value();
            if (id <= 0 || pct <= 0 || pct >= 100 || att < 5) return;
            if (completed(id)) return;
            InProgressLevel p;
            p.id = id;
            p.name = std::string(l->m_levelName);
            p.percent = pct;
            p.attempts = att;
            p.demon = l->m_stars.value() == 10;
            s.inProgress.push_back(std::move(p));
        });
        std::sort(s.inProgress.begin(), s.inProgress.end(),
                  [](auto const& a, auto const& b) { return a.attempts > b.attempts; });
        if (s.inProgress.size() > 8) s.inProgress.resize(8);
    }
    return s;
}

LevelFocus fromLevel(GJGameLevel* level) {
    LevelFocus f;
    if (!level) return f;
    f.source = LevelFocus::Source::Level;
    f.active = true;
    f.id = level->m_levelID.value();
    f.name = std::string(level->m_levelName);
    f.creator = std::string(level->m_creatorName);
    f.stars = level->m_stars.value();
    f.demon = level->m_stars.value() == 10;
    f.demonDiff = level->m_demonDifficulty;
    f.songId = level->m_songID;
    // Level string is base64+gzip when saved; decoded strings start with "kS". VERIFY decompressString signature in Geode 6.1.
    std::string raw = std::string(level->m_levelString);
    if (!raw.empty()) {
        if (raw.rfind("kS", 0) != 0) raw = std::string(ZipUtils::decompressString(level->m_levelString, false, 11));
        f.modes = levelstring::analyze(raw);
    }
    return f;
}

LevelFocus fromEditor(LevelEditorLayer* editor) {
    LevelFocus f;
    if (!editor || !editor->m_level) return f;
    f.source = LevelFocus::Source::Editor;
    f.active = true;
    f.name = std::string(editor->m_level->m_levelName);
    f.songId = editor->m_level->m_songID;
    if (editor->m_objects) f.objects = editor->m_objects->count();
    return f;
}

std::string difficultyName(LevelFocus const& f) {
    if (f.demon) {
        switch (f.demonDiff) {
            case 3: return "Easy Demon";
            case 4: return "Medium Demon";
            case 0: return "Hard Demon";
            case 5: return "Insane Demon";
            case 6: return "Extreme Demon";
            default: return "Demon";
        }
    }
    switch (f.stars) {
        case 0: return "N/A";
        case 1: return "Auto";
        case 2: return "Easy";
        case 3: case 4: return "Normal";
        case 5: case 6: return "Hard";
        case 7: case 8: case 9: return "Harder/Insane";
        default: return std::to_string(f.stars) + " stars";
    }
}

} // namespace profile

namespace profile {
LevelProgress progressFor(int id) {
    LevelProgress r;
    if (id <= 0) return r;
    r.completed = completed(id);
    if (auto* glm = GameLevelManager::sharedState()) {
        forEachLevel(glm->m_onlineLevels, [&](GJGameLevel* l) {
            if (l->m_levelID.value() != id) return;
            r.inCache = true;
            r.percent = l->m_normalPercent.value();
            r.attempts = l->m_attempts.value();
            if (r.percent >= 100) r.completed = true;
        });
    }
    return r;
}
}
