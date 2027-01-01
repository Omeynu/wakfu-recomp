// Menu de mods (mods.h). Les actions sont de petits scripts Lua confiés au gestionnaire de scripts du jeu, sur son fil et au
// début de sa mise à jour (une fois par image, en partie seulement) : mêmes commandes que les scripts des niveaux.
#include "mods.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <mutex>
#include <set>
#include "config.h"
#include "processus.h"

PPC_EXTERN_FUNC(sub_82147C08);   // compteurs du joueur (miel en +64)
PPC_EXTERN_FUNC(sub_8216E110);   // gestionnaire de scripts : nouveau script
PPC_EXTERN_FUNC(sub_8216EB40);   // (script, numéro, garder) : compile et lance

namespace wk { extern std::string g_dataDir; }

namespace wk::mods {
namespace {
namespace fs = std::filesystem;
using Horloge = std::chrono::steady_clock;

// --- Textes : anglais, japonais, allemand, français, espagnol, italien (numéros XLanguage 1 à 6) ---
enum Texte { Titre, Triches, Voyage, Fun, Mods, Fermer, Retour, WakfuInfini, Pouvoirs, Miel, Niveau, NiveauSuivant, Gravite, Filtre, Aucun,
             Penombre, Crepuscule, Nuit, Ennemi, PasDeMod, EnPartie, Bloques, CopieRatee, Prochain };
const char* const kTextes[][6] = {
    {"Mod menu", "MODメニュー", "Mod-Menü", "Menu de mods", "Menú de mods", "Menu dei mod"},
    {"Cheats", "チート", "Cheats", "Triches", "Trucos", "Trucchi"},
    {"Travel", "移動", "Reisen", "Voyage", "Viajar", "Viaggio"},
    {"Fun", "お楽しみ", "Spaß", "Fun", "Diversión", "Divertimento"},
    {"My mods", "自分のMOD", "Meine Mods", "Mes mods", "Mis mods", "I miei mod"},
    {"Close", "閉じる", "Schließen", "Fermer", "Cerrar", "Chiudi"},
    {"Back", "戻る", "Zurück", "Retour", "Volver", "Indietro"},
    {"Endless Wakfu", "ワクフ無限", "Unendliches Wakfu", "Wakfu infini", "Wakfu infinito", "Wakfu infinito"},
    {"Unlock every skill (kept in your save)", "全スキル解放（セーブに残ります）", "Alle Fähigkeiten (bleiben im Spielstand)",
     "Tous les pouvoirs (gardés dans la sauvegarde)", "Todos los poderes (se guardan en la partida)", "Tutti i poteri (restano nel salvataggio)"},
    {"+500 honey", "ハチミツ +500", "+500 Honig", "+500 miel", "+500 de miel", "+500 miele"},
    {"Level", "レベル", "Level", "Niveau", "Nivel", "Livello"},
    {"Finish this level", "このレベルを終える", "Dieses Level beenden", "Finir ce niveau", "Terminar este nivel", "Finisci questo livello"},
    {"Low gravity", "低重力", "Geringe Schwerkraft", "Gravité faible", "Gravedad baja", "Gravità bassa"},
    {"Filter", "フィルター", "Filter", "Filtre", "Filtro", "Filtro"},
    {"none", "なし", "keiner", "aucun", "ninguno", "nessuno"},
    {"half-light", "薄暗がり", "Halbdunkel", "pénombre", "penumbra", "penombra"},
    {"dusk", "夕暮れ", "Dämmerung", "crépuscule", "crepúsculo", "crepuscolo"},
    {"night", "夜", "Nacht", "nuit", "noche", "notte"},
    {"Spawn an enemy", "敵を出す", "Gegner erscheinen lassen", "Faire apparaître un ennemi", "Hacer aparecer un enemigo", "Fai apparire un nemico"},
    {"No mod in the mods folder", "modsフォルダーにMODがありません", "Kein Mod im Ordner mods", "Aucun mod dans le dossier mods", "No hay mods en la carpeta mods", "Nessun mod nella cartella mods"},
    {"Only while playing a level", "レベルのプレイ中のみ", "Nur während eines Levels", "Seulement pendant un niveau", "Solo durante un nivel", "Solo durante un livello"},
    {"Achievements are off until you restart", "再起動まで実績は無効です", "Erfolge sind bis zum Neustart aus", "Succès bloqués jusqu'au prochain lancement",
     "Logros desactivados hasta reiniciar", "Obiettivi disattivati fino al riavvio"},
    {"Save backup failed: nothing was changed", "バックアップに失敗したため、変更していません", "Sicherung fehlgeschlagen: nichts geändert",
     "Copie des sauvegardes impossible : rien n'a changé", "Copia de seguridad fallida: no se ha cambiado nada", "Backup non riuscito: nulla è cambiato"},
    {"files used from the next level", "ファイルは次のレベルから有効", "Dateien ab dem nächsten Level", "fichiers utilisés au prochain niveau",
     "archivos usados desde el próximo nivel", "file usati dal prossimo livello"},
};
const char* T(Texte t) {
    static const int l = std::clamp(config::LangueXbox(config::g.langue, config::LangueSysteme()), 1, 6) - 1;
    return kTextes[t][l];
}

// --- État (g_m) ---
enum class Page { Racine, Triches, Voyage, Fun, Mods };
struct Ligne { std::string texte; std::function<void()> action; bool retour = false; };
struct Script { std::string source; bool permanent; };
std::mutex g_m;
bool g_actif = false;                    // option [mods] menu
bool g_ouvert = false, g_relacher = false;   // relacher : commandes cachées au jeu jusqu'à leur relâchement
Page g_page = Page::Racine;
int g_choix = 0;
window::Pad g_avant;
Horloge::time_point g_repete{}, g_enJeu{};   // dernière mise à jour des scripts du jeu
std::string g_message;
std::atomic<bool> g_triche{false}, g_perdus{false};   // perdus : scripts du jeu vidés (changement de niveau)
std::deque<std::string> g_file;          // scripts à lancer
std::deque<std::function<void(PPCContext&, uint8_t*)>> g_natives;
bool g_wakfu = false, g_gravite = false;
int g_filtre = 0, g_niveau = 1;
std::atomic<uint32_t> g_niveauVoulu{0};
std::vector<std::string> g_mods;         // présents
std::set<std::string> g_modsActifs;
std::atomic<bool> g_fichiers{false};     // au moins un mod actif

fs::path Dossier() { return fs::path(g_dataDir) / "mods"; }

const char* const kWakfu = "Gameplay.SetVariable('ModWakfu',1) while Gameplay.GetVariable('ModWakfu')==1 do "
    "local n=1 if Player.IsSinglePlayer() then n=0 end for i=0,n do local a=Player.GetActorByIndex(i) "
    "if a and a:GetWakfu()>0 then a:SetWakfu(a:GetWakfuMax()) end end System.WaitTime(0.25) end";
const char* const kGravite = "Gameplay.SetVariable('ModGravite',1) while Gameplay.GetVariable('ModGravite')==1 do "
    "Player.GetActorByIndex(0):SetGravity(0.5) System.WaitTime(0.25) end";

// Première triche du lancement : sauvegardes copiées (même forme que les copies du lanceur, restaurables de là), succès bloqués.
bool Proteger() {
    if (g_triche) return true;
    char nom[32];
    const std::time_t t = std::time(nullptr);
    std::strftime(nom, sizeof nom, "%Y-%m-%d_%H-%M-%S", std::localtime(&t));
    const fs::path data = g_dataDir, s = data / "sauvegardes-secours", dst = s / nom, partiel = s / (std::string(nom) + ".partiel");
    std::error_code ec;
    for (const char* d : {"content", "profile", "profile2"})
        if (!ec && fs::is_directory(data / d)) {
            fs::create_directories(partiel, ec);
            if (!ec) fs::copy(data / d, partiel / d, fs::copy_options::recursive, ec);
        }
    if (!ec && fs::exists(partiel)) fs::rename(partiel, dst, ec);
    if (ec) {
        fprintf(stderr, "[mods] copie des sauvegardes impossible : %s\n", ec.message().c_str());
        g_message = T(CopieRatee);
        return false;
    }
    g_triche = true;
    g_message = T(Bloques);
    fprintf(stderr, "[mods] triche ou mod actif : sauvegardes copiées dans %s, succès bloqués\n", dst.string().c_str());
    return true;
}
bool EnPartieMaintenant() { return Horloge::now() - g_enJeu < std::chrono::milliseconds(500); }
bool Permis() {   // action sur la partie
    if (!EnPartieMaintenant()) { g_message = T(EnPartie); return false; }
    return Proteger();
}
void Lancer(const std::string& lua) { if (Permis()) g_file.push_back(lua); }

void EcrireActifs() {
    const fs::path f = Dossier() / "actifs.txt", tmp = Dossier() / "actifs.txt.tmp";
    std::error_code ec;
    {
        std::ofstream o(tmp, std::ios::trunc);
        for (auto& m : g_modsActifs) o << m << "\n";
        o.close();
        if (!o) { fs::remove(tmp, ec); return; }
    }
    fs::rename(tmp, f, ec);
}
std::string Case(bool oui, const std::string& t) { return (oui ? "[x] " : "[  ] ") + t; }

const Texte kFiltres[] = {Aucun, Penombre, Crepuscule, Nuit};
const char* const kFiltresLua[] = {"Cinematic.SetPostProcess(-1,-1,-1)", "Cinematic.SetPostProcess(35,9,1005)",
                                   "Cinematic.SetPostProcess(36,9,1001)", "Cinematic.SetPostProcess(34,9,1001)"};

void Ouvrir(Page p) { g_page = p; g_choix = 0; g_message.clear(); }
void AllerAuNiveau(int n) {
    if (!Permis()) return;
    g_niveauVoulu = uint32_t(n);
    g_file.push_back("Gameplay.EndLevel()");
    g_ouvert = false;
}

std::vector<Ligne> Lignes() {
    std::vector<Ligne> l;
    const auto page = [&](Texte t, Page p) { l.push_back({std::string(T(t)) + "  >", [p] { Ouvrir(p); }}); };
    switch (g_page) {
        case Page::Racine:
            page(Triches, Page::Triches); page(Voyage, Page::Voyage); page(Fun, Page::Fun); page(Mods, Page::Mods);
            break;
        case Page::Triches:
            l.push_back({Case(g_wakfu, T(WakfuInfini)), [] {
                if (!Permis()) return;
                g_wakfu = !g_wakfu;
                g_file.push_back(g_wakfu ? kWakfu : "Gameplay.SetVariable('ModWakfu',0)");
            }});
            l.push_back({T(Pouvoirs), [] { Lancer("Gameplay.CheatMode()"); }});
            l.push_back({T(Miel), [] {
                if (!Permis()) return;
                g_natives.push_back([](PPCContext& ctx, uint8_t* base) {   // compteur 16 bits du jeu, sans dépassement
                    PPCContext c = ctx;
                    c.r3.u64 = Ld32(0x82661FC4);
                    if (!c.r3.u32) return;
                    sub_82147C08(c, base);
                    const uint32_t a = c.r3.u32 + 64, v = Ld16(a);
                    if (c.r3.u32) St16(a, uint16_t(std::max<uint32_t>(v, std::min<uint32_t>(v + 500, 9999))));
                });
            }});
            break;
        case Page::Voyage:
            for (int n = 1; n <= 15; n++) l.push_back({std::string(T(Niveau)) + " " + std::to_string(n), [n] { AllerAuNiveau(n); }});
            break;
        case Page::Fun:
            l.push_back({Case(g_gravite, T(Gravite)), [] {
                if (!Permis()) return;
                g_gravite = !g_gravite;
                g_file.push_back(g_gravite ? kGravite : "Gameplay.SetVariable('ModGravite',0) System.WaitTime(0.3) Player.GetActorByIndex(0):SetGravity(11)");
            }});
            l.push_back({std::string(T(Filtre)) + " : " + T(kFiltres[g_filtre]), [] {
                if (!Permis()) return;
                g_filtre = (g_filtre + 1) % int(std::size(kFiltres));
                g_file.push_back(kFiltresLua[g_filtre]);
            }});
            l.push_back({T(Ennemi), [] {
                Lancer("System.PrecacheActor(1849) System.LoadResources() System.WaitTime(1) "   // modèle chargé d'abord, sinon rien n'apparaît
                       "local x,y,z=Player.GetActorByIndex(0):GetPosition() Gameplay.SpawnActor(1849,x-100,y,z+60,0,'mod',90)");
            }});
            break;
        case Page::Mods:
            for (const std::string& m : g_mods) {
                const bool actif = g_modsActifs.count(m);
                l.push_back({Case(actif, m), [m, actif] {
                    if (!actif && !Proteger()) return;
                    if (actif) g_modsActifs.erase(m); else g_modsActifs.insert(m);
                    g_fichiers = !g_modsActifs.empty();
                    EcrireActifs();
                    g_message = T(Prochain);
                }});
                if (!actif) continue;
                std::error_code ec;
                std::vector<fs::path> s;
                for (auto& e : fs::directory_iterator(Dossier() / m / "scripts", ec))
                    if (e.path().extension() == ".lua" && e.is_regular_file(ec)) s.push_back(e.path());
                std::sort(s.begin(), s.end());
                for (const fs::path& p : s) l.push_back({"      > " + p.stem().string(), [p] {
                    std::ifstream f(p, std::ios::binary);
                    const std::string lua{std::istreambuf_iterator<char>(f), {}};
                    Lancer(lua + "\nif Main then Main() end");   // dans le même fil Lua : WaitTime permis
                }});
            }
            if (g_mods.empty()) l.push_back({T(PasDeMod), [] {}});
            break;
    }
    l.push_back({T(g_page == Page::Racine ? Fermer : Retour), [] {
        if (g_page == Page::Racine) g_ouvert = false, g_relacher = true;
        else Ouvrir(Page::Racine);
    }, true});
    return l;
}
void BasculerSansVerrou() {
    if (!g_actif) return;
    g_ouvert = !g_ouvert;
    g_relacher = true;
    if (g_ouvert) {
        g_mods = ListeMods(Dossier().string());
        Ouvrir(Page::Racine);
        if (g_triche) g_message = T(Bloques);
    }
}
constexpr uint16_t kHaut = 1, kBas = 2, kGauche = 4, kDroite = 8, kStart = 0x10, kLb = 0x100, kRb = 0x200, kA = 0x1000, kB = 0x2000;
constexpr uint16_t kCombinaison = kLb | kRb | kStart;
uint16_t Touches(const window::Pad& p) {   // croix et stick gauche confondus
    uint16_t b = p.buttons;
    if (p.ly > 16384) b |= kHaut;
    if (p.ly < -16384) b |= kBas;
    return b;
}
}  // namespace

std::vector<std::string> ListeMods(const std::string& dossier) {
    std::vector<std::string> r;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(dossier, ec))
        if (r.size() < 64 && e.is_directory(ec) && !e.is_symlink(ec)) r.push_back(e.path().filename().string());
    std::sort(r.begin(), r.end());
    return r;
}

