#include "WebSearch.hpp"
#include <algorithm>
#include "../util/Text.hpp"
#include <cctype>
#include <cstdlib>

namespace websearch {
namespace {
bool has(std::string const& padded, char const* w) { return padded.find(w) != std::string::npos; }

std::string decodeEntities(std::string s) {
    static const std::pair<char const*, char const*> map[] = {{"&amp;", "&"}, {"&quot;", "\""}, {"&#x27;", "'"}, {"&#39;", "'"},
                                                              {"&lt;", "<"}, {"&gt;", ">"}, {"&nbsp;", " "}};
    for (auto const& [a, b] : map) {
        size_t p = 0, n = std::char_traits<char>::length(a);
        while ((p = s.find(a, p)) != std::string::npos) { s.replace(p, n, b); p += std::char_traits<char>::length(b); }
    }
    return s;
}
std::string stripTags(std::string const& in) {
    std::string out; bool tag = false;
    for (char c : in) { if (c == '<') tag = true; else if (c == '>') tag = false; else if (!tag) out += c; }
    std::string d = decodeEntities(out), r; bool sp = false;
    for (char c : d) {                                     // collapse whitespace
        if (std::isspace((unsigned char)c)) { sp = true; continue; }
        if (sp && !r.empty()) r += ' ';
        sp = false; r += c;
    }
    return r;
}
std::string attr(std::string const& tag, std::string const& name) {
    auto p = tag.find(name + "=\"");
    if (p == std::string::npos) return "";
    p += name.size() + 2;
    auto e = tag.find('"', p);
    return e == std::string::npos ? "" : tag.substr(p, e - p);
}
}

bool wants(std::string const& q) {
    std::string p = " " + txt::join(txt::tokens(q), " ") + " ";
    return has(p, " cancion") || has(p, " song") || has(p, " musica") || has(p, " music") || has(p, "newgrounds") ||
           has(p, " artista") || has(p, " artist") || has(p, " soundtrack ") || has(p, " album ") || has(p, " banda ") ||
           has(p, " google ") || has(p, " internet ") || has(p, " busca en la web") || has(p, " busca en internet") ||
           has(p, " buscar en internet") || has(p, " busca online") || has(p, " busca en google") || has(p, " googlea ") ||
           has(p, " search the web") || has(p, " search online") || has(p, " search for ") || has(p, " look up ") ||
           has(p, " investiga ") || has(p, " averigua ") || has(p, " noticias ") || has(p, " news ") ||
           has(p, " novedades ") || has(p, " ultimas ") || has(p, " ultimo ") || has(p, " ultima ") || has(p, " latest ") ||
           has(p, " actualizacion ") || has(p, " update ") || has(p, " parche ") || has(p, " patch ") ||
           has(p, " que paso con") || has(p, " what happened ") || has(p, " when did ") || has(p, " cuando salio ") ||
           has(p, " fecha de salida") || has(p, " release date") || has(p, " torneo ") || has(p, " tournament ") ||
           has(p, " evento ") || has(p, " concurso ") || has(p, " contest ") || has(p, " discord ") || has(p, " reddit ") ||
           has(p, " fandom ") || has(p, " wiki ") || has(p, " quien hizo ") || has(p, " quien creo ") ||
           has(p, " who made ") || has(p, " who created ") || has(p, " precio ") || has(p, " comprar ");
}

std::string makeQuery(std::string const& q) {
    std::string s = txt::trim(txt::truncateUtf8(txt::trim(q), 120));
    std::string f = txt::fold(s);
    static const char* kPrefixes[] = {"busca en internet ", "busca en la web ", "busca en google ", "buscar en internet ",
                                      "search the web for ", "search the web ", "search online for ", "search online ",
                                      "search for ", "look up ", "investiga ", "averigua ", "googlea "};
    auto asciiPrefix = [&](char const* pref, size_t n) {   // case-insensitive on ASCII, byte offsets match the original
        if (s.size() <= n) return false;
        for (size_t i = 0; i < n; ++i) {
            char a = s[i];
            if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
            if (a != pref[i]) return false;
        }
        return true;
    };
    for (auto* pref : kPrefixes) {
        size_t n = std::char_traits<char>::length(pref);
        if (asciiPrefix(pref, n)) {
            s = txt::trim(s.substr(n));
            f = txt::fold(s);
            break;
        }
    }
    if (f.find("geometry dash") == std::string::npos && f.find("newgrounds") == std::string::npos) s += " geometry dash";
    bool song = f.find("cancion") != std::string::npos || f.find("song") != std::string::npos || f.find("music") != std::string::npos ||
                f.find("soundtrack") != std::string::npos || f.find("album") != std::string::npos;
    if (song && f.find("newgrounds") == std::string::npos) s += " newgrounds audio";
    return s;
}

std::string urlEncode(std::string const& s) {
    static const char* hex = "0123456789ABCDEF";
    std::string o;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
        else { o += '%'; o += hex[c >> 4]; o += hex[c & 15]; }
    }
    return o;
}
std::string urlDecode(std::string const& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() + 0 && std::isxdigit((unsigned char)s[i + 1]) && std::isxdigit((unsigned char)s[i + 2])) {
            o += (char)std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2;
        } else if (s[i] == '+') o += ' ';
        else o += s[i];
    }
    return o;
}

