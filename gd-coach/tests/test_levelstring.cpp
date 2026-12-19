#include "../src/data/LevelString.hpp"
#include <cassert>
#include <cstdio>
int main() {
    // header: start cube, 1x; ship portal at x=1000, wave at 2000 + dual at 2000, cube at 3000, end obj 4000
    std::string s = "kS38,1,kA2,0,kA3,0,kA8,0,kA4,0;1,1,2,0,3,0;1,13,2,1000,3,0;1,660,2,2000,3,0;1,286,2,2000,3,0;"
                    "1,287,2,3000,3,0;1,12,2,3000,3,0;1,203,2,3000,3,0;1,45,2,3500,3,0;1,1,2,4000,3,0;";
    auto m = levelstring::analyze(s);
    assert(m.valid && m.objects == 9);
    assert((int)(m.mode[0] + .5f) == 50 && (int)(m.mode[1] + .5f) == 25 && (int)(m.mode[4] + .5f) == 25);
    assert((int)(m.dual + .5f) == 25 && m.maxSpeed == 3 && m.mirrors == 1 && m.speedChanges == 1);
    assert(!levelstring::analyze("").valid && !levelstring::analyze("garbage").valid);
    std::string t = levelstring::summary(m, Lang::ES);
    std::puts(t.c_str()); std::puts(levelstring::compact(m).c_str());
    // start in ship + mini via header
    auto m2 = levelstring::analyze("kA2,1,kA3,1;1,1,2,0;1,1,2,100;");
    assert(m2.valid && (int)(m2.mode[1] + .5f) == 100 && (int)(m2.mini + .5f) == 100);
    std::puts("OK");
}
