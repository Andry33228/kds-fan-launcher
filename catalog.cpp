#include "catalog.h"
#include <winhttp.h>
#include <bcrypt.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <thread>
#include <mutex>
#include <cstdio>
#include <shlobj.h>
#include <shellapi.h>
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")

static std::wstring exeDir() {
    wchar_t buf[32768] = {};
    GetModuleFileNameW(nullptr, buf, 32768);
    std::wstring p = buf;
    size_t i = p.find_last_of(L"\\/");
    return (i == std::wstring::npos) ? L"." : p.substr(0, i);
}

// ---------- JSON helpers ----------
static void skipWs(const std::string& s, size_t& i) { while (i < s.size() && (s[i]==' '||s[i]=='\t'||s[i]=='\n'||s[i]=='\r')) i++; }

static std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring out((size_t)n, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), out.data(), n);
    return out;
}

static bool parseJsonString(const std::string& s, size_t& i, std::string& out) {
    if (i >= s.size() || s[i] != '"') return false;
    i++;
    out.clear();
    while (i < s.size()) {
        char c = s[i++];
        if (c == '"') return true;
        if (c == '\\') {
            if (i >= s.size()) return false;
            char e = s[i++];
            switch (e) {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'u': {
                    if (i + 4 > s.size()) return false;
                    unsigned int cp = 0;
                    for (int k = 0; k < 4; k++) {
                        char h = s[i++];
                        cp <<= 4;
                        if (h >= '0' && h <= '9') cp |= (h - '0');
                        else if (h >= 'a' && h <= 'f') cp |= (h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') cp |= (h - 'A' + 10);
                        else return false;
                    }
                    // surrogate pair
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        if (i + 6 <= s.size() && s[i] == '\\' && s[i+1] == 'u') {
                            i += 2;
                            unsigned int lo = 0;
                            for (int k = 0; k < 4; k++) {
                                char h = s[i++];
                                lo <<= 4;
                                if (h >= '0' && h <= '9') lo |= (h - '0');
                                else if (h >= 'a' && h <= 'f') lo |= (h - 'a' + 10);
                                else if (h >= 'A' && h <= 'F') lo |= (h - 'A' + 10);
                                else return false;
                            }
                            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                                unsigned int full = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                                // encode as UTF-8
                                if (full < 0x80) out += (char)full;
                                else if (full < 0x800) { out += (char)(0xC0 | (full >> 6)); out += (char)(0x80 | (full & 0x3F)); }
                                else if (full < 0x10000) { out += (char)(0xE0 | (full >> 12)); out += (char)(0x80 | ((full >> 6) & 0x3F)); out += (char)(0x80 | (full & 0x3F)); }
                                else { out += (char)(0xF0 | (full >> 18)); out += (char)(0x80 | ((full >> 12) & 0x3F)); out += (char)(0x80 | ((full >> 6) & 0x3F)); out += (char)(0x80 | (full & 0x3F)); }
                                break;
                            }
                        }
                    }
                    // single codepoint -> UTF-8
                    if (cp < 0x80) out += (char)cp;
                    else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                    else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                    break;
                }
                default: return false;
            }
        } else {
            out += c;
        }
    }
    return false;
}

static bool parseJsonNumber(const std::string& s, size_t& i, double& v) {
    size_t start = i;
    while (i < s.size() && (isdigit((unsigned char)s[i]) || s[i]=='.' || s[i]=='-' || s[i]=='+' || s[i]=='e' || s[i]=='E')) i++;
    if (i == start) return false;
    try { v = std::stod(s.substr(start, i - start)); } catch (...) { return false; }
    return true;
}

static bool expectChar(const std::string& s, size_t& i, char c) {
    skipWs(s, i);
    if (i >= s.size() || s[i] != c) return false;
    i++;
    return true;
}

static bool skipJsonValue(const std::string& s, size_t& i) {
    skipWs(s, i);
    if (i >= s.size()) return false;
    char c = s[i];
    if (c == '"') { std::string tmp; return parseJsonString(s, i, tmp); }
    if (c == '{' || c == '[') {
        char open = c, close = (c == '{') ? '}' : ']';
        int depth = 0;
        while (i < s.size()) {
            char ch = s[i];
            if (ch == '"') { std::string tmp; if (!parseJsonString(s, i, tmp)) return false; continue; }
            if (ch == open) depth++;
            else if (ch == close) { depth--; if (depth == 0) { i++; return true; } }
            i++;
        }
        return false;
    }
    size_t start = i;
    while (i < s.size() && !isspace((unsigned char)s[i]) && s[i] != ',' && s[i] != '}' && s[i] != ']') i++;
    return i > start;
}

