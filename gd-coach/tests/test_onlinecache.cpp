#include "../src/util/OnlineCache.hpp"
#include <cassert>
#include <cstdio>
int main() {
    using namespace ocache;
    assert(keyOf("Que es un trigger?") == "que es un trigger");
    assert(keyOf("  que   es un TRIGGER ") == keyOf("Que es un trigger?"));
    assert(keyOf("¿Cual es el mejor nivel?") == "cual es el mejor nivel");
    assert(keyOf("...") == "...");     // short-only question keeps folded text instead of an empty key

    std::vector<Entry> c;
    put(c, keyOf("como decoro?"), "answer 1", 1000);
    put(c, keyOf("how to deco"), "answer 2", 1010);
    auto* e = find(c, keyOf("Como decoro"), 1020, 3600);
    assert(e && e->answer == "answer 1" && e->at == 1000);
    assert(!find(c, keyOf("otra cosa"), 1020, 3600));
    assert(!find(c, keyOf("como decoro"), 1000 + 4000, 3600));       // expired
    assert(find(c, keyOf("como decoro"), 1000 + 4000, 0));            // ttl 0 = any age

    put(c, keyOf("Como decoro"), "answer 1b", 1100);                  // replace
    assert(c.size() == 2);
    e = find(c, keyOf("como decoro"), 1200, 3600);
    assert(e && e->answer == "answer 1b" && e->at == 1100);

    for (int i = 0; i < 20; ++i) put(c, "q" + std::to_string(i), "a" + std::to_string(i), 2000 + i, 12);
    assert(c.size() == 12);
    assert(c.front().key == "q8" && c.back().key == "q19");           // oldest dropped
    put(c, "", "x", 1); put(c, "k", "", 1);
    assert(c.size() == 12);
    std::puts("OK");
    return 0;
}
