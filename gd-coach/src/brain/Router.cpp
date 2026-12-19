#include "../data/Nlw.hpp"
#include "Router.hpp"
#include "Knowledge.hpp"
#include "../util/Text.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

using namespace i18n;

namespace router {
namespace {

std::string I(int v) { return std::to_string(v); }
std::string num(double v, int d = 1) { char b[40]; std::snprintf(b, sizeof b, "%.*f", d, v); return b; }

bool hasTok(std::vector<std::string> const& t, std::initializer_list<const char*> w) {
    for (auto const& x : t) for (auto* y : w) if (x == y) return true;
    return false;
}
bool hasPre(std::vector<std::string> const& t, std::initializer_list<const char*> w) {
    for (auto const& x : t) for (auto* y : w) if (txt::startsWith(x, y)) return true;
    return false;
}
bool hasPhrase(std::string const& padded, std::initializer_list<const char*> phrases) {
    for (auto* p : phrases) if (padded.find(std::string(" ") + p + " ") != std::string::npos) return true;
    return false;
}
std::vector<int> numsAfter(std::vector<std::string> const& t, std::initializer_list<const char*> words) {
    std::vector<int> out;
    for (size_t i = 0; i < t.size(); ++i) {
        bool hit = false;
        for (auto* w : words) if (t[i] == w) hit = true;
        if (!hit) continue;
        for (size_t j = i + 1; j < t.size() && out.size() < 2; ++j) {
            bool digits = !t[j].empty() && std::all_of(t[j].begin(), t[j].end(), [](unsigned char c) { return std::isdigit(c); });
            if (!digits || t[j].size() > 5) break;
            out.push_back(std::stoi(t[j]));
        }
        if (!out.empty()) return out;
    }
    return out;
}

Lang kbLang(Lang l) { return l == Lang::ES ? Lang::ES : Lang::EN; }

std::string levelLine(ListLevel const& l, Lang L) {
    if (l.hasTier) return trf(S::R_ITEM_FMT, L, {I(l.pos), l.name, I(l.gdId), num(l.tier, 1)});
    return trf(S::R_ITEM_NOTIER_FMT, L, {I(l.pos), l.name, I(l.gdId)});
}

// ---- recommendations -------------------------------------------------------------------------

struct RecQuery {
    ListId src = ListId::AREDL;
    bool harder = false, easier = false, similar = false, twoP = false;
    int from = 0, to = 0;            // explicit rank range
    bool hasTier = false;
    double tier = 0;
    std::string tag;
};

RecQuery parseRec(std::vector<std::string> const& toks, std::string const& padded) {
    RecQuery q;
    if (hasTok(toks, {"pointercrate"}) || hasPhrase(padded, {"demon list", "demonlist"})) q.src = ListId::PC;
    q.harder = hasPre(toks, {"harder", "dificil", "hardest", "schwerer", "difficile", "dificiles"}) || hasPhrase(padded, {"step up", "mas dificil"});
    q.easier = hasPre(toks, {"easier", "facil", "warm", "calent", "leichter", "aquec", "echauff"});
    q.similar = hasPre(toks, {"simila", "parecid", "semelh", "semblab", "ahnlich", "aehnlich"});
    q.twoP = hasTok(toks, {"2p", "twoplayer"}) || hasPhrase(padded, {"two player", "dos jugadores"});

    auto top = numsAfter(toks, {"top", "rank", "ranking", "posicion", "position", "puesto", "pos"});
    if (top.size() == 2) { q.from = std::min(top[0], top[1]); q.to = std::max(top[0], top[1]); }
    else if (top.size() == 1) { q.to = top[0]; q.from = std::max(1, top[0] - 100); }

    auto tier = numsAfter(toks, {"tier", "tr"});
    if (!tier.empty()) { q.hasTier = true; q.tier = tier[0]; }

    static const std::map<std::string, std::string> alias = {
        {"onda", "wave"}, {"nave", "ship"}, {"ovni", "ufo"}, {"bola", "ball"}, {"arana", "spider"},
        {"columpio", "swing"}, {"cubo", "cube"}};
    static const std::set<std::string> generic = {"demon", "extreme", "level", "hard", "easy", "main", "list", "legacy"};
    auto vocab = lists::tagVocabulary();
    std::set<std::string> vs(vocab.begin(), vocab.end());
    for (auto const& t : toks) {
        std::string k = t;
        auto it = alias.find(t);
        if (it != alias.end()) k = it->second;
        if (k.size() >= 3 && !generic.count(k) && vs.count(k)) { q.tag = k; break; }
    }
    return q;
}

} // namespace

std::vector<ListLevel const*> pickBucket(ListId src, Bucket b, size_t n, std::string const& tag) {
    auto const& all = lists::all(src);
    std::vector<ListLevel const*> out;
    if (all.empty()) return out;
    int N = all.back().pos;
    auto* h = lists::hardestCompleted(src);
    int lo, hi, target;
    if (h) {
        int p = h->pos;
        switch (b) {
            case Bucket::Step: lo = p - 35; hi = p - 5; target = p - 15; break;
            case Bucket::Same: lo = p - 10; hi = p + 15; target = p; break;
            default:           lo = p + 20; hi = p + 80; target = p + 40; break;
        }
    } else {
        switch (b) {
            case Bucket::Step: lo = N - 260; hi = N - 160; target = N - 210; break;
            case Bucket::Same: lo = N - 160; hi = N - 60;  target = N - 110; break;
            default:           lo = N - 60;  hi = N;       target = N - 30;  break;
        }
    }
    lo = std::max(1, lo);
    for (auto const& l : all) {
        if (l.pos < lo || l.pos > hi) continue;
        if (profile::completed(l.gdId)) continue;
        if (l.twoPlayer && tag != "2p") continue;
        if (!tag.empty() && tag != "2p" && std::find(l.tags.begin(), l.tags.end(), tag) == l.tags.end()) continue;
        out.push_back(&l);
    }
    std::sort(out.begin(), out.end(), [&](auto* a, auto* c) { return std::abs(a->pos - target) < std::abs(c->pos - target); });
    if (out.size() > n) out.resize(n);
    std::sort(out.begin(), out.end(), [](auto* a, auto* c) { return a->pos < c->pos; });
    return out;
}

namespace {

void addBucket(std::string& text, std::string& data, LocalAnswer& a, ListId src, Bucket b, size_t n, std::string const& tag, S header, Lang L) {
    auto items = pickBucket(src, b, n, tag);
    if (items.empty()) return;
    text += trf(header, L, {}) + "\n";
    for (auto* l : items) {
        std::string line = levelLine(*l, L);
        text += line + "\n";
        data += line + "\n";
        if (a.ids.size() < 3) a.ids.push_back(l->gdId);
    }
    text += "\n";
}

void recommend(RecQuery const& q, LocalAnswer& a, RouterCtx const& c, std::string& data) {
    Lang L = a.lang;
    auto& text = a.text;
    auto const& all = lists::all(q.src);
    auto* h = lists::hardestCompleted(q.src);

    if (!q.tag.empty() && q.tag != "2p") text += trf(S::R_TAG_FMT, L, {q.tag}) + "\n";

    // similar to the level on screen
    if (q.similar && c.focus && c.focus->active && c.focus->id > 0) {
        if (auto* me = lists::byIdIn(q.src, c.focus->id)) {
            std::vector<ListLevel const*> cand;
            for (auto const& l : all) {
                if (l.gdId == me->gdId || std::abs(l.pos - me->pos) > 30) continue;
                if (profile::completed(l.gdId)) continue;
                cand.push_back(&l);
            }
            auto shared = [&](ListLevel const* l) {
                int n = 0;
                for (auto const& t : l->tags) if (std::find(me->tags.begin(), me->tags.end(), t) != me->tags.end()) ++n;
                return n;
            };
            std::sort(cand.begin(), cand.end(), [&](auto* x, auto* y) {
                return shared(x) * 10 - std::abs(x->pos - me->pos) > shared(y) * 10 - std::abs(y->pos - me->pos);
            });
            if (cand.size() > 5) cand.resize(5);
            std::sort(cand.begin(), cand.end(), [](auto* x, auto* y) { return x->pos < y->pos; });
            if (!cand.empty()) {
                text += trf(S::R_SIMILAR_FMT, L, {me->name}) + "\n";
                for (auto* l : cand) {
                    std::string line = levelLine(*l, L);
                    text += line + "\n"; data += line + "\n";
                    if (a.ids.size() < 3) a.ids.push_back(l->gdId);
                }
                return;
            }
        }
    }

    // explicit rank range
    if (q.to > 0) {
        std::vector<ListLevel const*> cand;
        for (auto const& l : all) {
            if (l.pos < q.from || l.pos > q.to || profile::completed(l.gdId)) continue;
            if (l.twoPlayer && !q.twoP) continue;
            if (!q.tag.empty() && q.tag != "2p" && std::find(l.tags.begin(), l.tags.end(), q.tag) == l.tags.end()) continue;
            cand.push_back(&l);
        }
        if (cand.size() > 6) {
            std::vector<ListLevel const*> picked;
            double step = static_cast<double>(cand.size()) / 6.0;
            for (int i = 0; i < 6; ++i) picked.push_back(cand[static_cast<size_t>(i * step)]);
            cand = picked;
        }
        text += trf(S::R_RANGE_FMT, L, {I(q.from), I(q.to)}) + "\n";
        for (auto* l : cand) {
            std::string line = levelLine(*l, L);
            text += line + "\n"; data += line + "\n";
            if (a.ids.size() < 3) a.ids.push_back(l->gdId);
        }
        if (cand.empty()) text += trf(S::R_NONE, L, {}) + "\n";
        return;
    }

    // GDDL tier filter (AREDL only carries tiers)
    if (q.hasTier) {
        std::vector<ListLevel const*> cand;
        for (auto const& l : all)
            if (l.hasTier && std::fabs(l.tier - q.tier) <= 1.0 && !profile::completed(l.gdId) && (!l.twoPlayer || q.twoP)) cand.push_back(&l);
        std::sort(cand.begin(), cand.end(), [&](auto* x, auto* y) {
            int hp = h ? h->pos : 0;
            return std::abs(x->pos - hp) < std::abs(y->pos - hp);
        });
        if (cand.size() > 5) cand.resize(5);
        std::sort(cand.begin(), cand.end(), [](auto* x, auto* y) { return x->pos < y->pos; });
        if (cand.empty()) { text += trf(S::R_NONE, L, {}) + "\n" + trf(S::R_NOTE, L, {}); return; }
        for (auto* l : cand) {
            std::string line = levelLine(*l, L);
            text += line + "\n"; data += line + "\n";
            if (a.ids.size() < 3) a.ids.push_back(l->gdId);
        }
        return;
    }

    if (h) text += trf(S::R_NEXT_FMT, L, {I(h->pos)}) + "\n\n";
    else text += trf(S::R_NOHARD, L, {}) + "\n\n";

    if (q.harder && !q.easier) {
        addBucket(text, data, a, q.src, Bucket::Step, 5, q.tag, S::R_STEP, L);
    } else if (q.easier && !q.harder) {
        addBucket(text, data, a, q.src, Bucket::Warm, 5, q.tag, S::R_WARM, L);
    } else {
        addBucket(text, data, a, q.src, Bucket::Step, 3, q.tag, S::R_STEP, L);
        addBucket(text, data, a, q.src, Bucket::Same, 2, q.tag, S::R_SAME, L);
        addBucket(text, data, a, q.src, Bucket::Warm, 2, q.tag, S::R_WARM, L);
    }
    if (a.ids.empty()) text += trf(S::R_NONE, L, {}) + "\n";
    text += trf(S::R_NOTE, L, {});
}

void levelReport(int id, LocalAnswer& a, RouterCtx const& c, std::string& data) {
    Lang L = a.lang;
    std::string& t = a.text;
    struct ModesAtEnd { LocalAnswer& a; RouterCtx const& c; int id; std::string& data;
        ~ModesAtEnd() {
            auto pr = profile::progressFor(id);
            std::string line;
            if (pr.completed) line = pr.attempts > 0 ? trf(S::P_DONE_ATT_FMT, a.lang, {std::to_string(pr.attempts)}) : tr(S::P_DONE, a.lang);
            else if (pr.inCache && (pr.percent > 0 || pr.attempts > 0)) line = trf(S::P_PROG_FMT, a.lang, {std::to_string(pr.percent), std::to_string(pr.attempts)});
            if (!line.empty()) { a.text += line + "\n"; data += line + "\n"; }
            if (!c.focus || c.focus->id != id) return;
            a.text += levelstring::summary(c.focus->modes, a.lang);
            data += levelstring::compact(c.focus->modes) + "\n";
        } } modesAtEnd{a, c, id, data};
    if (auto* lv = lists::byId(id)) {
        std::string head;
        if (lv->list == ListId::AREDL) {
            head = lv->hasTier ? trf(S::L_AREDL_FMT, L, {lv->name, I(lv->pos), num(lv->points, 1), num(lv->tier, 1)})
                               : trf(S::L_AREDL_NOTIER_FMT, L, {lv->name, I(lv->pos), num(lv->points, 1)});
        } else {
            head = trf(S::L_PC_FMT, L, {lv->name, I(lv->pos)});
        }
        t += head + "\n";
        data += head + " (ID: " + I(lv->gdId) + ")\n";
        if (lv->edel >= 0 || !lv->nlwTier.empty()) {
            std::string e = trf(S::L_ENJ_FMT, L, {lv->edel >= 0 ? num(lv->edel, 0) : std::string("?"), lv->nlwTier.empty() ? std::string("-") : lv->nlwTier});
            t += e + "\n";
            data += e + "\n";
        }
        if (!lv->tags.empty()) {
            std::string s = trf(S::L_TAGS_FMT, L, {txt::join(lv->tags, ", ")});
            t += s + "\n"; data += s + "\n";
        }
        if (lv->legacy) t += trf(S::L_LEGACY, L, {}) + "\n";
        bool done = profile::completed(lv->gdId);
        t += trf(done ? S::L_DONE : S::L_NOTDONE, L, {}) + "\n";
        if (!done && lv->list == ListId::AREDL) {
            if (auto* h = lists::hardestCompleted(ListId::AREDL)) {
                int delta = h->pos - lv->pos;     // positive = harder than my hardest
                if (delta >= 60) t += trf(S::L_JUMP_HUGE_FMT, L, {I(delta), I(h->pos)});
                else if (delta >= 25) t += trf(S::L_JUMP_BIG_FMT, L, {I(delta), I(h->pos)});
                else if (delta >= 5) t += trf(S::L_JUMP_OK_FMT, L, {I(delta), I(h->pos)});
                else if (delta >= -4) t += trf(S::L_JUMP_SAME_FMT, L, {I(h->pos)});
                else t += trf(S::L_JUMP_EASY_FMT, L, {I(h->pos)});
            }
        }
        a.ids.push_back(lv->gdId);
        if (!lv->hasTier) a.gddlLookup = lv->gdId;     // live tier for Pointercrate entries / AREDL entries without one
        return;
    }
    // not in the local lists: use what the game knows, and let GDDL fill in the tier
    std::string name = (c.focus && c.focus->id == id && !c.focus->name.empty()) ? c.focus->name : ("#" + I(id));
    std::string diff = (c.focus && c.focus->id == id) ? profile::difficultyName(*c.focus) : "?";
    t += trf(S::L_UNKNOWN_FMT, L, {name, I(id), diff});
    data += name + " (ID: " + I(id) + "), in-game difficulty " + diff + ", not in AREDL/Pointercrate.\n";
    a.ids.push_back(id);
    a.gddlLookup = id;
}

std::string kbGrounding(std::vector<KbHit> const& hits, Lang L) {
    std::string g;
    size_t used = 0;
    for (auto const& h : hits) {
        if (h.score < 1.0f || used >= 3) continue;
        std::string block = std::string("TOPIC: ") + kb::title(*h.entry, Lang::EN) + "\n" + kb::body(*h.entry, kbLang(L) == Lang::ES ? Lang::ES : Lang::EN) + "\n\n";
        if (g.size() + block.size() > 2600) break;
        g += block;
        ++used;
    }
    return g;
}

// Non-Listworthy sheet: filters from the question (tier, skills/tags, fun, short/long).
bool nlwIntent(std::vector<std::string> const& toks, std::string const& padded, bool recWords) {
    bool named = hasPhrase(padded, {"non listworthy", "non list worthy", "nonlistworthy", "no listworthy", "no list worthy", "nlw", "fuera de la lista"});
    bool fun = hasPre(toks, {"divert", "fun", "enjoy", "disfrut", "entreten", "amusant", "spass"});
    return named || (fun && recWords);
}

void nlwAnswer(std::vector<std::string> const& toks, std::string const& padded, LocalAnswer& a, std::string& data) {
    Lang L = a.lang;
    if (nlw::state() != nlw::State::Ready) {
        a.text = trf(nlw::state() == nlw::State::Failed ? S::N_FAIL : S::N_WAIT, L, {});
        return;
    }
    NlwQuery q;
    for (auto const& t : nlw::tiers()) if (padded.find(" " + t + " ") != std::string::npos && t.size() > q.tier.size()) q.tier = t;
    if (q.tier.empty()) {
        if (hasPre(toks, {"principiante", "beginner", "debutant", "anfanger", "iniciante"})) q.tier = "beginner";
        else if (hasPre(toks, {"facil", "easy", "facile", "leicht", "facil"})) q.tier = "easy";
    }
    for (auto const& k : nlw::skillVocabulary()) if (padded.find(" " + k + " ") != std::string::npos) q.skills.push_back(k);
    if (hasPre(toks, {"divert", "fun", "enjoy", "disfrut", "entreten", "mejor", "best", "amusant", "spass"})) q.minEnjoyment = 70;
    if (hasPre(toks, {"cort", "short", "brev", "curt", "kurz"})) q.maxLenSec = 75;
    if (hasPre(toks, {"larg", "long", "lang", "comprido"})) q.minLenSec = 150;
    auto r = nlw::query(q);
    if (r.empty()) { a.text = trf(S::N_NONE, L, {}); return; }
    a.text = trf(S::N_HEAD, L, {}) + "\n";
    for (auto const* l : r) {
        std::string line = trf(S::N_ITEM_FMT, L, {l->name, l->creator, l->tier, l->lengthText.empty() ? "?" : l->lengthText,
                                                   l->enjoyment >= 0 ? I(l->enjoyment) : "?", l->skillsRaw});
        a.text += line + "\n";
        data += line + "\n";
    }
}

} // namespace

std::string profileText(ProfileSnapshot const& p, Lang L) {
    std::string t = trf(S::P_STATS_FMT, L, {I(p.demons), I(p.stars), I(p.attempts), I(p.jumps)}) + "\n\n";
    if (lists::state(ListId::AREDL) == lists::State::Ready) {
        if (auto* h = lists::hardestCompleted(ListId::AREDL)) {
            t += trf(S::P_HARDEST_FMT, L, {I(h->pos), h->name, I(h->gdId)}) + "\n";
            t += trf(S::P_EXT_FMT, L, {I(lists::countCompleted(ListId::AREDL, 100000))}) + "\n";
        } else {
            t += trf(S::P_NOHARDEST, L, {}) + "\n";
        }
    } else {
        t += trf(S::P_NOLISTS, L, {}) + "\n";
    }
    if (lists::state(ListId::PC) == lists::State::Ready)
        t += trf(S::P_PC_FMT, L, {I(lists::countCompleted(ListId::PC, 100))}) + "\n";
    t += "\n";
    if (p.completedSummary.total > 0) t += completed::text(p.completedSummary, L) + "\n";
    if (p.inProgress.empty()) {
        t += trf(S::P_NONE, L, {});
    } else {
        t += trf(S::P_PROGRESS, L, {}) + "\n";
        for (auto const& l : p.inProgress)
            t += trf(S::P_PROGRESS_ITEM_FMT, L, {l.name, I(l.percent), I(l.attempts)}) + "\n";
    }
    return t;
}

std::vector<ProfileSection> profileSections(ProfileSnapshot const& p, Lang L) {
    std::vector<ProfileSection> v;
    std::string sum = trf(S::P_STATS_FMT, L, {I(p.demons), I(p.stars), I(p.attempts), I(p.jumps)}) + "\n";
    if (lists::state(ListId::AREDL) == lists::State::Ready) {
        if (auto* h = lists::hardestCompleted(ListId::AREDL)) {
            sum += trf(S::P_HARDEST_FMT, L, {I(h->pos), h->name, I(h->gdId)}) + "\n";
            sum += trf(S::P_EXT_FMT, L, {I(lists::countCompleted(ListId::AREDL, 100000))}) + "\n";
        } else sum += trf(S::P_NOHARDEST, L, {}) + "\n";
    } else sum += trf(S::P_NOLISTS, L, {}) + "\n";
    if (lists::state(ListId::PC) == lists::State::Ready) sum += trf(S::P_PC_FMT, L, {I(lists::countCompleted(ListId::PC, 100))}) + "\n";
    v.push_back({tr(S::PF_SUMMARY, L), sum});
    if (p.completedSummary.total > 0) v.push_back({tr(S::PF_COMPLETED, L), completed::text(p.completedSummary, L)});
    std::string prog;
    if (p.inProgress.empty()) prog = trf(S::P_NONE, L, {});
    else for (auto const& l : p.inProgress) prog += trf(S::P_PROGRESS_ITEM_FMT, L, {l.name, I(l.percent), I(l.attempts)}) + "\n";
    v.push_back({tr(S::PF_INPROG, L), prog});
    return v;
}

std::string compactProfile(ProfileSnapshot const& p) {
    std::string s = "Player summary: " + I(p.demons) + " demons completed, " + I(p.stars) + " stars.";
    if (lists::state(ListId::AREDL) == lists::State::Ready) {
        if (auto* h = lists::hardestCompleted(ListId::AREDL))
            s += " Hardest completed Extreme Demon is ranked about #" + I(h->pos) + " on AREDL.";
    }
    s += " " + completed::compact(p.completedSummary);
    return s;
}

LocalAnswer answer(std::string const& q, RouterCtx const& c) {
    LocalAnswer a;
    a.lang = i18n::detect(q, c.ui);
    Lang L = a.lang;
    auto toks = txt::tokens(q);
    std::string padded = " " + txt::join(toks, " ") + " ";
    bool listsReady = lists::state(ListId::AREDL) == lists::State::Ready;
    bool hasFocusLevel = c.focus && c.focus->active && c.focus->source == LevelFocus::Source::Level && c.focus->id > 0;
    std::string data;

    bool wantsThisLevel = hasFocusLevel && (hasPhrase(padded, {"este nivel", "this level", "deste nivel", "ce niveau", "diesem level", "dieses level", "this lvl"}) ||
                                            hasPhrase(padded, {"vale la pena", "worth playing", "worth it", "vale a pena", "ca vaut le coup", "lohnt es sich"}) ||
                                            (hasTok(toks, {"info", "analiza", "analyze", "analiza", "analisis"}) && toks.size() <= 5));
    auto ids = txt::extractIDs(q, 1);
    ListLevel const* named = listsReady ? lists::byName(q) : nullptr;
    if (named) {   // short one-word names ("help") only count when the player clearly means a level
        bool multi = named->folded.find(' ') != std::string::npos;
        bool explicitLevel = hasPre(toks, {"nivel", "level", "niveau", "lvl", "demon", "id"});
        if (!(multi || named->folded.size() >= 8 || explicitLevel || toks.size() <= 2)) named = nullptr;
    }

    bool recWords = hasPre(toks, {"recom", "sugi", "suger", "suggest", "sugest", "empfehl", "simila", "parecid", "semelh", "semblab", "ahnlich", "aehnlich"}) ||
                    (hasPre(toks, {"jug", "jueg", "play", "jog", "jou", "spiel"}) && hasPre(toks, {"ahora", "next", "sigui", "proxim", "now", "agora", "maintenant", "prochain", "jetzt", "nachst", "naechst", "nuevo", "new", "hardest"})) ||
                    hasPhrase(padded, {"next level", "siguiente nivel", "proximo nivel", "nivel nuevo", "what should i play", "what to play", "que jugar", "que juego", "que debo jugar", "que deberia jugar", "que me recomiendas", "quoi jouer", "was soll ich spielen", "o que jogar"}) ||
                    (hasPre(toks, {"nivel", "level", "niveau", "demon"}) && hasPre(toks, {"facil", "easy", "dificil", "harder", "easier", "top", "tier"}) && hasPre(toks, {"dame", "give", "quiero", "want", "busca", "find", "show", "muestra", "need", "necesito"}));

    // 0) community "Non-Listworthy" sheet (fun / short / skill / tier filters)
    if (nlwIntent(toks, padded, recWords)) {
        nlwAnswer(toks, padded, a, data);
        a.confidence = 0.95f;
        a.data = true;
        a.grounding = "NON-LISTWORTHY SHEET LEVELS (verified, no IDs):\n" + data;
        return a;
    }

    // 1) a specific level (on screen, by ID or by name)
    if (wantsThisLevel || !ids.empty() || named) {
        if (!listsReady && !wantsThisLevel && ids.empty()) {
            a.text = trf(S::LISTS_WAIT, L, {});
            a.data = true;
            a.confidence = 0.9f;
            return a;
        }
        int id = wantsThisLevel ? c.focus->id : (!ids.empty() ? ids[0] : named->gdId);
        levelReport(id, a, c, data);
        a.confidence = 0.95f;
        a.data = true;
        a.grounding = "LEVEL DATA (verified):\n" + data;
        return a;
    }

    // 2) recommendations
    if (recWords) {
        if (!listsReady) {
            a.text = lists::state(ListId::AREDL) == lists::State::Failed ? trf(S::LISTS_FAIL, L, {}) : trf(S::LISTS_WAIT, L, {});
            a.data = true;
            a.confidence = 0.9f;
            return a;
        }
        RecQuery rq = parseRec(toks, padded);
        if (rq.src == ListId::PC && lists::state(ListId::PC) != lists::State::Ready) rq.src = ListId::AREDL;
        recommend(rq, a, c, data);
        a.data = true;
        a.confidence = 0.95f;
        a.grounding = "RECOMMENDED LEVELS (verified, from public lists):\n" + data;
        return a;
    }

    // 3) the player's own profile
    bool mine = hasTok(toks, {"mis", "mi", "my", "meu", "minha", "mon", "mes", "mein", "meine", "tengo", "have"});
    if ((mine && hasPre(toks, {"stat", "estadistic", "demon", "estrell", "star", "progres", "hardest", "perfil", "profile", "intentos", "attempt"})) ||
        hasPhrase(padded, {"mi progreso", "my progress", "mi perfil", "my profile", "mi hardest", "my hardest"})) {
        a.text = c.profile ? profileText(*c.profile, L) : std::string();
        a.confidence = 0.95f;
        a.data = true;
        return a;
    }

    // 4) greeting / help
    bool greet = hasTok(toks, {"hola", "hello", "hi", "hey", "buenas", "ola", "oi", "bonjour", "hallo", "salut"});
    if ((greet && toks.size() <= 3) || hasPhrase(padded, {"que puedes hacer", "what can you do", "como funciona", "how do you work"}) ||
        (hasTok(toks, {"help", "ayuda", "ajuda", "aide", "hilfe"}) && toks.size() <= 3)) {
        a.text = trf(S::GREET, L, {});
        a.confidence = 1.f;
        a.data = true;          // complete local answer: do not spend the free online quota on a greeting
        return a;
    }

    // 5) knowledge base
    auto hits = kb::search(toks, 3);
    a.grounding = kbGrounding(hits, L);
    float score = hits.empty() ? 0.f : hits[0].score;
    a.confidence = std::min(1.f, score / 5.f);
    if (score >= 1.5f) {
        auto const& top = *hits[0].entry;
        a.text = (score < 2.75f ? std::string(trf(S::BEST_GUESS, L, {})) + "\n" : std::string()) + kb::title(top, kbLang(L)) + "\n\n" + kb::body(top, kbLang(L));
        if (hits.size() > 1 && hits[1].score >= hits[0].score * 0.7f)
            a.text += "\n\n" + trf(S::SEE_ALSO_FMT, L, {kb::title(*hits[1].entry, kbLang(L))});
        return a;
    }

    // 6) fallback
    std::vector<std::string> names;
    for (auto const& h : hits) names.push_back(kb::title(*h.entry, kbLang(L)));
    if (names.empty()) names = {kb::title(*kb::find("trig_overview"), kbLang(L)), kb::title(*kb::find("deco_start"), kbLang(L)), kb::title(*kb::find("com_lists"), kbLang(L))};
    a.text = trf(S::FALLBACK_FMT, L, {txt::join(names, ", ")});
    if (!c.onlineAvailable) a.text += "\n" + trf(S::FALLBACK_HINT, L, {});
    a.confidence = 0.1f;
    return a;
}

} // namespace router