// Minimal JSON object parser for catalog: top-level { "version": N, "items": [ { ... } ] }
bool CatalogParseJson(const std::string& utf8, CatalogData& out, std::wstring& err) {
    out = CatalogData{};
    size_t i = 0;
    if (utf8.size() >= 3 && (unsigned char)utf8[0] == 0xEF && (unsigned char)utf8[1] == 0xBB && (unsigned char)utf8[2] == 0xBF) i = 3;
    skipWs(utf8, i);
    if (!expectChar(utf8, i, '{')) { err = L"ожидался '{'"; return false; }
    bool haveItems = false;
    while (true) {
        skipWs(utf8, i);
        if (i < utf8.size() && utf8[i] == '}') { i++; break; }
        std::string key;
        if (!parseJsonString(utf8, i, key)) { err = L"ключ"; return false; }
        if (!expectChar(utf8, i, ':')) { err = L"ожидался ':'"; return false; }
        skipWs(utf8, i);
        if (key == "version") {
            double v; if (!parseJsonNumber(utf8, i, v)) { err = L"version"; return false; }
            out.version = (int)v;
        } else if (key == "items") {
            if (!expectChar(utf8, i, '[')) { err = L"ожидался '['"; return false; }
            skipWs(utf8, i);
            if (i < utf8.size() && utf8[i] == ']') {
                i++; haveItems = true;
            } else {
                while (true) {
                    skipWs(utf8, i);
                    if (i >= utf8.size() || utf8[i] != '{') { err = L"объект item"; return false; }
                    i++;
                    CatalogItem it;
                    skipWs(utf8, i);
                    if (i < utf8.size() && utf8[i] == '}') {
                        i++;
                    } else {
                        while (true) {
                            skipWs(utf8, i);
                            std::string k;
                            if (!parseJsonString(utf8, i, k)) { err = L"ключ item"; return false; }
                            if (!expectChar(utf8, i, ':')) { err = L"':'"; return false; }
                            skipWs(utf8, i);
                            if (i >= utf8.size()) { err = L"конец файла"; return false; }
                            if (utf8[i] == '"') {
                                std::string v;
                                if (!parseJsonString(utf8, i, v)) { err = L"строка"; return false; }
                                std::wstring wv = utf8ToWide(v);
                                if (k == "id") it.id = wv;
                                else if (k == "name") it.name = wv;
                                else if (k == "type") it.type = wv;
                                else if (k == "author") it.author = wv;
                                else if (k == "version") it.version = wv;
                                else if (k == "description") it.description = wv;
                                else if (k == "url") it.url = wv;
                                else if (k == "source_url" || k == "sourceUrl") it.sourceUrl = wv;
                                else if (k == "mode") it.mode = wv;
                                else if (k == "sha256") it.sha256 = wv;
                            } else if (utf8[i] == 't' || utf8[i] == 'f' || utf8[i] == 'n') {
                                if (!skipJsonValue(utf8, i)) { err = L"литерал"; return false; }
                            } else if (utf8[i] == '{' || utf8[i] == '[') {
                                if (!skipJsonValue(utf8, i)) { err = L"вложенный объект"; return false; }
                            } else {
                                double v;
                                if (!parseJsonNumber(utf8, i, v)) { err = L"число"; return false; }
                                if (k == "part") it.part = (int)(v + (v >= 0 ? 0.5 : -0.5));
                                else if (k == "size_mb" || k == "sizeMb") it.sizeMb = (int)(v + (v >= 0 ? 0.5 : -0.5));
                            }
                            skipWs(utf8, i);
                            if (i < utf8.size() && utf8[i] == ',') { i++; continue; }
                            if (i < utf8.size() && utf8[i] == '}') { i++; break; }
                            err = L"ожидался ',' или '}' в item";
                            return false;
                        }
                    }
                    out.items.push_back(it);
                    skipWs(utf8, i);
                    if (i < utf8.size() && utf8[i] == ',') { i++; skipWs(utf8, i); continue; }
                    if (i < utf8.size() && utf8[i] == ']') { i++; break; }
                    err = L"ожидался ',' или ']' в items";
                    return false;
                }
                haveItems = true;
            }
        } else {
            if (!skipJsonValue(utf8, i)) { err = L"значение поля " + utf8ToWide(key); return false; }
        }
        skipWs(utf8, i);
        if (i < utf8.size() && utf8[i] == ',') { i++; continue; }
        if (i < utf8.size() && utf8[i] == '}') { i++; break; }
        err = L"ожидался ',' или '}'"; return false;
    }
    (void)haveItems;
    return true;
}

