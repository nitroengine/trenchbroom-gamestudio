// tb2gs - TrenchBroom levels into 3D GameStudio (A7 7.70+ / A8)
//   tb2gs (or a double click)       -> sets TrenchBroom up for GameStudio, with the test room beside this program
//   tb2gs level.map                 -> level.wmb beside it (runs GameStudio's own map compiler, wwmp2wmb.exe)
//   tb2gs --textures some.wad dir   -> every texture of a GameStudio WAD as a PNG in dir, for TrenchBroom's texture list
//   tb2gs --run level.map           -> the same, then starts the game: the level's main script, or without one just the level
//   tb2gs --only-run --project dir --name room   -> starts the game without building, for TrenchBroom's Launch window
//   tb2gs --list --project dir      -> looks through the project for models, actions and materials and puts them in TrenchBroom's list (every build does this too)
//   tb2gs level.wmp                 -> level.map beside it, for TrenchBroom: a level that was made in WED
//   tb2gs --wmp --project dir       -> the same for every .wmp in the project that has no .map yet
//   tb2gs --settings level.map      -> opens the map compiler's own settings window first; what is chosen there is kept in map_compiler.txt in the project folder, for the other builds too
// options: --gs "C:\Program Files\GStudio8" (where GameStudio is), --project dir (holds textures\; without it: the level's folder), --name room (what the .wmb is called; without it: like the .map), --keep (leave the in-between files)
#include <windows.h>
#include <shlobj.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
using std::string; using std::vector;
static int g_warn = 0; static bool g_box = false;      // started from a window that shows no text: say it in a box
static bool g_many = false;      // several files are converted in one go: a bad one is told, and the others still come
[[noreturn]] static void die(const string& s) { if (g_many) throw s; printf("ERROR: %s\n", s.c_str()); fflush(stdout); if (g_box) MessageBoxA(nullptr, s.c_str(), "TrenchBroom for GameStudio", MB_ICONWARNING | MB_SETFOREGROUND); exit(1); }
static void warn(const string& s) { ++g_warn; printf("warning: %s\n", s.c_str()); }
static bool there(const string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static string dirOf(const string& p) { size_t k = p.find_last_of("/\\"); return k == string::npos ? "." : p.substr(0, k); }
static string baseOf(const string& p) { size_t k = p.find_last_of("/\\"); string b = k == string::npos ? p : p.substr(k + 1); k = b.find_last_of('.'); return k == string::npos ? b : b.substr(0, k); }
static string num(double v) { if (fabs(v) < 5e-7) v = 0; char b[48]; snprintf(b, sizeof b, "%.6f", v); string s = b; while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); return s; }
static vector<uint8_t> slurp(const string& p) { std::ifstream f(p, std::ios::binary); if (!f) die("can't open " + p); return vector<uint8_t>((std::istreambuf_iterator<char>(f)), {}); }
// ---------------------------------------------------------------- GameStudio's texture files (WAD2 / WAD7)
static uint32_t u32(const vector<uint8_t>& b, size_t p) { if (p + 4 > b.size()) die("the file ends too early"); return b[p] | b[p + 1] << 8 | b[p + 2] << 16 | (uint32_t)b[p + 3] << 24; }
static int texturesOut(const string& wad, const string& dir, const vector<uint8_t>& pal = {}) {      // pal: the level's palette, for the 8 bit textures of old levels
    vector<uint8_t> b = slurp(wad); if (b.size() < 12 || memcmp(b.data(), "WAD", 3)) die(wad + " is not a WAD file");
    uint32_t n = u32(b, 4), at = u32(b, 8); int ok = 0; SHCreateDirectoryExA(nullptr, dir.c_str(), nullptr); CreateDirectoryA(dir.c_str(), nullptr);
    for (uint32_t i = 0; i < n; ++i) {
        size_t e = at + 32 * (size_t)i; uint32_t p = u32(b, e), size = u32(b, e + 4), next = u32(b, e + 28); (void)next; string nm((const char*)&b[e + 16], strnlen((const char*)&b[e + 16], 16));
        uint32_t w = u32(b, p + 16), h = u32(b, p + 20); size_t px = (size_t)w * h; if (!w || !h || w > 8192 || h > 8192) { if (!nm.empty()) warn(nm + ": odd size, left out"); continue; }
        size_t body = size - 40; int bpp = body >= px * 4 ? 4 : body >= px * 3 ? 3 : body >= px * 2 ? 2 : body >= px && pal.size() == 768 ? 1 : 0; if (!bpp || p + 40 + px * bpp > b.size()) { warn(nm + ": 8 bit or packed texture, left out for now"); continue; }
        vector<uint8_t> o(px * 4); const uint8_t* s = &b[p + 40];
        for (size_t k = 0; k < px; ++k) { uint8_t* d = &o[k * 4]; d[3] = 255;
            if (bpp == 2) { int v = s[2 * k] | s[2 * k + 1] << 8; int r = v >> 11, g = v >> 5 & 63, bl = v & 31; d[0] = (r << 3 | r >> 2); d[1] = (g << 2 | g >> 4); d[2] = (bl << 3 | bl >> 2); }
            else if (bpp == 1) { const uint8_t* c = &pal[3 * s[k]]; d[0] = c[0]; d[1] = c[1]; d[2] = c[2]; }
            else { d[0] = s[bpp * k + 2]; d[1] = s[bpp * k + 1]; d[2] = s[bpp * k]; if (bpp == 4) d[3] = s[4 * k + 3]; } }
        if (nm[0] == '*') nm[0] = '~';          // Windows allows no * in a file name; it is turned back when the level is made
        if (!stbi_write_png((dir + "\\" + nm + ".png").c_str(), w, h, 4, o.data(), w * 4)) die("can't write into " + dir); ++ok;
    }
    printf("%d textures written to %s\n", ok, dir.c_str()); return 0;
}
static string g_gs, g_me;      // GameStudio's folder, this program's folder
// ---------------------------------------------------------------- the .map file
struct V3 { double x = 0, y = 0, z = 0; V3 operator+(V3 o) const { return {x + o.x, y + o.y, z + o.z}; } V3 operator-(V3 o) const { return {x - o.x, y - o.y, z - o.z}; } V3 operator*(double s) const { return {x * s, y * s, z * s}; } };
static double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; } static double len(V3 a) { return sqrt(dot(a, a)); }
struct Face { V3 n; double d = 0; string tex; double u[4], v[4], sx = 1, sy = 1; int content = 0, surface = 0; vector<V3> w; };
struct Brush { vector<Face> f; int line = 0; };
struct Ent { std::map<string, string> k; vector<Brush> b; string get(const string& n, const string& d = "") const { auto i = k.find(n); return i == k.end() || i->second.empty() ? d : i->second; } };
struct Lex { string s; size_t p = 0; int line = 1; bool quoted = false;
    bool next(string& t) { t.clear(); quoted = false; for (;;) { while (p < s.size() && isspace((unsigned char)s[p])) { if (s[p] == '\n') ++line; ++p; } if (p + 1 < s.size() && s[p] == '/' && s[p + 1] == '/') { while (p < s.size() && s[p] != '\n') ++p; continue; } break; }
        if (p >= s.size()) return false; if (s[p] == '"') { quoted = true; ++p; while (p < s.size() && s[p] != '"') { if (s[p] == '\\' && p + 1 < s.size() && s[p + 1] == '"') ++p; t += s[p++]; } ++p; return true; }
        while (p < s.size() && !isspace((unsigned char)s[p])) t += s[p++]; return true; }
    string need(const char* what) { string t; if (!next(t)) die("line " + std::to_string(line) + ": the level file ends where " + what + " should be"); return t; }
    double number() { string t = need("a number"); char* e; double v = strtod(t.c_str(), &e); if (*e) die("line " + std::to_string(line) + ": a number was expected, not " + t); return v; }
    void is(const char* c) { string t = need(c); if (t != c) die("line " + std::to_string(line) + ": " + c + " was expected, not " + t + (string(c) == "[" ? "\n  Save the level in the \"Quake2 (Valve)\" format." : "")); } };
