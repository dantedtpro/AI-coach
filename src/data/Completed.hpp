#pragma once
// Pure C++ (no Geode): summary of the account's completed levels (built from GameStatsManager + local level cache).
#include "../i18n/Strings.hpp"
#include <string>
#include <vector>

struct CompletedInfo {
    int id = 0;
    bool cached = false;        // level data (name/difficulty) available in the local cache
    std::string name;
    int stars = 0;
    int demonDiff = -1;         // GD codes: 3 easy, 4 medium, 0 hard, 5 insane, 6 extreme; -1 not a demon
    int attempts = 0;           // only meaningful when cached
};

struct CompletedSummary {
    int total = 0, unknown = 0;                 // unknown = completed but not in local cache
    int demonsByTier[5] = {0, 0, 0, 0, 0};      // easy, medium, hard, insane, extreme
    int hardestTier = -1;                       // 0..4, -1 none
    std::vector<CompletedInfo> mostAttempts;    // up to 3 cached completed levels with most attempts (attempts > 0)
    std::vector<CompletedInfo> hardest;         // up to 3 hardest cached demons (tier, then stars desc, then id)
};

namespace completed {
int tierOf(int demonDiff);                                          // -1 if not a demon code
CompletedSummary summarize(std::vector<CompletedInfo> const& all);
std::string text(CompletedSummary const& s, Lang l);                // ASCII, multi-line
std::string compact(CompletedSummary const& s);                     // English, counts only (no names)
}
