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
        auto a = s.find(">>>");
        if (a == std::string::npos) break;
        auto b = s.find("```", a);
        if (b == std::string::npos) { s.erase(a); break; }
        s.erase(a, b + 8 - a);
    }
    return s;
}

// --- Diccionario de términos de Geometry Dash (para que la IA entienda "fluke", "jump", "wave", etc.) ---
// Cada término tiene: nombre, significado en español, y palabras clave relacionadas.
struct GDDTerm {
    std::string en;       // término en inglés (usado en el prompt)
    std::string es;      // significado en español
    std::vector<std::string> keywords;  // variantes/aliases
};
const std::vector<GDDTerm> kGDTerms = {
    {"wave", "nivel wave (flotador)", {"wave", "flot", "float"}},
    {"ship", "nivel ship (nave)", {"ship", "nave", "fly"}},
    {"ball", "nivel ball (bola)", {"ball", "bola"}},
    {"ufo", "nivel ufo", {"ufo", "ufo", "ufO"}},
    {"robot", "nivel robot", {"robot", "roboto"}},
    {"spider", "nivel spider (araña)", {"spider", "araña", "spider"}},
    {"jet", "nivel jet", {"jet", "jetpack"}},
    {"cube", "nivel cube (cubo)", {"cube", "cubo"}},
    {"mini cube", "mini cube", {"mini cube", "minicube", "minicube"}},
    {"demon", "nivel demon (demonio)", {"demon", "demonio", "extreme demon"}},
    {"easy", "fácil", {"easy", "fácil", "easy"}},
    {"medium", "mediano", {"medium", "mediano"}},
    {"hard", "difícil", {"hard", "difícil", "hard"}},
    {"insane", "insano", {"insane", "insano"}},
    {"extreme demon", "extreme demon", {"extreme demon", "extreme demon", "extreme"}},
    {"fluke", "levelo por suerte / fluke jump", {"fluke", "fluke", "suerte", "lucky", "jump by luck"}},
    {"jump", "salto / jump skill", {"jump", "salto", "jump skill"}},
    {"speed", "velocidad / speed", {"speed", "velocidad", "speed"}},
    {"timing", "timing / ritmo", {"timing", "ritmo", "timing"}},

    // Tipos de terreno / mechanics
    {"auto", "auto level", {"auto", "auto", "level auto"}},
    {"dual", "dual level", {"dual", "dual", "doble"}},
    {"mini", "level mini", {"mini", "miniatura", "minisize"}},
    {"triple", "triple speed", {"triple", "triple", "3x speed"}},
    {"half", "half speed", {"half", "medio", "0.5x"}},
    {"speed pad", "speed pad", {"speed pad", "speed pad", "speedup"}},
    {"size pad", "size pad", {"size pad", "tamaño", "grow", "shrink"}},

    // Elementos comunes
    {"spike", "pincho / spike", {"spike", "pincho", "spikes"}},
    {"portal", "portal / portal", {"portal", "portal", "portals"}},
    {"color change", "cambio de color", {"color change", "color", "cambio"}},
    {"thrust", "empuje / thrust", {"thrust", "empuje"}},
    {"wind", "viento / wind", {"wind", "viento"}},

    // Estados del nivel
    {"completed", "nivel completado", {"completed", "completado", "beaten"}},
    {"first try", "a la primera", {"first try", "a la primera", "1st try"}},
    {"practice", "práctica", {"practice", "practica", "pt"}},

    // Generales
    {"rating", "calificación / rating", {"rating", "calificación", "rating"}},
    {"difficulty", "dificultad", {"difficulty", "dificultad"}},

    // Alias comunes que la IA pueda usar
    {"gd", "Geometry Dash", {"gd", "geometry dash", "geodash"}},
};

// Extrae el término GD de una pregunta (busca en el diccionario kGDTerms)
std::string extractGDTerm(std::string const& question) {
    std::string q = question;
    // Normalizar: minúsculas, quitar acentos simples para matching
    for (auto& c : q) c = static_cast<char>(std::tolower(c));
    for (auto const& term : kGDTerms) {
        for (auto const& kw : term.keywords) {
            std::string kwLower = kw;
            for (auto& c : kwLower) c = static_cast<char>(std::tolower(c));
            if (q.find(kwLower) != std::string::npos) {
                return term.en;   // retornamos el término canónico en inglés
            }
        }
    }
    return "";
}