static vector<Ent> readMap(const string& f) {
    vector<uint8_t> b = slurp(f); Lex L; L.s.assign(b.begin(), b.end()); vector<Ent> E; string t;
    while (L.next(t)) { if (t != "{") die("line " + std::to_string(L.line) + ": { was expected"); Ent e;
        for (;;) { t = L.need("}"); if (L.quoted) { string v = L.need("a value"); e.k[t] = v; continue; } if (t == "}") break; if (t != "{") die("line " + std::to_string(L.line) + ": " + t + " is not known here (curved patches don't exist in GameStudio)");
            Brush br; br.line = L.line;
            for (;;) { t = L.need("}"); if (t == "}") break; if (t != "(") die("line " + std::to_string(L.line) + ": a wall was expected, not " + t); V3 p[3];
                for (int i = 0; i < 3; ++i) { if (i) L.is("("); p[i].x = L.number(); p[i].y = L.number(); p[i].z = L.number(); L.is(")"); }
                Face q; q.tex = L.need("a texture name"); L.is("["); for (double& x : q.u) x = L.number(); L.is("]"); L.is("["); for (double& x : q.v) x = L.number(); L.is("]"); L.number(); q.sx = L.number(); q.sy = L.number(); if (!q.sx) q.sx = 1; if (!q.sy) q.sy = 1;
                double x[3] = {0, 0, 0}; for (double& i : x) { size_t save = L.p; int sl = L.line; string a; if (!L.next(a) || a == "(" || a == "}") { L.p = save; L.line = sl; break; } i = atof(a.c_str()); } q.content = (int)x[0]; q.surface = (int)x[1];
                q.n = cross(p[0] - p[1], p[2] - p[1]); double l = len(q.n); if (l < 1e-9) { warn("line " + std::to_string(L.line) + ": a side with no direction, left out"); continue; } q.n = q.n * (1 / l); q.d = dot(q.n, p[1]); br.f.push_back(q); }
            e.b.push_back(br); }
        E.push_back(e); }
    return E;
}
// each side = a huge square cut by all the others
static bool build(Brush& b) {
    for (size_t i = 0; i < b.f.size(); ++i) { Face& f = b.f[i]; V3 up = fabs(f.n.z) > .7 ? V3{1, 0, 0} : V3{0, 0, 1}; V3 r = cross(up, f.n); r = r * (1 / len(r)); up = cross(f.n, r); const double B = 262144; V3 c = f.n * f.d;
        vector<V3> w = {c + r * -B + up * B, c + r * B + up * B, c + r * B + up * -B, c + r * -B + up * -B};      // clockwise, seen from outside
        for (size_t j = 0; j < b.f.size() && !w.empty(); ++j) { if (j == i) continue; const Face& o = b.f[j]; if (dot(o.n, f.n) > 1 - 1e-9 && fabs(o.d - f.d) < 1e-4) { if (j < i) w.clear(); continue; } vector<V3> k;
            for (size_t a = 0; a < w.size(); ++a) { V3 p = w[a], q = w[(a + 1) % w.size()]; double dp = dot(p, o.n) - o.d, dq = dot(q, o.n) - o.d; if (dp <= 1e-4) k.push_back(p); if ((dp > 1e-4 && dq < -1e-4) || (dp < -1e-4 && dq > 1e-4)) k.push_back(p + (q - p) * (dp / (dp - dq))); } w = k; }
        vector<V3> k; for (V3 p : w) { for (double* x : {&p.x, &p.y, &p.z}) if (fabs(*x - round(*x)) < 1e-3) *x = round(*x); if (k.empty() || len(p - k.back()) > .01) k.push_back(p); } while (k.size() > 1 && len(k[0] - k.back()) <= .01) k.pop_back(); f.w = k.size() >= 3 ? k : vector<V3>(); }
    b.f.erase(std::remove_if(b.f.begin(), b.f.end(), [](const Face& f) { return f.w.empty(); }), b.f.end()); return b.f.size() >= 4;
}
// ---------------------------------------------------------------- the textures this level uses, packed the way WED hands them over
struct Tex { string name; int w, h; vector<uint8_t> px; };
struct Textures { string dir; vector<Tex> t; std::map<string, int> by;
    int find(const string& full) { auto i = by.find(full); if (i != by.end()) return i->second;
        string file; for (const char* e : {".png", ".tga", ".jpg", ".bmp"}) { string p = dir + "\\" + full + e; if (there(p)) { file = p; break; } }
        Tex x; int n; unsigned char* d = file.empty() ? nullptr : stbi_load(file.c_str(), &x.w, &x.h, &n, 3);
        if (!d) { if (full != "__TB_empty") warn("texture " + full + (file.empty() ? " isn't in " + dir : " can't be read")); else warn("some walls have no texture yet"); x.w = x.h = 64; x.px.resize(64 * 64 * 3); for (int k = 0; k < 4096; ++k) { bool a = ((k / 64 / 8) + (k % 64 / 8)) & 1; x.px[3 * k] = x.px[3 * k + 2] = a ? 255 : 0; } }
        else { x.px.assign(d, d + x.w * x.h * 3); stbi_image_free(d); if (x.w % 8 || x.h % 8) warn("texture " + full + " is " + std::to_string(x.w) + " x " + std::to_string(x.h) + ": GameStudio wants sizes like 64, 128, 256"); }
        string b = full; size_t k = b.find_last_of("/\\"); if (k != string::npos) b = b.substr(k + 1); if (b[0] == '~') b[0] = '*'; b = b.substr(0, 15); for (char& c : b) if (isspace((unsigned char)c)) c = '_'; x.name = b;
        for (int q = 1;; ++q) { bool used = false; for (Tex& o : t) used |= !_stricmp(o.name.c_str(), x.name.c_str()); if (!used) break; string s = std::to_string(q); x.name = b.substr(0, 15 - s.size()) + s; }      // 15 letters at most, none twice
        t.push_back(x); return by[full] = (int)t.size() - 1; }
    void write(const string& f) { std::ofstream o(f, std::ios::binary); if (!o) die("can't write " + f); vector<uint8_t> out; auto p32 = [](vector<uint8_t>& v, uint32_t x) { for (int i = 0; i < 4; ++i) v.push_back(x >> (8 * i)); }; auto nm = [](vector<uint8_t>& v, const string& s) { for (size_t i = 0; i < 16; ++i) v.push_back(i < s.size() ? s[i] : 0); }; vector<uint32_t> pos, size; for (char c : {'W', 'A', 'D', '7'}) out.push_back(c); p32(out, t.size()); p32(out, 0);
        for (Tex& x : t) { pos.push_back(out.size()); size_t s0 = out.size(); nm(out, x.name); p32(out, x.w); p32(out, x.h); p32(out, 12); size_t a = 40, px = (size_t)x.w * x.h * 3; for (int m = 0; m < 3; ++m) { a += px; p32(out, a); px = (size_t)std::max(1, x.w >> (m + 1)) * std::max(1, x.h >> (m + 1)) * 3; }
            vector<uint8_t> c = x.px; int w = x.w, h = x.h; for (int m = 0; m < 4; ++m) { for (size_t k = 0; k < (size_t)w * h; ++k) { out.push_back(c[3 * k + 2]); out.push_back(c[3 * k + 1]); out.push_back(c[3 * k]); }
                int W = std::max(1, w / 2), H = std::max(1, h / 2); vector<uint8_t> d((size_t)W * H * 3); for (int y = 0; y < H; ++y) for (int q = 0; q < W; ++q) for (int z = 0; z < 3; ++z) { int s = 0; for (int i = 0; i < 4; ++i) s += c[3 * ((size_t)std::min(h - 1, 2 * y + (i >> 1)) * w + std::min(w - 1, 2 * q + (i & 1))) + z]; d[3 * ((size_t)y * W + q) + z] = (s + 2) / 4; } c = d; w = W; h = H; }
            size.push_back(out.size() - s0); }
        uint32_t dir = out.size(); for (size_t i = 0; i < t.size(); ++i) { p32(out, pos[i]); p32(out, size[i]); p32(out, size[i]); out.push_back(12); out.push_back(0); out.push_back(255); out.push_back(255); nm(out, t[i].name); } memcpy(&out[8], &dir, 4); o.write((const char*)out.data(), out.size()); } };
