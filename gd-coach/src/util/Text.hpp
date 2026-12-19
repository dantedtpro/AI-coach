#pragma once
// Pure C++ text helpers (no Geode dependency, unit-testable).
#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>
#include <vector>

namespace txt {

inline bool startsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}

inline std::string trim(std::string_view v) {
    size_t a = 0, b = v.size();
    while (a < b && std::isspace(static_cast<unsigned char>(v[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(v[b - 1]))) --b;
    return std::string(v.substr(a, b - a));
}

// Never cuts a UTF-8 sequence in half (the v1 bug that produced invalid JSON).
inline std::string truncateUtf8(std::string s, size_t maxBytes) {
    if (s.size() <= maxBytes) return s;
    size_t cut = maxBytes;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
    s.resize(cut);
    s += "...";
    return s;
}

// Lowercase + strip Latin-1 accents (UTF-8 C3 xx). Other multibyte chars become spaces.
inline std::string fold(std::string_view in) {
    static constexpr char kMap[] =
        "aaaaaaaceeeeiiii"   // C3 80..8F
        "dnooooo ouuuuy s"   // C3 90..9F
        "aaaaaaaceeeeiiii"   // C3 A0..AF
        "dnooooo ouuuuy y";  // C3 B0..BF
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(in[i]);
        if (c < 0x80) {
            out.push_back(static_cast<char>(std::tolower(c)));
        } else if (c == 0xC3 && i + 1 < in.size()) {
            unsigned char d = static_cast<unsigned char>(in[i + 1]);
            out.push_back((d >= 0x80 && d <= 0xBF) ? kMap[d - 0x80] : ' ');
            ++i;
        } else {
            size_t extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
            i += std::min(extra, in.size() - i - 1);
            out.push_back(' ');
        }
    }
    return out;
}

inline std::vector<std::string> tokens(std::string_view in) {
    std::string f = fold(in);
    std::vector<std::string> out;
    std::string cur;
    auto flush = [&] {
        if (cur.size() >= 2) out.push_back(cur);
        cur.clear();
    };
    for (char ch : f) {
        if (std::isalnum(static_cast<unsigned char>(ch))) cur.push_back(ch);
        else flush();
    }
    flush();
    return out;
}

inline std::string join(const std::vector<std::string>& v, std::string_view sep) {
    std::string r;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) r += sep;
        r += v[i];
    }
    return r;
}

// Prepares LLM output for GD's bitmap fonts: strips markdown, keeps "10*" star notation,
// drops emoji / unsupported symbols, normalizes dashes and quotes.
inline std::string sanitizeForChat(const std::string& raw) {
    std::string s;
    s.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '*' && i + 1 < raw.size() && raw[i + 1] == '*') { ++i; continue; }
        s.push_back(raw[i]);
    }

    std::string out;
    out.reserve(s.size());
    size_t pos = 0;
    while (pos <= s.size()) {
        size_t end = s.find('\n', pos);
        if (end == std::string::npos) end = s.size();
        std::string line = s.substr(pos, end - pos);
        pos = end + 1;

        size_t a = 0;
        while (a < line.size() && (line[a] == ' ' || line[a] == '\t')) ++a;
        if (a < line.size() && line[a] == '#') {
            while (a < line.size() && line[a] == '#') ++a;
            while (a < line.size() && line[a] == ' ') ++a;
        } else if (a + 1 < line.size() && (line[a] == '*' || line[a] == '+') && line[a + 1] == ' ') {
            line[a] = '-';
        }

        std::string o;
        for (size_t i = a; i < line.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(line[i]);
            if (c == '`' || c == '~' || c == '\r') continue;
            if (c == '*') {
                bool prevDigit = i > a && std::isdigit(static_cast<unsigned char>(line[i - 1]));
                if (!prevDigit) continue;
            }
            if (c >= 0xF0) { i += std::min<size_t>(3, line.size() - i - 1); continue; }
            if (c == 0xC2 && i + 1 < line.size() && static_cast<unsigned char>(line[i + 1]) == 0xA0) {
                o.push_back(' '); ++i; continue;
            }
            if (c >= 0xE0) {
                if (c == 0xE2 && i + 2 < line.size() && static_cast<unsigned char>(line[i + 1]) == 0x80) {
                    unsigned char c3 = static_cast<unsigned char>(line[i + 2]);
                    if (c3 == 0x94 || c3 == 0x93 || c3 == 0xA2) o.push_back('-');
                    else if (c3 == 0x98 || c3 == 0x99) o.push_back('\'');
                    else if (c3 == 0x9C || c3 == 0x9D) o.push_back('"');
                    else if (c3 == 0xA6) o += "...";
                }
                i += std::min<size_t>(2, line.size() - i - 1);
                continue;
            }
            o.push_back(static_cast<char>(c));
        }
        out += o;
        if (end < s.size()) out.push_back('\n');
        if (end >= s.size()) break;
    }

    std::string cleaned;
    cleaned.reserve(out.size());
    int nl = 0;
    for (char ch : out) {
        if (ch == '\n') { if (++nl <= 2) cleaned.push_back(ch); }
        else { nl = 0; cleaned.push_back(ch); }
    }
    return trim(cleaned);
}

// Finds "ID: 12345678" style references (5-9 digits).
inline std::vector<int> extractIDs(const std::string& text, size_t maxIds = 3) {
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
            if (v > 1000 && std::find(ids.begin(), ids.end(), v) == ids.end()) {
                ids.push_back(v);
                if (ids.size() >= maxIds) break;
            }
        }
        i = j > 0 ? j - 1 : j;
    }
    return ids;
}

} // namespace txt
