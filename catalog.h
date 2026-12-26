#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <atomic>
#include <functional>
#include <cstdint>

// ZIP entry — определение тут, реализация в main.cpp (чтобы catalog.cpp мог пользоваться встроенным движком).
struct ZipEntryInfo { std::string name; uint16_t method = 0; uint32_t compSize = 0, uncompSize = 0; size_t dataOff = 0; };
extern bool parseZipEntries(const std::string& bytes, std::vector<ZipEntryInfo>& out);
extern bool extractZipEntryData(const std::string& bytes, const ZipEntryInfo& e, std::string& outData);
extern bool safeZipRelPath(const std::string& name, std::wstring& outRel);
extern int extractZipAllTo(const std::wstring& zipPath, const std::wstring& destDir);

struct CatalogItem {
    std::wstring id;
    std::wstring name;
    int part = 1;
    std::wstring type;
    std::wstring author;
    std::wstring version;
    int sizeMb = 0;
    std::wstring description;
    std::wstring url;
    std::wstring sourceUrl;
    std::wstring mode;
    std::wstring sha256;
};

struct CatalogData {
    int version = 1;
    std::vector<CatalogItem> items;
};

// JSON parsing
bool CatalogParseJson(const std::string& utf8, CatalogData& out, std::wstring& err);

// WinHTTP fetch (noCache: + WINHTTP_FLAG_REFRESH и Cache-Control: no-cache для обхода кэша/CDN)
bool CatalogHttpFetch(const std::wstring& url, std::wstring& body, std::wstring& err, bool noCache = false);

// Яндекс.Диск: публичная ссылка -> прямой href для скачивания
bool CatalogResolveYandexUrl(const std::wstring& publicUrl, std::wstring& outHref, std::wstring& outErr);

// Определение формата архива по магическим байтам (не по расширению URL)
enum ArchiveKind { ARCHIVE_UNKNOWN, ARCHIVE_ZIP, ARCHIVE_7Z, ARCHIVE_RAR, ARCHIVE_EXE };
ArchiveKind CatalogDetectArchive(const std::wstring& path);
// Валидный .exe: магические байты MZ (0x4D 0x5A) и размер > 64 КБ (HTML/мусор под видом .exe отклоняется)
bool CatalogIsValidExe(const std::wstring& path);

// Cache
std::wstring CatalogCachePath();
bool CatalogLoadCache(CatalogData& out);
bool CatalogSaveCache(const CatalogData& data);

// Refresh (background)
void CatalogStartRefresh(std::function<void(bool, const std::wstring&)> onDone);

// Downloader
struct DownloadProgress { long long downloaded = 0; long long total = 0; double speedBps = 0; };
bool CatalogDownload(const std::wstring& url, const std::wstring& destPath,
                     std::atomic<bool>& cancel, std::function<void(const DownloadProgress&)> progressCb,
                     std::wstring& err);

// SHA256 via bcrypt
bool CatalogSha256File(const std::wstring& path, std::wstring& hexOut, std::wstring& err);
bool CatalogVerifySha256(const std::wstring& path, const std::wstring& expected, std::wstring& err);

// Unpack
enum UnpackResult { UNPACK_OK, UNPACK_ZIPSLIP, UNPACK_TAR_MISSING, UNPACK_TAR_FAILED, UNPACK_UNKNOWN };
UnpackResult CatalogUnpackZip(const std::wstring& zipPath, const std::wstring& destDir, std::wstring& err);
UnpackResult CatalogUnpackTar(const std::wstring& archivePath, const std::wstring& destDir, std::wstring& err);
// Безопасный листинг tar-совместимого архива (в т.ч. SFX .exe) через tar.exe -tf (CREATE_NO_WINDOW, без запуска .exe)
bool CatalogTarList(const std::wstring& archivePath, std::vector<std::wstring>& entries, std::wstring& err);

// find game root
std::wstring CatalogFindGameExe(const std::wstring& root);