#include "NlwNet.hpp"

using namespace geode::prelude;

namespace nlw {
// Sheet: "Non-Listworthy Extreme Demons". VERIFY: export?format=csv works for this sheet and redirects are followed.
static constexpr char const* kUrl = "https://docs.google.com/spreadsheets/d/1YxUE2kkvhT2E6AjnkvTf-o8iu_shSLbuFkEFcZOvieA/export?format=csv&gid=0";

void load(lists::Holder& holder, std::function<void(bool)> cb, bool force) {
    if (state() == State::Loading || (state() == State::Ready && !force)) return;
    bool hadData = state() == State::Ready && !all().empty();
    setState(State::Loading);
    web::WebRequest req;
    holder.spawn(req.get(kUrl), [cb, hadData](web::WebResponse res) {
        auto fail = [&, hadData] { setState(hadData ? State::Ready : State::Failed); if (cb) cb(false); };
        if (!res.ok()) return fail();
        auto s = res.string();
        if (!s) return fail();
        std::vector<NlwLevel> v;
        if (!parseCsv(s.unwrap(), v)) return fail();
        set(std::move(v));
        if (cb) cb(true);
    });
}
}
