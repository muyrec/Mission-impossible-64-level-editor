// Files, folders, dialogs and the clipboard (Windows, with a Linux build for testing).
#include "app.h"
#include <SDL.h>
#include <SDL_syswm.h>
#include <cstdio>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#else
#include <sys/stat.h>
#endif
#ifdef __ANDROID__
#include <jni.h>
#include <unistd.h>
#endif

namespace app {
#ifdef __ANDROID__
// Calls a static String method of EditorActivity (Java) with String arguments; it waits while the file picker is open.
static std::string javaCall(const char* name, const char* sig, std::initializer_list<std::string> args) {
    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv(); jobject act = (jobject)SDL_AndroidGetActivity(); if (!env || !act) return {};
    jclass cls = env->GetObjectClass(act); jmethodID m = env->GetStaticMethodID(cls, name, sig); std::string out;
    if (m) {
        std::vector<jvalue> v; std::vector<jstring> refs;
        for (auto& a : args) { jstring j = env->NewStringUTF(a.c_str()); refs.push_back(j); jvalue x; x.l = j; v.push_back(x); }
        bool retBool = sig[strlen(sig) - 1] == 'Z';
        if (retBool) out = env->CallStaticBooleanMethodA(cls, m, v.data()) ? "1" : "";
        else { jstring r = (jstring)env->CallStaticObjectMethodA(cls, m, v.data()); if (r) { const char* c = env->GetStringUTFChars(r, nullptr); out = c; env->ReleaseStringUTFChars(r, c); env->DeleteLocalRef(r); } }
        for (jstring j : refs) env->DeleteLocalRef(j);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(cls); env->DeleteLocalRef(act);
    return out;
}
// file types the Android file picker should offer, from a pattern list like "*.z64;*.n64"
static std::string mimesFor(const char* patterns) {
    std::string p = patterns;
    if (p.find(".wav") != std::string::npos || p.find(".mp3") != std::string::npos) return "audio/*,application/ogg,video/mp4";
    return "*/*";
}
static std::map<std::string, std::string> g_pendingSave;   // file the editor will write -> where the person chose to save it
std::string sendEditsToGame(const std::string& path) { return javaCall("sendEdits", "(Ljava/lang/String;)Ljava/lang/String;", {path}); }
#endif

#ifdef _WIN32
static std::wstring W(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n); w.resize(n ? n - 1 : 0); return w; }
static std::string U(const std::wstring& w) { int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr); std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr); s.resize(n ? n - 1 : 0); return s; }
#endif

std::string configDir() {
    static std::string dir;
    if (!dir.empty()) return dir;
#ifdef _WIN32
    wchar_t p[MAX_PATH];
    if (SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, p) == S_OK) {
        std::wstring d = std::wstring(p) + L"\\MI64 Level Editor";
        CreateDirectoryW(d.c_str(), nullptr);
        dir = U(d);
    } else dir = ".";
#elif defined(__ANDROID__)
    const char* p = SDL_AndroidGetInternalStoragePath(); dir = p ? p : ".";
#else
    const char* h = getenv("HOME"); dir = std::string(h ? h : ".") + "/.config/mi64editor";
    mkdir((std::string(h ? h : ".") + "/.config").c_str(), 0755); mkdir(dir.c_str(), 0755);
