// Lecture des succès XDBF : ressource de synthèse, puis ressources tronquées ou mensongères (aucune lecture hors
// bornes : chaque essai est fait dans un tampon de la taille exacte, à passer sous -fsanitize=address au besoin).
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "kernel/xdbf.h"

#define VERIF(x) do { if (!(x)) { fprintf(stderr, "ÉCHEC ligne %d : %s\n", __LINE__, #x); exit(1); } } while (0)

using Octets = std::vector<uint8_t>;
static void P16(Octets& o, uint32_t v) { o.push_back(uint8_t(v >> 8)); o.push_back(uint8_t(v)); }
static void P32(Octets& o, uint32_t v) { P16(o, v >> 16); P16(o, v); }

int main() {
    Octets xach(12, 0); P16(xach, 1);                                     // 1 succès
    P16(xach, 7); P16(xach, 1); P16(xach, 2); P16(xach, 3); P32(xach, 0); P16(xach, 20);
    xach.resize(14 + 0x24, 0);
    Octets xstr(12, 0); P16(xstr, 3);
    int n = 1;
    for (const char* s : {"Titre", "Fait", "Comment"}) {
        P16(xstr, n++); P16(xstr, uint32_t(std::string(s).size()));
        xstr.insert(xstr.end(), s, s + std::string(s).size());
    }
    Octets r; P32(r, 0x58444246); P32(r, 0x10000); P32(r, 2); P32(r, 2); P32(r, 0); P32(r, 0);
    P16(r, 1); P32(r, 0); P32(r, 0x58414348); P32(r, 0); P32(r, uint32_t(xach.size()));
    P16(r, 3); P32(r, 0); P32(r, 1); P32(r, uint32_t(xach.size())); P32(r, uint32_t(xstr.size()));
    r.insert(r.end(), xach.begin(), xach.end());
    r.insert(r.end(), xstr.begin(), xstr.end());

    const auto s = wk::xdbf::Lire(r.data(), r.size(), 4);                 // français absent : anglais
    VERIF(s.size() == 1 && s[0].id == 7 && s[0].titre == "Titre" && s[0].description == "Comment" && s[0].points == 20);
    VERIF(wk::xdbf::Chaine(r.data(), r.size(), 1, 2) == "Fait" && wk::xdbf::Chaine(r.data(), r.size(), 1, 9).empty());
    for (size_t t = 0; t < r.size(); t++) {                               // toutes les troncatures
        const Octets c(r.begin(), r.begin() + t);
        wk::xdbf::Lire(c.data(), c.size(), 1);
        wk::xdbf::Chaine(c.data(), c.size(), 1, 3);
    }
    for (size_t i = 4; i + 4 <= r.size(); i++) {                          // champs mensongers
        Octets c = r;
        c[i] = c[i + 1] = c[i + 2] = c[i + 3] = 0xFF;
        wk::xdbf::Lire(c.data(), c.size(), 1);
        wk::xdbf::Chaine(c.data(), c.size(), 1, 3);
    }
    puts("unit_xdbf : OK");
}
