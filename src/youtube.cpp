// youtube.cpp  --  YouTube / YouTube Music playlists for the Custom station (see youtube.hpp).
#include "youtube.hpp"
#include "json_lite.hpp"
#include "server_music.hpp"

#include <windows.h>
#include <winhttp.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

namespace fm {
namespace {

using json::Json;
using json::JsonParser;

LogFn g_log = nullptr;
YtConfig g_cfg;
std::wstring g_tools, g_cache, g_cache_yt, g_cache_ne;
std::atomic<bool> g_ready{false};
std::atomic<bool> g_quit{false};
std::thread g_setup, g_cacher;
std::mutex g_mu;
std::condition_variable g_cv;
int g_cache_mb=2048, g_ne_cache_mb=2048; // cache policy, pins and queues are protected by g_mu
// NetEase audio lives in cache\netease-cache with its own limit; YouTube / SoundCloud in cache\youtube-cache.
static const std::wstring& cache_dir_for(const std::string& id)
{
    return netease_track(id) ? g_cache_ne : g_cache_yt;
}
bool g_prune=false, g_deferred_prune=false;
std::map<std::string,int> g_pinned;
std::deque<std::string> g_queue;              // songs waiting to be cached
std::string g_downloading;                    // the song being cached right now
// Preload: when a YouTube source starts playing, save many of its upcoming songs (a song count or
// a size, never more than the cache holds), then return to the usual few songs ahead. Songs
// already saved count. Runs once per source until the source or the preload settings change.
struct Preload {
    int mode=0, songs=50, mb=500;                 // mode: 0 off, 1 songs, 2 size
    std::string source;                           // the source being preloaded
    std::vector<std::string> ids;                 // its upcoming songs, in play order
    size_t pos=0;                                 // the next one to check
    int count=0;                                  // songs ready so far
    unsigned long long bytes=0;                   // their size
    bool done=true;
    unsigned gen=0;                               // bumped when the job restarts
    std::set<std::string> failed;                 // couldn't be saved: skipped this session
} g_pre;                                          // protected by g_mu
// Links added while running (yt_add), read by the setup thread after the ones from youtube.txt.
struct AddJob {
    std::string url;
    std::function<void(std::vector<YtTrack>, std::string)> done;
    bool retry_tools=false;
};
std::mutex g_add_mu;
std::condition_variable g_add_cv;
std::deque<AddJob> g_add;
std::atomic<bool> g_started{false};
std::mutex g_trial_mu;
std::set<std::string> g_trials;          // NetEase preview clips: don't cache or retry them this session
std::atomic<bool> g_cookie_warned{false};

#define L(...) do { if (g_log) g_log(__VA_ARGS__); } while (0)

std::string narrow(const std::wstring& w)
{
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

std::wstring widen(const std::string& s)
{
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.data(), n);
    return w;
}

bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
std::wstring q(const std::wstring& s) { return L"\"" + s + L"\""; }

// ---- processes ------------------------------------------------------------------------------
HANDLE open_nul()
{
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    const HANDLE h = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                                 OPEN_EXISTING, 0, nullptr);
    return h == INVALID_HANDLE_VALUE ? nullptr : h;
}

// Starts cmd hidden with the given standard handles (inheritable ones). Only these handles are
// passed on, so two tools started at the same time never hold each other's pipes open. With a job,
// the process (and what it starts) joins it before it runs.
HANDLE start_hidden(const std::wstring& cmd, HANDLE in, HANDLE out, HANDLE err, HANDLE job = nullptr,
                    DWORD priority = BELOW_NORMAL_PRIORITY_CLASS)
{
    HANDLE list[3];
    DWORD n = 0;
    for (HANDLE h : {in, out, err})
        if (h && std::find(list, list + n, h) == list + n) list[n++] = h;
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<char> mem(size);
    auto* attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(mem.data());
    if (!InitializeProcThreadAttributeList(attrs, 1, 0, &size)) return nullptr;
    if (n) UpdateProcThreadAttribute(attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, list, n * sizeof(HANDLE), nullptr, nullptr);
    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = in;
    si.StartupInfo.hStdOutput = out;
    si.StartupInfo.hStdError = err;
    si.lpAttributeList = attrs;
    PROCESS_INFORMATION pi{};
    std::wstring c = cmd;
    const BOOL ok = CreateProcessW(nullptr, c.data(), nullptr, nullptr, n ? TRUE : FALSE,
                                   CREATE_NO_WINDOW | priority | CREATE_SUSPENDED |
                                       EXTENDED_STARTUPINFO_PRESENT,
                                   nullptr, g_tools.c_str(), &si.StartupInfo, &pi);
    DeleteProcThreadAttributeList(attrs);
    if (!ok) return nullptr;
    if (job) AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    return pi.hProcess;
}

// Starts cmd hidden with stdout on a pipe; returns the process and the pipe's read end.
bool spawn(const std::wstring& cmd, HANDLE& proc, HANDLE& out_read)
{
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 1 << 20)) return false;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    HANDLE nul = open_nul();
    const HANDLE p = start_hidden(cmd, nullptr, wr, nul);
    CloseHandle(wr);
    if (nul) CloseHandle(nul);
    if (!p) { CloseHandle(rd); return false; }
    proc = p;
    out_read = rd;
    return true;
}

// Runs cmd and returns its stdout (and exit code). Gives up after timeout_ms.
bool run(const std::wstring& cmd, std::string& out, DWORD timeout_ms, DWORD* code = nullptr)
{
    HANDLE proc, rd;
    out.clear();
    if (!spawn(cmd, proc, rd)) return false;
    const ULONGLONG t0 = GetTickCount64();
    char buf[65536];
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr)) break;   // writer closed
        if (avail) {
            DWORD n = 0;
            if (!ReadFile(rd, buf, std::min<DWORD>(avail, sizeof buf), &n, nullptr) || !n) break;
            out.append(buf, n);
            continue;
        }
        if (WaitForSingleObject(proc, 20) == WAIT_OBJECT_0) {
            // Drain what is left.
            DWORD n = 0;
            while (PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr) && avail &&
                   ReadFile(rd, buf, std::min<DWORD>(avail, sizeof buf), &n, nullptr) && n)
                out.append(buf, n);
            break;
        }
        if (GetTickCount64() - t0 > timeout_ms || g_quit) { TerminateProcess(proc, 1); break; }
    }
    DWORD c = 1;
    WaitForSingleObject(proc, 2000);
    GetExitCodeProcess(proc, &c);
    if (code) *code = c;
    CloseHandle(rd);
    CloseHandle(proc);
    return true;
}

// ---- NetEase Cloud Music login cookie (netease-cookies.txt) ---------------------------------
struct NeteaseCookieInfo {
    bool has_music_u = false;
    std::string header;   // "MUSIC_U=...; __csrf=..."
};

