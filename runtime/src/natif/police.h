// Lettres nettes au-delà de 720p. Le jeu (XUI) dessine chaque lettre de sa police TrueType une fois dans un atlas A8, à la
// taille du 720p ; en définition interne plus fine, la carte graphique les agrandissait. Chaque lettre est ici redessinée par
// le même code du jeu, k fois plus grande (police_xui.cpp), dans un atlas parallèle k fois plus fin servi à la place de
// l'original (textures.cpp). Mise en page, métriques et mémoire vue par le jeu inchangées.
#pragma once
#include <cstdint>
#include <vector>

namespace wk::natif {
struct Lettre { uint32_t x, y, w, h; std::vector<uint8_t> px; };   // case dans l'atlas du jeu ; w*k x h*k octets
uint32_t FacteurPolice();                              // k : définition interne arrondie au-dessus (1 : rien à faire)
void NoterLettre(uint32_t base, Lettre l);             // fil du jeu ; remplace les lettres que la case recouvre
void OublierLettres(uint32_t base);                    // atlas détruit
bool AtlasAgrandi(uint32_t base);                      // des lettres y sont notées
// Atlas fin (w*k x h*k) : l'original `un` (w x h) agrandi, lettres notées par-dessus.
void ComposerAtlas(uint32_t base, uint32_t w, uint32_t h, uint32_t k, const uint8_t* un, uint8_t* dst);
}  // namespace wk::natif
