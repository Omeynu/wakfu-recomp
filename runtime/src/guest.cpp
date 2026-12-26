#include "guest.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <mutex>

namespace wk {

uint8_t* g_base = nullptr;

std::string ReadAnsi(uint32_t a, size_t max) {
    std::string s;
    if (!a) return s;
    for (size_t i = 0; i < max; i++) {
        char c = char(Ld8(a + i));
        if (!c) break;
        s.push_back(c);
    }
    return s;
}

std::string ReadWide(uint32_t a, size_t max) {
    std::string s;
    if (!a) return s;
    for (size_t i = 0; i < max; i++) {
        uint16_t c = Ld16(a + 2 * i);
        if (!c) break;
        s.push_back(c < 0x80 ? char(c) : '?');
    }
    return s;
}

namespace {
// Zones invitées : à l'écart de l'image (0x82000000-0x826C0000) et de la table des fonctions
// hôte (0x826C0000-0x83110000) que PPC_LOOKUP_FUNC place juste après l'image. Piles sous les registres XMA
// (0x7FEA0000, kernel/xma.h).
struct Tas {
    const char* nom;
    uint32_t debut, fin, suivant = debut;    // [suivant, fin) : jamais servi
    std::mutex m = {};
    std::map<uint32_t, uint32_t> pris = {}, libres = {};   // adresse -> taille ; libres : morceaux voisins réunis
    uint32_t signale = 0;                    // journal : une ligne par tranche de 64 Mo entamée
};
Tas g_tas[4] = {{"noyau", 0x70000000u, 0x7F000000u}, {"virtuel", 0x40000000u, 0x70000000u},
                {"physique", 0xA0000000u, 0xC0000000u}, {"piles", 0x7F000000u, 0x7FEA0000u}};
}  // namespace

void (*g_recuperer)() = nullptr;

static uint32_t Prendre(Heap h, uint32_t size, uint32_t align) {
    Tas& t = g_tas[int(h)];
    if (align < 16) align = 16;
    const uint64_t n = std::max<uint64_t>((uint64_t(size) + 15) & ~uint64_t(15), 16);
    auto aligner = [&](uint64_t a) { return (a + align - 1) & ~uint64_t(align - 1); };
    uint64_t a = 0;
    {
        std::lock_guard<std::mutex> l(t.m);
        for (auto it = t.libres.begin(); it != t.libres.end(); ++it) {   // premier morceau rendu assez grand
            const uint64_t deb = it->first, fin = deb + it->second, x = aligner(deb);
            if (x + n > fin) continue;
            t.libres.erase(it);
            if (x > deb) t.libres[uint32_t(deb)] = uint32_t(x - deb);
            if (x + n < fin) t.libres[uint32_t(x + n)] = uint32_t(fin - x - n);
            a = x;
            break;
        }
        if (!a) {
            const uint64_t x = aligner(t.suivant);
            if (x + n > t.fin) return 0;
            a = x;
            t.suivant = uint32_t(x + n);
            if (const uint32_t mo = (t.suivant - t.debut) >> 26; mo > t.signale) {
                t.signale = mo;
                fprintf(stderr, "[memoire] tas %s : %u Mo atteints sur %u\n", t.nom, mo * 64, (t.fin - t.debut) >> 20);
            }
        }
        t.pris[uint32_t(a)] = uint32_t(n);
    }
    memset(g_base + a, 0, n);
    return uint32_t(a);
}

uint32_t Alloc(Heap h, uint32_t size, uint32_t align) {
    uint32_t a = Prendre(h, size, align);
    if (!a && g_recuperer) g_recuperer(), a = Prendre(h, size, align);
    if (!a) fprintf(stderr, "[memoire] tas %s épuisé : %u octets demandés\n", g_tas[int(h)].nom, size);
    return a;
}

uint32_t TailleBloc(Heap h, uint32_t a) {
    Tas& t = g_tas[int(h)];
    std::lock_guard<std::mutex> l(t.m);
    const auto p = t.pris.find(a);
    return p == t.pris.end() ? 0 : p->second;
}

uint32_t Free(Heap h, uint32_t a) {
    Tas& t = g_tas[int(h)];
    std::lock_guard<std::mutex> l(t.m);
    const auto p = t.pris.find(a);
    if (p == t.pris.end()) return 0;
    const uint32_t n = p->second;
    t.pris.erase(p);
    auto it = t.libres.emplace(a, n).first;
    if (const auto s = std::next(it); s != t.libres.end() && it->first + it->second == s->first) { it->second += s->second; t.libres.erase(s); }
    if (it != t.libres.begin())
        if (const auto v = std::prev(it); v->first + v->second == it->first) { v->second += it->second; t.libres.erase(it); }
    return n;
}

}  // namespace wk
