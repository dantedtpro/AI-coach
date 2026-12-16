#include "Backend.hpp"
#include <memory>
#include "../util/Text.hpp"
#include "../util/Settings.hpp"

using namespace geode::prelude;

namespace brain {
namespace {

// The mod author sets this to the URL of their hosted proxy (see worker/README). Empty = local-only mode
// unless the player enters their own endpoint in the settings.
constexpr char const* kDefaultEndpoint = "";

struct Config { std::string url, model, token; };

Config config() {
    auto* m = Mod::get();
    Config c;
    c.url = txt::trim(m->getSettingValue<std::string>("brain-endpoint"));
    c.model = txt::trim(m->getSettingValue<std::string>("brain-model"));
    c.token = txt::trim(m->getSettingValue<std::string>("brain-token"));
    if (c.url.empty()) c.url = kDefaultEndpoint;
    return c;
}

std::string stripThink(std::string s) {
    for (;;) {
        auto a = s.find("<think>");
        if (a == std::string::npos) break;
        auto b = s.find("</think>", a);
        if (b == std::string::npos) { s.erase(a); break; }
        s.erase(a, b + 8 - a);
    }
    return s;
}

} // namespace

bool available() {
    return Mod::get()->getSettingValue<bool>("online-enabled");   // keyless fallbacks always exist
}

std::string systemPrompt(Lang lang, bool concise, std::string const& grounding, LevelFocus const& f, std::string const& profileSummary) {
    static const char* langName[] = {"Spanish", "English", "Portuguese", "French", "German"};
    std::string p =
        "You are GD Coach, an expert assistant for Geometry Dash (version 2.2): gameplay, practice, nerves, level "
        "building, decoration, every trigger, the editor, settings, songs, community lists (AREDL, Pointercrate, GDDL) and slang.\n"
        "Rules:\n"
        "- Reply in " + std::string(langName[static_cast<int>(lang)]) + ".\n"
        "- Plain text only: no markdown, no emoji, no tables. Short paragraphs or numbered steps.\n"
        "- " + std::string(concise ? "Be brief: at most 6 short lines." : "Be clear and practical; at most about 180 words.") + "\n"
        "- The DATA block below is verified and authoritative. Use it first.\n"
        "- NEVER invent level IDs, ranks, creators or verifiers. Only mention a level ID if it appears in DATA or the player's message. "
        "If you are not sure of a fact, say so.\n"
        "- WEB RESULTS inside DATA come from a web search and may be wrong or irrelevant. For songs or artists only suggest ones that appear there \n"
        "or that you are sure exist, and tell the player to verify on Newgrounds. Never invent song names, artists or links.\n"
        "- If the question is not about Geometry Dash, answer in one or two lines and steer back.\n";
    if (f.active) {
        p += "Context: the player is looking at ";
        p += f.source == LevelFocus::Source::Editor ? "their level in the editor" : "a level";
        if (!f.name.empty()) p += " called \"" + f.name + "\"";
        if (f.id > 0) p += " (ID " + std::to_string(f.id) + ")";
        p += ".\n";
    }
    if (!profileSummary.empty()) p += profileSummary + "\n";
    if (!grounding.empty()) p += "\nDATA:\n" + grounding;
    return p;
}

namespace {
struct Ep { std::string url, model, token; bool discover = false; };

// Order: player's custom endpoint, the author's proxy, then free keyless fallbacks (community services: they can
// disappear or change without notice; if every one fails the UI falls back to the local brain). VERIFY endpoints.
std::vector<Ep> endpoints() {
    auto c = config();
    std::vector<Ep> v;
    auto custom = txt::trim(Mod::get()->getSettingValue<std::string>("brain-endpoint"));
    if (!custom.empty()) v.push_back({custom, c.model, c.token});
    else if (!c.url.empty()) v.push_back({c.url, c.model, c.token});
    static const Ep kFallbacks[] = {
        {"https://text.pollinations.ai/openai", "", "", true},   // model is discovered from /models (a fixed name started failing)
    };
    for (auto const& e : kFallbacks) v.push_back(e);
    return v;
}

} // namespace

namespace {
// Tries each endpoint in order; every attempt is spawned on the caller's holder (cancelled when the popup dies).
struct Chain : std::enable_shared_from_this<Chain> {
    std::vector<Ep> eps;
    matjson::Value msgs;
    lists::Holder* holder = nullptr;
    std::function<void(bool, std::string)> cb;