bool ends_with(const std::string& s, const std::string& tail)
{
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// Netscape cookie file: domain, tail, path, secure, expiry, name, value (tab separated).
// "#HttpOnly_" lines are cookies, other # lines are comments. Only 163.com cookies count.
NeteaseCookieInfo parse_netease_cookie_text(const std::string& text)
{
    std::map<std::string, std::string> jar;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(pos, end - pos);
        pos = end + (end < text.size() ? 1 : 0);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (line.rfind("#HttpOnly_", 0) == 0) line.erase(0, 10);
        else if (line[0] == '#') continue;
        std::vector<std::string> f;
        size_t start = 0;
        for (;;) {
            const size_t tab = line.find('\t', start);
            if (tab == std::string::npos) { f.push_back(line.substr(start)); break; }
            f.push_back(line.substr(start, tab - start));
            start = tab + 1;
        }
        if (f.size() < 7) continue;
        std::string domain = f[0];
        for (char& c : domain) c = (char)std::tolower((unsigned char)c);
        if (domain != "163.com" && !ends_with(domain, ".163.com")) continue;
        if (f[5].empty()) continue;
        if (f[5] == "MUSIC_U" && f[6].empty()) continue;
        jar[f[5]] = f[6];
    }
    NeteaseCookieInfo out;
    for (const auto& [name, value] : jar) {
        if (!out.header.empty()) out.header += "; ";
        out.header += name + "=" + value;
        if (name == "MUSIC_U") out.has_music_u = true;
    }
    return out;
}

NeteaseCookieInfo read_netease_cookie_file(const std::wstring& path)
{
    NeteaseCookieInfo info;
    if (path.empty()) return info;
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return info;
    std::string text;
    char buf[4096];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        text.append(buf, n);
        if (text.size() > (1u << 20)) break;
    }
    fclose(f);
    if (text.size() >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB &&
        (unsigned char)text[2] == 0xBF)
        text.erase(0, 3);
    return parse_netease_cookie_text(text);
}

bool cookie_configured_at(const std::wstring& path)
{
    return read_netease_cookie_file(path).has_music_u;
}

double parse_seconds(const std::string& text)
{
    size_t i = 0;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) ++i;
    if (i >= text.size()) return 0;
    char* end = nullptr;
    const double v = std::strtod(text.c_str() + i, &end);
    return end != text.c_str() + i && v > 0 ? v : 0;
}

// Actual decoded length of an audio file, capped at 40 s: a preview clip ends at about 30 s,
// while a full song fills the cap. 8000 Hz mono s16le keeps the probe buffer and CPU small.
double audio_seconds(const std::wstring& path, const std::wstring& ffmpeg_exe)
{
    if (!exists(ffmpeg_exe) || !exists(path)) return 0;
    std::string out;
    DWORD code = 1;
    const std::wstring cmd = q(ffmpeg_exe) + L" -hide_banner -loglevel error -nostdin -i " + q(path) +
                             L" -t 40 -vn -f s16le -ac 1 -ar 8000 pipe:1";
    if (!run(cmd, out, 30000, &code)) return 0;
    if (out.size() < 16000) return 0; // under a second: not a readable song
    return out.size() / 16000.0;
}

double audio_seconds_cached(const std::wstring& path)
{
    return audio_seconds(path, g_tools + L"\\ffmpeg.exe");
}

// A NetEase preview is about 30 s although the song is much longer (cookie missing or expired).
bool trial_clip(double metadata_seconds, double actual_seconds)
{
    return metadata_seconds >= 75.0 && actual_seconds >= 15.0 && actual_seconds <= 33.0 &&
           actual_seconds < metadata_seconds * 0.6;
}

bool is_trial_id(const std::string& id)
{
    std::lock_guard<std::mutex> lk(g_trial_mu);
    return g_trials.count(id) != 0;
}

void mark_trial_id(const std::string& id)
{
    std::lock_guard<std::mutex> lk(g_trial_mu);
    g_trials.insert(id);
}

// YouTube's titles in the language of Windows: without it YouTube answers in English and shows a translated
// title where the uploader gave one, so German videos came with English titles (issue #81).
std::wstring youtube_lang_arg()
{
    static const std::wstring arg = [] {
        wchar_t name[LOCALE_NAME_MAX_LENGTH] = {};
        if (!LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), name, LOCALE_NAME_MAX_LENGTH, 0))
            return std::wstring();
        std::wstring tag = name;   // "de-DE", "zh-TW", ...
        std::wstring lang = tag.substr(0, tag.find(L'-'));
        if (lang == L"zh") lang = (tag == L"zh-TW" || tag == L"zh-HK" || tag == L"zh-MO") ? L"zh-Hant" : L"zh-Hans";
        if (lang.empty() || lang == L"en" || lang.size() > 8 ||
            lang.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzHantHans-") != std::wstring::npos)
            return std::wstring();   // English is YouTube's default anyway
        return L" --extractor-args " + q(L"youtube:lang=" + lang);
    }();
    return arg;
}

std::wstring ytdlp_cmd(const std::wstring& args)
{
    std::wstring cmd = q(g_tools + L"\\yt-dlp.exe") + L" --no-config --no-warnings --js-runtimes " +
                       q(L"deno:" + g_tools + L"\\deno.exe") + L" --ffmpeg-location " + q(g_tools) +
                       youtube_lang_arg();
    // NetEase only: cookie file enables VIP / higher quality; never send it to YouTube or SoundCloud.
    if (args.find(L"music.163.com") != std::wstring::npos && !g_cfg.dir.empty()) {
        const std::wstring cookies = g_cfg.dir + L"\\netease-cookies.txt";
        if (cookie_configured_at(cookies)) cmd += L" --cookies " + q(cookies);
    }
    return cmd + L" " + args;
}

// ---- downloads ------------------------------------------------------------------------------
bool download(const std::wstring& url, const std::wstring& file)
{
    URL_COMPONENTS uc{sizeof uc};
    wchar_t host[256], path[4096];
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 4096;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) return false;
    HINTERNET ses = WinHttpOpen(L"GTA6CustomRadio/1.2", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
    if (!ses) ses = WinHttpOpen(L"GTA6CustomRadio/1.2", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!ses) return false;
    HINTERNET con = WinHttpConnect(ses, host, uc.nPort, 0);
    HINTERNET req = con ? WinHttpOpenRequest(con, L"GET", path, nullptr, nullptr, nullptr,
                                             uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    bool ok = false;
    if (req && WinHttpSendRequest(req, nullptr, 0, nullptr, 0, 0, 0) && WinHttpReceiveResponse(req, nullptr)) {
        DWORD status = 0, sz = sizeof status;
        WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &sz, nullptr);
        if (status == 200) {
            const std::wstring tmp = file + L".download";
            if (FILE* f = _wfopen(tmp.c_str(), L"wb")) {
                std::vector<char> buf(1 << 16);
                unsigned long long total = 0, next_log = 20ull << 20;
                ok = true;
                for (;;) {
                    DWORD got = 0;
                    if (!WinHttpReadData(req, buf.data(), (DWORD)buf.size(), &got)) { ok = false; break; }
                    if (!got) break;
                    fwrite(buf.data(), 1, got, f);
                    total += got;
                    if (total >= next_log) { L("youtube: ... %llu MB", total >> 20); next_log += 20ull << 20; }
                    if (g_quit) { ok = false; break; }
                }
                fclose(f);
                if (ok) ok = MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
                if (!ok) DeleteFileW(tmp.c_str());
            }
        } else {
            L("youtube: download failed (HTTP %lu)", status);
        }
    }
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    WinHttpCloseHandle(ses);
    return ok;
}

