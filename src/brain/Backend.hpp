#pragma once
// Optional "online brain": any OpenAI-compatible /chat/completions endpoint.
// Works with a hosted proxy (see worker/), a local Ollama (http://localhost:11434/v1/chat/completions) or any
// compatible provider. Users never need an account: the default endpoint is baked in by the mod author.
#include "../data/Lists.hpp"
#include "../data/Profile.hpp"
#include "../i18n/Strings.hpp"
#include <functional>
#include <string>
#include <vector>

struct Turn {
    std::string role;   // "user" | "assistant"
    std::string text;
};

namespace brain {
bool available();       // an endpoint is configured and online mode is enabled in settings
std::string systemPrompt(Lang lang, bool concise, std::string const& grounding,
                         LevelFocus const& focus, std::string const& profileSummary);
// cb(ok, textOrError, rateLimited). rateLimited is true for HTTP 402/429 / FREE_LIMIT quota errors.
void ask(lists::Holder& holder, std::string system, std::vector<Turn> turns,
         std::function<void(bool ok, std::string textOrError, bool rateLimited)> cb);
}