    // Picks a text model for the keyless service from its own model list (best effort, cached for the session).
    static std::string& discovered() { static std::string m; return m; }
    static int& discoveryState() { static int s = 0; return s; }   // 0 not tried, 1 done

    void run(size_t i, std::string lastErr) {
        if (i >= eps.size()) return cb(false, lastErr.empty() ? "no endpoint" : lastErr);
        auto const& ep = eps[i];
        if (ep.discover && discoveryState() == 0) {
            web::WebRequest mreq;
            auto self = shared_from_this();
            holder->spawn(mreq.get("https://text.pollinations.ai/models"), [self, i, lastErr](web::WebResponse res) {
                discoveryState() = 1;
                if (res.ok()) {
                    if (auto js = res.json()) {
                        auto root = js.unwrap();
                        std::vector<std::string> names;
                        if (root.isArray()) {
                            if (auto arr = root.asArray()) {
                                for (auto& m : arr.unwrap()) {
                                    std::string n;
                                    if (m.isString()) n = m.asString().unwrapOr("");
                                    else if (m.isObject()) n = m["name"].asString().unwrapOr("");
                                    std::string f = txt::fold(n);
                                    if (n.empty() || f.find("audio") != std::string::npos || f.find("image") != std::string::npos ||
                                        f.find("midijourney") != std::string::npos || f.find("unity") != std::string::npos) continue;
                                    names.push_back(n);
                                }
                            }
                        }
                        for (char const* pref : {"openai-fast", "openai", "mistral", "llama", "gemini"})
                            for (auto const& n : names) if (n == pref && discovered().empty()) discovered() = n;
                        if (discovered().empty() && !names.empty()) discovered() = names.front();
                    }
                }
                self->run(i, lastErr);
            });
            return;
        }
        std::string model = ep.discover ? discovered() : ep.model;
        auto body = matjson::makeObject({{"messages", msgs}, {"temperature", 0.4}, {"max_tokens", 800}, {"stream", false}});
        if (!model.empty()) body["model"] = model;
        web::WebRequest req;
        req.header("Content-Type", "application/json");
        if (!ep.token.empty()) req.header("Authorization", "Bearer " + ep.token);
        req.bodyJSON(body);
        auto self = shared_from_this();
        holder->spawn(req.post(ep.url), [self, i](web::WebResponse res) {
            auto next = [&](std::string err) { self->run(i + 1, std::move(err)); };
            auto json = res.json();
            if (!res.ok()) {
                std::string msg = "HTTP " + std::to_string(res.code());
                if (json) {
                    auto v = json.unwrap();
                    if (v.isObject()) {
                        auto e = v["error"];
                        if (e.isObject()) { if (auto m = e["message"].asString()) msg += ": " + txt::truncateUtf8(m.unwrap(), 160); }
                        else if (auto s = e.asString()) msg += ": " + txt::truncateUtf8(s.unwrap(), 160);
                    }
                }
                return next(msg);
            }
            if (!json) return next("invalid JSON");
            auto data = json.unwrap();
            if (!data.isObject()) return next("unexpected response");
            auto choices = data["choices"];
            if (!choices.isArray()) return next("no choices");
            auto first = choices[0];
            if (!first.isObject()) return next("no choices");
            auto message = first["message"];
            if (!message.isObject()) return next("no message");
            auto content = message["content"].asString();
            if (!content) return next("empty reply");
            std::string out = txt::sanitizeForChat(stripThink(content.unwrap()));
            if (out.empty()) return next("empty reply");
            self->cb(true, txt::truncateUtf8(out, 3500));
        });
    }
};
} // namespace

void ask(lists::Holder& holder, std::string system, std::vector<Turn> turns, std::function<void(bool, std::string)> cb) {
    auto chain = std::make_shared<Chain>();
    chain->eps = endpoints();
    if (chain->eps.empty()) return cb(false, "no endpoint");
    chain->msgs = matjson::Value::array();
    chain->msgs.push(matjson::makeObject({{"role", "system"}, {"content", system}}));
    for (auto const& t : turns)
        chain->msgs.push(matjson::makeObject({{"role", t.role}, {"content", txt::truncateUtf8(t.text, 1800)}}));
    chain->holder = &holder;
    chain->cb = std::move(cb);
    chain->run(0, "");
}

} // namespace brain
