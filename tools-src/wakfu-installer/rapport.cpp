// Rapport de bug (un seul fichier texte, jamais envoyé) et succès du jeu, pour la fenêtre du lanceur.
#include "installer.h"
#include "../../runtime/src/kernel/xdbf.h"
#include "../wakfu-prepare/common.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>

namespace wk {

namespace {
char minuscule(char c) { return c >= 'A' && c <= 'Z' ? char(c + 32) : c == '\\' ? '/' : c; }
// Chaque `quoi` de s (casse et sens des barres ignorés) remplacé par `par`.
std::string remplacer(const std::string& s, const std::string& quoi, const std::string& par)
{
    if (quoi.empty()) return s;
    const auto egal = [](char a, char b) { return minuscule(a) == minuscule(b); };
    std::string r;
    auto a = s.begin();
    for (;;)
    {
        const auto b = std::search(a, s.end(), quoi.begin(), quoi.end(), egal);
        r.append(a, b);
        if (b == s.end()) return r;
        r += par;
        a = b + std::ptrdiff_t(quoi.size());
    }
}
// Début et fin d'un fichier : le démarrage (GPU, réglages) et ce qui précède le problème.
std::string extrait(const fs::path& p)
{
    constexpr size_t kDebut = 64 << 10, kFin = 192 << 10;
    std::ifstream f(p, std::ios::binary);
    const std::string s{ std::istreambuf_iterator<char>(f), {} };
    if (s.size() <= kDebut + kFin) return s;
    return s.substr(0, kDebut) + "\n[... " + std::to_string(s.size() - kDebut - kFin) + " octets ...]\n" + s.substr(s.size() - kFin);
}
} // namespace

std::string masquer(const std::string& texte, const std::string& perso)
{
    std::string h = perso;
    while (!h.empty() && (h.back() == '/' || h.back() == '\\')) h.pop_back();
    const size_t barre = h.find_last_of("/\\");
    if (barre == std::string::npos || barre + 1 == h.size()) return texte;
    std::string r = remplacer(texte, h, "~");
    // même nom dans un autre chemin (autre disque, lien) : entre deux barres seulement, le nom peut être un mot courant
    return remplacer(r, "/" + h.substr(barre + 1) + "/", "/<utilisateur>/");
}

void ecrireRapport(const fs::path& sortie, const std::string& entete, const std::vector<fs::path>& fichiers, const std::string& perso)
{
    std::string t = entete + "\n";
    std::error_code ec;
    for (auto& p : fichiers)
        if (fs::is_regular_file(p, ec)) t += "\n======== " + u8(p.filename()) + " ========\n" + extrait(p) + "\n";
    std::ofstream o(sortie, std::ios::binary | std::ios::trunc);
    o << masquer(t, perso);
    if (!o.flush()) throw Error("écriture impossible : " + u8(sortie));
}

std::vector<SuccesJeu> succesJeu(const fs::path& image, const fs::path& notes, int langue)
{
    std::ifstream f(image, std::ios::binary);
    const std::vector<uint8_t> b{ std::istreambuf_iterator<char>(f), {} };
    std::set<uint32_t> obtenus;
    std::ifstream n(notes);
    for (uint32_t v; obtenus.size() < 256 && n >> v;) obtenus.insert(v);
    std::vector<SuccesJeu> r;
    static const char kMagie[] = { 'X', 'D', 'B', 'F' };
    for (auto a = b.begin(); r.empty() && (a = std::search(a, b.end(), kMagie, kMagie + 4)) != b.end(); ++a)
        for (auto& s : xdbf::Lire(&*a, size_t(b.end() - a), langue)) r.push_back({ s.titre, s.description, obtenus.count(s.id) != 0 });
    return r;
}

} // namespace wk
