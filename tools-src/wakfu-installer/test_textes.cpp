// Test des textes du lanceur : dans chaque langue, rien de vide et les mêmes valeurs insérées que l'anglais (sinon plantage
// de printf ou phrase fausse).
#include <cstdio>
#include <string>
#include <vector>
#include "textes.h"
using namespace wk;
static std::string formats(const std::string& s)
{
    std::string r;
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] == '%' && i + 1 < s.size())
        {
            size_t j = s.find_first_of("sdXf%", i + 1);
            if (j == std::string::npos || j > i + 4) continue;   // « 0 % = » : pas un format
            r += s.substr(i, j - i + 1) + " ";
            i = j;
        }
    return r;
}
int main()
{
    int echecs = 0;
    std::vector<std::string> en;
    choisirLangue(LangueEn);
    for (int t = 0; t < NbTextes; ++t) en.push_back(tr(Texte(t)));
    for (int l = LangueEn; l <= LangueIt; ++l)
    {
        choisirLangue(l);
        for (int t = 0; t < NbTextes; ++t)
        {
            const std::string s = tr(Texte(t));
            const bool pourcent = en[t].find("0%") == 0;   // « 0% = no vibration » : affiché tel quel
            if (s.empty() != en[t].empty() || s == "?" || (!pourcent && formats(s) != formats(en[t])))
                std::printf("ÉCHEC langue %d, texte %d : « %s » / « %s »\n", l, t, s.c_str(), en[t].c_str()), ++echecs;
        }
    }
    std::printf(echecs ? "%d échec(s)\n" : "test_textes : OK\n", echecs);
    return echecs != 0;
}
