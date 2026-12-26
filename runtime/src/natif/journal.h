// Images intermédiaires (option [video] cadence > 60) : le jeu avance toujours à 60 Hz (gravité, animations, scripts et
// menus comptent des images), le fil natif redessine chaque image avec des matrices interpolées entre l'image
// précédente et la courante. Les commandes Vulkan de l'image sont notées ici puis réémises : pas de second passage du jeu.
// Fil natif seul. Les fonctions vkCmd* ci-dessous cachent celles de wk::vk dans wk::natif : même appel, noté en plus.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <numeric>
#include <type_traits>
#include <unordered_map>
#include <vector>
#include "gpu/vk.h"

namespace wk::natif {
struct Instantane;

namespace journal {
using Constantes = std::shared_ptr<const std::array<float, 1024>>;   // VS c0-c255
inline bool actif = false;     // cadence > 60
inline bool valide = false;    // image entière notée dans un seul lot (anneaux et descripteurs encore valables)
inline std::vector<uint64_t> mots;   // commandes à la suite : taille en mots, fonction, captures
inline std::vector<std::pair<size_t, size_t>> sauts;   // passages des mots non réémis : personnages redessinés à part
inline std::unordered_map<VkDeviceAddress, VkDeviceAddress> remplace;   // réémission : constantes VS interpolées

template <class F> void Noter(const F& f) {
    if (!valide) return;
    static_assert(std::is_trivially_copyable_v<F> && alignof(F) <= 8);
    const size_t at = mots.size(), n = 2 + (sizeof(F) + 7) / 8;
    mots.resize(at + n);
    mots[at] = n;
    void (*executer)(const void*, VkCommandBuffer) = [](const void* p, VkCommandBuffer cmd) { (*static_cast<const F*>(p))(cmd); };
    memcpy(&mots[at + 1], &executer, sizeof executer);
    memcpy(static_cast<void*>(&mots[at + 2]), &f, sizeof f);
}
void Debut();                          // nouvelle image : journal vidé, l'image notée devient la précédente
void Invalider();                      // image coupée en plusieurs lots : pas d'image intermédiaire
void Dessin(const Instantane& d, bool matrices, VkDeviceAddress constantes);   // draw émis dans la cible principale
// Constantes de chaque draw à la fraction `a` (0 à 1) entre l'image précédente et la courante ; `ecrire` rend l'adresse
// GPU d'un bloc de 4096 octets. Rend le nombre de blocs interpolés, -1 s'il en faut plus que `place` : rien n'est écrit
// (une image à moitié interpolée mélangerait deux instants : objets qui sautent, 26/12).
int Interpoler(float a, uint32_t place, VkDeviceAddress (*ecrire)(const void*));
void Rejouer(VkCommandBuffer cmd);   // l'image, sauf `sauts`
void Rejouer(VkCommandBuffer cmd, const std::vector<uint64_t>& m, const std::vector<std::pair<size_t, size_t>>& sautes = {});
// Différence entre deux draws : déplacement à l'écran (`distance`, repère -1..1, infini si non mesurable) plus changement
// relatif de forme (échelle, rotation : départage deux particules au même endroit).
float Ecart(const float* avant, const float* apres, bool avecMonde, float* distance);

// Personnages : modèles en pièces rigides (une matrice chacune), dessinés dans leur texture toutes les 2 images du jeu.
// Fraction de la pose à afficher, `depuis` images après son dessin, à la fraction `a` de l'image, pour des poses espacées de
// `periode` images : la nouvelle pose est atteinte à la fin de la période (retard d'une image du jeu quand elle vaut 2).
inline float FractionPose(uint32_t depuis, double a, uint32_t periode) {
    return float(std::min(1.0, (double(depuis) + a) / double(std::max(periode, 1u))));
}
struct Piece {
    uint64_t cle;   // forme (tampon de sommets, nombre)
    Constantes matrices;
};
// Matrices de départ de chaque pièce de `apres`, retrouvée dans `avant` par sa forme et son rang, sinon par sa place (main,
// bouche échangée). Pièce apparue ou retournée : la sienne, sans mouvement. Faux : trop de pièces dans ce cas, autre animation.
bool RaccorderPose(const std::vector<Piece>& avant, const std::vector<Piece>& apres, std::vector<Constantes>* depart);
std::array<float, 1024> Melanger(const Constantes& avant, const Constantes& apres, float a);   // matrices à la fraction `a`
}  // namespace journal

#define WK_NOTER1(nom)                                                                                      \
    template <class... A> void nom(VkCommandBuffer cmd, A... a) {                                           \
        vk::nom(cmd, a...);                                                                                 \
        journal::Noter([=](VkCommandBuffer c) { vk::nom(c, a...); });                                       \
    }
WK_NOTER1(vkCmdEndRendering) WK_NOTER1(vkCmdBindPipeline) WK_NOTER1(vkCmdBindIndexBuffer) WK_NOTER1(vkCmdDraw)
WK_NOTER1(vkCmdDrawIndexed) WK_NOTER1(vkCmdSetStencilReference) WK_NOTER1(vkCmdSetStencilCompareMask)
WK_NOTER1(vkCmdSetStencilWriteMask)
#undef WK_NOTER1

inline void vkCmdBeginRendering(VkCommandBuffer cmd, const VkRenderingInfo* ri) {
    vk::vkCmdBeginRendering(cmd, ri);
    struct { VkRenderingInfo ri; VkRenderingAttachmentInfo c[4], d, s; } x{*ri, {}, {}, {}};
    for (uint32_t i = 0; i < ri->colorAttachmentCount && i < 4; i++) x.c[i] = ri->pColorAttachments[i];
    if (ri->pDepthAttachment) x.d = *ri->pDepthAttachment;
    if (ri->pStencilAttachment) x.s = *ri->pStencilAttachment;
    journal::Noter([x](VkCommandBuffer c) {
        VkRenderingInfo r = x.ri;
        r.pColorAttachments = x.c;
        if (r.pDepthAttachment) r.pDepthAttachment = &x.d;
        if (r.pStencilAttachment) r.pStencilAttachment = &x.s;
        vk::vkCmdBeginRendering(c, &r);
    });
}
inline void vkCmdClearAttachments(VkCommandBuffer cmd, uint32_t nb, const VkClearAttachment* at, uint32_t nr, const VkClearRect* r) {
    vk::vkCmdClearAttachments(cmd, nb, at, nr, r);   // nb <= 5, nr = 1 (FaireEffacer)
    struct { uint32_t nb; VkClearAttachment at[5]; VkClearRect r; } x{nb, {}, *r};
    memcpy(x.at, at, nb * sizeof *at);
    journal::Noter([x](VkCommandBuffer c) { vk::vkCmdClearAttachments(c, x.nb, x.at, 1, &x.r); });
}
inline void vkCmdSetViewport(VkCommandBuffer cmd, uint32_t, uint32_t, const VkViewport* v) {
    vk::vkCmdSetViewport(cmd, 0, 1, v);
    journal::Noter([x = *v](VkCommandBuffer c) { vk::vkCmdSetViewport(c, 0, 1, &x); });
}
inline void vkCmdSetScissor(VkCommandBuffer cmd, uint32_t, uint32_t, const VkRect2D* r) {
    vk::vkCmdSetScissor(cmd, 0, 1, r);
    journal::Noter([x = *r](VkCommandBuffer c) { vk::vkCmdSetScissor(c, 0, 1, &x); });
}
inline void vkCmdSetBlendConstants(VkCommandBuffer cmd, const float* m) {
    vk::vkCmdSetBlendConstants(cmd, m);
    std::array<float, 4> x;
    memcpy(x.data(), m, 16);
    journal::Noter([x](VkCommandBuffer c) { vk::vkCmdSetBlendConstants(c, x.data()); });
}
inline void vkCmdBindVertexBuffers(VkCommandBuffer cmd, uint32_t b, uint32_t, const VkBuffer* buf, const VkDeviceSize* off) {
    vk::vkCmdBindVertexBuffers(cmd, b, 1, buf, off);
    journal::Noter([b, x = *buf, o = *off](VkCommandBuffer c) { vk::vkCmdBindVertexBuffers(c, b, 1, &x, &o); });
}
inline void vkCmdBindDescriptorSets(VkCommandBuffer cmd, VkPipelineBindPoint p, VkPipelineLayout l, uint32_t premier, uint32_t,
                                    const VkDescriptorSet* s, uint32_t, const uint32_t*) {
    vk::vkCmdBindDescriptorSets(cmd, p, l, premier, 1, s, 0, nullptr);
    journal::Noter([p, l, premier, x = *s](VkCommandBuffer c) { vk::vkCmdBindDescriptorSets(c, p, l, premier, 1, &x, 0, nullptr); });
}
// Adresses VS, PS, partagée (raccord.cpp, Lier) : celle des constantes VS remplacée à la réémission
inline void vkCmdPushConstants(VkCommandBuffer cmd, VkPipelineLayout l, VkShaderStageFlags e, uint32_t, uint32_t, const void* p) {
    vk::vkCmdPushConstants(cmd, l, e, 0, 24, p);
    std::array<VkDeviceAddress, 3> x;
    memcpy(x.data(), p, 24);
    journal::Noter([l, e, x](VkCommandBuffer c) {
        auto y = x;
        if (auto i = journal::remplace.find(y[0]); i != journal::remplace.end()) y[0] = i->second;
        vk::vkCmdPushConstants(c, l, e, 0, 24, y.data());
    });
}
#define WK_NOTER_COPIE(nom, Region)                                                                         \
    inline void nom(VkCommandBuffer cmd, VkImage s, VkImageLayout ls, VkImage d, VkImageLayout ld, uint32_t, const Region* r) { \
        vk::nom(cmd, s, ls, d, ld, 1, r);                                                                   \
        journal::Noter([=, x = *r](VkCommandBuffer c) { vk::nom(c, s, ls, d, ld, 1, &x); });                \
    }
WK_NOTER_COPIE(vkCmdCopyImage, VkImageCopy)
WK_NOTER_COPIE(vkCmdResolveImage, VkImageResolve)
#undef WK_NOTER_COPIE
inline void vkCmdBlitImage(VkCommandBuffer cmd, VkImage s, VkImageLayout ls, VkImage d, VkImageLayout ld, uint32_t,
                           const VkImageBlit* r, VkFilter f) {
    vk::vkCmdBlitImage(cmd, s, ls, d, ld, 1, r, f);
    journal::Noter([=, x = *r](VkCommandBuffer c) { vk::vkCmdBlitImage(c, s, ls, d, ld, 1, &x, f); });
}
inline void vkCmdPipelineBarrier(VkCommandBuffer cmd, VkPipelineStageFlags s, VkPipelineStageFlags d, VkDependencyFlags f, uint32_t,
                                 const VkMemoryBarrier* b, uint32_t, const VkBufferMemoryBarrier*, uint32_t, const VkImageMemoryBarrier*) {
    vk::vkCmdPipelineBarrier(cmd, s, d, f, 1, b, 0, nullptr, 0, nullptr);   // barrière globale (Barriere)
    journal::Noter([s, d, f, x = *b](VkCommandBuffer c) { vk::vkCmdPipelineBarrier(c, s, d, f, 1, &x, 0, nullptr, 0, nullptr); });
}
inline void Transition(VkCommandBuffer cmd, VkImage i, VkImageLayout de, VkImageLayout vers, VkImageAspectFlags a) {
    vk::Context::Transition(cmd, i, de, vers, a);
    journal::Noter([=](VkCommandBuffer c) { vk::Context::Transition(c, i, de, vers, a); });
}

// Images affichées pendant l'image `k` du jeu (à partir de 1) à `cadence` par seconde ; `j` : prochaine image affichée (1 au
// départ). part : fraction entre l'image k-1 et k ; retard : secondes après le swap de l'image k. L'écart entre deux
// images affichées est toujours 1/cadence, aussi quand 60 ne divise pas la cadence (75, 144, 165 Hz).
struct Affichee { double part, retard; };
inline std::vector<Affichee> Calendrier(uint64_t k, uint64_t cadence, uint64_t* j) {
    const double premiere = double(std::gcd(uint64_t(60), cadence)) / double(cadence);   // plus petite fraction possible
    std::vector<Affichee> v;
    for (; *j * 60 <= k * cadence; ++*j) {
        const double part = double(*j * 60 - (k - 1) * cadence) / double(cadence);
        v.push_back({part, (part - premiere) / 60});
    }
    return v;
}

// Le jeu ralentit sous 60 images par seconde : images intermédiaires suspendues quand il ne les tient plus (GPU ou
// processeur trop lent), puis réessayées après 5 s, 10 s... 80 s au plus. `ms` : durée de la dernière image du jeu.
struct Gardien {
    double moyenne = 16.7, repos = 0, attente = 5000, bonnes = 0;
    bool Permis(double ms) {
        ms = ms < 34 ? ms : 34;   // un à-coup isolé (fichier, capture) ne suffit pas
        moyenne += (ms - moyenne) / 30;   // environ une demi-seconde
        if (repos > 0) {
            if (ms < 18.5) repos -= ms;   // compté quand le jeu tient ses 60 (un chargement long ne coûte qu'une suspension)
            if (repos <= 0) moyenne = 16.7, bonnes = 0;
            return repos <= 0;
        }
        if (moyenne > 18.5) {
            repos = attente;
            attente = attente < 80000 ? attente * 2 : 80000;
            return false;
        }
        if ((bonnes += ms) > 30000) attente = 5000;   // 30 s tenues : ralentissement passager oublié
        return true;
    }
};

// Cadence illimitée : images affichées par image du jeu (1 à `max`), selon ce que le PC sait dessiner. Toutes les 20 images du
// jeu, le nombre monte d'un cran s'il reste du temps, descend s'il en manque ; un cran trop haut n'est retenté
// qu'après 10 s, puis 20, 40, 80 s s'il est encore refusé (sinon le nombre oscille à vue d'œil).
// Rien d'autre n'est retenu : un coût mal mesuré pendant un à-coup laissait la cadence à 60 pour toute la partie (26/12).
// Le jeu garde la priorité : s'il ne tient plus ses 60 images par seconde, le nombre est divisé par deux.
struct Debit {
    static constexpr double kBudget = 12.5;   // ms de travail par image du jeu, un quart gardé en réserve
    static constexpr int kPassees = 3, kMesures = 20;   // images du nombre précédent encore en vol, puis images mesurées
    std::array<double, kMesures> mesures{};
    double moyenne = 16.7, interdit = 0, attente = 0;
    int vues = -kPassees, nombre = 1, plafond = 0, refuse = 0;   // plafond : nombre refusé jusqu'à la fin d'`interdit`
    // `ms` : durée de l'image du jeu finie ; `travailMs` : tout son travail (le plus lent du GPU et du fil de rendu) ;
    // `sature` : l'affichage n'a pas suivi (écran synchronisé).
    int Suivant(double ms, double travailMs, bool sature, int max) {
        const bool accroc = ms >= 34;   // capture, chargement : pas une mesure
        ms = std::min(ms, 34.0);
        moyenne += (ms - moyenne) / 30;
        if (interdit > 0 && (interdit -= ms) <= 0) plafond = 0;
        const auto passer = [&](int n) { nombre = std::clamp(n, 1, std::max(max, 1)), vues = -kPassees; };
        const auto refuser = [&] {
            if (nombre < 2) return;
            attente = nombre == refuse ? std::min(attente * 2, 80000.0) : 10000;
            plafond = refuse = nombre, interdit = attente;
        };
        if (moyenne > 18.5 || sature) {
            refuser();
            moyenne = 16.7;
            passer(sature ? nombre - 1 : nombre / 2);
        } else if (nombre > max) {
            passer(max);
        } else if (!accroc && ++vues > 0) {
            mesures[vues - 1] = travailMs;
            if (vues < kMesures) return nombre;
            std::sort(mesures.begin(), mesures.end());
            const double travail = std::accumulate(mesures.begin(), mesures.end() - 4, 0.0) / (kMesures - 4);   // sans les 4 pires
            const double plus = nombre == 1 ? travail * 0.35 : travail / (nombre + 1);   // coût supposé d'une image de plus
            if (travail > kBudget + 1 && nombre > 1) refuser(), passer(nombre - 1);
            else if (travail + plus < kBudget && nombre < max && (!plafond || nombre + 1 < plafond)) passer(nombre + 1);
            else vues = 0;
        }
        return nombre;
    }
};

// Position de l'origine d'un objet à l'écran (repère -1..1). Avec matW, le jeu calcule matVP * matW * v : un registre
// par colonne, translation de l'objet dans c19 (relevé en jeu et source des shaders). Avec matWVP seule (BasicEffect...),
// il calcule v * matWVP : translation dans .w de chaque registre. Faux si l'origine est derrière la caméra.
inline bool OrigineEcran(const float* c, bool avecMonde, float* xy) {
    float v[4];
    for (int i = 0; i < 4; i++)
        v[i] = avecMonde ? c[i] * c[76] + c[4 + i] * c[77] + c[8 + i] * c[78] + c[12 + i] * c[79] : c[4 * i + 3];
    if (!(v[3] > 1e-4f)) return false;
    xy[0] = v[0] / v[3], xy[1] = v[1] / v[3];
    return true;
}
}  // namespace wk::natif
