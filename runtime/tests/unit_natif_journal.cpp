// Test des images intermédiaires (natif/journal) : appariement des draws, interpolation, sauts et particules voisines.
#include <cmath>
#include <cstdio>
#include "natif/interfaces.h"
#include "natif/journal.h"
using namespace wk::natif;
static int g_fail = 0;
static void Expect(const char* quoi, bool ok) { if (!ok) { printf("ÉCHEC %s\n", quoi); g_fail++; } }

// matVP = identité, matW = échelle e, translation (x, y) dans c19, comme relevé en jeu
static journal::Constantes Objet(float x, float y, float e = 0.1f) {
    auto c = std::make_shared<std::array<float, 1024>>();
    for (int i = 0; i < 4; i++) (*c)[5 * i] = 1, (*c)[64 + 5 * i] = i < 3 ? e : 1;
    (*c)[76] = x, (*c)[77] = y;
    return c;
}
static Instantane Draw(journal::Constantes c, uint32_t texture = 1) {
    Instantane d;
    d.vs = 1, d.ps = 2, d.nombre = 6, d.textures[0] = texture;
    d.constantes[0] = c;
    return d;
}
static std::vector<std::array<float, 1024>> g_ecrits;
static VkDeviceAddress Ecrire(const void* p) {
    g_ecrits.emplace_back();
    memcpy(g_ecrits.back().data(), p, 4096);
    return 1000 + g_ecrits.size();
}
// Deux images de suite, puis interpolation à `a` ; x interpolé du draw d'adresse 1, NAN s'il ne l'est pas
static float X(std::vector<Instantane> avant, std::vector<Instantane> apres, float a) {
    journal::Debut();
    VkDeviceAddress adr = 1;
    for (auto& d : avant) journal::Dessin(d, true, adr++);
    journal::Debut();
    adr = 1;
    for (auto& d : apres) journal::Dessin(d, true, adr++);
    g_ecrits.clear();
    journal::Interpoler(a, 100, Ecrire);
    auto i = journal::remplace.find(1);
    return i == journal::remplace.end() ? NAN : g_ecrits[i->second - 1001][76];
}
int main() {
    journal::actif = true;
    Expect("mi-chemin", std::fabs(X({Draw(Objet(0.10f, 0))}, {Draw(Objet(0.14f, 0))}, 0.5f) - 0.12f) < 1e-6f);
    Expect("quart (240 img/s)", std::fabs(X({Draw(Objet(0.10f, 0))}, {Draw(Objet(0.14f, 0))}, 0.25f) - 0.11f) < 1e-6f);
    Expect("immobile : rien à refaire", std::isnan(X({Draw(Objet(0.1f, 0))}, {Draw(Objet(0.1f, 0))}, 0.5f)));
    Expect("téléportation : pas d'interpolation", std::isnan(X({Draw(Objet(-0.8f, 0))}, {Draw(Objet(0.8f, 0))}, 0.5f)));
    Expect("objet nouveau", std::isnan(X({Draw(Objet(0.1f, 0), 7)}, {Draw(Objet(0.12f, 0))}, 0.5f)));
    X({Draw(Objet(0.1f, 0)), Draw(Objet(0.5f, 0))}, {Draw(Objet(0.12f, 0)), Draw(Objet(0.52f, 0))}, 0.5f);
    g_ecrits.clear();
    Expect("faute de place : tout ou rien", journal::Interpoler(0.5f, 1, Ecrire) == -1 && g_ecrits.empty() && journal::remplace.empty());
    // un objet disparu décale les rangs : le plus proche est retrouvé
    Expect("rangs décalés", std::fabs(X({Draw(Objet(-0.5f, 0)), Draw(Objet(0.30f, 0))}, {Draw(Objet(0.32f, 0))}, 0.5f) - 0.31f) < 1e-6f);
    // halo et étincelle au même endroit, ordre inversé : la forme départage (halo démesuré, 26/12)
    Expect("même place, autre taille", std::fabs(X({Draw(Objet(0.1f, 0, 0.9f)), Draw(Objet(0.1f, 0, 0.05f))},
                                                   {Draw(Objet(0.11f, 0, 0.05f)), Draw(Objet(0.11f, 0, 0.9f))}, 0.5f) - 0.105f) < 1e-6f &&
                                         std::fabs(g_ecrits[0][64] - 0.05f) < 1e-6f);
    {   // gardien : 60 tenues, puis GPU trop lent dès que les images intermédiaires sont dessinées
        Gardien g;
        bool ok = true;
        for (int i = 0; i < 600; i++) ok &= g.Permis(i % 2 ? 16.0 : 17.3);
        Expect("gardien : 60 img/s, jamais suspendu", ok);
        for (int i = 0; i < 1200; i++) ok &= g.Permis(i % 120 ? 16.7 : 150);
        Expect("gardien : un à-coup toutes les 2 s, jamais suspendu", ok);
        for (int i = 0; i < 600; i++) g.Permis(33);   // chargement de 20 s à 30 img/s
        int reprise = 0;
        while (!g.Permis(16.7) && reprise < 6000) reprise++;
        Expect("gardien : repris 5 s après un chargement", reprise < 310);
        int dessinees = 0;
        bool avant = true;
        for (double t = 0; t < 120000;) { const double ms = avant ? 25 : 16.7; t += ms; avant = g.Permis(ms); dessinees += avant; }
        Expect("gardien : trop lent, presque toujours suspendu", dessinees > 0 && dessinees < 120);
        for (int i = 0; i < 6000; i++) avant = g.Permis(16.7);
        Expect("gardien : repris quand le jeu tient", avant);
    }
    // Caméra qui avance de 0,02 (matVP) : le décor suit, une dalle entre à l'écran juste à côté d'une dalle identique
    auto camera = [](journal::Constantes c, float dx) { auto a = std::make_shared<std::array<float, 1024>>(*c); (*a)[12] = dx; return journal::Constantes(a); };
    const auto A = Objet(-0.5f, 0), B = Objet(-0.45f, 0), N = Objet(0.55f, 0), M = Objet(0.50f, 0);
    X({Draw(camera(A, 0)), Draw(camera(B, 0)), Draw(camera(M, 0))},
      {Draw(camera(N, -0.02f)), Draw(camera(B, -0.02f)), Draw(camera(M, -0.02f)), Draw(camera(A, -0.02f))}, 0.5f);
    bool ok4 = journal::remplace.size() == 4;
    for (auto& [adr, b] : journal::remplace) {   // toutes vues par la caméra à mi-chemin, aucune déplacée
        const auto& e = g_ecrits[b - 1001];
        const float x[] = {0, 0.55f, -0.45f, 0.50f, -0.5f};
        ok4 &= std::fabs(e[12] + 0.01f) < 1e-6f && std::fabs(e[76] - x[adr]) < 1e-6f;
    }
    Expect("caméra : dalle entrante à sa place, même caméra pour tout le décor", ok4);
    X({Draw(camera(A, 0))}, {Draw(camera(A, 0.9f))}, 0.5f);
    Expect("changement de plan : pas d'interpolation", journal::remplace.empty());
    // personnage dont le dessin change de taille en marchant : toujours interpolé
    Expect("dessin de taille différente", std::fabs(X({Draw(Objet(0.1f, 0, 0.10f))}, {Draw(Objet(0.11f, 0, 0.13f))}, 0.5f) - 0.105f) < 1e-6f);
    for (uint64_t c : {75, 90, 100, 120, 144, 160, 165, 170, 175, 180, 200, 240, 280, 360, 390, 480}) {   // écrans courants
        uint64_t j = 1, nb = 0;
        double prec = -1, instant = -1;
        bool ok = true;
        for (uint64_t k = 1; k <= 600; k++)   // 10 s de jeu
            for (const Affichee& a : Calendrier(k, c, &j)) {
                const double t = double(k) / 60 + a.retard, i = double(k - 1) + a.part;
                ok &= a.part > 0 && a.part <= 1.0 + 1e-9 && a.retard >= -1e-12 && a.retard < 1 / 60.0;
                if (nb) ok &= std::fabs(t - prec - 1.0 / c) < 1e-9 && std::fabs(i - instant - 60.0 / c) < 1e-9;   // temps et mouvement réguliers
                prec = t, instant = i, nb++;
            }
        if (!ok || nb != c * 10) printf("ÉCHEC cadence %d : espacement irrégulier (%d images)\n", int(c), int(nb)), g_fail++;
    }
    {   // poses des personnages, une toutes les 2 images du jeu : avance régulière, atteinte juste avant la suivante
        Expect("pose : 1re image", journal::FractionPose(0, 0.5, 2) == 0.25f && journal::FractionPose(0, 1, 2) == 0.5f);
        Expect("pose : 2e image", journal::FractionPose(1, 0.5, 2) == 0.75f && journal::FractionPose(1, 1, 2) == 1.0f);
        Expect("pose : dessinée à chaque image, sans retard", journal::FractionPose(0, 1, 1) == 1.0f);
        Expect("pose : personnage arrêté", journal::FractionPose(9, 0.5, 2) == 1.0f);
        auto piece = [](float angle, float miroir = 1) {   // matWVP : lignes tournées, x retourné si miroir = -1
            auto c = std::make_shared<std::array<float, 1024>>();
            (*c)[0] = miroir * std::cos(angle), (*c)[1] = -std::sin(angle), (*c)[4] = miroir * std::sin(angle), (*c)[5] = std::cos(angle), (*c)[10] = (*c)[15] = 1;
            return journal::Constantes(c);
        };
        std::vector<journal::Constantes> d;
        const auto a = piece(0), b = piece(0.2f), c = piece(0.3f), m = piece(0, -1);
        Expect("pose : même forme retrouvée malgré l'ordre", journal::RaccorderPose({{1, a}, {2, b}}, {{2, c}, {1, c}}, &d) && d[0] == b && d[1] == a);
        Expect("pose : formes égales prises dans l'ordre", journal::RaccorderPose({{1, a}, {1, b}}, {{1, c}, {1, c}}, &d) && d[0] == a && d[1] == b);
        Expect("pose : main échangée, à la même place", journal::RaccorderPose({{1, a}, {2, b}}, {{1, c}, {3, c}}, &d) && d[1] == b);
        Expect("pose : épée rangée", journal::RaccorderPose({{1, a}, {9, m}, {2, b}}, {{1, c}, {2, c}}, &d) && d[0] == a && d[1] == b);
        Expect("pose : une pièce retournée sur cinq, seule à sauter",
               journal::RaccorderPose({{1, a}, {2, a}, {3, a}, {4, a}, {5, a}}, {{1, m}, {2, c}, {3, c}, {4, c}, {5, c}}, &d) && d[0] == m && d[1] == a);
        Expect("pose : retournement refusé", !journal::RaccorderPose({{1, a}, {2, a}}, {{1, m}, {2, m}}, &d));
        Expect("pose : autre modèle ou première pose refusés", !journal::RaccorderPose({{1, a}}, {{2, c}, {3, c}}, &d) && !journal::RaccorderPose({}, {{1, a}}, &d));
    }
    {   // cadence illimitée
        auto regime = [](double jeu, double cout, bool synchro) {   // image du jeu à `jeu` ms, `cout` par image de plus ; écran à 120 si synchro
            Debit d;
            int m = 1, total = 0, lentes = 0;
            for (int i = 0; i < 6000; i++) {
                const double travail = jeu + (m - 1) * cout;
                lentes += travail > 16.7;
                m = d.Suivant(std::max(16.7, travail), travail, synchro && m > 2, 16);
                if (i >= 3000) total += m;
            }
            return lentes > 60 ? -1.0 : total / 3000.0;   // -1 : jeu ralenti plus d'une seconde en tout
        };
        Expect("illimitée : PC rapide au plafond", regime(2, 0.5, false) == 16);
        Expect("illimitée : image du jeu chère, les autres non (Wine, 26/12)", regime(7.5, 0.9, false) >= 5);
        Expect("illimitée : 3 ms par image, 4 images", std::fabs(regime(3, 3, false) - 4) < 0.6);
        Expect("illimitée : PC lent, image du jeu seule", regime(15, 5, false) == 1);
        {   // à-coups (capture, chargement, Windows : 26/12, resté à 60 après une capture en 4K), à n'importe quel moment
            // deux captures à 10 images d'écart, mesures bruitées ; l'ancien régulateur restait à 1 dans 1 cas sur 100 environ
            int pire = 16;
            uint32_t g = 1;
            const auto bruit = [&] { g = g * 1664525 + 1013904223; return double(g >> 8) / (1 << 23) - 1; };   // -1 à 1
            for (int essai = 0; essai < 1600; essai++) {
                const int debut = 100 + essai % 40, longueur = 1 + essai % 5, retard = essai % 4;
                const double base = essai & 1 ? 3.7 : 5.3, pic = essai & 2 ? 30 : 300;
                Debit d;
                int m = 1, total = 0;
                for (int i = 0; i < 3000; i++) {
                    const auto dans = [&](int x) { return (x >= debut && x < debut + longueur) || (x >= debut + 10 && x < debut + 10 + longueur); };
                    m = d.Suivant(dans(i) ? 596 : 16.7 + bruit(), base + (m - 1) * 2.0 + 3 * bruit() + (dans(i - retard) ? pic : 0), false, 11);
                    if (i >= 2000) total += m;
                }
                pire = std::min(pire, total / 1000);
            }
            Expect("illimitée : reprend après un à-coup", pire >= 2);
        }
        {   // un cran de plus paraît tenir mais dépasse (4K, 26/12 : 180 -> 240 -> 180 toutes les 14 s)
            Debit d;
            int m = 1, essais = 0;
            for (int i = 0; i < 18000; i++) {   // 5 min
                const int avant = m;
                m = d.Suivant(16.7, m < 4 ? 6.5 + m : 14.5, false, 11);
                essais += m == 4 && avant != 4;
            }
            Expect("illimitée : cran refusé de moins en moins retenté", m == 3 && essais >= 2 && essais <= 7);
        }
        {   // charge qui varie d'une image à l'autre (poses toutes les 2 images) : nombre stable
            Debit d;
            int m = 1, changements = 0;
            for (int i = 0; i < 6000; i++) {
                const int avant = m;
                m = d.Suivant(16.7, 5.3 + (m - 1) * 2.8 + (i & 1 ? 1.5 : -1.5), false, 11);
                changements += i >= 3000 && m != avant;
            }
            Expect("illimitée : stable (50 s, 12 changements au plus)", changements <= 12);
        }
        const double e = regime(2, 0.5, true);
        Expect("illimitée : écran synchronisé à 120", e >= 1.9 && e < 2.2);
    }
    // Arbres identiques (défaut du 26/12 à 240) : un arbre disparaît, un autre apparaît loin de là ; aucun ne traverse l'écran
    X({Draw(camera(Objet(0.9f, 0.9f), 0)), Draw(camera(Objet(0.3f, 0), 0))},
      {Draw(camera(Objet(-0.8f, -0.8f), -0.02f)), Draw(camera(Objet(0.3f, 0), -0.02f))}, 0.5f);
    Expect("arbre entrant : à sa place", journal::remplace.size() == 2 && std::fabs(g_ecrits[journal::remplace[1] - 1001][76] + 0.8f) < 1e-6f);
    // vraies matrices de la zone Sanctuaire : dalle de sol en (3840, 0, 5760)
    float reel[80] = {};
    reel[0] = 0.001f, reel[9] = 0.001f, reel[15] = 1, reel[12] = -3.0f, reel[13] = -6.0f;
    reel[64] = reel[69] = reel[74] = reel[79] = 1, reel[76] = 3840, reel[78] = 5760;
    float pos[2];
    Expect("position lue dans c19", OrigineEcran(reel, true, pos) && std::fabs(pos[0] - 0.84f) < 1e-3f && std::fabs(pos[1] + 0.24f) < 1e-3f);
    float xy[2];
    auto derriere = std::make_shared<std::array<float, 1024>>(*Objet(0, 0));
    (*derriere)[15] = -1;
    Expect("derrière la caméra", !OrigineEcran(derriere->data(), true, xy));
    printf(g_fail ? "%d échec(s)\n" : "unit_natif_journal RÉUSSI\n", g_fail);
    return g_fail != 0;
}
