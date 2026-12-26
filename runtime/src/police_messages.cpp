// Police des messages en jeu (compteur F3, capture, succès) : celle du jeu, lue dans son archive XZP. Elle couvre les six
// langues, japonais compris. Absente ou illisible : police 5x8 de png.cpp.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <fstream>
#include "png.h"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../third_party/stb/stb_truetype.h"   // ne vérifie pas le fichier de police : seule celle du jeu est acceptée (kPoliceSha256)
#pragma GCC diagnostic pop

namespace wk {
namespace {
std::vector<uint8_t> g_ttf;
stbtt_fontinfo g_info;
uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }

// Police du jeu (xarialuni.ttf). Le paquet du jeu vient du joueur et peut avoir été modifié ; stb_truetype lirait hors limites.
constexpr uint32_t kPoliceSha256[8] = {0x380f125e, 0x78756f11, 0x8d60f8d7, 0x6d93a748, 0x7884fbbf, 0xd7786aea, 0xac585ac3, 0xfc7c5a28};

std::array<uint32_t, 8> Sha256(const std::vector<uint8_t>& d) {   // FIPS 180-4
    static constexpr uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
        0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
        0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
        0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
        0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    std::array<uint32_t, 8> h{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    const auto bloc = [&](const uint8_t* p) {
        uint32_t w[64];
        for (int i = 0; i < 16; i++) w[i] = Be32(p + 4 * i);
        for (int i = 16; i < 64; i++)
            w[i] = w[i - 16] + (std::rotr(w[i - 15], 7) ^ std::rotr(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] +
                   (std::rotr(w[i - 2], 17) ^ std::rotr(w[i - 2], 19) ^ w[i - 2] >> 10);
        auto v = h;
        for (int i = 0; i < 64; i++) {
            const uint32_t t1 = v[7] + (std::rotr(v[4], 6) ^ std::rotr(v[4], 11) ^ std::rotr(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
            const uint32_t t2 = (std::rotr(v[0], 2) ^ std::rotr(v[0], 13) ^ std::rotr(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            v = {t1 + t2, v[0], v[1], v[2], v[3] + t1, v[4], v[5], v[6]};
        }
        for (int i = 0; i < 8; i++) h[i] += v[i];
    };
    const size_t entiers = d.size() / 64 * 64;
    for (size_t i = 0; i < entiers; i += 64) bloc(&d[i]);
    std::vector<uint8_t> fin(d.begin() + std::ptrdiff_t(entiers), d.end());
    fin.push_back(0x80);
    while (fin.size() % 64 != 56) fin.push_back(0);
    for (int i = 7; i >= 0; i--) fin.push_back(uint8_t(uint64_t(d.size()) * 8 >> (8 * i)));
    for (size_t i = 0; i < fin.size(); i += 64) bloc(&fin[i]);
    return h;
}

std::vector<int> Codes(const std::string& s) {   // UTF-8 ; octets invalides ignorés
    std::vector<int> r;
    for (size_t i = 0; i < s.size();) {
        const uint8_t c = uint8_t(s[i++]);
        const int n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
        if (n < 0) continue;
        int v = n ? c & (0x3F >> n) : c, k = 0;
        for (; k < n && i < s.size() && (uint8_t(s[i]) & 0xC0) == 0x80; k++) v = v << 6 | (uint8_t(s[i++]) & 0x3F);
        if (k == n) r.push_back(v);
    }
    return r;
}
}  // namespace

// XZP : « XUIZ », version, taille, 0, taille du répertoire (+16), nombre de fichiers (+20, 16 bits), puis par fichier : taille,
// position après le répertoire, longueur du nom, nom UTF-16BE.
bool ChargerPoliceMessages(const std::string& xzp) {
    std::ifstream f(xzp, std::ios::binary);
    uint8_t t[22];
    if (!f.read(reinterpret_cast<char*>(t), sizeof t) || std::string(reinterpret_cast<char*>(t), 4) != "XUIZ") return false;
    const uint32_t rep = Be32(t + 16);
    if (rep > 1u << 20) return false;
    std::vector<uint8_t> d(rep);
    if (!f.read(reinterpret_cast<char*>(d.data()), rep)) return false;
    for (size_t i = 0; i + 9 <= rep;) {
        const uint32_t taille = Be32(&d[i]), place = Be32(&d[i + 4]), n = d[i + 8];
        if (i + 9 + 2 * size_t(n) > rep) return false;
        std::string nom;
        for (uint32_t k = 0; k < n; k++) nom += char(d[i + 9 + 2 * k + 1]);
        i += 9 + 2 * size_t(n);
        if (nom != "Fonts\\xarialuni.ttf") continue;
        if (taille < 1024 || taille > 64u << 20) return false;
        g_ttf.resize(taille);
        f.seekg(std::streamoff(sizeof t) + rep + place);
        if (f.read(reinterpret_cast<char*>(g_ttf.data()), taille) && std::ranges::equal(Sha256(g_ttf), kPoliceSha256) &&
            stbtt_InitFont(&g_info, g_ttf.data(), 0)) return true;
        g_ttf.clear();
        return false;
    }
    return false;
}

bool TexteTtf(const std::string& utf8, uint32_t e, uint32_t* w, uint32_t* h, std::vector<uint8_t>* rgba) {
    if (g_ttf.empty()) return false;
    const float ech = stbtt_ScaleForPixelHeight(&g_info, 11.0f * e);
    int haut, bas, inter;
    stbtt_GetFontVMetrics(&g_info, &haut, &bas, &inter);
    const uint32_t marge = 4 * e;
    const auto codes = Codes(utf8);
    std::vector<int> x{0};   // début de chaque lettre, au pixel près
    for (const int c : codes) {
        int avance, g;
        stbtt_GetCodepointHMetrics(&g_info, c, &avance, &g);
        x.push_back(x.back() + int(std::lround(float(avance) * ech)));
    }
    *w = uint32_t(x.back()) + 2 * marge;
    *h = 11 * e + marge;
    rgba->assign(size_t(*w) * *h * 4, 24);
    for (size_t i = 3; i < rgba->size(); i += 4) (*rgba)[i] = 255;
    for (size_t k = 0; k < codes.size(); k++) {
        int lw, lh, dx, dy;
        unsigned char* b = stbtt_GetCodepointBitmap(&g_info, ech, ech, codes[k], &lw, &lh, &dx, &dy);
        for (int j = 0; b && j < lh; j++)
            for (int i = 0; i < lw; i++) {
                const int px = int(marge) + x[k] + dx + i, py = int(marge / 2) + int(std::lround(float(haut) * ech)) + dy + j;
                if (px < 0 || py < 0 || px >= int(*w) || py >= int(*h)) continue;
                uint8_t* p = &(*rgba)[(size_t(py) * *w + size_t(px)) * 4];
                p[0] = p[1] = p[2] = std::max(p[0], uint8_t(24 + b[j * lw + i] * 231 / 255));
            }
        stbtt_FreeBitmap(b, nullptr);
    }
    return true;
}

// Police 5x8 (lignes 0-6, ligne 7 : jambages), formes du jeu de caractères 5x8 courant des afficheurs LCD : ASCII
// imprimable sauf quelques signes, et les lettres accentuées du français. 8 lignes de 5 bits.
namespace {
struct Glyphe { uint32_t code; uint8_t l[8]; };
constexpr Glyphe kPolice[] = {
    {'0', {14, 17, 19, 21, 25, 17, 14}}, {'1', {4, 12, 4, 4, 4, 4, 14}},     {'2', {14, 17, 1, 2, 4, 8, 31}},
    {'3', {31, 2, 4, 2, 1, 17, 14}},     {'4', {2, 6, 10, 18, 31, 2, 2}},    {'5', {31, 16, 30, 1, 1, 17, 14}},
    {'6', {6, 8, 16, 30, 17, 17, 14}},   {'7', {31, 1, 2, 4, 8, 8, 8}},      {'8', {14, 17, 17, 14, 17, 17, 14}},
    {'9', {14, 17, 17, 15, 1, 2, 12}},
    {'A', {14, 17, 17, 17, 31, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}}, {'C', {14, 17, 16, 16, 16, 17, 14}},
    {'D', {28, 18, 17, 17, 17, 18, 28}}, {'E', {31, 16, 16, 30, 16, 16, 31}}, {'F', {31, 16, 16, 30, 16, 16, 16}},
    {'G', {14, 17, 16, 23, 17, 17, 15}}, {'H', {17, 17, 17, 31, 17, 17, 17}}, {'I', {14, 4, 4, 4, 4, 4, 14}},
    {'J', {7, 2, 2, 2, 2, 18, 12}},      {'K', {17, 18, 20, 24, 20, 18, 17}}, {'L', {16, 16, 16, 16, 16, 16, 31}},
    {'M', {17, 27, 21, 21, 17, 17, 17}}, {'N', {17, 17, 25, 21, 19, 17, 17}}, {'O', {14, 17, 17, 17, 17, 17, 14}},
    {'P', {30, 17, 17, 30, 16, 16, 16}}, {'Q', {14, 17, 17, 17, 21, 18, 13}}, {'R', {30, 17, 17, 30, 20, 18, 17}},
    {'S', {15, 16, 16, 14, 1, 1, 30}},   {'T', {31, 4, 4, 4, 4, 4, 4}},      {'U', {17, 17, 17, 17, 17, 17, 14}},
    {'V', {17, 17, 17, 17, 17, 10, 4}},  {'W', {17, 17, 17, 21, 21, 21, 10}}, {'X', {17, 17, 10, 4, 10, 17, 17}},
    {'Y', {17, 17, 17, 10, 4, 4, 4}},    {'Z', {31, 1, 2, 4, 8, 16, 31}},
    {'a', {0, 0, 14, 1, 15, 17, 15}},    {'b', {16, 16, 22, 25, 17, 17, 30}}, {'c', {0, 0, 14, 16, 16, 17, 14}},
    {'d', {1, 1, 13, 19, 17, 17, 15}},   {'e', {0, 0, 14, 17, 31, 16, 14}},  {'f', {6, 9, 8, 28, 8, 8, 8}},
    {'g', {0, 0, 15, 17, 17, 15, 1, 14}}, {'h', {16, 16, 22, 25, 17, 17, 17}}, {'i', {4, 0, 12, 4, 4, 4, 14}},
    {'j', {2, 0, 6, 2, 2, 2, 18, 12}},   {'k', {16, 16, 18, 20, 24, 20, 18}}, {'l', {12, 4, 4, 4, 4, 4, 14}},
    {'m', {0, 0, 26, 21, 21, 17, 17}},   {'n', {0, 0, 22, 25, 17, 17, 17}},  {'o', {0, 0, 14, 17, 17, 17, 14}},
    {'p', {0, 0, 30, 17, 17, 30, 16, 16}}, {'q', {0, 0, 15, 17, 17, 15, 1, 1}}, {'r', {0, 0, 22, 25, 16, 16, 16}},
    {'s', {0, 0, 15, 16, 14, 1, 30}},    {'t', {8, 8, 28, 8, 8, 9, 6}},      {'u', {0, 0, 17, 17, 17, 19, 13}},
    {'v', {0, 0, 17, 17, 17, 10, 4}},    {'w', {0, 0, 17, 17, 21, 21, 10}},  {'x', {0, 0, 17, 10, 4, 10, 17}},
    {'y', {0, 0, 17, 17, 17, 15, 1, 14}}, {'z', {0, 0, 31, 2, 4, 8, 31}},
    {'.', {0, 0, 0, 0, 0, 12, 12}},      {',', {0, 0, 0, 0, 12, 4, 8}},      {':', {0, 12, 12, 0, 12, 12, 0}},
    {';', {0, 12, 12, 0, 12, 4, 8}},     {'!', {4, 4, 4, 4, 4, 0, 4}},       {'?', {14, 17, 1, 2, 4, 0, 4}},
    {'-', {0, 0, 0, 31, 0, 0, 0}},       {'\'', {12, 4, 8, 0, 0, 0, 0}},     {'"', {10, 10, 10, 0, 0, 0, 0}},
    {'/', {0, 1, 2, 4, 8, 16, 0}},       {'(', {2, 4, 8, 8, 8, 4, 2}},       {')', {8, 4, 2, 2, 2, 4, 8}},
    {'%', {24, 25, 2, 4, 8, 19, 3}},     {'&', {12, 18, 20, 8, 21, 18, 13}}, {'+', {0, 4, 4, 31, 4, 4, 0}},
    {'_', {0, 0, 0, 0, 0, 0, 31}},
    {0xE0, {8, 4, 14, 1, 15, 17, 15}},   {0xE2, {4, 10, 14, 1, 15, 17, 15}}, {0xE7, {0, 0, 14, 16, 16, 17, 14, 4}},
    {0xE8, {8, 4, 14, 17, 31, 16, 14}},  {0xE9, {2, 4, 14, 17, 31, 16, 14}}, {0xEA, {4, 10, 14, 17, 31, 16, 14}},
    {0xEB, {10, 0, 14, 17, 31, 16, 14}}, {0xEE, {4, 10, 0, 12, 4, 4, 14}},   {0xEF, {10, 0, 12, 4, 4, 4, 14}},
    {0xF4, {4, 10, 0, 14, 17, 17, 14}},  {0xF9, {8, 4, 0, 17, 17, 19, 13}},  {0xFB, {4, 10, 0, 17, 17, 19, 13}},
    {0xC9, {2, 4, 31, 16, 30, 16, 31}},
};
}

std::vector<uint8_t> TexteRgba(const std::string& utf8, uint32_t echelle, uint32_t* w, uint32_t* h) {
    if (std::vector<uint8_t> r; TexteTtf(utf8, echelle ? echelle : 1, w, h, &r)) return r;
    std::vector<uint32_t> codes;   // UTF-8 sur 1 ou 2 octets (latin) ; le reste devient une espace par caractère
    for (size_t i = 0; i < utf8.size(); i++) {
        const uint8_t c = uint8_t(utf8[i]);
        if (c < 0x80) codes.push_back(c);
        else if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size()) codes.push_back((c & 0x1Fu) << 6 | (uint8_t(utf8[++i]) & 0x3Fu));
        else if ((c & 0xC0) != 0x80) codes.push_back(' ');   // 3 ou 4 octets : une espace (suite ignorée)
    }
    const uint32_t e = echelle ? echelle : 1, marge = 4 * e;
    *w = uint32_t(codes.size()) * 6 * e - e + 2 * marge;
    *h = 8 * e + 2 * marge;
    std::vector<uint8_t> rgba(size_t(*w) * *h * 4);
    for (size_t i = 0; i < rgba.size(); i += 4) rgba[i] = rgba[i + 1] = rgba[i + 2] = 24, rgba[i + 3] = 255;
    for (size_t k = 0; k < codes.size(); k++) {
        const Glyphe* g = nullptr;
        for (const Glyphe& p : kPolice) if (p.code == codes[k]) g = &p;
        if (!g) continue;
        for (uint32_t y = 0; y < 8 * e; y++)
            for (uint32_t x = 0; x < 5 * e; x++)
                if (g->l[y / e] >> (4 - x / e) & 1) {
                    uint8_t* p = &rgba[((size_t(marge) + y) * *w + marge + k * 6 * e + x) * 4];
                    p[0] = p[1] = p[2] = 255;
                }
    }
    return rgba;
}
}  // namespace wk