#endif
    if (const char* o = getenv("MI64_CONFIG_DIR")) dir = o;
    return dir;
}
static FILE* openU(const std::string& path, const char* mode) {
#ifdef _WIN32
    return _wfopen(W(path).c_str(), W(mode).c_str());
#else
    return fopen(path.c_str(), mode);
#endif
}
bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    FILE* f = openU(path, "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0 || n > (256L << 20)) { fclose(f); return false; }
    out.resize(n); bool ok = fread(out.data(), 1, n, f) == (size_t)n; fclose(f); return ok;
}
bool writeFile(const std::string& path, const void* data, size_t n) {
    std::string tmp = path + ".tmp";
    FILE* f = openU(tmp, "wb"); if (!f) return false;
    bool ok = fwrite(data, 1, n, f) == n; ok = fclose(f) == 0 && ok;
    if (!ok) return false;
#ifdef _WIN32
    return MoveFileExW(W(tmp).c_str(), W(path).c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    if (rename(tmp.c_str(), path.c_str()) != 0) return false;
#ifdef __ANDROID__
    auto f2 = g_pendingSave.find(path);
    if (f2 != g_pendingSave.end()) { std::string uri = f2->second; g_pendingSave.erase(f2); bool ok2 = !javaCall("writeToUri", "(Ljava/lang/String;Ljava/lang/String;)Z", {uri, path}).empty(); unlink(path.c_str()); return ok2; }
#endif
    return true;
#endif
}

#ifdef _WIN32
static HWND mainHwnd() { SDL_Window* w = SDL_GL_GetCurrentWindow(); SDL_SysWMinfo info; SDL_VERSION(&info.version); return w && SDL_GetWindowWMInfo(w, &info) ? info.info.win.window : nullptr; }
static std::wstring filterOf(const char* name, const char* patterns) {
    std::wstring f = W(std::string(name) + " (" + patterns + ")"); f.push_back(0); f += W(patterns); f.push_back(0);
    f += L"All files (*.*)"; f.push_back(0); f += L"*.*"; f.push_back(0); f.push_back(0); return f;
}
#endif
// Dialogs. Tests can answer them through MI64_DIALOG_FILE (one path per line, used in order).
static bool testAnswer(std::string& out) {
    const char* p = getenv("MI64_DIALOG_FILE"); if (!p) return false;
    static int used = 0; std::ifstream f(p); std::string line; int i = 0;
    while (std::getline(f, line)) { if (i++ == used) { used++; out = line; return true; } }
    out.clear(); return true;
}
std::string openFileDialog(const char* title, const char* filterName, const char* patterns) {
    std::string t; if (testAnswer(t)) return t;
#ifdef _WIN32
    wchar_t buf[4096] = {0}; std::wstring flt = filterOf(filterName, patterns), ttl = W(title);
    OPENFILENAMEW o; memset(&o, 0, sizeof o); o.lStructSize = sizeof o; o.hwndOwner = mainHwnd(); o.lpstrFilter = flt.c_str(); o.lpstrFile = buf; o.nMaxFile = 4096;
    o.lpstrTitle = ttl.c_str(); o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    return GetOpenFileNameW(&o) ? U(buf) : std::string();
#elif defined(__ANDROID__)
    (void)title; (void)filterName; return javaCall("pickFile", "(Ljava/lang/String;)Ljava/lang/String;", {mimesFor(patterns)});
#else
    std::string cmd = std::string("zenity --file-selection --title='") + title + "' 2>/dev/null";
    FILE* p = popen(cmd.c_str(), "r"); if (!p) return {}; char b[4096] = {0}; if (!fgets(b, sizeof b, p)) b[0] = 0; pclose(p);
    std::string s(b); while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); return s;
#endif
}
std::string saveFileDialog(const char* title, const char* defName, const char* filterName, const char* pattern) {
    std::string t; if (testAnswer(t)) return t;
#ifdef _WIN32
    wchar_t buf[4096] = {0}; std::wstring def = W(defName); wcsncpy(buf, def.c_str(), 4095);
    std::wstring flt = filterOf(filterName, pattern), ttl = W(title), ext = W(strrchr(pattern, '.') ? strrchr(pattern, '.') + 1 : "");
    OPENFILENAMEW o; memset(&o, 0, sizeof o); o.lStructSize = sizeof o; o.hwndOwner = mainHwnd(); o.lpstrFilter = flt.c_str(); o.lpstrFile = buf; o.nMaxFile = 4096;
    o.lpstrTitle = ttl.c_str(); o.lpstrDefExt = ext.c_str(); o.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    return GetSaveFileNameW(&o) ? U(buf) : std::string();
#elif defined(__ANDROID__)
    (void)title; (void)filterName;
    std::string ext = strrchr(pattern, '.') ? strrchr(pattern, '.') : "";
    std::string mime = ext == ".wav" ? "audio/wav" : ext == ".txt" ? "text/plain" : "application/octet-stream";
    std::string uri = javaCall("createFile", "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;", {defName, mime}); if (uri.empty()) return {};
    std::string dir = configDir() + "/saving"; mkdir(dir.c_str(), 0755);
    std::string path = dir + "/" + defName; g_pendingSave[path] = uri; return path;
#else
    std::string cmd = std::string("zenity --file-selection --save --confirm-overwrite --filename='") + defName + "' 2>/dev/null";
    FILE* p = popen(cmd.c_str(), "r"); if (!p) return {}; char b[4096] = {0}; if (!fgets(b, sizeof b, p)) b[0] = 0; pclose(p);
    std::string s(b); while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); return s;
#endif
}
void setClipboard(const std::string& s) { SDL_SetClipboardText(s.c_str()); }

static std::map<std::string, std::string> g_set; static bool g_setLoaded = false;
static void loadSettings() {
    if (g_setLoaded) return; g_setLoaded = true;
    std::vector<uint8_t> b; if (!readFile(configDir() + "/settings.txt", b)) return;
    std::istringstream is(std::string(b.begin(), b.end())); std::string ln;
    while (std::getline(is, ln)) { size_t e = ln.find('='); if (e != std::string::npos) { std::string v = ln.substr(e + 1); if (!v.empty() && v.back() == '\r') v.pop_back(); g_set[ln.substr(0, e)] = v; } }
}
std::string settingGet(const std::string& key) { loadSettings(); auto f = g_set.find(key); return f == g_set.end() ? "" : f->second; }
void settingSet(const std::string& key, const std::string& v) {
    loadSettings(); g_set[key] = v; std::string s; for (auto& kv : g_set) s += kv.first + "=" + kv.second + "\n";
    writeFile(configDir() + "/settings.txt", s.data(), s.size());
}

}  // namespace app
