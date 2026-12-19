#pragma once
// Pure C++ (no Geode): tiny cache of successful online answers. The keyless service allows roughly
// 1 reply every 45 seconds, so repeating the same open question can reuse the last answer (the UI
// shows its age and keeps an "Online" button to refresh it for real). Unit-testable.
#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>
#include "Text.hpp"

namespace ocache {

struct Entry {
    std::string key;       // ocache::keyOf(question)
    std::string answer;    // raw answer text from the online brain
    long long at = 0;      // unix seconds when it was received
};

// Stable lookup key: folded, punctuation-free, single spaced tokens. "Que es un trigger?" == "que es un trigger".
inline std::string keyOf(std::string const& question) {
    auto t = txt::tokens(question);
    if (t.empty()) return txt::fold(txt::trim(question));
    return txt::join(t, " ");
}

// Newest entry for this key that is not older than ttlSec (0 = any age), or nullptr.
inline Entry const* find(std::vector<Entry> const& entries, std::string const& key, long long now, long long ttlSec) {
    if (key.empty()) return nullptr;
    Entry const* best = nullptr;
    for (auto const& e : entries) {
        if (e.key != key || e.answer.empty()) continue;
        if (ttlSec > 0 && now - e.at > ttlSec) continue;
        if (!best || e.at > best->at) best = &e;
    }
    return best;
}

// Inserts or replaces an entry and keeps at most maxEntries (oldest dropped first).
inline void put(std::vector<Entry>& entries, std::string key, std::string answer, long long now, size_t maxEntries = 12) {
    if (key.empty() || answer.empty()) return;
    entries.erase(std::remove_if(entries.begin(), entries.end(), [&](Entry const& e) { return e.key == key; }), entries.end());
    entries.push_back({std::move(key), std::move(answer), now});
    if (maxEntries == 0) { entries.clear(); return; }
    if (entries.size() > maxEntries) {
        std::stable_sort(entries.begin(), entries.end(), [](Entry const& a, Entry const& b) { return a.at < b.at; });
        entries.erase(entries.begin(), entries.begin() + static_cast<std::ptrdiff_t>(entries.size() - maxEntries));
    }
}

} // namespace ocache