bool find_file(const std::wstring& dir, const std::wstring& name, std::wstring& found, int depth = 0)
{
    if (depth > 4) return false;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = false;
    do {
        const std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        const std::wstring full = dir + L"\\" + n;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok = find_file(full, name, found, depth + 1);
        else if (_wcsicmp(n.c_str(), name.c_str()) == 0) { found = full; ok = true; }
    } while (!ok && FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

void remove_tree(const std::wstring& dir)
{
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring n = fd.cFileName;
            if (n == L"." || n == L"..") continue;
            const std::wstring full = dir + L"\\" + n;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) remove_tree(full);
            else DeleteFileW(full.c_str());
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}

// Downloads a zip and takes one exe out of it (Windows' own tar.exe unpacks zips).
bool fetch_from_zip(const std::wstring& url, const std::wstring& exe, const char* what)
{
    const std::wstring zip = g_tools + L"\\" + exe + L".zip";
    const std::wstring tmp = g_tools + L"\\unpack-" + exe;
    L("youtube: downloading %s ...", what);
    if (!download(url, zip)) { L("youtube: could not download %s", what); return false; }
    remove_tree(tmp);
    CreateDirectoryW(tmp.c_str(), nullptr);
    wchar_t sys[MAX_PATH];
    GetSystemDirectoryW(sys, MAX_PATH);
    std::string out;
    DWORD code = 1;
    run(q(std::wstring(sys) + L"\\tar.exe") + L" -xf " + q(zip) + L" -C " + q(tmp), out, 600000, &code);
    std::wstring found;
    bool ok = find_file(tmp, exe, found) &&
              MoveFileExW(found.c_str(), (g_tools + L"\\" + exe).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED);
    remove_tree(tmp);
    DeleteFileW(zip.c_str());
    L(ok ? "youtube: %s ready" : "youtube: could not unpack %s", what);
    return ok;
}

bool ensure_tools()
{
    CreateDirectoryW(g_tools.c_str(), nullptr);
    const bool had_ytdlp = exists(g_tools + L"\\yt-dlp.exe");
    bool ok = true;
    if (!had_ytdlp || !exists(g_tools + L"\\deno.exe") || !exists(g_tools + L"\\ffmpeg.exe")) {
        if (!g_cfg.auto_download) {
            L("youtube: yt-dlp.exe, deno.exe and ffmpeg.exe are needed in %s (auto download is off)",
              narrow(g_tools).c_str());
            return false;
        }
        L("youtube: first use: downloading the tools YouTube needs (about 150 MB, once)");
    }
    if (!had_ytdlp) {
        L("youtube: downloading yt-dlp ...");
        ok &= download(L"https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe", g_tools + L"\\yt-dlp.exe");
        L(ok ? "youtube: yt-dlp ready" : "youtube: could not download yt-dlp");
    }
    if (ok && !exists(g_tools + L"\\deno.exe"))
        ok &= fetch_from_zip(L"https://github.com/denoland/deno/releases/latest/download/deno-x86_64-pc-windows-msvc.zip",
                             L"deno.exe", "deno");
    if (ok && !exists(g_tools + L"\\ffmpeg.exe"))
        ok &= fetch_from_zip(L"https://github.com/yt-dlp/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip",
                             L"ffmpeg.exe", "ffmpeg");
    if (ok && had_ytdlp && g_cfg.auto_update) {
        std::string out;
        run(q(g_tools + L"\\yt-dlp.exe") + L" -U", out, 120000);
        if (out.find("Updated yt-dlp") != std::string::npos) L("youtube: yt-dlp updated");
    }
    return ok;
}

bool all_digits(const std::string& s) { return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos; }

// A SoundCloud entry: its "sc-" id (from its id, or the number in an api.soundcloud.com/tracks/ link);
// empty when it isn't one, or has no track number.
bool soundcloud_entry(const Json& j)
{
    const std::string key = j.s("ie_key").empty() ? j.s("extractor_key") : j.s("ie_key");
    return key.rfind("Soundcloud", 0) == 0 || j.s("url").find("soundcloud.com") != std::string::npos ||
           j.s("webpage_url").find("soundcloud.com") != std::string::npos;
}
std::string soundcloud_id(const Json& j)
{
    std::string n = j.s("id");
    if (!all_digits(n)) {
        const std::string u = j.s("url");
        const size_t at = u.find("/tracks/");
        n = at == std::string::npos ? std::string() : u.substr(at + 8, u.find_first_not_of("0123456789", at + 8) - (at + 8));
    }
    return all_digits(n) ? "sc-" + n : std::string();
}

// A NetEase Cloud Music entry: yt-dlp's Netease extractor (or a music.163.com page URL).
bool netease_entry(const Json& j)
{
    const std::string key = server::lower(j.s("ie_key").empty() ? j.s("extractor_key") : j.s("ie_key"));
    return key.rfind("netease", 0) == 0 ||
           j.s("url").find("music.163.com") != std::string::npos ||
           j.s("webpage_url").find("music.163.com") != std::string::npos;
}
std::string netease_id(const Json& j)
{
    std::string n = j.s("id");
    if (!all_digits(n)) {
        // Flat playlists may only carry a page URL. Both /song?id= and /#/song?id= end in "id=<digits>".
        for (const char* k : {"webpage_url", "url"}) {
            const std::string u = j.s(k);
            const size_t at = u.find("id=");
            if (at == std::string::npos) continue;
            const size_t beg = at + 3;
            const size_t end = u.find_first_not_of("0123456789", beg);
            n = u.substr(beg, end == std::string::npos ? std::string::npos : end - beg);
            if (all_digits(n)) break;
        }
    }
    return all_digits(n) ? "ne-" + n : std::string();
}

YtTrack track_from(const Json& j)
{
    YtTrack t;
    const bool netease = netease_entry(j);
    t.id = soundcloud_entry(j) ? soundcloud_id(j) : netease ? netease_id(j) : j.s("id");
    t.title = j.s("title");
    t.duration = j.n("duration");
    std::string a = j.s("artist");
    if (a.empty()) a = j.s("channel");
    if (a.empty()) a = j.s("uploader");
    const std::string topic = " - Topic";
    if (a.size() > topic.size() && a.compare(a.size() - topic.size(), topic.size(), topic) == 0) a.resize(a.size() - topic.size());
    t.artist = a;
    // "Artist - Title" in the title of a normal upload: split it when the channel isn't the artist.
    const size_t sep = t.title.find(" - ");
    if (sep != std::string::npos && j.s("artist").empty() && j.s("channel").find(" - Topic") == std::string::npos) {
        t.artist = t.title.substr(0, sep);
        t.title = t.title.substr(sep + 3);
    }
    for (auto* s : {&t.title, &t.artist})
        for (auto& c : *s)
            if (c == '~') c = '-';
    return t;
}

std::vector<YtTrack> list(const std::string& url, std::string* name = nullptr, bool full = false)
{
    std::vector<YtTrack> out;
    std::string json;
    DWORD code = 1;
    // full: every song's own page too (slow). A SoundCloud set lists only track numbers without it.
    run(ytdlp_cmd((full ? L"-i -J " : L"--flat-playlist -J ") + q(widen(url))), json, full ? 900000 : 180000, &code);
    if (code != 0) L("youtube: yt-dlp failed (exit %u) reading %s", code, url.c_str());
    Json root;
    JsonParser ps{json.data(), json.data() + json.size()};
    if (json.empty() || !ps.value(root) || root.kind != Json::Obj) return out;
    if (name) *name = root.s("title");
    bool untitled = false;
    if (const Json* entries = root.get("entries"); entries && entries->kind == Json::Arr) {
        for (const Json& e : entries->arr) {
            if (e.kind != Json::Obj) continue;
            YtTrack t = track_from(e);
            // Skip deleted / private videos in playlists.
            if (soundcloud_track(t.id)) {
                untitled = untitled || t.title.empty();
                out.push_back(std::move(t));
            } else if (netease_track(t.id)) {
                out.push_back(std::move(t));
            } else if (t.id.size() == 11 && t.title != "[Deleted video]" && t.title != "[Private video]") {
                out.push_back(std::move(t));
            }
        }
    } else {
        YtTrack t = track_from(root);
        if (!t.id.empty()) out.push_back(std::move(t));
    }
    if (untitled && !full && !g_quit) {
        L("youtube: SoundCloud only gave track numbers for %s; reading each song's name (takes a while for a big set)",
          url.c_str());
        std::string full_name;
        auto named = list(url, &full_name, true);
        if (!named.empty()) {
            if (name && !full_name.empty()) *name = full_name;
            return named;
        }
    }
    return out;
}

// ---- disk cache -----------------------------------------------------------------------------
static void prune_dir(const std::wstring& dir, int limit_mb)
{
    struct F { std::wstring path; std::string id; unsigned long long size; FILETIME used; };
    std::vector<F> files;
    unsigned long long total = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        const auto n=narrow(fd.cFileName);
        // Delete only completed YouTube / SoundCloud / NetEase audio, never partial downloads or unrelated user files.
        const auto dot=n.find('.');
        if (dot==std::string::npos) continue;
        const auto id=n.substr(0,dot);
        const bool youtube_id=dot==11 &&
            id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos;
        if (!youtube_id && !soundcloud_track(id) && !netease_track(id)) continue;
        const auto ext=n.substr(dot+1);
        if (ext!="webm" && ext!="m4a" && ext!="mp4" && ext!="opus" && ext!="ogg" && ext!="mp3" && ext!="aac") continue;
        const unsigned long long sz = (unsigned long long)fd.nFileSizeHigh << 32 | fd.nFileSizeLow;
        files.push_back({dir + L"\\" + fd.cFileName, id, sz, fd.ftLastWriteTime});
        total += sz;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(files.begin(), files.end(), [](const F& a, const F& b) { return CompareFileTime(&a.used, &b.used) < 0; });
    for (const F& f : files) {
        std::lock_guard<std::mutex> lk(g_mu);
        if (g_quit || !limit_mb || total <= ((unsigned long long)limit_mb << 20)) break;
        if (g_pinned.count(f.id)) { g_deferred_prune=true; continue; }
        if (DeleteFileW(f.path.c_str())) total -= f.size;
    }
}

void prune_cache()
{
    prune_dir(g_cache_yt, g_cache_mb);
    prune_dir(g_cache_ne, g_ne_cache_mb);
}

unsigned long long file_size(const std::wstring& path)
{
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) return 0;
    return (unsigned long long)a.nFileSizeHigh << 32 | a.nFileSizeLow;
}