// Extrae IDs de nivel (patrones tipo "12345678" de 5-9 dígitos) de un texto
std::vector<int> extractLevelIDs(std::string const& text, int maxIds = 5) {
    std::vector<int> ids;
    size_t n = text.size();
    for (size_t i = 0; i + 2 < n; ++i) {
        bool boundary = (i == 0) || !std::isalnum(static_cast<unsigned char>(text[i - 1]));
        if (!boundary) continue;
        if (std::tolower(static_cast<unsigned char>(text[i])) != 'i' ||
            std::tolower(static_cast<unsigned char>(text[i + 1])) != 'd') continue;
        size_t j = i + 2;
        if (j < n && std::isalnum(static_cast<unsigned char>(text[j]))) continue;
        while (j < n && (text[j] == ' ' || text[j] == ':' || text[j] == '#' || text[j] == '-')) ++j;
        size_t ds = j;
        while (j < n && std::isdigit(static_cast<unsigned char>(text[j]))) ++j;
        size_t len = j - ds;
        if (len >= 5 && len <= 9) {
            int v = std::stoi(text.substr(ds, len));
            if (v > 1000) {
                // evito duplicados
                if (std::find(ids.begin(), ids.end(), v) == ids.end()) {
                    ids.push_back(v);
                    if (static_cast<int>(ids.size()) >= maxIds) break;
                }
            }
        }
        i = j > 0 ? j - 1 : j;
    }
    return ids;
}

// Detecta si la pregunta menciona algún tipo de nivel GD desde el diccionario
bool mentionsGDTerm(std::string const& question, std::string& outTerm) {
    std::string term = extractGDTerm(question);
    if (!term.empty()) {
        outTerm = term;
        return true;
    }
    return false;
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
        "- The DATA block below is verified and authoritative. Use it first. WEB RESULTS and guide excerpts inside DATA are "
        "live context but may be wrong or outdated; only use what is relevant.\n"
        "- Ground your answer in DATA. If DATA does not cover the question, give brief general GD guidance and say it is not "
        "verified live data; never claim to have checked a page that is not in DATA.\n"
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
    // Agregamos el diccionario de términos GD para que la IA entienda términos especiales
    std::string termDict;
    for (auto const& t : kGDTerms) {
        if (!termDict.empty()) termDict += " | ";
        termDict += t.en + " (" + t.es + ")";
    }
    p += "\n--- Diccionario de términos GD para tu referencia ---\n" + termDict +
         "\nUsa estos términos cuando el jugador hable de tipos de niveles (wave, ship, fluke, cube, etc.)";
    return p;
}

namespace {
struct Ep { std::string url, model, token; bool discover = false; std::string label; };

// Order: player's custom endpoint, the author's proxy, then free keyless fallbacks (community services: they can
// disappear or change without notice; if every one fails the UI falls back to the local brain). VERIFY endpoints.
std::vector<Ep> endpoints() {
    auto c = config();
    std::vector<Ep> v;
    auto custom = txt::trim(Mod::get()->getSettingValue<std::string>("brain-endpoint"));
    if (!custom.empty()) v.push_back({custom, c.model, c.token});
    else if (!c.url.empty()) v.push_back({c.url, c.model, c.token});
    static const Ep kFallbacks[] = {
        // OVHcloud AI Endpoints anonymous tier: no key, no account, EU-hosted, 2 requests/minute per IP and model.
        // Different models have separate quotas, so the chain can fall through when one is limited.
        {"https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions", "gpt-oss-120b", "", false, "OVHcloud"},
        {"https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions", "Meta-Llama-3_3-70B-Instruct", "", false, "OVHcloud"},
        {"https://oai.endpoints.kepler.ai.cloud.ovh.net/v1/chat/completions", "Mistral-Small-3.2-24B-Instruct-2506", "", false, "OVHcloud"},
        // Pollinations Classic: no model field on purpose. 2026-12: its advertised aliases return 400
        // ("Invalid model or alias: openai/gpt-6-luna:classic"), so this is now only a best-effort last resort.
        {"https://text.pollinations.ai/openai", "", "", false, "Pollinations"},
    };
    for (auto const& e : kFallbacks) v.push_back(e);
    return v;
}

// Extrae información de nivel de una pregunta: tipo GD, IDs, y contexto breve
struct LevelInfo {
    std::string gdTerm;       // término tipo "wave", "cube", etc.
    std::vector<int> levelIDs; // IDs de nivel mencionados
    std::string levelContext; // frase contexto con "fluke", "jump", etc.
};

LevelInfo parseLevelInfo(std::string const& question) {
    LevelInfo info;
    // 1. Detectar término GD
    info.gdTerm = extractGDTerm(question);
    // 2. Extraer IDs de nivel
    info.levelIDs = extractLevelIDs(question);
    // 3. Contexto breve: buscar palabras como "fluke", "jump", "first try", "practice"
    std::string q = question;
    for (auto& c : q) c = static_cast<char>(std::tolower(c));
    if (q.find("fluke") != std::string::npos) info.levelContext += " contexto: fluke/suerte ";
    if (q.find("jump") != std::string::npos) info.levelContext += " contexto: salto ";
    if (q.find("first try") != std::string::npos || q.find("a la primera") != std::string::npos) info.levelContext += " contexto: primera intentona ";
    if (q.find("practice") != std::string::npos || q.find("practica") != std::string::npos) info.levelContext += " contexto: práctica ";
    return info;
}

} // namespace

