// Test de PngVersIco : en-tête .ico correct autour du PNG, refus d'un fichier qui n'est pas un PNG ou trop grand.
#include <algorithm>
#include <iterator>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include "../src/png.h"
using namespace wk;
static int g_fail = 0;
#define VERIF(c) do { if (!(c)) { printf("ÉCHEC ligne %d : %s\n", __LINE__, #c); g_fail++; } } while (0)
static std::vector<uint8_t> Lire(const char* p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
int main(int argc, char** argv) {
    VERIF(WritePng("unit_png_64.png", 64, 64, std::vector<uint8_t>(64 * 64 * 4, 0x80)));
    VERIF(PngVersIco("unit_png_64.png", "unit_png_64.ico"));
    const auto png = Lire("unit_png_64.png"), ico = Lire("unit_png_64.ico");
    VERIF(ico.size() == png.size() + 22);
    if (ico.size() == png.size() + 22) {
        const uint8_t t[] = {0, 0, 1, 0, 1, 0, 64, 64, 0, 0, 1, 0, 32, 0};
        VERIF(std::equal(t, t + 14, ico.begin()));
        VERIF((ico[14] | ico[15] << 8 | ico[16] << 16 | ico[17] << 24) == int(png.size()));
        VERIF(ico[18] == 22 && ico[19] == 0);
        VERIF(std::equal(png.begin(), png.end(), ico.begin() + 22));
    }
    VERIF(WritePng("unit_png_256.png", 256, 256, std::vector<uint8_t>(256 * 256 * 4, 0)));
    VERIF(PngVersIco("unit_png_256.png", "unit_png_256.ico") && Lire("unit_png_256.ico")[6] == 0);   // 256 -> 0
    VERIF(WritePng("unit_png_300.png", 300, 1, std::vector<uint8_t>(300 * 4, 0)));
    VERIF(!PngVersIco("unit_png_300.png", "unit_png_300.ico"));
    VERIF(!PngVersIco("unit_png.cpp.absent", "x.ico"));
    std::ofstream("unit_png_faux.png") << "pas un png, assez long pour l'en-tête";
    VERIF(!PngVersIco("unit_png_faux.png", "x.ico"));
    {   // TexteRgba : taille, cadre sombre, pixel du « C » allumé, « é » sur 2 octets compté comme un caractère
        uint32_t w = 0, h = 0;
        const auto t = TexteRgba("C\xc3\xa9", 2, &w, &h);
        VERIF(w == 2 * 6 * 2 - 2 + 16 && h == 8 * 2 + 16 && t.size() == size_t(w) * h * 4);
        VERIF(t[0] == 24 && t[3] == 255);
        VERIF(t[((8 + 0) * w + 8 + 2) * 4] == 255);    // « C » ligne 0 : 01110 -> colonne 1 allumée (x 2..3)
        VERIF(t[((8 + 0) * w + 8 + 0) * 4] == 24);     // colonne 0 éteinte
        VERIF(t[((8 + 0) * w + 8 + 12 + 6) * 4] == 255);   // « é » ligne 0 : 00010 -> colonne 3 (x 6..7)
        const auto m = TexteRgba("Capture effectu\xc3\xa9" "e", 3, &w, &h);
        VERIF(WritePng("unit_png_texte.png", w, h, m));
        // chiffres et signes de l'affichage des performances ; « 0 » ligne 2 : 10011 -> colonne 3 allumée
        const auto c = TexteRgba("0123456789 ,./:%", 1, &w, &h);
        VERIF(w == 16 * 6 - 1 + 8 && c[((4 + 2) * w + 4 + 3) * 4] == 255 && c[((4 + 2) * w + 4 + 1) * 4] == 24);
        const auto ch = TexteRgba("60,0 img/s  GPU 3,41 ms  CPU 4,02 ms", 3, &w, &h);
        VERIF(WritePng("unit_png_chiffres.png", w, h, ch));
        // notification de succès : accents du français, caractère de 3 octets (« ’ ») compté comme une espace
        const auto s = TexteRgba("L\xe2\x80\x99\xc3\x89lu", 1, &w, &h);
        VERIF(w == 5 * 6 - 1 + 8 && s[((4 + 0) * w + 4 + 6 + 2) * 4] == 24);   // 2e caractère : espace
        VERIF(s[((4 + 0) * w + 4 + 12 + 3) * 4] == 255);                       // « É » ligne 0 : 00010
        const auto su = TexteRgba("Succ\xc3\xa8s d\xc3\xa9" "bloqu\xc3\xa9 : L'Elu ? Qui est qui ! (A deux, c'est mieux)", 3, &w, &h);
        VERIF(WritePng("unit_png_succes.png", w, h, su));
    }
    {   // archive de la police abîmée : refusée, police simple gardée
        std::ofstream f("unit_png_faux.xzp", std::ios::binary);
        const unsigned char t[] = {'X', 'U', 'I', 'Z', 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12, 0, 1, 0, 0, 4, 0, 0, 0, 0, 0, 200, 0, 'F', 0};
        f.write(reinterpret_cast<const char*>(t), sizeof t);
        f.close();
        uint32_t w = 0, h = 0;
        VERIF(!ChargerPoliceMessages("unit_png_faux.xzp") && !ChargerPoliceMessages("absente.xzp"));
        VERIF(TexteRgba("A", 1, &w, &h).size() == 13 * 16 * 4);
    }
    if (argc > 1) {   // police du jeu modifiée d'un octet (paquet trafiqué) : refusée
        std::ifstream f(argv[1], std::ios::binary);
        std::vector<char> xzp((std::istreambuf_iterator<char>(f)), {});
        const char nom[] = "\0x\0a\0r\0i\0a\0l\0u\0n\0i\0.\0t\0t\0f";
        const auto i = std::search(xzp.begin(), xzp.end(), nom, nom + sizeof nom - 1);
        VERIF(i != xzp.end());
        const auto be = [&](size_t p) { return uint32_t(uint8_t(xzp[p])) << 24 | uint32_t(uint8_t(xzp[p + 1])) << 16 | uint32_t(uint8_t(xzp[p + 2])) << 8 | uint8_t(xzp[p + 3]); };
        const size_t entree = size_t(i - xzp.begin()) - 12 - 9;   // « Fonts\\ » avant le nom, puis taille, position, longueur
        xzp[22 + be(16) + be(entree + 4) + 5000] ^= 1;
        std::ofstream("unit_png_modifiee.xzp", std::ios::binary).write(xzp.data(), std::streamsize(xzp.size()));
        VERIF(!ChargerPoliceMessages("unit_png_modifiee.xzp"));
        std::remove("unit_png_modifiee.xzp");
    }
    if (argc > 1) {   // archive du jeu : japonais visible
        uint32_t w = 0, h = 0;
        VERIF(ChargerPoliceMessages(argv[1]));
        const auto t = TexteRgba("60 img/s  GPU 3,41 ms   Succ\xc3\xa8s : L'\xc3\x89lu   \xe5\xae\x9f\xe7\xb8\xbe\xe3\x82\x92\xe8\xa7\xa3\xe9\x99\xa4", 3, &w, &h);
        VERIF(WritePng("unit_png_police.png", w, h, t));
        size_t clairs = 0;
        for (size_t y = 0; y < h; y++) for (size_t x = w - 100; x < w; x++) clairs += t[(y * w + x) * 4] > 128;
        VERIF(clairs > 300);
    }
    printf(g_fail ? "unit_png : %d échec(s)\n" : "unit_png : OK\n", g_fail);
    return g_fail != 0;
}