// Marks a saved song as just used, so trimming the cache removes other songs first.
void touch(const std::wstring& path)
{
    HANDLE h = CreateFileW(path.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    SetFileTime(h, nullptr, nullptr, &now);
    CloseHandle(h);
}

// The most the preload may hold: its own target, and never more than 95% of the cache, so the
// songs it saves aren't trimmed away again. Called with g_mu held.
unsigned long long preload_limit()
{
    unsigned long long limit = ((unsigned long long)std::max(g_cache_mb, g_ne_cache_mb) << 20) / 20 * 19;
    if (g_pre.mode == 2) limit = std::min(limit, (unsigned long long)std::max(0, g_pre.mb) << 20);
    return limit;
}

bool preload_pending() // with g_mu held
{
    return g_pre.mode && !g_pre.done && (g_cache_mb || g_ne_cache_mb) && g_ready && g_pre.pos < g_pre.ids.size();
}

void finish_preload(const char* why) // with g_mu held
{
    if (g_pre.done) return;
    g_pre.done = true;
    L("youtube: preload of %s finished (%s): %d song(s) ready, %.0f MiB; back to the usual few songs ahead",
      g_pre.source.c_str(), why, g_pre.count, g_pre.bytes / 1048576.0);
}

// The next preload song to download; empty when the preload is finished or another job wins.
// Counts the songs already saved on the way.
std::string next_preload()
{
    for (;;) {
        std::string id;
        unsigned gen;
        {
            std::lock_guard<std::mutex> lk(g_mu);
            if (g_quit || !g_queue.empty() || g_prune || !preload_pending()) return {};
            id = g_pre.ids[g_pre.pos];
            gen = g_pre.gen;
        }
        std::wstring have;
        bool skip = id.empty() || server_songs(id) || is_trial_id(id) ||
                    !(netease_track(id) ? g_ne_cache_mb : g_cache_mb);
        {
            std::lock_guard<std::mutex> lk(g_mu);
            skip = skip || g_pre.failed.count(id);
        }
        const bool cached = !skip && yt_cached(id, have);
        if (cached) touch(have);
        const unsigned long long size = cached ? file_size(have) : 0;
        std::lock_guard<std::mutex> lk(g_mu);
        if (gen != g_pre.gen) continue;   // restarted meanwhile: look again
        if (!skip && !cached) {
            // Would the next song push the preload over its limit? Stop before it, unless
            // nothing is ready yet.
            if (g_pre.count && g_pre.bytes + (g_pre.bytes / g_pre.count) > preload_limit()) {
                finish_preload("size limit reached");
                return {};
            }
            g_downloading = id;
            return id;
        }
        ++g_pre.pos;
        if (cached) { ++g_pre.count; g_pre.bytes += size; }
        if (g_pre.mode == 1 && g_pre.count >= g_pre.songs) finish_preload("song count reached");
        else if (g_pre.bytes >= preload_limit()) finish_preload("size limit reached");
        else if (g_pre.pos >= g_pre.ids.size()) finish_preload("no more songs in the source");
    }
}

void cacher()
{
    for (;;) {
        std::string id;
        bool preload = false;
        {
            std::unique_lock<std::mutex> lk(g_mu);
            g_cv.wait(lk, [] { return g_quit || g_prune || !g_queue.empty() || preload_pending(); });
            if (g_quit) return;
            if (g_prune) {
                g_prune=false; g_deferred_prune=false;
                lk.unlock(); prune_cache(); continue;
            }
            if (!g_queue.empty()) {   // the songs about to play come first
                id = g_queue.front();
                g_queue.pop_front();
                g_downloading = id;
            }
        }
        if (id.empty()) {
            id = next_preload();
            if (id.empty()) continue;
            preload = true;
        }
        struct Done { ~Done() { std::lock_guard<std::mutex> lk(g_mu); g_downloading.clear(); } } done;
        if (is_trial_id(id)) continue;
        const bool ne_id = netease_track(id);
        if (!(ne_id ? g_ne_cache_mb : g_cache_mb)) continue;
        std::wstring have;
        if (yt_cached(id, have)) continue;
        std::string out;
        DWORD code = 1;
        const auto t0 = GetTickCount64();
        std::wstring dl = L"-f bestaudio/best --no-playlist --no-mtime";
        // NetEase: also report the song's real length, so a short preview from a missing/expired
        // cookie can be told apart from a genuinely short track.
        // --print implies --simulate, so --no-simulate keeps the actual download.
        if (ne_id) dl += L" --print duration --no-simulate";
        dl += L" -o " + q(cache_dir_for(id) + L"\\" + widen(id) + L".%(ext)s") + L" " + q(widen(yt_page_url(id)));
        run(ytdlp_cmd(dl), out, 600000, &code);
        const double secs = (GetTickCount64() - t0) / 1000.0;
        if (yt_cached(id, have)) {
            if (ne_id) {
                const double full_seconds = parse_seconds(out);
                const double got_seconds = full_seconds >= 75.0 ? audio_seconds_cached(have) : 0.0;
                if (trial_clip(full_seconds, got_seconds)) {
                    mark_trial_id(id);
                    if (!g_cookie_warned.exchange(true))
                        L("netease: 30-second preview only (cookie expired or account has no full-track access)");
                    DeleteFileW(have.c_str());   // don't keep a 30 s preview as the cached song
                    continue;
                }
            }
            L("youtube: saved %s%s in %.1f s (%.1f MiB)", id.c_str(), preload ? " (preload)" : "", secs,
              file_size(have) / 1048576.0);
            prune_cache();
        } else {
            L("youtube: couldn't save %s%s (yt-dlp exit code %lu after %.1f s)", id.c_str(), preload ? " (preload)" : "",
              (unsigned long)code, secs);
            if (preload) {   // skip it, or the preload would retry it forever
                std::lock_guard<std::mutex> lk(g_mu);
                g_pre.failed.insert(id);   // and after the next song change too
                if (g_pre.pos < g_pre.ids.size() && g_pre.ids[g_pre.pos] == id) ++g_pre.pos;
                if (!g_pre.done && g_pre.pos >= g_pre.ids.size()) finish_preload("no more songs in the source");
            }
        }
    }
}

// The video id of a link to one video (watch?v=..., youtu.be/..., /shorts/...); empty for a playlist.
std::string single_video_id(const std::string& url)
{
    if (url.find("list=") != std::string::npos) return {};
    size_t at = std::string::npos;
    for (const char* k : {"?v=", "&v=", "youtu.be/", "/shorts/"})
        if (const size_t p = url.find(k); p != std::string::npos) { at = p + strlen(k); break; }
    if (at == std::string::npos || at + 11 > url.size()) return {};
    const std::string id = url.substr(at, 11);
    for (char c : id)
        if (!isalnum((unsigned char)c) && c != '-' && c != '_') return {};
    return id;
}

bool http_get_music_account(const std::string& cookie_header, std::string& out, DWORD& status)
{
    out.clear();
    status = 0;
    const std::wstring url = L"https://music.163.com/api/nuser/account/get";
    URL_COMPONENTS uc{sizeof uc};
    wchar_t host[256] = {}, path[1024] = {};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(url.c_str(), (DWORD)url.size(), 0, &uc)) return false;
    HINTERNET ses = WinHttpOpen(L"GTA6CustomRadio/1.3", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
    if (!ses) ses = WinHttpOpen(L"GTA6CustomRadio/1.3", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!ses) return false;
    WinHttpSetTimeouts(ses, 4000, 4000, 5000, 5000);
    HINTERNET con = WinHttpConnect(ses, host, uc.nPort, 0);
    HINTERNET req = con ? WinHttpOpenRequest(con, L"GET", path, nullptr, nullptr, nullptr,
                                             uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)
                        : nullptr;
    bool ok = false;
    if (req) {
        std::wstring headers = L"Accept: application/json\r\nReferer: https://music.163.com/\r\n"
                               L"User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64)\r\n";
        if (!cookie_header.empty()) headers += L"Cookie: " + widen(cookie_header) + L"\r\n";
        if (WinHttpSendRequest(req, headers.c_str(), (DWORD)-1L, nullptr, 0, 0, 0) &&
            WinHttpReceiveResponse(req, nullptr)) {
            DWORD st = 0, sz = sizeof st;
            WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &st, &sz, nullptr);
            status = st;
            if (st == 200) {
                for (;;) {
                    DWORD avail = 0;
                    if (!WinHttpQueryDataAvailable(req, &avail)) break;
                    if (!avail) { ok = true; break; }
                    std::vector<char> buf(std::min<DWORD>(avail, 1u << 16));
                    DWORD got = 0;
                    if (!WinHttpReadData(req, buf.data(), (DWORD)buf.size(), &got) || !got) break;
                    out.append(buf.data(), got);
                    if (out.size() >= (1u << 20)) { ok = true; break; }
                }
            }
        }
    }
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    WinHttpCloseHandle(ses);
    return ok;
}