static string bits(unsigned v, int n) { string s; for (int i = n - 1; i >= 0; --i) s += v >> i & 1 ? '1' : '0'; return s; }
static vector<double> nums(const string& s) { std::istringstream i(s); vector<double> v; double x; while (i >> x) v.push_back(x); return v; }
static string triple(const string& s, const char* what) { vector<double> v = nums(s); if (v.size() < 3) die(string(what) + ": three numbers were expected, not \"" + s + "\""); return num(v[0]) + " " + num(v[1]) + " " + num(v[2]); }
static string percent(const string& s) { vector<double> v = nums(s); if (v.size() < 3) v = {255, 255, 255}; bool one = v[0] <= 1 && v[1] <= 1 && v[2] <= 1; double k = one ? 100 : 100 / 255.; return num(v[0] * k) + " " + num(v[1] * k) + " " + num(v[2] * k); }
// ---------------------------------------------------------------- the whole level
#include "models.h"
#include "wmp.h"
static bool g_ask = false, g_closed = false;      // g_ask: open the settings window. g_closed: it was closed without building
static const char* const OPTS = "-mesh -nobsp -solidsky -close -writelog";
static vector<string> words(const string& s) { std::istringstream i(s); vector<string> w; string x; while (i >> x) w.push_back(x); return w; }
static bool has(const string& s, const char* o) { vector<string> w = words(s); return std::find(w.begin(), w.end(), o) != w.end(); }
static string options(const string& file) { if (!there(file)) return OPTS; vector<uint8_t> b = slurp(file); string s; for (const string& w : words(string(b.begin(), b.end()))) if (w != "-noterralit") s += (s.empty() ? "" : " ") + w; if (s.empty() || s[0] != '-') { warn("map_compiler.txt has no settings in it, so the usual ones are used"); return OPTS; } for (const char* o : {"-close", "-writelog"}) if (!g_ask && !has(s, o)) s += string(" ") + o; return s; }
static bool noTerrainLight(const string& file) { if (!there(file)) return false; vector<uint8_t> b = slurp(file); return has(string(b.begin(), b.end()), "-noterralit"); }      // our own word in map_compiler.txt: switched off in the window
static void keepOptions(const string& file, bool tesselate, bool terrain) {      // the window writes what was chosen into W2W.ini in the Windows folder
    char b[4096]; GetPrivateProfileStringA("Map Compiler", "Commandline", "", b, sizeof b, "W2W.ini"); if (has(b, "-entsonly") || has(b, "-texsonly") || !has(b, "-bound")) return;      // an update, not a build: nothing to keep
    string s; int skip = 0; for (const string& w : words(b)) if (w == "-sunrgb" || w == "-ambrgb" || w.rfind("-fog", 0) == 0 || w == "-az" || w == "-el") skip = 3; else if (skip && w[0] != '-') --skip; else if (skip = 0, w != "-dialog" && !(tesselate && w == "-tesselate")) s += (s.empty() ? "" : " ") + w; if (!has(s, "-terralit") && (terrain || noTerrainLight(file))) s += " -noterralit"; std::ofstream o(file, std::ios::binary); o << s << "\r\n"; if (o) printf("Your settings are kept in map_compiler.txt, and the other builds use them too.\n"); else warn("can't write " + file + ", so the settings aren't kept"); }
static string rgb(const char* option, const string& c) { vector<double> v = nums(c); if (v.size() < 3) return ""; if (v[0] + v[1] + v[2] == 0) v = {1, 1, 1}; return string(" ") + option + " " + num(v[0] / 2.55) + " " + num(v[1] / 2.55) + " " + num(v[2] / 2.55); }      // black is 1 1 1: with 0 the engine takes its own color
static bool g_quiet = false; static string g_log;      // g_quiet: keep the compiler's words in g_log instead of showing them
static bool compile(const string& dir, const string& name, const string& file, const string& colors) {      // GameStudio's map compiler; it waits for a key after a mistake, so its log is watched
    if (g_ask && !WritePrivateProfileStringA("Map Compiler", "Commandline", (options(file) + colors).c_str(), "W2W.ini")) warn("the window can't be given your kept settings, so check them before you press OK"); string log = dir + "\\buildlog.txt"; DeleteFileA(log.c_str()); string cmd = "\"" + g_gs + "\\wwmp2wmb.exe\" \"" + name + ".$$M\" -pal palette.pcx " + options(file) + colors + (g_ask ? " -dialog" : "") + (g_quiet && !has(options(file), "-mesh") ? " -mesh -nobsp" : "");      // moving parts are always meshes: in BSP they come out black
    vector<char> c(cmd.begin(), cmd.end()); c.push_back(0);
    STARTUPINFOA si{}; si.cb = sizeof si; si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = g_ask ? SW_SHOWNORMAL : SW_HIDE; PROCESS_INFORMATION pi{}; if (!CreateProcessA(nullptr, c.data(), nullptr, nullptr, FALSE, g_ask ? DETACHED_PROCESS : CREATE_NEW_CONSOLE, nullptr, dir.c_str(), &si, &pi)) die("can't start " + g_gs + "\\wwmp2wmb.exe"); bool bad = false; g_log.clear(); AllowSetForegroundWindow(pi.dwProcessId);
    while (WaitForSingleObject(pi.hProcess, 40) == WAIT_TIMEOUT) { std::ifstream f(log); std::stringstream s; s << f.rdbuf(); if (!g_ask) { size_t k = s.str().rfind("Time:"); if (k != string::npos && s.str().find("sec", k) != string::npos) { if (WaitForSingleObject(pi.hProcess, 60) == WAIT_TIMEOUT) { TerminateProcess(pi.hProcess, 0); WaitForSingleObject(pi.hProcess, 2000); } break; } }      // the level is written; it would only show its window for some more seconds
        if (s.str().find("CRITICAL ERROR") != string::npos) { bad = true; TerminateProcess(pi.hProcess, 1); WaitForSingleObject(pi.hProcess, 2000); break; } }
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); g_closed = g_ask && !there(log); std::ifstream f(log); string l; while (std::getline(f, l)) { string q; for (char ch : l) if (ch == '\b') { if (!q.empty()) q.pop_back(); } else if (ch != '\r') q += ch; if (!q.empty()) { if (g_quiet) g_log += "  " + q + "\n"; else printf("  %s\n", q.c_str()); } } return !bad;
}
// a side: flat is 2, sky is 4, none is 128 there
static string blockText(Brush& b, Textures& T, int number, V3 from) {      // from = the point that becomes 0 0 0
    string geo; unsigned flags = 0; for (Face& f : b.f) flags |= f.content; vector<V3> P; string side;
    for (Face& f : b.f) { string ix; for (V3 p : f.w) { size_t k = 0; while (k < P.size() && len(P[k] - p) > .01) ++k; if (k == P.size()) P.push_back(p); ix += std::to_string(k) + " "; } Tex& t = T.t[T.find(f.tex)];
        side += "\t\t" + std::to_string(f.w.size()) + "  " + ix + ": " + t.name + " ( " + num(f.u[0] / f.sx) + " " + num(f.u[1] / f.sx) + " " + num(f.u[2] / f.sx) + " " + num(f.u[3] + dot(from, {f.u[0], f.u[1], f.u[2]}) / f.sx) + " ) ( " + num(f.v[0] / f.sy) + " " + num(f.v[1] / f.sy) + " " + num(f.v[2] / f.sy) + " " + num(f.v[3] + dot(from, {f.v[0], f.v[1], f.v[2]}) / f.sy) + " ) : " + bits((f.surface & 1) << 1 | (f.surface & 2) << 1 | (f.surface & 0x80), 8) + " 0 50 ndef\n"; }
    geo += "\t{   // " + std::to_string(number) + "\n\t\tvertices " + std::to_string(P.size()) + "\n\t\tfaces " + std::to_string(b.f.size()) + "\n"; for (V3 p : P) geo += "\t\t" + num(p.x - from.x) + " " + num(p.y - from.y) + " " + num(p.z - from.z) + "\n";
    geo += side + "\t\t{\n\t\t\t" + bits(flags & 6, 8) + "\n\t\t\tndef\n\t\t\t" + std::to_string(number) + "\n\t\t}\n\t}\n";
    return geo; }