void Charger() {
    std::lock_guard<std::mutex> l(g_m);
    g_actif = config::g.menuMods;
    if (!g_actif) return;
    std::error_code ec;
    fs::create_directories(Dossier(), ec);
    g_mods = ListeMods(Dossier().string());
    std::ifstream f(Dossier() / "actifs.txt");
    for (std::string m; std::getline(f, m);) {
        if (!m.empty() && m.back() == '\r') m.pop_back();
        if (std::find(g_mods.begin(), g_mods.end(), m) != g_mods.end()) g_modsActifs.insert(m);
    }
    if (!g_modsActifs.empty()) g_fichiers = g_triche = true;   // sauvegardes déjà copiées par le lanceur à ce lancement
    fprintf(stderr, "[mods] menu actif (F1 ou LB + RB + START) ; %zu mod(s), %zu activé(s)\n", g_mods.size(), g_modsActifs.size());
}
bool Triche() { return g_triche; }
std::vector<std::string> Racines() {
    std::vector<std::string> r;
    if (!g_fichiers) return r;
    std::lock_guard<std::mutex> l(g_m);
    for (const std::string& m : g_modsActifs) r.push_back((Dossier() / m).string());
    return r;
}
void Basculer() {
    std::lock_guard<std::mutex> l(g_m);
    BasculerSansVerrou();
}

