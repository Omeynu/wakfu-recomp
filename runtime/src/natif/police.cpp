#include "natif/police.h"
#include <cmath>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include "config.h"

namespace wk::natif {
namespace {
std::mutex g_mu;
std::unordered_map<uint32_t, std::vector<Lettre>> g_atlas;   // par adresse physique de base
}  // namespace

uint32_t FacteurPolice() { return uint32_t(std::ceil(config::g.renderScale)); }
void NoterLettre(uint32_t base, Lettre l) {
    std::lock_guard g(g_mu);
    auto& v = g_atlas[base];
    std::erase_if(v, [&](const Lettre& o) { return o.x < l.x + l.w && l.x < o.x + o.w && o.y < l.y + l.h && l.y < o.y + o.h; });
    v.push_back(std::move(l));
}
void OublierLettres(uint32_t base) {
    std::lock_guard g(g_mu);
    g_atlas.erase(base);
}
bool AtlasAgrandi(uint32_t base) {
    std::lock_guard g(g_mu);
    return g_atlas.contains(base);
}
void ComposerAtlas(uint32_t base, uint32_t w, uint32_t h, uint32_t k, const uint8_t* un, uint8_t* dst) {
    const size_t pas = size_t(w) * k;
    for (uint32_t y = 0; y < h; y++) {
        uint8_t* r = dst + pas * k * y;
        for (uint32_t x = 0; x < w; x++) memset(r + size_t(x) * k, un[size_t(y) * w + x], k);
        for (uint32_t i = 1; i < k; i++) memcpy(r + pas * i, r, pas);
    }
    std::lock_guard g(g_mu);
    const auto a = g_atlas.find(base);
    if (a == g_atlas.end()) return;
    for (const Lettre& l : a->second)
        if (l.x + l.w <= w && l.y + l.h <= h && l.px.size() == size_t(l.w) * l.h * k * k)
            for (uint32_t y = 0; y < l.h * k; y++)
                memcpy(dst + pas * (size_t(l.y) * k + y) + size_t(l.x) * k, l.px.data() + size_t(l.w) * k * y, size_t(l.w) * k);
}
}  // namespace wk::natif
