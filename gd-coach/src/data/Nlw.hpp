#pragma once
// Pure C++ (no Geode): the community "Non-Listworthy Extreme Demons" sheet (public Google Sheet, CSV export).
// The sheet has no level IDs: results are shown by name. Columns are located by header text, so layout shifts are OK.
#include <string>
#include <vector>

struct NlwLevel {
    std::string name, creator, tier, lengthText, notes;
    int lengthSec = -1;                  // -1 = unknown ("Varies", ":)")
    int enjoyment = -1;                  // 0..100, -1 unknown
    std::vector<std::string> skills;     // folded tags from "Skillsets/Info"
    std::string skillsRaw;
};

struct NlwQuery {
    std::string tier;                    // folded tier name ("" = any), e.g. "beginner", "very hard"
    std::vector<std::string> skills;     // folded; level must contain every one (substring match on tags)
    int minEnjoyment = 0;
    int minLenSec = 0, maxLenSec = 0;    // 0 = no limit
    size_t n = 5;
};

namespace nlw {
enum class State { Idle, Loading, Ready, Failed };
State state();
void setState(State s);
bool parseCsv(std::string const& csv, std::vector<NlwLevel>& out);   // false if no header/levels found
void set(std::vector<NlwLevel> v);                                    // also sets state Ready
std::vector<NlwLevel> const& all();
std::vector<std::string> tiers();                                     // folded, in sheet order
std::vector<std::string> skillVocabulary();                           // folded unique tags
std::vector<NlwLevel const*> query(NlwQuery const& q);                // best enjoyment first
int parseLength(std::string const& s);                                // "1:14" -> 74, else -1
}
