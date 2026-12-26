// Crochets sur le moteur de police de XUI (interface IXuiFontRenderer, table 0x820503C4) : lettres nettes au-delà de 720p,
// voir natif/police.h. L'original est toujours appelé et son résultat gardé ; un échec de la version fine laisse la lettre du jeu.
#include <bit>
#include <mutex>
#include <unordered_map>
#include <utility>
#include "guest.h"
#include "natif/police.h"
#include "natif/textures.h"

using wk::Ld32;
using wk::St32;
namespace {
std::unordered_map<uint32_t, uint32_t> g_fines;   // police du jeu -> la même, k fois plus grande 
std::mutex g_mu;   // g_fines, tampon ; pris après les verrous de XUI, jamais avant
struct Verrou { bool ecoute = false, detourne = false; uint32_t pas = 0, bits = 0; };
thread_local Verrou t_verrou;   // LockRect de la lettre en cours : relevé (`ecoute`) ou remplacé par le tampon (`detourne`)
uint32_t g_tampon = 0, g_taille = 0;

bool Tampon(uint32_t taille) {
    if (taille <= g_taille) return true;
    const uint32_t t = wk::Alloc(wk::Heap::Virtual, taille, 65536);   // shortcut: l'ancien n'est pas rendu, quelques agrandissements par partie
    if (!t) return false;
    g_tampon = t, g_taille = taille;
    return true;
}
}  // namespace

// CreateFont(this, description, f1 points, style, -, &police) : taille en pixels = points x dpi (this+8) / 72
PPC_FUNC_IMPL(__imp__sub_822D0F50);
PPC_FUNC(sub_822D0F50) {
    PPCContext c = ctx;
    const uint32_t moteur = ctx.r3.u32, sortie = ctx.r8.u32, k = wk::natif::FacteurPolice();
    __imp__sub_822D0F50(ctx, base);
    if (k < 2 || ctx.r3.s32 < 0) return;
    const uint32_t police = Ld32(sortie), dpi = Ld32(moteur + 8);
    St32(moteur + 8, std::bit_cast<uint32_t>(std::bit_cast<float>(dpi) * float(k)));
    __imp__sub_822D0F50(c, base);
    St32(moteur + 8, dpi);
    if (c.r3.s32 >= 0) {
        std::lock_guard l(g_mu);
        g_fines[police] = Ld32(sortie);
    }
    St32(sortie, police);
}
// ReleaseFont(this, police)
PPC_FUNC_IMPL(__imp__sub_822D1068);
PPC_FUNC(sub_822D1068) {
    PPCContext c = ctx;
    {
        std::lock_guard l(g_mu);
        const auto f = g_fines.find(ctx.r4.u32);
        c.r4.u64 = f == g_fines.end() ? 0 : f->second;
        if (c.r4.u32) g_fines.erase(f);
    }
    __imp__sub_822D1068(ctx, base);
    if (!c.r4.u32) return;
    __imp__sub_822D1068(c, base);
}
// DrawCharToTexture(this, police, lettre, device, texture, x, y, largeur, [r1+84] hauteur, [+92] et [+100] marges)
PPC_FUNC_IMPL(__imp__sub_822D1120);
PPC_FUNC(sub_822D1120) {
    PPCContext c = ctx;
    const uint32_t x = ctx.r8.u32, y = ctx.r9.u32, w = ctx.r10.u32, sp = ctx.r1.u32, h = Ld32(sp + 84);
    std::lock_guard verrou(g_mu);
    const auto f = g_fines.find(ctx.r4.u32);
    if (f == g_fines.end()) return __imp__sub_822D1120(ctx, base);
    t_verrou = {true};
    __imp__sub_822D1120(ctx, base);
    const Verrou jeu = std::exchange(t_verrou, {});
    const uint32_t k = wk::natif::FacteurPolice(), pas = (w * k + 31) & ~15u;
    if (ctx.r3.s32 < 0 || !jeu.bits || !w || !h || w > 1024 || h > 1024 || !Tampon(pas * h * k + 64)) return;
    c.r4.u64 = f->second;
    c.r8.u64 = c.r9.u64 = 0;
    c.r10.u64 = w * k;
    c.r1.u64 -= 256;   // cadre à nous : arguments passés par la pile
    St32(c.r1.u32 + 84, h * k);
    St32(c.r1.u32 + 92, Ld32(sp + 92) * k);
    St32(c.r1.u32 + 100, Ld32(sp + 100) * k);
    memset(wk::g_base + g_tampon, 0, pas * h * k);
    t_verrou = {false, true, pas, g_tampon};
    __imp__sub_822D1120(c, base);
    t_verrou = {};
    if (c.r3.s32 < 0) return;
    wk::natif::Lettre l{x, y, w, h, std::vector<uint8_t>(size_t(w) * h * k * k)};
    for (uint32_t r = 0; r < h * k; r++) memcpy(l.px.data() + size_t(w) * k * r, wk::g_base + g_tampon + size_t(pas) * r, size_t(w) * k);
    const uint32_t atlas = (jeu.bits - y * jeu.pas - x) & 0x1FFFF000u;
    wk::natif::NoterLettre(atlas, std::move(l));
    wk::natif::AtlasModifie(atlas);
}
// LockRect(device, texture, &{pas, bits}, &rectangle) et UnlockRect(device, texture) de XUI
PPC_FUNC_IMPL(__imp__sub_822C39D0);
PPC_FUNC(sub_822C39D0) {
    const uint32_t sortie = ctx.r5.u32;
    if (t_verrou.detourne) {
        St32(sortie, t_verrou.pas);
        St32(sortie + 4, t_verrou.bits);
        ctx.r3.u64 = 0;
        return;
    }
    __imp__sub_822C39D0(ctx, base);
    if (t_verrou.ecoute && ctx.r3.s32 >= 0) t_verrou.pas = Ld32(sortie), t_verrou.bits = Ld32(sortie + 4);
}
PPC_FUNC_IMPL(__imp__sub_822C0B40);
PPC_FUNC(sub_822C0B40) {
    if (t_verrou.detourne) ctx.r3.u64 = 0;
    else __imp__sub_822C0B40(ctx, base);
}