std::string login_message_from_json(const std::string& body)
{
    Json root;
    JsonParser ps{body.data(), body.data() + body.size()};
    if (body.empty() || !ps.value(root) || root.kind != Json::Obj)
        return "NetEase Cloud Music login: invalid response from NetEase. Try again.";
    const Json* data = &root;
    if (!root.get("account") && !root.get("profile")) {
        if (const Json* inner = root.get("data"); inner && inner->kind == Json::Obj) data = inner;
    }
    const Json* account = data->get("account");
    const Json* profile = data->get("profile");
    const bool has_account = account && account->kind == Json::Obj;
    const bool has_profile = profile && profile->kind == Json::Obj;
    if (!has_account && !has_profile)
        return "NetEase Cloud Music login: cookie expired. Export a fresh netease-cookies.txt and restart the game.";
    std::string nick = has_profile ? profile->s("nickname") : std::string();
    if (nick.empty() && has_account) nick = account->s("userName");
    if (nick.empty()) nick = "NetEase user";
    int vip = has_profile ? (int)profile->n("vipType") : 0;
    if (vip <= 0 && has_account) vip = (int)account->n("vipType");
    const std::string plan = vip <= 0 ? "no VIP" : "VIP type " + std::to_string(vip);
    return "NetEase Cloud Music login: signed in as " + nick + " (" + plan + ").";
}

