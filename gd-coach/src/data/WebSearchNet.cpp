#include "WebSearchNet.hpp"

using namespace geode::prelude;

namespace websearch {
void run(lists::Holder& holder, std::string const& query, std::function<void(bool, std::vector<SearchHit>)> cb) {
    web::WebRequest req;
    req.header("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) GDCoach");
    holder.spawn(req.get("https://html.duckduckgo.com/html/?q=" + urlEncode(query)), [cb](web::WebResponse res) {
        if (!res.ok()) return cb(false, {});
        auto s = res.string();
        if (!s) return cb(false, {});
        auto hits = parseDdg(s.unwrap());
        cb(!hits.empty(), std::move(hits));
    });
}
}
