#include "Lists.hpp"
#include "Profile.hpp"
#include "../util/Text.hpp"
#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_map>

using namespace geode::prelude;

namespace lists {
namespace {

struct Store {
    State st = State::Idle;
    std::vector<ListLevel> v;
    std::unordered_map<int, size_t> idx;
};

Store& store(ListId id) {
    static Store a, p;
    return id == ListId::AREDL ? a : p;
}

bool parse(matjson::Value root, ListId which, std::vector<ListLevel>& out) {
    if (root.isObject()) {
        matjson::Value inner = root["data"];
        if (!inner.isArray()) inner = root["levels"];
        root = inner;
    }
    if (!root.isArray()) return false;
    auto arr = root.asArray();
    if (!arr) return false;
    for (auto& item : arr.unwrap()) {
        if (!item.isObject()) continue;
        ListLevel l;
        l.list = which;
        l.gdId = static_cast<int>(item["level_id"].asInt().unwrapOr(0));
        l.pos = static_cast<int>(item["position"].asInt().unwrapOr(0));
        l.name = item["name"].asString().unwrapOr("");
        if (l.gdId <= 0 || l.pos <= 0 || l.name.empty()) continue;
        l.folded = txt::join(txt::tokens(l.name), " ");
        l.points = item["points"].asDouble().unwrapOr(0.0);
        if (auto t = item["gddl_tier"].asDouble()) {
            l.hasTier = true;
            l.tier = t.unwrap();
        }
        l.twoPlayer = item["two_player"].asBool().unwrapOr(false);
        std::string status = txt::fold(item["status"].asString().unwrapOr(""));
        l.legacy = item["legacy"].asBool().unwrapOr(false) || status.find("legacy") != std::string::npos;
        auto tags = item["tags"];
        if (tags.isArray()) {
            if (auto ta = tags.asArray()) {
                for (auto& t : ta.unwrap()) {
                    if (auto s = t.asString()) {
                        auto v = s.unwrap();
                        bool uuid = v.size() == 36 && v[8] == '-' && v[13] == '-' && v[18] == '-' && v[23] == '-';
                        if (uuid) l.tagIds.push_back(v);              // the API sends tag ids, not names
                        else l.tags.push_back(txt::fold(v));
                    }
                }
            }
        }
        if (auto e = item["edel_enjoyment"].asDouble()) l.edel = e.unwrap();
        l.nlwTier = item["nlw_tier"].asString().unwrapOr("");
        out.push_back(std::move(l));
    }
    std::sort(out.begin(), out.end(), [](auto const& a, auto const& b) { return a.pos < b.pos; });
    return !out.empty();
}

} // namespace

State state(ListId id) { return store(id).st; }
std::vector<ListLevel> const& all(ListId id) { return store(id).v; }

namespace {
// Candidate endpoints for the tag list (id + name). Unverified: if none answers, tag ids simply stay hidden.
void tryTags(Holder* h, size_t i, std::function<void(bool)> cb) {
    static const char* kUrls[] = {"https://api.aredl.net/v2/api/aredl/tags", "https://api.aredl.net/v2/api/tags"};
    if (i >= sizeof(kUrls) / sizeof(kUrls[0])) { if (cb) cb(false); return; }
    web::WebRequest req;
    req.header("Accept", "application/json");
    h->spawn(req.get(kUrls[i]), [h, i, cb](web::WebResponse res) {
        std::unordered_map<std::string, std::string> names;
        if (res.ok()) {
            auto js = res.json();
            if (js) {
                auto root = js.unwrap();
                auto arr = root.isArray() ? root : root["tags"];
                if (arr.isArray()) {
                    if (auto a = arr.asArray()) {
                        for (auto& t : a.unwrap()) {
                            auto id = t["id"].asString();
                            auto nm = t["name"].asString();
                            if (id && nm) names[id.unwrap()] = txt::fold(nm.unwrap());
                        }
                    }
                }
            }
        }
        if (names.empty()) return tryTags(h, i + 1, cb);
        for (auto& l : store(ListId::AREDL).v) {
            l.tags.clear();
            for (auto const& id : l.tagIds) if (auto it = names.find(id); it != names.end()) l.tags.push_back(it->second);
        }
        if (cb) cb(true);
    });
}
}

void loadTags(Holder& holder, std::function<void(bool)> cb) { tryTags(&holder, 0, std::move(cb)); }

void abortLoading() {
    for (auto id : {ListId::AREDL, ListId::PC}) {
        auto& s = store(id);
        if (s.st == State::Loading) s.st = State::Idle;
    }
}

void load(ListId id, Holder& holder, std::function<void(bool)> cb, bool force) {
    auto& s = store(id);
    if (s.st == State::Loading || (s.st == State::Ready && !force)) return;
    bool hadData = s.st == State::Ready && !s.v.empty();
    s.st = State::Loading;

    std::string url = id == ListId::AREDL
        ? "https://api.aredl.net/v2/api/aredl/levels"
        : "https://pointercrate.com/api/v2/demons/listed/?limit=100";

    web::WebRequest req;
    req.header("Accept", "application/json");
    holder.spawn(req.get(url), [id, cb, hadData](web::WebResponse res) {
        auto& st = store(id);
        auto fail = [&] { st.st = hadData ? State::Ready : State::Failed; if (cb) cb(false); };   // a failed refresh keeps the old list
        if (!res.ok()) return fail();
        auto js = res.json();
        if (!js) return fail();
        std::vector<ListLevel> out;
        if (!parse(js.unwrap(), id, out)) return fail();
        st.v = std::move(out);
        st.idx.clear();
        for (size_t i = 0; i < st.v.size(); ++i) st.idx.emplace(st.v[i].gdId, i);
        st.st = State::Ready;
        if (cb) cb(true);
    });
}

ListLevel const* byIdIn(ListId id, int gdId) {
    auto& s = store(id);
    auto it = s.idx.find(gdId);
    return it == s.idx.end() ? nullptr : &s.v[it->second];
}

ListLevel const* byId(int gdId) {
    if (auto* l = byIdIn(ListId::AREDL, gdId)) return l;
    return byIdIn(ListId::PC, gdId);
}

bool isKnown(int gdId) { return byId(gdId) != nullptr; }

ListLevel const* byName(std::string const& foldedQuery) {
    std::string padded = " " + txt::join(txt::tokens(foldedQuery), " ") + " ";
    ListLevel const* best = nullptr;
    for (auto id : {ListId::AREDL, ListId::PC}) {
        for (auto const& l : store(id).v) {
            if (l.folded.size() < 4) continue;
            if (best && l.folded.size() <= best->folded.size()) continue;
            if (padded.find(" " + l.folded + " ") != std::string::npos) best = &l;
        }
    }
    return best;
}

ListLevel const* hardestCompleted(ListId id) {
    for (auto const& l : store(id).v) {            // sorted by position: first completed is the hardest
        if (profile::completed(l.gdId)) return &l;
    }
    return nullptr;
}

int countCompleted(ListId id, int topN) {
    int n = 0;
    for (auto const& l : store(id).v) {
        if (l.pos > topN) break;
        if (profile::completed(l.gdId)) ++n;
    }
    return n;
}

std::vector<std::string> tagVocabulary() {
    std::set<std::string> v;
    for (auto const& l : store(ListId::AREDL).v)
        for (auto const& t : l.tags) v.insert(t);
    return {v.begin(), v.end()};
}

void gddl(Holder& holder, int gdId, std::function<void(bool, double, double, bool)> cb) {
    web::WebRequest req;
    req.header("Accept", "application/json");
    std::string url = "https://gdladder.com/api/levels/" + std::to_string(gdId);
    holder.spawn(req.get(url), [cb](web::WebResponse res) {
        if (!res.ok()) return cb(false, 0, 0, false);
        auto js = res.json();
        if (!js) return cb(false, 0, 0, false);
        auto v = js.unwrap();
        if (!v.isObject()) return cb(false, 0, 0, false);
        auto rating = v["Rating"].asDouble();
        if (!rating) rating = v["rating"].asDouble();
        if (!rating) rating = v["DefaultRating"].asDouble();     // listed tier when nobody rated the level yet
        if (!rating) rating = v["defaultRating"].asDouble();
        if (!rating) return cb(false, 0, 0, false);
        auto enj = v["Enjoyment"].asDouble();
        if (!enj) enj = v["enjoyment"].asDouble();
        cb(true, std::round(rating.unwrap()), enj ? enj.unwrap() : 0.0, static_cast<bool>(enj));
    });
}

} // namespace lists