// ---- doors, lifts and other moving parts: as with WED, each one is a small .wmb of its own that the level holds as an entity
struct Mover { string file; V3 from, lo, hi; string text; int blocks = 0; Textures T; }; struct Lamp { V3 at; string line; double range; };
static bool blocked(V3 a, V3 b, const vector<const Brush*>& walls) { V3 v = b - a;      // is a wall between the two points?
    for (const Brush* w : walls) { double in = 0, out = 1; bool miss = false; for (const Face& f : w->f) { double s = dot(f.n, a) - f.d, d = dot(f.n, v); if (fabs(d) < 1e-9) { if (s > -.01) { miss = true; break; } continue; } double k = -s / d; if (d < 0) in = std::max(in, k); else out = std::min(out, k); if (in >= out) { miss = true; break; } } if (!miss && out - in > 1e-6) return true; } return false; }
static bool lit(const Mover& m, V3 to, bool sunny, const vector<const Brush*>& walls) { for (int k = 0; k < 27; ++k) { auto c = [](int i, double lo, double hi) -> double { return i == 0 ? lo - 2 : i == 1 ? (lo + hi) / 2 : hi + 2; }; V3 p{c(k % 3, m.lo.x, m.hi.x), c(k / 3 % 3, m.lo.y, m.hi.y), c(k / 9, m.lo.z, m.hi.z)}; if (!blocked(p, sunny ? p + to : to, walls)) return true; } return false; }
static void readMover(Ent& e, Mover& m, const string& what) {      // its blocks move to a file of their own; the point it turns around becomes 0 0 0
    vector<Brush*> B; m.lo = {1e9, 1e9, 1e9}; m.hi = {-1e9, -1e9, -1e9}; for (Brush& b : e.b) { if (!build(b)) { warn("line " + std::to_string(b.line) + ": a block that isn't solid, left out"); continue; } B.push_back(&b); for (Face& f : b.f) for (V3 p : f.w) { m.lo = {std::min(m.lo.x, p.x), std::min(m.lo.y, p.y), std::min(m.lo.z, p.z)}; m.hi = {std::max(m.hi.x, p.x), std::max(m.hi.y, p.y), std::max(m.hi.z, p.z)}; } }
    if (B.empty()) return; m.from = (m.lo + m.hi) * .5; string h = e.get("hinge"); if (h.size() == 2 && strchr("+-", h[0]) && strchr("xyz", h[1])) { double V3::* a = h[1] == 'x' ? &V3::x : h[1] == 'y' ? &V3::y : &V3::z; m.from.*a = (h[0] == '-' ? m.lo : m.hi).*a; } else if (!h.empty() && h != "middle") warn(what + ": hinge " + h + " isn't known, the middle is used");
    for (Brush* b : B) m.text += blockText(*b, m.T, m.blocks++, m.from); }
static string levelText(const string& name, const string& geo, const string& rest) { string M = "// tb2gs\r\n\r\nversion 711\r\n\r\n\r\n"; for (char c : "{ //level\n\t0\n\t" + name + ".$$w\n\tpalette.pcx\n" + geo + "}\n" + rest) { if (c == '\n') M += '\r'; M += c; } return M; }
// ---- paths: a gs_path is one point. walk1, walk2, walk3 are the points of the path "walk", and each names the points a line goes to
struct Point { long number; string name; V3 at; const Ent* e; };
static string pathOf(string s) { while (!s.empty() && isdigit((unsigned char)s.back())) s.pop_back(); while (!s.empty() && strchr(". ", s.back())) s.pop_back(); return s; }
static std::map<string, vector<Point>> readPaths(const vector<Ent>& E) { std::map<string, vector<Point>> P; std::set<string> seen; int nameless = 0;
    for (const Ent& e : E) { if (e.get("classname") != "gs_path") continue; string n = e.get("point"), p = pathOf(n); if (n.empty()) { ++nameless; continue; }
        if (p.empty()) { warn("the path point " + n + " needs the path's name in front of its number, like walk1. Left out"); continue; } if (!isdigit((unsigned char)n.back())) { warn("the path point " + n + " needs a number at the end, like " + n + "1. Left out"); continue; }
        if (p.size() > 19) { warn("the path name " + p + " is longer than 19 letters, left out"); continue; } if (!seen.insert(n).second) { warn("there are two path points called " + n + ". The second one is left out"); continue; }
        vector<double> o = nums(e.get("origin", "0 0 0")); if (o.size() < 3) o = {0, 0, 0}; size_t k = n.size(); while (isdigit((unsigned char)n[k - 1])) --k; P[p].push_back({atol(&n[k]), n, {o[0], o[1], o[2]}, &e}); }
    if (nameless) warn(std::to_string(nameless) + " path point(s) without a name, left out. Fill in \"point\", like walk1"); for (auto& p : P) std::stable_sort(p.second.begin(), p.second.end(), [](const Point& a, const Point& b) { return a.number < b.number; }); return P; }
