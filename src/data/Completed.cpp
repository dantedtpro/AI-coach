#include "Completed.hpp"
#include <algorithm>

namespace completed {
static const char* kTier[5] = {"Easy", "Medium", "Hard", "Insane", "Extreme"};

int tierOf(int d) {
    switch (d) { case 3: return 0; case 4: return 1; case 0: return 2; case 5: return 3; case 6: return 4; }
    return -1;
}

CompletedSummary summarize(std::vector<CompletedInfo> const& all) {
    CompletedSummary s;
    std::vector<CompletedInfo> dem, att;
    for (auto const& c : all) {
        if (c.id <= 0) continue;
        ++s.total;
        if (!c.cached) { ++s.unknown; continue; }
        if (c.attempts > 0) att.push_back(c);
        int t = tierOf(c.demonDiff);
        if (t < 0) continue;
        ++s.demonsByTier[t];
        s.hardestTier = std::max(s.hardestTier, t);
        dem.push_back(c);
    }
    std::sort(dem.begin(), dem.end(), [](auto const& a, auto const& b) {
        int ta = tierOf(a.demonDiff), tb = tierOf(b.demonDiff);
        if (ta != tb) return ta > tb;
        return a.id > b.id;
    });
    if (dem.size() > 3) dem.resize(3);
    s.hardest = std::move(dem);
    std::sort(att.begin(), att.end(), [](auto const& a, auto const& b) {
        return a.attempts != b.attempts ? a.attempts > b.attempts : a.id > b.id; });
    if (att.size() > 3) att.resize(3);
    s.mostAttempts = std::move(att);
    return s;
}

std::string text(CompletedSummary const& s, Lang L) {
    using namespace i18n;
    if (s.total == 0) return tr(S::C_NONE, L);
    std::string t = trf(S::C_TOTAL_FMT, L, {std::to_string(s.total), std::to_string(s.unknown)}) + "\n";
    std::string tiers;
    for (int k = 4; k >= 0; --k) if (s.demonsByTier[k]) {
        if (!tiers.empty()) tiers += ", ";
        tiers += std::to_string(s.demonsByTier[k]) + " " + kTier[k];
    }
    if (!tiers.empty()) t += trf(S::C_TIERS_FMT, L, {tiers}) + "\n";
    for (auto const& h : s.hardest)
        t += trf(S::C_HARD_ITEM_FMT, L, {h.name, std::to_string(h.id), kTier[tierOf(h.demonDiff)]}) + "\n";
    if (!s.mostAttempts.empty()) {
        t += tr(S::C_ATT_HEAD, L) + std::string("\n");
        for (auto const& a : s.mostAttempts)
            t += trf(S::C_ATT_ITEM_FMT, L, {a.name, std::to_string(a.attempts)}) + "\n";
    }
    return t;
}

std::string compact(CompletedSummary const& s) {
    if (s.total == 0) return "";
    std::string r = "Completed online levels: " + std::to_string(s.total) + ".";
    for (int k = 4; k >= 0; --k) if (s.demonsByTier[k]) r += " " + std::to_string(s.demonsByTier[k]) + " " + kTier[k] + " Demon;";
    return r;
}
}