window::Pad Filtrer(int joueur, const window::Pad& p) {
    if (!g_actif) return p;
    std::lock_guard<std::mutex> l(g_m);
    if (joueur) return g_ouvert ? window::Pad{} : p;
    const uint16_t t = Touches(p), neuves = t & ~Touches(g_avant);
    const bool combo = (t & kCombinaison) == kCombinaison && (Touches(g_avant) & kCombinaison) != kCombinaison;
    g_avant = p;
    if (combo) BasculerSansVerrou();
    else if (g_ouvert && t) {
        const auto m = Horloge::now();
        uint16_t agir = neuves;
        if (neuves) g_repete = m + std::chrono::milliseconds(400);
        else if (m >= g_repete) agir = t & (kHaut | kBas), g_repete = m + std::chrono::milliseconds(90);   // maintenu : défile
        std::vector<Ligne> lignes = Lignes();
        const int n = int(lignes.size());
        g_choix = std::clamp(g_choix, 0, n - 1);
        if (agir & kHaut) g_choix = (g_choix + n - 1) % n;
        else if (agir & kBas) g_choix = (g_choix + 1) % n;
        else if (neuves & kA) g_relacher = true, lignes[size_t(g_choix)].action();
        else if (neuves & kB) g_relacher = true, lignes.back().action();
    }
    if (g_ouvert) return {};
    if (g_relacher && t) return {};   // la touche qui a fermé le menu n'agit pas dans le jeu
    g_relacher = false;
    return p;
}