std::string read_small_file(const std::wstring& path, size_t max_bytes = 4096)
{
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return {};
    std::string out;
    char buf[512];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        out.append(buf, n);
        if (out.size() >= max_bytes) break;
    }
    fclose(f);
    return out;
}

bool write_small_file(const std::wstring& path, const std::string& text)
{
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size() && fflush(f) == 0;
    fclose(f);
    return ok;
}

std::string cookie_file_token(const std::wstring& path)
{
    WIN32_FILE_ATTRIBUTE_DATA fa{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fa)) return {};
    const unsigned long long size = ((unsigned long long)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
    const unsigned long long when = ((unsigned long long)fa.ftLastWriteTime.dwHighDateTime << 32) | fa.ftLastWriteTime.dwLowDateTime;
    return std::to_string(when) + ":" + std::to_string(size);
}

// Once per cookie file: old 30-second NetEase previews saved before the cookie was configured
// would otherwise keep playing from the cache. Runs on the setup thread after the lists load.
void maybe_clear_trial_cache()
{
    const std::wstring cookies = g_cfg.dir + L"\\netease-cookies.txt";
    if (!cookie_configured_at(cookies)) return;
    const std::wstring marker = g_cache + L"\\.netease-trials-cleaned";
    const std::string token = cookie_file_token(cookies);
    if (token.empty() || read_small_file(marker) == token) return;
    const int removed = netease_clear_trial_cache(g_cfg.dir);
    if (removed < 0) return; // ffmpeg not there yet; try again next start
    if (removed > 0) L("netease: cleared %d old preview clip(s) from cache", removed);
    write_small_file(marker, token);
}

void setup(std::vector<std::string> urls, std::function<void(int, std::vector<YtTrack>)> on_list)
{
    auto activate_tools=[] {
        if (!ensure_tools()) return false;
        g_ready=true;
        return true;
    };
    bool tools=activate_tools();
    if (!tools) {
        L("youtube: the tools aren't available, so the YouTube playlists can't play (see the lines above)");
        for (size_t i = 0; i < urls.size(); ++i) on_list((int)i, {});
    } else {
        for (size_t i = 0; i < urls.size() && !g_quit; ++i) {
            L("youtube: reading %s", urls[i].c_str());
            auto tracks = list(urls[i]);
            L("youtube: %zu song(s) in %s", tracks.size(), urls[i].c_str());
            on_list((int)i, std::move(tracks));
        }
    }
    if (tools && !g_quit) maybe_clear_trial_cache();
    // Then the links added while the game runs.
    for (;;) {
        AddJob job;
        {
            std::unique_lock<std::mutex> lk(g_add_mu);
            g_add_cv.wait(lk, [] { return g_quit || !g_add.empty(); });
            if (g_quit) return;
            job = std::move(g_add.front());
            g_add.pop_front();
        }
        std::string name;
        std::vector<YtTrack> tracks;
        if (!tools && job.retry_tools) tools=activate_tools(); // only on an explicit retry
        if (tools) {
            // A link to one video: start downloading it now, while the link is read (YouTube makes every
            // download wait a few seconds first), so it's ready sooner when you switch to it.
            if (const std::string id = single_video_id(job.url); !id.empty()) yt_prefetch({id});
            L("youtube: reading added link %s", job.url.c_str());
            tracks = list(job.url, &name);
            L("youtube: %zu song(s) in %s", tracks.size(), job.url.c_str());
        }
        job.done(std::move(tracks), std::move(name));
    }
}

} // namespace

