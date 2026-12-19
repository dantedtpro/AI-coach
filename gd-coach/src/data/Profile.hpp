#pragma once
#include <Geode/Geode.hpp>
#include "Completed.hpp"
#include "LevelString.hpp"
#include <string>
#include <vector>

struct InProgressLevel {
    int id = 0;
    std::string name;
    int percent = 0;
    int attempts = 0;
    bool demon = false;
};

struct ProfileSnapshot {
    bool valid = false;
    int demons = 0, stars = 0, attempts = 0, jumps = 0;
    std::vector<InProgressLevel> inProgress;
    std::vector<CompletedInfo> completedAll;   // every online level completed on the account (data only if cached)
    CompletedSummary completedSummary;
};

struct LevelFocus {
    enum class Source { Menu, Level, Editor } source = Source::Menu;
    bool active = false;
    int id = 0;
    std::string name;
    std::string creator;
    int stars = 0;
    bool demon = false;
    int demonDiff = 0;
    int objects = 0;
    int songId = 0;
    ModeStats modes;                 // gamemodes read from the level string (valid=false if not downloaded)
};

namespace profile {
ProfileSnapshot scan();                       // reads GameStatsManager + local level cache
struct LevelProgress { bool inCache = false, completed = false; int percent = 0, attempts = 0; };
LevelProgress progressFor(int gdLevelId);        // player's own best % and attempts (cached levels only)
bool completed(int gdLevelId);                // true if the account completed that online level
LevelFocus fromLevel(GJGameLevel* level);
LevelFocus fromEditor(LevelEditorLayer* editor);
std::string difficultyName(LevelFocus const& f);
}
