#pragma once
// Public community lists. No keys, no accounts. Fails gracefully if an API changes.
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

enum class ListId { AREDL, PC };

struct ListLevel {
    int gdId = 0;
    int pos = 0;
    std::string name;
    std::string folded;           // tokens joined by single spaces (for matching)
    double points = 0;
    double tier = 0;
    bool hasTier = false;
    bool twoPlayer = false;
    bool legacy = false;
    std::vector<std::string> tags;   // folded names (filled when the API sends names or after loadTags)
    std::vector<std::string> tagIds; // raw tag UUIDs as sent by the AREDL API
    double edel = -1;                // EDEL enjoyment 0..100, -1 unknown
    std::string nlwTier;             // e.g. "Insane", empty if none
    ListId list = ListId::AREDL;
};

namespace lists {
enum class State { Idle, Loading, Ready, Failed };
using Holder = geode::async::TaskHolder<geode::utils::web::WebResponse>;

State state(ListId id);
std::vector<ListLevel> const& all(ListId id);
void load(ListId id, Holder& holder, std::function<void(bool ok)> cb, bool force = false);
void loadTags(Holder& holder, std::function<void(bool ok)> cb);   // best effort: tag UUID -> name (endpoint NOT verified)
void abortLoading();                                   // call when the owner of the holder dies

ListLevel const* byId(int gdId);                       // AREDL first, then Pointercrate
ListLevel const* byIdIn(ListId id, int gdId);
ListLevel const* byName(std::string const& foldedQuery);   // longest level name contained as whole words
bool isKnown(int gdId);
ListLevel const* hardestCompleted(ListId id);          // best (lowest) rank the account completed
int countCompleted(ListId id, int topN);
std::vector<std::string> tagVocabulary();

// GDDL (single level lookup): tier is the rounded rating.
void gddl(Holder& holder, int gdId, std::function<void(bool ok, double tier, double enjoyment, bool hasEnjoyment)> cb);
}