// Move old cache files from cache\ into the two per-source folders. Only known song files move;
// the marker, plex/subsonic folders and unrelated user files stay where they are.
static void migrate_cache_dirs(const std::wstring& root, const std::wstring& cache,
                               const std::wstring& yt, const std::wstring& ne)
{
    CreateDirectoryW(yt.c_str(), nullptr);
    CreateDirectoryW(ne.c_str(), nullptr);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((cache + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    int moved_ne = 0, moved_yt = 0;
    do {
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        const std::wstring n = fd.cFileName;
        const size_t dot = n.find_last_of(L'.');
        if (dot == std::wstring::npos || dot == 0) continue;
        const std::wstring ext = n.substr(dot);
        if (ext != L".mp3" && ext != L".m4a" && ext != L".webm" && ext != L".mp4" &&
            ext != L".opus" && ext != L".ogg" && ext != L".aac") continue;
        const std::string id = narrow(n.substr(0, dot));
        const bool is_ne = netease_track(id);
        const bool is_sc = soundcloud_track(id);
        const bool is_yt = id.size() == 11 &&
            id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == std::string::npos;
        if (!is_ne && !is_sc && !is_yt) continue;
        const std::wstring from = cache + L"\\" + n;
        const std::wstring to = (is_ne ? ne : yt) + L"\\" + n;
        if (MoveFileW(from.c_str(), to.c_str())) {
            if (is_ne) ++moved_ne; else ++moved_yt;
        } else if (GetLastError() == ERROR_ALREADY_EXISTS) {
            DeleteFileW(from.c_str()); // the destination already has that song
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    (void)root;
    if (moved_ne || moved_yt)
        L("youtube: moved %d NetEase and %d YouTube / SoundCloud cached song(s) into separate folders",
          moved_ne, moved_yt);
}

void yt_cache_init(const std::wstring& dir,int mb,int ne_mb)
{
    if (g_cacher.joinable()) return; // called on the game thread
    g_cache=dir+L"\\cache";
    g_cache_yt=g_cache+L"\\youtube-cache";
    g_cache_ne=g_cache+L"\\netease-cache";
    migrate_cache_dirs(dir, g_cache, g_cache_yt, g_cache_ne);
    g_cache_mb=std::max(0,mb);
    g_ne_cache_mb=std::max(0,ne_mb);
    g_quit=false;
    g_cacher=std::thread(cacher);
}

void yt_set_cache_limit(int mb)
{
    std::lock_guard<std::mutex> lk(g_mu);
    mb=std::max(0,mb);
    if (mb==g_cache_mb) return;
    g_cache_mb=mb;
    g_prune=mb>0; // Off stops new caching; keep finished files and let the current transfer finish.
    if (!mb) g_queue.clear();
    ++g_pre.gen; g_pre.pos=0; g_pre.count=0; g_pre.bytes=0;   // recount against the new limit
    g_cv.notify_all();
}

void yt_set_netease_cache_limit(int mb)
{
    std::lock_guard<std::mutex> lk(g_mu);
    mb=std::max(0,mb);
    if (mb==g_ne_cache_mb) return;
    g_ne_cache_mb=mb;
    g_prune=true;
    if (!mb)
        for (auto it=g_queue.begin(); it!=g_queue.end();)
            it = netease_track(*it) ? g_queue.erase(it) : std::next(it);
    g_cv.notify_all();
}

void yt_set_preload(int mode,int songs,int mb)
{
    std::lock_guard<std::mutex> lk(g_mu);
    mode=std::clamp(mode,0,2);
    if (mode==g_pre.mode && songs==g_pre.songs && mb==g_pre.mb) return;
    g_pre.mode=mode; g_pre.songs=std::max(1,songs); g_pre.mb=std::max(0,mb);
    // New settings: run again for the source playing now.
    g_pre.pos=0; g_pre.count=0; g_pre.bytes=0; ++g_pre.gen;
    g_pre.done=!mode || g_pre.ids.empty();
    if (!g_pre.done)
        L("youtube: preloading %s (%s)", g_pre.source.c_str(),
          mode==1 ? (std::to_string(g_pre.songs)+" songs").c_str() : (std::to_string(g_pre.mb)+" MiB").c_str());
    g_cv.notify_all();
}

void yt_preload(const std::string& source,const std::vector<std::string>& all)
{
    std::vector<std::string> upcoming;   // YouTube songs only: a music server (Plex, Subsonic) keeps its own cache
    upcoming.reserve(all.size());
    for (const auto& id : all)
        if (!id.empty() && !server_songs(id)) upcoming.push_back(id);
    std::lock_guard<std::mutex> lk(g_mu);
    if (source==g_pre.source) {
        if (g_pre.done) return;           // finished for this source: the usual few songs ahead
        g_pre.ids=upcoming;               // follow the play order; recount from the song playing now
        g_pre.pos=0; g_pre.count=0; g_pre.bytes=0; ++g_pre.gen;
        g_cv.notify_all();
        return;
    }
    g_pre.source=source;
    g_pre.ids=upcoming;
    g_pre.pos=0; g_pre.count=0; g_pre.bytes=0; ++g_pre.gen;
    g_pre.done=!g_pre.mode || (g_cache_mb<=0 && g_ne_cache_mb<=0) || upcoming.empty();
    if (!g_pre.done)
        L("youtube: preloading %s (%s)", source.c_str(),
          g_pre.mode==1 ? (std::to_string(g_pre.songs)+" songs").c_str() : (std::to_string(g_pre.mb)+" MiB").c_str());
    g_cv.notify_all();
}

void yt_pin_cache(const std::string& id,bool pin)
{
    std::lock_guard<std::mutex> lk(g_mu);
    if (pin) ++g_pinned[id];
    else if (auto it=g_pinned.find(id);it!=g_pinned.end() && --it->second==0) {
        g_pinned.erase(it);
        if (g_deferred_prune && (g_cache_mb || g_ne_cache_mb)) { g_prune=true; g_cv.notify_one(); }
    }
}

void yt_start(LogFn log, const YtConfig& cfg, std::vector<std::string> urls,
              std::function<void(int, std::vector<YtTrack>)> on_list)
{
    g_log = log;
    g_cfg = cfg;
    g_tools = cfg.dir + L"\\tools";
    yt_cache_init(cfg.dir,cfg.cache_mb,cfg.netease_cache_mb);
    CreateDirectoryW(g_cache.c_str(), nullptr);
    g_quit = false;
    g_started = true;
    g_setup = std::thread(setup, std::move(urls), std::move(on_list));
}

bool yt_started() { return g_started; }

std::string yt_page_url(const std::string& id)
{
    if (soundcloud_track(id)) return "https://api.soundcloud.com/tracks/" + id.substr(3);
    if (netease_track(id)) return "https://music.163.com/#/song?id=" + id.substr(3);
    return "https://www.youtube.com/watch?v=" + id;
}

bool netease_cookie_configured(const std::wstring& cookie_path)
{
    return cookie_configured_at(cookie_path);
}

std::string netease_login_message(const std::wstring& cookie_path)
{
    const NeteaseCookieInfo info = read_netease_cookie_file(cookie_path);
    if (!info.has_music_u)
        return "NetEase Cloud Music login: not configured. Save a Netscape cookie file with MUSIC_U as "
               "netease-cookies.txt.";
    std::string body;
    DWORD status = 0;
    if (!http_get_music_account(info.header, body, status))
        return "NetEase Cloud Music login: could not check (network error). Try again.";
    if (status != 200)
        return "NetEase Cloud Music login: could not check (HTTP " + std::to_string(status) + ").";
    return login_message_from_json(body);
}

int netease_clear_trial_cache(const std::wstring& dir)
{
    const std::wstring cache = dir + L"\\cache\\netease-cache";
    const std::wstring ffmpeg_exe = dir + L"\\tools\\ffmpeg.exe";
    if (!exists(ffmpeg_exe)) return -1;
    std::vector<std::wstring> files;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((cache + L"\\ne-*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        const std::wstring name = fd.cFileName;
        const size_t dot = name.find_last_of(L'.');
        if (dot == std::wstring::npos) continue;
        std::wstring ext = name.substr(dot);
        for (wchar_t& c : ext) c = (wchar_t)towlower(c);
        if (ext != L".mp3" && ext != L".m4a" && ext != L".webm" && ext != L".mp4" && ext != L".opus" &&
            ext != L".ogg" && ext != L".aac")
            continue;
        files.push_back(cache + L"\\" + name);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    int removed = 0;
    for (const auto& path : files) {
        const double seconds = audio_seconds(path, ffmpeg_exe);
        if (seconds >= 15.0 && seconds <= 33.0 && DeleteFileW(path.c_str())) ++removed;
    }
    return removed;
}

void yt_add(const std::string& url, std::function<void(std::vector<YtTrack>, std::string)> done, bool retry_tools)
{
    {
        std::lock_guard<std::mutex> lk(g_add_mu);
        g_add.push_back({url,std::move(done),retry_tools});
    }
    g_add_cv.notify_all();
}

void yt_stop()
{
    { std::lock_guard<std::mutex> lk(g_mu); g_quit=true; }
    g_cv.notify_all();
    {
        std::lock_guard<std::mutex> lk(g_add_mu);   // wake the setup thread waiting for added links
    }
    g_add_cv.notify_all();
    if (g_setup.joinable()) g_setup.join();
    if (g_cacher.joinable()) g_cacher.join();
    g_ready=false;
    g_started=false;
    std::lock_guard<std::mutex> lk(g_mu);
    g_queue.clear(); g_prune=g_deferred_prune=false;
    g_pre.source.clear(); g_pre.ids.clear(); g_pre.done=true; ++g_pre.gen;
    { std::lock_guard<std::mutex> lk(g_trial_mu); g_trials.clear(); }
    g_cookie_warned = false;
}

bool yt_tools_ready() { return g_ready; }

bool yt_cached(const std::string& id, std::wstring& path)
{
    if (SongCache* songs = server_songs(id)) return songs->cached(id, path);
    if (id.empty() || g_cache.empty() || is_trial_id(id)) return false;
    WIN32_FIND_DATAW fd;
    const std::wstring& dir = cache_dir_for(id);
    HANDLE h = FindFirstFileW((dir + L"\\" + widen(id) + L".*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = false;
    do {
        const std::wstring n = fd.cFileName;
        const size_t dot = n.find_last_of(L'.');
        const std::wstring ext = dot == std::wstring::npos ? L"" : n.substr(dot);
        if (ext == L".part" || ext == L".ytdl" || ext == L".temp" || n.find(L".part-") != std::wstring::npos) continue;
        if (fd.nFileSizeLow == 0 && fd.nFileSizeHigh == 0) continue;
        path = dir + L"\\" + n;
        ok = true;
    } while (!ok && FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

bool yt_downloading(const std::string& id)
{
    if (SongCache* songs = server_songs(id)) return songs->downloading(id);
    if (id.empty() || !g_ready) return false;
    std::lock_guard<std::mutex> lk(g_mu);
    return g_downloading == id || std::find(g_queue.begin(), g_queue.end(), id) != g_queue.end();
}

void yt_prefetch(const std::vector<std::string>& ids)
{
    // A music server's songs (Plex, Subsonic) go to that server's cache; the rest are YouTube's.
    std::vector<std::pair<SongCache*, std::vector<std::string>>> servers;
    std::vector<std::string> youtube;
    for (const auto& id : ids) {
        SongCache* songs = server_songs(id);
        if (!songs) { youtube.push_back(id); continue; }
        auto it = std::find_if(servers.begin(), servers.end(), [&](const auto& s) { return s.first == songs; });
        if (it == servers.end()) it = servers.insert(servers.end(), {songs, {}});
        it->second.push_back(id);
    }
    for (const auto& [songs, list] : servers) songs->prefetch(list);
    if (youtube.empty() || !g_ready) return;
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_quit) return;
    for (const auto& id : youtube) {
        const int limit = netease_track(id) ? g_ne_cache_mb : g_cache_mb;
        if (id.empty() || !limit || is_trial_id(id)) continue;
        if (std::find(g_queue.begin(), g_queue.end(), id) == g_queue.end()) g_queue.push_back(id);
    }
    while (g_queue.size() > 4) g_queue.pop_front();
    g_cv.notify_all();
}

bool PcmProcess::start(const std::string& input, double start_seconds, bool is_page, bool background)
{
    stop();
    // A job ends yt-dlp, ffmpeg and anything they started together when the song stops.
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{};
        li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li);
    }
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE out_rd = nullptr, out_wr = nullptr, in_rd = nullptr, in_wr = nullptr;
    HANDLE nul = open_nul();
    auto cleanup = [&] {
        for (HANDLE h : {out_wr, in_rd, in_wr, nul})
            if (h) CloseHandle(h);
    };
    if (!CreatePipe(&out_rd, &out_wr, &sa, 1 << 20)) { cleanup(); if (job) CloseHandle(job); return false; }
    SetHandleInformation(out_rd, HANDLE_FLAG_INHERIT, 0);

    std::wstring cmd = q(g_tools + L"\\ffmpeg.exe") + L" -hide_banner -loglevel error -nostdin";
    if (start_seconds > 0.05) {
        wchar_t ss[32];
        swprintf(ss, 32, L" -ss %.3f", start_seconds);
        cmd += ss;
    }
    if (is_page) {
        // yt-dlp downloads the song (the way YouTube accepts) and writes it into ffmpeg.
        if (!CreatePipe(&in_rd, &in_wr, &sa, 1 << 20) ||
            !start_hidden(ytdlp_cmd(L"-q -f bestaudio/best --no-playlist -o - " + q(widen(input))), nul, in_wr, nul, job)) {
            cleanup();
            CloseHandle(out_rd);
            if (job) CloseHandle(job);
            return false;
        }
        cmd += L" -i pipe:0";
    } else {
        cmd += L" -i " + q(widen(input));
    }
    cmd += L" -vn -f s16le -ac 2 -ar 48000 pipe:1";
    const HANDLE ff = start_hidden(cmd, is_page ? in_rd : nul, out_wr, nul, job,
                                   background ? IDLE_PRIORITY_CLASS : BELOW_NORMAL_PRIORITY_CLASS);
    cleanup();
    if (!ff) {
        if (job) { TerminateJobObject(job, 1); CloseHandle(job); }
        CloseHandle(out_rd);
        return false;
    }
    job_ = job;
    proc_ = ff;
    pipe_ = out_rd;
    started_ms_ = GetTickCount64();
    has_sound_ = false;
    return true;
}

bool PcmProcess::ready()
{
    if (!pipe_ || has_sound_) return true;
    DWORD avail = 0;
    if (!PeekNamedPipe((HANDLE)pipe_, nullptr, 0, nullptr, &avail, nullptr) || avail ||
        WaitForSingleObject((HANDLE)proc_, 0) == WAIT_OBJECT_0) {
        has_sound_ = true;   // sound, or it ended (read() says so)
        return true;
    }
    if (GetTickCount64() - started_ms_ > 60000) {
        L("youtube: no sound after a minute, giving up on this song");
        stop();
        return true;
    }
    return false;
}

bool PcmProcess::discard(uint64_t& frames)
{
    if (!pipe_) { frames = 0; return false; }
    char buf[65536];
    while (frames) {
        DWORD avail = 0;
        if (!PeekNamedPipe((HANDLE)pipe_, nullptr, 0, nullptr, &avail, nullptr)) { frames = 0; return false; }
        if (avail < 4) return true;   // nothing more yet
        DWORD want = (DWORD)std::min<uint64_t>(std::min<uint64_t>(avail, sizeof buf), frames * 4);
        want -= want % 4;
        DWORD n = 0;
        if (!ReadFile((HANDLE)pipe_, buf, want, &n, nullptr) || !n) { frames = 0; return false; }
        // Keep whole frames: finish a partly read one.
        while (n % 4) {
            DWORD got = 0;
            if (!ReadFile((HANDLE)pipe_, buf + n, 4 - n % 4, &got, nullptr) || !got) { frames = 0; return false; }
            n += got;
        }
        has_sound_ = true;
        frames -= std::min<uint64_t>(frames, n / 4);
    }
    return true;
}

size_t PcmProcess::read(int16_t* out, size_t frames)
{
    if (!pipe_) return 0;
    char* p = reinterpret_cast<char*>(out);
    size_t want = frames * 4, got = 0;
    while (got < want) {
        DWORD n = 0;
        if (!ReadFile((HANDLE)pipe_, p + got, (DWORD)(want - got), &n, nullptr) || n == 0) break;
        got += n;
    }
    return got / 4;
}

void PcmProcess::stop()
{
    if (job_) TerminateJobObject((HANDLE)job_, 0);
    if (proc_) {
        TerminateProcess((HANDLE)proc_, 0);
        WaitForSingleObject((HANDLE)proc_, 2000);
        CloseHandle((HANDLE)proc_);
        proc_ = nullptr;
    }
    if (job_) { CloseHandle((HANDLE)job_); job_ = nullptr; }
    if (pipe_) { CloseHandle((HANDLE)pipe_); pipe_ = nullptr; }
}

} // namespace fm
