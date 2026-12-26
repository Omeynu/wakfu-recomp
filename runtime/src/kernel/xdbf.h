// Succès de la ressource XDBF d'un titre Xbox 360 (XEX) : table « XACH » et chaînes « XSTR ».
// La ressource est une entrée non sûre : toutes les lectures sont bornées à [res, res + taille).
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace wk::xdbf {

struct Succes { uint16_t id; std::string titre, description; uint32_t points; };

inline uint16_t Be16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }
inline uint32_t Be32(const uint8_t* p) { return uint32_t(Be16(p)) << 16 | Be16(p + 2); }

// Bloc (section, clé) d'une ressource XDBF, au moins 14 octets (son en-tête) ; nullptr sinon.
inline const uint8_t* Bloc(const uint8_t* res, size_t taille, uint16_t section, uint64_t cle, size_t* t) {
    if (taille < 24 || Be32(res) != 0x58444246) return nullptr;   // « XDBF »
    const uint64_t nEnt = Be32(res + 8), nUtil = Be32(res + 12), nLibre = Be32(res + 16);
    if (nEnt > 4096 || nLibre > 4096) return nullptr;
    const uint64_t base = 24 + nEnt * 18 + nLibre * 8;
    if (base > taille) return nullptr;
    for (uint64_t k = 0; k < nUtil && k < nEnt; k++) {
        const uint8_t* e = res + 24 + k * 18;
        if (Be16(e) != section || (uint64_t(Be32(e + 2)) << 32 | Be32(e + 6)) != cle) continue;
        const uint64_t p = base + Be32(e + 10), n = Be32(e + 14);
        if (p > taille || n < 14 || n > taille - p) return nullptr;
        *t = size_t(n);
        return res + p;
    }
    return nullptr;
}

// Chaîne n° etiquette dans la langue demandée (numéro XLanguage), sinon en anglais (1) ; vide si absente.
inline std::string Chaine(const uint8_t* res, size_t taille, int langue, uint16_t etiquette) {
    for (int l : {langue, 1}) {   // « XSTR » : 14 octets d'en-tête, puis {id, longueur, UTF-8}
        size_t t = 0;
        const uint8_t* p = Bloc(res, taille, 3, uint64_t(l), &t);
        if (!p) continue;
        for (size_t k = 0, nb = Be16(p + 12), o = 14; k < nb && o + 4 <= t; k++) {
            const size_t lg = Be16(p + o + 2);
            if (o + 4 + lg > t) break;
            if (Be16(p + o) == etiquette) return std::string(reinterpret_cast<const char*>(p + o + 4), lg);
            o += 4 + lg;
        }
    }
    return "";
}

// Succès de la table « XACH ».
inline std::vector<Succes> Lire(const uint8_t* res, size_t taille, int langue) {
    std::vector<Succes> succes;
    size_t tx = 0;
    const uint8_t* x = Bloc(res, taille, 1, 0x58414348, &tx);   // « XACH » : 14 octets d'en-tête, entrées de 0x24 octets
    if (!x) return succes;
    auto chaine = [&](uint16_t etiquette) { return Chaine(res, taille, langue, etiquette); };
    // Entrée : id, titre, description, « comment l'obtenir » (u16), image (u32), points (u16), …
    for (size_t k = 0, nb = Be16(x + 12); k < nb && k < 256 && 14 + (k + 1) * 0x24 <= tx; k++) {
        const uint8_t* e = x + 14 + k * 0x24;
        std::string d = chaine(Be16(e + 6));
        if (d.empty()) d = chaine(Be16(e + 4));
        succes.push_back({Be16(e), chaine(Be16(e + 2)), d, Be16(e + 12)});
    }
    return succes;
}

}  // namespace wk::xdbf
