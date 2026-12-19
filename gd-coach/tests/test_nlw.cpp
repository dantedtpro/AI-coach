#include <algorithm>
#include "../src/data/Nlw.hpp"
#include <cassert>
#include <cstdio>
int main() {
    std::string csv =
        "👁️,Levle Names,,Creator(s),Length,Skillsets/Info,Enj.,Description/Notes\n"
        "⭐,| Shortcuts,,Clicks on tiers,,,,\n"
        "▶️,| Fuck,,Levels unrankable,,,,\n"
        "▶️,Bang Gang,,DanZmeN,1:14,2-player,61,\"2-player, with \"\"quotes\"\"\n and newline\"\n"
        "21,| Beginner Tier,,The bar of entry,,,,\n"
        "▶️,2 0,,AranyaDeCueva,0:51,Ship,60,Fairly standard\n"
        "▶️,AcropoliX,,Souls TRK,1:23,Unbalanced,43,Sucks\n"
        "▶️,Aurora,,hasuopf,1:48,\"Timings, Wave\",55,Standard\n"
        "▶️,Eon,,Renn241,:),Piss Break Required,78,55 minutes\n"
        "11,| Easy Tier,,Next,,,,\n"
        "▶️,Brimtanic,,zYuko,2:13,\"Don't fall asleep, ship\",62,Chill\n"
        "▶️,Weird,,x,Varies,Wave,abc,no enj\n";
    std::vector<NlwLevel> v;
    assert(nlw::parseCsv(csv, v));
    assert(v.size() == 7);
    assert(v[0].name == "Bang Gang" && v[0].tier == "fuck" && v[0].lengthSec == 74 && v[0].notes.find("quotes") != std::string::npos);
    assert(v[1].tier == "beginner" && v[1].enjoyment == 60 && v[4].lengthSec == -1 && v[6].enjoyment == -1);
    assert(nlw::parseLength("20:01") == 1201 && nlw::parseLength(":)") == -1 && nlw::parseLength("1:") == -1);
    nlw::set(v);
    auto tiers = nlw::tiers(); assert(tiers.size() == 3 && tiers[1] == "beginner");
    NlwQuery q; q.tier = "beginner"; auto r = nlw::query(q);
    assert(r.size() == 4 && r[0]->name == "Eon" && r[1]->name == "2 0");
    q = {}; q.skills = {"wave"}; q.minEnjoyment = 50; r = nlw::query(q); assert(r.size() == 1 && r[0]->name == "Aurora");
    q = {}; q.maxLenSec = 80; r = nlw::query(q); assert(r.size() == 2);   // Bang Gang 74, 2 0 51
    auto voc = nlw::skillVocabulary(); assert(std::find(voc.begin(), voc.end(), "unbalanced") != voc.end());
    assert(!nlw::parseCsv("garbage", v = {}));
    std::puts("OK");
}
