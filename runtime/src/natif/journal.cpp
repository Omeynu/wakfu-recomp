// Images intermédiaires : appariement des draws d'une image à l'autre et interpolation des matrices (journal.h).
#include "natif/journal.h"
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include "natif/interfaces.h"

namespace wk::natif::journal {
namespace {
struct Vu { Constantes c; VkDeviceAddress adr; bool monde, pris; };   // pris : déjà apparié avec l'image courante
struct Paire { VkDeviceAddress adr; Constantes avant, apres; };
struct Camera { Constantes avant, apres; };
std::unordered_map<uint64_t, std::vector<Vu>> g_avant, g_apres;   // par nature de draw, dans l'ordre de l'image
std::vector<Paire> g_paires;
bool g_apparie = false;
constexpr size_t kListe = 256;   // candidats examinés par draw au plus

bool MemeCamera(const Constantes& a, const Constantes& b) { return !memcmp(a->data(), b->data(), 64); }
bool MemeMonde(const Constantes& a, const Constantes& b) { return !memcmp(a->data() + 64, b->data() + 64, 64); }

// Paires (avant, après) de l'image. Le décor d'abord (même matrice d'objet : seule la caméra bouge), puis les objets
// mobiles parmi ce qui reste : un élément qui entre à l'écran ne prend pas le passé de son voisin identique.
void Apparier() {
    g_apparie = true;
    std::vector<Camera> cameras;
    std::unordered_set<VkDeviceAddress> deja;   // draws aux mêmes constantes : même matrice, une seule paire
    std::vector<std::pair<Vu*, std::vector<Vu>*>> reste;
    const auto cameraDe = [&](const Constantes& c) -> const Camera* {
        for (const Camera& k : cameras) if (MemeCamera(k.apres, c)) return &k;
        return nullptr;
    };
    const auto noter = [&](const Vu& v, Constantes avant) {
        if (deja.insert(v.adr).second) g_paires.push_back({v.adr, std::move(avant), v.c});
    };
    for (auto& [cle, ici] : g_apres) {
        auto it = g_avant.find(cle);
        std::vector<Vu>* l = it == g_avant.end() ? nullptr : &it->second;
        for (size_t rang = 0; rang < ici.size(); rang++) {
            Vu &d = ici[rang], *v = nullptr;
            if (l && d.monde) {
                if (rang < l->size() && !(*l)[rang].pris && MemeMonde((*l)[rang].c, d.c)) v = &(*l)[rang];
                for (size_t i = 0; !v && i < l->size() && i < kListe; i++)
                    if (!(*l)[i].pris && MemeMonde((*l)[i].c, d.c)) v = &(*l)[i];
            }
            if (!v) { reste.push_back({&d, l}); continue; }
            v->pris = true;
            float p[2], q[2];   // changement de plan : le décor saute d'un huitième de l'écran ou plus
            if (!OrigineEcran(v->c->data(), true, p) || !OrigineEcran(d.c->data(), true, q) ||
                std::max(std::fabs(p[0] - q[0]), std::fabs(p[1] - q[1])) > 0.25f)
                continue;
            if (!cameraDe(d.c)) cameras.push_back({v->c, d.c});
            noter(d, v->c);
        }
    }
    for (auto& [d, l] : reste) {
        Vu* v = nullptr;
        float meilleur = 0.35f;
        for (size_t i = 0; l && i < l->size() && i < kListe; i++) {
            Vu& x = (*l)[i];
            if (x.pris) continue;
            float distance;
            const float e = Ecart(x.c->data(), d->c->data(), d->monde, &distance);
            if (distance < 0.06f && e < meilleur) meilleur = e, v = &x;   // ≈ 40 pixels sur 1280 en 1/60 s au plus
        }
        if (v) {
            v->pris = true;
            noter(*d, v->c);
        } else if (const Camera* k = d->monde ? cameraDe(d->c) : nullptr) {
            // objet nouveau : placé comme maintenant, mais vu par la caméra de l'instant interpolé, sinon il saute
            // par rapport au décor
            auto a = std::make_shared<std::array<float, 1024>>(*d->c);
            memcpy(a->data(), k->avant->data(), 64);
            noter(*d, std::move(a));
        }
    }
    std::erase_if(g_paires, [](const Paire& p) { return MemeCamera(p.avant, p.apres) && MemeMonde(p.avant, p.apres); });
}
}  // namespace

float Ecart(const float* a, const float* b, bool monde, float* distance) {
    float p[2], q[2];
    float c[80];   // objet d'avant vu par la caméra de maintenant : le mouvement de la caméra ne compte pas
    memcpy(c, a, sizeof c);
    if (monde) memcpy(c, b, 64);
    *distance = INFINITY;
    if (!OrigineEcran(c, monde, p) || !OrigineEcran(b, monde, q)) return INFINITY;
    *distance = std::max(std::fabs(p[0] - q[0]), std::fabs(p[1] - q[1]));
    float d = 0, t = 0;
    for (int i = monde ? 64 : 0, k = 0; k < 12; k++)
        if (k % 4 != 3) d += std::fabs(a[i + k] - b[i + k]), t += std::fabs(a[i + k]) + std::fabs(b[i + k]);
    return *distance + (t > 0 ? d / t : 0);
}

void Debut() {
    mots.clear();
    sauts.clear();
    remplace.clear();
    g_avant.swap(g_apres);
    for (auto& [cle, l] : g_avant) for (Vu& v : l) v.pris = false;
    g_apres.clear();
    g_paires.clear();
    g_apparie = false;
    valide = actif;
}
void Invalider() { valide = false; }

void Dessin(const Instantane& d, bool monde, VkDeviceAddress adr) {
    if (!actif) return;
    uint64_t cle = 1469598103934665603ull;
    for (uint64_t v : {uint64_t(d.vs), uint64_t(d.ps), uint64_t(d.textures[0]), uint64_t(d.nombre), uint64_t(d.type)})
        cle = (cle ^ v) * 1099511628211ull;
    g_apres[cle].push_back({d.constantes[0], adr, monde, false});
}

static void Lineaire(const float* x, const float* y, float a, float* c) {
    for (int base : {0, 64})   // c0-c3 (matVP ou matWVP), c16-c19 (matW)
        for (int i = base; i < base + 16; i++) c[i] = x[i] + (y[i] - x[i]) * a;
}
std::array<float, 1024> Melanger(const Constantes& avant, const Constantes& apres, float a) {
    std::array<float, 1024> c = *apres;
    Lineaire(avant->data(), apres->data(), a, c.data());
    return c;
}
// Pièce tournée de plus de 60° environ, ou retournée : la moyenne de ses matrices l'aplatirait.
static bool Saute(const float* x, const float* y) {
    float xy = 0, xx = 0, yy = 0;
    for (int k = 0; k < 12; k++) if (k % 4 != 3) xy += x[k] * y[k], xx += x[k] * x[k], yy += y[k] * y[k];
    return xy < 0.5f * std::sqrt(xx * yy);
}
bool RaccorderPose(const std::vector<Piece>& avant, const std::vector<Piece>& apres, std::vector<Constantes>* depart) {
    depart->assign(apres.size(), nullptr);
    std::unordered_map<uint64_t, std::vector<size_t>> formes;
    for (size_t i = avant.size(); i-- > 0;) formes[avant[i].cle].push_back(i);   // la première en fin de liste
    std::vector<bool> prise(avant.size());
    for (size_t i = 0; i < apres.size(); i++)
        if (auto f = formes.find(apres[i].cle); f != formes.end() && !f->second.empty()) {
            const size_t a = f->second.back();
            f->second.pop_back();
            prise[a] = true;
            (*depart)[i] = avant[a].matrices;
        }
    size_t sauts = 0;
    for (size_t i = 0; i < apres.size(); i++) {
        Constantes& d = (*depart)[i];
        if (!d && avant.size() == apres.size() && !prise[i]) d = avant[i].matrices;
        if (!d || Saute(d->data(), apres[i].matrices->data())) d = apres[i].matrices, sauts++;
    }
    return !avant.empty() && !apres.empty() && sauts * 5 <= apres.size();   // un cinquième des pièces au plus
}

int Interpoler(float a, uint32_t place, VkDeviceAddress (*ecrire)(const void*)) {
    remplace.clear();
    if (!g_apparie) Apparier();
    if (g_paires.size() > place) return -1;
    for (const Paire& p : g_paires) {
        remplace[p.adr] = ecrire(Melanger(p.avant, p.apres, a).data());
    }
    return int(remplace.size());
}

void Rejouer(VkCommandBuffer cmd) { Rejouer(cmd, mots, sauts); }
void Rejouer(VkCommandBuffer cmd, const std::vector<uint64_t>& m, const std::vector<std::pair<size_t, size_t>>& sautes) {
    size_t s = 0;
    for (size_t i = 0; i < m.size(); i += m[i]) {
        while (s < sautes.size() && i == sautes[s].first) i = sautes[s++].second;
        if (i >= m.size()) break;
        void (*executer)(const void*, VkCommandBuffer);
        memcpy(&executer, &m[i + 1], sizeof executer);
        executer(&m[i + 2], cmd);
    }
}
}  // namespace wk::natif::journal
