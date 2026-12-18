/* Game language: native languages and the PT-BR translation.
 * [graficos] idioma selects the language (see lang.h): the game's own languages are served by a hook on BOOT's ehsys
 * GetLanguage (0 Japanese, 1 English, 2 German, 3 French, 4 Italian, 5 Spanish), so the title archives, the card database
 * and the message files of that language are the ones the game loads. PT-BR selects English (GetLanguage = 1) and swaps
 * the English files by ISO LBA with the translated ones in ptbr/ next to the executable, like runtime/mods/mods.cpp does
 * for mods (per-LBA file replacement + ISO directory size patches for raw umd1: reads). Files are kept outside the
 * repository (no game data in Git). */
#include "hle.h"
#include "lang.h"
#include "util.h"
#include "../mods/hooks.h"
#include "../core/gameid.h"
#include <windows.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cwctype>

struct LangFile { std::wstring host; uint64_t size; uint32_t lba, iso_size; std::string iso_path; };
struct LangDirPatch { uint32_t sector, off, size; };
static std::map<uint32_t, LangFile> g_lby;
static std::vector<LangDirPatch> g_ldirpatch;
static std::map<uint32_t, bool> g_llogged;
static int g_lang = -1;
static bool g_hook_ok;

static std::wstring lang_root(void) {
    std::wstring r;
    if (const wchar_t *e = _wgetenv(L"TF_LANG_DIR")) if (*e) r = e;
    if (r.empty()) r = exe_dir() + L"ptbr";
    for (auto &ch : r) if (ch == L'/') ch = L'\\';
    while (r.size() > 1 && (r.back() == L'\\' || r.back() == L'/')) r.pop_back();
    return r;
}
static bool lexists(const std::wstring &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static void lwalk(const std::wstring &base, const std::wstring &rel, std::vector<std::pair<std::wstring, uint64_t>> &out) {
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((base + L"\\" + rel + (rel.empty() ? L"*" : L"\\*")).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring n = fd.cFileName; if (n == L"." || n == L"..") continue;
        std::wstring r = rel.empty() ? n : rel + L"\\" + n;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) lwalk(base, r, out);
        else out.push_back({r, ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow});
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
static void build_patches(void) {
    g_ldirpatch.clear();
    for (auto &kv : g_lby) {
        const LangFile &m = kv.second;
        if (m.size == m.iso_size || m.size > 0xffffffffu) continue;
        size_t slash = m.iso_path.rfind('/'); if (slash == std::string::npos) continue;
        uint32_t dlba, dsize; bool isdir;
        if (iso_find(m.iso_path.substr(0, slash), &dlba, &dsize, &isdir) != 0 || !isdir) continue;
        std::vector<uint8_t> d(dsize); iso_read(dlba, 0, d.data(), dsize);
        for (size_t i = 0; i + 33 < d.size();) {
            uint8_t len = d[i];
            if (!len) { i = (i / 2048 + 1) * 2048; continue; }
            if (*(const uint32_t *)&d[i + 2] == m.lba) { g_ldirpatch.push_back(LangDirPatch{dlba + (uint32_t)(i / 2048), (uint32_t)(i % 2048), (uint32_t)m.size}); break; }
            i += len;
        }
    }
}
static const char *const kLangKeys[7] = {"English", "Portugues (BR)", "Deutsch", "Francais", "Italiano", "Espanol", "Japanese"};
/* language name or code -> [graficos] idioma value; -1 when not recognised */
static int parse_lang_name(const std::string &s) {
    if (s == "0" || s == "en" || s == "eng" || s == "english") return 0;
    if (s == "1" || s == "pt" || s == "ptbr" || s == "pt-br" || s == "pt_br" || s == "portugues") return 1;
    if (s == "2" || s == "de" || s == "deu" || s == "german" || s == "deutsch") return 2;
    if (s == "3" || s == "fr" || s == "fra" || s == "french" || s == "francais") return 3;
    if (s == "4" || s == "it" || s == "ita" || s == "italian" || s == "italiano") return 4;
    if (s == "5" || s == "es" || s == "spa" || s == "spanish" || s == "espanol" || s == "espanhol") return 5;
    if (s == "6" || s == "ja" || s == "jp" || s == "jpn" || s == "japanese" || s == "nihongo") return 6;
    return -1;
}
static int load_lang(void) {
    if (const char *e = getenv("TF_LANG")) {
        if (*e) {
            std::string s(e);
            for (char &c : s) c = (char)tolower((unsigned char)c);
            const int l = parse_lang_name(s);
            return l >= 0 ? l : 0;
        }
    }
    const int v = (int)GetPrivateProfileIntW(L"graficos", L"idioma", 0, app_ini_path().c_str());
    return (v >= 0 && v <= 6) ? v : 0;
}
int lang_get(void) { if (g_lang < 0) g_lang = load_lang(); return g_lang; }
int lang_native(void) {
    /* English and PT-BR use the English set (ptbr/ swaps its files by LBA); the others map straight to the engine's index */
    switch (lang_get()) {
    case 0: case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: return 5;
    case 6: return 0;
    default: return 1;
    }
}
bool lang_has_files(void) { return !g_lby.empty(); }

/* BOOT ehsys GetLanguage (NID 31454993) of the ULES-00600 build, the one the decomp swaps target. The game asks the engine
 * for the language everywhere (title archives, card database, message files, option layouts), so returning the selected
 * language here is enough for the native languages to apply. */
static const uint32_t kBootGetLanguage = 0x088403fc;
static bool lang_hook_get_language(CPU *c) { c->r[2] = (uint32_t)lang_native(); return true; }

void lang_init(void) {
    g_lby.clear(); g_ldirpatch.clear(); g_llogged.clear();
    if (!g_hook_ok) {
        if (game_id_built() == "ULES-00600") { hook_install(kBootGetLanguage, lang_hook_get_language); g_hook_ok = true; }
        else fprintf(stderr, "[idioma] aviso: idiomas nativos sem suporte para %s (so ULES-00600)\n", game_id_built().c_str());
    }
    fprintf(stderr, "[idioma] idioma do jogo: %s (GetLanguage = %d)%s\n", kLangKeys[lang_get()], lang_native(),
            lang_get() == 1 ? "; traduzindo os arquivos de ptbr/" : "");
    const std::wstring root = lang_root();
    /* a pasta de traducao e criada sozinha ao lado do executavel (so a padrao: TF_LANG_DIR e do teste/jogador) */
    if (!lexists(root) && !_wgetenv(L"TF_LANG_DIR")) {
        if (CreateDirectoryW(root.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS) {
            /* nota explicativa (o leitor ignora leia-me/readme) */
            const std::wstring note = root + L"\\LEIA-ME.txt";
            if (FILE *f = _wfopen(note.c_str(), L"wb")) {
                fputs("Pasta da traducao Portugues (BR) do Tag Force Recomp.\r\n\r\n"
                      "Coloque aqui os arquivos da traducao mantendo a mesma estrutura da ISO\r\n"
                      "(ex.: PSP_GAME/USRDIR/database/charalist.ehp) ou a estrutura relativa a USRDIR\r\n"
                      "(ex.: database/charalist.ehp). O jogo le esta pasta sozinho quando voce escolhe\r\n"
                      "Portugues (BR) em Menu Inicial > Idioma (ou [graficos] idioma=1 no tagforce_recomp.ini).\r\n\r\n"
                      "---\r\n\r\n"
                      "PT-BR translation folder. Put the translation files here, keeping the ISO layout\r\n"
                      "(PSP_GAME/USRDIR/...) or a path relative to USRDIR (e.g. database/charalist.ehp).\r\n"
                      "The game reads this folder by itself when Portugues (BR) is selected in\r\n"
                      "Main Menu > Language (or [graficos] idioma=1 in tagforce_recomp.ini).\r\n", f);
                fclose(f);
            }
            fprintf(stderr, "[idioma] pasta de traducao criada: %ls (coloque os arquivos da traducao PT-BR aqui)\n", root.c_str());
        }
    }
    if (lang_get() != 1) return;
    if (!lexists(root)) {
        fprintf(stderr, "[idioma] Portugues (BR) selecionado, mas a pasta %ls nao existe (coloque os arquivos em ptbr/ ao lado do executavel); usando o texto original\n", root.c_str());
        return;
    }
    std::vector<std::pair<std::wstring, uint64_t>> files;
    lwalk(root, L"", files);
    int n = 0;
    for (auto &fp : files) {
        std::wstring low = fp.first; for (auto &ch : low) ch = (wchar_t)towlower(ch);
        if (low == L"mod.txt" || low == L"disabled" || low.rfind(L"leia-me", 0) == 0 || low.rfind(L"readme", 0) == 0) continue;
        std::string iso = to_utf8(fp.first); for (auto &ch : iso) if (ch == '\\') ch = '/';
        std::string isolow = iso; for (auto &ch : isolow) ch = (char)tolower((unsigned char)ch);
        if (isolow.size() > 4 && (isolow.compare(isolow.size() - 4, 4, ".prx") == 0 || isolow.find("boot.bin") != std::string::npos || isolow.find("eboot.bin") != std::string::npos)) continue;
        uint32_t lba = 0, size = 0; bool isdir = false;
        std::string lookup_path = iso;
        if (iso_find(lookup_path, &lba, &size, &isdir) != 0 || isdir) {
            if (isolow.rfind("psp_game/", 0) != 0) {
                lookup_path = "PSP_GAME/" + iso;
                if (iso_find(lookup_path, &lba, &size, &isdir) != 0 || isdir) { fprintf(stderr, "[idioma] %s nao existe no disco (ignorado)\n", iso.c_str()); continue; }
            } else { fprintf(stderr, "[idioma] %s nao existe no disco (ignorado)\n", iso.c_str()); continue; }
        }
        g_lby[lba] = LangFile{root + L"\\" + fp.first, fp.second, lba, size, lookup_path};
        if (fp.second != size) fprintf(stderr, "[idioma] %s: %llu bytes (original %u)\n", iso.c_str(), (unsigned long long)fp.second, size);
        n++;
    }
    fprintf(stderr, "[idioma] Portugues (BR): %d arquivo(s) de traducao carregado(s) de %ls\n", n, root.c_str());
    build_patches();
}
void lang_set(int lang) {
    if (lang < 0 || lang > 6) return;
    if (lang == lang_get()) return;
    g_lang = lang;
    WritePrivateProfileStringW(L"graficos", L"idioma", std::to_wstring(lang).c_str(), app_ini_path().c_str());
    fprintf(stderr, "[idioma] idioma do jogo: %s (0 English, 1 Portugues BR, 2 Deutsch, 3 Francais, 4 Italiano, 5 Espanol, 6 Japanese); reinicie o jogo para aplicar\n", kLangKeys[lang]);
    lang_init();   /* index now: archives not yet loaded are translated right away; the next start translates everything */
}
static const LangFile *llookup(uint32_t lba, uint64_t *off) {
    if (g_lby.empty()) return nullptr;
    auto it = g_lby.upper_bound(lba); if (it == g_lby.begin()) return nullptr;
    --it; const LangFile &m = it->second;
    uint64_t sectors = ((uint64_t)m.iso_size + 2047) / 2048; if (!sectors) sectors = 1;
    if (lba >= m.lba + sectors) return nullptr;
    *off = (uint64_t)(lba - m.lba) * 2048; return &m;
}
bool lang_open(uint32_t lba, FILE **fp, uint64_t *base, uint64_t *size) {
    uint64_t off; const LangFile *m = llookup(lba, &off); if (!m) return false;
    FILE *f = _wfopen(m->host.c_str(), L"rb");
    if (!f) { fprintf(stderr, "[idioma] nao consegui abrir %s de ptbr/\n", m->iso_path.c_str()); return false; }
    *fp = f; *base = off; *size = m->size > off ? m->size - off : 0;
    if (!g_llogged[lba]) { g_llogged[lba] = true; fprintf(stderr, "[idioma] usando a traducao para %s%s\n", m->iso_path.c_str(), off ? " (trecho)" : ""); }
    return true;
}
bool lang_size(uint32_t lba, uint64_t *size) {
    uint64_t off; const LangFile *m = llookup(lba, &off); if (!m || off) return false;
    *size = m->size; return true;
}
void lang_patch_raw(uint32_t lba, uint8_t *buf, uint32_t nsectors) {
    for (const auto &p : g_ldirpatch) {
        if (p.sector < lba || p.sector >= lba + nsectors) continue;
        uint8_t *r = buf + (size_t)(p.sector - lba) * 2048 + p.off;
        uint32_t s = p.size;
        memcpy(r + 10, &s, 4);
        r[14] = (uint8_t)(s >> 24); r[15] = (uint8_t)(s >> 16); r[16] = (uint8_t)(s >> 8); r[17] = (uint8_t)s;
    }
}