static string pathText(const string& name, const vector<Point>& P) {      // points, then six skills for each, then the lines: from, to, length, bend, weight, skill. A length below 0 = both ways
    struct Line { int a, b; double bend, weight, skill; bool both; }; vector<Line> L; int n = (int)P.size(); bool any = false;
    for (int i = 0; i < n; ++i) for (const char* key : {"next", "next2", "next3", "next4"}) { string to = P[i].e->get(key); if (to.empty()) continue; any = true; int j = 0; while (j < n && P[j].name != to) ++j; if (j == n) { warn("the path point " + P[i].name + " goes to " + to + ", which isn't a point of the path " + name); continue; } if (j == i) { warn("the path point " + to + " goes to itself"); continue; }
        bool done = false; for (Line& l : L) if (l.a == i && l.b == j) done = true; else if (l.a == j && l.b == i) l.both = done = true; auto v = [&](const char* k) { return atof(P[i].e->get(k, "0").c_str()); }; if (!done) L.push_back({i, j, v("bend"), v("weight"), v("line_skill"), false}); }
    if (!any && n > 1) for (int i = 0; i < n; ++i) if (n > 2 || i == 0) L.push_back({i, (i + 1) % n, 0, 0, 0, n == 2});      // no lines given: by number, and back to the first
    string s; auto three = [&](double x, double y, double z) { s += "\t" + num(x) + " " + num(y) + " " + num(z) + "\n"; }; for (const Point& p : P) three(p.at.x, p.at.y, p.at.z); for (const Point& p : P) { double k[6]; for (int i = 0; i < 6; ++i) k[i] = atof(p.e->get("skill" + std::to_string(i + 1), "0").c_str()); three(k[0], k[1], k[2]); three(k[3], k[4], k[5]); }
    for (const Line& l : L) { double d = std::max(.001, len(P[l.a].at - P[l.b].at)); three(l.a + 1, l.b + 1, l.both ? -d : d); three(l.bend, l.weight, l.skill); } return "{ //path\n\t6\n\t" + name + "\n\t" + std::to_string(n) + "\n\t" + std::to_string(3 * n + 2 * L.size()) + "\n" + s + "}\n"; }
