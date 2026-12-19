#pragma once
// Pure C++ (no Geode): reads a DECODED GD level string and summarizes gamemodes, dual, mini, speed, mirror.
// Percentages are by X distance (not time). Portal object IDs are from the 2.2 object list.
#include "../i18n/Strings.hpp"
#include <array>
#include <string>

struct ModeStats {
    bool valid = false;
    int objects = 0;
    float length = 0.f;                  // max X of any object
    std::array<float, 8> mode{};         // % by X: cube, ship, ball, ufo, wave, robot, spider, swing
    float dual = 0.f, mini = 0.f;        // % of length
    int speedChanges = 0, mirrors = 0, gravityFlips = 0;
    int maxSpeed = 1;                    // 0=0.5x,1=1x,2=2x,3=3x,4=4x
    bool startsMini = false, startsDual = false;
};

namespace levelstring {
ModeStats analyze(std::string const& decoded);              // accepts the part before/after ';' as saved by GD
std::string summary(ModeStats const& m, Lang l);             // multi-line, ASCII
std::string compact(ModeStats const& m);                     // one English line for the online brain (no personal data)
}