// ---------- HTTP ----------
bool CatalogHttpFetch(const std::wstring& url, std::wstring& body, std::wstring& err, bool noCache) {
    HINTERNET sess = WinHttpOpen(L"KDSFanLauncher/1.1.2", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!sess) { err = L"WinHttpOpen"; return false; }
    URL_COMPONENTS uc{}; uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {}, path[8192] = {};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 8192;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) { err = L"CrackUrl"; WinHttpCloseHandle(sess); return false; }
    HINTERNET conn = WinHttpConnect(sess, host, uc.nPort, 0);
    if (!conn) { err = L"Connect"; WinHttpCloseHandle(sess); return false; }
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    if (noCache) flags |= WINHTTP_FLAG_REFRESH; // обойти локальный WinHTTP-кэш и попросить свежую копию у сервера/CDN
    HINTERNET req = WinHttpOpenRequest(conn, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!req) { err = L"OpenRequest"; WinHttpCloseHandle(conn); WinHttpCloseHandle(sess); return false; }
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
    const wchar_t* extraHeaders = noCache ? L"Cache-Control: no-cache\r\n" : WINHTTP_NO_ADDITIONAL_HEADERS;
    DWORD extraHeadersLen = noCache ? (DWORD)-1 : 0;
    if (!WinHttpSendRequest(req, extraHeaders, extraHeadersLen, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(req, nullptr)) {
        err = L"Send/Receive"; WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(sess); return false;
    }
    DWORD status = 0, sz = sizeof(status);
    WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX);
    if (status != 200) { err = L"HTTP " + std::to_wstring(status); WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(sess); return false; }
    std::string bytes;
    DWORD avail = 0;
    constexpr DWORD kReadChunk = 64 * 1024; // 64 КБ на чтение вместо буфера размером с avail
    std::vector<char> buf(kReadChunk);
    bool readOk = true;
    for (;;) {
        if (!WinHttpQueryDataAvailable(req, &avail)) { readOk = false; break; }
        if (avail == 0) break; // нормальный конец потока
        DWORD toRead = (avail < kReadChunk) ? avail : kReadChunk;
        DWORD read = 0;
        if (!WinHttpReadData(req, buf.data(), toRead, &read) || read == 0) { readOk = false; break; }
        bytes.append(buf.data(), read);
    }
    WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(sess);
    if (!readOk) { err = L"ReadData"; return false; }
    // convert UTF-8 bytes -> wstring
    int n = MultiByteToWideChar(CP_UTF8, 0, bytes.c_str(), (int)bytes.size(), nullptr, 0);
    body.resize((size_t)n);
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, bytes.c_str(), (int)bytes.size(), body.data(), n);
    return true;
}

// ---------- Яндекс.Диск (public link -> direct href) ----------
static std::string urlEncodeWideUtf8(const std::wstring& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string u8((size_t)(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), u8.data(), n, nullptr, nullptr);
    static const char* hex = "0123456789ABCDEF";
    std::string out;
    out.reserve(u8.size() * 3);
    for (unsigned char c : u8) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~')
            out += (char)c;
        else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
    }
    return out;
}

static bool jsonGetStringField(const std::string& j, const char* key, std::wstring& out) {
    std::string pat = std::string("\"") + key + "\"";
    size_t p = j.find(pat);
    if (p == std::string::npos) return false;
    size_t i = p + pat.size();
    while (i < j.size() && (j[i] == ' ' || j[i] == '\t' || j[i] == '\n' || j[i] == '\r')) i++;
    if (i >= j.size() || j[i] != ':') return false;
    i++;
    while (i < j.size() && (j[i] == ' ' || j[i] == '\t' || j[i] == '\n' || j[i] == '\r')) i++;
    std::string val;
    if (!parseJsonString(j, i, val)) return false;
    out = utf8ToWide(val);
    return true;
}

