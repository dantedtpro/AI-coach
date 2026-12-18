#pragma once
#include "Lists.hpp"
#include "Nlw.hpp"
namespace nlw {
// Downloads the public sheet as CSV (no key). No-op while loading or (unless force) when already ready.
void load(lists::Holder& holder, std::function<void(bool ok)> cb, bool force = false);
}