static int level(const string& map, string project, string name, bool keep) {
    char full[MAX_PATH]; GetFullPathNameA(map.c_str(), MAX_PATH, full, nullptr); string file = full, dir = dirOf(file); if (name.empty()) name = baseOf(file); if (project.empty()) project = dir; GetFullPathNameA(project.c_str(), MAX_PATH, full, nullptr); project = full; vector<Ent> E = readMap(file); Textures T; T.dir = project + "\\textures"; string geo, obj; int blocks = 0, things = 0; bool terrain = false; Offer O = lookThrough(project, true); writeList(g_me, project, O); std::set<string> hint; vector<Mover> movers; vector<Lamp> lamps; vector<const Brush*> walls;
    if (E.empty()) die("the level is empty"); const Ent& W = E[0]; const auto paths = readPaths(E); vector<string> pathNames; for (auto& p : paths) { pathNames.push_back(p.first); obj += pathText(p.first, p.second); } if (paths.size() > 100) warn("there are more than 100 paths: set max_paths in your script");
    for (Ent& e : E) { string cl = e.get("classname", "worldspawn"); bool world = cl == "worldspawn" || cl == "func_group";
        if (cl == "gs_mover") { Mover m; string f = name + "_mover" + std::to_string(movers.size() + 1); m.T.dir = T.dir; readMover(e, m, e.get("name", "a gs_mover")); if (!m.blocks) { warn("a gs_mover without blocks, left out. Select the blocks first, then right-click them and choose Create Brush Entity"); continue; } m.file = f; e.b.clear(); for (const char* k : {"angles", "angle", "scale"}) e.k.erase(k); e.k["file"] = f + ".wmb"; e.k["origin"] = num(m.from.x) + " " + num(m.from.y) + " " + num(m.from.z); movers.push_back(m); }
        else if (!world && !e.b.empty()) { warn(cl + " made of blocks: put in as plain blocks"); }
        for (Brush& b : e.b) { if (!build(b)) { warn("line " + std::to_string(b.line) + ": a block that isn't solid, left out"); continue; } bool sky = false; for (Face& f : b.f) sky |= f.surface & 2; if (!sky) walls.push_back(&b);
            geo += blockText(b, T, blocks++, {}); }
        if (world) continue; string at = e.b.empty() ? "\t" + triple(e.get("origin", "0 0 0"), "origin") + "\n" : ""; if (at.empty()) continue;
        vector<double> an = nums(e.get("angles")); if (an.size() < 3) an = {0, atof(e.get("angle", "0").c_str()), 0}; string turn = "\t" + num(an[1]) + " " + num(-an[0]) + " " + num(an[2]) + "\n", nm = e.get("name", cl.substr(cl.find('_') == string::npos ? 0 : cl.find('_') + 1) + "_" + std::to_string(things)); ++things;
        if (cl == "gs_light") { vector<double> o = nums(e.get("origin", "0 0 0")); string line = "\t" + percent(e.get("_color")) + " " + e.get("range", "500") + " " + (atoi(e.get("dynamic", "0").c_str()) ? "0010" : "0000") + "\n}\n"; if (!atoi(e.get("dynamic", "0").c_str()) && o.size() > 2) lamps.push_back({{o[0], o[1], o[2]}, turn + line, atof(e.get("range", "500").c_str())}); obj += "{ //light\n\t2\n" + at + turn + line; }
        else if (cl == "gs_path") --things;
        else if (cl == "gs_position") obj += "{ //start\n\t1\n" + at + turn + "\t" + nm.substr(0, 19) + "\n}\n";
        else if (cl == "gs_sound") { string f = e.get("file"); if (f.empty()) { warn("a sound without a file, left out"); continue; } obj += "{ //sound\n\t4\n" + at + turn + "\t" + f + "\n\t0000\n\t" + e.get("volume", "50") + " 0 1 " + e.get("range", "1000") + "\n}\n"; }
        else if (cl == "gs_entity" || cl == "gs_mover" || cl.rfind("model_", 0) == 0 || cl.rfind("terrain_", 0) == 0) { bool many = false; string f = e.get("file"); if (f.empty() && cl != "gs_entity") f = fileOf(O, cl, many); if (f.empty()) { warn(cl == "gs_entity" ? nm + " has no file, left out" : cl + ": its model isn't in " + project + " anymore, left out"); continue; } std::replace(f.begin(), f.end(), '\\', '/'); if (many) warn(cl + ": there are several models of that name, " + f + " is used"); string bare = f.substr(f.find_last_of('/') + 1); if (cl != "gs_entity" && !e.k.count("name")) nm = bare.substr(0, std::min<size_t>(15, bare.size() - 4)) + "_" + std::to_string(things);
            if (cl != "gs_mover" && !there(project + "\\" + f) && !there(dir + "\\" + f) && !there(g_gs + "\\" + f)) warn(nm + ": " + f + " isn't in " + project); if (bare.size() < f.size()) { string d = lower(f.substr(0, f.size() - bare.size() - 1)); if (!O.folders.count(d)) hint.insert(f.substr(0, f.size() - bare.size() - 1)); }
            unsigned fl = (unsigned)strtoul(e.get("spawnflags", "0").c_str(), nullptr, 10) & 0xFFFFFF; if (atoi(e.get("polygon", "0").c_str())) fl |= 1u << 26; string act = e.get("action", "ndef"); if (act != "ndef" && !O.actions.count(act)) printf("note: no script in the project has an action %s, which %s uses\n", act.c_str(), nm.c_str()); if (ends(f, ".hmp") && turn != "\t0 0 0\n") { warn(nm + ": GameStudio can't turn terrain, so it stays straight"); turn = "\t0 0 0\n"; } terrain |= ends(f, ".hmp"); string sc = e.get("scale", "1 1 1"); vector<double> s = nums(sc); if (s.size() == 1) s = {s[0], s[0], s[0]}; if (s.size() < 3) s = {1, 1, 1}; string sk; for (int i = 1; i <= 20; ++i) sk += (i > 1 ? " " : "") + num(atof(e.get("skill" + std::to_string(i), "0").c_str()));
            if (cl == "gs_mover" && nums(W.get("sun_color")).size() > 2 && e.get("material").empty()) fl |= 1 << 17;      // UNLIT: the baked sunlight is enough, otherwise the engine adds its sun a second time, also in the shade
            string way = e.get("path"); size_t on = 0; if (!way.empty()) { on = std::find(pathNames.begin(), pathNames.end(), way) - pathNames.begin(); if (on == pathNames.size()) on = std::find(pathNames.begin(), pathNames.end(), pathOf(way)) - pathNames.begin(); if (on == pathNames.size()) { warn(nm + ": there's no path called " + way); on = 0; } else ++on; }
            obj += "{ //model\n\t7\n" + at + turn + "\t" + num(s[0]) + " " + num(s[1]) + " " + num(s[2]) + "\n\t" + f + "\n\t" + nm.substr(0, 20) + "\n\t" + act + "\n\t" + sk + "\n\t" + bits(fl, 32) + "\n\t" + e.get("ambient", "0") + "\n\t" + e.get("albedo", "50") + "\n\t" + std::to_string(on) + "\n\t0\n\t" + e.get("material", "ndef") + "\n\t" + e.get("string1", "ndef") + "\n\t" + e.get("string2", "ndef") + "\n}\n"; }
        else { warn(cl + " is not a GameStudio object, left out"); --things; } }
    for (const string& d : hint) printf("note: the game only finds models in %s when your main script says so near its top:\n  #define PRAGMA_PATH \"%s\"\n", d.c_str(), d.c_str());
    if (!blocks) die("there are no blocks in the level"); double pan = fmod(atof(W.get("sun_pan", "0").c_str()), 360), tilt = std::max(1., std::min(90., atof(W.get("sun_tilt", "60").c_str()))); if (pan < 0) pan += 360; string sun = "{ //sun\n\t5\n\t" + num(pan) + "\n\t" + num(tilt) + "\n}\n", M = levelText(name, geo, sun + obj);
    string pal = dir + "\\palette.pcx"; bool mine = !there(pal); if (mine && !CopyFileA((g_gs + "\\palette.pcx").c_str(), pal.c_str(), TRUE)) die("no palette.pcx in " + g_gs); string m = dir + "\\" + name + ".$$M", w = dir + "\\" + name + ".$$w", wmb = dir + "\\" + name + ".wmb"; T.write(w); { std::ofstream o(m, std::ios::binary); o << M; if (!o) die("can't write " + m); }
    printf("%s: %d blocks, %d textures, %d objects%s\n", name.c_str(), blocks, (int)T.t.size(), things, paths.empty() ? "" : (", " + std::to_string(paths.size()) + (paths.size() == 1 ? " path" : " paths")).c_str()); if (g_ask) printf("Choose your settings in the Map Compiler window, then press OK there.\n"); fflush(stdout); FILETIME t0{}, t1{}; auto stamp = [&](FILETIME& t) { WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExA(wmb.c_str(), GetFileExInfoStandard, &a)) t = a.ftLastWriteTime; }; stamp(t0); const string kept = project + "\\map_compiler.txt"; string sunny = rgb("-sunrgb", W.get("sun_color")); if (!sunny.empty()) sunny += " -az " + num(pan) + " -el " + num(tilt); string ambient = rgb("-ambrgb", W.get("ambient_color", sunny.empty() ? "" : "64 64 64")), fog; for (int i = 1; i <= 4; ++i) fog += rgb(("-fog" + std::to_string(i)).c_str(), W.get("fog" + std::to_string(i))); bool tesselate = !fog.empty() && !has(options(kept), "-tesselate"); if (tesselate) fog += " -tesselate"; if (terrain && !noTerrainLight(kept) && !has(options(kept), "-terralit")) fog += " -terralit";      // the hills' shadows      // fog is worked out at the corners of the triangles, so big floors need smaller ones
     bool ok = compile(dir, name, kept, sunny + ambient + fog); stamp(t1); ok = ok && there(wmb) && CompareFileTime(&t0, &t1);
    auto tidy = [&] { if (mine && !keep) DeleteFileA(pal.c_str()); }; if (!keep) { DeleteFileA(m.c_str()); DeleteFileA(w.c_str()); DeleteFileA((dir + "\\" + name + ".$$p").c_str()); } if (!ok) tidy(); if (!ok && g_closed) { printf("The window was closed, so nothing was built.\n"); return 2; } if (ok && g_ask) keepOptions(kept, tesselate, terrain); if (!ok) die("GameStudio's map compiler didn't make " + name + ".wmb"); g_ask = false; double sp = pan * 3.14159265358979 / 180, st = tilt * 3.14159265358979 / 180; V3 toSun = V3{cos(st) * cos(sp), cos(st) * sin(sp), sin(st)} * 100000;
    for (Mover& q : movers) { bool shine = lit(q, toSun, true, walls); string light = shine || !sunny.empty() ? sun : ""; for (Lamp& l : lamps) { V3 a{std::max(q.lo.x, std::min(q.hi.x, l.at.x)), std::max(q.lo.y, std::min(q.hi.y, l.at.y)), std::max(q.lo.z, std::min(q.hi.z, l.at.z))}; if (len(a - l.at) < l.range && lit(q, l.at, false, walls)) { V3 r = l.at - q.from; light += "{ //light\n\t2\n\t" + num(r.x) + " " + num(r.y) + " " + num(r.z) + "\n" + l.line; } }      // the light that reaches it where it stands
        string b = dir + "\\" + q.file, out = b + ".wmb"; q.T.write(b + ".$$w"); { std::ofstream o(b + ".$$M", std::ios::binary); o << levelText(q.file, q.text, light); } DeleteFileA(out.c_str()); g_quiet = true; bool good = compile(dir, q.file, kept, (shine || sunny.empty() ? sunny : " -sunrgb 1 1 1") + ambient) && there(out); g_quiet = false; if (!keep) { DeleteFileA((b + ".$$M").c_str()); DeleteFileA((b + ".$$w").c_str()); DeleteFileA((b + ".$$p").c_str()); } if (!good) { printf("%s", g_log.c_str()); tidy(); die("GameStudio's map compiler didn't make " + q.file + ".wmb"); } }
    for (int k = (int)movers.size() + 1; DeleteFileA((dir + "\\" + name + "_mover" + std::to_string(k) + ".wmb").c_str()); ++k) {}      // left over from an earlier build
    tidy(); if (!movers.empty()) printf("%d moving parts built\n", (int)movers.size()); printf("%s.wmb is ready%s\n", name.c_str(), g_warn ? (" (" + std::to_string(g_warn) + " warnings)").c_str() : ""); return 0;
}
// ---------------------------------------------------------------- starting the game, as WED's Run Level does
static bool hasText(const string& file, const string& what) { vector<uint8_t> b = slurp(file); string t(b.begin(), b.end()), w = what; for (string* s : {&t, &w}) for (char& c : *s) c = (char)tolower((unsigned char)c); return t.find(w) != string::npos; }
static string findUnder(const string& dir, const string& file, int deep) {      // the newest file of that name in a folder or the folders in it
    string best; FILETIME bt{}; if (there(dir + "\\" + file)) { WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExA((dir + "\\" + file).c_str(), GetFileExInfoStandard, &a)) { best = dir + "\\" + file; bt = a.ftLastWriteTime; } }
    if (deep) { WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &fd); if (h != INVALID_HANDLE_VALUE) { do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == '.' || !_stricmp(fd.cFileName, "autosave")) continue; string s = findUnder(dir + "\\" + fd.cFileName, file, deep - 1); WIN32_FILE_ATTRIBUTE_DATA a; if (!s.empty() && GetFileAttributesExA(s.c_str(), GetFileExInfoStandard, &a) && (best.empty() || CompareFileTime(&a.ftLastWriteTime, &bt) > 0)) { best = s; bt = a.ftLastWriteTime; } } while (FindNextFileA(h, &fd)); FindClose(h); } }
    return best; }