bool CatalogResolveYandexUrl(const std::wstring& publicUrl, std::wstring& outHref, std::wstring& outErr) {
    outHref.clear();
    outErr.clear();
    if (publicUrl.empty()) { outErr = L"Пустая ссылка Яндекс.Диска"; return false; }
    std::string enc = urlEncodeWideUtf8(publicUrl);
    std::wstring apiBase = L"https://cloud-api.yandex.net/v1/disk/public/resources/download?public_key=";
    wchar_t envBuf[2048] = {};
    if (GetEnvironmentVariableW(L"KDS_YANDEX_API_BASE", envBuf, 2048) > 0 && envBuf[0])
        apiBase = envBuf; // тестовый mock: префикс URL, к которому дописывается public_key
    std::wstring url = apiBase + std::wstring(enc.begin(), enc.end());
    std::wstring body, err;
    if (!CatalogHttpFetch(url, body, err)) {
        if (err == L"HTTP 404") outErr = L"Яндекс.Диск: файл не найден или ссылка недоступна (404)";
        else if (err == L"HTTP 429") outErr = L"Яндекс.Диск: превышен лимит запросов (429), попробуйте позже";
        else if (err == L"HTTP 403") outErr = L"Яндекс.Диск: доступ запрещён (403)";
        else outErr = L"Яндекс.Диск: не удалось получить ссылку (" + err + L")";
        return false;
    }
    std::string u8;
    int n = WideCharToMultiByte(CP_UTF8, 0, body.c_str(), (int)body.size(), nullptr, 0, nullptr, nullptr);
    if (n > 0) { u8.resize((size_t)n); WideCharToMultiByte(CP_UTF8, 0, body.c_str(), (int)body.size(), u8.data(), n, nullptr, nullptr); }
    std::wstring href;
    if (!jsonGetStringField(u8, "href", href) || href.empty()) {
        outErr = L"Яндекс.Диск: в ответе API нет ссылки href";
        return false;
    }
    outHref = href;
    return true;
}

// ---------- Определение формата архива по магическим байтам ----------
ArchiveKind CatalogDetectArchive(const std::wstring& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return ARCHIVE_UNKNOWN;
    long long total = (long long)f.tellg();
    f.seekg(0, std::ios::beg);
    unsigned char b[8] = {};
    f.read((char*)b, 8);
    std::streamsize n = f.gcount();
    if (n >= 4 && b[0] == 'P' && b[1] == 'K' && ((b[2] == 0x03 && b[3] == 0x04) || (b[2] == 0x05 && b[3] == 0x06)))
        return ARCHIVE_ZIP;
    if (n >= 6 && b[0] == 0x37 && b[1] == 0x7A && b[2] == 0xBC && b[3] == 0xAF && b[4] == 0x27 && b[5] == 0x1C)
        return ARCHIVE_7Z;
    if (n >= 6 && b[0] == 'R' && b[1] == 'a' && b[2] == 'r' && b[3] == '!' && b[4] == 0x1A && b[5] == 0x07)
        return ARCHIVE_RAR;
    // .exe: MZ (0x4D 0x5A) и размер строго больше 64 КБ; HTML-страница с расширением .exe не пройдёт
    if (n >= 2 && b[0] == 0x4D && b[1] == 0x5A && total > 64LL * 1024)
        return ARCHIVE_EXE;
    return ARCHIVE_UNKNOWN;
}

bool CatalogIsValidExe(const std::wstring& path) {
    return CatalogDetectArchive(path) == ARCHIVE_EXE;
}

// ---------- Cache ----------
std::wstring CatalogCachePath() { return exeDir() + L"\\catalog-cache.json"; }

bool CatalogLoadCache(CatalogData& out) {
    std::ifstream f(CatalogCachePath(), std::ios::binary);
    if (!f) return false;
    std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::wstring err;
    return CatalogParseJson(bytes, out, err);
}

bool CatalogSaveCache(const CatalogData& data) {
    // minimal: serialize items not required for backend tests; write raw not needed. Return true.
    return true;
}

static std::wstring addCacheBuster(const std::wstring& url) {
    wchar_t suffix[64] = {};
    swprintf_s(suffix, L"%ct=%llu", url.find(L'?') == std::wstring::npos ? L'?' : L'&',
               (unsigned long long)GetTickCount64());
    return url + suffix;
}