std::vector<SearchHit> parseDdg(std::string const& html, size_t max) {
    std::vector<SearchHit> out;
    size_t pos = 0;
    while (out.size() < max) {
        size_t m = html.find("class=\"result__a\"", pos);
        if (m == std::string::npos) break;
        size_t a = html.rfind("<a ", m);
        size_t gt = html.find('>', m);
        if (a == std::string::npos || gt == std::string::npos) break;
        size_t end = html.find("</a>", gt);
        if (end == std::string::npos) break;
        std::string tag = html.substr(a, gt - a + 1);
        SearchHit h;
        h.title = stripTags(html.substr(gt + 1, end - gt - 1));
        std::string href = decodeEntities(attr(tag, "href"));
        auto u = href.find("uddg=");
        if (u != std::string::npos) {
            auto e = href.find('&', u);
            h.url = urlDecode(href.substr(u + 5, e == std::string::npos ? std::string::npos : e - u - 5));
        } else if (href.rfind("http", 0) == 0) h.url = href;
        size_t next = html.find("class=\"result__a\"", end);
        size_t sn = html.find("class=\"result__snippet\"", end);
        if (sn != std::string::npos && (next == std::string::npos || sn < next)) {
            size_t sg = html.find('>', sn);
            size_t a1 = html.find("</a>", sg), d1 = html.find("</div>", sg);
            size_t e2 = std::min(a1, d1);
            if (sg != std::string::npos && e2 != std::string::npos) h.snippet = stripTags(html.substr(sg + 1, e2 - sg - 1));
        }
        pos = end;
        bool ad = href.find("duckduckgo.com/y.js") != std::string::npos || h.url.find("duckduckgo.com/y.js") != std::string::npos;
        if (!ad && !h.title.empty() && !h.url.empty()) out.push_back(std::move(h));
    }
    return out;
}

std::string format(std::vector<SearchHit> const& hits, size_t maxChars) {
    std::string s;
    int i = 1;
    for (auto const& h : hits) {
        std::string b = std::to_string(i++) + ". " + h.title + " - " + txt::truncateUtf8(h.snippet, 260) + " (" + h.url + ")\n";
        if (s.size() + b.size() > maxChars) break;
        s += b;
    }
    return s;
}

std::string formatShort(std::vector<SearchHit> const& hits, size_t max) {
    std::string s;
    size_t n = 0;
    for (auto const& h : hits) {
        if (n >= max) break;
        if (h.title.empty()) continue;
        if (!s.empty()) s += "\n";
        s += std::to_string(++n) + ". " + txt::truncateUtf8(h.title, 70);
        if (!h.url.empty()) s += " - " + txt::truncateUtf8(h.url, 90);
        std::string sn = txt::trim(h.snippet);
        if (!sn.empty()) s += "\n   " + txt::truncateUtf8(sn, 150);   // so a failed AI still leaves useful content
    }
    return s;
}
} // namespace websearch
