// Menu de mods en jeu (option [mods] menu) : triches, voyage, effets, mods du joueur (<données>/mods/<nom>/).
// Un mod : Media/... remplace les fichiers du jeu ; scripts/*.lua devient une action du menu. Inactif tant que le joueur ne
// l'a pas activé (liste : <données>/mods/actifs.txt). Triche ou mod actif : succès bloqués jusqu'à la fin du lancement,
// sauvegardes copiées d'abord.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "kernel/window.h"

namespace wk::mods {

void Charger();                             // au démarrage, options lues
bool Triche();                              // succès bloqués pour ce lancement
std::vector<std::string> Racines();        // dossiers des mods actifs, cherchés avant les fichiers du jeu
void Basculer();                            // F1
window::Pad Filtrer(int joueur, const window::Pad& p);   // commandes lues par le jeu : au menu s'il est ouvert
// Lignes affichées (la première : titre) et ligne choisie ; faux : menu fermé. `version` change avec le contenu.
bool Affiche(std::vector<std::string>* lignes, int* choisie);

std::vector<std::string> ListeMods(const std::string& dossier);   // sous-dossiers triés, liens ignorés

}  // namespace wk::mods