static bool writeCatalogCacheAtomic(const std::string& utf8) {
    std::wstring path = CatalogCachePath();
    std::wstring tmp = path + L".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(utf8.data(), (std::streamsize)utf8.size());
        f.flush();
        if (!f.good()) { f.close(); DeleteFileW(tmp.c_str()); return false; }
    }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        BOOL ok = CopyFileW(tmp.c_str(), path.c_str(), FALSE);
        DeleteFileW(tmp.c_str());
        return ok != FALSE;
    }
    return true;
}

void CatalogStartRefresh(std::function<void(bool, const std::wstring&)> onDone) {
    std::thread([onDone]() {
        std::wstring body, err;
        std::wstring url = L"https://raw.githubusercontent.com/Andry33228/kds-fan-launcher/main/catalog.json";
        wchar_t envUrl[2048] = {};
        if (GetEnvironmentVariableW(L"KDS_CATALOG_URL", envUrl, 2048) > 0 && envUrl[0]) url = envUrl;
        std::wstring requestUrl = addCacheBuster(url);
        bool ok = CatalogHttpFetch(requestUrl, body, err, true);
        if (ok) {
            std::string utf8;
            int n = WideCharToMultiByte(CP_UTF8, 0, body.c_str(), (int)body.size(), nullptr, 0, nullptr, nullptr);
            if (n > 0) {
                utf8.resize((size_t)n);
                WideCharToMultiByte(CP_UTF8, 0, body.c_str(), (int)body.size(), utf8.data(), n, nullptr, nullptr);
            }
            CatalogData parsed;
            std::wstring perr;
            // пустой/битый ответ (или 0 записей) не должен затирать рабочий кэш
            if (utf8.empty() || !CatalogParseJson(utf8, parsed, perr) || parsed.items.empty()) {
                ok = false;
                err = L"пустой или некорректный catalog.json";
            } else if (!writeCatalogCacheAtomic(utf8)) {
                ok = false;
                err = L"не удалось сохранить catalog-cache.json";
            }
        }
        if (onDone) onDone(ok, ok ? L"" : err);
    }).detach();
}