static int run(string map, string project, string name) {      // without a map: the saved or the built one, whichever is newer
    if (!project.empty()) { char f[MAX_PATH]; GetFullPathNameA(project.c_str(), MAX_PATH, f, nullptr); project = f; }
    if (map.empty()) { if (project.empty() || name.empty()) die("which level? Give a .map file, or --project and --name"); FILETIME bt{}; for (const string& f : {name + ".map", name + "-build.map"}) { string s = findUnder(project, f, 4); WIN32_FILE_ATTRIBUTE_DATA d; if (!s.empty() && GetFileAttributesExA(s.c_str(), GetFileExInfoStandard, &d) && (map.empty() || CompareFileTime(&d.ftLastWriteTime, &bt) > 0)) { map = s; bt = d.ftLastWriteTime; } } if (map.empty()) die(name + ".map isn't in " + project + ". Save the level in your project folder first."); }
    char full[MAX_PATH]; GetFullPathNameA(map.c_str(), MAX_PATH, full, nullptr); map = full; string dir = dirOf(map); if (project.empty()) project = dir; if (name.empty()) name = baseOf(map); vector<Ent> E = readMap(map); string script = E.empty() ? "" : E[0].get("script"), wmb = name + ".wmb", start, in = dir;
    while (!script.empty() && isspace((unsigned char)script.back())) script.pop_back(); while (!script.empty() && isspace((unsigned char)script[0])) script.erase(0, 1);
    if (!there(dir + "\\" + wmb)) die("there is no " + wmb + " yet. Compile the level first.");
    if (script.empty()) { start = wmb; printf("No main script is set for this level, so GameStudio only shows the level.\nTo set one: click an empty spot so nothing is selected, and fill in \"script\" on the Entity page.\n"); }
    else { string p; for (string s : {script, script + ".c"}) for (const string& d : {string(), dir + "\\", project + "\\"}) { if (d.empty() && (s.size() < 2 || (s[1] != ':' && s[0] != '\\' && s[0] != '/'))) continue; if (p.empty() && there(d + s) && !(GetFileAttributesA((d + s).c_str()) & FILE_ATTRIBUTE_DIRECTORY)) p = d + s; }
        if (p.empty()) die("the main script " + script + " isn't in " + project + (_stricmp(project.c_str(), dir.c_str()) ? " or " + dir : "")); GetFullPathNameA(p.c_str(), MAX_PATH, full, nullptr); p = full; in = dirOf(p); start = p.substr(in.size() + 1); printf("Main script: %s\n", start.c_str());
        if (!hasText(p, wmb)) printf("note: %s doesn't say %s. The script decides which level is loaded, for example with level_load(\"%s\");\n", start.c_str(), wmb.c_str(), wmb.c_str()); }
    string cmd = "\"" + g_gs + "\\acknex.exe\" " + (start.find(' ') == string::npos ? start : "\"" + start + "\""); vector<char> c(cmd.begin(), cmd.end()); c.push_back(0); STARTUPINFOA si{}; si.cb = sizeof si; PROCESS_INFORMATION pi{};
    if (!CreateProcessA(nullptr, c.data(), nullptr, nullptr, FALSE, DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, nullptr, in.c_str(), &si, &pi)) die("can't start " + g_gs + "\\acknex.exe"); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); printf("The game is starting.\n"); return 0;
}
// ---------------------------------------------------------------- the setup: a double click
static string utf8(const string& a) { wchar_t w[2048]; char u[4096]; MultiByteToWideChar(CP_ACP, 0, a.c_str(), -1, w, 2048); WideCharToMultiByte(CP_UTF8, 0, w, -1, u, 4096, nullptr, nullptr); return u; }
static string slashes(string s) { std::replace(s.begin(), s.end(), '\\', '/'); return s; }
static void findGs(const string& me) {
    if (g_gs.empty()) { std::ifstream f(me + "\\gamestudio.txt"); std::getline(f, g_gs); while (!g_gs.empty() && isspace((unsigned char)g_gs.back())) g_gs.pop_back(); }
    if (g_gs.empty()) for (const char* p : {"C:\\Program Files (x86)\\GStudio8", "C:\\Program Files\\GStudio8", "C:\\GStudio8", "D:\\GStudio8", "C:\\Program Files (x86)\\GStudio7", "C:\\Program Files\\GStudio7", "C:\\GStudio7"}) if (there(string(p) + "\\wwmp2wmb.exe")) { g_gs = p; break; }
}
static bool isGs(const string& d) { return !d.empty() && there(d + "\\wwmp2wmb.exe"); }
static int setup(const string& me) {
    printf("TrenchBroom for GameStudio - setup\n\n"); string from = me + "\\GameStudio", room = me + "\\room";
    if (!there(from + "\\GameConfig.cfg") || !there(room + "\\room.map")) die("the GameStudio and room folders aren't beside this program.\nUnpack the whole zip into a folder first, then start it from there.");
    findGs(me); if (!isGs(g_gs)) { printf("GameStudio wasn't found by itself. Choose its folder, the one with WED.exe in it.\n"); fflush(stdout); CoInitialize(nullptr); BROWSEINFOA bi{}; bi.lpszTitle = "Choose your GameStudio folder (the one with WED.exe in it)"; bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_USENEWUI; char d[MAX_PATH] = ""; if (LPITEMIDLIST i = SHBrowseForFolderA(&bi)) SHGetPathFromIDListA(i, d); g_gs = d; }
    if (!isGs(g_gs)) die("there is no wwmp2wmb.exe in \"" + g_gs + "\". That is GameStudio's map compiler, and nothing works without it."); printf("GameStudio: %s\n", g_gs.c_str());
    char ad[MAX_PATH]; if (SHGetFolderPathA(nullptr, CSIDL_APPDATA, nullptr, 0, ad) != S_OK) die("Windows doesn't say where its AppData folder is"); string tb = string(ad) + "\\TrenchBroom", to = tb + "\\games\\GameStudio"; SHCreateDirectoryExA(nullptr, to.c_str(), nullptr);
    for (const char* f : {"GameConfig.cfg", "GameStudio.fgd", "GameStudio.base.fgd", "Icon.png"}) if (!CopyFileA((from + "\\" + (strstr(f, "fgd") ? "GameStudio.fgd" : f)).c_str(), (to + "\\" + f).c_str(), FALSE)) die("can't write into " + to + ". Is TrenchBroom open? Close it and try again.");
    char exe[MAX_PATH]; GetModuleFileNameA(nullptr, exe, MAX_PATH); if (!CopyFileA(exe, (to + "\\tb2gs.exe").c_str(), FALSE)) die("can't write into " + to); { std::ofstream o(to + "\\gamestudio.txt"); o << g_gs << "\n"; }
    { vector<uint8_t> b = slurp(from + "\\CompilationProfiles.cfg"); string t(b.begin(), b.end()), k = "\"tool\": \"tb2gs.exe\""; size_t at = t.find(k); if (at == string::npos) die("GameStudio\\CompilationProfiles.cfg is damaged"); string mine = "\"tool\": \"" + utf8(slashes(to)) + "/tb2gs.exe\""; for (; at != string::npos; at = t.find(k, at + mine.size())) t.replace(at, k.size(), mine);
      string cp = to + "\\CompilationProfiles.cfg"; if (there(cp)) { vector<uint8_t> o = slurp(cp); if (string(o.begin(), o.end()) != t && CopyFileA(cp.c_str(), (cp + ".old").c_str(), FALSE)) printf("Your earlier compile settings are kept in CompilationProfiles.cfg.old\n"); }
      std::ofstream o(cp, std::ios::binary); o << t; if (!o) die("can't write into " + to); }
    { string ep = to + "\\GameEngineProfiles.cfg", one = "{ \"name\": \"GameStudio: this level's main script\", \"path\": \"" + utf8(slashes(to)) + "/tb2gs.exe\", \"parameters\": \"--only-run --project \\\"${GAME_DIR_PATH}\\\" --name \\\"${MAP_BASE_NAME}\\\"\" }", t = "{\n    \"version\": 1,\n    \"profiles\": [ ]\n}\n";      // the ones you made yourself stay
      if (there(ep)) { vector<uint8_t> b = slurp(ep); t.assign(b.begin(), b.end()); } size_t at = t.find("\"profiles\""); if (at != string::npos) at = t.find('[', at); if (at == string::npos) warn("couldn't read " + ep + ", so the Launch window isn't set up"); else if (t.find("--only-run") == string::npos) { size_t q = t.find_first_not_of(" \t\r\n", at + 1); t.insert(at + 1, "\n        " + one + (q != string::npos && t[q] != ']' ? "," : "\n   ")); std::ofstream o(ep, std::ios::binary); o << t; if (!o) die("can't write into " + to); } }
    printf("TrenchBroom: set up in %s\n", to.c_str()); WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((g_gs + "\\wads\\*.wad").c_str(), &fd); int wads = 0;
    if (h != INVALID_HANDLE_VALUE) { do { ++wads; texturesOut(g_gs + "\\wads\\" + fd.cFileName, room + "\\textures\\" + baseOf(fd.cFileName)); } while (FindNextFileA(h, &fd)); FindClose(h); } if (!wads) warn("no .wad files in " + g_gs + "\\wads, so the test room has no textures");
    string pref = tb + "\\Preferences.json"; if (!there(pref)) { std::ofstream o(pref, std::ios::binary); o << "{\n    \"Games/GameStudio/Path\": \"" << utf8(slashes(room)) << "\"\n}\n"; printf("The test room is chosen as the project folder.\n"); }
    else printf("\nOne thing to do by hand: in TrenchBroom, File > Preferences > Games > GameStudio,\nset the game path to your project folder. For the test room that is\n  %s\n", room.c_str());
    { string proj = room; vector<uint8_t> b = slurp(pref); string t(b.begin(), b.end()), k = "\"Games/GameStudio/Path\""; size_t at = t.find(k); if (at != string::npos && (at = t.find('"', at + k.size())) != string::npos) { string s; for (++at; at < t.size() && t[at] != '"'; ++at) { if (t[at] == '\\' && at + 1 < t.size()) ++at; s += t[at] == '/' ? '\\' : t[at]; } if (!s.empty() && there(s)) proj = s; } writeList(to, proj, lookThrough(proj, true)); }
    { std::ofstream o(room + "\\Walk in the room.bat"); o << "@cd /d \"%~dp0\"\n@if not exist room.wmb echo Compile the room in TrenchBroom first. & pause & exit /b\n@start \"\" \"" << g_gs << "\\acknex.exe\" room.c\n"; }
    printf("\nDone. Now open room\\room.map in TrenchBroom, then Run > Compile Map > Compile.\n"); return 0;
}
static void hold() { DWORD l[2]; if (GetConsoleProcessList(l, 2) <= 1) { printf("\nPress Enter to close this window.\n"); fflush(stdout); getchar(); } }      // started by a double click
int main(int c, char** v) {
    string map, project, name; bool keep = false, go = false, only = false, list = false, wmps = false; vector<string> a(v + 1, v + c);
    for (size_t i = 0; i < a.size(); ++i) { if (a[i] == "--textures" && i + 2 < a.size()) return texturesOut(a[i + 1], a[i + 2]); else if (a[i] == "--gs" && i + 1 < a.size()) g_gs = a[++i]; else if (a[i] == "--project" && i + 1 < a.size()) project = a[++i]; else if (a[i] == "--name" && i + 1 < a.size()) name = a[++i]; else if (a[i] == "--keep") keep = true; else if (a[i] == "--run") go = true; else if (a[i] == "--list") list = true; else if (a[i] == "--wmp") wmps = true; else if (a[i] == "--settings") g_ask = true; else if (a[i] == "--only-run") go = only = g_box = true; else map = a[i]; }
    char mp[MAX_PATH]; GetModuleFileNameA(nullptr, mp, MAX_PATH); string me = g_me = dirOf(mp); if (list) { if (project.empty()) die("which project? Give --project and its folder"); findGs(me); Offer O = lookThrough(project, true); writeList(me, project, O); printf("%d models, %d actions, %d materials found. %d models were drawn anew.\nNow choose File > Reload Entity Definitions to see them.\n", (int)O.models.size(), (int)O.actions.size(), (int)O.mats.size(), O.made); return 0; } if (map.empty() && !only && !wmps) { atexit(hold); return setup(me); } findGs(me); if (ends(map, ".wmp")) { atexit(hold); return importWmp(map, project, false); }
    if (wmps) { if (project.empty()) die("which project? Give --project and its folder"); vector<string> w; walk(project, "", 6, [&](const string& r, const WIN32_FIND_DATAA&) { if (ends(r, ".wmp")) w.push_back(r); }); std::sort(w.begin(), w.end()); if (w.empty()) die("there are no .wmp files in " + project); for (string& f : w) { std::replace(f.begin(), f.end(), '/', '\\'); g_many = true; try { importWmp(project + "\\" + f, project, true); } catch (const string& e) { printf("ERROR: %s: %s\n", f.c_str(), e.c_str()); } g_many = false; g_warn = 0; } printf("Now open them with File > Open.\n"); return 0; }
    if (g_gs.empty() || !there(g_gs + "\\wwmp2wmb.exe")) die("GameStudio wasn't found. Write its folder into gamestudio.txt beside tb2gs.exe"); if (!only) { int r = level(map, project, name, keep); if (r || !go) return r; fflush(stdout); } return run(map, project, name);
}
