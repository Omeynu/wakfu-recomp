// test_rapport <dossier vide> [image.bin] : rapport de bug sans nom d'utilisateur, succès du jeu.
#include "installer.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace wk;
static int g_echecs = 0;
#define VERIFIE(c) do { if (!(c)) { std::fprintf(stderr, "ÉCHEC ligne %d : %s\n", __LINE__, #c); ++g_echecs; } } while (0)
static std::string lire(const fs::path& p) { std::ifstream f(p, std::ios::binary); return { std::istreambuf_iterator<char>(f), {} }; }
int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    const fs::path t = fs::absolute(argv[1]);
    VERIFIE(masquer("ouvert C:\\Users\\Jean\\AppData\\x", "C:\\Users\\Jean") == "ouvert ~\\AppData\\x");
    VERIFIE(masquer("c:/users/JEAN/AppData et D:\\jeux\\jean\\wakfu", "C:\\Users\\Jean\\") == "~/AppData et D:\\jeux/<utilisateur>/wakfu");
    VERIFIE(masquer("/home/eau/jeu, niveau eau", "/home/eau") == "~/jeu, niveau eau");
    VERIFIE(masquer("rien", "") == "rien" && masquer("a/b", "/") == "a/b");
    std::ofstream(t / "journal.log") << "début " << std::string(400 << 10, 'x') << " fin /home/jean/w";
    ecrireRapport(t / "r.txt", "WakfuRecomp /home/jean/exe", { t / "absent.log", t / "journal.log" }, "/home/jean");
    const std::string r = lire(t / "r.txt");
    VERIFIE(r.size() < (270u << 10) && r.find("début x") != r.npos && r.find("x fin ~/w") != r.npos && r.find("jean") == r.npos);
    VERIFIE(r.find("journal.log") != r.npos && r.find("absent.log") == r.npos);
    std::ofstream(t / "faux.bin") << "....XDBF....XDBF";   // image abîmée : rien, sans lire hors du fichier
    VERIFIE(succesJeu(t / "faux.bin", t / "succes.txt", 4).empty() && succesJeu(t / "absent", t / "succes.txt", 4).empty());
    if (argc > 2)
    {
        std::ofstream(t / "succes.txt") << "1\n";
        const auto s = succesJeu(argv[2], t / "succes.txt", 4);
        int n = 0;
        for (auto& x : s) n += x.obtenu, std::printf("%s %s : %s\n", x.obtenu ? "[x]" : "[ ]", x.titre.c_str(), x.description.c_str());
        VERIFIE(s.size() == 12 && n == 1);
    }
    std::printf(g_echecs ? "%d échec(s)\n" : "test_rapport : OK\n", g_echecs);
    return g_echecs != 0;
}