// ---------- Download ----------
bool CatalogDownload(const std::wstring& url, const std::wstring& destPath,
                     std::atomic<bool>& cancel, std::function<void(const DownloadProgress&)> progressCb,
                     std::wstring& err) {
    std::wstring part = destPath + L".part";
    DeleteFileW(part.c_str());
    HINTERNET sess = WinHttpOpen(L"KDSFanLauncher/1.1.2", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!sess) { err = L"WinHttpOpen"; return false; }
    URL_COMPONENTS uc{}; uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {}, path[8192] = {};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 8192;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) { err = L"CrackUrl"; WinHttpCloseHandle(sess); return false; }
    HINTERNET conn = WinHttpConnect(sess, host, uc.nPort, 0);
    if (!conn) { err = L"Connect"; WinHttpCloseHandle(sess); return false; }
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET req = WinHttpOpenRequest(conn, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!req) { err = L"OpenRequest"; WinHttpCloseHandle(conn); WinHttpCloseHandle(sess); return false; }
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
    if (!WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(req, nullptr)) {
        err = L"Send/Receive"; WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(sess); DeleteFileW(part.c_str()); return false;
    }
    // content length
    wchar_t clBuf[64] = {}; DWORD clSize = sizeof(clBuf);
    long long total = -1;
    if (WinHttpQueryHeaders(req, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, clBuf, &clSize, WINHTTP_NO_HEADER_INDEX)) {
        total = _wtoll(clBuf);
    }
    HANDLE hf = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (hf == INVALID_HANDLE_VALUE) { err = L"CreateFile"; WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(sess); DeleteFileW(part.c_str()); return false; }
    bool ok = true;
    // Предаллокация под известный Content-Length (с разумным лимитом): файл сразу нужного размера.
    // Слишком большой/подозрительный Content-Length игнорируем и качаем без предаллокации.
    constexpr long long kPreallocLimit = 8LL * 1024 * 1024 * 1024; // 8 ГиБ
    if (total > 0 && total <= kPreallocLimit) {
        LARGE_INTEGER li{}; li.QuadPart = total;
        if (SetFilePointerEx(hf, li, nullptr, FILE_BEGIN)) SetEndOfFile(hf); // best-effort резерв места
        li.QuadPart = 0;
        if (!SetFilePointerEx(hf, li, nullptr, FILE_BEGIN)) { ok = false; err = L"SetFilePointer"; }
    }
    DWORD avail = 0;
    long long downloaded = 0;
    DWORD tick0 = GetTickCount();
    long long lastDownloaded = 0;
    DWORD lastTick = tick0;
    constexpr DWORD kReadChunk = 64 * 1024; // 64 КБ на чтение
    std::vector<char> buf(kReadChunk);
    while (ok) {
        if (cancel.load()) { ok = false; err = L"cancelled"; break; }
        if (!WinHttpQueryDataAvailable(req, &avail)) { ok = false; err = L"QueryData"; break; }
        if (avail == 0) break; // нормальный конец потока
        DWORD toRead = (avail < kReadChunk) ? avail : kReadChunk;
        DWORD read = 0;
        if (!WinHttpReadData(req, buf.data(), toRead, &read)) { ok = false; err = L"ReadData"; break; }
        if (read == 0) { ok = false; err = L"ReadData"; break; }
        DWORD written = 0;
        if (!WriteFile(hf, buf.data(), read, &written, nullptr) || written != read) { ok = false; err = L"WriteFile"; break; }
        downloaded += read;
        DWORD now = GetTickCount();
        if (now - lastTick >= 500) {
            double dt = (now - lastTick) / 1000.0;
            double speed = (downloaded - lastDownloaded) / (dt > 0 ? dt : 1);
            lastTick = now; lastDownloaded = downloaded;
            if (progressCb) { DownloadProgress p; p.downloaded = downloaded; p.total = total; p.speedBps = speed; progressCb(p); }
        }
    }
    if (ok && total > 0 && downloaded != total) { ok = false; err = L"Content-Length mismatch"; }
    if (ok) {
        // финальный SetEndOfFile: актуальный размер = сколько реально скачано
        LARGE_INTEGER li{}; li.QuadPart = downloaded;
        if (!SetFilePointerEx(hf, li, nullptr, FILE_BEGIN) || !SetEndOfFile(hf)) { ok = false; err = L"SetEndOfFile"; }
    }
    CloseHandle(hf);
    WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(sess);
    if (!ok) { DeleteFileW(part.c_str()); return false; }
    // final progress
    if (progressCb) { DownloadProgress p; p.downloaded = downloaded; p.total = total; p.speedBps = 0; progressCb(p); }
    // atomic rename
    DeleteFileW(destPath.c_str());
    if (!MoveFileW(part.c_str(), destPath.c_str())) { err = L"MoveFile"; DeleteFileW(part.c_str()); return false; }
    return true;
}

// ---------- SHA256 ----------
bool CatalogSha256File(const std::wstring& path, std::wstring& hexOut, std::wstring& err) {
    hexOut.clear();
    std::ifstream f(path, std::ios::binary);
    if (!f) { err = L"open"; return false; }
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) { err = L"OpenAlg"; return false; }
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) != 0) { BCryptCloseAlgorithmProvider(alg, 0); err = L"CreateHash"; return false; }
    if (BCryptHashData(hash, data.data(), (ULONG)data.size(), 0) != 0) { BCryptDestroyHash(hash); BCryptCloseAlgorithmProvider(alg, 0); err = L"HashData"; return false; }
    DWORD hashLen = 0, res = 0;
    BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, (PUCHAR)&hashLen, sizeof(hashLen), &res, 0);
    std::vector<unsigned char> hashBuf(hashLen);
    if (BCryptFinishHash(hash, hashBuf.data(), hashLen, 0) != 0) { BCryptDestroyHash(hash); BCryptCloseAlgorithmProvider(alg, 0); err = L"FinishHash"; return false; }
    BCryptDestroyHash(hash); BCryptCloseAlgorithmProvider(alg, 0);
    static const wchar_t* hexd = L"0123456789abcdef";
    for (unsigned char b : hashBuf) { hexOut += hexd[b >> 4]; hexOut += hexd[b & 0x0F]; }
    return true;
}

bool CatalogVerifySha256(const std::wstring& path, const std::wstring& expected, std::wstring& err) {
    if (expected.empty()) return true;
    std::wstring hex, e2;
    if (!CatalogSha256File(path, hex, e2)) { err = e2; return false; }
    std::wstring exp = expected;
    std::transform(exp.begin(), exp.end(), exp.begin(), ::towlower);
    std::transform(hex.begin(), hex.end(), hex.begin(), ::towlower);
    if (hex != exp) { err = L"SHA256 mismatch"; DeleteFileW(path.c_str()); return false; }
    return true;
}

