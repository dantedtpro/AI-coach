#pragma once
// Pure C++ (no Geode): keyless web search through DuckDuckGo's HTML page (best effort, may change). Results are UNVERIFIED
// and only handed to the online brain as context.
#include <string>
#include <vector>

struct SearchHit { std::string title, url, snippet; };

namespace websearch {
bool wants(std::string const& question);                    // songs / Newgrounds / "search the web" style questions
std::string makeQuery(std::string const& question);         // adds "geometry dash" (+ "newgrounds audio" for songs)
std::string urlEncode(std::string const& s);
std::string urlDecode(std::string const& s);
std::vector<SearchHit> parseDdg(std::string const& html, size_t max = 5);
std::string format(std::vector<SearchHit> const& hits, size_t maxChars = 1500);   // text block for the model
std::string formatShort(std::vector<SearchHit> const& hits, size_t max = 3);      // compact "1. title - url" + snippet for the player
}
