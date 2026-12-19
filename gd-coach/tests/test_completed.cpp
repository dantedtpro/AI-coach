#include "../src/data/Completed.hpp"
#include <cassert>
#include <cstdio>
int main() {
    std::vector<CompletedInfo> v = {
        {10, true, "A", 10, 6, 900}, {11, true, "B", 10, 3, 50}, {12, false, "", 0, -1, 0},
        {13, true, "C", 5, -1, 10}, {14, true, "D", 10, 5, 5}, {0, true, "bad", 10, 6, 1}, {15, true, "E", 10, 6, 7}};
    auto s = completed::summarize(v);
    assert(s.total == 6 && s.unknown == 1 && s.demonsByTier[4] == 2 && s.demonsByTier[0] == 1 && s.hardestTier == 4);
    assert(s.hardest.size() == 3 && s.hardest[0].id == 15 && s.hardest[2].id == 14);
    assert(s.mostAttempts.size() == 3 && s.mostAttempts[0].id == 10 && s.mostAttempts[0].attempts == 900 && s.mostAttempts[1].id == 11);
    assert(completed::summarize({}).total == 0 && completed::tierOf(1) == -1);
    std::puts(completed::text(s, Lang::EN).c_str()); std::puts(completed::compact(s).c_str()); std::puts("OK");
}