namespace {
// Tries each endpoint in order; every attempt is spawned on the caller's holder (cancelled when the popup dies).
struct Chain : std::enable_shared_from_this<Chain> {
    std::vector<Ep> eps;
    matjson::Value msgs;
    lists::Holder* holder = nullptr;
    std::function<void(bool, std::string, bool)> cb;

    // Picks a text model for the keyless service from its own model list (best effort, cached for the session).
    static std::string& discovered() { static std::string m; return m; }
    static int& discoveryState() { static int s = 0; return s; }   // 0 not fetched yet, 1 fetched (or service answered)

    // /models can list provider-prefixed aliases ("openai/gpt-...:classic") or image models that the chat endpoint rejects.
    static bool isChatAlias(std::string const& n) {
        if (n.empty() || n.size() > 64) return false;
        for (char c : n) {
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                      c == '-' || c == '_' || c == '.';
            if (!ok) return false;
        }
        return true;
    }

    static bool isTextModel(matjson::Value& m) {
        std::string n;
        if (m.isString()) {
            n = m.asString().unwrapOr("");
        } else if (m.isObject()) {
            n = m["name"].asString().unwrapOr("");
            auto out = m["output_modalities"];
            if (out.isArray()) {
                if (auto a = out.asArray()) {
                    bool text = false;
                    for (auto& x : a.unwrap()) {
                        auto s = x.asString();
                        if (s && s.unwrap() == "text") text = true;
                    }
                    if (!text) return false;
                }
            }
        }
        if (n.empty()) return false;
        std::string f = txt::fold(n);
        static const char* bad[] = {"audio", "image", "video", "music", "whisper", "tts", "midijourney", "unity",
                                    "flux", "sdxl", "seedream", "kontext", "veo", "sora", "embed", "nanobanana"};
        for (auto const* b : bad) if (f.find(b) != std::string::npos) return false;
        return true;
    }

    void run(size_t i, std::string lastErr, bool lastRate = false) {
        if (i >= eps.size()) return cb(false, lastErr.empty() ? std::string("no endpoint") : lastErr, lastRate);
        auto const& ep = eps[i];
        if (ep.discover && discoveryState() == 0) {
            web::WebRequest mreq;
            auto self = shared_from_this();
            holder->spawn(mreq.get("https://text.pollinations.ai/models"), [self, i, lastErr, lastRate](web::WebResponse res) {
                std::vector<std::string> names;
                bool gotList = false;
                if (res.ok()) {
                    if (auto js = res.json()) {
                        auto root = js.unwrap();
                        if (root.isArray()) {
                            gotList = true;
                            if (auto arr = root.asArray()) {
                                for (auto& m : arr.unwrap()) {
                                    if (!Chain::isTextModel(m)) continue;
                                    names.push_back(m.isString() ? m.asString().unwrapOr("") : m["name"].asString().unwrapOr(""));
                                }
                            }
                        }
                    }
                }
                if (gotList || !names.empty()) discoveryState() = 1;   // valid model list seen; do not re-fetch on every question
                for (char const* pref : {"openai-fast", "openai", "mistral", "llama", "gemini", "gpt-oss"})
                    for (auto const& n : names) if (n == pref && discovered().empty()) discovered() = n;
                if (discovered().empty())
                    for (auto const& n : names) if (Chain::isChatAlias(n)) { discovered() = n; break; }
                // If no safe alias is found, discovered() stays empty and request() omits the model field
                // (the service default). A failed /models call leaves discoveryState at 0, but the chat request
                // still goes out with the default model. Call request() directly: run() would re-enter discovery forever.
                self->request(i, std::move(lastErr), lastRate);
            });
            return;
        }
        request(i, std::move(lastErr), lastRate);
    }