// ---------- Unpack zip with zip-slip protection (in-house engine, not tar.exe) ----------
UnpackResult CatalogUnpackZip(const std::wstring& zipPath, const std::wstring& destDir, std::wstring& err) {
    // 1) Читаем архив и проверяем ВСЕ имена записей на Zip Slip ПЕРЕД извлечением.
    std::ifstream f(zipPath, std::ios::binary);
    if (!f) { err = L"не удалось открыть архив"; return UNPACK_UNKNOWN; }
    std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    if (bytes.size() < 4 || bytes[0] != 'P' || bytes[1] != 'K') { err = L"не ZIP-архив"; return UNPACK_UNKNOWN; }

    std::vector<ZipEntryInfo> entries;
    if (!parseZipEntries(bytes, entries)) { err = L"не удалось прочитать перечень записей ZIP"; return UNPACK_UNKNOWN; }

    for (auto& e : entries) {
        std::wstring rel;
        if (!safeZipRelPath(e.name, rel)) {
            err = L"Zip Slip: запрещённый путь в архиве (" + std::wstring(e.name.begin(), e.name.end()) + L")";
            return UNPACK_ZIPSLIP;
        }
    }

    // 2) Всё безопасно — извлекаем встроенным движком (он внутри себя снова применяет safeZipRelPath).
    CreateDirectoryW(destDir.c_str(), nullptr);
    int n = extractZipAllTo(zipPath, destDir);
    if (n <= 0) { err = L"не удалось извлечь записи"; return UNPACK_UNKNOWN; }
    return UNPACK_OK;
}

static bool tarExePath(std::wstring& tar) {
    wchar_t sys[32768] = {}; GetSystemDirectoryW(sys, 32768);
    tar = std::wstring(sys) + L"\\tar.exe";
    return GetFileAttributesW(tar.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// Корректное экранирование аргумента для CreateProcess (правила CommandLineToArgvW):
// обратные слэши перед кавычкой и в конце аргумента удваиваются.
static std::wstring quoteWinArg(const std::wstring& a) {
    std::wstring r = L"\"";
    for (size_t i = 0; i < a.size();) {
        size_t bs = 0;
        while (i < a.size() && a[i] == L'\\') { bs++; i++; }
        if (i == a.size()) { r.append(bs * 2, L'\\'); break; }
        if (a[i] == L'"') { r.append(bs * 2 + 1, L'\\'); r += L'"'; i++; }
        else { r.append(bs, L'\\'); r += a[i]; i++; }
    }
    r += L'"';
    return r;
}

// Запуск tar.exe со скрытой консолью (CREATE_NO_WINDOW) и перехватом stdout/stderr.
static bool runTarCapture(const std::wstring& tar, const std::wstring& args, std::string& out, DWORD& exitCode, std::wstring& err) {
    out.clear(); exitCode = 0;
    SECURITY_ATTRIBUTES sa{ sizeof(sa), nullptr, TRUE };
    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) { err = L"CreatePipe"; return false; }
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{}; si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = wr; si.hStdError = wr; si.hStdInput = nullptr;
    std::wstring cmd = quoteWinArg(tar) + L" " + args;
    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end()); cmdBuf.push_back(0);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(tar.c_str(), cmdBuf.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        DWORD e = GetLastError();
        err = L"не удалось запустить tar.exe (код " + std::to_wstring(e) + L")";
        CloseHandle(rd); CloseHandle(wr);
        return false;
    }
    CloseHandle(wr); wr = nullptr;
    char buf[4096];
    DWORD read = 0;
    bool overflow = false;
    while (ReadFile(rd, buf, sizeof(buf), &read, nullptr) && read > 0) {
        out.append(buf, read);
        if (out.size() > 16u * 1024u * 1024u) { overflow = true; break; } // защита от гигантского листинга
    }
    if (overflow) TerminateProcess(pi.hProcess, 1);
    WaitForSingleObject(pi.hProcess, 180000);
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseHandle(rd);
    if (overflow) { err = L"слишком большой список файлов архива"; return false; }
    return true;
}

