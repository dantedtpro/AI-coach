#include "Backend.hpp"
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
    return Mod::get()->getSettingValue<bool>("online-enabled") && !config().url.empty();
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

void ask(lists::Holder& holder, std::string system, std::vector<Turn> turns, std::function<void(bool, std::string)> cb) {
    auto cfg = config();
    if (cfg.url.empty()) return cb(false, "no endpoint");

    auto msgs = matjson::Value::array();
    msgs.push(matjson::makeObject({{"role", "system"}, {"content", system}}));
    for (auto const& t : turns)
        msgs.push(matjson::makeObject({{"role", t.role}, {"content", txt::truncateUtf8(t.text, 1800)}}));
    auto body = matjson::makeObject({{"messages", msgs}, {"temperature", 0.4}, {"max_tokens", 800}, {"stream", false}});
    if (!cfg.model.empty()) body["model"] = cfg.model;

    web::WebRequest req;
    req.header("Content-Type", "application/json");
    if (!cfg.token.empty()) req.header("Authorization", "Bearer " + cfg.token);
    req.bodyJSON(body);

    holder.spawn(req.post(cfg.url), [cb](web::WebResponse res) {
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
            return cb(false, msg);
        }
        if (!json) return cb(false, "invalid JSON");
        auto data = json.unwrap();
        if (!data.isObject()) return cb(false, "unexpected response");
        auto choices = data["choices"];
        if (!choices.isArray()) return cb(false, "no choices");
        auto first = choices[0];
        if (!first.isObject()) return cb(false, "no choices");
        auto message = first["message"];
        if (!message.isObject()) return cb(false, "no message");
        auto content = message["content"].asString();
        if (!content) return cb(false, "empty reply");
        std::string out = txt::sanitizeForChat(stripThink(content.unwrap()));
        if (out.empty()) return cb(false, "empty reply");
        cb(true, txt::truncateUtf8(out, 3500));
    });
}

} // namespace brain
