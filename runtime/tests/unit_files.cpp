// Fichiers réécrits par le jeu (sauvegarde de partie) : l'ancien reste en place jusqu'à la fermeture du nouveau, et y reste si
// une écriture échoue. unit_files <dossier vide>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#endif
#include "../src/kernel/stub.h"
#include "../src/kernel/sync.h"
#include "../src/mods.h"
#include "../src/platform.h"
#include "../src/processus.h"
using namespace wk;
namespace fs = std::filesystem;

// Noyau réduit : poignées seulement
namespace wk {
std::string g_gameDir = "jeu";
extern std::string g_dataDir;
std::mutex g_kernelLock;
std::condition_variable g_kernelCv;
std::map<uint32_t, HandleEntry> g_poignees;
uint32_t NewHandle(HandleKind k, uint32_t o, void* h) { static uint32_t n = 0x100; g_poignees[n += 4] = {k, o, h}; return n; }
bool LookupHandle(uint32_t h, HandleEntry* e) { auto i = g_poignees.find(h); if (i == g_poignees.end()) return false; *e = i->second; return true; }
bool CloseHandle(uint32_t h, HandleEntry* e) { if (!LookupHandle(h, e)) return false; g_poignees.erase(h); return true; }
void SignalLocked(uint32_t, int32_t) {}
void SauvegardeChargee() {}
void Trace(Appel&, PPCContext&) {}
namespace mods { std::vector<std::string> g_racines; std::vector<std::string> Racines() { return g_racines; } }
}
PPC_FUNC(__imp__NtCreateFile);
PPC_FUNC(__imp__NtWriteFile);
PPC_FUNC(__imp__NtClose);
PPC_FUNC(__imp__NtReadFile);
static bool g_lecture = false;

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { printf("ÉCHEC ligne %d : %s\n", __LINE__, #c); g_fail++; } } while (0)
static std::string Lire(const fs::path& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }

static constexpr uint32_t A = 0x40000000;   // zone de travail invitée
static uint32_t Creer(const char* nom, uint32_t disposition) {
    strcpy(reinterpret_cast<char*>(Host(A + 0x100)), nom);
    St16(A + 0x40, uint16_t(strlen(nom))); St32(A + 0x44, A + 0x100);   // ANSI_STRING
    St32(A + 0x54, A + 0x40);                                          // OBJECT_ATTRIBUTES + 4
    PPCContext c{};
    c.r1.u32 = A + 0x1000;
    c.r3.u32 = A; c.r4.u32 = g_lecture ? 0x80000000u : 0x40000000u; c.r5.u32 = A + 0x50; c.r6.u32 = A + 0x20; c.r10.u32 = disposition;
    __imp__NtCreateFile(c, g_base);
    return c.r3.u32 ? 0 : Ld32(A);
}
static uint32_t Ecrire(uint32_t h, uint32_t taille, uint8_t v) {
    memset(Host(A + 0x10000), v, taille);
    PPCContext c{};
    c.r3.u32 = h; c.r7.u32 = A + 0x20; c.r8.u32 = A + 0x10000; c.r9.u32 = taille;
    __imp__NtWriteFile(c, g_base);
    return c.r3.u32;
}
static void Fermer(uint32_t h) { PPCContext c{}; c.r3.u32 = h; __imp__NtClose(c, g_base); }

int main(int argc, char** argv) {
    const fs::path base = argc > 1 ? fs::path(argv[1]) : fs::temp_directory_path() / "wakfu_unit_files";
    fs::remove_all(base / "save");
    fs::create_directories(base / "save");
    g_dataDir = base.string();
    g_base = static_cast<uint8_t*>(platform::ReserveGuestMemory(0x100000000ull));
    const fs::path s = base / "save" / "savegame.txt";
    { std::ofstream(s) << "ancienne"; }

    uint32_t h = Creer("save:\\savegame.txt", 5);   // FILE_OVERWRITE_IF
    CHECK(h && Ecrire(h, 64, 'n') == 0);
    CHECK(Lire(s) == "ancienne");                    // coupure ici : rien de perdu
    Fermer(h);
    CHECK(Lire(s) == std::string(64, 'n'));
    CHECK(std::distance(fs::directory_iterator(base / "save"), {}) == 1);

    h = Creer("save:\\nouveau.txt", 5);              // fichier absent : créé tout de suite
    CHECK(h && fs::exists(base / "save" / "nouveau.txt") && Ecrire(h, 10, 'x') == 0);
    Fermer(h);
    CHECK(Lire(base / "save" / "nouveau.txt").size() == 10);
    // mod : son fichier passe avant celui du jeu, en lecture seule ; rien hors de son dossier
    fs::create_directories(base / "save" / "jeu" / "Media");
    fs::create_directories(base / "save" / "mod" / "Media");
    { std::ofstream(base / "save" / "jeu" / "Media" / "a.txt") << "jeu"; }
    { std::ofstream(base / "save" / "jeu" / "Media" / "b.txt") << "jeu"; }
    { std::ofstream(base / "save" / "mod" / "Media" / "A.txt") << "du mod"; }
    g_gameDir = (base / "save" / "jeu").string();
    mods::g_racines = {(base / "save" / "mod").string()};
    const auto taille = [](const char* n) {
        const uint32_t f = Creer(n, 1);
        PPCContext c{};
        c.r3.u32 = f; c.r7.u32 = A + 0x20; c.r8.u32 = A + 0x10000; c.r9.u32 = 64;
        if (f) __imp__NtReadFile(c, g_base), Fermer(f);
        return f ? int(Ld32(A + 0x24)) : -1;
    };
    g_lecture = true;
    CHECK(taille("game:\\media\\a.txt") == 6 && taille("game:\\media\\b.txt") == 3);
    CHECK(taille("game:\\..\\savegame.txt") == -1);
    g_lecture = false;
    CHECK(Creer("game:\\media\\a.txt", 5) == 0);
#ifndef _WIN32
    signal(SIGXFSZ, SIG_IGN);                        // disque plein simulé : 100 octets au plus par fichier
    rlimit r{};
    getrlimit(RLIMIT_FSIZE, &r);
    const rlim_t avant = r.rlim_cur;
    r.rlim_cur = 100;
    setrlimit(RLIMIT_FSIZE, &r);
    h = Creer("save:\\savegame.txt", 5);
    CHECK(h && Ecrire(h, 200, 'z') == 0xC000007F);
    Fermer(h);
    r.rlim_cur = avant;
    setrlimit(RLIMIT_FSIZE, &r);
    CHECK(Lire(s) == std::string(64, 'n'));
#endif
    fs::remove_all(base / "save");
    printf(g_fail ? "unit_files : %d échec(s)\n" : "unit_files : OK\n", g_fail);
    return g_fail ? 1 : 0;
}
