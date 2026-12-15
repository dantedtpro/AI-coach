#include "Strings.hpp"
#include "../util/Text.hpp"
#include <algorithm>
#include <cstring>
#include <locale>
#include <set>

namespace {
struct Row { const char* v[5]; };
const Row kRows[] = {
#define X(k, es, en, pt, fr, de) { { es, en, pt, fr, de } },
#include "StringTable.inc"
#undef X
};
static_assert(sizeof(kRows) / sizeof(kRows[0]) == static_cast<size_t>(S::COUNT_), "string table mismatch");
}

namespace i18n {

const char* code(Lang l) {
    switch (l) {
        case Lang::ES: return "es";
        case Lang::EN: return "en";
        case Lang::PT: return "pt";
        case Lang::FR: return "fr";
        case Lang::DE: return "de";
    }
    return "en";
}

Lang parseLang(std::string_view c, Lang fallback) {
    if (c == "es") return Lang::ES;
    if (c == "en") return Lang::EN;
    if (c == "pt") return Lang::PT;
    if (c == "fr") return Lang::FR;
    if (c == "de") return Lang::DE;
    return fallback;
}

Lang systemLang() {
    std::string name;
    try { name = std::locale("").name(); } catch (...) { return Lang::EN; }
    std::string n = txt::fold(name);
    auto has = [&](const char* s) { return n.find(s) != std::string::npos; };
    if (txt::startsWith(n, "es_") || txt::startsWith(n, "es-") || has("spanish")) return Lang::ES;
    if (txt::startsWith(n, "pt_") || txt::startsWith(n, "pt-") || has("portuguese")) return Lang::PT;
    if (txt::startsWith(n, "fr_") || txt::startsWith(n, "fr-") || has("french")) return Lang::FR;
    if (txt::startsWith(n, "de_") || txt::startsWith(n, "de-") || has("german")) return Lang::DE;
    return Lang::EN;
}

const char* tr(S key, Lang lang) {
    const Row& r = kRows[static_cast<size_t>(key)];
    const char* s = r.v[static_cast<int>(lang)];
    return s ? s : r.v[1];
}

std::string fill(std::string_view p, std::initializer_list<std::string> args) {
    std::string out;
    out.reserve(p.size() + 16);
    auto it = args.begin();
    for (size_t i = 0; i < p.size(); ++i) {
        if (p[i] == '{' && i + 1 < p.size() && p[i + 1] == '}') {
            if (it != args.end()) out += *it++;
            ++i;
        } else {
            out.push_back(p[i]);
        }
    }
    return out;
}

Lang detect(std::string_view text, Lang fallback) {
    static const std::set<std::string> es = {"que","como","para","por","con","los","las","una","mis","hola","quiero","puedo","cual","donde","ayuda","dame","recomienda","recomiendame","puedes","hacer","mejor","es","muy","tengo","siguiente","esto"};
    static const std::set<std::string> en = {"the","what","how","is","are","to","of","and","for","with","my","can","does","which","best","should","hello","please","give","me","you","this","that","play","want","need"};
    static const std::set<std::string> pt = {"voce","nao","uma","com","meu","minha","qual","quero","fazer","ola","tambem","muito","obrigado","isso","pra","dicas","jogo"};
    static const std::set<std::string> fr = {"le","les","des","une","est","quoi","comment","pour","avec","mon","mes","je","vous","bonjour","quel","quelle","meilleur","niveau","peux","dans","pas","jouer"};
    static const std::set<std::string> de = {"der","die","das","und","ist","ich","wie","was","mit","fur","nicht","ein","eine","mein","meine","kann","hallo","welche","bitte","soll","spielen"};
    int sc[5] = {0, 0, 0, 0, 0};
    for (auto& t : txt::tokens(text)) {
        if (es.count(t)) ++sc[0];
        if (en.count(t)) ++sc[1];
        if (pt.count(t)) ++sc[2];
        if (fr.count(t)) ++sc[3];
        if (de.count(t)) ++sc[4];
    }
    int best = 0;
    for (int i = 1; i < 5; ++i) if (sc[i] > sc[best]) best = i;
    if (sc[best] == 0) return fallback;
    for (int i = 0; i < 5; ++i) if (i != best && sc[i] == sc[best]) return fallback;
    return static_cast<Lang>(best);
}

} // namespace i18n