bool Affiche(std::vector<std::string>* lignes, int* choisie) {
    if (!g_actif) return false;
    std::lock_guard<std::mutex> l(g_m);
    if (!g_ouvert) return false;
    const std::vector<Ligne> v = Lignes();
    const Texte titres[] = {Titre, Triches, Voyage, Fun, Mods};
    lignes->assign(1, T(titres[int(g_page)]));
    for (auto& x : v) lignes->push_back(x.texte);
    lignes->push_back(g_message.empty() ? " " : g_message);
    *choisie = std::clamp(g_choix, 0, int(v.size()) - 1) + 1;
    return true;
}

namespace {
uint32_t g_source = 0;                       // source servie au gestionnaire pour kIdMod (fil du jeu)
constexpr uint32_t kIdMod = 32001, kTaille = 128 << 10;   // numéro qu'aucun script du jeu n'a ; 128 Ko de Lua au plus

void Executer(uint32_t gestionnaire, const std::string& lua, PPCContext& ctx, uint8_t* base) {
    static const uint32_t tampon = Alloc(Heap::Virtual, kTaille, 16);
    if (!tampon || lua.size() >= kTaille) { fprintf(stderr, "[mods] script trop long (%zu octets)\n", lua.size()); return; }
    memcpy(Host(tampon), lua.c_str(), lua.size() + 1);
    PPCContext c = ctx;
    c.r3.u64 = gestionnaire;
    sub_8216E110(c, base);                   // nouveau script (état Lua, commandes du jeu)
    const uint32_t script = c.r3.u32;
    if (!script) return;
    g_source = tampon;
    c.r3.u64 = script;
    c.r4.u64 = kIdMod;
    c.r5.u64 = 1;
    sub_8216EB40(c, base);                   // compilé puis lancé ; repris par le jeu après chaque WaitTime, puis détruit
    g_source = 0;
}
}  // namespace
void MiseAJour(uint32_t gestionnaire, PPCContext& ctx, uint8_t* base) {
    if (!g_actif) return;
    std::deque<std::string> file;
    std::deque<std::function<void(PPCContext&, uint8_t*)>> natives;
    {
        std::lock_guard<std::mutex> l(g_m);
        g_enJeu = Horloge::now();
        file.swap(g_file);
        natives.swap(g_natives);
        if (g_perdus.exchange(false)) {      // nouveau niveau : effets continus relancés
            if (g_wakfu) file.push_back(kWakfu);
            if (g_gravite) file.push_back(kGravite);
            g_filtre = 0;
        }
    }
    for (auto& f : natives) f(ctx, base);
    for (auto& s : file) {
        fprintf(stderr, "[mods] script : %.100s\n", s.c_str());
        Executer(gestionnaire, s, ctx, base);
    }
}
uint32_t Source(uint32_t id) { return int16_t(id) == int16_t(kIdMod) ? g_source : 0; }
void ScriptsPerdus() { g_perdus = true; }
uint32_t NiveauVoulu(uint32_t n) {
    const uint32_t v = g_niveauVoulu.exchange(0);
    fprintf(stderr, "[mods] niveau %u%s\n", v ? v : n, v ? " (menu)" : "");
    return v ? v : n;
}

}  // namespace wk::mods

// --- Crochets sur le gestionnaire de scripts du jeu (fil du jeu) ---
#define CROCHET(addr) PPC_FUNC_IMPL(__imp__sub_##addr); PPC_FUNC(sub_##addr)
CROCHET(8216E320) {   // mise à jour de tous les scripts (gestionnaire, durée*)
    wk::mods::MiseAJour(ctx.r3.u32, ctx, base);
    __imp__sub_8216E320(ctx, base);
}
CROCHET(821704E0) {   // (cache, numéro) -> source Lua
    if (const uint32_t s = wk::mods::Source(ctx.r4.u32)) { ctx.r3.u64 = s; return; }
    __imp__sub_821704E0(ctx, base);
}
CROCHET(8216E168) { wk::mods::ScriptsPerdus(); __imp__sub_8216E168(ctx, base); }   // tous détruits
CROCHET(8216E1B8) { wk::mods::ScriptsPerdus(); __imp__sub_8216E1B8(ctx, base); }   // KillScripts
CROCHET(8216D6E8) {   // demande de niveau (tâche de chargement, niveau, …)
    ctx.r4.u64 = wk::mods::NiveauVoulu(ctx.r4.u32);
    __imp__sub_8216D6E8(ctx, base);
}
