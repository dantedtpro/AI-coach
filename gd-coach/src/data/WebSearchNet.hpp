#pragma once
#include "Lists.hpp"
#include "WebSearch.hpp"
namespace websearch {
// GET https://html.duckduckgo.com/html/?q=... (no key). cb(ok, hits); ok=false if blocked/changed/offline.
void run(lists::Holder& holder, std::string const& query, std::function<void(bool ok, std::vector<SearchHit> hits)> cb);
}