    void request(size_t i, std::string lastErr, bool lastRate, bool modelRetry = false) {
        if (i >= eps.size()) return cb(false, lastErr.empty() ? std::string("no endpoint") : lastErr, lastRate);
        auto const& ep = eps[i];
        std::string model = ep.discover ? discovered() : ep.model;   // empty = let the service pick its default model
        auto body = matjson::makeObject({{"messages", msgs}, {"temperature", 0.4}, {"max_tokens", 800}, {"stream", false}});
        if (!model.empty()) body["model"] = model;
        web::WebRequest req;
        req.header("Content-Type", "application/json");
        if (!ep.token.empty()) req.header("Authorization", "Bearer " + ep.token);
        req.bodyJSON(body);
        auto self = shared_from_this();
        holder->spawn(req.post(ep.url), [self, i, lastRate, model, modelRetry](web::WebResponse res) {
            auto next = [&](std::string err, bool rate = false) { self->run(i + 1, std::move(err), lastRate || rate); };
            auto json = res.json();
            if (!res.ok()) {
                auto const& cur = self->eps[i];
                std::string msg = (cur.label.empty() ? std::string() : cur.label + " ") +
                                  (res.code() > 0 ? "HTTP " + std::to_string(res.code()) : std::string("network error"));
                bool rate = res.code() == 402 || res.code() == 429;
                if (json) {
                    auto v = json.unwrap();
                    if (v.isObject()) {
                        auto e = v["error"];
                        if (e.isObject()) {
                            if (auto c = e["code"].asString()) {
                                auto cs = c.unwrap();
                                if (cs.find("FREE_LIMIT") != std::string::npos || cs.find("RATE") != std::string::npos ||
                                    cs.find("rate") != std::string::npos)
                                    rate = true;
                                if (!cs.empty()) msg += " [" + txt::truncateUtf8(cs, 40) + "]";
                            }
                            if (auto m = e["message"].asString()) msg += ": " + txt::truncateUtf8(m.unwrap(), 160);
                        } else if (auto s = e.asString()) {
                            msg += ": " + txt::truncateUtf8(s.unwrap(), 160);
                        } else if (auto m = v["message"].asString()) {
                            msg += ": " + txt::truncateUtf8(m.unwrap(), 160);
                        }
                    }
                }
                std::string f = txt::fold(msg);
                if (f.find("free_limit") != std::string::npos || f.find("rate limit") != std::string::npos ||
                    f.find("rate-limit") != std::string::npos || f.find("ratelimit") != std::string::npos ||
                    f.find("too many request") != std::string::npos || f.find("quota") != std::string::npos)
                    rate = true;
                if (res.code() == 400 && self->eps[i].discover && !modelRetry && !model.empty() &&
                    f.find("model") != std::string::npos &&
                    (f.find("invalid") != std::string::npos || f.find("not found") != std::string::npos ||
                     f.find("unknown") != std::string::npos || f.find("does not exist") != std::string::npos)) {
                    discovered().clear();            // the picked model was rejected; retry once WITHOUT a model field
                    return self->request(i, std::move(msg), lastRate || rate, true);
                }
                return next(msg, rate);
            }
        });
    }
};
} // namespace

void ask(lists::Holder& holder, std::string system, std::vector<Turn> turns,
         std::function<void(bool ok, std::string textOrError, bool rateLimited)> cb) {
    auto chain = std::make_shared<Chain>();
    chain->eps = endpoints();
    if (chain->eps.empty()) return cb(false, "no endpoint", false);
    chain->msgs = matjson::Value::array();
    chain->msgs.push(matjson::makeObject({{"role", "system"}, {"content", system}}));
    for (auto const& t : turns)
        chain->msgs.push(matjson::makeObject({{"role", t.role}, {"content", txt::truncateUtf8(t.text, 1800)}}));
    chain->holder = &holder;
    chain->cb = std::move(cb);
    chain->run(0, "");
}

} // namespace brain