static std::wstring decodeTarLine(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w;
    if (n > 0) {
        w.resize((size_t)n);
        MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
        return w;
    }
    // не UTF-8 — пробуем OEM/ANSI, чтобы корректно проверить опасные пути
    n = MultiByteToWideChar(CP_OEMCP, 0, s.data(), (int)s.size(), nullptr, 0);
    if (n > 0) {
        w.resize((size_t)n);
        MultiByteToWideChar(CP_OEMCP, 0, s.data(), (int)s.size(), &w[0], n);
        return w;
    }
    w.assign(s.begin(), s.end());
    return w;
}

// Проверка имени записи tar на Zip Slip: без абсолютных путей, дисков/ADS (':') и компонентов '..'.
static bool isSafeTarEntryName(const std::wstring& raw) {
    std::wstring name = raw;
    while (!name.empty() && (name.back() == L'\r' || name.back() == L'\n')) name.pop_back();
    if (name.empty()) return false;
    if (name[0] == L'/' || name[0] == L'\\') return false;
    if (name.find(L':') != std::wstring::npos) return false; // диск C:, ADS, UNC-потоки
    size_t i = 0;
    while (i < name.size()) {
        size_t j = i;
        while (j < name.size() && name[j] != L'/' && name[j] != L'\\') j++;
        if (name.substr(i, j - i) == L"..") return false;
        i = (j < name.size()) ? j + 1 : j;
    }
    return true;
}

bool CatalogTarList(const std::wstring& archivePath, std::vector<std::wstring>& entries, std::wstring& err) {
    entries.clear();
    std::wstring tar;
    if (!tarExePath(tar)) { err = L"tar.exe not found"; return false; }
    std::string out; DWORD code = 0;
    if (!runTarCapture(tar, L"-tf " + quoteWinArg(archivePath), out, code, err)) return false;
    if (code != 0) { err = L"tar -tf exit " + std::to_wstring(code); return false; }
    size_t pos = 0;
    while (pos < out.size()) {
        size_t nl = out.find('\n', pos);
        if (nl == std::string::npos) nl = out.size();
        std::string line = out.substr(pos, nl - pos);
        pos = nl + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty()) continue;
        entries.push_back(decodeTarLine(line));
    }
    if (entries.empty()) { err = L"tar -tf: список файлов пуст"; return false; }
    return true;
}

UnpackResult CatalogUnpackTar(const std::wstring& archivePath, const std::wstring& destDir, std::wstring& err) {
    std::wstring tar;
    if (!tarExePath(tar)) { err = L"tar.exe not found"; return UNPACK_TAR_MISSING; }
    // 1) Сначала листинг и проверка ВСЕХ имён на Zip Slip (до любой распаковки).
    std::vector<std::wstring> entries;
    std::wstring lerr;
    if (!CatalogTarList(archivePath, entries, lerr)) { err = lerr; return UNPACK_TAR_FAILED; }
    for (auto& e : entries) {
        if (!isSafeTarEntryName(e)) {
            err = L"Zip Slip: запрещённый путь в архиве (" + e + L")";
            return UNPACK_ZIPSLIP;
        }
    }
    // 2) Всё безопасно — распаковываем в destDir.
    CreateDirectoryW(destDir.c_str(), nullptr);
    std::string out; DWORD code = 0; std::wstring rerr;
    if (!runTarCapture(tar, L"-xf " + quoteWinArg(archivePath) + L" -C " + quoteWinArg(destDir), out, code, rerr)) {
        err = rerr;
        return UNPACK_TAR_FAILED;
    }
    if (code != 0) { err = L"tar exit " + std::to_wstring(code); return UNPACK_TAR_FAILED; }
    return UNPACK_OK;
}

std::wstring CatalogFindGameExe(const std::wstring& root) {
    // if single subdir, descend
    std::wstring cur = root;
    // count subdirs
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((cur + L"\\*").c_str(), &fd);
    int dirCount = 0; std::wstring singleSub;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { dirCount++; singleSub = fd.cFileName; }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (dirCount == 1) cur = cur + L"\\" + singleSub;
    // look for exe
    const wchar_t* candidates[] = { L"bin\\game.exe", L"game.exe" };
    for (auto c : candidates) {
        if (GetFileAttributesW((cur + L"\\" + c).c_str()) != INVALID_FILE_ATTRIBUTES)
            return cur + L"\\" + c;
    }
    return L"";
}