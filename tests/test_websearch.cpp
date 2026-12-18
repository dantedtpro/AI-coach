#include "../src/data/WebSearch.hpp"
#include <cassert>
#include <cstdio>
int main() {
    assert(websearch::wants("recomendame canciones poco conocidas de newgrounds"));
    assert(websearch::wants("search the web for a dubstep song") && !websearch::wants("como uso el move trigger"));
    assert(websearch::wants("investiga el nuevo nivel de geometry dash"));
    assert(websearch::wants("quien hizo el nivel GRIEF") && websearch::wants("ultimas noticias de GD"));
    assert(websearch::makeQuery("canciones raras") == "canciones raras geometry dash newgrounds audio");
    assert(websearch::makeQuery("move trigger") == "move trigger geometry dash");
    assert(websearch::makeQuery("search the web for move trigger") == "move trigger geometry dash");
    assert(websearch::makeQuery("busca en internet mejores canciones de GD") == "mejores canciones de GD geometry dash newgrounds audio");
    assert(websearch::urlDecode("https%3A%2F%2Fa.com%2Fx%3Fq%3D1%26b") == "https://a.com/x?q=1&b");
    assert(websearch::urlEncode("a b&c") == "a%20b%26c");
    // Synthetic sample modeled on DuckDuckGo's html page (real markup NOT verified).
    std::string html =
        "<div class=\"result\"><h2 class=\"result__title\"><a rel=\"nofollow\" class=\"result__a\" href=\"//duckduckgo.com/l/?uddg=https%3A%2F%2Fwww.newgrounds.com%2Faudio%2Flisten%2F123&amp;rut=abc\">Cool <b>Song</b> by X</a></h2>"
        "<a class=\"result__snippet\" href=\"//duckduckgo.com/l/?uddg=x\">A <b>great</b> track &amp; more.</a></div>"
        "<div class=\"result\"><a class=\"result__a\" href=\"https://duckduckgo.com/y.js?ad=1\">Ad</a></div>"
        "<div class=\"result\"><a class=\"result__a\" href=\"https://example.org/p\">Second</a><div class=\"result__snippet\">No anchor snippet</div></div>";
    auto h = websearch::parseDdg(html);
    assert(h.size() == 2);
    assert(h[0].title == "Cool Song by X" && h[0].url == "https://www.newgrounds.com/audio/listen/123" && h[0].snippet == "A great track & more.");
    assert(h[1].url == "https://example.org/p" && h[1].snippet == "No anchor snippet");
    assert(websearch::parseDdg("garbage").empty());
    auto f = websearch::format(h); assert(f.find("1. Cool Song") == 0);
    auto fs = websearch::formatShort(h);
    assert(fs.find("1. Cool Song by X - https://www.newgrounds.com/audio/listen/123") == 0);
    assert(fs.find("2. Second - https://example.org/p") != std::string::npos);
    std::puts(f.c_str()); std::puts(fs.c_str()); std::puts("OK");
}
