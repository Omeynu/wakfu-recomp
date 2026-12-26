// Tas invités (guest.cpp) : blocs rendus réutilisés, voisins réunis, alignement, contenu à zéro, récupération.
#include <cstdio>
#include <cstdlib>
#include <map>
#include "guest.h"
#include "platform.h"
#undef NDEBUG
#include <cassert>
using namespace wk;
static uint32_t g_attente = 0;
int main() {
    g_base = static_cast<uint8_t*>(platform::ReserveGuestMemory(0x100000000ull));
    assert(g_base);
    const uint32_t a = Alloc(Heap::Stack, 65536, 65536), b = Alloc(Heap::Stack, 65536, 65536), c = Alloc(Heap::Stack, 65536, 65536);
    assert(a && b == a + 65536 && c == b + 65536 && TailleBloc(Heap::Stack, b) == 65536);
    memset(Host(a), 0xAA, 131072);
    assert(Free(Heap::Stack, a) == 65536 && Free(Heap::Stack, b) == 65536);
    assert(Free(Heap::Stack, b) == 0 && Free(Heap::Stack, b + 16) == 0);   // deux fois, milieu d'un bloc
    const uint32_t d = Alloc(Heap::Stack, 131072, 65536);                   // les deux morceaux réunis
    assert(d == a && Ld32(d) == 0 && Ld32(d + 131068) == 0);
    Free(Heap::Stack, d);
    const uint32_t e = Alloc(Heap::Stack, 100, 16), f = Alloc(Heap::Stack, 65536, 65536);
    assert(e == a && f == b);                                                // reste du morceau, aligné
    // 1000 fils créés puis finis : la zone des piles (15 Mo) ne s'épuise pas
    for (int i = 0; i < 1000; i++) { const uint32_t p = Alloc(Heap::Stack, 262144, 65536); assert(p); Free(Heap::Stack, p); }
    // tas plein : les blocs en attente sont rendus avant d'échouer
    g_attente = Alloc(Heap::Physical, 300u << 20, 4096);
    assert(g_attente && !Alloc(Heap::Physical, 300u << 20, 4096));
    g_recuperer = [] { if (g_attente) Free(Heap::Physical, g_attente), g_attente = 0; };
    assert(Alloc(Heap::Physical, 300u << 20, 4096));
    // au hasard : jamais deux blocs qui se chevauchent
    std::map<uint32_t, uint32_t> pris;
    srand(1);
    for (int i = 0; i < 20000; i++) {
        if (pris.size() > 200 || (rand() & 1 && !pris.empty())) {
            auto it = std::next(pris.begin(), rand() % pris.size());
            assert(Free(Heap::Virtual, it->first) >= it->second);
            pris.erase(it);
        } else {
            const uint32_t n = 1 + rand() % 50000, al = 16u << (rand() % 13), p = Alloc(Heap::Virtual, n, al);
            assert(p && p % al == 0);
            auto s = pris.lower_bound(p);
            assert(s == pris.end() || s->first >= p + n);
            assert(s == pris.begin() || std::prev(s)->first + std::prev(s)->second <= p);
            pris[p] = n;
        }
    }
    puts("mémoire invitée : OK");
}
