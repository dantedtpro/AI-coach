#pragma once
// The local "brain": intent detection + live list data + curated knowledge. Works with no key, no network
// (except the public lists). Produces a confidence so the UI can decide whether to ask the online brain.
#include "../data/Lists.hpp"
#include "../data/Profile.hpp"
#include "../i18n/Strings.hpp"
#include <string>
#include <vector>

struct RouterCtx {
    Lang ui = Lang::EN;
    LevelFocus const* focus = nullptr;
    ProfileSnapshot const* profile = nullptr;
    bool onlineAvailable = false;
};

struct LocalAnswer {
    std::string text;
    bool data = false;               // answer built from real data (levels, profile, sheet): shown locally
    float confidence = 0.f;          // 0..1
    std::vector<int> ids;            // verified level IDs (open buttons)
    std::string grounding;           // verified facts handed to the online brain (no personal data)
    int gddlLookup = 0;              // ask GDDL for this level after answering
    Lang lang = Lang::EN;
};

enum class Bucket { Step, Same, Warm };

namespace router {
LocalAnswer answer(std::string const& question, RouterCtx const& ctx);
std::string profileText(ProfileSnapshot const& p, Lang l);
struct ProfileSection { std::string title, body; };
std::vector<ProfileSection> profileSections(ProfileSnapshot const& p, Lang l);   // summary / completed / in progress
std::string compactProfile(ProfileSnapshot const& p);      // shared with the online brain only if allowed
std::vector<ListLevel const*> pickBucket(ListId src, Bucket b, size_t n, std::string const& tag = "");
}
