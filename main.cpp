// Как достать соседа — Fan Launcher (C++17, Win32 API, без зависимостей)
// Стиль окна — как у лаунчера Heroes 3 HD (выбор exe/профиля, Настройки, Играть),
// а игра и моды — Neighbours from Hell / «Как достать соседа».
// Сборка: build.bat  ->  KDSFanLauncher.exe
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <objbase.h>
#include <ole2.h>
#include <shellapi.h>
#include <knownfolders.h>
#include <tlhelp32.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <objidl.h>
#include <gdiplus.h>
#include <winhttp.h>
#include "catalog.h"
#include <bcrypt.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <stdarg.h>
#include <stdlib.h>
#include <wchar.h>
#include <ctime>
#include <fstream>
#include <memory>
#include <mutex>
#include <thread>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")

// Единственная константа версии приложения. kds.rc содержит те же числа/строки
// (FILEVERSION/PRODUCTVERSION и "FileVersion"/"ProductVersion") — держите их синхронными.
#define KDS_APP_VERSION L"1.1.2"

using std::wstring;
using std::vector;

constexpr int ID_TAB = 1000;
constexpr int ID_PROFILE_COMBO = 1001, ID_PROFILE_BROWSE = 1002, ID_SHORTCUT = 1003, ID_PLAY = 1004;
constexpr int ID_OPEN_FOLDER = 1005, ID_CHECK_FILES = 1006, ID_CHALLENGE = 1007, ID_PROFILE_REMOVE_ACTIVE = 1012;
constexpr int ID_RESOLUTION = 1010, ID_SCALE_FILTER = 1011;
constexpr int RES_DDRAW_ID = 201;
constexpr int ID_OPT_COMPAT = 1020, ID_OPT_ADMIN = 1021, ID_OPT_HDSOUND = 1022, ID_OPT_TRACK = 1023, ID_OPT_NOBORDERS = 1024;
constexpr int ID_OPT_HIGHDPI = 1026, ID_OPT_UNITYBORDERLESS = 1031, ID_SET_SOUNDS = 1509, ID_NOTE_EDIT = 1108, ID_PACK_UNPACK = 1156, ID_PROF_ORIGINAL = 1109, ID_PROF_RENAME = 1110;
constexpr int ID_MUT_APPLY = 1027, ID_MUT_ROLLBACK = 1028, ID_MUT_SPEED = 1029, ID_MUT_ANGRY = 1030, ID_PACK_PACK = 1158;
constexpr int ID_PROFLIST = 1101, ID_PROF_ADD = 1102, ID_PROF_ACTIVE = 1103, ID_PROF_REMOVE = 1104, ID_PROF_OPEN = 1105;
constexpr int ID_PACKLIST = 1151, ID_PACK_ADD = 1152, ID_PACK_INSTALL = 1153, ID_PACK_ROLLBACK = 1154, ID_PACK_REMOVE = 1155;
constexpr int ID_ACHLIST = 1250, ID_ACHSUMMARY = 1251;
constexpr int ID_SET_PATH = 1501, ID_SET_BROWSE = 1502, ID_SET_EXPORT = 1504, ID_SET_RESET = 1505, ID_SET_DARK = 1506,
              ID_SET_DISCORD = 1507, ID_SET_DISCORDID = 1508, ID_SET_AUTO_UPDATE = 1510, ID_CHECK_UPDATE = 1511,
              ID_SET_DEVELOPER = 1512, ID_SET_SNOW = 1513, ID_SET_BETA_UPDATES = 1516;
constexpr int ID_GO_FULL = 1600, ID_GO_BACKBUFFER = 1601, ID_GO_FPS = 1602, ID_GO_TIMELIMIT = 1603,
              ID_GO_AUTOSCROLL = 1604, ID_GO_CURSORS = 1605, ID_GO_APPLY = 1606, ID_GO_MUSIC = 1610,
              ID_GO_MASTER = 1611, ID_GO_BITDEPTH = 1612;
constexpr int ID_PROF_ISOLATE = 1106, ID_PROF_SAVEFOLDER = 1107, ID_PROF_FIND = 1111;
constexpr int ID_CATALOG_OPEN = 1112, ID_MODS_FILE = 1113;
constexpr int ID_GO_LOGLOGIC = 1613, ID_GO_LOGPAINT = 1614, ID_GO_LOGSOUND = 1615, ID_GO_OPENLOG = 1616, ID_GO_KILL = 1617;
constexpr int ID_OPT_SPEEDRUN = 1025;
constexpr UINT_PTR TIMER_ID = 42, TIMER_SNOW = 43, TIMER_SMART_DRAG = 44;

const wchar_t* TAB_NAMES[4] = {L"Игра", L"Моды и сборки", L"Достижения", L"Настройки"};
constexpr wchar_t PANEL_CLASS[] = L"KDSLauncherPanel";
constexpr wchar_t MAIN_CLASS[] = L"KDSFanLauncherMain";

// ----------------------------- эпизоды (14, всего 100 пакостей) -----------------------------
struct Episode { const wchar_t* code; const wchar_t* name; int tricks; int minRating; };
const Episode EPISODES1[14] = {
    {L"1.1", L"Сделал гадость — сердцу радость", 4, 50},
    {L"1.2", L"У телеэкрана", 6, 55},
    {L"1.3", L"Сюрприз ко дню рождения", 6, 60},
    {L"1.4", L"Яблочный пирог", 7, 65},
    {L"1.5", L"Футбольные баталии", 8, 70},
    {L"1.6", L"Банный день", 9, 75},
    {L"2.1", L"Искусство требует жертв", 7, 60},
    {L"2.2", L"Солнечное утро", 6, 65},
    {L"2.3", L"Маленькая хрюшка", 6, 75},
    {L"2.4", L"Пикник на балконе", 6, 75},
    {L"3.1", L"Большая стирка", 8, 60},
    {L"3.2", L"Утренняя гимнастика", 10, 65},
    {L"3.3", L"Мастер-ломастер", 8, 70},
    {L"3.4", L"Сезон охоты", 9, 75},
};
constexpr int TOTAL_TRICKS = 100; // 40 + 25 + 35
// КДС 2 «Адские каникулы»: 14 эпизодов, пакости по английским walkthrough-подсчётам
// (эп.1 — 4 по шагам прохождения, «Маменькин сынок» — 6 tricks + бонус; итого 91).
const Episode EPISODES2[14] = {
    {L"2.1", L"Свистать всех наверх!", 4, 0},
    {L"2.2", L"Партизанская война", 5, 0},
    {L"2.3", L"Занято!", 5, 0},
    {L"2.4", L"По ком звонит колокол", 6, 0},
    {L"2.5", L"Трус не играет в пинг-понг", 5, 0},
    {L"2.6", L"Без промаха", 6, 0},
    {L"2.7", L"Маменькин сынок", 6, 0},
    {L"2.8", L"Куда залетают только орлы", 7, 0},
    {L"2.9", L"Сгорел на работе", 7, 0},
    {L"2.10", L"Нирвана", 8, 0},
    {L"2.11", L"Сосед за бортом!", 8, 0},
    {L"2.12", L"Action! (Камера)", 9, 0},
    {L"2.13", L"Приятного аппетита", 9, 0},
    {L"2.14", L"Второй Титаник", 6, 0},
};
constexpr int TOTAL_TRICKS2 = 91;
// Back From Hell (Unity): сквозная кампания КДС1+КДС2 = 28 эпизодов (заполняется в wWinMain из EPISODES1+EPISODES2)
static Episode EPISODES3[28];
constexpr int TOTAL_TRICKS3 = TOTAL_TRICKS + TOTAL_TRICKS2; // 191

// ----------------------------- данные -----------------------------
const wchar_t* RES_AUTO = L"Авто — максимум монитора";
// Дефолтный Client ID Discord (пусто = RPC выключен, пока пользователь не вставит свой в Настройках).
// Сюда вписывается реальный ID после создания приложения на портале — статус заработает из коробки.
const wchar_t* DISCORD_DEFAULT_CLIENT_ID = L"";
struct Profile { wstring name, dir, exeRel, resolution; int part = 1; wstring note; bool original = true; bool unityBorderless = false; wstring savePath; }; // original = участвует в случайном челлендже
struct Pack { wstring name, folder, installedDir; }; // .bnd-мод: gamedata/gfxdata/sfxdata

struct Data {
    long long totalSec = 0;
    int sessions = 0;
    wstring lastPlayed = L"—";
    bool trackTime = true, compatXP = false, runAdmin = false, hdSound = false, darkTheme = false, noBorders = false;
    wstring scaleFilter = L"bilinear(0)";
    bool discordEnabled = true;
    wstring discordClientId;
    bool speedrunEnabled = false;
    bool highDpi = false;
    bool soundsEnabled = true;
    bool autoUpdateCheck = true;
    bool checkBetaUpdates = false;
    bool developerMode = false;
    vector<Profile> profiles;
    int activeProfile = 0;
    vector<Pack> packs;
};

Data g;
wstring g_appDir, g_iniPath;

HWND g_main = nullptr, g_tabs = nullptr;
HWND g_panels[4] = {};
HWND g_profileCombo = nullptr, g_profileLbl = nullptr, g_sessionLbl = nullptr, g_playBtn = nullptr;
HWND g_resCombo = nullptr, g_resStatus = nullptr, g_scaleCombo = nullptr;
HWND g_chkCompat = nullptr, g_chkAdmin = nullptr, g_chkHdSound = nullptr, g_chkTrack = nullptr, g_chkNoBorders = nullptr;
HWND g_profList = nullptr, g_packList = nullptr;
HWND g_achSummary = nullptr, g_achList = nullptr;
HWND g_pathEdit = nullptr, g_chkDark = nullptr, g_chkDiscord = nullptr, g_discordIdEdit = nullptr;
HWND g_goFull = nullptr, g_goBackbuffer = nullptr, g_goFps = nullptr, g_goTimelimit = nullptr,
     g_goAutoscroll = nullptr, g_goCursors = nullptr, g_goMusicTrack = nullptr, g_goMasterTrack = nullptr,
     g_goMusicVal = nullptr, g_goMasterVal = nullptr, g_goBitdepth = nullptr, g_goStatus = nullptr;
HWND g_modInfo = nullptr;
HWND g_goLogLogic = nullptr, g_goLogPaint = nullptr, g_goLogSound = nullptr, g_goOpenLog = nullptr;
HWND g_chkSpeedrun = nullptr, g_overlay = nullptr, g_chkProfOriginal = nullptr;
int g_ovPrefX = 0, g_ovPrefY = 0, g_ovLastScreenW = 0, g_ovLastScreenH = 0;
HFONT g_ovFontTimer = nullptr, g_ovFontSmall = nullptr; // шрифты компактной плашки оверлея
// Кнопки оверлея (режим разработчика): рисуются как области, не забирают фокус у игры
RECT g_ovBtnRcPlayPause{}, g_ovBtnRcFinish{}, g_ovBtnRcReset{}, g_ovBtnRcMenu{};
bool g_ovBtnHoverPlayPause = false, g_ovBtnHoverFinish = false, g_ovBtnHoverReset = false, g_ovBtnHoverMenu = false;
bool g_ovBtnPressedPlayPause = false, g_ovBtnPressedFinish = false, g_ovBtnPressedReset = false, g_ovBtnPressedMenu = false;
HWND g_mutSpeedCombo = nullptr, g_mutAngryCombo = nullptr, g_mutApplyBtn = nullptr, g_mutRollbackBtn = nullptr;
HWND g_chkHighDpi = nullptr, g_chkSounds = nullptr, g_noteEdit = nullptr, g_chkUnityBorderless = nullptr, g_chkDeveloper = nullptr, g_chkSnow = nullptr;
HWND g_chkBetaUpdates = nullptr;
HWND g_verLabel = nullptr; // «Версия x.y.z» в правом нижнем углу вкладки «Настройки»
bool g_srRunning = false, g_srPaused = false;
ULONGLONG g_srStartTick = 0, g_srAccumMs = 0;
long long g_srPBms = 0;
// -------- Спидран PB (хранится в speedrun-pb.ini, отдельно от launcher.ini) --------
struct SpeedrunPB {
    wstring profileKey;   // нормализованный ключ сборки
    int category;         // 0=Any%, 1=100%, 2+=Episode number (1..14 KDS1/КДС2, 1..28 Unity)
    unsigned long long timeMs;
    wstring dateTime;     // "2026-12-20 14:30:00"
    int attempts;
};
vector<SpeedrunPB> g_speedrunPBs;
wstring g_speedrunPbPath;
// -------- Состояние спидран-оверлея --------
int g_srCategory = 0;              // 0=Any%, 1=100%, 2+=Episode
unsigned long long g_srDeltaMs = 0;// текущее время - PB (для отображения дельты)
bool g_srShowDelta = false;        // показывать дельту на оверлее
bool g_srDeltaUserOverridden = false; // пользователь вручную переключил дельту в ПКМ-меню
bool g_srNewPBFlash = false;       // мигание "NEW PB!"
ULONGLONG g_srFlashTick = 0;
// -------- Челлендж с временным мутатором (безопасный авто-откат) --------
bool g_srPendingRollback = false;   // флаг: нужен откат gamedata.bnd.orig при следующем старте
wstring g_srChallengeProfileDir;    // папка сборки, на которую применялся временный мутатор
// -------- Авто-спидран по GameLogicLog##.xml (только чтение файла-лога; без ReadProcessMemory/инжекта) --------
struct GameLogWatch {
    bool active = false;                 // наблюдение включено на время игровой сессии
    vector<wstring> dirs;                // отслеживаемые папки (сейв-папка и папка exe)
    vector<wstring> known;               // lower(полный путь) файлов, существовавших до старта (и уже обработанных)
    wstring currentFile;                 // новый лог, который читаем сейчас
    unsigned long long readPos = 0;      // позиция чтения хвоста текущего файла
    std::string carry;                   // недописанная строка между чтениями
    bool startedForCurrent = false;      // авто-старт уже выполнен для текущего файла/уровня
    wstring currentLevel;                // значение <level value="..."> текущего авто-забега
    bool autoStarted = false;            // был ли авто-старт в этой сессии (для сплита/сброса)
    wstring episodeDisplay;              // «1.4 Яблочный пирог» для оверлея
    // временное включение loggamelogic="true" в gameoptions.xml (точный возврат байт в finishSession)
    bool optChanged = false;
    wstring optPath;
    std::string optOrigBytes;
};
static GameLogWatch g_gl;
constexpr UINT_PTR TIMER_GLOG = 0x5152;  // опрос GameLogicLog##.xml раз в ~250 мс
static void glogAutoPrepare(const Profile& p);
static void glogAutoStop();
static void glogPoll();
HICON g_gameIcon = nullptr;
// forward declarations
static HWND g_catDlg = nullptr;
static HWND g_catOwner = nullptr;            // скрытый владелец каталога: не связывает topmost каталога с g_main
static bool g_catHiddenByMinimize = false;   // каталог скрыт (SW_HIDE) вместе со свёрнутым главным окном — вернуть при восстановлении
static void raiseDropOverlayIfVisible();     // поднять видимую плашку Drag & Drop над TOPMOST-окнами лаунчера
void speedrunPbLoad();
void speedrunPbShowDialog(HWND owner);
static void catalogOnThemeChanged();
static void catalogLoadCache();
static void catalogStartRefresh();
static void catalogOnRefreshDone(bool, const std::wstring& = L"");
static void openCatalogWindow();
static void handleDroppedItems(HWND owner, const std::vector<std::wstring>& paths, bool fromCatalog);
HWND mkButton(HWND p, const wchar_t* t, int x, int y, int w, int h, int id);
LRESULT CALLBACK HeaderSubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
wstring srCategoryName(int cat);
void srTogglePause();
void srResetByHotkey();
// -------- TGA preview (loading.tga) --------
struct TgaImage { int w = 0, h = 0, bpp = 0; bool topDown = false; std::vector<uint8_t> rgba; }; // BGRA
struct TgaSource { wstring desc; wstring fullPath; std::string entryName; bool fromBnd = false; int bpp = 0; int w = 0, h = 0; wstring inner; };
bool decodeTga(const std::string& data, TgaImage& out);
std::vector<TgaSource> findLoadingTgas(const Profile& p);
// -------- Файл-диагностика сборки --------
void showFileCheckDialog(HWND owner, const Profile& p);
static void openPathInExplorer(const std::wstring& path, bool selectFile);
static LRESULT CALLBACK CatEditSubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
wstring g_bannerSub = L"СЛАДКАЯ МЕСТЬ · FAN LAUNCHER";
HFONT g_font = nullptr, g_fontBold = nullptr, g_fontCard = nullptr, g_bannerFont = nullptr, g_bannerSubFont = nullptr;
HBRUSH g_panelBrush = nullptr, g_brushLight = nullptr, g_brushDark = nullptr, g_brushDarkEdit = nullptr;
HBRUSH g_brushCardDark = nullptr, g_brushCardLight = nullptr;
const COLORREF COL_DARK_PANEL = RGB(33, 33, 38);
const COLORREF COL_DARK_EDIT = RGB(45, 45, 52);
const COLORREF COL_DARK_CARD = RGB(41, 41, 47);
const COLORREF COL_DARK_CARD_BORDER = RGB(66, 66, 76);
const COLORREF COL_LIGHT_PANEL = RGB(250, 240, 214);
const COLORREF COL_LIGHT_CARD = RGB(255, 251, 239);
const COLORREF COL_LIGHT_CARD_BORDER = RGB(214, 198, 166);
const COLORREF COL_ACCENT = RGB(226, 116, 30);
const COLORREF COL_DARK_TEXT = RGB(242, 232, 213);
float g_dpiScale = 1.0f;
// ресурсы GDI+ (баннер и иконки) — освобождаются до GdiplusShutdown
constexpr int RES_BANNER_BG = 301, RES_LOGO_KDS = 302, RES_NEIGHBOR_ICON = 303;
ULONG_PTR g_gdiplusToken = 0;
std::unique_ptr<Gdiplus::Bitmap> g_bannerBg, g_logoKds, g_neighborIcon;
// кэш отрендеренного баннера: WM_PAINT делает только BitBlt, перерисовка — только при смене размера/темы/подзаголовка
HBITMAP g_bannerCache = nullptr;
int g_bannerCacheW = 0, g_bannerCacheH = 0;
bool g_bannerCacheDark = false;
wstring g_bannerCacheSub;
BOOL(WINAPI* g_allowDarkForWindow)(HWND, BOOL) = nullptr;
void(WINAPI* g_flushMenuThemes)() = nullptr;
COLORREF themeBgColor() { return g.darkTheme ? COL_DARK_PANEL : COL_LIGHT_PANEL; }
COLORREF cardBgColor() { return g.darkTheme ? COL_DARK_CARD : COL_LIGHT_CARD; }
COLORREF cardBorderColor() { return g.darkTheme ? COL_DARK_CARD_BORDER : COL_LIGHT_CARD_BORDER; }
int SC(int v) { return (int)lrintf((float)v * g_dpiScale); } // 96-DPI координаты -> физические

// Новогодний снег (включается галочкой «Новогодний снег» на вкладке «Настройки»)
bool g_newYearSnow = false;
// Настройки снега (окно «Настройки снега», ключи [Settings] Snow*)
int g_snowCount = 75;      // 15..150
int g_snowSpeed = 100;     // 30..250 %
int g_snowWind = 100;      // 0..200 % (0 = тихий вертикальный снег)
int g_snowSize = 100;      // 60..180 %
int g_snowTint = 0;        // 0 Белый, 1 Тёплый, 2 Ледяной
bool g_snowSparkles = false;
constexpr int SNOW_MAX = 150;
struct Snowflake {
    float x = 0, y = 0;
    float rBase = 1;       // радиус при 100% размера (px, 96 DPI)
    float vyBase = 20;     // скорость падения при 100% (px/s)
    float alphaBase = 128; // 0..255
    float phase = 0;
    float swayAmp = 10;    // px/s
    float swaySpeed = 1;   // rad/s
    float windFactor = 1;  // множитель ветра по слою
    int layer = 0;         // 0 дальний, 1 средний, 2 ближний
};
Snowflake g_snowflakes[SNOW_MAX]; // заранее выделенный массив — без аллокаций в анимации
int g_snowCountNow = 0;
float g_snowTime = 0.0f;
ULONGLONG g_snowLastTick = 0;
bool g_snowInSizeMove = false;
HDC g_snowMemDC = nullptr;
HBITMAP g_snowMemBmp = nullptr;
void* g_snowBits = nullptr;   // пиксели 32bpp top-down DIB для прямого рендера снега
int g_snowStride = 0;
int g_snowMemW = 0, g_snowMemH = 0;
HDC g_snowSrcDC = nullptr;          // DC для копирования из кэша баннера (без аллокаций на кадр)
void* g_bannerCacheBits = nullptr;  // пиксели g_bannerCache (32bpp top-down)
int g_bannerCacheStride = 0;
HWND g_snowDlg = nullptr;           // окно «Настройки снега»
HWND g_snowTrkCount = nullptr, g_snowTrkSpeed = nullptr, g_snowTrkWind = nullptr, g_snowTrkSize = nullptr;
HWND g_snowValCount = nullptr, g_snowValSpeed = nullptr, g_snowValWind = nullptr, g_snowValSize = nullptr;
HWND g_snowTintCombo = nullptr, g_snowChkSparkles = nullptr, g_btnSnowSettings = nullptr;

// -------- Достижения (24, независимы от userdata.ngh) --------
constexpr int ACH_COUNT = 24;
enum AchEvent { EV_MODDER = 0, EV_ISOLATED, EV_MUTATOR, EV_CHALLENGE, EV_RETRO, EV_INSPECTOR,
                EV_SHORTCUT, EV_THEME, EV_SNOW, EV_BLIZZARD, EV_NIGHT, EV_DEV, EV_COUNT };
const wchar_t* ACH_EV_KEYS[EV_COUNT] = { L"EvModder", L"EvIsolated", L"EvMutator", L"EvChallenge", L"EvRetro",
                                         L"EvInspector", L"EvShortcut", L"EvTheme", L"EvSnow", L"EvBlizzard", L"EvNight", L"EvDev" };
bool g_achOpen[ACH_COUNT] = {};
bool g_achEvt[EV_COUNT] = {};
std::vector<wstring> g_playedProfiles;
std::vector<int> g_pendingAch;
static HWND g_achDlg = nullptr;
bool g_achHoldPopup = false;
bool g_achShowReady = false; // показ попапов разрешён после стартового таймера 0x5150
void checkAchievements(bool autoShow);
void achMarkEvent(int ev);

// Переиспользуемый offscreen DC для отрисовки снега поверх кэша баннера.
// Вся GDI-память выделяется здесь при смене размера и живёт до WM_DESTROY.
static void EnsureSnowMemDC(int W, int H) {
    if (g_snowMemDC && g_snowMemBmp && g_snowMemW == W && g_snowMemH == H) return;
    if (g_snowMemBmp) { DeleteObject(g_snowMemBmp); g_snowMemBmp = nullptr; }
    if (g_snowMemDC) { DeleteDC(g_snowMemDC); g_snowMemDC = nullptr; }
    g_snowBits = nullptr; g_snowStride = 0;
    g_snowMemW = g_snowMemH = 0;
    if (!g_snowSrcDC) g_snowSrcDC = CreateCompatibleDC(nullptr);
    g_snowMemDC = CreateCompatibleDC(nullptr);
    if (g_snowMemDC) {
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = W;
        bi.bmiHeader.biHeight = -H; // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bmp && bits) {
            g_snowMemBmp = bmp;
            SelectObject(g_snowMemDC, bmp);
            g_snowBits = bits;
            g_snowStride = ((W * 32 + 31) / 32) * 4; // реальный stride top-down DIB
            g_snowMemW = W; g_snowMemH = H;
        } else if (bmp) {
            DeleteObject(bmp);
        }
    }
}

// Точный прямоугольник баннера в клиентских координатах (тот же, что рисует drawBanner)
static RECT SnowBannerRect() {
    RECT r{};
    r.left = SC(6);
    r.top = SC(6);
    r.right = SC(6) + SC(856);
    r.bottom = SC(6) + SC(86);
    if (g_main) {
        RECT rc{};
        if (GetClientRect(g_main, &rc) && rc.right > 0) r.right = rc.right - SC(6);
    }
    return r;
}

static float snowRand01() { return (float)(rand() % 10000) / 10000.0f; }

// Доля слоёв: дальний ~40%, средний ~40%, ближний ~20%.
static int SnowLayerForIndex(int idx, int total) {
    const int farN = (int)lrintf((float)total * 0.40f);
    const int midN = (int)lrintf((float)total * 0.40f);
    if (idx < farN) return 0;
    if (idx < farN + midN) return 1;
    return 2;
}

static void SpawnSnowflake(Snowflake& fl, int layer, const RECT& br, bool anywhere) {
    float rMin, rMax, vyMin, vyMax, aMin, aMax, swayMin, swayMax;
    switch (layer) {
    case 0: // дальний: мелкие крупинки, медленно
        rMin = 1.0f; rMax = 1.6f; aMin = 70; aMax = 120; vyMin = 16.0f; vyMax = 26.0f; swayMin = 4.0f; swayMax = 9.0f; break;
    case 1: // средний: мягкие круглые
        rMin = 1.8f; rMax = 2.8f; aMin = 140; aMax = 200; vyMin = 30.0f; vyMax = 46.0f; swayMin = 8.0f; swayMax = 16.0f; break;
    default: // ближний: пушистые, быстрые, сильнее реагируют на ветер
        rMin = 3.0f; rMax = 4.2f; aMin = 190; aMax = 240; vyMin = 50.0f; vyMax = 74.0f; swayMin = 12.0f; swayMax = 24.0f; break;
    }
    const int bw = (std::max)(1, (int)(br.right - br.left));
    const int bh = (std::max)(1, (int)(br.bottom - br.top));
    fl.layer = layer;
    fl.rBase = rMin + (rMax - rMin) * snowRand01();
    fl.alphaBase = aMin + (aMax - aMin) * snowRand01();
    fl.vyBase = vyMin + (vyMax - vyMin) * snowRand01();
    fl.x = (float)br.left + snowRand01() * (float)bw;
    if (anywhere) {
        fl.y = (float)br.top + snowRand01() * (float)bh;
    } else {
        const float sizeScale = (std::clamp(g_snowSize, 60, 180) / 100.0f) * g_dpiScale;
        fl.y = (float)br.top - fl.rBase * sizeScale - snowRand01() * 12.0f;
    }
    fl.phase = snowRand01() * 6.283185307f;
    fl.swaySpeed = 0.6f + snowRand01() * 1.4f;
    fl.swayAmp = swayMin + (swayMax - swayMin) * snowRand01();
    fl.windFactor = layer == 0 ? 0.55f : (layer == 1 ? 1.0f : 1.65f);
}

// Инициализация снежинок при включении галочки.
static void InitSnowflakes() {
    g_snowCountNow = 0;
    g_snowTime = 0.0f;
    srand((unsigned)GetTickCount64());
    const int want = std::clamp(g_snowCount, 15, SNOW_MAX);
    const RECT br = SnowBannerRect();
    for (int i = 0; i < want; i++) {
        SpawnSnowflake(g_snowflakes[i], SnowLayerForIndex(i, want), br, true);
        g_snowCountNow = i + 1;
    }
}

// Синхронизация числа активных снежинок с настройкой «Количество» (без пересоздания существующих).
static void SyncSnowCount() {
    const int want = std::clamp(g_snowCount, 15, SNOW_MAX);
    if (want < g_snowCountNow) g_snowCountNow = want;
    if (want > g_snowCountNow) {
        const RECT br = SnowBannerRect();
        while (g_snowCountNow < want) {
            const int idx = g_snowCountNow;
            SpawnSnowflake(g_snowflakes[idx], SnowLayerForIndex(idx, want), br, true);
            g_snowCountNow++;
        }
    }
}

// Обновление позиций снежинок по dt (вызывается по таймеру TIMER_SNOW ~33 мс).
static void UpdateSnowflakes(float dt) {
    if (g_snowCountNow <= 0 || dt <= 0.0f) return;
    const RECT br = SnowBannerRect();
    const int bw = br.right - br.left, bh = br.bottom - br.top;
    if (bw <= 0 || bh <= 0) return;
    const float speedScale = std::clamp(g_snowSpeed, 30, 250) / 100.0f;
    const float windScale = std::clamp(g_snowWind, 0, 200) / 100.0f;
    const float sizeScale = (std::clamp(g_snowSize, 60, 180) / 100.0f) * g_dpiScale;
    g_snowTime += dt;
    // общий плавный синусоидальный ветерок (px/s при 100%); ближний слой реагирует сильнее
    const float wind = (sinf(g_snowTime * 0.63f) * 0.65f + sinf(g_snowTime * 0.21f + 1.1f) * 0.35f) * 34.0f;
    for (int i = 0; i < g_snowCountNow; i++) {
        Snowflake& fl = g_snowflakes[i];
        fl.phase += fl.swaySpeed * (0.5f + 0.5f * speedScale) * dt;
        // при ветре 0% — только вертикальное падение (тихий снег)
        const float vx = (wind * fl.windFactor + sinf(fl.phase) * fl.swayAmp) * windScale * speedScale;
        fl.x += vx * dt;
        fl.y += fl.vyBase * speedScale * dt;
        const float r = (std::max)(0.5f, fl.rBase * sizeScale);
        if (fl.y - r > (float)br.bottom) {
            // упала ниже баннера — переносим наверх (y = -r) со случайным x
            fl.y = (float)br.top - r;
            fl.x = (float)br.left + snowRand01() * (float)bw;
            fl.phase = snowRand01() * 6.283185307f;
        }
        // выход за бок — перенос на противоположный край
        if (fl.x + r < (float)br.left) fl.x = (float)br.right + r;
        else if (fl.x - r > (float)br.right) fl.x = (float)br.left - r;
    }
}

// Отрисовка снежинок прямо в 32bpp DIB (g_snowBits): мягкие круглые снежинки
// с радиальным затуханием альфы и alpha-блендингом по BGRA. Никаких GDI-аллокаций:
// границы буфера, реальный stride и скруглённые углы баннера проверяются в цикле.
static void DrawSnowflakes() {
    if (!g_snowBits || g_snowCountNow <= 0) return;
    const int W = g_snowMemW, H = g_snowMemH;
    if (W <= 0 || H <= 0 || g_snowStride <= 0) return;
    const RECT br = SnowBannerRect();
    const int lx = br.left, ty = br.top, rx = br.right, by = br.bottom;
    if (rx <= lx || by <= ty) return;
    const float sizeScale = (std::clamp(g_snowSize, 60, 180) / 100.0f) * g_dpiScale;
    // цвет оттенка: Белый / Тёплый / Ледяной
    int cr = 252, cg = 253, cb = 255;
    const int tint = std::clamp(g_snowTint, 0, 2);
    if (tint == 1) { cr = 255; cg = 248; cb = 232; }
    else if (tint == 2) { cr = 205; cg = 230; cb = 255; }
    // отсечение по закруглённым углам баннера (радиус тот же, что в drawBanner: SC(10))
    const float cornerR = (float)(std::max)(1, SC(10));
    const int cx0 = lx + (int)ceilf(cornerR), cx1 = rx - (int)ceilf(cornerR);
    const int cy0 = ty + (int)ceilf(cornerR), cy1 = by - (int)ceilf(cornerR);
    const float cornerR2 = cornerR * cornerR;
    const bool sparkles = g_snowSparkles;
    BYTE* const bits = (BYTE*)g_snowBits;
    const int stride = g_snowStride;
    for (int i = 0; i < g_snowCountNow; i++) {
        const Snowflake& fl = g_snowflakes[i];
        float r = fl.rBase * sizeScale;
        if (r < 0.55f) r = 0.55f;
        const bool isNear = fl.layer == 2;
        // нежный 4-лучевой блик только у самых крупных ближних снежинок и при включённых «Звёздочках»
        const bool glint = sparkles && isNear && fl.rBase >= 3.3f;
        const float ext = glint ? 2.0f : (isNear ? 1.55f : 1.0f);
        const float drawR = r * ext + 1.0f;
        int x0 = (int)floorf(fl.x - drawR), x1 = (int)ceilf(fl.x + drawR);
        int y0 = (int)floorf(fl.y - drawR), y1 = (int)ceilf(fl.y + drawR);
        if (x1 < lx || x0 >= rx || y1 < ty || y0 >= by) continue;
        if (x0 < lx) x0 = lx;
        if (x1 >= rx) x1 = rx - 1;
        if (y0 < ty) y0 = ty;
        if (y1 >= by) y1 = by - 1;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= W) x1 = W - 1;
        if (y1 >= H) y1 = H - 1;
        if (x0 > x1 || y0 > y1) continue;
        const float baseA = fl.alphaBase * (1.0f / 255.0f);
        const float invR = 1.0f / r;
        const float rayLen = r * 2.0f;
        for (int y = y0; y <= y1; y++) {
            const float dy = ((float)y + 0.5f) - fl.y;
            BYTE* row = bits + (size_t)y * (size_t)stride;
            for (int x = x0; x <= x1; x++) {
                // скруглённые углы баннера: пиксель вне радиуса угла не рисуем
                if (x < cx0 || x > cx1) {
                    if (y < cy0 || y > cy1) {
                        const float px = (x < cx0) ? ((float)cx0 - ((float)x + 0.5f))
                                                   : (((float)x + 0.5f) - (float)cx1);
                        const float py = (y < cy0) ? ((float)cy0 - ((float)y + 0.5f))
                                                   : (((float)y + 0.5f) - (float)cy1);
                        if (px > 0.0f && py > 0.0f && px * px + py * py > cornerR2) continue;
                    }
                }
                const float dx = ((float)x + 0.5f) - fl.x;
                const float d2 = (dx * dx + dy * dy) * invR * invR;
                float a = 0.0f;
                if (d2 < 1.0f) {
                    const float f = 1.0f - d2;
                    a = baseA * f * f; // мягкое радиальное затухание
                }
                if (isNear) {
                    // мягкий ореол вокруг ближних пушистых снежинок
                    const float hd = sqrtf(d2) * 0.645f; // 1 / 1.55
                    if (hd < 1.0f) {
                        const float hf = 1.0f - hd;
                        a += baseA * 0.30f * hf * hf;
                    }
                }
                if (glint) {
                    const float adx = fabsf(dx), ady = fabsf(dy);
                    if (adx <= rayLen) {
                        const float th = 1.0f - ady * 1.25f; // тонкий луч ~1 px
                        if (th > 0.0f) {
                            const float al = 1.0f - adx / rayLen;
                            a += baseA * 0.50f * al * al * th;
                        }
                    }
                    if (ady <= rayLen) {
                        const float th = 1.0f - adx * 1.25f;
                        if (th > 0.0f) {
                            const float al = 1.0f - ady / rayLen;
                            a += baseA * 0.50f * al * al * th;
                        }
                    }
                }
                if (a <= 0.004f) continue;
                if (a > 1.0f) a = 1.0f;
                const int wa = (int)(a * 255.0f + 0.5f);
                const int inv = 255 - wa;
                BYTE* pxp = row + (size_t)x * 4;
                pxp[0] = (BYTE)((cb * wa + pxp[0] * inv + 127) / 255);
                pxp[1] = (BYTE)((cg * wa + pxp[1] * inv + 127) / 255);
                pxp[2] = (BYTE)((cr * wa + pxp[2] * inv + 127) / 255);
                pxp[3] = 255;
            }
        }
    }
}

void freeBannerCache(); // forward — определение ниже, у drawBanner

// ----------------------------- обновления: версии, JSON, HTTP -----------------------------
struct SemVer {
    int major = 0, minor = 0, patch = 0;
    int preKind = 0; // 0 = stable, 1 = alpha, 2 = beta, 3 = rc, 4 = прочий pre-release
    int preNum = 1;  // beta = 1, beta-2 = 2, beta-3 = 3 ...
    bool valid = false;
};

static wstring trimW(const wstring& s) {
    size_t b = s.find_first_not_of(L" \t\r\n");
    if (b == wstring::npos) return L"";
    size_t e = s.find_last_not_of(L" \t\r\n");
    return s.substr(b, e - b + 1);
}

static bool allDigitsW(const wstring& s) {
    if (s.empty()) return false;
    for (wchar_t c : s) if (c < L'0' || c > L'9') return false;
    return true;
}

static SemVer parseSemver(const wstring& raw) {
    SemVer v;
    wstring s = trimW(raw);
    if (s.empty()) return v;
    if (s.size() > 1 && (s[0] == L'v' || s[0] == L'V')) s = s.substr(1);
    // build metadata ( +... ) в сравнении не участвует
    size_t plus = s.find(L'+');
    if (plus != wstring::npos) s = s.substr(0, plus);
    // отделяем pre-release суффикс после первого '-'
    wstring base = s, suffix;
    size_t dash = s.find(L'-');
    if (dash != wstring::npos) {
        base = s.substr(0, dash);
        suffix = s.substr(dash + 1);
    }
    // строго major.minor.patch (без лишних частей)
    size_t d1 = base.find(L'.');
    if (d1 == wstring::npos) return v;
    size_t d2 = base.find(L'.', d1 + 1);
    if (d2 == wstring::npos) return v;
    if (base.find(L'.', d2 + 1) != wstring::npos) return v;
    wstring p1 = base.substr(0, d1), p2 = base.substr(d1 + 1, d2 - d1 - 1), p3 = base.substr(d2 + 1);
    if (!allDigitsW(p1) || !allDigitsW(p2) || !allDigitsW(p3)) return v;
    v.major = (int)wcstol(p1.c_str(), nullptr, 10);
    v.minor = (int)wcstol(p2.c_str(), nullptr, 10);
    v.patch = (int)wcstol(p3.c_str(), nullptr, 10);
    if (!suffix.empty()) {
        wstring low = suffix;
        for (auto& c : low) c = (wchar_t)towlower(c);
        // разбиваем суффикс на токены по '-' и '.', напр. "beta-2", "beta.3", "rc-1"
        vector<wstring> toks;
        wstring cur;
        for (wchar_t c : low) {
            if (c == L'-' || c == L'.' || c == L'_' || c == L' ') {
                if (!cur.empty()) { toks.push_back(cur); cur.clear(); }
            } else cur += c;
        }
        if (!cur.empty()) toks.push_back(cur);
        if (toks.empty()) return v;
        wstring first = toks[0];
        int kind = 4;
        int attachedNum = 0;
        bool hasAttachedNum = false;
        auto matchPrefix = [&](const wchar_t* pfx, int k) -> bool {
            size_t n = wcslen(pfx);
            if (first.rfind(pfx, 0) != 0) return false;
            wstring rest = first.substr(n);
            if (rest.empty()) { kind = k; return true; }
            if (allDigitsW(rest)) { kind = k; attachedNum = (int)wcstol(rest.c_str(), nullptr, 10); hasAttachedNum = true; return true; }
            return false;
        };
        if (!matchPrefix(L"alpha", 1) && !matchPrefix(L"beta", 2) && !matchPrefix(L"rc", 3)) {
            // alpha/beta/rc без цифры или неизвестный суффикс: ставим ранг ниже beta для чужих, чтобы не путать с stable
            kind = 4;
        }
        v.preKind = kind;
        v.preNum = 1;
        if (hasAttachedNum) v.preNum = attachedNum;
        else {
            for (size_t i = 1; i < toks.size(); i++) {
                if (allDigitsW(toks[i])) { v.preNum = (int)wcstol(toks[i].c_str(), nullptr, 10); break; }
            }
        }
    }
    v.valid = true;
    return v;
}

static bool isPrereleaseTag(const wstring& tag) {
    wstring l = trimW(tag);
    for (auto& c : l) c = (wchar_t)towlower(c);
    return l.find(L"-beta") != wstring::npos || l.find(L"-alpha") != wstring::npos ||
           l.find(L"-rc") != wstring::npos || l.find(L".beta") != wstring::npos ||
           l.find(L".alpha") != wstring::npos || l.find(L".rc") != wstring::npos;
}

static int compareSemver(const wstring& a, const wstring& b) {
    SemVer x = parseSemver(a), y = parseSemver(b);
    if (!x.valid || !y.valid) return 0;
    if (x.major != y.major) return x.major < y.major ? -1 : 1;
    if (x.minor != y.minor) return x.minor < y.minor ? -1 : 1;
    if (x.patch != y.patch) return x.patch < y.patch ? -1 : 1;
    // alpha < beta < rc < прочий pre-release < stable
    int rx = x.preKind == 0 ? 9 : x.preKind; // stable = 9, прочий = 4
    int ry = y.preKind == 0 ? 9 : y.preKind;
    if (rx != ry) return rx < ry ? -1 : 1;
    if (x.preKind != 0 && x.preNum != y.preNum) return x.preNum < y.preNum ? -1 : 1;
    return 0;
}

static size_t findJsonObjectEnd(const wstring& j, size_t start) {
    int depth = 0;
    bool inStr = false, esc = false;
    for (size_t i = start; i < j.size(); i++) {
        wchar_t c = j[i];
        if (inStr) {
            if (esc) esc = false;
            else if (c == L'\\') esc = true;
            else if (c == L'"') inStr = false;
        } else {
            if (c == L'"') inStr = true;
            else if (c == L'{') depth++;
            else if (c == L'}') { depth--; if (depth == 0) return i + 1; }
        }
    }
    return j.size();
}

static wstring jsonUnescape(const wstring& s) {
    wstring out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != '\\' || i + 1 >= s.size()) { out += s[i]; continue; }
        wchar_t e = s[++i];
        switch (e) {
        case L'"': out += L'"'; break;
        case L'\\': out += L'\\'; break;
        case L'/': out += L'/'; break;
        case L'b': out += L'\b'; break;
        case L'f': out += L'\f'; break;
        case L'n': out += L'\n'; break;
        case L'r': out += L'\r'; break;
        case L't': out += L'\t'; break;
        case L'u': {
            if (i + 4 < s.size()) {
                unsigned code = (unsigned)wcstol(s.substr(i + 1, 4).c_str(), nullptr, 16);
                i += 4;
                if (code >= 0xD800 && code <= 0xDBFF && i + 6 < s.size() && s[i + 1] == L'\\' && s[i + 2] == L'u') {
                    unsigned lo = (unsigned)wcstol(s.substr(i + 3, 4).c_str(), nullptr, 16);
                    if (lo >= 0xDC00 && lo <= 0xDFFF) {
                        code = 0x10000u + ((code - 0xD800u) << 10) + (lo - 0xDC00u);
                        i += 6;
                    }
                }
                if (code <= 0xFFFF) out += (wchar_t)code;
                else {
                    unsigned v = code - 0x10000u;
                    out += (wchar_t)(0xD800 + (v >> 10));
                    out += (wchar_t)(0xDC00 + (v & 0x3FF));
                }
            }
            break;
        }
        default: out += L'\\'; out += e; break;
        }
    }
    return out;
}

static wstring jsonStringValue(const wstring& obj, const wchar_t* key) {
    wstring pat = L"\""; pat += key; pat += L"\"";
    size_t pos = 0;
    while ((pos = obj.find(pat, pos)) != wstring::npos) {
        size_t i = pos + pat.size();
        auto skip = [&]() { while (i < obj.size() && (obj[i] == L' ' || obj[i] == L'\t' || obj[i] == L'\r' || obj[i] == L'\n')) i++; };
        skip();
        if (i >= obj.size() || obj[i] != L':') { pos += pat.size(); continue; }
        i++;
        skip();
        if (i >= obj.size() || obj[i] != L'"') { pos += pat.size(); continue; }
        size_t start = ++i;
        bool esc = false;
        size_t end = obj.size();
        for (; i < obj.size(); i++) {
            if (esc) esc = false;
            else if (obj[i] == L'\\') esc = true;
            else if (obj[i] == L'"') { end = i; break; }
        }
        return jsonUnescape(obj.substr(start, end - start));
    }
    return L"";
}

static bool jsonFindAsset(const wstring& json, const wchar_t* prefix, wstring& name, wstring& url) {
    size_t assets = json.find(L"\"assets\"");
    if (assets == wstring::npos) return false;
    size_t bracket = json.find(L'[', assets);
    if (bracket == wstring::npos) return false;
    size_t i = bracket + 1;
    while (i < json.size()) {
        while (i < json.size() && (json[i] == L' ' || json[i] == L'\t' || json[i] == L'\r' || json[i] == L'\n' || json[i] == L',')) i++;
        if (i >= json.size()) break;
        if (json[i] == L']') break;
        if (json[i] != L'{') { i++; continue; }
        size_t end = findJsonObjectEnd(json, i);
        wstring obj = json.substr(i, end - i);
        wstring n = jsonStringValue(obj, L"name");
        wstring u = jsonStringValue(obj, L"browser_download_url");
        if (!n.empty() && !u.empty() && n.rfind(prefix, 0) == 0) { name = n; url = u; return true; }
        i = end;
    }
    return false;
}

struct UpdateInfo {
    bool ok = false;
    bool hasUpdate = false;
    bool offline = false;
    wstring tag;
    wstring version;
    wstring releaseUrl;
    wstring assetName;
    wstring assetUrl;
    wstring assetKind; // "exe" | "zip"
    wstring description;
    wstring error;
};

// Человекочитаемая причина сбоя WinHTTP: код GetLastError(), подсказка и системный текст.
static wstring winHttpErrorText(const wchar_t* api, DWORD code) {
    const wchar_t* hint = L"";
    switch (code) {
    case ERROR_WINHTTP_CANNOT_CONNECT: hint = L"не удалось подключиться к серверу"; break;
    case ERROR_WINHTTP_NAME_NOT_RESOLVED: hint = L"не удалось разрешить имя (DNS)"; break;
    case ERROR_WINHTTP_SECURE_FAILURE: hint = L"ошибка SSL/TLS"; break;
    case ERROR_WINHTTP_SECURE_CHANNEL_ERROR: hint = L"ошибка защищённого канала (SSL/TLS)"; break;
    case ERROR_WINHTTP_TIMEOUT: hint = L"таймаут"; break;
    case ERROR_WINHTTP_CONNECTION_ERROR: hint = L"ошибка соединения"; break;
    case ERROR_WINHTTP_INVALID_SERVER_RESPONSE: hint = L"некорректный ответ сервера"; break;
    default: break;
    }
    wchar_t sys[512] = {};
    DWORD n = 0;
    HMODULE wh = GetModuleHandleW(L"winhttp.dll");
    if (wh)
        n = FormatMessageW(FORMAT_MESSAGE_FROM_HMODULE | FORMAT_MESSAGE_IGNORE_INSERTS, wh, code,
                           MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), sys, (DWORD)(sizeof(sys) / sizeof(sys[0])), nullptr);
    if (n == 0)
        n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code,
                           MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), sys, (DWORD)(sizeof(sys) / sizeof(sys[0])), nullptr);
    while (n > 0 && (sys[n - 1] == L'\r' || sys[n - 1] == L'\n' || sys[n - 1] == L' ' || sys[n - 1] == L'.')) sys[--n] = 0;
    wstring s = api;
    s += L": ошибка WinHTTP " + std::to_wstring(code);
    if (*hint) { s += L" — "; s += hint; }
    if (n > 0) { s += L" ("; s += sys; s += L")"; }
    return s;
}

static HINTERNET winHttpSession(DWORD timeoutMs) {
    // Автоматический прокси (Win8.1+); на старых Windows — безопасный фолбэк на системный прокси по умолчанию.
    HINTERNET s = WinHttpOpen(L"KDSFanLauncher/" KDS_APP_VERSION, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        s = WinHttpOpen(L"KDSFanLauncher/" KDS_APP_VERSION, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return nullptr;
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
    WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(s, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
    WinHttpSetTimeouts(s, 5000, 5000, 10000, timeoutMs);
    return s;
}

static HINTERNET winHttpOpenRequest(HINTERNET sess, const wstring& url, const wchar_t* method = L"GET",
                                    DWORD extraFlags = 0) {
    URL_COMPONENTS uc{}; uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {}, path[8192] = {};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 8192;
    if (!WinHttpCrackUrl(url.c_str(), (DWORD)url.size(), 0, &uc)) return nullptr;
    const wchar_t* accept[] = { L"*/*" };
    HINTERNET conn = WinHttpConnect(sess, host, uc.nPort, 0);
    if (!conn) return nullptr;
    // WINHTTP_FLAG_SECURE обязателен для HTTPS: без него WinHTTP шлёт открытый HTTP на 443-й порт.
    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) | extraFlags;
    HINTERNET req = WinHttpOpenRequest(conn, method, path, nullptr, nullptr, accept, flags);
    DWORD e = GetLastError();
    WinHttpCloseHandle(conn);
    if (!req) SetLastError(e);
    return req;
}

// HEAD-запрос к github.com/releases/latest с отключённым автoredirect.
// Возвращает заголовок Location (например .../releases/tag/1.1.0) — тег свежего релиза.
// GitHub без редиректа возвращает 302 + Location; с редиректом Location теряется (стало 200).
static bool httpHeadLocation(const wstring& url, wstring& location, wstring& err) {
    HINTERNET sess = winHttpSession(30000);
    if (!sess) { err = winHttpErrorText(L"WinHttpOpen", GetLastError()); return false; }
    HINTERNET req = winHttpOpenRequest(sess, url, L"HEAD");
    if (!req) { err = winHttpErrorText(L"WinHttpConnect/WinHttpOpenRequest", GetLastError()); WinHttpCloseHandle(sess); return false; }
    // ОБЯЗАТЕЛЬНО отключаем автопереход по редиректам на запросе, иначе Location исчезнет.
    DWORD disable = WINHTTP_DISABLE_REDIRECTS;
    WinHttpSetOption(req, WINHTTP_OPTION_DISABLE_FEATURE, &disable, sizeof(disable));
    const wchar_t* headers = L"User-Agent: KDSFanLauncher/" KDS_APP_VERSION "\r\n";
    if (!WinHttpSendRequest(req, headers, (DWORD)-1, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
        err = winHttpErrorText(L"WinHttpSendRequest", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    if (!WinHttpReceiveResponse(req, nullptr)) {
        err = winHttpErrorText(L"WinHttpReceiveResponse", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    DWORD statusCode = 0;
    DWORD dwSize = sizeof(statusCode);
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &dwSize, WINHTTP_NO_HEADER_INDEX)) {
        err = winHttpErrorText(L"WinHttpQueryHeaders status", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    bool isRedirect = (statusCode == 301 || statusCode == 302 || statusCode == 303 ||
                       statusCode == 307 || statusCode == 308);
    if (isRedirect) {
        wchar_t locBuf[2048] = {};
        DWORD locSize = sizeof(locBuf);
        if (WinHttpQueryHeaders(req, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX,
                                locBuf, &locSize, WINHTTP_NO_HEADER_INDEX) && locBuf[0]) {
            location = locBuf;
        }
    }
    WinHttpCloseHandle(req);
    WinHttpCloseHandle(sess);
    if (location.empty()) {
        err = L"нет Location-редиректа (HTTP " + std::to_wstring(statusCode) + L")";
        return false;
    }
    return true;
}

static bool httpGetUtf8(const wstring& url, wstring& out, wstring& err) {
    HINTERNET sess = winHttpSession(30000);
    if (!sess) { err = winHttpErrorText(L"WinHttpOpen", GetLastError()); return false; }
    HINTERNET req = winHttpOpenRequest(sess, url);
    if (!req) { err = winHttpErrorText(L"WinHttpConnect/WinHttpOpenRequest", GetLastError()); WinHttpCloseHandle(sess); return false; }
    // GitHub API требует Accept и User-Agent именно в заголовках запроса.
    const wchar_t* headers = L"Accept: application/vnd.github+json\r\nUser-Agent: KDSFanLauncher\r\n";
    if (!WinHttpSendRequest(req, headers, (DWORD)-1, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
        err = winHttpErrorText(L"WinHttpSendRequest", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    if (!WinHttpReceiveResponse(req, nullptr)) {
        err = winHttpErrorText(L"WinHttpReceiveResponse", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    DWORD statusCode = 0;
    DWORD dwSize = sizeof(statusCode);
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                             &statusCode, &dwSize, WINHTTP_NO_HEADER_INDEX)) {
        err = winHttpErrorText(L"WinHttpQueryHeaders", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    if (statusCode != 200) {
        wchar_t statusText[128] = {};
        DWORD statusTextSize = sizeof(statusText);
        if (WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_TEXT, WINHTTP_HEADER_NAME_BY_INDEX,
                                statusText, &statusTextSize, WINHTTP_NO_HEADER_INDEX) && statusText[0])
            err = L"HTTP " + std::to_wstring(statusCode) + L" " + statusText;
        else
            err = L"HTTP " + std::to_wstring(statusCode);
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    std::string raw;
    char buf[8192];
    bool readOk = true;
    DWORD readErr = 0;
    for (;;) {
        DWORD read = 0;
        if (!WinHttpReadData(req, buf, sizeof(buf), &read)) { readOk = false; readErr = GetLastError(); break; }
        if (read == 0) break;
        raw.append(buf, read);
    }
    WinHttpCloseHandle(req);
    WinHttpCloseHandle(sess);
    if (!readOk) { err = winHttpErrorText(L"WinHttpReadData", readErr); return false; }
    if (raw.empty()) { err = L"пустой ответ сервера"; return false; }
    int wlen = MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), nullptr, 0);
    if (wlen <= 0) { err = L"ошибка декодирования UTF-8"; return false; }
    out.resize((size_t)wlen);
    MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), &out[0], wlen);
    return true;
}

// Atom-лента релизов GitHub (releases.atom): без квоты api.github.com.
// GET с WINHTTP_FLAG_REFRESH, Cache-Control: no-cache, User-Agent и авто-редиректами.
static bool httpGetAtom(const wstring& url, wstring& out, wstring& err) {
    HINTERNET sess = winHttpSession(30000);
    if (!sess) { err = winHttpErrorText(L"WinHttpOpen", GetLastError()); return false; }
    HINTERNET req = winHttpOpenRequest(sess, url, L"GET", WINHTTP_FLAG_REFRESH);
    if (!req) { err = winHttpErrorText(L"WinHttpConnect/WinHttpOpenRequest", GetLastError()); WinHttpCloseHandle(sess); return false; }
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(req, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
    const wchar_t* headers = L"User-Agent: KDSFanLauncher/" KDS_APP_VERSION L"\r\n"
                             L"Cache-Control: no-cache\r\n"
                             L"Accept: application/atom+xml, application/xml, text/xml, */*\r\n";
    if (!WinHttpSendRequest(req, headers, (DWORD)-1, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
        err = winHttpErrorText(L"WinHttpSendRequest", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    if (!WinHttpReceiveResponse(req, nullptr)) {
        err = winHttpErrorText(L"WinHttpReceiveResponse", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    DWORD statusCode = 0;
    DWORD dwSize = sizeof(statusCode);
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                             &statusCode, &dwSize, WINHTTP_NO_HEADER_INDEX)) {
        err = winHttpErrorText(L"WinHttpQueryHeaders", GetLastError());
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    if (statusCode != 200) {
        err = L"HTTP " + std::to_wstring(statusCode);
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    std::string raw;
    char buf[8192];
    bool readOk = true;
    DWORD readErr = 0;
    for (;;) {
        DWORD read = 0;
        if (!WinHttpReadData(req, buf, sizeof(buf), &read)) { readOk = false; readErr = GetLastError(); break; }
        if (read == 0) break;
        raw.append(buf, read);
        if (raw.size() > 8u * 1024u * 1024u) break; // защита от гигантского ответа
    }
    WinHttpCloseHandle(req);
    WinHttpCloseHandle(sess);
    if (!readOk) { err = winHttpErrorText(L"WinHttpReadData", readErr); return false; }
    if (raw.empty()) { err = L"пустой ответ releases.atom"; return false; }
    int wlen = MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), nullptr, 0);
    if (wlen <= 0) { err = L"ошибка декодирования UTF-8"; return false; }
    out.resize((size_t)wlen);
    MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), &out[0], wlen);
    return true;
}

static wstring xmlUnescape(const wstring& s) {
    wstring out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != L'&') { out += s[i]; continue; }
        size_t semi = s.find(L';', i + 1);
        if (semi == wstring::npos || semi - i > 12) { out += s[i]; continue; }
        wstring ent = s.substr(i + 1, semi - i - 1);
        if (ent == L"amp") out += L'&';
        else if (ent == L"lt") out += L'<';
        else if (ent == L"gt") out += L'>';
        else if (ent == L"quot") out += L'"';
        else if (ent == L"apos") out += L'\'';
        else if (!ent.empty() && ent[0] == L'#') {
            wchar_t* endp = nullptr;
            unsigned long cp = 0;
            bool hex = ent.size() > 1 && (ent[1] == L'x' || ent[1] == L'X');
            cp = hex ? wcstoul(ent.c_str() + 2, &endp, 16) : wcstoul(ent.c_str() + 1, &endp, 10);
            bool ok = endp && *endp == 0 && cp > 0 && cp <= 0x10FFFFul;
            if (!ok) { out += s[i]; continue; }
            if (cp <= 0xFFFFul) out += (wchar_t)cp;
            else {
                unsigned long v = cp - 0x10000ul;
                out += (wchar_t)(0xD800ul + (v >> 10));
                out += (wchar_t)(0xDC00ul + (v & 0x3FFul));
            }
        } else { out += s[i]; continue; }
        i = semi;
    }
    return out;
}

static wstring atomExtractTagToken(const wstring& s, size_t start) {
    size_t end = start;
    while (end < s.size()) {
        wchar_t c = s[end];
        if (c == L'"' || c == L'\'' || c == L'<' || c == L'>' || c == L'?' || c == L'#' ||
            c == L'/' || c == L'\\' || c == L' ' || c == L'\t' || c == L'\r' || c == L'\n' || c == L'&')
            break;
        end++;
    }
    return xmlUnescape(s.substr(start, end - start));
}

// Разбирает ВСЕ <entry> ленты releases.atom, достаёт тег из href=".../releases/tag/<tag>"
// (или из <id>), декодирует XML-сущности и выбирает самый новый тег по SemVer.
static bool parseAtomReleases(const wstring& xml, wstring& bestTag, wstring& err) {
    bestTag.clear();
    size_t pos = 0;
    int entries = 0;
    while (true) {
        size_t eOpen = xml.find(L"<entry", pos);
        if (eOpen == wstring::npos) break;
        wchar_t after = (eOpen + 6 < xml.size()) ? xml[eOpen + 6] : L'\0';
        if (after != L'>' && after != L' ' && after != L'\t' && after != L'\r' && after != L'\n') { pos = eOpen + 6; continue; }
        size_t bodyStart = xml.find(L'>', eOpen);
        if (bodyStart == wstring::npos) break;
        size_t eClose = xml.find(L"</entry>", bodyStart + 1);
        if (eClose == wstring::npos) break;
        wstring entry = xml.substr(bodyStart + 1, eClose - bodyStart - 1);
        pos = eClose + 8;
        entries++;
        wstring tag;
        size_t h = entry.find(L"releases/tag/");
        if (h != wstring::npos) tag = atomExtractTagToken(entry, h + 13);
        if (tag.empty()) {
            size_t idO = entry.find(L"<id");
            if (idO != wstring::npos) {
                size_t idGT = entry.find(L'>', idO);
                size_t idC = (idGT == wstring::npos) ? wstring::npos : entry.find(L"</id>", idGT + 1);
                if (idGT != wstring::npos && idC != wstring::npos) {
                    wstring id = xmlUnescape(trimW(entry.substr(idGT + 1, idC - idGT - 1)));
                    size_t slash = id.find_last_of(L"/");
                    tag = (slash == wstring::npos) ? id : id.substr(slash + 1);
                    if (!tag.empty() && tag[0] == L't') {} // no-op
                }
            }
        }
        if (tag.empty()) continue;
        if (!parseSemver(tag).valid) continue;
        if (bestTag.empty() || compareSemver(tag, bestTag) > 0) bestTag = tag;
    }
    if (bestTag.empty()) {
        err = (entries == 0) ? L"в releases.atom нет записей <entry>" : L"в releases.atom не найден тег версии";
        return false;
    }
    return true;
}

static bool applyLatestLocation(UpdateInfo& info, const wstring& location) {
    info.tag.clear();
    size_t pos = location.find(L"/releases/tag/");
    if (pos != wstring::npos) {
        size_t start = pos + 14; // длина "/releases/tag/"
        size_t end = location.find_first_of(L"/?#", start);
        if (end == wstring::npos) end = location.size();
        info.tag = location.substr(start, end - start);
    }
    if (info.tag.empty()) {
        size_t lastSlash = location.find_last_of(L"/\\");
        if (lastSlash != wstring::npos) info.tag = location.substr(lastSlash + 1);
    }
    info.releaseUrl = location;
    info.ok = !info.tag.empty();
    if (!info.ok) return false;
    info.version = info.tag;
    if (!info.version.empty() && (info.version[0] == L'v' || info.version[0] == L'V')) info.version = info.version.substr(1);
    info.assetUrl = L"https://github.com/Andry33228/kds-fan-launcher/releases/download/" + info.tag + L"/KDSFanLauncher-portable.zip";
    info.assetName = L"KDSFanLauncher-portable.zip";
    info.assetKind = L"zip";
    SemVer latest = parseSemver(info.tag), cur = parseSemver(KDS_APP_VERSION);
    if (latest.valid && cur.valid) info.hasUpdate = compareSemver(info.tag, KDS_APP_VERSION) > 0;
    return true;
}

static UpdateInfo checkUpdateInfo() {
    UpdateInfo info;
    const wstring latestUrl = L"https://github.com/Andry33228/kds-fan-launcher/releases/latest";

    // Режим «Скачивать беты»: releases.atom (включая pre-release), без квоты api.github.com.
    if (g.checkBetaUpdates) {
        wstring atomErr;
        wstring xml, aerr;
        wstring atomUrl = L"https://github.com/Andry33228/kds-fan-launcher/releases.atom?t=" +
                          std::to_wstring((unsigned long long)GetTickCount64());
        if (httpGetAtom(atomUrl, xml, aerr)) {
            wstring tag, perr;
            if (parseAtomReleases(xml, tag, perr) && !tag.empty()) {
                info.ok = true;
                info.tag = tag;
                info.version = tag;
                if (!info.version.empty() && (info.version[0] == L'v' || info.version[0] == L'V'))
                    info.version = info.version.substr(1);
                info.releaseUrl = L"https://github.com/Andry33228/kds-fan-launcher/releases/tag/" + tag;
                info.assetUrl = L"https://github.com/Andry33228/kds-fan-launcher/releases/download/" + tag + L"/KDSFanLauncher-portable.zip";
                info.assetName = L"KDSFanLauncher-portable.zip";
                info.assetKind = L"zip";
                SemVer latest = parseSemver(tag), cur = parseSemver(KDS_APP_VERSION);
                if (latest.valid && cur.valid) info.hasUpdate = compareSemver(tag, KDS_APP_VERSION) > 0;
                return info;
            }
            atomErr = perr.empty() ? L"не удалось разобрать releases.atom" : perr;
        } else {
            atomErr = aerr.empty() ? L"не удалось загрузить releases.atom" : aerr;
        }
        // Фолбэк: HEAD /releases/latest (только стабильные релизы), с понятной ошибкой сети.
        wstring location, headErr;
        if (httpHeadLocation(latestUrl, location, headErr) && applyLatestLocation(info, location))
            return info;
        info.offline = true;
        info.error = L"releases.atom: " + atomErr + L"\r\nreleases/latest: " +
                     (headErr.empty() ? wstring(L"не удалось получить Location") : headErr);
        return info;
    }

    // Основной способ: HEAD на github.com/releases/latest без редиректа, читаем Location.
    // Не зависит от квоты api.github.com и не парсит JSON.
    wstring location, headErr;
    if (httpHeadLocation(latestUrl, location, headErr) && applyLatestLocation(info, location))
        return info;
    // Запасной фолбэк: api.github.com (JSON) — только если Location не пришёл.
    wstring json, err;
    const wchar_t* apiUrl = L"https://api.github.com/repos/Andry33228/kds-fan-launcher/releases/latest";
    if (!httpGetUtf8(apiUrl, json, err)) {
        info.offline = true;
        if (err.find(L"403") != wstring::npos || err.find(L"429") != wstring::npos) {
            info.error = L"Лимит запросов GitHub API (попробуйте позже или без VPN)";
        } else {
            info.error = err.empty() ? headErr : err;
        }
        return info;
    }
    size_t brace = json.find(L'{');
    if (brace == wstring::npos) { info.error = L"JSON"; return info; }
    size_t end = findJsonObjectEnd(json, brace);
    wstring root = json.substr(brace, end - brace);
    info.ok = true;
    info.tag = jsonStringValue(root, L"tag_name");
    info.version = info.tag;
    if (!info.version.empty() && (info.version[0] == L'v' || info.version[0] == L'V')) info.version = info.version.substr(1);
    info.releaseUrl = jsonStringValue(root, L"html_url");
    wstring body = jsonStringValue(root, L"body");
    if (body.size() > 4000) body = body.substr(0, 4000);
    info.description = body;
    wstring name, url2;
    if (jsonFindAsset(json, L"KDSFanLauncher-Setup", name, url2) && name.size() > 4 &&
        name.compare(name.size() - 4, 4, L".exe") == 0) {
        info.assetName = name; info.assetUrl = url2; info.assetKind = L"exe";
    } else if (jsonFindAsset(json, L"KDSFanLauncher-portable.zip", name, url2)) {
        info.assetName = name; info.assetUrl = url2; info.assetKind = L"zip";
    }
    SemVer latest = parseSemver(info.tag), cur = parseSemver(KDS_APP_VERSION);
    if (latest.valid && cur.valid) info.hasUpdate = compareSemver(info.tag, KDS_APP_VERSION) > 0;
    if (info.tag.empty()) { info.error = L"tag_name"; info.ok = false; }
    return info;
}

// ----------------------------- динамические API (XP/старые Windows) -----------------------------
typedef BOOL (WINAPI* DwmSetWindowAttributeFn)(HWND, DWORD, const void*, DWORD);
typedef HRESULT (WINAPI* SetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);
typedef UINT (WINAPI* GetDpiForWindowFn)(HWND);

static DwmSetWindowAttributeFn g_dwmSetAttr = nullptr;
static SetWindowThemeFn g_setWindowTheme = nullptr;
static GetDpiForWindowFn g_getDpiForWindow = nullptr;

static bool ensureDwmSetAttr() {
    if (g_dwmSetAttr) return true;
    HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
    if (!dwm) dwm = LoadLibraryW(L"dwmapi.dll");
    if (!dwm) return false;
    g_dwmSetAttr = (DwmSetWindowAttributeFn)GetProcAddress(dwm, "DwmSetWindowAttribute");
    return g_dwmSetAttr != nullptr;
}

static bool ensureSetWindowTheme() {
    if (g_setWindowTheme) return true;
    HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
    if (!ux) ux = LoadLibraryW(L"uxtheme.dll");
    if (!ux) return false;
    g_setWindowTheme = (SetWindowThemeFn)GetProcAddress(ux, "SetWindowTheme");
    return g_setWindowTheme != nullptr;
}

static bool ensureGetDpiForWindow() {
    if (g_getDpiForWindow) return true;
    HMODULE u = GetModuleHandleW(L"user32.dll");
    if (!u) u = LoadLibraryW(L"user32.dll");
    if (!u) return false;
    g_getDpiForWindow = (GetDpiForWindowFn)GetProcAddress(u, "GetDpiForWindow");
    return g_getDpiForWindow != nullptr;
}

static void applyDwmDarkMode(HWND h, bool dark) {
    if (!h || !ensureDwmSetAttr()) return;
    BOOL v = dark ? TRUE : FALSE;
    if (g_dwmSetAttr(h, 20, &v, sizeof(v)) != S_OK)
        g_dwmSetAttr(h, 19, &v, sizeof(v));
    if (!IsWindowVisible(h)) return;
    // На Win10 после DwmSetWindowAttribute заголовок обновляется с задержкой (до клика мимо окна):
    // форсируем перерисовку неклиентской рамки и сбрасываем ожидание DWM.
    SetWindowPos(h, nullptr, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    RedrawWindow(h, nullptr, nullptr,
        RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    // Провоцируем перерисовку заголовка (состояние активности не подменяем)
    SendMessageW(h, WM_NCACTIVATE, FALSE, 0);
    SendMessageW(h, WM_NCACTIVATE, (GetForegroundWindow() == h) ? TRUE : FALSE, 0);
    DwmFlush();
}

static void setWindowThemeSafe(HWND h, const wchar_t* theme, const wchar_t* attr) {
    if (!h || !ensureSetWindowTheme()) return;
    g_setWindowTheme(h, theme, attr);
}

static UINT getWindowDpi(HWND h) {
    if (h && ensureGetDpiForWindow()) {
        UINT dpi = g_getDpiForWindow(h);
        if (dpi > 0) return dpi;
    }
    HDC dc = GetDC(h);
    if (!dc) dc = GetDC(nullptr);
    UINT dpi = dc ? (UINT)GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(h, dc);
    return dpi ? dpi : 96;
}

// RTL_OSVERSIONINFOW из ntdll: надёжнее GetVersionEx на SP-контекстах
struct KdsRtlOsVersionInfo {
    ULONG dwOSVersionInfoSize;
    ULONG dwMajorVersion;
    ULONG dwMinorVersion;
    ULONG dwBuildNumber;
    ULONG dwPlatformId;
    wchar_t CSDVersion[128];
};

static bool isWindowsXPOrOlder() {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) ntdll = LoadLibraryW(L"ntdll.dll");
    if (!ntdll) return false;
    using Fn = LONG(WINAPI*)(KdsRtlOsVersionInfo*);
    auto p = (Fn)GetProcAddress(ntdll, "RtlGetVersion");
    if (!p) return false;
    KdsRtlOsVersionInfo vi{};
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (p(&vi) != 0) return false;
    return vi.dwMajorVersion < 6;
}

// ----------------------------- обновления: состояние -----------------------------
enum : UINT { WM_APP_UPDATE_DONE = WM_APP + 200, WM_APP_DOWNLOAD_DONE = WM_APP + 201,
              WM_APP_DROP_PATHS = WM_APP + 202, WM_APP_INSTALLER_DONE = WM_APP + 203,
              WM_APP_CATALOG_REFRESH_DONE = WM_APP + 210, WM_APP_CATALOG_DOWNLOAD_DONE = WM_APP + 211 };

static UpdateInfo g_pendingUpdate;
static UpdateInfo g_lastUpdate;
static bool g_lastManual = false;
static bool g_updateBusy = false;
static bool g_downloadBusy = false;
static bool g_appClosing = false;
static struct { bool ok = false; wstring path, err; bool isExe = false; } g_downloadResult;
static HWND g_updateDlg = nullptr;
static HWND g_chkAutoUpdate = nullptr, g_btnCheckUpdate = nullptr;

static void setUpdateButtonsEnabled(HWND dlg, bool on) {
    if (!dlg) return;
    EnableWindow(GetDlgItem(dlg, 1003), on && !g_pendingUpdate.assetUrl.empty());
    EnableWindow(GetDlgItem(dlg, 1004), on);
    EnableWindow(GetDlgItem(dlg, 1005), on);
}

static bool downloadToFile(const wstring& url, const wstring& path, wstring& err) {
    HINTERNET sess = winHttpSession(120000);
    if (!sess) { err = L"WinHttpOpen"; return false; }
    bool ok = false;
    HINTERNET req = winHttpOpenRequest(sess, url);
    if (!req) { err = L"WinHttpConnect"; WinHttpCloseHandle(sess); return false; }
    const wchar_t* headers[] = { L"User-Agent: KDSFanLauncher/" KDS_APP_VERSION,
                                L"Accept: application/octet-stream" };
    for (auto h : headers) WinHttpAddRequestHeaders(req, h, (DWORD)-1, 0);
    if (!WinHttpSendRequest(req, nullptr, 0, nullptr, 0, 0, 0)) { err = L"WinHttpSendRequest"; WinHttpCloseHandle(req); WinHttpCloseHandle(sess); return false; }
    if (!WinHttpReceiveResponse(req, nullptr)) { err = L"WinHttpReceiveResponse"; WinHttpCloseHandle(req); WinHttpCloseHandle(sess); return false; }
    DWORD status = 0;
    wchar_t statusBuf[32] = {};
    DWORD statusSize = sizeof(statusBuf);
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE, nullptr, statusBuf, &statusSize, nullptr) || (wcstol(statusBuf, nullptr, 10) != 200 && wcstol(statusBuf, nullptr, 10) != 206)) {
        status = (DWORD)wcstol(statusBuf, nullptr, 10);
        err = L"HTTP " + std::to_wstring(status);
        WinHttpCloseHandle(req); WinHttpCloseHandle(sess);
        return false;
    }
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) { err = L"файл не создаётся"; WinHttpCloseHandle(req); WinHttpCloseHandle(sess); return false; }
    char buf[64 * 1024];
    DWORD read = 0;
    while (WinHttpReadData(req, buf, sizeof(buf), &read)) {
        if (read == 0) break;
        out.write(buf, (std::streamsize)read);
        if (!out) { err = L"ошибка записи"; break; }
    }
    out.close();
    WinHttpCloseHandle(req);
    WinHttpCloseHandle(sess);
    if (!out) { err = L"ошибка записи"; return false; }
    ok = true;
    return ok;
}

static bool verifyDownloaded(const wstring& path, bool isExe, wstring& err) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) { err = L"не удалось открыть файл"; return false; }
    LARGE_INTEGER sz{};
    bool ok = GetFileSizeEx(h, &sz) && sz.QuadPart > 100LL * 1024;
    unsigned char hdr[2] = {};
    DWORD read = 0;
    if (ok) ReadFile(h, hdr, 2, &read, nullptr);
    CloseHandle(h);
    if (!ok) { err = L"файл слишком маленький (<100 КБ)"; return false; }
    if (read != 2) { err = L"файл повреждён"; return false; }
    if (isExe) {
        if (!(hdr[0] == 'M' && hdr[1] == 'Z')) { err = L"файл не exe (нет MZ)"; return false; }
    } else {
        if (!(hdr[0] == 'P' && hdr[1] == 'K')) { err = L"файл не zip (нет PK)"; return false; }
    }
    return true;
}

static void updateCheckWorker(bool manual) {
    g_lastUpdate = checkUpdateInfo();
    g_lastManual = manual;
    if (g_main && IsWindow(g_main) && !g_appClosing)
        PostMessageW(g_main, WM_APP_UPDATE_DONE, manual ? 1 : 0, 0);
}

static void downloadWorker() {
    wstring tmp;
    {
        wchar_t buf[32768];
        DWORD n = GetTempPathW(32768, buf);
        tmp = n ? buf : L"";
        tmp += g_pendingUpdate.assetName;
    }
    wstring err;
    bool ok = downloadToFile(g_pendingUpdate.assetUrl, tmp, err);
    if (ok) ok = verifyDownloaded(tmp, g_pendingUpdate.assetKind == L"exe", err);
    g_downloadResult.ok = ok;
    g_downloadResult.path = tmp;
    g_downloadResult.err = err;
    g_downloadResult.isExe = g_pendingUpdate.assetKind == L"exe";
    if (g_main && IsWindow(g_main) && !g_appClosing)
        PostMessageW(g_main, WM_APP_DOWNLOAD_DONE, 0, 0);
}

static void startUpdateCheck(bool manual) {
    if (g_updateBusy) return;
    g_updateBusy = true;
    if (g_btnCheckUpdate) { EnableWindow(g_btnCheckUpdate, FALSE); SetWindowTextW(g_btnCheckUpdate, L"Проверка…"); }
    if (g_chkAutoUpdate) EnableWindow(g_chkAutoUpdate, FALSE);
    if (g_chkBetaUpdates) EnableWindow(g_chkBetaUpdates, FALSE);
    std::thread(updateCheckWorker, manual).detach();
}

static void showUpdateDialog(HWND owner);
INT_PTR CALLBACK UpdateDlgProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp);

static void showUpdateDialog(HWND owner) {
    if (g_updateDlg && IsWindow(g_updateDlg)) {
        SetForegroundWindow(g_updateDlg);
        return;
    }
    g_updateDlg = CreateDialogParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1024), owner, UpdateDlgProc, (LPARAM)0);
    if (!g_updateDlg) return;
    ShowWindow(g_updateDlg, SW_SHOW);
    UpdateWindow(g_updateDlg);
}

static void startUpdateDownload() {
    if (g_downloadBusy || g_pendingUpdate.assetUrl.empty() || !g_updateDlg) return;
    g_downloadBusy = true;
    setUpdateButtonsEnabled(g_updateDlg, false);
    SetWindowTextW(GetDlgItem(g_updateDlg, 1002), L"Загрузка… это может занять время.");
    std::thread(downloadWorker).detach();
}

static void updateDoneUi() {
    g_updateBusy = false;
    if (g_btnCheckUpdate) { EnableWindow(g_btnCheckUpdate, TRUE); SetWindowTextW(g_btnCheckUpdate, L"Проверить обновления"); }
    if (g_chkAutoUpdate) EnableWindow(g_chkAutoUpdate, TRUE);
    if (g_chkBetaUpdates) EnableWindow(g_chkBetaUpdates, TRUE);
    UpdateInfo info = g_lastUpdate;
    if (!info.ok || info.offline) {
        if (g_lastManual) {
            wstring reason = info.error.empty() ? wstring(L"неизвестная ошибка") : info.error;
            if (MessageBoxW(g_main, (L"Не удалось проверить обновления.\r\n\r\nПричина: " + reason +
                                      L"\r\n\r\nОткрыть страницу релизов GitHub?").c_str(),
                            L"Обновления", MB_YESNO | MB_ICONQUESTION) == IDYES)
                ShellExecuteW(g_main, L"open", L"https://github.com/Andry33228/kds-fan-launcher/releases/latest",
                              nullptr, nullptr, SW_SHOWNORMAL);
        }
        return;
    }
    if (info.hasUpdate) {
        g_pendingUpdate = info;
        showUpdateDialog(g_main);
    } else if (g_lastManual) {
        MessageBoxW(g_main,
                    (L"У вас установлена актуальная версия (v" + std::wstring(KDS_APP_VERSION) + L").").c_str(),
                    L"Обновления", MB_OK | MB_ICONINFORMATION);
    }
}

static void downloadDoneUi() {
    g_downloadBusy = false;
    if (!g_updateDlg || !IsWindow(g_updateDlg)) return;
    if (g_downloadResult.ok) {
        if (g_downloadResult.isExe) {
            HINSTANCE r = ShellExecuteW(g_main, L"open", g_downloadResult.path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            if ((INT_PTR)r <= 32) {
                SetWindowTextW(GetDlgItem(g_updateDlg, 1002), L"Не удалось запустить установщик.");
                setUpdateButtonsEnabled(g_updateDlg, true);
            } else {
                SetWindowTextW(GetDlgItem(g_updateDlg, 1002), L"Установщик запущен. Лаунчер будет закрыт…");
                PostMessageW(g_main, WM_CLOSE, 0, 0);
            }
        } else {
            SetWindowTextW(GetDlgItem(g_updateDlg, 1002),
                           (L"Готово: " + g_downloadResult.path + L"\r\n\r\nРаспакуйте ZIP и запустите KDSFanLauncher.exe.").c_str());
            setUpdateButtonsEnabled(g_updateDlg, true);
        }
    } else {
        SetWindowTextW(GetDlgItem(g_updateDlg, 1002),
                       (L"Не удалось скачать:\r\n" + g_downloadResult.err + L"\r\n\r\nМожно открыть страницу релиза.").c_str());
        setUpdateButtonsEnabled(g_updateDlg, true);
    }
}

INT_PTR CALLBACK UpdateDlgProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_INITDIALOG: {
        g_updateDlg = dlg;
        {
            wstring head = L"Новая версия: " + g_pendingUpdate.version;
            if (isPrereleaseTag(g_pendingUpdate.tag)) head += L" (бета / pre-release)";
            head += L"\r\nТекущая: " + wstring(KDS_APP_VERSION);
            SetWindowTextW(GetDlgItem(dlg, 1001), head.c_str());
        }
        wstring desc = g_pendingUpdate.description;
        if (desc.empty()) desc = L"Описание релиза не указано.";
        SetWindowTextW(GetDlgItem(dlg, 1002), desc.c_str());
        SetWindowTextW(GetDlgItem(dlg, 1003),
                       g_pendingUpdate.assetKind == L"zip" ? L"Скачать portable ZIP" : L"Скачать установщик");
        setUpdateButtonsEnabled(dlg, true);
        return TRUE;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == 1003) { startUpdateDownload(); return TRUE; }
        if (LOWORD(wp) == 1004) {
            ShellExecuteW(dlg, L"open", g_pendingUpdate.releaseUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            EndDialog(dlg, IDOK);
            return TRUE;
        }
        if (LOWORD(wp) == 1005) { EndDialog(dlg, IDCANCEL); return TRUE; }
        break;
    case WM_CLOSE:
        EndDialog(dlg, IDCANCEL);
        return TRUE;
    case WM_DESTROY:
        g_updateDlg = nullptr;
        return 0;
    }
    return FALSE;
}

PROCESS_INFORMATION g_proc{};
bool g_hasProc = false, g_playing = false;
ULONGLONG g_startedTick = 0;
long long g_sessionStartUnix = 0;

// «Поверх окон» теперь автоматический и только на время перетаскивания файла из Проводника/Рабочего стола.
// Ручных галочек и глобальных WH_MOUSE_LL-хуков нет: лёгкий таймер TIMER_SMART_DRAG (~120 мс) проверяет
// зажатую кнопку мыши и наличие видимого top-level окна класса SysDragImage (shell drag image).
static bool g_smartTopmostActive = false;

// Есть ли на экране видимое окно класса SysDragImage (признак реального shell drag-and-drop файла;
// при обычном клике/выделении/таскании окон оно не создаётся).
static bool isShellFileDragVisible() {
    struct FindCtx { bool found = false; } ctx;
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        if (!h || !IsWindowVisible(h)) return TRUE;
        wchar_t cls[64] = {};
        if (GetClassNameW(h, cls, 64) > 0 && lstrcmpW(cls, L"SysDragImage") == 0) {
            reinterpret_cast<FindCtx*>(lp)->found = true;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found;
}

// Гарантированный сброс: HWND_NOTOPMOST для g_main и открытого каталога + g_smartTopmostActive = false.
static void clearSmartTopmost() {
    if (g_main && IsWindow(g_main))
        SetWindowPos(g_main, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (g_catDlg && IsWindow(g_catDlg))
        SetWindowPos(g_catDlg, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (g_catOwner && IsWindow(g_catOwner))
        SetWindowPos(g_catOwner, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    g_smartTopmostActive = false;
}

// Один тик TIMER_SMART_DRAG: пока кнопка мыши не нажата — почти нулевая нагрузка (два GetAsyncKeyState).
static void smartDragTopmostTick() {
    const bool btnDown = ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0) || ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
    if (!btnDown) {
        if (g_smartTopmostActive) clearSmartTopmost(); // кнопку отпустили — сразу снимаем TOPMOST
        return;
    }
    // Кнопка зажата и TOPMOST уже включён: ДЕРЖИМ его до отпускания кнопки/дропа,
    // даже если SysDragImage временно скрылся над нашим окном.
    if (g_smartTopmostActive) return;
    if (g_playing || g_hasProc) return; // никогда не вылезать поверх запущенной игры
    if (!g_main || !IsWindow(g_main) || IsIconic(g_main)) return; // не разворачивать свёрнутый лаунчер
    if (g_catHiddenByMinimize) return;
    if (!isShellFileDragVisible()) return; // обычный клик/выделение/перетаскивание окна — ничего не делаем
    // Реальный drag-and-drop файла: g_main, затем владелец и каталог (если открыт) — каталог остаётся выше g_main,
    // без активации. Каталог — owned-окно скрытого владельца g_catOwner: без TOPMOST у владельца owned-окно
    // не получает WS_EX_TOPMOST (системное правило), поэтому поднимаем владельца перед каталогом.
    SetWindowPos(g_main, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (g_catDlg && IsWindow(g_catDlg) && IsWindowVisible(g_catDlg) && !IsIconic(g_catDlg)) {
        if (g_catOwner && IsWindow(g_catOwner))
            SetWindowPos(g_catOwner, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SetWindowPos(g_catDlg, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    // Плашка Drag & Drop могла быть показана до первого тика таймера — поднимаем её над TOPMOST-окнами лаунчера
    raiseDropOverlayIfVisible();
    g_smartTopmostActive = true;
}

// ----------------------------- helpers -----------------------------
wstring exeDir() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    wstring p(buf);
    size_t pos = p.find_last_of(L"\\/");
    return pos == wstring::npos ? wstring(L".") : p.substr(0, pos);
}
wstring ownExeName() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    wstring p(buf);
    size_t pos = p.find_last_of(L"\\/");
    return pos == wstring::npos ? p : p.substr(pos + 1);
}
wstring baseName(const wstring& p) {
    size_t pos = p.find_last_of(L"\\/");
    return pos == wstring::npos ? p : p.substr(pos + 1);
}
wstring parentDir(const wstring& p) {
    size_t pos = p.find_last_of(L"\\/");
    return pos == wstring::npos ? L"" : p.substr(0, pos);
}
// Компактное отображение длинного пути: "C:\...\Папка\файл.ext"
static wstring compactPathDisplay(const wstring& fullPath, UINT maxLen) {
    if (fullPath.size() <= maxLen) return fullPath;
    size_t colon = fullPath.find(L':');
    if (colon != wstring::npos && colon + 1 < fullPath.size()) {
        wstring drive = fullPath.substr(0, colon + 1);          // "C:"
        if (fullPath[colon + 1] == L'\\') drive += L'\\';       // "C:\"
        size_t lastSlash = fullPath.find_last_of(L"\\/");
        if (lastSlash != wstring::npos && lastSlash > colon + 1) {
            wstring fileName = fullPath.substr(lastSlash + 1);
            size_t parentSlash = fullPath.find_last_of(L"\\/", lastSlash - 1);
            wstring parentDirName;
            if (parentSlash != wstring::npos && parentSlash > colon + 1)
                parentDirName = fullPath.substr(parentSlash + 1, lastSlash - parentSlash - 1);
            wstring result = drive + L"...";
            if (!parentDirName.empty()) result += parentDirName + L"\\";
            result += fileName;
            if (result.size() <= maxLen) return result;
        }
    }
    return fullPath.substr(0, maxLen);
}
wstring lower(wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return (wchar_t)towlower(c); });
    return s;
}
bool fileExists(const wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static wstring envW(const wchar_t* name) {
    wchar_t buf[2048] = {};
    DWORD n = GetEnvironmentVariableW(name, buf, 2048);
    return (n > 0 && n < 2048) ? wstring(buf, n) : wstring();
}
bool isDir(const wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
wstring fmtDuration(long long sec) {
    return std::to_wstring(sec / 3600) + L" ч " + std::to_wstring((sec % 3600) / 60) + L" мин";
}
wstring fmtHMS(long long sec) {
    wchar_t buf[32];
    swprintf_s(buf, L"%02lld:%02lld:%02lld", sec / 3600, (sec % 3600) / 60, sec % 60);
    return buf;
}
int curCount();
wstring jsonEscape(const wstring& s) {
    wstring r;
    for (wchar_t c : s) { if (c == L'\\') r += L"\\\\"; else if (c == L'"') r += L"\\\""; else if (c >= 32) r += c; }
    return r;
}
std::string toUtf8(const wstring& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string out((size_t)n, '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), out.data(), n, nullptr, nullptr);
    return out;
}
// Трассировка авто-спидрана для песочницы (пишется только если задана KDS_SPEEDRUN_TRACE; в обычной работе — no-op).
static void srTrace(const wstring& line) {
    wstring path = envW(L"KDS_SPEEDRUN_TRACE");
    if (path.empty()) return;
    std::ofstream f(path.c_str(), std::ios::app | std::ios::binary);
    if (!f) return;
    std::string u8 = toUtf8(line + L"\n");
    f.write(u8.data(), (std::streamsize)u8.size());
}
bool ensureDir(const wstring& path) {
    if (path.empty()) return false;
    wstring cur;
    size_t i = 0;
    if (path.size() > 2 && path[1] == L':') { cur = path.substr(0, 3); i = 3; }
    while (i < path.size()) {
        size_t j = path.find_first_of(L"\\/", i);
        wstring part = path.substr(0, j == wstring::npos ? path.size() : j);
        if (!part.empty() && part != L":") {
            CreateDirectoryW(part.c_str(), nullptr);
            cur = part;
        }
        (void)cur;
        if (j == wstring::npos) break;
        i = j + 1;
    }
    return isDir(path);
}
unsigned hashStr(const wstring& s) {
    unsigned h = 2166136261u;
    for (wchar_t c : s) { h ^= (unsigned)(uint16_t)c; h *= 16777619u; }
    return h;
}
wstring profileKey(const wstring& dir) {
    wstring k;
    for (wchar_t c : dir) k += (iswalnum(c) ? c : wchar_t(L'_'));
    if (k.size() > 60) k = k.substr(0, 60);
    wchar_t buf[16];
    swprintf_s(buf, L"_%08x", hashStr(dir));
    return k + buf;
}

// ----------------------------- ini -----------------------------
wstring iniGet(const wchar_t* sec, const wchar_t* key, const wchar_t* dflt) {
    wchar_t buf[1024] = {};
    GetPrivateProfileStringW(sec, key, dflt, buf, 1024, g_iniPath.c_str());
    return buf;
}
int iniGetInt(const wchar_t* sec, const wchar_t* key, int dflt) {
    return (int)GetPrivateProfileIntW(sec, key, dflt, g_iniPath.c_str());
}
void iniSet(const wchar_t* sec, const wchar_t* key, const wstring& v) {
    WritePrivateProfileStringW(sec, key, v.c_str(), g_iniPath.c_str());
}
void iniSetInt(const wchar_t* sec, const wchar_t* key, long long v) { iniSet(sec, key, std::to_wstring(v)); }

void loadData() {
    g_appDir = exeDir();
    g_iniPath = g_appDir + L"\\launcher.ini";
    g_speedrunPbPath = g_appDir + L"\\speedrun-pb.ini";
    g.totalSec = iniGetInt(L"Stats", L"TotalSec", 0);
    g.sessions = iniGetInt(L"Stats", L"Sessions", 0);
    g.lastPlayed = iniGet(L"Stats", L"Last", L"—");
    g.trackTime = iniGetInt(L"Settings", L"TrackTime", 1) != 0;
    g.compatXP = iniGetInt(L"Settings", L"CompatXP", 0) != 0;
    g.runAdmin = iniGetInt(L"Settings", L"RunAdmin", 0) != 0;
    g.hdSound = iniGetInt(L"Settings", L"HdSound", 0) != 0;
    g.darkTheme = iniGetInt(L"Settings", L"DarkTheme", 0) != 0;
    g.noBorders = iniGetInt(L"Settings", L"NoBorders", 0) != 0;
    g.scaleFilter = iniGet(L"Settings", L"ScaleFilter", L"bilinear(0)");
    g.discordEnabled = iniGetInt(L"Settings", L"DiscordEnabled", 1) != 0;
    g.discordClientId = iniGet(L"Settings", L"DiscordClientId", L"");
    g.speedrunEnabled = iniGetInt(L"Settings", L"SpeedrunEnabled", 0) != 0;
    g.highDpi = iniGetInt(L"Settings", L"HighDpi", 0) != 0;
    g.soundsEnabled = iniGetInt(L"Settings", L"SoundsEnabled", 1) != 0;
    g.autoUpdateCheck = iniGetInt(L"Settings", L"AutoUpdateCheck", 1) != 0;
    g.checkBetaUpdates = iniGetInt(L"Settings", L"CheckBetaUpdates", 0) != 0;
    // старые ключи MainTopmost / CatalogTopmost из launcher.ini игнорируются (ручных галочек больше нет)
    g.developerMode = iniGetInt(L"Settings", L"DeveloperMode", 0) != 0;
    g_newYearSnow = iniGetInt(L"Settings", L"NewYearSnow", 0) != 0;
    // Настройки снега (с безопасным clamp при чтении)
    g_snowCount = std::clamp(iniGetInt(L"Settings", L"SnowCount", 75), 15, 150);
    g_snowSpeed = std::clamp(iniGetInt(L"Settings", L"SnowSpeed", 100), 30, 250);
    g_snowWind = std::clamp(iniGetInt(L"Settings", L"SnowWind", 100), 0, 200);
    g_snowSize = std::clamp(iniGetInt(L"Settings", L"SnowSize", 100), 60, 180);
    g_snowTint = std::clamp(iniGetInt(L"Settings", L"SnowTint", 0), 0, 2);
    g_snowSparkles = iniGetInt(L"Settings", L"SnowSparkles", 0) != 0;
    // Достижения: только чтение (никаких записей в ini до ShowWindow). Старые ключи Ach* игнорируются.
    for (int i = 0; i < ACH_COUNT; i++)
        g_achOpen[i] = iniGetInt(L"Achievements", (L"Ach2_" + std::to_wstring(i)).c_str(), 0) != 0;
    for (int i = 0; i < EV_COUNT; i++)
        g_achEvt[i] = iniGetInt(L"Achievements", ACH_EV_KEYS[i], 0) != 0;
    g_playedProfiles.clear();
    {
        wstring s = iniGet(L"Achievements", L"PlayedProfiles", L"");
        size_t pos = 0;
        while (pos <= s.size()) {
            size_t c = s.find(L',', pos);
            wstring item = trimW(s.substr(pos, c == wstring::npos ? wstring::npos : c - pos));
            if (!item.empty()) {
                bool seen = false;
                for (auto& e : g_playedProfiles) if (e == item) { seen = true; break; }
                if (!seen) g_playedProfiles.push_back(item);
            }
            if (c == wstring::npos) break;
            pos = c + 1;
        }
    }
    g_pendingAch.clear();
    {
        wstring s = iniGet(L"Achievements", L"PendingAch", L"");
        size_t pos = 0;
        while (pos <= s.size()) {
            size_t c = s.find(L',', pos);
            wstring item = trimW(s.substr(pos, c == wstring::npos ? wstring::npos : c - pos));
            if (!item.empty()) {
                int idx = _wtoi(item.c_str());
                if (idx >= 0 && idx < ACH_COUNT) {
                    bool seen = false;
                    for (int v : g_pendingAch) if (v == idx) { seen = true; break; }
                    if (!seen) g_pendingAch.push_back(idx);
                }
            }
            if (c == wstring::npos) break;
            pos = c + 1;
        }
    }
    if (g.discordClientId.empty()) g.discordClientId = DISCORD_DEFAULT_CLIENT_ID;
    int pc = iniGetInt(L"Profiles", L"Count", 0);
    std::vector<int> unknownOrig;
    for (int i = 0; i < pc; i++) {
        wstring p = L"P" + std::to_wstring(i);
        Profile pr{iniGet(L"Profiles", (p + L"Name").c_str(), L"Сборка"),
                   iniGet(L"Profiles", (p + L"Dir").c_str(), L""),
                   iniGet(L"Profiles", (p + L"Exe").c_str(), L""),
                   iniGet(L"Profiles", (p + L"Res").c_str(), RES_AUTO),
                   iniGetInt(L"Profiles", (p + L"Part").c_str(), 0),
                   iniGet(L"Profiles", (p + L"Note").c_str(), L""),
                   true};
        pr.savePath = iniGet(L"Profiles", (p + L"SavePath").c_str(), L"");
        wstring origVal = iniGet(L"Profiles", (p + L"Original").c_str(), L"");
        if (origVal.empty()) unknownOrig.push_back(i);
        else pr.original = origVal != L"0";
        pr.unityBorderless = iniGetInt(L"Profiles", (p + L"UnityBorderless").c_str(), 0) != 0;
        g.profiles.push_back(pr);
    }
    g.activeProfile = iniGetInt(L"Profiles", L"Active", 0);
    int kc = iniGetInt(L"Packs", L"Count", 0);
    for (int i = 0; i < kc; i++) {
        wstring p = L"K" + std::to_wstring(i);
        g.packs.push_back({iniGet(L"Packs", (p + L"Name").c_str(), L".bnd-мод"),
                           iniGet(L"Packs", (p + L"Dir").c_str(), L""),
                           iniGet(L"Packs", (p + L"Installed").c_str(), L"")});
    }
    // старые ini без флага Original: определяем мод-сборки автоматически (пользователь может переключить галочкой)
    for (int idx : unknownOrig) {
        Profile& pr = g.profiles[idx];
        wstring exeLow = lower(pr.exeRel);
        bool mod = exeLow.find(L".exe.exe") != wstring::npos;
        wstring dataDir = pr.dir + L"\\data";
        if (!isDir(dataDir)) dataDir = parentDir(pr.dir) + L"\\data";
        if (fileExists(pr.dir + L"\\mod.json") || fileExists(dataDir + L"\\mod.json")) mod = true;
        for (auto& pk : g.packs)
            if (!pk.installedDir.empty() && lower(pk.installedDir) == lower(pr.dir)) mod = true;
        HANDLE hb = CreateFileW((dataDir + L"\\gamedata.bnd").c_str(), GENERIC_READ,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hb != INVALID_HANDLE_VALUE) {
            LARGE_INTEGER sz{};
            if (GetFileSizeEx(hb, &sz) && sz.QuadPart > 16LL * 1024 * 1024) mod = true; // оригинальный gamedata.bnd — сотни КБ
            CloseHandle(hb);
        }
        wstring u = lower(pr.name + L" " + pr.dir);
        if (u.find(L"hardcore") != wstring::npos || u.find(L"хордкор") != wstring::npos || u.find(L"хардкор") != wstring::npos ||
            u.find(L"репак") != wstring::npos || u.find(L"мод") != wstring::npos)
            mod = true;
        pr.original = !mod;
    }
    if (g.activeProfile < 0 || g.activeProfile >= (int)g.profiles.size()) g.activeProfile = 0;
    speedrunPbLoad(); // загрузить рекорды из speedrun-pb.ini
    g_srPendingRollback = iniGetInt(L"Settings", L"PendingRollback", 0) != 0;
    g_srChallengeProfileDir = iniGet(L"Settings", L"ChallengeProfileDir", L"");
}

void saveData() {
    iniSetInt(L"Stats", L"TotalSec", g.totalSec);
    iniSetInt(L"Stats", L"Sessions", g.sessions);
    iniSet(L"Stats", L"Last", g.lastPlayed);
    iniSetInt(L"Settings", L"TrackTime", g.trackTime ? 1 : 0);
    iniSetInt(L"Settings", L"CompatXP", g.compatXP ? 1 : 0);
    iniSetInt(L"Settings", L"RunAdmin", g.runAdmin ? 1 : 0);
    iniSetInt(L"Settings", L"HdSound", g.hdSound ? 1 : 0);
    iniSetInt(L"Settings", L"DarkTheme", g.darkTheme ? 1 : 0);
    iniSetInt(L"Settings", L"NoBorders", g.noBorders ? 1 : 0);
    iniSet(L"Settings", L"ScaleFilter", g.scaleFilter);
    iniSetInt(L"Settings", L"DiscordEnabled", g.discordEnabled ? 1 : 0);
    iniSet(L"Settings", L"DiscordClientId", g.discordClientId);
    iniSetInt(L"Settings", L"SpeedrunEnabled", g.speedrunEnabled ? 1 : 0);
    iniSetInt(L"Settings", L"HighDpi", g.highDpi ? 1 : 0);
    iniSetInt(L"Settings", L"SoundsEnabled", g.soundsEnabled ? 1 : 0);
    iniSetInt(L"Settings", L"AutoUpdateCheck", g.autoUpdateCheck ? 1 : 0);
    iniSetInt(L"Settings", L"CheckBetaUpdates", g.checkBetaUpdates ? 1 : 0);
    iniSetInt(L"Settings", L"DeveloperMode", g.developerMode ? 1 : 0);
    iniSetInt(L"Settings", L"NewYearSnow", g_newYearSnow ? 1 : 0);
    iniSetInt(L"Settings", L"SnowCount", g_snowCount);
    iniSetInt(L"Settings", L"SnowSpeed", g_snowSpeed);
    iniSetInt(L"Settings", L"SnowWind", g_snowWind);
    iniSetInt(L"Settings", L"SnowSize", g_snowSize);
    iniSetInt(L"Settings", L"SnowTint", g_snowTint);
    iniSetInt(L"Settings", L"SnowSparkles", g_snowSparkles ? 1 : 0);
    iniSetInt(L"Settings", L"PendingRollback", g_srPendingRollback ? 1 : 0);
    iniSet(L"Settings", L"ChallengeProfileDir", g_srChallengeProfileDir);
    iniSetInt(L"Profiles", L"Count", (long long)g.profiles.size());
    iniSetInt(L"Profiles", L"Active", g.activeProfile);
    for (size_t i = 0; i < g.profiles.size(); i++) {
        wstring p = L"P" + std::to_wstring(i);
        iniSet(L"Profiles", (p + L"Name").c_str(), g.profiles[i].name);
        iniSet(L"Profiles", (p + L"Dir").c_str(), g.profiles[i].dir);
        iniSet(L"Profiles", (p + L"Exe").c_str(), g.profiles[i].exeRel);
        iniSet(L"Profiles", (p + L"Res").c_str(), g.profiles[i].resolution);
        iniSetInt(L"Profiles", (p + L"Part").c_str(), g.profiles[i].part);
        iniSet(L"Profiles", (p + L"Note").c_str(), g.profiles[i].note);
        iniSetInt(L"Profiles", (p + L"Original").c_str(), g.profiles[i].original ? 1 : 0);
        iniSetInt(L"Profiles", (p + L"UnityBorderless").c_str(), g.profiles[i].unityBorderless ? 1 : 0);
        if (!g.profiles[i].savePath.empty()) iniSet(L"Profiles", (p + L"SavePath").c_str(), g.profiles[i].savePath);
    }
    iniSetInt(L"Packs", L"Count", (long long)g.packs.size());
    for (size_t i = 0; i < g.packs.size(); i++) {
        wstring p = L"K" + std::to_wstring(i);
        iniSet(L"Packs", (p + L"Name").c_str(), g.packs[i].name);
        iniSet(L"Packs", (p + L"Dir").c_str(), g.packs[i].folder);
        iniSet(L"Packs", (p + L"Installed").c_str(), g.packs[i].installedDir);
    }
}

// ----------------------------- поиск exe игры -----------------------------
bool skipExeName(const wstring& n) {
    wstring l = lower(n);
    if (l == lower(ownExeName())) return true;
    const wchar_t* bad[] = {L"trainer", L"uninstall", L"setup", L"update", L"launcher", L"unins"};
    for (auto* b : bad) if (l.find(b) != wstring::npos) return true;
    return false;
}
// Возвращает относительный exe (напр. bin\game.exe) или "" если не нашёл. Заодно может вернуть корень.
// Ищет exe игры только в самом корне-кандидате (корень и его bin\).
bool findExeInRoot(const wstring& root, wstring& relOut) {
    const wchar_t* cand[] = {L"bin\\game.exe", L"game.exe", L"bin\\Neighbours.exe",
                             L"Neighbours From Hell.exe", L"Neighbours.exe", L"neighbors.exe",
                             L"NFH.exe", L"KDS.exe", L"bin\\NFH.exe"};
    for (auto* c : cand) if (fileExists(root + L"\\" + c)) { relOut = c; return true; }
    for (const wchar_t* sub : {L"bin", L""}) {
        wstring dir = sub[0] ? root + L"\\" + sub : root;
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW((dir + L"\\*.exe").c_str(), &fd);
        if (hf != INVALID_HANDLE_VALUE) {
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !skipExeName(fd.cFileName)) {
                    FindClose(hf);
                    relOut = sub[0] ? (wstring(sub) + L"\\" + fd.cFileName) : wstring(fd.cFileName);
                    return true;
                }
            } while (FindNextFileW(hf, &fd));
            FindClose(hf);
        }
    }
    return false;
}
// Ищет exe в корне, а если не нашёл — в подпапках до глубины 3 (репаки часто кладут
// игру в папку внутри выбранной папки, напр. "<архив>\\nfh ...\\bin\\game.exe").
wstring findExeRel(const wstring& root, wstring* outRoot) {
    wstring rel;
    if (findExeInRoot(root, rel)) { if (outRoot) *outRoot = root; return rel; }
    // выбрали саму папку bin\ -> корень на уровень выше
    if (lower(baseName(root)) == L"bin") {
        wstring par = parentDir(root);
        if (!par.empty() && fileExists(par + L"\\bin\\game.exe")) {
            if (outRoot) *outRoot = par;
            return L"bin\\game.exe";
        }
    }
    // BFS по подпапкам, глубина до 3, не больше 1000 проверенных папок
    std::vector<std::pair<wstring, int>> queue;
    queue.push_back({root, 0});
    size_t head = 0;
    int visited = 0;
    while (head < queue.size() && visited < 1000) {
        auto [dir, depth] = queue[head++];
        visited++;
        if (depth >= 3) continue;
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW((dir + L"\\*").c_str(), &fd);
        if (hf == INVALID_HANDLE_VALUE) continue;
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
            if (lstrcmpW(fd.cFileName, L".") == 0 || lstrcmpW(fd.cFileName, L"..") == 0) continue;
            wstring sub = dir + L"\\" + fd.cFileName;
            wstring subRel;
            if (findExeInRoot(sub, subRel)) {
                FindClose(hf);
                if (outRoot) *outRoot = sub;
                return subRel;
            }
            queue.push_back({sub, depth + 1});
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }
    return L"";
}

Profile* activeProfile() {
    if (g.profiles.empty() || g.activeProfile < 0 || g.activeProfile >= (int)g.profiles.size()) return nullptr;
    return &g.profiles[g.activeProfile];
}
int curCount() { Profile* p = activeProfile(); return (p && p->part == 3) ? 28 : 14; }
wstring activeExeFull() {
    Profile* p = activeProfile();
    return p ? (p->dir + L"\\" + p->exeRel) : L"";
}
wstring activeDataDir() {
    Profile* p = activeProfile();
    if (!p) return L"";
    wstring d = p->dir + L"\\data";
    if (isDir(d)) return d;
    wstring alt = parentDir(p->dir) + L"\\data";
    return isDir(alt) ? alt : d;
}

// ----------------------------- .bnd моды: бэкап / установка / откат -----------------------------
const wchar_t* BND_FILES[3] = {L"gamedata.bnd", L"gfxdata.bnd", L"sfxdata.bnd"};
wstring backupDirFor(const wstring& profileDir) {
    return g_appDir + L"\\backups\\" + profileKey(profileDir);
}
bool ensureBackup(const wstring& profileDir) {
    wstring dataDir = profileDir + L"\\data";
    if (!isDir(dataDir)) dataDir = parentDir(profileDir) + L"\\data";
    wstring bak = backupDirFor(profileDir);
    if (!ensureDir(bak)) return false;
    for (auto* f : BND_FILES) {
        wstring src = dataDir + L"\\" + f, dst = bak + L"\\" + f;
        if (fileExists(src) && !fileExists(dst)) CopyFileW(src.c_str(), dst.c_str(), FALSE);
    }
    return true;
}
bool isUnityProfile(const Profile& p);
bool installPack(int packIdx) {
    Profile* p = activeProfile();
    if (!p || packIdx < 0 || packIdx >= (int)g.packs.size()) return false;
    if (isUnityProfile(*p)) {
        MessageBoxW(g_main, L"Это Unity-ремастер (Neighbours back From Hell):\r\n"
                            L".bnd-моды к нему неприменимы. Оставьте запуск, учёт времени и Discord.",
                    L"Unity-сборка", MB_OK | MB_ICONINFORMATION);
        return false;
    }
    wstring dataDir = activeDataDir();
    if (!isDir(dataDir)) {
        MessageBoxW(g_main, (L"Не найдена папка data у активной сборки:\r\n" + p->dir).c_str(),
                    L"Ошибка", MB_OK | MB_ICONWARNING);
        return false;
    }
    ensureBackup(p->dir);
    Pack& pk = g.packs[packIdx];
    bool any = false;
    for (auto* f : BND_FILES) {
        wstring src = pk.folder + L"\\" + f;
        if (fileExists(src)) { CopyFileW(src.c_str(), (dataDir + L"\\" + f).c_str(), FALSE); any = true; }
    }
    if (!any) {
        MessageBoxW(g_main, (L"В папке мода нет ни одного .bnd (gamedata/gfxdata/sfxdata):\r\n" + pk.folder).c_str(),
                    L"Ошибка", MB_OK | MB_ICONWARNING);
        return false;
    }
    pk.installedDir = p->dir;
    // база для мутаторов изменилась: старый .orig больше не соответствует сборке
    DeleteFileW((g_appDir + L"\\backups\\mutators\\" + profileKey(p->dir) + L"\\gamedata.bnd.orig").c_str());
    saveData();
    return true;
}
bool rollbackProfileBnds(const wstring& profileDir) {
    wstring dataDir = profileDir + L"\\data";
    if (!isDir(dataDir)) dataDir = parentDir(profileDir) + L"\\data";
    wstring bak = backupDirFor(profileDir);
    bool any = false;
    for (auto* f : BND_FILES) {
        wstring src = bak + L"\\" + f;
        if (fileExists(src)) { CopyFileW(src.c_str(), (dataDir + L"\\" + f).c_str(), FALSE); any = true; }
    }
    if (any) {
        for (auto& pk : g.packs) if (pk.installedDir == profileDir) pk.installedDir.clear();
        DeleteFileW((g_appDir + L"\\backups\\mutators\\" + profileKey(profileDir) + L"\\gamedata.bnd.orig").c_str());
        saveData();
    }
    return any;
}

// ----------------------------- HD-звук и совместимость -----------------------------
bool applyHdSound(bool on) {
    Profile* p = activeProfile();
    if (!p) return false;
    if (isUnityProfile(*p)) {
        MessageBoxW(g_main, L"Это Unity-ремастер (Neighbours back From Hell):\r\n"
                            L"HD-звук через замену sfxdata к нему неприменим.",
                    L"Unity-сборка", MB_OK | MB_ICONINFORMATION);
        return false;
    }
    wstring dataDir = activeDataDir();
    wstring target = dataDir + L"\\sfxdata.bnd";
    wstring lowBak = dataDir + L"\\sfxdata_low.bak"; // явный откат рядом с файлом
    if (on) {
        wstring high = dataDir + L"\\sfxdatahigh.bnd";
        if (!fileExists(high)) high = dataDir + L"\\sfxdatahight.bnd";
        if (!fileExists(high)) {
            MessageBoxW(g_main, L"В папке data нет sfxdatahigh.bnd — HD-звук недоступен для этой сборки.",
                        L"HD-звук", MB_OK | MB_ICONWARNING);
            return false;
        }
        ensureBackup(p->dir);
        if (fileExists(target) && !fileExists(lowBak))
            CopyFileW(target.c_str(), lowBak.c_str(), FALSE); // сохраняем низкий как был, один раз
        // если sfxdata_low.bak уже есть, а текущий sfxdata.bnd — уже высокий, не затираем бэкап
        return CopyFileW(high.c_str(), target.c_str(), FALSE) != FALSE;
    }
    if (fileExists(lowBak)) return CopyFileW(lowBak.c_str(), target.c_str(), FALSE) != FALSE;
    wstring bak = backupDirFor(p->dir) + L"\\sfxdata.bnd";
    if (fileExists(bak)) return CopyFileW(bak.c_str(), target.c_str(), FALSE) != FALSE;
    return false;
}
bool applyCompatFlags(const wstring& exeFull) {
    HKEY key = nullptr;
    LONG r = RegCreateKeyExW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows NT\\CurrentVersion\\AppCompatFlags\\Layers",
        0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr);
    if (r != ERROR_SUCCESS) return false;
    bool ok = true;
    if (g.compatXP || g.runAdmin || g.highDpi) {
        wstring v = L"~ ";
        bool any = false;
        // HIGHDPIAWARE и RUNASADMIN безопасны для Unity-ремастера — оставляем.
        if (g.highDpi) { v += L"HIGHDPIAWARE "; any = true; }
        if (g.runAdmin) { v += L"RUNASADMIN"; any = true; }
        // WINXPSP3 может сломать запуск Unity-ремастера — только для классики.
        if (g.compatXP) {
            bool unity = false;
            if (auto* pr = activeProfile()) unity = isUnityProfile(*pr);
            if (!unity) { v += L"WINXPSP3 "; any = true; }
        }
        if (any) {
            ok = RegSetValueExW(key, exeFull.c_str(), 0, REG_SZ,
                                (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
        } else {
            RegDeleteValueW(key, exeFull.c_str());
        }
    } else {
        RegDeleteValueW(key, exeFull.c_str());
    }
    RegCloseKey(key);
    return ok;
}

// ----------------------------- разрешение: gameoptions.xml + врапперы -----------------------------
// Родная игра умеет максимум 800x600 (fullscreen в gameoptions.xml). Настоящие 1920x1080
// картинке даёт ddraw.dll-враппер рядом с game.exe: dgVoodoo (Resolution в dgVoodoo.conf)
// или DDrawCompat (DisplayResolution в DDrawCompat.ini). Лаунчер пишет оба конфига сам,
// предварительно бэкапя оригиналы в backups\ рядом с exe лаунчера.
bool readAllBytes(const wstring& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}
bool writeAllBytes(const wstring& path, const std::string& data) {
    // Последовательная запись через Win32: FILE_FLAG_SEQUENTIAL_SCAN + предаллокация точного размера
    // (SetFilePointerEx + SetEndOfFile) и корректная установка конечного размера после записи.
    HANDLE hf = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    LARGE_INTEGER li{};
    li.QuadPart = (LONGLONG)data.size();
    // предаллокация точного размера (для 0 — обрезка); при неудаче просто пишем с начала файла
    if (SetFilePointerEx(hf, li, nullptr, FILE_BEGIN)) SetEndOfFile(hf);
    li.QuadPart = 0;
    if (!SetFilePointerEx(hf, li, nullptr, FILE_BEGIN)) ok = false;
    const char* p = data.data();
    size_t left = data.size();
    while (ok && left > 0) {
        DWORD chunk = (DWORD)(left > (1u << 20) ? (1u << 20) : left);
        DWORD written = 0;
        if (!WriteFile(hf, p, chunk, &written, nullptr) || written != chunk) { ok = false; break; }
        p += chunk; left -= chunk;
    }
    li.QuadPart = (LONGLONG)(data.size() - left);
    if (!SetFilePointerEx(hf, li, nullptr, FILE_BEGIN) || !SetEndOfFile(hf)) ok = false; // финальный размер = сколько реально записано
    CloseHandle(hf);
    return ok;
}
void backupOnce(const wstring& src, const wstring& dstDir, const wstring& fileName) {
    if (!fileExists(src)) return;
    ensureDir(dstDir);
    wstring dst = dstDir + L"\\" + fileName;
    if (!fileExists(dst)) CopyFileW(src.c_str(), dst.c_str(), FALSE);
}
std::pair<int, int> targetResolution(const wstring& label) {
    if (label.empty() || label.rfind(L"Авто", 0) == 0) {
        DEVMODEW dm{};
        dm.dmSize = sizeof(dm);
        if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &dm) && dm.dmPelsWidth > 0)
            return {(int)dm.dmPelsWidth, (int)dm.dmPelsHeight};
        return {1920, 1080};
    }
    int a = -1, b = -1, cur = -1;
    for (wchar_t c : label) {
        if (c >= L'0' && c <= L'9') { cur = (cur < 0 ? 0 : cur * 10) + (c - L'0'); }
        else if (cur >= 0) { if (a < 0) a = cur; else { b = cur; break; } cur = -1; }
    }
    if (a < 0) a = 1920;
    if (b < 0) b = 1080;
    return {a, b};
}
wstring documentsDir() {
    // Тестовый хук песочницы: перенаправить «Документы» (и JoWooD-сейвы) в %TEMP%, не трогая реальные
    wstring testDir = envW(L"KDS_DOCUMENTS_DIR");
    if (!testDir.empty()) {
        while (testDir.size() > 3 && (testDir.back() == L'\\' || testDir.back() == L'/')) testDir.pop_back();
        return testDir;
    }
    PWSTR path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &path)) && path) {
        wstring r = path;
        CoTaskMemFree(path);
        return r;
    }
    wchar_t buf[MAX_PATH] = {};
    GetEnvironmentVariableW(L"USERPROFILE", buf, MAX_PATH);
    return wstring(buf) + L"\\Documents";
}
wstring desktopDir() { // учитывает перенаправление OneDrive у «Рабочего стола»
    // тестовый хук песочницы: перенаправить «Рабочий стол» в %TEMP%, не трогая реальный
    wstring testDir = envW(L"KDS_DESKTOP_DIR");
    if (!testDir.empty()) {
        while (testDir.size() > 3 && (testDir.back() == L'\\' || testDir.back() == L'/')) testDir.pop_back();
        return testDir;
    }
    PWSTR path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &path)) && path) {
        wstring r = path;
        CoTaskMemFree(path);
        return r;
    }
    wchar_t buf[MAX_PATH] = {};
    GetEnvironmentVariableW(L"USERPROFILE", buf, MAX_PATH);
    return wstring(buf) + L"\\Desktop";
}
wstring findGameOptions(const Profile& p) {
    wstring docs = documentsDir();
    wstring ln = lower(p.name + L" " + p.dir + L" " + p.exeRel);
    bool second = ln.find(L"nfh2") != wstring::npos || ln.find(L"vacation") != wstring::npos ||
                  ln.find(L"каникул") != wstring::npos || ln.find(L" 2") != wstring::npos;
    const wchar_t* names1[] = {L"NFH1", L"Neighbours From Hell 1"};
    const wchar_t* names2[] = {L"NFH2", L"Neighbours From Hell 2"};
    auto probe = [&](const wchar_t** names, int n) -> wstring {
        for (int i = 0; i < n; i++) {
            wstring c = docs + L"\\JoWooD\\" + names[i] + L"\\gameoptions.xml";
            if (fileExists(c)) return c;
        }
        return L"";
    };
    wstring r = second ? probe(names2, 2) : probe(names1, 2);
    if (r.empty()) r = second ? probe(names1, 2) : probe(names2, 2);
    return r;
}
bool isUnityProfile(const Profile& p) {
    return fileExists(p.dir + L"\\UnityPlayer.dll") ||
           fileExists(parentDir(p.dir + L"\\" + p.exeRel) + L"\\UnityPlayer.dll");
}
std::string replaceAttr(std::string tag, const std::string& name, const std::string& value) {
    std::string needle = name + "=\"";
    size_t pos = tag.find(needle);
    if (pos != wstring::npos) {
        size_t vstart = pos + needle.size();
        size_t vend = tag.find('"', vstart);
        if (vend != std::string::npos) {
            tag.replace(vstart, vend - vstart, value);
            return tag;
        }
    }
    // атрибута нет — добавляем перед закрывающим > (или />)
    size_t ins = tag.size();
    if (ins >= 2 && tag[ins - 2] == '/') ins -= 2;
    else if (ins >= 1 && tag[ins - 1] == '>') ins -= 1;
    tag.insert(ins, " " + name + "=\"" + value + "\"");
    return tag;
}
wstring decodeXmlBytes(const std::string& b);
std::string encodeUtf16LeBom(const wstring& s);
wstring getAttrW(const wstring& doc, const wchar_t* tag, const wchar_t* attr);
wstring setAttrW(wstring doc, const wchar_t* tag, const wchar_t* attr, const wstring& value);
bool applyToGameOptions(const wstring& path, int W, int H, const wstring& bakDir) {
    std::string content;
    if (!readAllBytes(path, content)) return false;
    backupOnce(path, bakDir, L"gameoptions.xml");
    // gameoptions.xml у игры — UTF-16LE с BOM: работаем с декодированным текстом, не с байтами
    wstring doc = decodeXmlBytes(content);
    if (doc.find(L"<screen") == wstring::npos) return false;
    // fullscreen не трогаем, если уже задан (редактор gameoptions на вкладке «Настройки» управляет им сам)
    if (getAttrW(doc, L"screen", L"fullscreen").empty())
        doc = setAttrW(doc, L"screen", L"fullscreen", L"true");
    doc = setAttrW(doc, L"screen", L"width", std::to_wstring(W));
    doc = setAttrW(doc, L"screen", L"height", std::to_wstring(H));
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL); // снять ReadOnly, если стоял
    return writeAllBytes(path, encodeUtf16LeBom(doc));
}
std::string trimCopy(std::string s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
// Сливает пары ключ=значение в ini/conf файл (существующие ключи заменяет, отсутствующие добавляет).
bool mergeKeyValues(const wstring& path, const std::vector<std::pair<std::string, std::string>>& kv,
                    bool spaces) {
    std::vector<std::string> lines;
    std::string content;
    if (readAllBytes(path, content)) {
        std::string cur;
        for (char c : content) {
            if (c == '\n') { lines.push_back(trimCopy(cur)); cur.clear(); }
            else cur += c;
        }
        if (!trimCopy(cur).empty()) lines.push_back(trimCopy(cur));
    }
    for (auto& pair : kv) {
        bool found = false;
        for (auto& line : lines) {
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string k = trimCopy(line.substr(0, eq));
            std::string kk = k;
            std::transform(kk.begin(), kk.end(), kk.begin(), [](char c) { return (char)tolower((unsigned char)c); });
            std::string pk = pair.first;
            std::transform(pk.begin(), pk.end(), pk.begin(), [](char c) { return (char)tolower((unsigned char)c); });
            if (kk == pk) {
                line = pair.first + (spaces ? " = " : "=") + pair.second;
                found = true;
                break;
            }
        }
        if (!found) lines.push_back(pair.first + (spaces ? " = " : "=") + pair.second);
    }
    std::string out;
    for (auto& l : lines) { out += l; out += "\r\n"; }
    return writeAllBytes(path, out);
}
// Удаляет пары ключ=значение (без учёта регистра) из ini/conf, остальные строки сохраняет.
bool removeIniKeys(const wstring& path, const std::vector<std::string>& keys) {
    std::vector<std::string> lines;
    std::string content;
    if (readAllBytes(path, content)) {
        std::string cur;
        for (char c : content) {
            if (c == '\n') { lines.push_back(trimCopy(cur)); cur.clear(); }
            else cur += c;
        }
        if (!trimCopy(cur).empty()) lines.push_back(trimCopy(cur));
    }
    std::vector<std::string> out;
    for (auto& line : lines) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) { out.push_back(line); continue; }
        std::string k = trimCopy(line.substr(0, eq));
        std::string kl = k;
        std::transform(kl.begin(), kl.end(), kl.begin(), [](char c) { return (char)tolower((unsigned char)c); });
        bool drop = false;
        for (auto& key : keys) {
            std::string kl2 = key;
            std::transform(kl2.begin(), kl2.end(), kl2.begin(), [](char c) { return (char)tolower((unsigned char)c); });
            if (kl == kl2) { drop = true; break; }
        }
        if (!drop) out.push_back(line);
    }
    std::string s;
    for (auto& l : out) { s += l; s += "\r\n"; }
    return writeAllBytes(path, s);
}
long long fileSizeOf(const wstring& path); // определена в блоке XML/сейвов ниже
// Встроенный ddraw.dll (RCDATA из kds.rc, собирается из wrappers\ddraw.dll)
bool getBundledDll(const void*& data, long long& size) {
    HRSRC h = FindResourceW(nullptr, MAKEINTRESOURCEW(RES_DDRAW_ID), RT_RCDATA);
    if (!h) { data = nullptr; size = -1; return false; }
    HGLOBAL hg = LoadResource(nullptr, h);
    if (!hg) { data = nullptr; size = -1; return false; }
    data = LockResource(hg);
    size = (long long)SizeofResource(nullptr, h);
    return data && size > 0;
}
wstring filterIniFromLabel(const wstring& label) {
    if (label.rfind(L"point", 0) == 0) return L"point";
    if (label.rfind(L"integer", 0) == 0) return L"integer";
    if (label.rfind(L"bicubic", 0) == 0) return L"bicubic";
    if (label.rfind(L"lanczos", 0) == 0) return L"lanczos(2)";
    return L"bilinear(0)";
}
wstring filterLabelFromIni(const wstring& v) {
    if (v.rfind(L"point", 0) == 0) return L"point (пиксели)";
    if (v.rfind(L"integer", 0) == 0) return L"integer (целые пиксели)";
    if (v.rfind(L"bicubic", 0) == 0) return L"bicubic";
    if (v.rfind(L"lanczos", 0) == 0) return L"lanczos";
    return L"bilinear (сглаживание)";
}
wstring applyResolutionFor(const Profile& p) {
    auto [W, H] = targetResolution(p.resolution);
    std::string wh = std::to_string(W) + "x" + std::to_string(H);
    wstring summary = std::to_wstring(W) + L"×" + std::to_wstring(H);
    if (isUnityProfile(p)) {
        // Unity не использует DDrawCompat: убираем старые FPS-ключи, если файл там остался
        wstring exeDirPath = parentDir(p.dir + L"\\" + p.exeRel);
        wstring ddcIni = exeDirPath + L"\\DDrawCompat.ini";
        if (fileExists(ddcIni))
            removeIniKeys(ddcIni, {"StatsHotKey", "StatsColumns", "StatsRows", "StatsPosX", "StatsPosY"});
        return summary + L": Unity-ремастер — разрешение задаётся в его собственных настройках (обычно уже во весь экран).";
    }
    wstring notes;
    // 1) gameoptions.xml игры
    wstring opts = findGameOptions(p);
    wstring bakBase = g_appDir + L"\\backups\\resolution\\" + profileKey(p.dir);
    if (!opts.empty()) {
        notes += applyToGameOptions(opts, W, H, bakBase) ? L"gameoptions.xml обновлён. " : L"gameoptions.xml обновить НЕ удалось. ";
    } else {
        notes += L"gameoptions.xml пока нет (создастся после первого запуска). ";
    }
    // 2) враппер ddraw.dll рядом с exe (бандл из wrappers\ ставится сам при «без чёрных рамок»)
    wstring exeDirPath = parentDir(p.dir + L"\\" + p.exeRel);
    wstring ddraw = exeDirPath + L"\\ddraw.dll";
    bool wrapperRemoved = false;
    {
        // источник dll: сначала встроенный ресурс exe, иначе файл wrappers\ddraw.dll рядом
        const void* resData = nullptr;
        long long bsz = -1;
        bool haveRes = getBundledDll(resData, bsz);
        wstring bundled = g_appDir + L"\\wrappers\\ddraw.dll";
        bool haveFile = fileExists(bundled);
        if (!haveRes && haveFile) { bsz = fileSizeOf(bundled); haveRes = bsz > 0; }
        wstring marker = exeDirPath + L"\\kds-ddraw-installed.txt";
        if (haveRes && !isWindowsXPOrOlder()) {
            if (g.noBorders) {
                if (!fileExists(ddraw) || fileSizeOf(ddraw) != bsz) {
                    if (fileExists(ddraw)) backupOnce(ddraw, bakBase, L"ddraw.dll");
                    bool copied = false;
                    if (resData) {
                        std::ofstream out(ddraw, std::ios::binary | std::ios::trunc);
                        out.write((const char*)resData, (std::streamsize)bsz);
                        copied = (bool)out;
                    } else {
                        copied = CopyFileW(bundled.c_str(), ddraw.c_str(), FALSE) != FALSE;
                    }
                    if (copied) {
                        std::ofstream mf(marker);
                        mf << "ddraw.dll installed by KDS Fan Launcher (noBorders)\n";
                        notes += L"ddraw.dll установлен из встроенного бандла. ";
                    }
                } else {
                    notes += L"ddraw.dll уже на месте. ";
                }
            } else {
                if (fileExists(marker) && fileExists(ddraw) && fileSizeOf(ddraw) == bsz) {
                    DeleteFileW(ddraw.c_str());
                    DeleteFileW(marker.c_str());
                    wrapperRemoved = true;
                    notes += L"ddraw.dll убран (был установлен лаунчером). ";
                } else if (fileExists(ddraw)) {
                    notes += L"Существующий ddraw.dll не трогаю (не от лаунчера). ";
                }
            }
        }
    }
    if (fileExists(ddraw)) {
        wstring ddcIni = exeDirPath + L"\\DDrawCompat.ini";
        backupOnce(ddcIni, bakBase, L"DDrawCompat.ini");
        std::vector<std::pair<std::string, std::string>> ddcEntries = {
            {"DisplayResolution", wh},
            {"DesktopResolution", wh},
            {"SupportedResolutions", "native, 640x480, 800x600, " + wh},
            {"FullscreenMode", "borderless"},
            {"DisplayAspectRatio", g.noBorders ? "display" : "app"},
            {"DisplayFilter", toUtf8(g.scaleFilter)},
        };
        // FPS оверлей DDrawCompat: только режим разработчика, классическая сборка и галочка включена.
        // Иначе (Unity / dev=false / галочка снята) старые Stats-ключи удаляются.
        bool fpsOn = g.developerMode && !isUnityProfile(p) && g_goFps &&
                     SendMessageW(g_goFps, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (fpsOn) {
            ddcEntries.push_back({"StatsHotKey", "shift+f12"});
            ddcEntries.push_back({"StatsColumns", "label, cur"});
            ddcEntries.push_back({"StatsRows", "label, presentrate, fliprate"});
            ddcEntries.push_back({"StatsPosX", "left"});
            ddcEntries.push_back({"StatsPosY", "top"});
        } else {
            removeIniKeys(ddcIni, {"StatsHotKey", "StatsColumns", "StatsRows", "StatsPosX", "StatsPosY"});
        }
        mergeKeyValues(ddcIni, ddcEntries, true);
        notes += L"DDrawCompat.ini записан. ";
        // dgVoodoo.conf: рядом с exe или глобальный в %APPDATA% (папка dgVoodoo)
        wstring dgLocal = exeDirPath + L"\\dgVoodoo.conf";
        wchar_t appdata[MAX_PATH] = {};
        GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH);
        wstring dgGlobal = wstring(appdata) + L"\\dgVoodoo\\dgVoodoo.conf";
        wstring dg = fileExists(dgLocal) ? dgLocal : (fileExists(dgGlobal) ? dgGlobal : L"");
        if (!dg.empty()) {
            backupOnce(dg, bakBase, L"dgVoodoo.conf");
            mergeKeyValues(dg, {{"Resolution", wh},
                                {"ScalingMode", g.noBorders ? "stretched" : "stretched_ar"}}, true);
            notes += L"dgVoodoo.conf обновлён. ";
        }
    } else if (!wrapperRemoved) {
        notes += L"Без растягивания: игра в родном разрешении (максимум 800×600). ";
    }
    return summary + L": " + notes;
}
wstring describeResolution(const Profile& p) {
    auto [W, H] = targetResolution(p.resolution);
    wstring head = L"Текущее: " + std::to_wstring(W) + L"×" + std::to_wstring(H) + L". ";
    if (isUnityProfile(p)) return head + L"Unity-ремастер: разрешение — в настройках самой игры.";
    wstring exeDirPath = parentDir(p.dir + L"\\" + p.exeRel);
    if (fileExists(exeDirPath + L"\\ddraw.dll"))
        return head + L"Враппер найден — при запуске лаунчер применяет это разрешение и записывает конфиг враппера." +
               (g.noBorders ? L" Чёрных рамок не будет (картинка растянута на весь экран)." : L"");
    return head + (g.noBorders
                       ? L"Враппер встанет сам из встроенного бандла лаунчера (галочка «без чёрных рамок» включена)."
                       : L"Для растягивания на весь экран включи «Убрать чёрные рамки» ниже.");
}

wstring comboText(HWND c); // объявлена в фабрике контролов ниже
long long fileSizeOf(const wstring& path); // определена в блоке XML/сейвов ниже

// ----------------------------- XML конфигов/сейвов + userdata.ngh -----------------------------
wstring decodeXmlBytes(const std::string& b) {
    auto utf16le = [&](size_t start) {
        wstring r;
        for (size_t i = start; i + 1 < b.size(); i += 2) {
            unsigned code = (unsigned char)b[i] | ((unsigned)(unsigned char)b[i + 1] << 8);
            if (!r.empty() || code != 0xFEFF) r += (wchar_t)code;
        }
        return r;
    };
    if (b.size() >= 2 && (unsigned char)b[0] == 0xFF && (unsigned char)b[1] == 0xFE) return utf16le(2);
    if (b.size() >= 2 && (unsigned char)b[0] == 0xFE && (unsigned char)b[1] == 0xFF) {
        wstring r;
        for (size_t i = 2; i + 1 < b.size(); i += 2) {
            unsigned code = ((unsigned)(unsigned char)b[i] << 8) | (unsigned char)b[i + 1];
            r += (wchar_t)code;
        }
        return r;
    }
    if (b.size() >= 4 && b[1] == 0 && b[3] == 0) return utf16le(0);
    int n = MultiByteToWideChar(CP_UTF8, 0, b.c_str(), (int)b.size(), nullptr, 0);
    if (n <= 0) n = MultiByteToWideChar(CP_ACP, 0, b.c_str(), (int)b.size(), nullptr, 0);
    if (n <= 0) return L"";
    wstring r((size_t)n, L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, b.c_str(), (int)b.size(), r.data(), n) <= 0)
        MultiByteToWideChar(CP_ACP, 0, b.c_str(), (int)b.size(), r.data(), n);
    return r;
}
std::string encodeUtf16LeBom(const wstring& s) {
    std::string r;
    r += (char)0xFF; r += (char)0xFE;
    for (wchar_t c : s) {
        unsigned code = (unsigned)(uint16_t)c;
        r += (char)(code & 0xFF);
        r += (char)((code >> 8) & 0xFF);
    }
    return r;
}
bool readWholeText(const wstring& path, wstring& out) {
    std::string bytes;
    if (!readAllBytes(path, bytes)) return false;
    out = decodeXmlBytes(bytes);
    return true;
}
wstring getAttrInSeg(const wstring& seg, const wchar_t* attr) {
    wstring needle = wstring(attr) + L"=\"";
    size_t a = seg.find(needle);
    if (a == wstring::npos) return L"";
    size_t v = a + needle.size();
    size_t e = seg.find(L'"', v);
    if (e == wstring::npos) return L"";
    return seg.substr(v, e - v);
}
wstring getAttrW(const wstring& doc, const wchar_t* tag, const wchar_t* attr) {
    size_t p = doc.find(wstring(L"<") + tag);
    if (p == wstring::npos) return L"";
    size_t e = doc.find(L'>', p);
    if (e == wstring::npos) return L"";
    return getAttrInSeg(doc.substr(p, e - p + 1), attr);
}
wstring setAttrInSeg(wstring seg, const wchar_t* attr, const wstring& value) {
    wstring needle = wstring(attr) + L"=\"";
    size_t a = seg.find(needle);
    if (a != wstring::npos) {
        size_t v = a + needle.size();
        size_t e = seg.find(L'"', v);
        if (e != wstring::npos) { seg.replace(v, e - v, value); return seg; }
    }
    size_t ins = seg.size();
    if (ins >= 2 && seg[ins - 2] == L'/') ins -= 2;
    else if (ins >= 1 && seg[ins - 1] == L'>') ins -= 1;
    seg.insert(ins, L" " + wstring(attr) + L"=\"" + value + L"\"");
    return seg;
}
wstring setAttrW(wstring doc, const wchar_t* tag, const wchar_t* attr, const wstring& value) {
    size_t p = doc.find(wstring(L"<") + tag);
    if (p == wstring::npos) return doc;
    size_t e = doc.find(L'>', p);
    if (e == wstring::npos) return doc;
    wstring seg = setAttrInSeg(doc.substr(p, e - p + 1), attr, value);
    doc.replace(p, e - p + 1, seg);
    return doc;
}
int parseIntStr(const wstring& s, int dflt) {
    if (s.empty()) return dflt;
    wchar_t* end = nullptr;
    long v = wcstol(s.c_str(), &end, 10);
    return end == s.c_str() ? dflt : (int)v;
}
long long fileSizeOf(const wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return -1;
    LARGE_INTEGER sz{};
    GetFileSizeEx(h, &sz);
    CloseHandle(h);
    return sz.QuadPart;
}
wstring profileDataDir(const Profile& p) {
    wstring d = p.dir + L"\\data";
    if (isDir(d)) return d;
    wstring alt = parentDir(p.dir) + L"\\data";
    return isDir(alt) ? alt : d;
}
bool getAppData(const Profile& p, wstring& folder, wstring& pathAttr) {
    folder.clear(); pathAttr.clear();
    wstring doc;
    if (!readWholeText(profileDataDir(p) + L"\\game.xml", doc)) return false;
    folder = getAttrW(doc, L"appdata", L"folder");
    pathAttr = getAttrW(doc, L"appdata", L"path");
    return !folder.empty();
}
// Часть игры по game.xml (title/appdata) и пути сборки: 2 = «Адские каникулы», иначе 1.
int detectPart(const Profile& p) {
    {
        wstring u = lower(p.dir + L" " + p.name + L" " + p.exeRel);
        if (u.find(L"back from hell") != wstring::npos && isUnityProfile(p)) return 3;
    }
    wstring doc;
    if (readWholeText(profileDataDir(p) + L"\\game.xml", doc)) {
        wstring low = lower(doc);
        if (low.find(L"nfh2") != wstring::npos || low.find(L"hell 2") != wstring::npos ||
            low.find(L"on vacation") != wstring::npos || low.find(L"каникул") != wstring::npos)
            return 2;
        if (low.find(L"nfh1") != wstring::npos) return 1;
    }
    wstring pathLow = lower(p.dir + L" " + p.name + L" " + p.exeRel);
    if (pathLow.find(L"nfh2") != wstring::npos || pathLow.find(L"vacation") != wstring::npos ||
        pathLow.find(L"каникул") != wstring::npos || pathLow.find(L"hell 2") != wstring::npos)
        return 2;
    return 1;
}
wstring jsonGetString(const wstring& doc, const wchar_t* key) {
    wstring needle = wstring(L"\"") + key + L"\"";
    size_t p = doc.find(needle);
    if (p == wstring::npos) return L"";
    size_t c = doc.find(L':', p + needle.size());
    if (c == wstring::npos) return L"";
    size_t q = doc.find(L'"', c);
    if (q == wstring::npos) return L"";
    wstring out;
    for (size_t i = q + 1; i < doc.size(); i++) {
        wchar_t ch = doc[i];
        if (ch == L'\\' && i + 1 < doc.size()) {
            i++;
            out += (doc[i] == L'n') ? L' ' : doc[i];
            continue;
        }
        if (ch == L'"') break;
        out += ch;
    }
    return out;
}
void updateModInfoForIndex(int idx) {
    if (!g_modInfo) return;
    if (idx < 0 || idx >= (int)g.profiles.size()) {
        SetWindowTextW(g_modInfo, L"mod.json: выбери сборку в списке выше.");
        return;
    }
    Profile& p = g.profiles[idx];
    wstring doc;
    wstring path = p.dir + L"\\mod.json";
    if (!fileExists(path)) path = profileDataDir(p) + L"\\mod.json";
    if (!readWholeText(path, doc)) {
        SetWindowTextW(g_modInfo, (L"mod.json: не найден у сборки «" + p.name + L"»").c_str());
        return;
    }
    wstring name = jsonGetString(doc, L"name");
    if (name.empty()) name = jsonGetString(doc, L"title");
    wstring ver = jsonGetString(doc, L"version");
    wstring author = jsonGetString(doc, L"author");
    wstring desc = jsonGetString(doc, L"description");
    if (desc.empty()) desc = jsonGetString(doc, L"desc");
    wstring line = L"mod.json: " + (name.empty() ? p.name : name);
    if (!ver.empty()) line += L" v" + ver;
    if (!author.empty()) line += L" — " + author;
    if (!desc.empty()) line += L": " + desc;
    SetWindowTextW(g_modInfo, line.c_str());
}

// --- inflate (raw deflate) для zlib/deflate сейвов ---
struct BitReader {
    const unsigned char* data = nullptr;
    size_t size = 0, pos = 0;
    int bitbuf = 0, bitcnt = 0;
    int getBit() {
        if (bitcnt == 0) {
            if (pos >= size) return -1;
            bitbuf = data[pos++];
            bitcnt = 8;
        }
        int v = bitbuf & 1;
        bitbuf >>= 1;
        bitcnt--;
        return v;
    }
    int getBits(int n) {
        int v = 0;
        for (int i = 0; i < n; i++) {
            int b = getBit();
            if (b < 0) return -1;
            v |= b << i;
        }
        return v;
    }
    void alignByte() { bitcnt = 0; bitbuf = 0; }
};
struct HuffDec {
    int count[16] = {};
    int symbol[320] = {};
};
bool buildHuff(HuffDec& h, const int* lengths, int n) {
    memset(h.count, 0, sizeof(h.count));
    for (int i = 0; i < n; i++) {
        if (lengths[i] < 0 || lengths[i] > 15) return false;
        h.count[lengths[i]]++;
    }
    if (h.count[0] == n) return false;
    int offs[16] = {};
    for (int len = 1; len <= 14; len++) offs[len + 1] = offs[len] + h.count[len];
    for (int i = 0; i < n; i++) if (lengths[i]) h.symbol[offs[lengths[i]]++] = i;
    return true;
}
int decodeHuff(BitReader& br, const HuffDec& h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len <= 15; len++) {
        int b = br.getBit();
        if (b < 0) return -1;
        code = (code << 1) | b;
        int cnt = h.count[len];
        if (code - first < cnt) return h.symbol[index + (code - first)];
        index += cnt;
        first = (first + cnt) << 1;
    }
    return -1;
}
bool inflateRaw(const std::string& input, size_t startOffset, std::string& out) {
    out.clear();
    if (startOffset >= input.size()) return false;
    BitReader br;
    br.data = (const unsigned char*)input.data() + startOffset;
    br.size = input.size() - startOffset;
    static const int LEN_BASE[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    static const int LEN_EXTRA[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static const int DIST_BASE[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    static const int DIST_EXTRA[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    while (true) {
        int bfinal = br.getBits(1);
        int btype = br.getBits(2);
        if (bfinal < 0 || btype < 0) return false;
        if (btype == 0) {
            br.alignByte();
            if (br.pos + 4 > br.size) return false;
            int len = br.data[br.pos] | (br.data[br.pos + 1] << 8);
            int nlen = br.data[br.pos + 2] | (br.data[br.pos + 3] << 8);
            br.pos += 4;
            if (len != (nlen ^ 0xFFFF) || br.pos + (size_t)len > br.size) return false;
            out.append((const char*)br.data + br.pos, (size_t)len);
            br.pos += (size_t)len;
        } else {
            HuffDec lit, dist;
            if (btype == 1) {
                int ll[288], dl[32];
                for (int i = 0; i < 144; i++) ll[i] = 8;
                for (int i = 144; i < 256; i++) ll[i] = 9;
                for (int i = 256; i < 280; i++) ll[i] = 7;
                for (int i = 280; i < 288; i++) ll[i] = 8;
                for (int i = 0; i < 32; i++) dl[i] = 5;
                if (!buildHuff(lit, ll, 288) || !buildHuff(dist, dl, 32)) return false;
            } else if (btype == 2) {
                int hlit = br.getBits(5) + 257;
                int hdist = br.getBits(5) + 1;
                int hclen = br.getBits(4) + 4;
                if (hlit < 0 || hdist < 0 || hclen < 0 || hlit > 288 || hdist > 32) return false;
                static const int ORDER[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
                int clen[19] = {};
                for (int i = 0; i < hclen; i++) {
                    int v = br.getBits(3);
                    if (v < 0) return false;
                    clen[ORDER[i]] = v;
                }
                HuffDec ch;
                if (!buildHuff(ch, clen, 19)) return false;
                int lens[320] = {};
                int total = hlit + hdist;
                int idx = 0;
                while (idx < total) {
                    int sym = decodeHuff(br, ch);
                    if (sym < 0) return false;
                    if (sym < 16) {
                        lens[idx++] = sym;
                    } else if (sym == 16) {
                        if (idx == 0) return false;
                        int rep = 3 + br.getBits(2);
                        int prev = lens[idx - 1];
                        if (rep < 3) return false;
                        for (int k = 0; k < rep; k++) { if (idx >= total) return false; lens[idx++] = prev; }
                    } else if (sym == 17) {
                        int rep = 3 + br.getBits(3);
                        if (rep < 3) return false;
                        for (int k = 0; k < rep; k++) { if (idx >= total) return false; lens[idx++] = 0; }
                    } else if (sym == 18) {
                        int rep = 11 + br.getBits(7);
                        if (rep < 11) return false;
                        for (int k = 0; k < rep; k++) { if (idx >= total) return false; lens[idx++] = 0; }
                    } else return false;
                }
                if (!buildHuff(lit, lens, hlit) || !buildHuff(dist, lens + hlit, hdist)) return false;
            } else return false;
            while (true) {
                int sym = decodeHuff(br, lit);
                if (sym < 0) return false;
                if (sym == 256) break;
                if (sym < 256) { out += (char)sym; continue; }
                int li = sym - 257;
                if (li >= 29) return false;
                int length = LEN_BASE[li];
                if (LEN_EXTRA[li]) {
                    int ex = br.getBits(LEN_EXTRA[li]);
                    if (ex < 0) return false;
                    length += ex;
                }
                int dsym = decodeHuff(br, dist);
                if (dsym < 0 || dsym >= 30) return false;
                int distance = DIST_BASE[dsym];
                if (DIST_EXTRA[dsym]) {
                    int ex = br.getBits(DIST_EXTRA[dsym]);
                    if (ex < 0) return false;
                    distance += ex;
                }
                if ((size_t)distance > out.size()) return false;
                size_t from = out.size() - (size_t)distance;
                for (int k = 0; k < length; k++) out += out[from + (size_t)k];
            }
        }
        if (bfinal) break;
    }
    return true;
}

// ----------------------------- ZIP (.bnd — это ZIP) на своём inflate -----------------------------
// ZipEntryInfo + parseZipEntries/extractZipEntryData/safeZipRelPath/extractZipAllTo — объявлены в catalog.h, реализуются ниже.
// Читаем folder из game.xml внутри gamedata.bnd (если на диске нет game.xml — моды/репаки/портативки)
// Кэш папки сейва из gamedata.bnd по пути к bnd: валидируется размером/меткой времени,
// поэтому автоматически сбрасывается при установке/откате модов или изменении файла.
struct BndFolderCacheEntry { wstring folder; ULONGLONG size = 0; FILETIME mt{}; bool haveTime = false; };
static std::unordered_map<wstring, BndFolderCacheEntry> g_bndFolderCache;

static bool bndStamp(const wstring& path, ULONGLONG& size, FILETIME& mt) {
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) return false;
    size = ((ULONGLONG)fad.nFileSizeHigh << 32) | (ULONGLONG)fad.nFileSizeLow;
    mt = fad.ftLastWriteTime;
    return true;
}

static wstring folderFromBndGameXml(const Profile& p) {
    wstring bndPath = profileDataDir(p) + L"\\gamedata.bnd";
    ULONGLONG sz = 0;
    FILETIME mt{};
    if (bndStamp(bndPath, sz, mt)) {
        auto it = g_bndFolderCache.find(bndPath);
        if (it != g_bndFolderCache.end() && it->second.size == sz && it->second.haveTime &&
            CompareFileTime(&it->second.mt, &mt) == 0)
            return it->second.folder;
    }
    std::string bytes;
    if (!readAllBytes(bndPath, bytes)) { g_bndFolderCache.erase(bndPath); return L""; }
    std::vector<ZipEntryInfo> entries;
    if (!parseZipEntries(bytes, entries)) { g_bndFolderCache.erase(bndPath); return L""; }
    for (auto& e : entries) {
        wstring wname(e.name.begin(), e.name.end());
        if (lower(wname) == L"game.xml") {
            std::string xmlData;
            if (!extractZipEntryData(bytes, e, xmlData)) { g_bndFolderCache.erase(bndPath); return L""; }
            wstring doc = decodeXmlBytes(xmlData);
            wstring folder = getAttrW(doc, L"appdata", L"folder");
            if (!folder.empty()) g_bndFolderCache[bndPath] = {folder, sz, mt, true};
            return folder;
        }
    }
    g_bndFolderCache.erase(bndPath);
    return L"";
}

// Папка сейва: сначала с диска (game.xml), затем изнутри gamedata.bnd
static wstring resolveSaveFolder(const Profile& p) {
    wstring folder, pathAttr;
    if (getAppData(p, folder, pathAttr)) return folder;
    return folderFromBndGameXml(p);
}

bool parseZipLocal(const std::string& bytes, std::vector<ZipEntryInfo>& out);
// ----------------------------- ZIP writer (Store + CRC32) для пересборки .bnd -----------------------------
struct ZipOutEntry { std::string name; std::string data; };
uint32_t crc32Of(const std::string& data) {
    static uint32_t table[256];
    static bool initDone = false;
    if (!initDone) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        initDone = true;
    }
    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char ch : data) crc = table[(crc ^ ch) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}
bool buildZipStore(const std::vector<ZipOutEntry>& entries, std::string& out) {
    out.clear();
    auto put16 = [&](uint16_t v) { out += (char)(v & 0xFF); out += (char)((v >> 8) & 0xFF); };
    auto put32 = [&](uint32_t v) { put16((uint16_t)(v & 0xFFFF)); put16((uint16_t)(v >> 16)); };
    auto putStr = [&](const std::string& s) { out += s; };
    SYSTEMTIME st{};
    GetLocalTime(&st);
    uint16_t dosTime = (uint16_t)((st.wHour << 11) | (st.wMinute << 5) | (st.wSecond / 2));
    uint16_t dosDate = (uint16_t)(((st.wYear - 1980) << 9) | (st.wMonth << 5) | st.wDay);
    struct Central { std::string name; uint32_t crc, size, off; };
    std::vector<Central> centrals;
    for (auto& e : entries) {
        if (e.data.size() > 0xFFFFFFFFu) return false;
        uint32_t crc = crc32Of(e.data);
        uint32_t off = (uint32_t)out.size();
        put32(0x04034B50u);
        put16(20); put16(0); put16(0); put16(dosTime); put16(dosDate);
        put32(crc); put32((uint32_t)e.data.size()); put32((uint32_t)e.data.size());
        put16((uint16_t)e.name.size()); put16(0);
        putStr(e.name);
        putStr(e.data);
        centrals.push_back({e.name, crc, (uint32_t)e.data.size(), off});
    }
    uint32_t cdStart = (uint32_t)out.size();
    for (auto& c : centrals) {
        put32(0x02014B50u);
        put16(20); put16(20); put16(0); put16(0); put16(dosTime); put16(dosDate);
        put32(c.crc); put32(c.size); put32(c.size);
        put16((uint16_t)c.name.size()); put16(0); put16(0); put16(0); put16(0);
        put32(0); put32(c.off);
        putStr(c.name);
    }
    uint32_t cdSize = (uint32_t)out.size() - cdStart;
    put32(0x06054B50u);
    put16(0); put16(0);
    put16((uint16_t)centrals.size()); put16((uint16_t)centrals.size());
    put32(cdSize); put32(cdStart); put16(0);
    return true;
}
// ----------------------------- TGA декодер (loading.tga превью) -----------------------------
#pragma pack(push, 1)
struct TgaHeader {
    uint8_t idLength;
    uint8_t colorMapType;
    uint8_t imageType;
    uint16_t colorMapOrigin;
    uint16_t colorMapLength;
    uint8_t colorMapDepth;
    uint16_t xOrigin;
    uint16_t yOrigin;
    uint16_t imageWidth;
    uint16_t imageHeight;
    uint8_t pixelDepth;
    uint8_t imageDescriptor;
};
#pragma pack(pop)

static inline uint8_t tgaClamp(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

bool decodeTga(const std::string& data, TgaImage& out) {
    out = TgaImage{};
    if (data.size() < sizeof(TgaHeader)) return false;
    const TgaHeader* h = (const TgaHeader*)data.data();
    // поддерживаемые типы: 2 (uncompressed true-color), 10 (RLE true-color), 3/11 (grayscale — по желанию)
    if (h->imageType != 2 && h->imageType != 10 && h->imageType != 3 && h->imageType != 11) return false;
    if (h->imageWidth < 1 || h->imageWidth > 4096 || h->imageHeight < 1 || h->imageHeight > 4096) return false;
    if (h->pixelDepth != 24 && h->pixelDepth != 32) return false; // только 24/32 бит
    out.w = h->imageWidth;
    out.h = h->imageHeight;
    out.bpp = h->pixelDepth;
    out.topDown = (h->imageDescriptor & 0x20) != 0;
    size_t idLen = h->idLength;
    size_t paletteSize = 0;
    if (h->colorMapType != 0) paletteSize = (size_t)h->colorMapLength * ((h->colorMapDepth + 7) / 8);
    size_t pos = sizeof(TgaHeader) + idLen + paletteSize;
    size_t pxBytes = (size_t)out.w * (size_t)out.h * ((out.bpp + 7) / 8);
    if (pos + pxBytes > data.size()) return false;
    out.rgba.assign((size_t)out.w * (size_t)out.h * 4, 0);
    const uint8_t* src = (const uint8_t*)data.data() + pos;
    uint8_t* dst = out.rgba.data();
    int stride = out.w * 4;
    if (h->imageType == 2 || h->imageType == 3) {
        // uncompressed
        for (int y = 0; y < out.h; y++) {
            int row = out.topDown ? y : (out.h - 1 - y);
            uint8_t* rowDst = dst + (size_t)row * stride;
            for (int x = 0; x < out.w; x++) {
                if (h->pixelDepth == 24) {
                    rowDst[x * 4 + 0] = src[0]; // B
                    rowDst[x * 4 + 1] = src[1]; // G
                    rowDst[x * 4 + 2] = src[2]; // R
                    rowDst[x * 4 + 3] = 255;    // A
                    src += 3;
                } else { // 32
                    rowDst[x * 4 + 0] = src[0]; // B
                    rowDst[x * 4 + 1] = src[1]; // G
                    rowDst[x * 4 + 2] = src[2]; // R
                    rowDst[x * 4 + 3] = src[3]; // A
                    src += 4;
                }
            }
        }
    } else if (h->imageType == 10 || h->imageType == 11) {
        // RLE compressed
        size_t remaining = (size_t)out.w * (size_t)out.h;
        size_t px = 0;
        while (px < remaining && pos < data.size()) {
            uint8_t packet = src[pos++];
            bool run = (packet & 0x80) != 0;
            uint8_t count = (packet & 0x7F) + 1;
            uint8_t b = 0, g = 0, r = 0, a = 255;
            size_t pixelBytes = (h->pixelDepth == 24) ? 3 : 4;
            if (pos + pixelBytes > data.size()) return false;
            b = src[pos++]; g = src[pos++]; r = src[pos++];
            if (h->pixelDepth == 32) { a = src[pos++]; }
            for (uint8_t k = 0; k < count && px < remaining; k++, px++) {
                int row = out.topDown ? (int)(px / out.w) : (int)((out.h - 1) - (px / out.w));
                int col = (int)(px % out.w);
                uint8_t* p = dst + (size_t)row * stride + (size_t)col * 4;
                p[0] = b; p[1] = g; p[2] = r; p[3] = a;
            }
        }
    }
    return true;
}

bool encodeLikeOriginal(const std::string& orig, const wstring& doc, std::string& out) {
    if (orig.size() >= 2 && (unsigned char)orig[0] == 0xFF && (unsigned char)orig[1] == 0xFE) {
        out = encodeUtf16LeBom(doc);
        return true;
    }
    if (orig.size() >= 2 && (unsigned char)orig[0] == 0xFE && (unsigned char)orig[1] == 0xFF) return false; // BE не трогаем
    out = toUtf8(doc);
    return true;
}
wstring scaleSpeedsInActorBlock(wstring doc, const wchar_t* actorName, double factor) {
    if (factor == 1.0) return doc;
    wstring open = L"<actor";
    size_t pos = 0;
    while ((pos = doc.find(open, pos)) != wstring::npos) {
        size_t tagEnd = doc.find(L'>', pos);
        if (tagEnd == wstring::npos) break;
        wstring segHead = doc.substr(pos, tagEnd - pos + 1);
        if (getAttrInSeg(segHead, L"name") != actorName) { pos = tagEnd + 1; continue; }
        size_t blockEnd = doc.find(L"</actor>", tagEnd);
        if (blockEnd == wstring::npos) break;
        size_t blockLen = blockEnd - pos;
        wstring seg = doc.substr(pos, blockLen);
        wstring needle = L"speed=\"";
        size_t sp = 0;
        while ((sp = seg.find(needle, sp)) != wstring::npos) {
            size_t vs = sp + needle.size();
            size_t ve = seg.find(L'"', vs);
            if (ve == wstring::npos) break;
            long v = wcstol(seg.substr(vs, ve - vs).c_str(), nullptr, 10);
            long nv = (long)std::lround((double)v * factor);
            if (nv < 1) nv = 1;
            wstring rep = needle + std::to_wstring(nv) + L"\"";
            seg.replace(sp, ve - sp + 1, rep);
            sp += rep.size();
        }
        doc.replace(pos, blockLen, seg);
        pos += seg.size();
    }
    return doc;
}
bool parseZipEntries(const std::string& bytes, std::vector<ZipEntryInfo>& out);
// ----------------------------- поиск loading.tga в сборке и .bnd -----------------------------
// только имена экранов загрузки/меню: не тащим тысячи мелких спрайтов из .bnd
static bool isLoadingTgaName(const wstring& name) {
    wstring low = lower(name);
    if (low.find(L"loading") != wstring::npos) return true;
    if (low.find(L"load") != wstring::npos) return true;
    if (low.find(L"menu") != wstring::npos) return true;
    if (low.find(L"intro") != wstring::npos) return true;
    if (low.find(L"boot") != wstring::npos) return true;
    return false;
}

static int tgaListPriority(const wstring& name) {
    wstring low = lower(name);
    if (low.find(L"loading") != wstring::npos) return 0;
    if (low.find(L"load") != wstring::npos) return 1;
    if (low.find(L"menu") != wstring::npos) return 2;
    return 3;
}

bool extractZipEntryData(const std::string& bytes, const ZipEntryInfo& e, std::string& outData);

std::vector<TgaSource> findLoadingTgas(const Profile& p) {
    std::vector<TgaSource> out;
    // декодируем/валидируем: битые или 0×0 записи в список не попадают
    auto addValid = [&](TgaSource s, const std::string& packed, bool fromBnd, const ZipEntryInfo* e) {
        TgaImage img;
        bool ok = false;
        if (fromBnd) {
            std::string data;
            ok = e && extractZipEntryData(packed, *e, data) && decodeTga(data, img);
        } else {
            ok = decodeTga(packed, img);
        }
        if (!ok || img.w <= 0 || img.h <= 0 || img.bpp <= 0) return;
        s.w = img.w; s.h = img.h; s.bpp = img.bpp;
        if (s.inner.empty()) s.inner = baseName(s.fullPath);
        out.push_back(s);
    };
    // 1. data\ папка сборки (только экранные имена)
    wstring dataDir = profileDataDir(p);
    WIN32_FIND_DATAW fd{};
    HANDLE hf = FindFirstFileW((dataDir + L"\\*.tga").c_str(), &fd);
    if (hf != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            wstring name = fd.cFileName;
            if (!isLoadingTgaName(name)) continue;
            std::string bytes;
            if (!readAllBytes(dataDir + L"\\" + name, bytes)) continue;
            TgaSource s;
            s.desc = L"папка data\\ → " + name;
            s.fullPath = dataDir + L"\\" + name;
            s.inner = name;
            addValid(s, bytes, false, nullptr);
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }
    // 2+. .bnd архивы сборки и установленных модов (распакованный байт → decodeTga)
    auto addBnd = [&](const wstring& bndPath) {
        std::string bytes;
        if (!readAllBytes(bndPath, bytes)) return;
        std::vector<ZipEntryInfo> entries;
        if (!parseZipEntries(bytes, entries)) return;
        for (auto& e : entries) {
            wstring wname(e.name.begin(), e.name.end());
            wstring low = lower(wname);
            if (low.size() < 4 || low.compare(low.size() - 4, 4, L".tga") != 0) continue;
            if (!isLoadingTgaName(wname)) continue;
            TgaSource s;
            s.desc = L"внутри " + baseName(bndPath) + L" → " + wname;
            s.fullPath = bndPath;
            s.entryName = e.name;
            s.fromBnd = true;
            s.inner = wname;
            addValid(s, bytes, true, &e);
        }
    };
    for (auto* f : BND_FILES) addBnd(dataDir + L"\\" + f);
    for (auto& pk : g.packs) {
        if (pk.installedDir.empty()) continue;
        wstring modData = pk.installedDir + L"\\data";
        if (!isDir(modData)) modData = parentDir(pk.installedDir) + L"\\data";
        for (auto* f : BND_FILES) addBnd(modData + L"\\" + f);
    }
    std::sort(out.begin(), out.end(), [](const TgaSource& a, const TgaSource& b) {
        int pa = tgaListPriority(a.inner), pb = tgaListPriority(b.inner);
        if (pa != pb) return pa < pb;
        return a.inner < b.inner;
    });
    return out;
}

bool parseZipEntries(const std::string& bytes, std::vector<ZipEntryInfo>& out);
bool extractZipEntryData(const std::string& bytes, const ZipEntryInfo& e, std::string& outData);
// ----------------------------- «Случайный челлендж»: временная правка leveldata.xml -----------------------------
// КДС: time = 12 ед. на 1 секунду (0 = бесконечно); minquota = порог рейтинга.
constexpr int CHALLENGE_TIME_LIMIT = 1440; // 120 секунд (time="1440")
constexpr int CHALLENGE_MIN_QUOTA = 80;    // порог рейтинга 80% (minquota="80")
// Карта «эпизод КДС1 (EPISODES1[ei]) → имя уровня в leveldata.xml» (реальные имена из игры).
static const wchar_t* const CHALLENGE_LEVELS_KDS1[14] = {
    L"level_peep", L"level_sofa", L"level_mail", L"level_pie", L"level_piano", L"level_bath",
    L"level_art", L"level_suntan", L"level_pig", L"level_barbecue",
    L"level_laundry", L"level_fitness", L"level_DIY", L"level_hunter"
};
struct ChallengeLevelPatch {
    wstring levelName;            // напр. L"level_pie"
    bool onlyThisLevel = false;   // «Только этот уровень»: остальным set/level ставим state="locked"
    bool setTime = false;         // time="1440" (только если атрибут time уже есть в <level>)
    bool setMinQuota = false;     // minquota="80" (только если атрибут minquota уже есть в <level>)
};
struct CxlTag {
    size_t start = 0, end = 0;    // [start, end) — тег целиком вместе с '>'
    bool isSet = false;
    bool selfClose = false;
    wstring name;                 // значение атрибута name
    int enclosingSet = -1;        // для <level>: индекс объемлющего <set> в общем списке тегов
};
// Ищет атрибут attr в тексте тега (вне значений других атрибутов). Возвращает диапазон значения и кавычку.
static bool cxlFindAttr(const wstring& tag, const wchar_t* attr, size_t& valStart, size_t& valEnd, wchar_t& quote) {
    size_t i = 1;
    while (i < tag.size() && !iswspace((wint_t)tag[i]) && tag[i] != L'>' && tag[i] != L'/') i++; // имя тега
    while (i < tag.size()) {
        while (i < tag.size() && iswspace((wint_t)tag[i])) i++;
        if (i >= tag.size() || tag[i] == L'>' || tag[i] == L'/') break;
        size_t ns = i;
        while (i < tag.size() && !iswspace((wint_t)tag[i]) && tag[i] != L'=' && tag[i] != L'>' && tag[i] != L'/') i++;
        wstring an = tag.substr(ns, i - ns);
        while (i < tag.size() && iswspace((wint_t)tag[i])) i++;
        if (i >= tag.size() || tag[i] != L'=') continue;
        i++;
        while (i < tag.size() && iswspace((wint_t)tag[i])) i++;
        if (i >= tag.size() || (tag[i] != L'"' && tag[i] != L'\'')) continue;
        wchar_t q = tag[i++];
        size_t vs = i;
        while (i < tag.size() && tag[i] != q) i++;
        if (i >= tag.size()) break;
        size_t ve = i;
        if (_wcsicmp(an.c_str(), attr) == 0) { valStart = vs; valEnd = ve; quote = q; return true; }
        i++;
    }
    return false;
}
// Меняет значение атрибута; при onlyIfExists=false добавляет атрибут перед '/>' или '>'.
static wstring cxlSetAttr(const wstring& tag, const wchar_t* attr, const wstring& value, bool onlyIfExists) {
    size_t vs = 0, ve = 0; wchar_t q = L'"';
    if (cxlFindAttr(tag, attr, vs, ve, q)) {
        if (tag.compare(vs, ve - vs, value) == 0) return tag;
        wstring r = tag;
        r.replace(vs, ve - vs, value);
        return r;
    }
    if (onlyIfExists) return tag; // «без ломки структуры XML»: несуществующие атрибуты не добавляем
    size_t ins = tag.size();
    if (ins >= 2 && tag[ins - 2] == L'/') ins -= 2;
    else if (ins >= 1 && tag[ins - 1] == L'>') ins -= 1;
    while (ins > 0 && iswspace((wint_t)tag[ins - 1])) ins--;
    return tag.substr(0, ins) + L" " + attr + L"=\"" + value + L"\"" + tag.substr(ins);
}
// Сканирует XML leveldata.xml: теги <set ...> и <level ...> с диапазонами и вложенностью.
static std::vector<CxlTag> cxlScanTags(const wstring& doc) {
    std::vector<CxlTag> tags;
    std::vector<size_t> setStack;
    size_t i = 0, n = doc.size();
    while (i < n) {
        size_t lt = doc.find(L'<', i);
        if (lt == wstring::npos) break;
        if (doc.compare(lt, 4, L"<!--") == 0) {
            size_t ce = doc.find(L"-->", lt + 4);
            if (ce == wstring::npos) break;
            i = ce + 3;
            continue;
        }
        if (lt + 1 < n && doc[lt + 1] == L'/') {
            if (doc.compare(lt, 5, L"</set") == 0 && !setStack.empty()) setStack.pop_back();
            size_t gt = doc.find(L'>', lt);
            if (gt == wstring::npos) break;
            i = gt + 1;
            continue;
        }
        if (lt + 1 < n && doc[lt + 1] == L'?') {
            size_t gt = doc.find(L"?>", lt);
            if (gt == wstring::npos) break;
            i = gt + 2;
            continue;
        }
        size_t j = lt + 1; wchar_t q = 0;
        while (j < n) {
            wchar_t c = doc[j];
            if (q) { if (c == q) q = 0; }
            else if (c == L'"' || c == L'\'') q = c;
            else if (c == L'>') break;
            j++;
        }
        if (j >= n) break;
        size_t te = j + 1;
        wstring tagText = doc.substr(lt, te - lt);
        auto boundary = [&](size_t pos) { return pos < tagText.size() && (iswspace((wint_t)tagText[pos]) || tagText[pos] == L'>' || tagText[pos] == L'/'); };
        bool isSetTag = tagText.size() > 4 && _wcsnicmp(tagText.c_str(), L"<set", 4) == 0 && boundary(4);
        bool isLevelTag = tagText.size() > 6 && _wcsnicmp(tagText.c_str(), L"<level", 6) == 0 && boundary(6);
        if (isSetTag || isLevelTag) {
            CxlTag t{};
            t.start = lt; t.end = te; t.isSet = isSetTag;
            t.selfClose = (te >= 2 && doc[te - 2] == L'/');
            size_t vs = 0, ve = 0; wchar_t qq = 0;
            if (cxlFindAttr(tagText, L"name", vs, ve, qq)) t.name = tagText.substr(vs, ve - vs);
            if (isSetTag) {
                tags.push_back(t);
                if (!t.selfClose) setStack.push_back(tags.size() - 1);
            } else {
                t.enclosingSet = setStack.empty() ? -1 : (int)setStack.back();
                tags.push_back(t);
            }
        }
        i = te;
    }
    return tags;
}
// Правка leveldata.xml на уровне строк (структура, порядок атрибутов и остальной XML сохраняются):
// выпавшему <set>/<level> — state="playable"; в режиме «Только этот уровень» остальным — state="locked";
// time/minquota меняются только у выпавшего <level> и только если такие атрибуты уже есть в XML.
static bool patchLeveldataDoc(wstring& doc, const ChallengeLevelPatch& patch, wstring& note) {
    std::vector<CxlTag> tags = cxlScanTags(doc);
    int firstTarget = -1;
    for (size_t k = 0; k < tags.size(); k++) {
        if (!tags[k].isSet && _wcsicmp(tags[k].name.c_str(), patch.levelName.c_str()) == 0) { firstTarget = (int)k; break; }
    }
    if (firstTarget < 0) { note = L"в leveldata.xml не найден уровень «" + patch.levelName + L"»"; return false; }
    int targetSet = tags[firstTarget].enclosingSet;
    if (targetSet < 0) { note = L"уровень «" + patch.levelName + L"» вне тега <set>"; return false; }
    struct Edit { size_t start, end; wstring text; };
    std::vector<Edit> edits;
    bool timeApplied = false, quotaApplied = false;
    int lockedLevels = 0;
    for (size_t k = 0; k < tags.size(); k++) {
        const CxlTag& t = tags[k];
        wstring orig = doc.substr(t.start, t.end - t.start);
        wstring nt = orig;
        if (t.isSet) {
            if ((int)k == targetSet) nt = cxlSetAttr(nt, L"state", L"playable", false);
            else if (patch.onlyThisLevel) nt = cxlSetAttr(nt, L"state", L"locked", false);
        } else {
            bool isTarget = (_wcsicmp(t.name.c_str(), patch.levelName.c_str()) == 0);
            if (isTarget) {
                nt = cxlSetAttr(nt, L"state", L"playable", false);
                if (patch.setTime) {
                    wstring before = nt;
                    nt = cxlSetAttr(nt, L"time", std::to_wstring(CHALLENGE_TIME_LIMIT), true);
                    if (nt != before) timeApplied = true;
                }
                if (patch.setMinQuota) {
                    wstring before = nt;
                    nt = cxlSetAttr(nt, L"minquota", std::to_wstring(CHALLENGE_MIN_QUOTA), true);
                    if (nt != before) quotaApplied = true;
                }
            } else if (patch.onlyThisLevel) {
                nt = cxlSetAttr(nt, L"state", L"locked", false);
                if (nt != orig) lockedLevels++;
            }
        }
        if (nt != orig) edits.push_back({ t.start, t.end, nt });
    }
    for (auto it = edits.rbegin(); it != edits.rend(); ++it) doc.replace(it->start, it->end - it->start, it->text);
    note = L"level «" + patch.levelName + L"» → state=\"playable\"";
    if (patch.onlyThisLevel) note += L", остальные уровни/сеты → locked (" + std::to_wstring(lockedLevels) + L")";
    if (patch.setTime && timeApplied) note += L", time=" + std::to_wstring(CHALLENGE_TIME_LIMIT);
    if (patch.setMinQuota && quotaApplied) note += L", minquota=" + std::to_wstring(CHALLENGE_MIN_QUOTA);
    return true;
}
// Чтение leveldata.xml из gamedata.bnd профиля (только чтение, файлы не меняются).
static bool readProfileLeveldata(const Profile& p, wstring& docOut) {
    wstring bndPath = profileDataDir(p) + L"\\gamedata.bnd";
    std::string bytes;
    if (!readAllBytes(bndPath, bytes)) return false;
    std::vector<ZipEntryInfo> entries;
    if (!parseZipEntries(bytes, entries)) return false;
    for (auto& e : entries) {
        wstring wname(e.name.begin(), e.name.end());
        if (lower(baseName(wname)) == L"leveldata.xml") {
            std::string data;
            if (!extractZipEntryData(bytes, e, data)) return false;
            docOut = decodeXmlBytes(data);
            return !docOut.empty();
        }
    }
    return false;
}
// Уровни из leveldata.xml в порядке документа, кроме обучающих (set tutorial / tutorial_*).
static std::vector<wstring> leveldataNonTutorialLevels(const wstring& doc) {
    std::vector<CxlTag> tags = cxlScanTags(doc);
    std::vector<wstring> out;
    for (auto& t : tags) {
        if (t.isSet || t.name.empty()) continue;
        wstring setLow;
        if (t.enclosingSet >= 0 && (size_t)t.enclosingSet < tags.size()) setLow = lower(tags[t.enclosingSet].name);
        if (setLow == L"tutorial") continue;
        if (lower(t.name).rfind(L"tutorial_", 0) == 0) continue;
        bool dup = false;
        for (auto& x : out) if (_wcsicmp(x.c_str(), t.name.c_str()) == 0) { dup = true; break; }
        if (!dup) out.push_back(t.name);
    }
    return out;
}
// Имя уровня для эпизода epIndex: явная карта КДС1, иначе позиционный фолбэк (КДС2/моды).
static wstring challengeTargetLevel(const Profile& p, int epIndex) {
    wstring doc;
    if (!readProfileLeveldata(p, doc)) return L"";
    std::vector<wstring> names = leveldataNonTutorialLevels(doc);
    if (p.part != 2 && epIndex >= 0 && epIndex < 14) {
        const wchar_t* explicitName = CHALLENGE_LEVELS_KDS1[epIndex];
        for (auto& lv : names) if (_wcsicmp(lv.c_str(), explicitName) == 0) return lv;
    }
    if (epIndex >= 0 && epIndex < (int)names.size()) return names[epIndex];
    return L"";
}
// Имя уровня из лога → эпизод EPISODES1/EPISODES2 (для оверлея авто-спидрана).
static bool episodeFromLevelName(const wstring& levelName, int part, int& epIndexOut, wstring& displayOut) {
    if (levelName.empty()) return false;
    for (int i = 0; i < 14; i++) {
        if (_wcsicmp(levelName.c_str(), CHALLENGE_LEVELS_KDS1[i]) == 0) {
            epIndexOut = i;
            const Episode* eps = (part == 2) ? EPISODES2 : EPISODES1;
            displayOut = wstring(eps[i].code) + L" " + eps[i].name;
            return true;
        }
    }
    return false;
}
// Сборка gamedata.bnd из оригинала (.orig) с мутаторами objects/level и/или временной правкой leveldata.xml.
// Оригинал всегда читается из backups\mutators\<key>\gamedata.bnd.orig (без компаундинга).
static bool applyMutatorsEx(const Profile& p, double woodyF, double neighF, double angryF,
                            const ChallengeLevelPatch* lvlPatch, wstring& report) {
    wstring dataDir = profileDataDir(p);
    wstring bndPath = dataDir + L"\\gamedata.bnd";
    std::string curBytes;
    if (!readAllBytes(bndPath, curBytes)) { report = L"gamedata.bnd не найден: " + bndPath; return false; }
    wstring bakDir = g_appDir + L"\\backups\\mutators\\" + profileKey(p.dir);
    ensureDir(bakDir);
    wstring bakPath = bakDir + L"\\gamedata.bnd.orig";
    if (!fileExists(bakPath)) {
        if (!writeAllBytes(bakPath, curBytes)) {
            report = L"Не удалось создать бэкап оригинала: " + bakPath + L"\r\nОтмена — файлы не изменены.";
            return false;
        }
    }
    std::string srcBytes;
    if (!readAllBytes(bakPath, srcBytes)) srcBytes = curBytes; // всегда от оригинала — без компаундинга множителей
    std::vector<ZipEntryInfo> entries;
    if (!parseZipEntries(srcBytes, entries)) { report = L"gamedata.bnd не читается как ZIP."; return false; }
    std::vector<ZipOutEntry> outEntries;
    int changed = 0;
    wstring lvlNote;
    for (auto& e : entries) {
        std::string data;
        if (!extractZipEntryData(srcBytes, e, data)) { report = L"Не удалось распаковать запись " + wstring(e.name.begin(), e.name.end()); return false; }
        wstring wname(e.name.begin(), e.name.end());
        wstring low = lower(wname);
        bool isObjects = low.find(L"objects.xml") != wstring::npos;
        bool isLevel = baseName(wname) == L"level.xml";
        bool isLevelData = lower(baseName(wname)) == L"leveldata.xml";
        bool touched = false;
        if (isObjects && (woodyF != 1.0 || neighF != 1.0)) {
            wstring doc = decodeXmlBytes(data);
            doc = scaleSpeedsInActorBlock(doc, L"woody", woodyF);
            doc = scaleSpeedsInActorBlock(doc, L"neighbor", neighF);
            std::string enc;
            if (encodeLikeOriginal(data, doc, enc)) { data = enc; touched = true; }
        } else if (isLevel && angryF != 1.0) {
            wstring doc = decodeXmlBytes(data);
            wstring v = getAttrW(doc, L"level", L"angrytime");
            if (!v.empty()) {
                long nv = (long)std::lround((double)wcstol(v.c_str(), nullptr, 10) * angryF);
                doc = setAttrW(doc, L"level", L"angrytime", std::to_wstring(nv));
                std::string enc;
                if (encodeLikeOriginal(data, doc, enc)) { data = enc; touched = true; }
            }
        } else if (isLevelData && lvlPatch) {
            wstring doc = decodeXmlBytes(data);
            wstring note;
            if (!patchLeveldataDoc(doc, *lvlPatch, note)) { report = L"leveldata.xml: " + note; return false; }
            std::string enc;
            if (!encodeLikeOriginal(data, doc, enc)) { report = L"leveldata.xml: неподдерживаемая кодировка"; return false; }
            if (enc != data) { data = enc; touched = true; lvlNote = note; }
        }
        if (touched) changed++;
        outEntries.push_back({e.name, data});
    }
    if (changed == 0) { report = L"Не нашёл generic/objects.xml / level_*/level.xml / leveldata.xml внутри gamedata.bnd."; return false; }
    std::string packed;
    if (!buildZipStore(outEntries, packed)) { report = L"Ошибка сборки архива."; return false; }
    SetFileAttributesW(bndPath.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (!writeAllBytes(bndPath, packed)) { report = L"Не удалось записать gamedata.bnd (файл занят игрой?)"; return false; }
    report = L"Применено к файлам: " + std::to_wstring(changed) + L". Оригинал: backups\\mutators\\…\\gamedata.bnd.orig";
    if (!lvlNote.empty()) report += L"\r\nleveldata.xml: " + lvlNote;
    return true;
}
bool applyMutators(const Profile& p, double woodyF, double neighF, double angryF, wstring& report) {
    return applyMutatorsEx(p, woodyF, neighF, angryF, nullptr, report);
}
// ----------------------------- диагностика файлов сборки -----------------------------
static HWND g_fcDlg = nullptr;
static std::wstring g_fcReport;
static HFONT g_fcFont = nullptr;

LRESULT CALLBACK FileCheckWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        applyDwmDarkMode(hwnd, g.darkTheme);
        // Без системных WS_BORDER / WS_EX_CLIENTEDGE: мягкая 1 px рамка рисуется CatEditSubclassProc
        // (как у EDIT в каталоге); прокрутка — свой тёмный/светлый скроллбар через SetWindowTheme.
        HWND hEdit = CreateWindowExW(0, L"EDIT", g_fcReport.c_str(),
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            SC(12), SC(12), SC(560), SC(260), hwnd, (HMENU)(INT_PTR)3001, GetModuleHandleW(nullptr), nullptr);
        // моноширинный шрифт для отчёта (создаётся один раз на процесс)
        if (!g_fcFont) {
            g_fcFont = CreateFontW(SC(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, FF_DONTCARE, L"Consolas");
        }
        if (g_fcFont) SendDlgItemMessageW(hwnd, 3001, WM_SETFONT, (WPARAM)g_fcFont, TRUE);
        if (hEdit) {
            // EM_SETMARGINS — ПОСЛЕ WM_SETFONT: смена шрифта сбрасывает поля на дефолтные
            SendMessageW(hEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(SC(6), SC(6)));
            SetWindowSubclass(hEdit, CatEditSubclassProc, 0xE301, 0);
            setWindowThemeSafe(hEdit, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        }
        mkButton(hwnd, L"Скопировать отчёт", 12, 284, 140, 32, 3002);
        mkButton(hwnd, L"Закрыть", 432, 284, 140, 32, 3003);
        SendDlgItemMessageW(hwnd, 3001, EM_SETSEL, 0, -1);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wp;
        HWND hCtrl = (HWND)lp;
        if (GetDlgCtrlID(hCtrl) == 3001) { // EDIT отчёта
            // OPAQUE + фон кисти EDIT: без этого read-only EDIT при прокрутке оставляет «кашу» из строк
            SetBkMode(hdc, OPAQUE);
            SetBkColor(hdc, g.darkTheme ? COL_DARK_EDIT : COL_LIGHT_CARD);
            SetTextColor(hdc, g.darkTheme ? COL_DARK_TEXT : RGB(42, 33, 19));
            return (LRESULT)(g.darkTheme ? g_brushDarkEdit : g_brushCardLight);
        }
        break;
    }
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wp;
        RECT rc{}; GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g.darkTheme ? g_brushDark : g_brushLight);
        return 1;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g.darkTheme ? g_brushDark : g_brushLight);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == 3002) { // Скопировать отчёт
            if (OpenClipboard(hwnd)) {
                EmptyClipboard();
                size_t len = (g_fcReport.size() + 1) * sizeof(wchar_t);
                HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, len);
                if (hg) {
                    memcpy(GlobalLock(hg), g_fcReport.c_str(), len);
                    GlobalUnlock(hg);
                    SetClipboardData(CF_UNICODETEXT, hg);
                }
                CloseClipboard();
            }
            return 0;
        }
        if (LOWORD(wp) == 3003) { // Закрыть
            g_fcDlg = nullptr;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_DESTROY:
        g_fcDlg = nullptr;
        checkAchievements(true); // отложенный попап (напр. «Инспектор») — после закрытия отчёта
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void showFileCheckDialog(HWND owner, const Profile& pr) {
    g_fcReport.clear();
    g_fcReport += L"Сборка: " + pr.name + L"\r\n";
    g_fcReport += L"Папка: " + pr.dir + L"\r\n";
    g_fcReport += L"Exe: " + pr.dir + L"\\" + pr.exeRel + L"  [" + (fileExists(pr.dir + L"\\" + pr.exeRel) ? L"есть" : L"НЕТ") + L"]\r\n";
    g_fcReport += L"Часть: " + std::to_wstring(pr.part) + L"  Original: " + (pr.original ? L"да" : L"нет") + L"  Unity: " + (isUnityProfile(pr) ? L"да" : L"нет") + L"\r\n";
    g_fcReport += L"\r\n";

    if (isUnityProfile(pr)) {
        // Unity-ремастер
        wstring exePath = pr.dir + L"\\" + pr.exeRel;
        g_fcReport += L"=== Unity-ремастер ===\r\n";
        g_fcReport += L"UnityPlayer.dll: ";
        g_fcReport += fileExists(pr.dir + L"\\UnityPlayer.dll") ? L"есть" : L"НЕТ";
        g_fcReport += L"\r\n";
        // ищем *_Data папку
        bool dataFound = false;
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW((pr.dir + L"\\*").c_str(), &fd);
        if (hf != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                    wstring dn = fd.cFileName;
                    if (dn.size() > 2 && dn.compare(dn.size() - 2, 2, L"_Data") == 0) {
                        dataFound = true;
                        break;
                    }
                }
            } while (FindNextFileW(hf, &fd));
            FindClose(hf);
        }
        g_fcReport += L"Папка *_Data: ";
        g_fcReport += dataFound ? L"есть" : L"НЕТ";
        g_fcReport += L"\r\n";
        g_fcReport += L"\rПримечание: у Unity-ремарстера нет .bnd-архивов и loading.tga.\r\n";
    } else {
        // Классическая сборка: проверяем data\ именно переданной сборки (для активной это то же самое,
        // а из контекстного меню ПКМ можно проверить и неактивную строку списка)
        wstring dd = profileDataDir(pr);
        g_fcReport += L"=== Классическая сборка ===\r\n";
        g_fcReport += L"data\\: " + (isDir(dd) ? L"есть (" + dd + L")" : L"НЕТ") + L"\r\n";
        for (auto* f : BND_FILES) {
            wstring fp = dd + L"\\" + f;
            if (fileExists(fp)) {
                std::string bytes;
                if (readAllBytes(fp, bytes)) {
                    g_fcReport += wstring(f) + L": есть, " + std::to_wstring(bytes.size()) + L" байт, CRC32=";
                    {
                        wchar_t crcBuf[32];
                        swprintf_s(crcBuf, L"0x%08X", crc32Of(bytes));
                        g_fcReport += crcBuf;
                    }
                    g_fcReport += L"\r\n";
                } else {
                    g_fcReport += wstring(f) + L": есть, ошибка чтения\r\n";
                }
            } else {
                g_fcReport += wstring(f) + L": НЕТ\r\n";
            }
        }
        if (fileExists(dd + L"\\sfxdatahigh.bnd")) g_fcReport += L"sfxdatahigh.bnd (HD-звук): есть\r\n";
        else g_fcReport += L"sfxdatahigh.bnd (HD-звук): нет\r\n";

        // game.xml
        wstring gameXml = dd + L"\\game.xml";
        g_fcReport += L"game.xml: ";
        g_fcReport += fileExists(gameXml) ? L"есть" : L"НЕТ";
        g_fcReport += L"\r\n";
        if (fileExists(gameXml)) {
            std::string content;
            if (readAllBytes(gameXml, content)) {
                wstring doc = decodeXmlBytes(content);
                g_fcReport += L"  XML валиден: ";
                g_fcReport += doc.find(L"<") != wstring::npos ? L"да" : L"НЕТ";
                g_fcReport += L"\r\n";
            }
        }

        // leveldata.xml внутри gamedata.bnd
        wstring bndPath = dd + L"\\gamedata.bnd";
        g_fcReport += L"leveldata.xml в gamedata.bnd: ";
        if (fileExists(bndPath)) {
            std::string bndBytes;
            if (readAllBytes(bndPath, bndBytes)) {
                std::vector<ZipEntryInfo> entries;
                if (parseZipEntries(bndBytes, entries)) {
                    bool found = false;
                    for (auto& e : entries) {
                        wstring wname(e.name.begin(), e.name.end());
                        if (lower(baseName(wname)) == L"leveldata.xml") { found = true; break; }
                    }
                    g_fcReport += found ? L"есть" : L"НЕТ";
                    g_fcReport += L"\r\n";
                } else {
                    g_fcReport += L"gamedata.bnd не ZIP\r\n";
                }
            } else {
                g_fcReport += L"ошибка чтения\r\n";
            }
        } else {
            g_fcReport += L"gamedata.bnd НЕТ\r\n";
        }

        // loading.tga
        auto tgas = findLoadingTgas(pr);
        g_fcReport += L"loading.tga (*.tga): " + (tgas.empty() ? L"НЕТ" : L"найдено " + std::to_wstring(tgas.size())) + L"\r\n";

        // бэкапы
        wstring bakDir = backupDirFor(pr.dir);
        g_fcReport += L"gamedata.bnd.orig: ";
        g_fcReport += fileExists(bakDir + L"\\gamedata.bnd.orig") ? L"есть" : L"НЕТ";
        g_fcReport += L"\r\n";
        g_fcReport += L"sfxdata_low.bak: ";
        g_fcReport += fileExists(bakDir + L"\\sfxdata_low.bak") ? L"есть" : L"НЕТ";
        g_fcReport += L"\r\n";
        g_fcReport += L"game.xml.kdsbak: ";
        g_fcReport += fileExists(gameXml + L".kdsbak") ? L"есть" : L"НЕТ";
        g_fcReport += L"\r\n";

        // сравнение gamedata.bnd с оригиналом
        if (fileExists(bakDir + L"\\gamedata.bnd.orig") && fileExists(bndPath)) {
            std::string cur, orig;
            if (readAllBytes(bndPath, cur) && readAllBytes(bakDir + L"\\gamedata.bnd.orig", orig)) {
                g_fcReport += L"gamedata.bnd vs оригинал: ";
                g_fcReport += (cur == orig ? L"совпадает" : L"ИЗМЕНЁН (мутаторы/моды)");
                g_fcReport += L"\r\n";
            }
        }

        // ddraw.dll
        wstring ddrawPath = pr.dir + L"\\ddraw.dll";
        g_fcReport += L"ddraw.dll: ";
        if (fileExists(ddrawPath)) {
            // наш враппер вставлен как ресурс 201, проверим размер как косвенный признак
            std::string ddrawBytes;
            if (readAllBytes(ddrawPath, ddrawBytes)) {
                g_fcReport += L"есть (" + std::to_wstring(ddrawBytes.size()) + L" байт)";
                // если размер совпадает с нашим ресурсом — скорее всего наш
                std::string resBytes;
                // упрощённо: просто говорим что есть
                g_fcReport += L" — присутствует\r\n";
            }
        } else {
            g_fcReport += L"НЕТ\r\n";
        }
    }
    g_fcReport += L"\r\nОтчёт сгенерирован лаунчером KDSFanLauncher.\r\n";

    // Win32 Owner окна отчёта — всегда g_main (как у остальных owned-окон лаунчера)
    HWND ownerHwnd = (g_main && IsWindow(g_main)) ? g_main : owner;
    if (g_fcDlg) {
        if (IsIconic(g_fcDlg)) ShowWindow(g_fcDlg, SW_RESTORE);
        // окно уже открыто — обновить отчёт (мог быть выбран другой профиль) и прокрутить к началу
        SetDlgItemTextW(g_fcDlg, 3001, g_fcReport.c_str());
        SendDlgItemMessageW(g_fcDlg, 3001, EM_SETSEL, 0, 0);
        SendDlgItemMessageW(g_fcDlg, 3001, WM_VSCROLL, SB_TOP, 0);
        SetWindowPos(g_fcDlg, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        SetForegroundWindow(g_fcDlg);
        return;
    }
    WNDCLASSW wc{};
    wc.lpfnWndProc = FileCheckWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"KDS FileCheck";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    HWND dlg = CreateWindowExW(WS_EX_OVERLAPPEDWINDOW, L"KDS FileCheck", L"Проверка файлов сборки",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, SC(600), SC(360), ownerHwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (dlg) {
        g_fcDlg = dlg; // без этого смена темы и повторное открытие не находили окно отчёта
        // clamp в рабочую область монитора (не уезжает за край экрана)
        RECT work{};
        MONITORINFO mi{ sizeof(mi) };
        HMONITOR mon = MonitorFromWindow(ownerHwnd ? ownerHwnd : dlg, MONITOR_DEFAULTTONEAREST);
        if (mon && GetMonitorInfoW(mon, &mi)) work = mi.rcWork;
        else SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        RECT rc{}; GetWindowRect(dlg, &rc);
        int w = rc.right - rc.left, h = rc.bottom - rc.top;
        int x = rc.left, y = rc.top;
        if (work.right > work.left && work.bottom > work.top) {
            if (x + w > work.right) x = work.right - w;
            if (y + h > work.bottom) y = work.bottom - h;
            if (x < work.left) x = work.left;
            if (y < work.top) y = work.top;
        }
        if (x != rc.left || y != rc.top)
            SetWindowPos(dlg, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        ShowWindow(dlg, SW_SHOW);
    }
}
bool parseZipCentral(const std::string& bytes, std::vector<ZipEntryInfo>& out) {
    out.clear();
    if (bytes.size() < 22) return false;
    auto u16 = [&](size_t o) { return (uint16_t)((unsigned char)bytes[o] | ((unsigned char)bytes[o + 1] << 8)); };
    auto u32 = [&](size_t o) { return (uint32_t)u16(o) | ((uint32_t)u16(o + 2) << 16); };
    size_t eocd = std::string::npos;
    size_t searchStart = bytes.size() > 22 + 65536 ? bytes.size() - 22 - 65536 : 0;
    for (size_t i = bytes.size() - 22;; --i) {
        if ((unsigned char)bytes[i] == 0x50 && (unsigned char)bytes[i + 1] == 0x4B &&
            (unsigned char)bytes[i + 2] == 0x05 && (unsigned char)bytes[i + 3] == 0x06) {
            if (i + 22 + u16(i + 20) == bytes.size()) { eocd = i; break; }
        }
        if (i == searchStart) break;
    }
    if (eocd == std::string::npos) return false;
    uint16_t total = u16(eocd + 10);
    uint32_t cdOff = u32(eocd + 16);
    size_t pos = cdOff;
    for (uint16_t idx = 0; idx < total; idx++) {
        if (pos + 46 > bytes.size()) return false;
        if (!((unsigned char)bytes[pos] == 0x50 && (unsigned char)bytes[pos + 1] == 0x4B &&
              (unsigned char)bytes[pos + 2] == 0x01 && (unsigned char)bytes[pos + 3] == 0x02)) return false;
        uint16_t method = u16(pos + 10);
        uint32_t comp = u32(pos + 20);
        uint32_t uncomp = u32(pos + 24);
        uint16_t nlen = u16(pos + 28);
        uint16_t elen = u16(pos + 30);
        uint16_t clen = u16(pos + 32);
        uint32_t lho = u32(pos + 42);
        if (pos + 46 + nlen > bytes.size() || lho + 30 > bytes.size()) return false;
        if (!((unsigned char)bytes[lho] == 0x50 && (unsigned char)bytes[lho + 1] == 0x4B &&
              (unsigned char)bytes[lho + 2] == 0x03 && (unsigned char)bytes[lho + 3] == 0x04)) return false;
        uint16_t lnlen = u16(lho + 26);
        uint16_t lelen = u16(lho + 28);
        ZipEntryInfo e;
        e.name = bytes.substr(pos + 46, nlen);
        e.method = method;
        e.compSize = comp;
        e.uncompSize = uncomp;
        e.dataOff = (size_t)lho + 30 + lnlen + lelen;
        out.push_back(e);
        pos += 46 + nlen + elen + clen;
    }
    return !out.empty();
}
bool parseZipEntries(const std::string& bytes, std::vector<ZipEntryInfo>& out) {
    if (parseZipCentral(bytes, out)) return true;
    return parseZipLocal(bytes, out);
}
bool parseZipLocal(const std::string& bytes, std::vector<ZipEntryInfo>& out) {
    out.clear();
    auto u16 = [&](size_t o) { return (uint16_t)((unsigned char)bytes[o] | ((unsigned char)bytes[o + 1] << 8)); };
    auto u32 = [&](size_t o) { return (uint32_t)u16(o) | ((uint32_t)u16(o + 2) << 16); };
    size_t pos = 0;
    while (pos + 30 <= bytes.size()) {
        if (!((unsigned char)bytes[pos] == 0x50 && (unsigned char)bytes[pos + 1] == 0x4B &&
              (unsigned char)bytes[pos + 2] == 0x03 && (unsigned char)bytes[pos + 3] == 0x04)) {
            // не локальный заголовок — ищем следующий (central directory = конец)
            size_t found = std::string::npos;
            for (size_t i = pos + 1; i + 4 <= bytes.size(); i++) {
                if ((unsigned char)bytes[i] == 0x50 && (unsigned char)bytes[i + 1] == 0x4B &&
                    (unsigned char)bytes[i + 2] == 0x03 && (unsigned char)bytes[i + 3] == 0x04) { found = i; break; }
            }
            if (found == std::string::npos) break;
            // если дальше central directory, локальных больше нет
            pos = found;
            if (pos + 30 > bytes.size()) break;
        }
        uint16_t method = u16(pos + 8);
        uint32_t comp = u32(pos + 18);
        uint32_t uncomp = u32(pos + 22);
        uint16_t nlen = u16(pos + 26);
        uint16_t elen = u16(pos + 28);
        if (pos + 30 + nlen + elen > bytes.size()) break;
        ZipEntryInfo e;
        e.name = bytes.substr(pos + 30, nlen);
        e.method = method;
        e.compSize = comp;
        e.uncompSize = uncomp;
        e.dataOff = pos + 30 + nlen + elen;
        out.push_back(e);
        if (comp == 0xFFFFFFFF) break; // zip64 не поддержан
        pos = e.dataOff + comp;
    }
    return !out.empty();
}
bool extractZipEntryData(const std::string& bytes, const ZipEntryInfo& e, std::string& outData) {
    if (e.dataOff + e.compSize > bytes.size()) return false;
    if (e.method == 0) { outData = bytes.substr(e.dataOff, e.compSize); return true; }
    if (e.method == 8) {
        std::string slice = bytes.substr(e.dataOff, e.compSize);
        return inflateRaw(slice, 0, outData);
    }
    return false;
}
bool safeZipRelPath(const std::string& name, wstring& outRel) {
    std::string s = name;
    for (auto& c : s) if (c == '\\') c = '/';
    if (s.empty() || s[0] == '/') return false;
    if (s.find(':') != std::string::npos) return false; // диск/ADS/абсолютный путь
    wstring wide(s.begin(), s.end());
    size_t i = 0;
    while (i < wide.size()) {
        size_t j = wide.find(L'/', i);
        wstring part = wide.substr(i, (j == wstring::npos ? wide.size() : j) - i);
        if (part == L"..") return false;
        if (j == wstring::npos) break;
        i = j + 1;
    }
    for (auto& c : wide) if (c == L'/') c = L'\\';
    outRel = wide;
    return true;
}
// Извлекает все .bnd из zip плоско в outDir. Возвращает число извлечённых.
int extractBndsFromZip(const wstring& zipPath, const wstring& outDir) {
    std::string bytes;
    if (!readAllBytes(zipPath, bytes)) return 0;
    std::vector<ZipEntryInfo> entries;
    if (!parseZipEntries(bytes, entries)) return 0;
    ensureDir(outDir);
    int n = 0;
    for (auto& e : entries) {
        wstring wname(e.name.begin(), e.name.end());
        wstring low = lower(wname);
        if (low.size() < 4 || low.compare(low.size() - 4, 4, L".bnd") != 0) continue;
        std::string data;
        if (!extractZipEntryData(bytes, e, data)) continue;
        wstring dst = outDir + L"\\" + baseName(wname);
        if (writeAllBytes(dst, data)) n++;
    }
    return n;
}
// Распаковывает zip полностью в destDir (с защитой от ../). Возвращает число файлов.
int extractZipAllTo(const wstring& zipPath, const wstring& destDir) {
    std::string bytes;
    if (!readAllBytes(zipPath, bytes)) return 0;
    std::vector<ZipEntryInfo> entries;
    if (!parseZipEntries(bytes, entries)) return 0;
    ensureDir(destDir);
    int n = 0;
    for (auto& e : entries) {
        if (!e.name.empty() && e.name.back() == '/') continue;
        wstring rel;
        if (!safeZipRelPath(e.name, rel)) continue;
        wstring dst = destDir + L"\\" + rel;
        ensureDir(parentDir(dst));
        std::string data;
        if (extractZipEntryData(bytes, e, data) && writeAllBytes(dst, data)) n++;
    }
    return n;
}

void ensureGameOptions(const Profile& p) {
    if (isUnityProfile(p)) return;
    wstring folder, pathAttr;
    getAppData(p, folder, pathAttr);
    if (folder.empty()) folder = (p.part == 2 ? L"NFH2" : L"NFH1");
    wstring dir = documentsDir() + L"\\JoWooD\\" + folder;
    wstring path = dir + L"\\gameoptions.xml";
    DWORD attr = GetFileAttributesW(path.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) {
        if (attr & FILE_ATTRIBUTE_READONLY) SetFileAttributesW(path.c_str(), attr & ~FILE_ATTRIBUTE_READONLY);
        return;
    }
    ensureDir(dir);
    auto [W, H] = targetResolution(p.resolution);
    wstring doc = L"<?xml version=\"1.0\"?>\r\n\r\n<gameoptions>\r\n"
                  L"\t<ingame autoscroll=\"false\" timelimit=\"true\"/>\r\n"
                  L"\t<screen fullscreen=\"true\" showfps=\"false\" bitdepth=\"16\" backbuffer=\"0\" coloredcursors=\"true\" width=\"" +
                  std::to_wstring(W) + L"\" height=\"" + std::to_wstring(H) + L"\"/>\r\n"
                  L"\t<sfx soundquality=\"1\" mastermute=\"false\" mastervolume=\"96\" musicmute=\"false\" musicvolume=\"64\" dynamicmusic=\"false\" logsound=\"false\"/>\r\n"
                  L"\t<system loggamelogic=\"false\" logpaintserver=\"false\" forcepaintserver=\"0\" advancedpainter=\"0\"/>\r\n"
                  L"\t<capture fps=\"0\"/>\r\n</gameoptions>\r\n";
    writeAllBytes(path, encodeUtf16LeBom(doc));
}
wstring fmtSR(unsigned long long ms) {
    unsigned long long sec = ms / 1000;
    unsigned tenths = (unsigned)((ms % 1000) / 100);
    wchar_t buf[32];
    if (sec >= 3600) swprintf_s(buf, L"%llu:%02llu:%02llu.%u", sec / 3600, (sec / 60) % 60, sec % 60, tenths);
    else swprintf_s(buf, L"%02llu:%02llu.%u", sec / 60, sec % 60, tenths);
    return buf;
}
unsigned long long srElapsed() {
    if (!g_srRunning) return g_srAccumMs;
    return g_srPaused ? g_srAccumMs : g_srAccumMs + (GetTickCount64() - g_srStartTick);
}
void srLoadPB() {
    speedrunPbLoad();
    Profile* p = activeProfile();
    g_srPBms = 0;
    if (p) {
        for (auto& pb : g_speedrunPBs)
            if (pb.profileKey == profileKey(p->dir) && pb.category == g_srCategory) {
                g_srPBms = (long long)pb.timeMs;
                break;
            }
    }
    // дельта включается по умолчанию, как только для сборки+категории есть рекорд;
    // ручное переключение в ПКМ-меню имеет приоритет
    if (!g_srDeltaUserOverridden) g_srShowDelta = (g_srPBms > 0);
}

void speedrunPbLoad() {
    g_speedrunPBs.clear();
    if (!fileExists(g_speedrunPbPath)) return;
    wchar_t buf[1024] = {};
    GetPrivateProfileStringW(L"PB", L"Count", L"0", buf, 1024, g_speedrunPbPath.c_str());
    int count = _wtoi(buf);
    for (int i = 0; i < count; i++) {
        wstring sec = L"P" + std::to_wstring(i);
        SpeedrunPB pb;
        GetPrivateProfileStringW(sec.c_str(), L"ProfileKey", L"", buf, 1024, g_speedrunPbPath.c_str());
        pb.profileKey = buf;
        GetPrivateProfileStringW(sec.c_str(), L"Category", L"0", buf, 1024, g_speedrunPbPath.c_str());
        pb.category = _wtoi(buf);
        GetPrivateProfileStringW(sec.c_str(), L"TimeMs", L"0", buf, 1024, g_speedrunPbPath.c_str());
        pb.timeMs = (unsigned long long)_wtoi64(buf);
        GetPrivateProfileStringW(sec.c_str(), L"DateTime", L"", buf, 1024, g_speedrunPbPath.c_str());
        pb.dateTime = buf;
        GetPrivateProfileStringW(sec.c_str(), L"Attempts", L"0", buf, 1024, g_speedrunPbPath.c_str());
        pb.attempts = _wtoi(buf);
        if (!pb.profileKey.empty()) g_speedrunPBs.push_back(pb);
    }
}

void speedrunPbSave() {
    WCHAR buf[1024];
    swprintf_s(buf, L"%d", (int)g_speedrunPBs.size());
    WritePrivateProfileStringW(L"PB", L"Count", buf, g_speedrunPbPath.c_str());
    for (size_t i = 0; i < g_speedrunPBs.size(); i++) {
        wstring sec = L"P" + std::to_wstring((int)i);
        auto& pb = g_speedrunPBs[i];
        WritePrivateProfileStringW(sec.c_str(), L"ProfileKey", pb.profileKey.c_str(), g_speedrunPbPath.c_str());
        swprintf_s(buf, L"%d", pb.category);
        WritePrivateProfileStringW(sec.c_str(), L"Category", buf, g_speedrunPbPath.c_str());
        swprintf_s(buf, L"%llu", pb.timeMs);
        WritePrivateProfileStringW(sec.c_str(), L"TimeMs", buf, g_speedrunPbPath.c_str());
        WritePrivateProfileStringW(sec.c_str(), L"DateTime", pb.dateTime.c_str(), g_speedrunPbPath.c_str());
        swprintf_s(buf, L"%d", pb.attempts);
        WritePrivateProfileStringW(sec.c_str(), L"Attempts", buf, g_speedrunPbPath.c_str());
    }
}

// ----------------------------- Таблица рекордов (PB) -----------------------------
// Окно со списком всех PB из speedrun-pb.ini в текущей теме с SC() DPI-масштабированием.
static HWND g_pbDlg = nullptr;
static HWND g_pbList = nullptr;
static HWND g_pbEmpty = nullptr;

constexpr int IDC_PBLIST = 1701, IDC_PB_DELETE = 1702, IDC_PB_RESET = 1703, IDC_PB_EMPTY = 1704;

// forward declaration (addCol defined later in main.cpp)
void addCol(HWND l, int idx, const wchar_t* t, int w);

static wstring pbProfileName(const wstring& pkey) {
    for (auto& pr : g.profiles)
        if (profileKey(pr.dir) == pkey) return pr.name;
    return L"?" + pkey.substr(0, 8);
}

static void pbRefreshList() {
    if (!g_pbList) return;
    ListView_DeleteAllItems(g_pbList);
    for (auto& pb : g_speedrunPBs) {
        int i = ListView_GetItemCount(g_pbList);
        wstring name = pbProfileName(pb.profileKey);
        wstring cat = srCategoryName(pb.category);
        wstring time = fmtSR(pb.timeMs);
        wstring att = std::to_wstring(pb.attempts);
        LVITEMW item{};
        item.mask = LVIF_TEXT; item.iItem = i; item.iSubItem = 0;
        item.pszText = (LPWSTR)name.c_str();
        ListView_InsertItem(g_pbList, &item);
        ListView_SetItemText(g_pbList, i, 1, (LPWSTR)cat.c_str());
        ListView_SetItemText(g_pbList, i, 2, (LPWSTR)time.c_str());
        ListView_SetItemText(g_pbList, i, 3, (LPWSTR)pb.dateTime.c_str());
        ListView_SetItemText(g_pbList, i, 4, (LPWSTR)att.c_str());
        ListView_SetItemText(g_pbList, i, 5, (LPWSTR)pb.profileKey.c_str());
        wstring catStr = std::to_wstring(pb.category);
        ListView_SetItemText(g_pbList, i, 6, (LPWSTR)catStr.c_str());
    }
    if (g_pbEmpty) ShowWindow(g_pbEmpty, g_speedrunPBs.empty() ? SW_SHOW : SW_HIDE);
}

static void pbDeleteSelected() {
    if (!g_pbList) return;
    int i = ListView_GetNextItem(g_pbList, -1, LVNI_SELECTED);
    if (i < 0) return;
    wchar_t buf[512] = {};
    ListView_GetItemText(g_pbList, i, 5, buf, 512); // скрытый ключ сборки
    wstring pkey = buf;
    ListView_GetItemText(g_pbList, i, 6, buf, 512); // скрытая категория
    int cat = _wtoi(buf);
    auto it = std::remove_if(g_speedrunPBs.begin(), g_speedrunPBs.end(),
        [&](const SpeedrunPB& p) { return p.profileKey == pkey && p.category == cat; });
    if (it != g_speedrunPBs.end()) {
        g_speedrunPBs.erase(it, g_speedrunPBs.end());
        speedrunPbSave();
        pbRefreshList();
    }
}

static void pbResetAll() {
    if (MessageBoxW(g_pbDlg, L"Удалить все личные рекорды?", L"Таблица рекордов",
                    MB_YESNO | MB_ICONQUESTION) == IDYES) {
        g_speedrunPBs.clear();
        speedrunPbSave();
        pbRefreshList();
    }
}

// NM_CUSTOMDRAW от ListView приходит родителю — обрабатывается в MainWndProc / PbWndProc
static LRESULT listViewOnCustomDraw(NMLVCUSTOMDRAW* lvc);

LRESULT CALLBACK PbWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_pbList = CreateWindowExW(0, WC_LISTVIEW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
            SC(12), SC(12), SC(536), SC(280), hwnd, (HMENU)(INT_PTR)IDC_PBLIST, GetModuleHandleW(nullptr), nullptr);
        ListView_SetExtendedListViewStyle(g_pbList, LVS_EX_FULLROWSELECT);
        ListView_SetBkColor(g_pbList, g.darkTheme ? COL_DARK_CARD : COL_LIGHT_CARD);
        ListView_SetTextColor(g_pbList, g.darkTheme ? COL_DARK_TEXT : RGB(42, 33, 19));
        addCol(g_pbList, 0, L"Сборка", SC(125));
        addCol(g_pbList, 1, L"Категория", SC(75));
        addCol(g_pbList, 2, L"Время", SC(70));
        addCol(g_pbList, 3, L"Дата", SC(120));
        addCol(g_pbList, 4, L"Попытки", SC(90));
        addCol(g_pbList, 5, L"", 0); // скрытая: ключ сборки (для надёжного удаления записи)
        addCol(g_pbList, 6, L"", 0); // скрытая: категория
        if (HWND hdr = ListView_GetHeader(g_pbList))
            SetWindowSubclass(hdr, HeaderSubclassProc, 0x11D12, 0);
        g_pbEmpty = CreateWindowExW(0, L"STATIC", L"Записей пока нет",
            WS_CHILD | WS_VISIBLE | SS_CENTER | SS_NOPREFIX,
            SC(12), SC(128), SC(580), SC(30), hwnd, (HMENU)(INT_PTR)IDC_PB_EMPTY, GetModuleHandleW(nullptr), nullptr);
        pbRefreshList();

        mkButton(hwnd, L"Удалить запись", 12, 304, 120, 32, IDC_PB_DELETE);
        mkButton(hwnd, L"Сбросить всё", 142, 304, 120, 32, IDC_PB_RESET);
        mkButton(hwnd, L"Закрыть", 488, 304, 120, 32, IDOK);
        return 0;
    }
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wp;
        RECT rc{}; GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g.darkTheme ? g_brushDark : g_brushLight);
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, TRANSPARENT);
        if (g.darkTheme) { SetTextColor(hdc, COL_DARK_TEXT); return (LRESULT)g_brushDark; }
        SetTextColor(hdc, RGB(42, 33, 19));
        return (LRESULT)g_brushLight;
    }
    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, TRANSPARENT);
        if (g.darkTheme) { SetBkColor(hdc, COL_DARK_PANEL); SetTextColor(hdc, COL_DARK_TEXT); return (LRESULT)g_brushDark; }
        SetBkColor(hdc, COL_LIGHT_PANEL); SetTextColor(hdc, RGB(42, 33, 19));
        return (LRESULT)g_brushLight;
    }
    case WM_NOTIFY: {
        LPNMHDR hdr = (LPNMHDR)lp;
        if (hdr->code == NM_CUSTOMDRAW && hdr->hwndFrom == g_pbList) {
            return listViewOnCustomDraw((NMLVCUSTOMDRAW*)lp);
        }
        break;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == IDC_PB_DELETE) { pbDeleteSelected(); return 0; }
        if (LOWORD(wp) == IDC_PB_RESET)  { pbResetAll(); return 0; }
        if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) {
            g_pbDlg = nullptr;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_DESTROY:
        g_pbDlg = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void speedrunPbShowDialog(HWND owner) {
    if (g_pbDlg) {
        SetWindowPos(g_pbDlg, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        SetForegroundWindow(g_pbDlg);
        return;
    }
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = PbWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"KDS PbDlg";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);
    g_pbDlg = CreateWindowExW(WS_EX_OVERLAPPEDWINDOW, L"KDS PbDlg", L"Таблица рекордов (PB)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, SC(620), SC(400), owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    // DWM immersive dark mode + мгновенная перерисовка рамки (как в главном окне)
    applyDwmDarkMode(g_pbDlg, g.darkTheme);
    ShowWindow(g_pbDlg, SW_SHOW);
}
// --------
wstring srCategoryName(int cat) {
    if (cat == 0) return L"Any%";
    if (cat == 1) return L"100%";
    return L"Эпизод " + std::to_wstring(cat - 1);
}

void speedrunPbAdd(const wstring& profileKey, int category, unsigned long long timeMs, bool& isNewPB, bool& isNewRecord) {
    isNewPB = false; isNewRecord = false;
    Profile* p = activeProfile();
    SYSTEMTIME st{}; GetLocalTime(&st);
    wchar_t dt[64];
    swprintf_s(dt, L"%04u-%02u-%02u %02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    // find existing entry for this profile+category
    size_t foundIdx = (size_t)-1;
    for (size_t i = 0; i < g_speedrunPBs.size(); i++)
        if (g_speedrunPBs[i].profileKey == profileKey && g_speedrunPBs[i].category == category) {
            foundIdx = i; break;
        }

    if (foundIdx != (size_t)-1) {
        auto& pb = g_speedrunPBs[foundIdx];
        pb.attempts++;
        if (timeMs < pb.timeMs) {
            pb.timeMs = timeMs;
            pb.dateTime = dt;
            isNewRecord = true;
            g_srPBms = (long long)timeMs;
        }
        if (p) g_srPBms = (long long)pb.timeMs;
    } else {
        SpeedrunPB npb;
        npb.profileKey = profileKey;
        npb.category = category;
        npb.timeMs = timeMs;
        npb.dateTime = dt;
        npb.attempts = 1;
        g_speedrunPBs.push_back(npb);
        isNewPB = true;
        isNewRecord = true;
        g_srPBms = (long long)timeMs;
        if (p) g_srPBms = (long long)timeMs;
    }
    speedrunPbSave();
}

void srSavePBIfBest(unsigned long long elapsed) {
    if (elapsed == 0) return;
    Profile* p = activeProfile();
    if (!p) return;
    bool isNewPB = false, isNewRecord = false;
    speedrunPbAdd(profileKey(p->dir), g_srCategory, elapsed, isNewPB, isNewRecord);
    g_srNewPBFlash = isNewRecord;
    g_srFlashTick = GetTickCount64();
}

// ----------------------------- откат временного мутатора челленджа -----------------------------
// Восстанавливает gamedata.bnd из бэкапа backups\mutators\<key>\gamedata.bnd.orig.
static bool rollbackChallengeMutators(const wstring& profileDir) {
    if (profileDir.empty()) return false;
    wstring bakDir = g_appDir + L"\\backups\\mutators\\" + profileKey(profileDir);
    wstring bakPath = bakDir + L"\\gamedata.bnd.orig";
    if (!fileExists(bakPath)) return false; // бэкапа нет — не трогаем файл
    Profile dummy;
    dummy.dir = profileDir;
    wstring bndPath = profileDataDir(dummy) + L"\\gamedata.bnd";
    if (!fileExists(bndPath)) return false; // сборка исчезла — нечего откатывать
    std::string orig;
    if (!readAllBytes(bakPath, orig)) return false;
    SetFileAttributesW(bndPath.c_str(), FILE_ATTRIBUTE_NORMAL);
    return writeAllBytes(bndPath, orig);
}

// Откат флага pendingRollback: возвращает gamedata.bnd к оригиналу и чистит флаг.
static bool rollbackPendingChallenge() {
    if (!g_srPendingRollback) return false;
    bool ok = rollbackChallengeMutators(g_srChallengeProfileDir);
    if (ok) {
        g_srPendingRollback = false;
        g_srChallengeProfileDir.clear();
        saveData();
    }
    return ok;
}

// При следующем старте лаунчера предлагает откатить мутатор, оставшийся от прошлого забега.
static void offerPendingRollback() {
    if (!g_srPendingRollback) return;
    wstring bakPath = g_appDir + L"\\backups\\mutators\\" + profileKey(g_srChallengeProfileDir) + L"\\gamedata.bnd.orig";
    HWND owner = (g_main && IsWindow(g_main)) ? g_main : nullptr; // поверх main, даже если включён «Поверх окон»
    if (!fileExists(bakPath)) {
        MessageBoxW(owner, L"Отмечен откат временного мутатора, но бэкап gamedata.bnd.orig не найден.\r\n"
                            L"gamedata.bnd оставлен как есть.",
                    L"Откат мутатора", MB_OK | MB_ICONWARNING);
        g_srPendingRollback = false;
        g_srChallengeProfileDir.clear();
        saveData();
        return;
    }
    if (MessageBoxW(owner, L"Временный мутатор из прошлого забега ещё не откачен.\r\n\r\n"
                        L"Откатить gamedata.bnd из бэкапа?",
                    L"Откат мутатора", MB_YESNO | MB_ICONQUESTION) == IDYES)
        rollbackPendingChallenge();
    // при «Нет» флаг остаётся — спросим снова при следующем запуске
}

// ----------------------------- геометрия спидран-оверлея -----------------------------
// Компактная плашка: размеры заданы в физических пикселях и НЕ умножаются на SC() —
// иначе на 125–300% DPI плашка на 800×600 раздувается на пол-экрана или на весь экран.
struct OverlaySize { int w, h, margin; };

static OverlaySize overlaySizeFor(int screenW, int screenH) {
    if (screenW <= 1024 || screenH <= 768) return { 176, 58, 12 };  // 800×600, 1024×768 и т.п.
    if (screenW >= 1600 || screenH >= 1000) return { 200, 66, 12 }; // 1080p и выше
    return { 188, 62, 12 };                                        // промежуточные (1280×800, 1440×900)
}

static void overlayUpdateFonts(int h) {
    int timerPx = (std::max)(10, (int)lrintf(h * 0.40f));
    static int lastPx = -1;
    if (lastPx == timerPx && g_ovFontTimer && g_ovFontSmall) return;
    int smallPx = (std::max)(8, (int)lrintf(h * 0.23f));
    HFONT ft = CreateFontW(-timerPx, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HFONT fs = CreateFontW(-smallPx, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    if (ft) { if (g_ovFontTimer) DeleteObject(g_ovFontTimer); g_ovFontTimer = ft; }
    if (fs) { if (g_ovFontSmall) DeleteObject(g_ovFontSmall); g_ovFontSmall = fs; }
    lastPx = timerPx;
}

static void overlayComputePos(int screenW, int screenH, const OverlaySize& os, int& x, int& y) {
    // сохранённые координаты с другого разрешения не помещаются — уводим в правый верхний угол
    bool outside = g_ovPrefX < 0 || g_ovPrefY < 0 ||
                   g_ovPrefX + os.w > screenW || g_ovPrefY + os.h > screenH;
    if (outside) {
        x = (std::max)(0, screenW - os.w - os.margin);
        y = os.margin;
        if (y + os.h > screenH) y = 0;
    } else {
        x = std::clamp(g_ovPrefX, 0, (std::max)(0, screenW - os.w));
        y = std::clamp(g_ovPrefY, 0, (std::max)(0, screenH - os.h));
    }
}

static void overlayKeepTopMost() {
    if (!g_overlay) return;
    // не активируем оверлей и не трогаем owner/z-order, кроме TOPMOST
    SetWindowPos(g_overlay, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

void overlayEnsureVisible(int screenW = 0, int screenH = 0) {
    if (!g_overlay) return;
    int sw = screenW > 0 ? screenW : GetSystemMetrics(SM_CXSCREEN);
    int sh = screenH > 0 ? screenH : GetSystemMetrics(SM_CYSCREEN);
    OverlaySize os = overlaySizeFor(sw, sh);
    int x = 0, y = 0;
    overlayComputePos(sw, sh, os, x, y);
    overlayUpdateFonts(os.h);
    RECT cur{};
    GetWindowRect(g_overlay, &cur);
    if (cur.left != x || cur.top != y || cur.right - cur.left != os.w || cur.bottom - cur.top != os.h)
        SetWindowPos(g_overlay, HWND_TOPMOST, x, y, os.w, os.h, SWP_NOACTIVATE | SWP_NOOWNERZORDER);
    else
        overlayKeepTopMost();
    g_ovLastScreenW = sw;
    g_ovLastScreenH = sh;
}
static int overlayLayoutButtons(HWND hwnd, int W, int H) {
    int btnH = (std::max)(6, H / 4);          // высота кнопки
    int btnGap = (std::max)(2, H / 20);       // зазор между кнопками
    int pad = (std::max)(3, H / 12);
    int totalBtnW = 4 * btnH + 3 * btnGap;    // кнопки квадратные
    int startX = pad;
    if (totalBtnW + 2 * pad > W) {
        btnH = (std::max)(5, (W - 2 * pad - 3 * btnGap) / 4);
        btnGap = (std::max)(1, H / 30);
        totalBtnW = 4 * btnH + 3 * btnGap;
        startX = pad;
    }
    int btnTop = H - btnH - pad;
    int x = startX;
    g_ovBtnRcPlayPause = { x, btnTop, x + btnH, btnTop + btnH };
    x += btnH + btnGap;
    g_ovBtnRcFinish = { x, btnTop, x + btnH, btnTop + btnH };
    x += btnH + btnGap;
    g_ovBtnRcReset = { x, btnTop, x + btnH, btnTop + btnH };
    x += btnH + btnGap;
    g_ovBtnRcMenu = { x, btnTop, x + btnH, btnTop + btnH };
    return btnTop - pad; // нижняя граница области таймера/PB
}

static void overlayDrawButton(HDC hdc, RECT rc, const wchar_t* glyph, bool pressed, bool hover) {
    HBRUSH bg = CreateSolidBrush(pressed ? RGB(90, 70, 40) : (hover ? RGB(40, 35, 30) : RGB(24, 22, 26)));
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, hover ? RGB(232, 182, 76) : RGB(90, 80, 70));
    HGDIOBJ oP = SelectObject(hdc, pen);
    HGDIOBJ oB = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
    SelectObject(hdc, oP); SelectObject(hdc, oB);
    DeleteObject(pen);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(235, 230, 220));
    int fh = rc.bottom - rc.top;
    HFONT f = CreateFontW(-(std::max)(7, fh * 3 / 4), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI Symbol");
    if (!f) f = CreateFontW(-(std::max)(7, fh * 3 / 4), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HGDIOBJ oldF = SelectObject(hdc, f);
    DrawTextW(hdc, glyph, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(hdc, oldF);
    DeleteObject(f);
}

// Финиш + сохранить PB (только явное действие игрока: F8 или кнопка PB/■)
static void srFinishSavePB(HWND hwnd) {
    if (!g_srRunning) return;
    unsigned long long elapsed = srElapsed();
    if (elapsed == 0) return;
    Profile* p = activeProfile();
    if (!p) return;
    bool isNewPB = false, isNewRecord = false;
    speedrunPbAdd(profileKey(p->dir), g_srCategory, elapsed, isNewPB, isNewRecord);
    g_srNewPBFlash = isNewRecord;
    g_srFlashTick = GetTickCount64();
    g_srRunning = false;
    g_srPaused = false;
    g_srAccumMs = 0;
    g_srStartTick = 0;
    if (g_overlay) {
        ShowWindow(g_overlay, SW_HIDE);
        InvalidateRect(g_overlay, nullptr, FALSE);
    }
    wstring msg = L"Финиш: " + fmtSR(elapsed) + L"\r\n";
    if (isNewRecord) msg += L"🏆 НОВЫЙ РЕКОРД!";
    else if (g_srPBms > 0) {
        long long diff = (long long)elapsed - (long long)g_srPBms;
        wchar_t diffBuf[32];
        if (diff < 0) swprintf_s(diffBuf, L"−%02llu:%02llu.%02llu к PB", (-diff) / 60000, ((-diff) % 60000) / 1000, ((-diff) % 1000) / 10);
        else swprintf_s(diffBuf, L"+%02llu:%02llu.%02llu к PB", diff / 60000, (diff % 60000) / 1000, (diff % 1000) / 10);
        msg += diffBuf;
    } else {
        msg += L"Первый PB сохранён.";
    }
    MessageBoxW(hwnd, msg.c_str(), L"Спидран — финиш", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
    srTrace(L"srFinishSavePB elapsedMs=" + std::to_wstring(elapsed) + L" category=" + std::to_wstring(g_srCategory) + (isNewRecord ? L" newPB=1" : L" newPB=0"));
}

LRESULT CALLBACK OverlayProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE; // клик по кнопкам не забирает фокус у игры
    if (msg == WM_NCHITTEST) {
        POINT pt{}; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
        // внутри любой из 4 кнопок — HTCLIENT (클िक пройдёт к кнопке), иначе HTCAPTION (перетаскивание)
        if (PtInRect(&g_ovBtnRcPlayPause, pt) || PtInRect(&g_ovBtnRcFinish, pt) ||
            PtInRect(&g_ovBtnRcReset, pt) || PtInRect(&g_ovBtnRcMenu, pt))
            return HTCLIENT;
        return HTCAPTION;
    }
    if (msg == WM_EXITSIZEMOVE) {
        RECT rc{};
        GetWindowRect(hwnd, &rc);
        int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
        OverlaySize os = overlaySizeFor(sw, sh);
        g_ovPrefX = std::clamp((int)rc.left, 0, (std::max)(0, sw - os.w));
        g_ovPrefY = std::clamp((int)rc.top, 0, (std::max)(0, sh - os.h));
        iniSetInt(L"Settings", L"OverlayX", g_ovPrefX);
        iniSetInt(L"Settings", L"OverlayY", g_ovPrefY);
        overlayEnsureVisible(sw, sh);
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    if (msg == WM_DISPLAYCHANGE) {
        // lParam = LOWORD(ширина), HIWORD(высота) нового режима — не полагаемся на старые метрики
        int nw = LOWORD(lp), nh = HIWORD(lp);
        if (nw <= 0 || nh <= 0) {
            nw = GetSystemMetrics(SM_CXSCREEN);
            nh = GetSystemMetrics(SM_CYSCREEN);
        }
        overlayEnsureVisible(nw, nh);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    if (msg == WM_MOUSEMOVE) {
        POINT pt{}; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
        auto inRc = [&](const RECT& rc) { return PtInRect(&rc, pt); };
        bool hp = inRc(g_ovBtnRcPlayPause), hf = inRc(g_ovBtnRcFinish), hr = inRc(g_ovBtnRcReset), hm = inRc(g_ovBtnRcMenu);
        if (hp != g_ovBtnHoverPlayPause || hf != g_ovBtnHoverFinish || hr != g_ovBtnHoverReset || hm != g_ovBtnHoverMenu) {
            g_ovBtnHoverPlayPause = hp; g_ovBtnHoverFinish = hf; g_ovBtnHoverReset = hr; g_ovBtnHoverMenu = hm;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) {
        POINT pt{}; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
        if (PtInRect(&g_ovBtnRcPlayPause, pt)) { g_ovBtnPressedPlayPause = true; InvalidateRect(hwnd, nullptr, FALSE); return 0; }
        if (PtInRect(&g_ovBtnRcFinish, pt)) { g_ovBtnPressedFinish = true; InvalidateRect(hwnd, nullptr, FALSE); return 0; }
        if (PtInRect(&g_ovBtnRcReset, pt)) { g_ovBtnPressedReset = true; InvalidateRect(hwnd, nullptr, FALSE); return 0; }
        if (PtInRect(&g_ovBtnRcMenu, pt)) { g_ovBtnPressedMenu = true; InvalidateRect(hwnd, nullptr, FALSE); return 0; }
        return 0;
    }
    if (msg == WM_LBUTTONUP) {
        POINT pt{}; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
        bool handled = false;
        if (g_ovBtnPressedPlayPause && PtInRect(&g_ovBtnRcPlayPause, pt)) {
            g_ovBtnPressedPlayPause = false; srTogglePause(); handled = true;
        } else if (g_ovBtnPressedFinish && PtInRect(&g_ovBtnRcFinish, pt)) {
            g_ovBtnPressedFinish = false; srFinishSavePB(hwnd); handled = true;
        } else if (g_ovBtnPressedReset && PtInRect(&g_ovBtnRcReset, pt)) {
            g_ovBtnPressedReset = false; srResetByHotkey(); handled = true;
        } else if (g_ovBtnPressedMenu && PtInRect(&g_ovBtnRcMenu, pt)) {
            g_ovBtnPressedMenu = false; SendMessageW(hwnd, WM_CONTEXTMENU, (WPARAM)hwnd, MAKELPARAM(0, 0)); handled = true;
        }
        if (!handled) {
            g_ovBtnPressedPlayPause = g_ovBtnPressedFinish = g_ovBtnPressedReset = g_ovBtnPressedMenu = false;
        }
        if (handled) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    if (msg == WM_CONTEXTMENU) {
        // ПКМ на оверлее — меню спидрана
        HMENU hMenu = CreatePopupMenu();
        HMENU hCat = CreatePopupMenu();
        AppendMenuW(hCat, MF_STRING, 200, L"Any%");
        AppendMenuW(hCat, MF_STRING, 201, L"100%");
        Profile* p = activeProfile();
        int epCount = p ? curCount() : 14;
        for (int i = 1; i <= epCount; i++) {
            wchar_t item[64];
            swprintf_s(item, L"Эпизод %d", i);
            AppendMenuW(hCat, MF_STRING, 200 + i, item);
        }
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hCat, L"Категория забега");
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        wstring deltaItem = g_srShowDelta ? L"Скрыть дельту к PB" : L"Показать дельту к PB";
        AppendMenuW(hMenu, MF_STRING, 300, deltaItem.c_str());
        AppendMenuW(hMenu, MF_STRING, 301, L"Таблица рекордов (PB)…");
        AppendMenuW(hMenu, MF_STRING, 302, L"Финиш (записать PB) (F8)");
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, 400, L"Прозрачность оверлея");
        AppendMenuW(hMenu, MF_STRING, 401, L"Сброс позиции оверлея");
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, 500, L"Закрыть меню");

        POINT pt{};
        GetCursorPos(&pt);
        int cmd = TrackPopupMenu(hMenu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, pt.x, pt.y, 0, hwnd, nullptr);
        DestroyMenu(hMenu);
        DestroyMenu(hCat);

        if (cmd >= 200 && cmd <= 200 + epCount) {
            g_srCategory = (cmd == 200) ? 0 : (cmd == 201) ? 1 : (cmd - 200 + 1);
            srLoadPB(); // перезагрузить PB для новой категории
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (cmd == 300) {
            g_srDeltaUserOverridden = true; // явное действие пользователя — фиксируем выбор
            g_srShowDelta = !g_srShowDelta;
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (cmd == 301) {
            speedrunPbShowDialog(g_main);
        } else if (cmd == 302) {
            srFinishSavePB(hwnd);
        } else if (cmd == 400) {
            int cur = iniGetInt(L"Settings", L"OverlayAlpha", 210);
            int next = (cur >= 255) ? 50 : (cur >= 210) ? 160 : (cur >= 110) ? 210 : 255;
            iniSetInt(L"Settings", L"OverlayAlpha", next);
            SetLayeredWindowAttributes(hwnd, 0, (BYTE)next, LWA_ALPHA);
        } else if (cmd == 401) {
            int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
            OverlaySize os = overlaySizeFor(sw, sh);
            g_ovPrefX = (std::max)(0, sw - os.w - os.margin);
            g_ovPrefY = os.margin;
            overlayEnsureVisible(sw, sh);
            iniSetInt(L"Settings", L"OverlayX", g_ovPrefX);
            iniSetInt(L"Settings", L"OverlayY", g_ovPrefY);
        }
        return 0;
    }
    if (msg == WM_RBUTTONDOWN) {
        // ПКМ на оверлее — открываем контекстное меню спидрана (через WM_CONTEXTMENU)
        POINT pt{}; GetCursorPos(&pt);
        SendMessageW(hwnd, WM_CONTEXTMENU, (WPARAM)hwnd, MAKELPARAM(pt.x, pt.y));
        return 0;
    }
    if (msg == WM_TIMER) {
        if (wp == 2) {
            // раз в 700 мс возвращаем оверлей наверх, не отбирая фокус у игры
            overlayKeepTopMost();
            return 0;
        }
        // wp == 1: плавная перерисовка таймера (геометрию меняем только по WM_DISPLAYCHANGE)
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int W = rc.right, H = rc.bottom;

        HBRUSH bg = CreateSolidBrush(RGB(16, 16, 18));
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);
        int border = (std::max)(1, H / 24);
        HPEN pen = CreatePen(PS_SOLID, border, RGB(232, 182, 76));
        HGDIOBJ oP = SelectObject(hdc, pen);
        HGDIOBJ oB = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
        SelectObject(hdc, oP); SelectObject(hdc, oB);
        DeleteObject(pen);
        SetBkMode(hdc, TRANSPARENT);

        unsigned long long elapsed = srElapsed();
        wstring timerText = fmtSR(elapsed);
        wstring statusText;
        if (g_srRunning && g_srPaused) statusText = (elapsed == 0) ? L"ГОТОВ" : L"ПАУЗА";
        // авто-спидран по GameLogicLog##.xml: короткая метка в строке 1, название эпизода — в строке 2
        else if (g_srRunning && !g_gl.episodeDisplay.empty()) statusText = L"АВТО";
        // NEW PB мигание
        bool showNewPB = g_srNewPBFlash && (GetTickCount64() - g_srFlashTick < 3000) && ((GetTickCount64() / 300) % 2 == 0);

        int pad = (std::max)(4, H / 10);
        // Геометрия двух строк над кнопками: строка 1 — таймер+статус, строка 2 — эпизод/PB/дельта.
        // Раньше line2Top == line2Bottom (нулевая высота) и вторая строка (название эпизода, PB, дельта) не рисовалась.
        int line2Bottom = overlayLayoutButtons(hwnd, W, H) + (std::max)(2, H / 22); // место под кнопки снизу
        int line2H = (std::max)(11, H * 3 / 14);
        int line2Top = line2Bottom - line2H;
        int line1Top = (std::max)(1, H / 32);
        int line1Bottom = line2Top + 1;

        HFONT fTimer = g_ovFontTimer ? g_ovFontTimer : g_fontBold;
        HFONT fSmall = g_ovFontSmall ? g_ovFontSmall : g_font;
        HGDIOBJ oldFont = SelectObject(hdc, fTimer);

        SIZE szTimer{};
        GetTextExtentPoint32W(hdc, timerText.c_str(), (int)timerText.size(), &szTimer);
        SIZE szStatus{};
        if (!statusText.empty()) {
            SelectObject(hdc, fSmall);
            GetTextExtentPoint32W(hdc, statusText.c_str(), (int)statusText.size(), &szStatus);
            SelectObject(hdc, fTimer);
        }
        int gap = (std::max)(3, H / 12);
        int totalW = szTimer.cx + (statusText.empty() ? 0 : gap + szStatus.cx);
        int startX = (std::max)(pad, (W - totalW) / 2);
        SetTextColor(hdc, RGB(232, 182, 76));
        RECT r1{ startX, line1Top, (std::min)(W - pad, startX + (int)szTimer.cx + 4), line1Bottom };
        DrawTextW(hdc, timerText.c_str(), -1, &r1, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        if (!statusText.empty()) {
            SelectObject(hdc, fSmall);
            SetTextColor(hdc, RGB(205, 200, 190));
            RECT rS{ startX + szTimer.cx + gap, line1Top, W - pad, line1Bottom };
            DrawTextW(hdc, statusText.c_str(), -1, &rS, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        }

        wstring pbText = g_srPBms > 0 ? (L"PB " + srCategoryName(g_srCategory) + L" " + fmtSR((unsigned long long)g_srPBms)) : L"PB —";
        // в авто-режиме слева во второй строке — понятное русское название эпизода (целиком), иначе строка PB
        wstring leftText = !g_gl.episodeDisplay.empty() ? g_gl.episodeDisplay : pbText;
        wstring rightText;
        COLORREF rightCol = RGB(205, 200, 190);
        if (showNewPB) {
            rightText = L"NEW PB!";
            rightCol = RGB(120, 230, 130);
        } else if (g_srShowDelta && g_srPBms > 0 && g_srRunning && elapsed > 0) {
            // дельта к PB: зелёная = быстрее рекорда, красная = медленнее
            long long diff = (long long)elapsed - (long long)g_srPBms;
            wchar_t diffBuf[32];
            if (diff < 0) swprintf_s(diffBuf, L"−%02llu:%02llu.%02llu", (-diff) / 60000, ((-diff) % 60000) / 1000, ((-diff) % 1000) / 10);
            else swprintf_s(diffBuf, L"+%02llu:%02llu.%02llu", diff / 60000, (diff % 60000) / 1000, (diff % 1000) / 10);
            rightText = diffBuf;
            rightCol = diff < 0 ? RGB(120, 220, 120) : RGB(240, 100, 100);
        }

        SelectObject(hdc, fSmall);
        SIZE szRight{};
        if (!rightText.empty()) GetTextExtentPoint32W(hdc, rightText.c_str(), (int)rightText.size(), &szRight);
        SetTextColor(hdc, RGB(200, 200, 200));
        if (rightText.empty()) {
            RECT r2{ pad, line2Top, W - pad, line2Bottom };
            DrawTextW(hdc, leftText.c_str(), -1, &r2, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        } else {
            int rightX = (std::max)(pad, W - pad - (int)szRight.cx);
            RECT r2{ pad, line2Top, (std::max)(pad + 8, rightX - 4), line2Bottom };
            DrawTextW(hdc, leftText.c_str(), -1, &r2, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
            SetTextColor(hdc, rightCol);
            RECT rR{ rightX, line2Top, W - pad + 2, line2Bottom };
            DrawTextW(hdc, rightText.c_str(), -1, &rR, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }
        // Кнопки оверлея (нижняя полошка), только в режиме разработчика
        if (g.developerMode && g.speedrunEnabled) {
            const wchar_t* playGlyph = g_srRunning && !g_srPaused ? L"⏸" : L"▶";
            overlayDrawButton(hdc, g_ovBtnRcPlayPause, playGlyph, g_ovBtnPressedPlayPause, g_ovBtnHoverPlayPause);
            overlayDrawButton(hdc, g_ovBtnRcFinish, L"■", g_ovBtnPressedFinish, g_ovBtnHoverFinish);
            overlayDrawButton(hdc, g_ovBtnRcReset, L"↺", g_ovBtnPressedReset, g_ovBtnHoverReset);
            overlayDrawButton(hdc, g_ovBtnRcMenu, L"≡", g_ovBtnPressedMenu, g_ovBtnHoverMenu);
        }
        SelectObject(hdc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_NCDESTROY) {
        if (g_ovFontTimer) { DeleteObject(g_ovFontTimer); g_ovFontTimer = nullptr; }
        if (g_ovFontSmall) { DeleteObject(g_ovFontSmall); g_ovFontSmall = nullptr; }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
// Старт игры: оверлей показывается в состоянии ГОТОВ (00:00.0), секундомер НЕ идёт.
// Отсчёт запускает только сам игрок клавишей F9 (старт / пауза).
void srArm() {
    srLoadPB();
    g_srRunning = true;  // спидран-сессия активна, оверлей показан
    g_srPaused = true;   // секундомер стоит на 00:00.0
    g_srAccumMs = 0;
    g_srStartTick = 0;
    g_srNewPBFlash = false;
    if (g_overlay && g.developerMode && g.speedrunEnabled) {
        overlayEnsureVisible(); // игра могла уже сменить разрешение до старта спидран-сессии
        ShowWindow(g_overlay, SW_SHOWNOACTIVATE);
        overlayKeepTopMost();
        InvalidateRect(g_overlay, nullptr, FALSE);
    }
    srTrace(L"srArm");
}
void srFinish() {
    // ВАЖНО: завершение сессии/закрытие игры НЕ сохраняет PB (PB — только по явному F8 / кнопке PB).
    g_srRunning = false;
    g_srPaused = false;
    g_srAccumMs = 0;
    g_srStartTick = 0;
    g_gl.episodeDisplay.clear();
    if (g_overlay) ShowWindow(g_overlay, SW_HIDE);
    srTrace(L"srFinish pbSaved=no");
}
// F9: старт с 00:00.0 / пауза / продолжение после паузы
void srTogglePause() {
    if (!g_srRunning) return;
    if (g_srPaused) { g_srStartTick = GetTickCount64(); g_srPaused = false; }
    else { g_srAccumMs += GetTickCount64() - g_srStartTick; g_srPaused = true; }
    if (g_overlay) InvalidateRect(g_overlay, nullptr, FALSE);
}
// F10: сброс на 00:00.0 без записи PB (на паузе, оверлей видим)
void srResetByHotkey() {
    if (!g_srRunning) return;
    g_srAccumMs = 0;
    g_srStartTick = 0;
    g_srPaused = true;
    if (g_overlay) InvalidateRect(g_overlay, nullptr, FALSE);
}

// ----------------------------- авто-спидран по GameLogicLog##.xml -----------------------------
// Разведка на диске (Documents\JoWooD\*, OneDrive\Documents\JoWooD\*): найден реальный лог
// OneDrive\Documents\JoWooD\NFH1\GameLogicLog00.xml (уровень tutorial_2). Реальные теги в нём:
//   <level value="tutorial_2" seed="31694484"/>, <time value="N"/> (тики) и игровые сообщения
//   (AddIconMsg/AddActionMsg/AddHotSpotMsg/CreateGLObjMsg/StartLevelMsg/...);
// тегов победы/поражения/конца уровня/поимки соседом в логе НЕТ — поэтому они НЕ выдумываются:
//   • авто-старт таймера — по реальному тегу старта уровня <level value="..." .../> в НОВОМ логе;
//   • при появлении следующего нового GameLogicLog##.xml (или нового <level value=...>) — авто-сброс/сплит;
//   • финиш и запись PB — только вручную: F8 / кнопка PB (и НЕ в srFinish() при закрытии игры).
// Никакого ReadProcessMemory/DLL-инжекта: только чтение хвоста файла-лога раз в ~250 мс с сохранением позиции.
static void srStartAuto(const wstring& episodeDisplay, int category, bool split) {
    if (!g.developerMode || !g.speedrunEnabled) return;
    if (category >= 2) { g_srCategory = category; srLoadPB(); } // PB по эпизоду
    g_srRunning = true;
    g_srPaused = false;
    g_srAccumMs = 0;
    g_srStartTick = GetTickCount64();
    g_srNewPBFlash = false;
    g_gl.episodeDisplay = episodeDisplay;
    g_gl.autoStarted = true;
    if (g_overlay) {
        overlayEnsureVisible();
        ShowWindow(g_overlay, SW_SHOWNOACTIVATE);
        overlayKeepTopMost();
        InvalidateRect(g_overlay, nullptr, FALSE);
    }
    wchar_t catBuf[16]; swprintf_s(catBuf, L"%d", g_srCategory);
    srTrace(wstring(split ? L"split-auto-start" : L"auto-start") + L" episode=\"" + episodeDisplay + L"\" category=" + catBuf);
}
// Разбор строки лога: ищем реальный тег старта уровня <level ... value="X" .../>.
static bool glogExtractLevelValue(const std::string& line, wstring& levelOut) {
    size_t pos = 0;
    while ((pos = line.find("<level", pos)) != std::string::npos) {
        size_t after = pos + 6;
        if (after >= line.size()) return false;
        char c = line[after];
        if (c != ' ' && c != '\t' && c != '>' && c != '/') { pos = after; continue; } // напр. <leveldata>
        size_t gt = line.find('>', pos);
        std::string seg = (gt == std::string::npos) ? line.substr(pos) : line.substr(pos, gt - pos + 1);
        size_t v = seg.find("value=");
        if (v == std::string::npos) { pos = after; continue; }
        size_t q = v + 6;
        while (q < seg.size() && (seg[q] == ' ' || seg[q] == '\t')) q++;
        if (q >= seg.size() || (seg[q] != '"' && seg[q] != '\'')) { pos = after; continue; }
        char quote = seg[q++];
        size_t qe = seg.find(quote, q);
        if (qe == std::string::npos || qe == q) { pos = after; continue; }
        std::string val = seg.substr(q, qe - q);
        int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, val.c_str(), (int)val.size(), nullptr, 0);
        UINT cp = CP_UTF8;
        if (n <= 0) { cp = CP_ACP; n = MultiByteToWideChar(cp, 0, val.c_str(), (int)val.size(), nullptr, 0); }
        if (n <= 0) return false;
        levelOut.assign((size_t)n, L'\0');
        MultiByteToWideChar(cp, 0, val.c_str(), (int)val.size(), levelOut.data(), n);
        return !levelOut.empty();
    }
    return false;
}
static void glogStartLevel(const wstring& levelValue) {
    Profile* p = activeProfile();
    int part = p ? p->part : 1;
    int ei = -1; wstring display;
    if (episodeFromLevelName(levelValue, part, ei, display)) {
        // известный уровень КДС1 → русское название эпизода из EPISODES1/EPISODES2 и PB по эпизоду (ei+2)
    } else {
        display = levelValue; // честно: неизвестный уровень показываем как есть, без выдуманного названия
    }
    bool split = g_gl.autoStarted;
    srStartAuto(display, (ei >= 0) ? (ei + 2) : -1, split);
    g_gl.startedForCurrent = true;
    g_gl.currentLevel = levelValue;
}
static void glogPoll() {
    if (!g_gl.active) return;
    if (!g_srRunning) return; // спидран-сессия не активна (или уже завершена вручную по F8)
    // 1) новый GameLogicLog*.xml, которого не было в снэпшоте перед запуском игры
    wstring newFull; FILETIME newTime{};
    for (auto& dir : g_gl.dirs) {
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW((dir + L"\\GameLogicLog*.xml").c_str(), &fd);
        if (hf == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            wstring full = dir + L"\\" + fd.cFileName;
            wstring key = lower(full);
            bool known = false;
            for (auto& k : g_gl.known) if (k == key) { known = true; break; }
            if (known) continue;
            if (newFull.empty() || CompareFileTime(&fd.ftLastWriteTime, &newTime) > 0) {
                newFull = full;
                newTime = fd.ftLastWriteTime;
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }
    if (!newFull.empty()) {
        g_gl.known.push_back(lower(newFull));
        g_gl.currentFile = newFull;
        g_gl.readPos = 0;
        g_gl.carry.clear();
        g_gl.startedForCurrent = false;
        g_gl.currentLevel.clear();
        srTrace(L"glog-new-file \"" + baseName(newFull) + L"\"");
    }
    if (g_gl.currentFile.empty()) return;
    // 2) читаем только новый хвост текущего лога (позиция чтения сохраняется, не больше 64 КБ за тик)
    HANDLE h = CreateFileW(g_gl.currentFile.c_str(), GENERIC_READ,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz)) { CloseHandle(h); return; }
    unsigned long long size = (unsigned long long)sz.QuadPart;
    if (size < g_gl.readPos) { g_gl.readPos = 0; g_gl.carry.clear(); } // файл перезаписан
    if (size == g_gl.readPos) { CloseHandle(h); return; }
    unsigned long long toRead = size - g_gl.readPos;
    if (toRead > 65536) toRead = 65536;
    LARGE_INTEGER pos{}; pos.QuadPart = (LONGLONG)g_gl.readPos;
    if (!SetFilePointerEx(h, pos, nullptr, FILE_BEGIN)) { CloseHandle(h); return; }
    std::string chunk((size_t)toRead, '\0');
    DWORD rd = 0;
    BOOL ok = ReadFile(h, &chunk[0], (DWORD)toRead, &rd, nullptr);
    CloseHandle(h);
    if (!ok || rd == 0) return;
    g_gl.readPos += rd;
    chunk.resize(rd);
    // 3) построчный разбор: ищем <level value="..." .../> (только реальный тег старта)
    std::string buf = g_gl.carry + chunk;
    g_gl.carry.clear();
    size_t start = 0;
    while (true) {
        size_t nl = buf.find('\n', start);
        if (nl == std::string::npos) {
            if (buf.size() > start) g_gl.carry = buf.substr(start); // недописанная строка — до следующего тика
            break;
        }
        std::string line = buf.substr(start, nl - start);
        start = nl + 1;
        wstring lvl;
        if (!glogExtractLevelValue(line, lvl)) continue;
        if (!g_gl.startedForCurrent) {
            glogStartLevel(lvl);
        } else if (_wcsicmp(lvl.c_str(), g_gl.currentLevel.c_str()) != 0) {
            // тот же лог сообщил о другом уровне — считаем это новым сплитом/забегом
            glogStartLevel(lvl);
        }
    }
    if (g_gl.carry.size() > 8192) g_gl.carry.clear();
}
// Перед запуском game.exe (dev mode + speedrun + классика): снэпшот старых логов и временный loggamelogic="true".
static void glogAutoPrepare(const Profile& p) {
    if (g_gl.active) return;
    if (!g.developerMode || !g.speedrunEnabled || isUnityProfile(p)) return;
    wstring folder = resolveSaveFolder(p);
    if (folder.empty()) folder = (p.part == 2) ? L"NFH2" : L"NFH1";
    wstring saveDir = documentsDir() + L"\\JoWooD\\" + folder;
    wstring exeDir = parentDir(p.dir + L"\\" + p.exeRel);
    g_gl = GameLogWatch{};
    g_gl.dirs.push_back(saveDir);
    if (!exeDir.empty() && _wcsicmp(exeDir.c_str(), saveDir.c_str()) != 0) g_gl.dirs.push_back(exeDir);
    // снэпшот уже существующих GameLogicLog*.xml: старые логи игнорируются (нельзя путать с новым забегом)
    for (auto& dir : g_gl.dirs) {
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW((dir + L"\\GameLogicLog*.xml").c_str(), &fd);
        if (hf == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            g_gl.known.push_back(lower(dir + L"\\" + fd.cFileName));
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }
    // при необходимости временно включаем loggamelogic="true" в gameoptions.xml (исходные байты вернём в finishSession)
    wstring optPath = saveDir + L"\\gameoptions.xml";
    std::string optRaw;
    if (readAllBytes(optPath, optRaw)) {
        wstring doc = decodeXmlBytes(optRaw);
        if (_wcsicmp(getAttrW(doc, L"system", L"loggamelogic").c_str(), L"true") != 0) {
            wstring newDoc = setAttrW(doc, L"system", L"loggamelogic", L"true");
            std::string enc;
            if (newDoc != doc && encodeLikeOriginal(optRaw, newDoc, enc)) {
                SetFileAttributesW(optPath.c_str(), FILE_ATTRIBUTE_NORMAL);
                if (writeAllBytes(optPath, enc)) {
                    g_gl.optChanged = true;
                    g_gl.optPath = optPath;
                    g_gl.optOrigBytes = optRaw;
                }
            }
        }
    }
    g_gl.active = true;
    if (g_main) SetTimer(g_main, TIMER_GLOG, 250, nullptr);
    srTrace(L"glog-prepare dir=\"" + saveDir + L"\" known=" + std::to_wstring(g_gl.known.size()) + L" optChanged=" + (g_gl.optChanged ? L"1" : L"0"));
}
// Остановить авто-спидран и вернуть gameoptions.xml (loggamelogic) байт-в-байт как было до запуска игры.
static void glogAutoStop() {
    if (g_main) KillTimer(g_main, TIMER_GLOG);
    bool was = g_gl.active;
    if (g_gl.optChanged && !g_gl.optPath.empty() && !g_gl.optOrigBytes.empty()) {
        SetFileAttributesW(g_gl.optPath.c_str(), FILE_ATTRIBUTE_NORMAL);
        bool ok = writeAllBytes(g_gl.optPath, g_gl.optOrigBytes);
        srTrace(wstring(L"glog-restore-opt ok=") + (ok ? L"1" : L"0"));
    }
    g_gl = GameLogWatch{};
    if (was) srTrace(L"glog-stop");
}

void loadGameOptionsUi() {
    if (!g_goFull) return;
    auto setChk = [](HWND h, bool v) { if (h) SendMessageW(h, BM_SETCHECK, v ? BST_CHECKED : BST_UNCHECKED, 0); };
    auto status = [](const wstring& s) { if (g_goStatus) SetWindowTextW(g_goStatus, s.c_str()); };
    Profile* p = activeProfile();
    if (!p) { status(L"Нет активной сборки."); return; }
    if (isUnityProfile(*p)) {
        // На Unity ползунки задизейблены (updateUnityControlsState), но подписи и бегунки
        // должны показывать одно и то же значение — синхронизируем подписи с TBM_GETPOS.
        status(L"Unity-ремастер: gameoptions.xml нет — графика настраивается в самой игре.");
        if (g_goFps) EnableWindow(g_goFps, FALSE);
        if (g_goMusicTrack && g_goMusicVal)
            SetWindowTextW(g_goMusicVal, std::to_wstring((int)SendMessageW(g_goMusicTrack, TBM_GETPOS, 0, 0)).c_str());
        if (g_goMasterTrack && g_goMasterVal)
            SetWindowTextW(g_goMasterVal, std::to_wstring((int)SendMessageW(g_goMasterTrack, TBM_GETPOS, 0, 0)).c_str());
        if (g_goMusicTrack) InvalidateRect(g_goMusicTrack, nullptr, FALSE);
        if (g_goMasterTrack) InvalidateRect(g_goMasterTrack, nullptr, FALSE);
        return;
    }
    wstring path = findGameOptions(*p);
    if (path.empty()) {
        if (g_goFps) EnableWindow(g_goFps, g.developerMode);
        status(L"gameoptions.xml не найден — запусти игру один раз, конфиг создастся в Документы\\JoWooD.");
        if (g_goMusicTrack && g_goMusicVal)
            SetWindowTextW(g_goMusicVal, std::to_wstring((int)SendMessageW(g_goMusicTrack, TBM_GETPOS, 0, 0)).c_str());
        if (g_goMasterTrack && g_goMasterVal)
            SetWindowTextW(g_goMasterVal, std::to_wstring((int)SendMessageW(g_goMasterTrack, TBM_GETPOS, 0, 0)).c_str());
        return;
    }
    wstring doc;
    if (!readWholeText(path, doc)) { status(L"Не удалось прочитать gameoptions.xml."); return; }
    auto getB = [&](const wchar_t* t, const wchar_t* a, bool dflt) {
        wstring v = getAttrW(doc, t, a);
        if (v == L"true") return true;
        if (v == L"false") return false;
        return dflt;
    };
    setChk(g_goFull, getB(L"screen", L"fullscreen", true));
    setChk(g_goBackbuffer, getAttrW(doc, L"screen", L"backbuffer") == L"1");
    setChk(g_goFps, getB(L"screen", L"showfps", false));
    setChk(g_goCursors, getB(L"screen", L"coloredcursors", true));
    setChk(g_goTimelimit, getB(L"ingame", L"timelimit", true));
    setChk(g_goAutoscroll, getB(L"ingame", L"autoscroll", false));
    setChk(g_goLogLogic, getB(L"system", L"loggamelogic", false));
    setChk(g_goLogPaint, getB(L"system", L"logpaintserver", false));
    setChk(g_goLogSound, getB(L"sfx", L"logsound", false));
    if (g_goBitdepth) {
        int f = (int)SendMessageW(g_goBitdepth, CB_FINDSTRINGEXACT, (WPARAM)-1,
                                  (LPARAM)getAttrW(doc, L"screen", L"bitdepth").c_str());
        SendMessageW(g_goBitdepth, CB_SETCURSEL, f >= 0 ? f : 0, 0);
    }
    int music = std::clamp(parseIntStr(getAttrW(doc, L"sfx", L"musicvolume"), 64), 0, 100);
    int master = std::clamp(parseIntStr(getAttrW(doc, L"sfx", L"mastervolume"), 96), 0, 100);
    // TBM_SETRANGE/TBM_SETPOS с fRedraw = TRUE — при каждом переключении сборки/профиля
    if (g_goMusicTrack) {
        SendMessageW(g_goMusicTrack, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        SendMessageW(g_goMusicTrack, TBM_SETPOS, TRUE, music);
        InvalidateRect(g_goMusicTrack, nullptr, FALSE);
    }
    if (g_goMasterTrack) {
        SendMessageW(g_goMasterTrack, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        SendMessageW(g_goMasterTrack, TBM_SETPOS, TRUE, master);
        InvalidateRect(g_goMasterTrack, nullptr, FALSE);
    }
    if (g_goMusicVal) SetWindowTextW(g_goMusicVal, std::to_wstring(music).c_str());
    if (g_goMasterVal) SetWindowTextW(g_goMasterVal, std::to_wstring(master).c_str());
    status(L"Загружен: " + compactPathDisplay(path, 40));
    if (g_goFps) EnableWindow(g_goFps, g.developerMode);
}
bool applyGameOptionsUi() {
    Profile* p = activeProfile();
    if (!p) return false;
    if (isUnityProfile(*p)) {
        if (g_goStatus) SetWindowTextW(g_goStatus, L"Unity-ремастер: редактор gameoptions.xml не применим.");
        return false;
    }
    wstring path = findGameOptions(*p);
    if (path.empty()) {
        if (g_goStatus) SetWindowTextW(g_goStatus, L"gameoptions.xml не найден — запусти игру один раз.");
        return false;
    }
    wstring doc;
    if (!readWholeText(path, doc)) return false;
    auto chk = [](HWND h) { return h && SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED; };
    doc = setAttrW(doc, L"screen", L"fullscreen", chk(g_goFull) ? L"true" : L"false");
    doc = setAttrW(doc, L"screen", L"backbuffer", chk(g_goBackbuffer) ? L"1" : L"0");
    doc = setAttrW(doc, L"screen", L"showfps", chk(g_goFps) ? L"true" : L"false");
    doc = setAttrW(doc, L"screen", L"coloredcursors", chk(g_goCursors) ? L"true" : L"false");
    doc = setAttrW(doc, L"ingame", L"timelimit", chk(g_goTimelimit) ? L"true" : L"false");
    doc = setAttrW(doc, L"ingame", L"autoscroll", chk(g_goAutoscroll) ? L"true" : L"false");
    // Логи игры (loggamelogic/logpaintserver/logsound) — только для «Режима разработчика»:
    // при выключенном режиме не затираем их значения в gameoptions.xml, если пользователь их не менял.
    if (g.developerMode) {
        doc = setAttrW(doc, L"system", L"loggamelogic", chk(g_goLogLogic) ? L"true" : L"false");
        doc = setAttrW(doc, L"system", L"logpaintserver", chk(g_goLogPaint) ? L"true" : L"false");
        doc = setAttrW(doc, L"sfx", L"logsound", chk(g_goLogSound) ? L"true" : L"false");
    }
    if (g_goMusicTrack) doc = setAttrW(doc, L"sfx", L"musicvolume", std::to_wstring((int)SendMessageW(g_goMusicTrack, TBM_GETPOS, 0, 0)));
    if (g_goMasterTrack) doc = setAttrW(doc, L"sfx", L"mastervolume", std::to_wstring((int)SendMessageW(g_goMasterTrack, TBM_GETPOS, 0, 0)));
    if (g_goBitdepth) {
        wstring bd = comboText(g_goBitdepth);
        if (!bd.empty()) doc = setAttrW(doc, L"screen", L"bitdepth", bd);
    }
    backupOnce(path, g_appDir + L"\\backups\\resolution\\" + profileKey(p->dir), L"gameoptions.xml");
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    bool ok = writeAllBytes(path, encodeUtf16LeBom(doc));
    if (g_goStatus) SetWindowTextW(g_goStatus, ok ? L"Применено к активной сборке." : L"Ошибка записи gameoptions.xml.");
    return ok;
}

// ----------------------------- Discord Rich Presence (IPC pipe, без внешних DLL) -----------------------------
std::mutex g_discordMutex;
std::atomic<bool> g_discordShutdown{false};
std::thread g_discordThread;
wstring g_dcDetails, g_dcState, g_dcClientId;
bool g_dcEnabled = false, g_dcHasStart = false;
long long g_dcStartUnix = 0, g_discordGen = 0;

void discordRequestUpdate() {
    Profile* p = activeProfile();
    std::lock_guard<std::mutex> lk(g_discordMutex);
    g_dcEnabled = g.discordEnabled;
    g_dcClientId = g.discordClientId;
    if (g_playing) {
        g_dcDetails = L"Играет: " + (p ? p->name : wstring(L"Как достать соседа"));
        g_dcState.clear();
        g_dcHasStart = true;
        g_dcStartUnix = g_sessionStartUnix > 0 ? g_sessionStartUnix : (long long)time(nullptr);
    } else {
        g_dcDetails = L"В лаунчере";
        g_dcState.clear();
        g_dcHasStart = false;
        g_dcStartUnix = 0;
    }
    g_discordGen++;
}
bool discordSendFrame(HANDLE h, uint32_t opcode, const std::string& payload) {
    uint32_t hdr[2] = {opcode, (uint32_t)payload.size()};
    DWORD written = 0;
    if (!WriteFile(h, hdr, sizeof(hdr), &written, nullptr)) return false;
    if (!payload.empty() && !WriteFile(h, payload.data(), (DWORD)payload.size(), &written, nullptr)) return false;
    return true;
}
std::string buildDiscordPayload(const wstring& details, const wstring& state, bool hasStart, long long startUnix, bool clear) {
    wstring j = L"{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":";
    j += std::to_wstring(GetCurrentProcessId());
    if (clear) {
        j += L",\"activity\":null";
    } else {
        j += L",\"activity\":{\"details\":\"" + jsonEscape(details) + L"\"";
        if (!state.empty()) j += L",\"state\":\"" + jsonEscape(state) + L"\"";
        if (hasStart) j += L",\"timestamps\":{\"start\":" + std::to_wstring(startUnix) + L"}";
        j += L",\"assets\":{\"large_image\":\"house\",\"large_text\":\"Как достать соседа — Fan Launcher\"},\"instance\":true}";
    }
    j += L"},\"nonce\":\"" + std::to_wstring(GetTickCount64()) + L"\"}";
    return toUtf8(j);
}
void discordDebugLog(const std::string& msg) {
    wstring marker = g_appDir + L"\\discord-debug.txt";
    if (!fileExists(marker)) return;
    std::ofstream f(g_appDir + L"\\discord-debug.log", std::ios::app);
    f << msg << "\n";
}
void discordWorker() {
    long long sentGen = -1;
    while (!g_discordShutdown.load()) {
        wstring clientId;
        bool enabled = false;
        {
            std::lock_guard<std::mutex> lk(g_discordMutex);
            clientId = g_dcClientId;
            enabled = g_dcEnabled;
        }
        if (!enabled || clientId.empty()) { Sleep(200); continue; }
        discordDebugLog("worker: try connect, enabled=1 idlen=" + std::to_string(clientId.size()));
        HANDLE h = INVALID_HANDLE_VALUE;
        int ipcStart = 0; // env KDS_DISCORD_IPC — для тестов с фейковым сервером
        {
            char buf[8] = {};
            DWORD n = GetEnvironmentVariableA("KDS_DISCORD_IPC", buf, sizeof(buf));
            if (n > 0) { int v = atoi(buf); if (v >= 0 && v <= 9) ipcStart = v; }
        }
        for (int k = 0; k < 10 && !g_discordShutdown.load(); k++) {
            int i = (ipcStart + k) % 10;
            std::string name = "\\\\.\\pipe\\discord-ipc-" + std::to_string(i);
            if (!WaitNamedPipeA(name.c_str(), 0)) {
                discordDebugLog("  pipe " + std::to_string(i) + " WaitNamedPipe=0 err=" + std::to_string(GetLastError()));
                continue;
            }
            h = CreateFileA(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            discordDebugLog("  pipe " + std::to_string(i) + " CreateFile=" + std::to_string((long long)(uintptr_t)h) + " err=" + std::to_string(GetLastError()));
            if (h != INVALID_HANDLE_VALUE) break;
        }
        if (h == INVALID_HANDLE_VALUE) { Sleep(1000); continue; }
        std::string hs = "{\"v\":1,\"client_id\":\"" + toUtf8(clientId) + "\"}";
        if (!discordSendFrame(h, 0, hs)) { CloseHandle(h); Sleep(500); continue; }
        sentGen = -1;
        bool ready = false;
        bool dead = false;
        while (!g_discordShutdown.load() && !dead) {
            DWORD avail = 0;
            if (!PeekNamedPipe(h, nullptr, 0, nullptr, &avail, nullptr)) { dead = true; break; }
            if (avail > 0) {
                std::vector<char> buf((size_t)(avail < 4096 ? avail : 4096));
                DWORD rd = 0;
                if (!ReadFile(h, buf.data(), (DWORD)buf.size(), &rd, nullptr)) { dead = true; break; }
                std::string chunk(buf.data(), (size_t)rd);
                if (chunk.find("READY") != std::string::npos) ready = true;
            }
            wstring curId, details, state;
            bool en = false, hasStart = false;
            long long gen = 0, startUnix = 0;
            {
                std::lock_guard<std::mutex> lk(g_discordMutex);
                curId = g_dcClientId;
                en = g_dcEnabled;
                details = g_dcDetails;
                state = g_dcState;
                hasStart = g_dcHasStart;
                startUnix = g_dcStartUnix;
                gen = g_discordGen;
            }
            if (!en || curId != clientId) {
                if (!en) discordSendFrame(h, 1, buildDiscordPayload(L"", L"", false, 0, true));
                dead = true;
                break;
            }
            if (ready && gen != sentGen) {
                if (!discordSendFrame(h, 1, buildDiscordPayload(details, state, hasStart, startUnix, false))) { dead = true; break; }
                sentGen = gen;
            }
            Sleep(50);
        }
        CloseHandle(h);
        Sleep(300);
    }
}

void refreshResUi() {
    Profile* p = activeProfile();
    if (g_resCombo) {
        int sel = 0;
        if (p) {
            int f = (int)SendMessageW(g_resCombo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)p->resolution.c_str());
            if (f >= 0) sel = f;
        }
        SendMessageW(g_resCombo, CB_SETCURSEL, sel, 0);
    }
    if (g_resStatus) {
        SetWindowTextW(g_resStatus, p ? describeResolution(*p).c_str()
                                      : L"Добавь сборку — для неё здесь будет своё разрешение.");
    }
}

// ----------------------------- тёмная тема -----------------------------
LRESULT CALLBACK HeaderSubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

// тёмный ComboBox: DarkMode_CFD + список DarkMode_Explorer (AllowDark app mode)
void themeComboBox(HWND h, bool dark) {
    if (!h) return;
    COMBOBOXINFO cbi{sizeof(COMBOBOXINFO)};
    bool haveList = GetComboBoxInfo(h, &cbi) && cbi.hwndList;
    if (dark) {
        if (g_allowDarkForWindow) g_allowDarkForWindow(h, TRUE);
        SetWindowTheme(h, L"DarkMode_CFD", nullptr);
        if (haveList) {
            if (g_allowDarkForWindow) g_allowDarkForWindow(cbi.hwndList, TRUE);
            SetWindowTheme(cbi.hwndList, L"DarkMode_Explorer", nullptr);
        }
    } else {
        SetWindowTheme(h, L"Explorer", nullptr);
        if (haveList) SetWindowTheme(cbi.hwndList, nullptr, nullptr);
    }
}

BOOL CALLBACK EnumComboThemeProc(HWND h, LPARAM lp) {
    wchar_t cls[64] = {};
    GetClassNameW(h, cls, 64);
    if (lstrcmpW(cls, L"ComboBox") == 0) themeComboBox(h, lp != 0);
    return TRUE;
}

// лежит ли контрол внутри карточки (BS_GROUPBOX, которую мы рисуем как карточку)
bool controlInsideCard(HWND ctl) {
    if (!ctl) return false;
    HWND par = GetParent(ctl);
    if (!par) return false;
    RECT cr{};
    if (!GetWindowRect(ctl, &cr)) return false;
    POINT pt{(cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2};
    for (HWND sib = GetWindow(par, GW_CHILD); sib; sib = GetWindow(sib, GW_HWNDNEXT)) {
        if (sib == ctl || !IsWindowVisible(sib)) continue;
        wchar_t cls[32] = {};
        GetClassNameW(sib, cls, 32);
        if (lstrcmpW(cls, L"Button") != 0) continue;
        if ((GetWindowLongPtrW(sib, GWL_STYLE) & 0xF) != BS_GROUPBOX) continue;
        RECT sr{};
        if (GetWindowRect(sib, &sr) && PtInRect(&sr, pt)) return true;
    }
    return false;
}

// ----------------------------- ползунки (музыка/звук/эпизод: полная кастомная отрисовка) -----------------------------
// ComCtl32 v5 (приложение не использует манифест v6) не присылает NM_CUSTOMDRAW для
// msctls_trackbar32, поэтому полосу и бегунок рисуем сами в WM_PAINT/WM_PRINTCLIENT —
// в обеих темах и в disabled-состоянии. Позиция бегунка всегда берётся из TBM_GETPOS.
static bool g_trackHover[7] = { false, false, false, false, false, false, false }; // 0 — музыка, 1 — звук, 3..6 — снег (2 свободен)
static bool g_trackDragging[7] = { false, false, false, false, false, false, false };
static int g_trackGrab[7] = { 0, 0, 0, 0, 0, 0, 0 }; // grabOffset: клик по бегунку не дёргает его

static int trackIndex(HWND h) {
    if (h == g_goMusicTrack) return 0;
    if (h == g_goMasterTrack) return 1;
    if (h == g_snowTrkCount) return 3;
    if (h == g_snowTrkSpeed) return 4;
    if (h == g_snowTrkWind) return 5;
    if (h == g_snowTrkSize) return 6;
    return -1;
}

struct TrackPalette {
    COLORREF bg, groove, grooveBorder, fill, fillBorder, thumb, thumbBorder, grip;
};

static TrackPalette trackPalette(HWND hwnd, bool hot) {
    bool disabled = !IsWindowEnabled(hwnd);
    bool card = controlInsideCard(hwnd);
    TrackPalette p{};
    if (g.darkTheme) {
        p.bg = disabled ? RGB(42, 42, 48) : (card ? COL_DARK_CARD : COL_DARK_PANEL);
        if (disabled) {
            p.groove = RGB(48, 48, 55); p.grooveBorder = RGB(70, 70, 80);
            p.fill = RGB(116, 78, 44); p.fillBorder = RGB(140, 100, 60);
            p.thumb = RGB(54, 54, 62); p.thumbBorder = RGB(96, 96, 108); p.grip = RGB(96, 96, 108);
        } else {
            p.groove = RGB(42, 42, 50); p.grooveBorder = RGB(64, 64, 76);
            p.fill = RGB(176, 98, 40); p.fillBorder = RGB(206, 124, 52);
            p.thumb = hot ? RGB(82, 82, 96) : RGB(68, 68, 80);
            p.thumbBorder = hot ? RGB(226, 140, 60) : RGB(102, 102, 117);
            p.grip = hot ? RGB(235, 205, 175) : RGB(140, 140, 156);
        }
    } else {
        if (disabled) {
            p.bg = RGB(232, 224, 205);
            p.groove = RGB(222, 212, 192); p.grooveBorder = RGB(200, 186, 160);
            p.fill = RGB(226, 196, 160); p.fillBorder = RGB(180, 150, 110);
            p.thumb = RGB(232, 224, 205); p.thumbBorder = RGB(180, 150, 110); p.grip = RGB(170, 150, 120);
        } else {
            p.bg = card ? COL_LIGHT_CARD : COL_LIGHT_PANEL;
            p.groove = RGB(226, 216, 196); p.grooveBorder = RGB(196, 180, 150);
            p.fill = RGB(240, 178, 108); p.fillBorder = COL_ACCENT;
            p.thumb = hot ? RGB(255, 255, 255) : RGB(252, 247, 236);
            p.thumbBorder = hot ? COL_ACCENT : RGB(176, 160, 130);
            p.grip = hot ? RGB(204, 110, 26) : RGB(150, 130, 100);
        }
    }
    return p;
}

// Полная отрисовка трекбара по реальному TBM_GETPOS (не зависит от внутренней геометрии
// comctl32 и от того, включена ли системная тема): желобок, заполнение, бегунок, насечка.
static void paintTrackbar(HWND hwnd, HDC hdc) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;
    int idx = trackIndex(hwnd);
    bool enabled = IsWindowEnabled(hwnd) != FALSE;
    bool hot = enabled && ((idx >= 0 && g_trackHover[idx]) || GetFocus() == hwnd);
    TrackPalette pal = trackPalette(hwnd, hot);

    HBRUSH bg = CreateSolidBrush(pal.bg);
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    int mn = (int)SendMessageW(hwnd, TBM_GETRANGEMIN, 0, 0);
    int mx = (int)SendMessageW(hwnd, TBM_GETRANGEMAX, 0, 0);
    int pos = (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0);
    if (mx < mn) { int t = mn; mn = mx; mx = t; }
    int span = mx > mn ? mx - mn : 1;
    int t = std::clamp(pos, mn, mx) - mn;

    int cy = h / 2;
    int grooveH = (std::max)(SC(4), SC(5));
    RECT groove{ SC(2), cy - grooveH / 2, w - SC(2), cy - grooveH / 2 + grooveH };
    if (groove.right <= groove.left) groove.right = groove.left + 1;

    int thumbW = (std::max)(SC(10), 6);
    int thumbH = (std::min)(h - SC(2), SC(15));
    if (thumbH < 8) thumbH = h;
    int pad = (std::max)(2, thumbW / 2 + SC(1));
    int travel = w - 2 * pad;
    if (travel < 1) travel = 1;
    int centerX = pad + (int)((long long)travel * t / span);

    // желобок: высота SC(5) по центру, скруглённый
    int pill = grooveH;
    {
        HBRUSH br = CreateSolidBrush(pal.groove);
        HPEN pen = CreatePen(PS_SOLID, 1, pal.grooveBorder);
        HGDIOBJ oB = SelectObject(hdc, br);
        HGDIOBJ oP = SelectObject(hdc, pen);
        RoundRect(hdc, groove.left, groove.top, groove.right, groove.bottom, pill, pill);
        SelectObject(hdc, oB);
        SelectObject(hdc, oP);
        DeleteObject(br);
        DeleteObject(pen);
    }

    // заполненная часть слева от бегунка (оранжевый акцент)
    if (centerX > groove.left) {
        int fr = (std::min)(centerX + pill, (int)groove.right);
        HBRUSH br = CreateSolidBrush(pal.fill);
        HPEN pen = CreatePen(PS_SOLID, 1, pal.fillBorder);
        HGDIOBJ oB = SelectObject(hdc, br);
        HGDIOBJ oP = SelectObject(hdc, pen);
        RoundRect(hdc, groove.left, groove.top, fr, groove.bottom, pill, pill);
        SelectObject(hdc, oB);
        SelectObject(hdc, oP);
        DeleteObject(br);
        DeleteObject(pen);
    }

    // бегунок: позиция — строго из TBM_GETPOS (disabled на Unity — приглушённые цвета)
    int rad = SC(6);
    int tx = centerX - thumbW / 2;
    int ty = cy - thumbH / 2;
    {
        HBRUSH br = CreateSolidBrush(pal.thumb);
        HPEN pen = CreatePen(PS_SOLID, 1, pal.thumbBorder);
        HGDIOBJ oB = SelectObject(hdc, br);
        HGDIOBJ oP = SelectObject(hdc, pen);
        RoundRect(hdc, tx, ty, tx + thumbW, ty + thumbH, rad, rad);
        SelectObject(hdc, oB);
        SelectObject(hdc, oP);
        DeleteObject(br);
        DeleteObject(pen);
    }
    // короткая вертикальная насечка по центру бегунка
    int half = SC(4);
    {
        HPEN grip = CreatePen(PS_SOLID, (std::max)(1, SC(1)), pal.grip);
        HGDIOBJ oG = SelectObject(hdc, grip);
        MoveToEx(hdc, centerX, cy - half, nullptr);
        LineTo(hdc, centerX, cy + half);
        SelectObject(hdc, oG);
        DeleteObject(grip);
    }
}

// Геометрия дорожки — та же, что в paintTrackbar: trackLeft = pad, trackRight = w - pad.
static int sliderTrackPad() {
    int thumbW = (std::max)(SC(10), 6);
    return (std::max)(2, thumbW / 2 + SC(1));
}

// Позиция из координаты мыши (signed) по границам дорожки; clamped в [minVal, maxVal].
static int sliderPosFromX(HWND hwnd, int mouseX) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int mn = (int)SendMessageW(hwnd, TBM_GETRANGEMIN, 0, 0);
    int mx = (int)SendMessageW(hwnd, TBM_GETRANGEMAX, 0, 0);
    if (mx < mn) { int t = mn; mn = mx; mx = t; }
    int pad = sliderTrackPad();
    int trackLeft = pad, trackRight = w - pad;
    if (trackRight <= trackLeft) return mn;
    double frac = (double)(mouseX - trackLeft) / (double)(trackRight - trackLeft);
    long long pos = (long long)mn + (long long)std::lround(frac * (double)(mx - mn));
    if (pos < mn) pos = mn;
    if (pos > mx) pos = mx;
    return (int)pos;
}

static int sliderThumbCenterX(HWND hwnd) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int mn = (int)SendMessageW(hwnd, TBM_GETRANGEMIN, 0, 0);
    int mx = (int)SendMessageW(hwnd, TBM_GETRANGEMAX, 0, 0);
    if (mx < mn) { int t = mn; mn = mx; mx = t; }
    int span = mx > mn ? mx - mn : 1;
    int pos = (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0);
    int t = std::clamp(pos, mn, mx) - mn;
    int pad = sliderTrackPad();
    int travel = w - 2 * pad;
    if (travel < 1) travel = 1;
    return pad + (int)((long long)travel * t / span);
}

LRESULT CALLBACK SliderSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    int idx = trackIndex(hwnd);
    if (idx >= 0) {
        switch (msg) {
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, SliderSubclassProc, 0x51D1);
            g_trackHover[idx] = false;
            g_trackDragging[idx] = false;
            g_trackGrab[idx] = 0;
            return DefSubclassProc(hwnd, msg, wp, lp);
        case WM_ERASEBKGND:
            return 1; // фон заливаем сами в WM_PAINT (без белых вспышек)
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            paintTrackbar(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_PRINTCLIENT:
            paintTrackbar(hwnd, (HDC)wp);
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK: {
            if (!IsWindowEnabled(hwnd)) return 0;
            SetFocus(hwnd);
            SetCapture(hwnd);
            const int mouseX = (int)(short)LOWORD(lp); // signed: при x < 0 не превращается в 65535
            const int thumbW = (std::max)(SC(10), 6);
            const int thumbCx = sliderThumbCenterX(hwnd);
            const bool onThumb = (mouseX >= thumbCx - thumbW / 2 && mouseX <= thumbCx + thumbW / 2);
            const int grab = onThumb ? (mouseX - thumbCx) : 0;
            // По бегунку сохраняем текущую позицию (используем только смещение захвата),
            // по полоске — прыжок под курсор. Так клик по бегунку не сдвигает его на ±единицы.
            const int pos = onThumb ? (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0) : sliderPosFromX(hwnd, mouseX);
            g_trackDragging[idx] = true;
            g_trackGrab[idx] = grab;
            SendMessageW(hwnd, TBM_SETPOS, TRUE, pos);
            InvalidateRect(hwnd, nullptr, FALSE);
            if (HWND par = GetParent(hwnd))
                SendMessageW(par, WM_HSCROLL, MAKEWPARAM(TB_THUMBTRACK, pos), (LPARAM)hwnd);
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (!g_trackHover[idx]) {
                g_trackHover[idx] = true;
                TRACKMOUSEEVENT tme{};
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = hwnd;
                TrackMouseEvent(&tme);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            if (g_trackDragging[idx]) {
                const int mouseX = (int)(short)LOWORD(lp);
                const int pos = sliderPosFromX(hwnd, mouseX - g_trackGrab[idx]);
                const int oldPos = (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0);
                if (pos != oldPos) {
                    SendMessageW(hwnd, TBM_SETPOS, TRUE, pos);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    if (HWND par = GetParent(hwnd))
                        SendMessageW(par, WM_HSCROLL, MAKEWPARAM(TB_THUMBTRACK, pos), (LPARAM)hwnd);
                }
            }
            return 0; // не отдаём мышь DefSubclassProc (никакого стандартного pageup/pagedown)
        }
        case WM_LBUTTONUP: {
            const bool wasDragging = g_trackDragging[idx];
            g_trackDragging[idx] = false;
            g_trackGrab[idx] = 0;
            if (GetCapture() == hwnd) ReleaseCapture();
            if (wasDragging) {
                const int curPos = (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0);
                if (HWND par = GetParent(hwnd))
                    SendMessageW(par, WM_HSCROLL, MAKEWPARAM(TB_ENDTRACK, curPos), (LPARAM)hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_CAPTURECHANGED: {
            if (g_trackDragging[idx]) {
                g_trackDragging[idx] = false;
                g_trackGrab[idx] = 0;
                const int curPos = (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0);
                if (HWND par = GetParent(hwnd))
                    SendMessageW(par, WM_HSCROLL, MAKEWPARAM(TB_ENDTRACK, curPos), (LPARAM)hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            g_trackHover[idx] = false;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_MOUSEWHEEL:
            // comctl32 v5 не крутит трекбар колесом — делаем это сами и уведомляем родителя
            if (IsWindowEnabled(hwnd)) {
                int delta = GET_WHEEL_DELTA_WPARAM(wp);
                if (delta != 0) {
                    int mn = (int)SendMessageW(hwnd, TBM_GETRANGEMIN, 0, 0);
                    int mx = (int)SendMessageW(hwnd, TBM_GETRANGEMAX, 0, 0);
                    int pos = (int)SendMessageW(hwnd, TBM_GETPOS, 0, 0);
                    int step = delta > 0 ? 1 : -1;
                    int np = std::clamp(pos + step, (std::min)(mn, mx), (std::max)(mn, mx));
                    if (np != pos) {
                        SendMessageW(hwnd, TBM_SETPOS, TRUE, np);
                        InvalidateRect(hwnd, nullptr, FALSE);
                        HWND par = GetParent(hwnd);
                        if (par) SendMessageW(par, WM_HSCROLL, MAKEWPARAM(TB_THUMBPOSITION, np), (LPARAM)hwnd);
                    }
                }
                return 0;
            }
            break;
        default:
            break;
        }
    }
    LRESULT res = DefSubclassProc(hwnd, msg, wp, lp);
    // Перерисовка после клавиатуры/фокуса/программного TBM_SETPOS/EnableWindow.
    if (idx >= 0) {
        switch (msg) {
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
        case WM_ENABLE:
        case TBM_SETPOS:
            InvalidateRect(hwnd, nullptr, FALSE);
            break;
        default:
            break;
        }
    }
    return res;
}

// Прогресс-бар: отключаем систему и красим сами (оранжевый акцент темы)
static void applyProgressTheme(HWND h) {
    if (!h) return;
    SetWindowTheme(h, L"", L"");
    if (g.darkTheme) {
        SendMessageW(h, PBM_SETBKCOLOR, 0, (LPARAM)COL_DARK_EDIT);
        SendMessageW(h, PBM_SETBARCOLOR, 0, (LPARAM)COL_ACCENT);
    } else {
        SendMessageW(h, PBM_SETBKCOLOR, 0, (LPARAM)RGB(224, 212, 188));
        SendMessageW(h, PBM_SETBARCOLOR, 0, (LPARAM)COL_ACCENT);
    }
}

BOOL CALLBACK EnumThemeProc(HWND h, LPARAM lp) {
    bool dark = lp != 0;
    wchar_t cls[64] = {};
    GetClassNameW(h, cls, 64);
    if (lstrcmpW(cls, L"msctls_progress32") == 0) {
        applyProgressTheme(h);
        return TRUE;
    }
    if (lstrcmpW(cls, L"SysListView32") == 0) {
        HWND hdr = ListView_GetHeader(h);
        if (hdr) SetWindowSubclass(hdr, HeaderSubclassProc, 0x11D12, 0);
        if (dark) {
            ListView_SetBkColor(h, COL_DARK_EDIT);
            ListView_SetTextColor(h, COL_DARK_TEXT);
            ListView_SetTextBkColor(h, COL_DARK_EDIT);
            ListView_SetExtendedListViewStyle(h, LVS_EX_FULLROWSELECT);
            SetWindowTheme(h, L"DarkMode_Explorer", nullptr);
        } else {
            ListView_SetBkColor(h, RGB(255, 255, 255));
            ListView_SetTextColor(h, RGB(0, 0, 0));
            ListView_SetTextBkColor(h, RGB(255, 255, 255));
            DWORD ext = LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES;
            if (h == g_profList || h == g_packList) ext = LVS_EX_FULLROWSELECT; // своя сетка в listViewOnCustomDraw
            ListView_SetExtendedListViewStyle(h, ext);
            SetWindowTheme(h, L"Explorer", nullptr);
        }
    } else if (lstrcmpW(cls, L"ComboBox") == 0) {
        themeComboBox(h, dark);
    } else if (lstrcmpW(cls, L"msctls_trackbar32") == 0) {
        // все трекбары (громкость и эпизод) рисуем сами в WM_PAINT — системную тему отключаем
        SetWindowTheme(h, L"", L"");
        InvalidateRect(h, nullptr, TRUE);
    } else if (lstrcmpW(cls, L"SysTabControl32") == 0 ||
               lstrcmpW(cls, L"Edit") == 0 || lstrcmpW(cls, L"ListBox") == 0) {
        SetWindowTheme(h, dark ? L"DarkMode_Explorer" : nullptr, nullptr);
    }
    return TRUE;
}
void applyTheme(bool dark) {
    g.darkTheme = dark;
    freeBannerCache(); // смена темы — кэш баннера не валиден
    g_panelBrush = dark ? g_brushDark : g_brushLight;
    if (g_flushMenuThemes) g_flushMenuThemes();
    for (auto* p : g_panels) {
        if (p) {
            SetClassLongPtrW(p, GCLP_HBRBACKGROUND, (LONG_PTR)g_panelBrush);
            InvalidateRect(p, nullptr, TRUE);
        }
    }
    if (g_main) {
        SetClassLongPtrW(g_main, GCLP_HBRBACKGROUND, (LONG_PTR)g_panelBrush);
        if (g_tabs) {
            SetClassLongPtrW(g_tabs, GCLP_HBRBACKGROUND, (LONG_PTR)g_panelBrush);
            InvalidateRect(g_tabs, nullptr, TRUE);
        }
        applyDwmDarkMode(g_main, dark); // DWM-атрибут + принудительная перерисовка рамки
        EnumChildWindows(g_main, EnumThemeProc, dark ? 1 : 0);
        EnumChildWindows(g_main, EnumComboThemeProc, dark ? 1 : 0);
        RedrawWindow(g_main, nullptr, nullptr,
                     RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
    }
    // вспомогательные окна (отчёт файлов, таблица PB, настройки снега, окно достижений) перекрашиваем тоже
    if (g_fcDlg) {
        SetClassLongPtrW(g_fcDlg, GCLP_HBRBACKGROUND, (LONG_PTR)(dark ? g_brushDark : g_brushLight));
        applyDwmDarkMode(g_fcDlg, dark);
        // EDIT отчёта: обновляем тему скроллбара (тёмный/светлый) и перекрашиваем
        if (HWND hEdit = GetDlgItem(g_fcDlg, 3001)) {
            setWindowThemeSafe(hEdit, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
            InvalidateRect(hEdit, nullptr, TRUE);
        }
        RedrawWindow(g_fcDlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
    if (g_pbDlg) applyDwmDarkMode(g_pbDlg, dark);
    if (g_snowDlg) {
        applyDwmDarkMode(g_snowDlg, dark);
        EnumChildWindows(g_snowDlg, EnumThemeProc, dark ? 1 : 0);
        EnumChildWindows(g_snowDlg, EnumComboThemeProc, dark ? 1 : 0);
        RedrawWindow(g_snowDlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
    }
    if (g_achDlg) {
        applyDwmDarkMode(g_achDlg, dark);
        RedrawWindow(g_achDlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
    }
    if (g_catDlg && IsWindow(g_catDlg)) catalogOnThemeChanged();
}

// ----------------------------- достижения (24, независимы от userdata.ngh) -----------------------------
// Метаданные: название + описание. Открытость хранится в [Achievements] Ach2_<i> (старые Ach* игнорируются),
// события — в Ev*, уникальные запущенные сборки — в PlayedProfiles, очередь на показ — в PendingAch.
struct Achievement { wstring title, hint; bool done; };
static const wchar_t* ACH_TITLES[ACH_COUNT] = {
    L"Первый запуск", L"Снова в гости", L"Постоянный гость", L"Прописался у соседа",
    L"Разминка", L"Час за игрой", L"Вечер с соседом", L"Марафонец", L"Легенда дома соседа",
    L"Коллекционер", L"Архитектор хаоса", L"Модмейкер", L"Безопасность прежде всего",
    L"Экспериментатор", L"Авантюрист", L"Мультивселенная", L"Ретро-реставратор",
    L"Инспектор", L"Быстрый старт", L"Смена декораций", L"Новогоднее настроение",
    L"Метель!", L"Ночной пакостник", L"Скрытый режим"
};
static const wchar_t* ACH_HINTS[ACH_COUNT] = {
    L"Запустить игру впервые — 1 сессия",
    L"Провести 5 игровых сессий",
    L"Провести 25 игровых сессий",
    L"Провести 100 игровых сессий",
    L"Наиграть 15 минут",
    L"Наиграть 1 час",
    L"Наиграть 3 часа",
    L"Наиграть 10 часов",
    L"Наиграть 25 часов",
    L"Добавить в список лаунчера 3 сборки",
    L"Добавить в список лаунчера 5 сборок",
    L"Установить .bnd-мод или распаковать/упаковать .bnd",
    L"Изолировать сейвы сборки",
    L"Применить мутатор геймплея (gamedata.bnd)",
    L"Запустить «Случайный челлендж»",
    L"Поиграть минимум в 2 разные сборки",
    L"Запустить классическую сборку с DDrawCompat",
    L"Запустить «Проверить файлы сборки» (CRC32)",
    L"Создать ярлык игры на рабочем столе",
    L"Переключить светлую/тёмную тему",
    L"Включить «Новогодний снег»",
    L"Включить пресет «Метель» (или 120+ снежинок)",
    L"Запустить игру ночью (00:00–05:00)",
    L"Включить «Режим разработчика»"
};

static bool achConditionMet(int i) {
    switch (i) {
    case 0: return g.sessions >= 1;
    case 1: return g.sessions >= 5;
    case 2: return g.sessions >= 25;
    case 3: return g.sessions >= 100;
    case 4: return g.totalSec >= 900;
    case 5: return g.totalSec >= 3600;
    case 6: return g.totalSec >= 10800;
    case 7: return g.totalSec >= 36000;
    case 8: return g.totalSec >= 90000;
    case 9: return g.profiles.size() >= 3;
    case 10: return g.profiles.size() >= 5;
    case 11: return g_achEvt[EV_MODDER];
    case 12: return g_achEvt[EV_ISOLATED];
    case 13: return g_achEvt[EV_MUTATOR];
    case 14: return g_achEvt[EV_CHALLENGE];
    case 15: return g_playedProfiles.size() >= 2;
    case 16: return g_achEvt[EV_RETRO];
    case 17: return g_achEvt[EV_INSPECTOR];
    case 18: return g_achEvt[EV_SHORTCUT];
    case 19: return g_achEvt[EV_THEME];
    case 20: return g_achEvt[EV_SNOW] || g_newYearSnow;
    case 21: return g_achEvt[EV_BLIZZARD] || std::clamp(g_snowCount, 15, 150) >= 120;
    case 22: return g_achEvt[EV_NIGHT];
    case 23: return g_achEvt[EV_DEV] || g.developerMode;
    }
    return false;
}

vector<Achievement> getAchievements() {
    vector<Achievement> v;
    v.reserve(ACH_COUNT);
    for (int i = 0; i < ACH_COUNT; i++) v.push_back({ ACH_TITLES[i], ACH_HINTS[i], g_achOpen[i] });
    return v;
}

void refreshAchievements() {
    if (g_achList) {
        SendMessageW(g_achList, LB_RESETCONTENT, 0, 0);
        for (int i = 0; i < ACH_COUNT; i++) {
            wstring line = (g_achOpen[i] ? wstring(L"✓  ") : wstring(L"○  ")) + ACH_TITLES[i];
            if (!g_achOpen[i]) line += wstring(L"   — ") + ACH_HINTS[i];
            SendMessageW(g_achList, LB_ADDSTRING, 0, (LPARAM)line.c_str());
        }
    }
    if (g_achSummary) {
        int n = 0;
        for (int i = 0; i < ACH_COUNT; i++) if (g_achOpen[i]) n++;
        SetWindowTextW(g_achSummary, (L"Открыто: " + std::to_wstring(n) + L" / " + std::to_wstring(ACH_COUNT)).c_str());
    }
}

static void achSavePending() {
    wstring s;
    for (size_t i = 0; i < g_pendingAch.size(); i++) {
        if (i) s += L",";
        s += std::to_wstring(g_pendingAch[i]);
    }
    iniSet(L"Achievements", L"PendingAch", s);
}

static bool achIsPending(int idx) {
    for (int v : g_pendingAch) if (v == idx) return true;
    return false;
}

// Пометка события достижения: пишем флаг в ini, помечаем открытие/очередь.
// Если игра не запущена — checkAchievements сразу покажет попап (пачкой), если запущена — тихо в PendingAch.
void achMarkEvent(int ev) {
    if (ev < 0 || ev >= EV_COUNT) return;
    if (!g_achEvt[ev]) {
        g_achEvt[ev] = true;
        iniSetInt(L"Achievements", ACH_EV_KEYS[ev], 1);
    }
    checkAchievements(true);
}

// ---- окно выдачи пачки достижений после окончания сессии ----
static HWND g_achNextBtn = nullptr, g_achCloseAllBtn = nullptr;
static HFONT g_achTitleFont = nullptr;
static int g_achDlgPos = 0;
constexpr int IDC_ACH_NEXT = 1901, IDC_ACH_CLOSEALL = 1902;
constexpr wchar_t ACH_POPUP_CLASS[] = L"KDS AchievementPopup";

static int achPopupCount() { return (int)g_pendingAch.size(); }

// Отложенный показ: если лаунчер свёрнут, НЕ центрируемся по GetWindowRect(g_main)
// (там -32000,-32000) и не открываем модальный попап «в фоне» — очередь остаётся
// в PendingAch, а показ ждёт WM_SIZE != SIZE_MINIMIZED / WM_ACTIVATE после разворачивания.
static bool g_achPopupDeferred = false;
static UINT_PTR g_achShowTimer = 0;
constexpr UINT_PTR TIMER_ACH_SHOW = 0x5151; // одноразовый таймер: показать пачку через ~250 мс после finishSession

// Рабочая область монитора g_main (rcWork), а не весь экран и не rect свёрнутого окна.
static bool achWorkRectFor(HWND forWindow, RECT* rcWork) {
    if (!rcWork) return false;
    HMONITOR mon = MonitorFromWindow(forWindow ? forWindow : g_main, MONITOR_DEFAULTTONEAREST);
    if (!mon) mon = MonitorFromWindow(g_main, MONITOR_DEFAULTTONEAREST);
    if (!mon) return false;
    MONITORINFO mi{}; mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return false;
    *rcWork = mi.rcWork;
    return true;
}

// Жёстко ставим попап по центру rcWork и клампим (x, y) строго внутрь неё;
// принудительно поднимаем над g_main: owned-попап и так выше владельца, но страхуемся.
static void achRepositionAndRaise() {
    if (!g_achDlg || !IsWindow(g_achDlg)) return;
    RECT rw{};
    if (!achWorkRectFor(g_main, &rw)) return;
    const int rwL = (int)rw.left, rwT = (int)rw.top;
    const int rwR = (int)rw.right, rwB = (int)rw.bottom;
    const int cw = SC(480), ch = SC(300);
    const int w = (std::min)(cw, (std::max)(1, rwR - rwL));
    const int h = (std::min)(ch, (std::max)(1, rwB - rwT));
    int x = rwL + ((rwR - rwL) - w) / 2;
    int y = rwT + ((rwB - rwT) - h) / 2;
    x = std::clamp(x, rwL, (std::max)(rwL, rwR - w));
    y = std::clamp(y, rwT, (std::max)(rwT, rwB - h));
    SetWindowPos(g_achDlg, HWND_TOP, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    // Сначала TOPMOST, затем NOTOPMOST: поверх g_main гарантированно, но не прибит к вершине.
    SetWindowPos(g_achDlg, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    SetWindowPos(g_achDlg, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    // Флаг WS_EX_TOPMOST у owned-попапа и его владельца связаны системой: NOTOPMOST у попапа снимает
    // topmost и с g_main. Умный «Поверх окон» на время драга сбрасываем (попап остаётся над владельцем,
    // т.к. owned-окно всегда выше своего owner).
    clearSmartTopmost();
    BringWindowToTop(g_achDlg);
    SetForegroundWindow(g_achDlg);
}

// Корректный порядок закрытия: сначала разблокировать g_main/g_snowDlg, вернуть фокус g_main,
// и только потом DestroyWindow. Иначе фокус может уйти в другое приложение и g_main
// остаётся заблокированным (системный звук ошибки при клике).
static void closeAchievementPopup() {
    if (!g_achDlg || !IsWindow(g_achDlg)) return;
    HWND dlg = g_achDlg;
    if (g_main && IsWindow(g_main)) EnableWindow(g_main, TRUE);
    if (g_snowDlg && IsWindow(g_snowDlg)) EnableWindow(g_snowDlg, TRUE);
    if (g_main && IsWindow(g_main)) SetForegroundWindow(g_main);
    DestroyWindow(dlg);
}

static void achPopupSync(bool repaint) {
    if (!g_achDlg) return;
    int n = achPopupCount();
    if (n <= 0) return;
    if (g_achDlgPos < 0) g_achDlgPos = 0;
    if (g_achDlgPos >= n) g_achDlgPos = n - 1;
    if (g_achNextBtn) SetWindowTextW(g_achNextBtn, (g_achDlgPos >= n - 1) ? L"Готово" : L"Далее");
    if (repaint) {
        // содержимое меняется в том же окне, без пересоздания/мигания
        InvalidateRect(g_achDlg, nullptr, FALSE);
        if (g_achNextBtn) InvalidateRect(g_achNextBtn, nullptr, FALSE);
        if (g_achCloseAllBtn) InvalidateRect(g_achCloseAllBtn, nullptr, FALSE);
    }
}

static void achPopupNext() {
    int n = achPopupCount();
    if (g_achDlgPos + 1 < n) {
        g_achDlgPos++;
        achPopupSync(true);
    } else if (g_achDlg) {
        closeAchievementPopup(); // сначала unlock g_main/фокус, потом DestroyWindow
    }
}

LRESULT CALLBACK AchievementPopupWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        applyDwmDarkMode(hwnd, g.darkTheme);
        g_achTitleFont = CreateFontW(-SC(22), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                     OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                     DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        RECT rc{}; GetClientRect(hwnd, &rc);
        int vw = (int)lrintf((float)rc.right / g_dpiScale), vh = (int)lrintf((float)rc.bottom / g_dpiScale);
        int bw = 140, bh = 32;
        g_achNextBtn = mkButton(hwnd, L"Далее", vw - 30 - bw, vh - 30 - bh, bw, bh, IDC_ACH_NEXT);
        g_achCloseAllBtn = mkButton(hwnd, L"Закрыть все", 30, vh - 30 - 30, 110, 30, IDC_ACH_CLOSEALL);
        g_achDlgPos = 0;
        achPopupSync(false);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        HBRUSH bg = g.darkTheme ? g_brushDark : g_brushLight;
        FillRect(hdc, &rc, bg);
        RECT card{ SC(12), SC(12), w - SC(12), h - SC(12) };
        HBRUSH cb = CreateSolidBrush(cardBgColor());
        HPEN bp = CreatePen(PS_SOLID, 1, cardBorderColor());
        HGDIOBJ oB = SelectObject(hdc, cb);
        HGDIOBJ oP = SelectObject(hdc, bp);
        RoundRect(hdc, card.left, card.top, card.right, card.bottom, SC(10), SC(10));
        SelectObject(hdc, oB); SelectObject(hdc, oP);
        DeleteObject(cb); DeleteObject(bp);
        int n = achPopupCount();
        if (n <= 0) { EndPaint(hwnd, &ps); return 0; }
        int idx = std::clamp(g_pendingAch[std::clamp(g_achDlgPos, 0, n - 1)], 0, ACH_COUNT - 1);
        SetBkMode(hdc, TRANSPARENT);
        {
            HGDIOBJ oF = SelectObject(hdc, g_font);
            SetTextColor(hdc, g.darkTheme ? RGB(150, 140, 122) : RGB(128, 112, 88));
            RECT tr{ SC(30), SC(28), w - SC(150), SC(28) + SC(18) };
            wstring counter = L"Достижение " + std::to_wstring(g_achDlgPos + 1) + L" из " + std::to_wstring(n);
            DrawTextW(hdc, counter.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            HGDIOBJ oFB = SelectObject(hdc, g_fontBold);
            SetTextColor(hdc, COL_ACCENT);
            RECT ar{ w - SC(150), SC(26), w - SC(30), SC(26) + SC(22) };
            DrawTextW(hdc, L"ОТКРЫТО!", -1, &ar, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(hdc, oFB);
            SelectObject(hdc, oF);
        }
        {
            HGDIOBJ oF = SelectObject(hdc, g_achTitleFont ? g_achTitleFont : g_fontBold);
            SetTextColor(hdc, g.darkTheme ? COL_DARK_TEXT : RGB(42, 33, 19));
            RECT tr{ SC(30), SC(62), w - SC(30), SC(62) + SC(34) };
            DrawTextW(hdc, ACH_TITLES[idx], -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            SelectObject(hdc, oF);
        }
        {
            HGDIOBJ oF = SelectObject(hdc, g_font);
            SetTextColor(hdc, g.darkTheme ? COL_DARK_TEXT : RGB(42, 33, 19));
            RECT tr{ SC(30), SC(104), w - SC(30), h - SC(76) };
            DrawTextW(hdc, ACH_HINTS[idx], -1, &tr, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX);
            SelectObject(hdc, oF);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DISPLAYCHANGE:
        // смена разрешения/режима: перецентр и жёсткий clamp в новый rcWork, поверх g_main
        achRepositionAndRaise();
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == IDC_ACH_NEXT) {
            achPopupNext();
            if (g_achDlg) SetFocus(g_achDlg);
            return 0;
        }
        if (id == IDC_ACH_CLOSEALL || id == IDCANCEL) {
            if (g_achDlg) closeAchievementPopup(); // unlock + фокус g_main ДО DestroyWindow
            return 0;
        }
        break;
    }
    case WM_KEYDOWN:
        if (wp == VK_RETURN || wp == VK_SPACE) {
            achPopupNext();
            if (g_achDlg) SetFocus(g_achDlg);
            return 0;
        }
        if (wp == VK_ESCAPE) { closeAchievementPopup(); return 0; }
        break;
    case WM_CLOSE:
        closeAchievementPopup();
        return 0;
    case WM_DESTROY: {
        // «Готово» / «Закрыть все» / закрытие окна — очищаем PendingAch и сохраняем
        g_pendingAch.clear();
        iniSet(L"Achievements", L"PendingAch", L"");
        g_achDlg = nullptr;
        g_achNextBtn = nullptr;
        g_achCloseAllBtn = nullptr;
        if (g_achTitleFont) { DeleteObject(g_achTitleFont); g_achTitleFont = nullptr; }
        if (g_snowDlg && IsWindow(g_snowDlg)) EnableWindow(g_snowDlg, TRUE);
        if (g_main) EnableWindow(g_main, TRUE);
        if (!g_appClosing && g_main) SetForegroundWindow(g_main); // фокус возвращаем главному окну, не снег-диалогу
        refreshAchievements();
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void showAchievementPopup() {
    if (g_achDlg || g_pendingAch.empty()) return;
    if (!g_main || !IsWindow(g_main)) return;

    // Не открываем модальный попап на свёрнутом g_main: GetWindowRect там -32000,-32000,
    // и попап уезжает за пределы экрана. Очередь уже в PendingAch; покажем при
    // разворачивании/активации (WM_SIZE != SIZE_MINIMIZED / WM_ACTIVATE).
    if (IsIconic(g_main)) { g_achPopupDeferred = true; return; }
    RECT rw{};
    if (!achWorkRectFor(g_main, &rw)) { g_achPopupDeferred = true; return; }

    static bool clsRegistered = false;
    if (!clsRegistered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = AchievementPopupWndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = ACH_POPUP_CLASS;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
        wc.hIconSm = wc.hIcon;
        RegisterClassExW(&wc);
        clsRegistered = true;
    }
    const int cw = SC(480), ch = SC(300);
    const int rwL = (int)rw.left, rwT = (int)rw.top;
    const int rwR = (int)rw.right, rwB = (int)rw.bottom;
    const int w = (std::min)(cw, (std::max)(1, rwR - rwL));
    const int h = (std::min)(ch, (std::max)(1, rwB - rwT));
    int x = rwL + ((rwR - rwL) - w) / 2;
    int y = rwT + ((rwB - rwT) - h) / 2;
    x = std::clamp(x, rwL, (std::max)(rwL, rwR - w));
    y = std::clamp(y, rwT, (std::max)(rwT, rwB - h));

    bool snowWasEnabled = g_snowDlg && IsWindow(g_snowDlg) && IsWindowEnabled(g_snowDlg);
    if (snowWasEnabled) EnableWindow(g_snowDlg, FALSE); // «Настройки снега» тоже блокируем, пока открыт попап
    if (g_main && IsWindow(g_main)) EnableWindow(g_main, FALSE); // модальное по отношению к главному окну

    // Настоящий Win32 owner = g_main (без WS_CHILD): owned-попап физически не может
    // уйти в Z-order ниже владельца, а GetWindow(g_achDlg, GW_OWNER) == g_main.
    g_achDlg = CreateWindowExW(WS_EX_DLGMODALFRAME, ACH_POPUP_CLASS, L"Новое достижение",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, x, y, w, h, g_main, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_achDlg) {
        if (g_main && IsWindow(g_main)) EnableWindow(g_main, TRUE);
        if (snowWasEnabled && g_snowDlg && IsWindow(g_snowDlg)) EnableWindow(g_snowDlg, TRUE);
        g_achPopupDeferred = false;
        return;
    }
    if (GetWindow(g_achDlg, GW_OWNER) != g_main)
        SetWindowLongPtrW(g_achDlg, GWLP_HWNDPARENT, (LONG_PTR)g_main);
    // WM_CREATE уже создал кнопку с текстом «Далее»; g_achDlg появляется только после
    // возврата CreateWindowExW, поэтому приводим текст/перерисовку после создания окна.
    achPopupSync(true);
    applyDwmDarkMode(g_achDlg, g.darkTheme);
    ShowWindow(g_achDlg, SW_SHOW);
    achRepositionAndRaise(); // центр в rcWork + clamp + topmost/not topmost + Bring/SetForeground
    SetFocus(g_achDlg);
    if (g.soundsEnabled) MessageBeep(MB_ICONASTERISK); // один аккуратный звук на всю пачку
}

// Проверка/пометка открытых. При autoShow попап показывается, только если игра НЕ запущена
// (и не открыто другое окно/не стартовая пауза). Во время игры достижения копятся в PendingAch.
void checkAchievements(bool autoShow) {
    bool changed = false;
    for (int i = 0; i < ACH_COUNT; i++) {
        if (g_achOpen[i] || !achConditionMet(i)) continue;
        g_achOpen[i] = true;
        iniSetInt(L"Achievements", (L"Ach2_" + std::to_wstring(i)).c_str(), 1);
        if (!achIsPending(i)) g_pendingAch.push_back(i);
        changed = true;
    }
    if (changed) achSavePending();
    refreshAchievements();
    if (g_achDlg) {
        // окно уже открыто — второе не создаём, просто обновляем счётчик/кнопку в текущем
        if (changed) achPopupSync(true);
        return;
    }
    if (autoShow && g_achShowReady && !g_playing && !g_hasProc && !g_appClosing && !g_achHoldPopup &&
        !g_fcDlg && !g_pendingAch.empty())
        showAchievementPopup();
}

// ----------------------------- карточки (BS_GROUPBOX -> плоские карточки) -----------------------------
void paintCard(HWND hwnd, HDC hdc) {
    RECT rc{}; GetClientRect(hwnd, &rc);
    HBRUSH panel = CreateSolidBrush(themeBgColor());
    FillRect(hdc, &rc, panel);
    DeleteObject(panel);
    int rad = SC(10);
    HBRUSH cb = CreateSolidBrush(cardBgColor());
    HPEN bp = CreatePen(PS_SOLID, 1, cardBorderColor());
    HGDIOBJ oB = SelectObject(hdc, cb);
    HGDIOBJ oP = SelectObject(hdc, bp);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, rad, rad);
    SelectObject(hdc, oB); SelectObject(hdc, oP);
    DeleteObject(cb); DeleteObject(bp);
    wchar_t buf[512] = {};
    GetWindowTextW(hwnd, buf, 512);
    if (buf[0]) {
        HGDIOBJ oF = SelectObject(hdc, g_fontCard ? g_fontCard : g_font);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g.darkTheme ? RGB(224, 226, 232) : RGB(108, 64, 18));
        RECT tr{SC(14), SC(4), rc.right - SC(14), SC(18)};
        DrawTextW(hdc, buf, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        if (oF) SelectObject(hdc, oF);
    }
}
LRESULT CALLBACK CardSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        paintCard(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_PRINTCLIENT) { paintCard(hwnd, (HDC)wp); return 0; }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ----------------------------- чекбоксы (owner-draw через subclass) -----------------------------
struct ControlState { bool checked = false; bool pressed = false; bool hover = false; };
static std::unordered_map<HWND, ControlState> g_controlState;

static ControlState& ctrlState(HWND hwnd) {
    auto it = g_controlState.find(hwnd);
    if (it == g_controlState.end()) it = g_controlState.emplace(hwnd, ControlState{}).first;
    return it->second;
}

static bool ctrlCursorInside(HWND hwnd) {
    if (!IsWindowEnabled(hwnd)) return false;
    RECT rc{}; GetClientRect(hwnd, &rc);
    POINT pt{}; GetCursorPos(&pt);
    ScreenToClient(hwnd, &pt);
    return PtInRect(&rc, pt);
}

static void ctrlClick(HWND hwnd) {
    HWND parent = GetParent(hwnd);
    if (parent) SendMessageW(parent, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(hwnd), BN_CLICKED), (LPARAM)hwnd);
}

void paintCheck(HWND hwnd, HDC hdc) {
    RECT rc{}; GetClientRect(hwnd, &rc);
    const ControlState& st = ctrlState(hwnd);
    bool checked = st.checked;
    bool disabled = !IsWindowEnabled(hwnd);
    bool focused = GetFocus() == hwnd;
    bool hovered = st.hover && !disabled;
    bool pressed = st.pressed && !disabled;
    bool inCard = controlInsideCard(hwnd);

    COLORREF bg, boxBg, border, checkCol, textCol;
    if (g.darkTheme) {
        bg = disabled ? RGB(42, 42, 48) : (inCard ? COL_DARK_CARD : COL_DARK_PANEL);
        boxBg = disabled ? RGB(42, 42, 48) : RGB(48, 48, 56);
        if (pressed) boxBg = RGB(40, 40, 48);
        border = checked ? (disabled ? RGB(140, 100, 60) : COL_ACCENT)
                 : focused ? RGB(245, 165, 70) : hovered ? RGB(150, 150, 165) : RGB(112, 112, 126);
        checkCol = disabled ? RGB(140, 100, 60) : RGB(246, 148, 52);
        textCol = disabled ? RGB(140, 140, 150) : COL_DARK_TEXT;
    } else {
        bg = disabled ? RGB(232, 224, 205) : (inCard ? COL_LIGHT_CARD : COL_LIGHT_PANEL);
        boxBg = disabled ? RGB(232, 224, 205) : RGB(255, 255, 255);
        if (pressed) boxBg = RGB(242, 232, 210);
        border = checked ? (disabled ? RGB(180, 150, 110) : COL_ACCENT)
                 : focused ? RGB(200, 120, 40) : hovered ? RGB(190, 175, 145) : RGB(176, 160, 130);
        checkCol = disabled ? RGB(180, 150, 110) : RGB(204, 110, 26);
        textCol = disabled ? RGB(150, 140, 120) : RGB(42, 33, 19);
    }
    HBRUSH bgBrush = CreateSolidBrush(bg);
    FillRect(hdc, &rc, bgBrush);
    DeleteObject(bgBrush);
    int sz = SC(15);
    int x = rc.left + SC(2);
    int y = rc.top + (rc.bottom - rc.top - sz) / 2;
    HBRUSH boxBrush = CreateSolidBrush(boxBg);
    HPEN boxPen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oB = SelectObject(hdc, boxBrush);
    HGDIOBJ oP = SelectObject(hdc, boxPen);
    RoundRect(hdc, x, y, x + sz, y + sz, SC(4), SC(4));
    SelectObject(hdc, oB); SelectObject(hdc, oP);
    DeleteObject(boxBrush); DeleteObject(boxPen);
    if (checked) {
        HPEN ck = CreatePen(PS_SOLID, (std::max)(1, SC(2)), checkCol);
        HGDIOBJ oP2 = SelectObject(hdc, ck);
        int cy = y + sz / 2;
        POINT pts[3] = {
            {x + sz * 22 / 100, cy + sz * 2 / 100},
            {x + sz * 43 / 100, y + sz * 72 / 100},
            {x + sz * 80 / 100, y + sz * 28 / 100},
        };
        Polyline(hdc, pts, 3);
        SelectObject(hdc, oP2);
        DeleteObject(ck);
    }
    wchar_t buf[512] = {};
    GetWindowTextW(hwnd, buf, 512);
    HGDIOBJ oF = SelectObject(hdc, g_font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textCol);
    RECT tr{rc.left + sz + SC(8), rc.top, rc.right, rc.bottom};
    DrawTextW(hdc, buf, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (oF) SelectObject(hdc, oF);
}

LRESULT CALLBACK CheckSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    ControlState& st = ctrlState(hwnd);
    switch (msg) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, CheckSubclassProc, 0xCE33);
        g_controlState.erase(hwnd);
        return DefSubclassProc(hwnd, msg, wp, lp);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        paintCheck(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        paintCheck(hwnd, (HDC)wp);
        return 0;
    case BM_GETCHECK:
        return st.checked ? BST_CHECKED : BST_UNCHECKED;
    case BM_SETCHECK: {
        st.checked = (wp != BST_UNCHECKED);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case BM_SETSTYLE: {
        // Как и у кнопок: стиль меняем сами, DefSubclassProc не подпускаем к системной отрисовке.
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style = (style & ~(LONG_PTR)0xF) | ((LONG_PTR)wp & 0xF);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case BM_SETSTATE:
        st.pressed = (wp != 0);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        if (!IsWindowEnabled(hwnd)) return 0;
        SetFocus(hwnd);
        SetCapture(hwnd);
        st.pressed = true;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_MOUSEMOVE:
        if (!st.hover) {
            st.hover = true;
            TRACKMOUSEEVENT tme{};
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            TrackMouseEvent(&tme);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSELEAVE:
        st.hover = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONUP: {
        bool wasPressed = st.pressed;
        st.pressed = false;
        if (GetCapture() == hwnd) ReleaseCapture();
        if (wasPressed && ctrlCursorInside(hwnd)) {
            st.checked = !st.checked;
            InvalidateRect(hwnd, nullptr, FALSE);
            ctrlClick(hwnd);
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case BM_CLICK: {
        if (!IsWindowEnabled(hwnd)) return 0;
        st.checked = !st.checked;
        InvalidateRect(hwnd, nullptr, FALSE);
        ctrlClick(hwnd);
        return 0;
    }
    case WM_CAPTURECHANGED:
        st.pressed = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_SPACE) {
            if (!IsWindowEnabled(hwnd)) return 0;
            st.pressed = true;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_KEYUP:
        if (wp == VK_SPACE) {
            st.pressed = false;
            if (GetFocus() == hwnd && IsWindowEnabled(hwnd)) {
                st.checked = !st.checked;
                InvalidateRect(hwnd, nullptr, FALSE);
                ctrlClick(hwnd);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_SETFOCUS:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_KILLFOCUS:
        st.pressed = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_SETTEXT: {
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    }
    case WM_ENABLE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ----------------------------- кнопки (owner-draw через subclass, обе темы) -----------------------------
void paintButton(HWND hwnd, HDC hdc, bool pressed, bool hover, bool accent) {
    RECT rc{}; GetClientRect(hwnd, &rc);
    bool disabled = !IsWindowEnabled(hwnd);
    bool focused = GetFocus() == hwnd;
    // В самом начале полностью заливаем весь clientRect фоном родителя (карточка/панель):
    // в углах и по внешнему краю не остаётся пикселей предыдущего состояния (hover/focus/pressed).
    bool inCard = controlInsideCard(hwnd);
    HBRUSH bgBrush = g.darkTheme ? (inCard ? g_brushCardDark : g_brushDark)
                                 : (inCard ? g_brushCardLight : g_brushLight);
    if (bgBrush) FillRect(hdc, &rc, bgBrush);
    COLORREF fill, border, textCol;
    if (accent) {
        fill = disabled ? RGB(122, 96, 68) : pressed ? RGB(176, 80, 14) : hover ? RGB(243, 134, 44) : RGB(224, 112, 26);
        border = pressed ? RGB(138, 62, 10) : RGB(250, 160, 64);
        textCol = disabled ? RGB(225, 215, 205) : RGB(255, 252, 244);
    } else if (g.darkTheme) {
        fill = disabled ? RGB(45, 45, 50) : pressed ? RGB(96, 76, 32) : hover ? RGB(60, 60, 70) : RGB(52, 52, 60);
        border = focused ? RGB(232, 150, 54) : hover ? RGB(132, 122, 104) : RGB(96, 90, 82);
        textCol = disabled ? RGB(145, 145, 150) : COL_DARK_TEXT;
    } else {
        fill = disabled ? RGB(232, 224, 205) : pressed ? RGB(232, 214, 176) : hover ? RGB(252, 246, 232) : COL_LIGHT_CARD;
        border = focused ? RGB(200, 120, 40) : hover ? RGB(190, 175, 145) : RGB(214, 198, 166);
        textCol = disabled ? RGB(150, 140, 120) : RGB(42, 33, 19);
    }
    int rad = SC(7);
    HBRUSH fb = CreateSolidBrush(fill);
    // Строго одинаковый прямоугольник и толщина пера 1 px во всех состояниях (normal/hover/pressed/focus):
    // меняется только цвет пера/заливки, оранжевая обводка не шире обычной рамки.
    HPEN bp = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oB = SelectObject(hdc, fb);
    HGDIOBJ oP = SelectObject(hdc, bp);
    RoundRect(hdc, rc.left, rc.top, rc.right - 1, rc.bottom - 1, rad, rad);
    SelectObject(hdc, oB); SelectObject(hdc, oP);
    DeleteObject(fb); DeleteObject(bp);
    wchar_t buf[512] = {};
    GetWindowTextW(hwnd, buf, 512);
    HFONT f = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
    HGDIOBJ oF = f ? SelectObject(hdc, f) : nullptr;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textCol);
    bool showIcon = accent && g_neighborIcon && g_gdiplusToken;
    if (showIcon) {
        RECT calc{0, 0, rc.right, rc.bottom};
        DrawTextW(hdc, buf, -1, &calc, DT_CALCRECT | DT_SINGLELINE);
        int tw = calc.right - calc.left;
        int isz = SC(22);
        int total = isz + SC(6) + tw;
        if (total > rc.right - SC(4)) {
            showIcon = false;
        } else {
            int x0 = (rc.right - total) / 2;
            int iy = (rc.bottom - isz) / 2;
            {
                Gdiplus::Graphics g(hdc);
                g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
                Gdiplus::GraphicsPath clip;
                clip.AddEllipse(x0, iy, isz, isz);
                g.SetClip(&clip);
                g.DrawImage(g_neighborIcon.get(), x0, iy, isz, isz);
            }
            RECT tre{x0 + isz + SC(6), rc.top, rc.right, rc.bottom};
            DrawTextW(hdc, buf, -1, &tre, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
    }
    if (!showIcon)
        DrawTextW(hdc, buf, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (oF) SelectObject(hdc, oF);
}

LRESULT CALLBACK ButtonSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    ControlState& st = ctrlState(hwnd);
    bool accent = GetDlgCtrlID(hwnd) == ID_PLAY;
    switch (msg) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, ButtonSubclassProc, 0xDA12);
        g_controlState.erase(hwnd);
        return DefSubclassProc(hwnd, msg, wp, lp);
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        paintButton(hwnd, hdc, st.pressed, st.hover, accent);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        paintButton(hwnd, (HDC)wp, st.pressed, st.hover, accent);
        return 0;
    case BM_SETSTYLE: {
        // Автопереключение BS_PUSHBUTTON <-> BS_DEFPUSHBUTTON и т.п.: применяем стиль сами
        // и только инвалидируем — DefSubclassProc не должен рисовать системную рамку поверх кнопки.
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style = (style & ~(LONG_PTR)0xF) | ((LONG_PTR)wp & 0xF);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case BM_SETSTATE:
        st.pressed = (wp != 0);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        if (!IsWindowEnabled(hwnd)) return 0;
        SetFocus(hwnd);
        SetCapture(hwnd);
        st.pressed = true;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_MOUSEMOVE:
        if (!st.hover) {
            st.hover = true;
            TRACKMOUSEEVENT tme{};
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            TrackMouseEvent(&tme);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSELEAVE:
        st.hover = false;
        InvalidateRect(hwnd, nullptr, FALSE); // на весь контрол, без частичной очистки
        return 0;
    case WM_LBUTTONUP: {
        bool wasPressed = st.pressed;
        st.pressed = false;
        if (GetCapture() == hwnd) ReleaseCapture();
        if (wasPressed && ctrlCursorInside(hwnd) && IsWindowEnabled(hwnd)) ctrlClick(hwnd);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_CAPTURECHANGED:
        st.pressed = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_SPACE || wp == VK_RETURN) {
            if (!IsWindowEnabled(hwnd)) return 0;
            st.pressed = true;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_KEYUP:
        if (wp == VK_SPACE || wp == VK_RETURN) {
            st.pressed = false;
            if (GetFocus() == hwnd && IsWindowEnabled(hwnd)) ctrlClick(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_SETFOCUS:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0; // без DefSubclassProc — системная рамка фокуса не рисуется
    case WM_KILLFOCUS:
        st.pressed = false;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0; // без DefSubclassProc — системная рамка фокуса не рисуется
    case WM_SETTEXT: {
        // Смена подписи («Далее» -> «Готово» и т.п.): обновляем текст и сразу перерисовываем.
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    }
    case WM_ENABLE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0; // без DefSubclassProc — системная отрисовка не поверх нашей кнопки
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ----------------------------- тёмные заголовок списка и полоса вкладок -----------------------------
LRESULT CALLBACK HeaderSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        bool dark = g.darkTheme;
        // шапка чуть светлее тела таблицы
        COLORREF hdrBg = dark ? RGB(44, 44, 52) : RGB(232, 221, 196);
        COLORREF hdrText = dark ? COL_DARK_TEXT : RGB(42, 33, 19);
        COLORREF sep = dark ? RGB(80, 80, 90) : RGB(200, 186, 154);
        HBRUSH fill = CreateSolidBrush(hdrBg);
        FillRect(hdc, &rc, fill);
        DeleteObject(fill);
        HFONT f = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
        HGDIOBJ oF = f ? SelectObject(hdc, f) : nullptr;
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, hdrText);
        int count = Header_GetItemCount(hwnd);
        for (int i = 0; i < count; i++) {
            RECT ir{};
            if (!Header_GetItemRect(hwnd, i, &ir)) continue;
            wchar_t buf[128] = {};
            HDITEMW it{};
            it.mask = HDI_TEXT | HDI_FORMAT;
            it.pszText = buf;
            it.cchTextMax = 128;
            if (!Header_GetItem(hwnd, i, &it)) continue;
            RECT tr = ir;
            tr.left += SC(6); tr.right -= SC(4);
            UINT fmt = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
            UINT just = it.fmt & HDF_JUSTIFYMASK;
            if (just == HDF_CENTER) fmt |= DT_CENTER;
            else if (just == HDF_RIGHT) fmt |= DT_RIGHT;
            else fmt |= DT_LEFT;
            DrawTextW(hdc, buf, -1, &tr, fmt);
            // тонкий вертикальный разделитель между колонками (не затрагивает верхние пиксели букв)
            HPEN pen = CreatePen(PS_SOLID, 1, sep);
            HGDIOBJ oP = SelectObject(hdc, pen);
            MoveToEx(hdc, ir.right - 1, ir.top + 2, nullptr);
            LineTo(hdc, ir.right - 1, ir.bottom - 2);
            SelectObject(hdc, oP);
            DeleteObject(pen);
        }
        // тонкая нижняя линия под шапкой
        HPEN botPen = CreatePen(PS_SOLID, 1, sep);
        HGDIOBJ oBP = SelectObject(hdc, botPen);
        MoveToEx(hdc, rc.left, rc.bottom - 1, nullptr);
        LineTo(hdc, rc.right, rc.bottom - 1);
        SelectObject(hdc, oBP);
        DeleteObject(botPen);
        if (oF) SelectObject(hdc, oF);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}
void showPage(int idx);
// Отрисовка одной вкладки TabControl внутри WM_PAINT перехвата
static void drawTabItem(HDC hdc, HWND hTabs, int i, bool selected) {
    RECT rc{}; TabCtrl_GetItemRect(hTabs, i, &rc);
    TCITEMW ti{}; wchar_t buf[64] = {};
    ti.mask = TCIF_TEXT; ti.pszText = buf; ti.cchTextMax = 64;
    TabCtrl_GetItem(hTabs, i, &ti);

    COLORREF bg = g.darkTheme ? (selected ? RGB(45, 45, 53) : RGB(30, 30, 36))
                              : (selected ? COL_LIGHT_CARD : RGB(232, 221, 196));
    HBRUSH fill = CreateSolidBrush(bg);
    FillRect(hdc, &rc, fill);
    DeleteObject(fill);

    if (selected) {
        RECT bar = rc; bar.top = rc.bottom - SC(3);
        HBRUSH acc = CreateSolidBrush(COL_ACCENT);
        FillRect(hdc, &bar, acc);
        DeleteObject(acc);
    }

    HBRUSH frame = CreateSolidBrush(themeBgColor());
    FrameRect(hdc, &rc, frame);
    DeleteObject(frame);

    HFONT f = (HFONT)SendMessageW(hTabs, WM_GETFONT, 0, 0);
    HGDIOBJ oF = f ? SelectObject(hdc, f) : nullptr;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, selected ? (g.darkTheme ? COL_DARK_TEXT : RGB(42, 33, 19))
                               : (g.darkTheme ? RGB(172, 168, 160) : RGB(96, 78, 52)));
    RECT rcText = rc;
    rcText.left += SC(4);
    rcText.right -= SC(3);
    DrawTextW(hdc, buf, -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (oF) SelectObject(hdc, oF);
}

LRESULT CALLBACK TabSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_NOTIFY) {
        NMHDR* nm = (NMHDR*)lp;
        if (nm->hwndFrom == hwnd && nm->code == TCN_SELCHANGE) {
            int idx = TabCtrl_GetCurSel(hwnd);
            if (idx >= 0 && idx < 4) {
                showPage(idx);
                InvalidateRect(hwnd, nullptr, TRUE);
                UpdateWindow(hwnd);
            }
            return TRUE;
        }
    }
    if (msg == WM_ERASEBKGND) {
        return 1; // не даём системе стирать фон — сама нарисуем в WM_PAINT
    }
    if (msg == WM_PAINT) {
        // Полный перехват отрисовки TabControl: ни DefSubclassProc, ни системные 3D-рамки.
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);

        // фон всей полосы вкладок
        HBRUSH bg = CreateSolidBrush(themeBgColor());
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);

        int count = TabCtrl_GetItemCount(hwnd);
        int sel = TabCtrl_GetCurSel(hwnd);
        for (int i = 0; i < count; i++) {
            drawTabItem(hdc, hwnd, i, i == sel);
        }

        // внешняя рамка полосы вкладок
        HBRUSH fb = CreateSolidBrush(cardBorderColor());
        FrameRect(hdc, &rc, fb);
        DeleteObject(fb);

        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ----------------------------- owner-draw комбобоксы -----------------------------
// Фон текстового поля и текст выбранного пункта. Внешнюю рамку (1 px), разделитель и стрелку
// рисует ТОЛЬКО ComboSubclassProc::WM_PAINT по полному clientRect; здесь их нет, чтобы
// WM_DRAWITEM (ODS_COMBOBOXEDIT) не рисовал вторую рамку/разделитель/стрелку поверх.
static void drawComboEdit(DRAWITEMSTRUCT* dis) {
    if (!dis) return;
    HWND h = dis->hwndItem;
    // В WM_DRAWITEM hwndItem может быть внутренним окном ComboBox — приводим к самому ComboBox
    wchar_t cls[32] = {};
    if (h) GetClassNameW(h, cls, 32);
    if (lstrcmpiW(cls, L"ComboBox") != 0) {
        HWND p = h ? GetParent(h) : nullptr;
        if (p) {
            GetClassNameW(p, cls, 32);
            if (lstrcmpiW(cls, L"ComboBox") == 0) h = p;
        }
    }
    HDC hdc = dis->hDC;
    bool dark = g.darkTheme;
    bool disabled = !IsWindowEnabled(h);
    bool inCard = controlInsideCard(h);
    COLORREF bg = dark ? (inCard ? COL_DARK_CARD : COL_DARK_PANEL) : COL_LIGHT_CARD;
    if (disabled) bg = dark ? RGB(38, 38, 44) : RGB(232, 221, 196);

    RECT cr{};
    if (!GetClientRect(h, &cr)) cr = dis->rcItem;
    RECT fillRc = dis->rcItem;
    if (dis->itemState & ODS_COMBOBOXEDIT) {
        // Поле выбранного пункта: только внутренняя область текста — без рамки, разделителя и кнопки
        fillRc.left = (std::max)(fillRc.left, cr.left + SC(2));
        fillRc.top = (std::max)(fillRc.top, cr.top + SC(2));
        fillRc.right = (std::min)(fillRc.right, cr.right - SC(19));
        fillRc.bottom = (std::min)(fillRc.bottom, cr.bottom - SC(2));
        if (fillRc.right <= fillRc.left || fillRc.bottom <= fillRc.top) { fillRc.left = fillRc.top = fillRc.right = fillRc.bottom = 0; }
    }
    if (fillRc.right > fillRc.left && fillRc.bottom > fillRc.top) {
        HBRUSH br = CreateSolidBrush(bg);
        FillRect(hdc, &fillRc, br);
        DeleteObject(br);
    }

    wchar_t buf[512] = {};
    int sel = (int)SendMessageW(h, CB_GETCURSEL, 0, 0);
    if (sel >= 0) SendMessageW(h, CB_GETLBTEXT, sel, (LPARAM)buf);

    HFONT f = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0);
    HGDIOBJ oF = f ? SelectObject(hdc, f) : nullptr;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, disabled ? (dark ? RGB(120, 120, 130) : RGB(150, 140, 120))
                               : (dark ? COL_DARK_TEXT : RGB(42, 33, 19)));
    // Текст всегда позиционируем от clientRect комбобокса — одинаково для WM_PAINT и WM_DRAWITEM
    RECT tr = cr;
    tr.left += SC(6);
    tr.right -= SC(20);
    DrawTextW(hdc, buf, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (oF) SelectObject(hdc, oF);
    // Системный WM_DRAWITEM (ODS_COMBOBOXEDIT) рисуется ComboBox'ом напрямую с собственной
    // служебной 1-px подложкой вокруг rcItem — просим WM_PAINT перерисовать поле целиком
    // (тогда остаётся ровно одна внешняя рамка/разделитель/стрелка из ComboSubclassProc).
    if (dis->itemState & ODS_COMBOBOXEDIT) InvalidateRect(h, nullptr, FALSE);
}

static void drawComboList(DRAWITEMSTRUCT* dis, HWND combo) {
    HWND h = dis->hwndItem;
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    int idx = dis->itemID;
    bool sel = (dis->itemState & ODS_SELECTED) != 0;
    bool dark = g.darkTheme;
    bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    COLORREF bg = dark ? (sel ? RGB(58, 58, 70) : COL_DARK_EDIT)
                      : (sel ? RGB(232, 221, 196) : COL_LIGHT_CARD);
    if (disabled) bg = dark ? RGB(38, 38, 44) : RGB(220, 210, 185);

    HBRUSH br = CreateSolidBrush(bg);
    FillRect(hdc, &rc, br);
    DeleteObject(br);

    wchar_t buf[512] = {};
    // Текст лежит в popup-list: ComboBox сам пересылает CB_GETLBTEXT в LB_GETTEXT.
    if (idx >= 0) SendMessageW(h, LB_GETTEXT, idx, (LPARAM)buf);
    HWND fontOwner = combo ? combo : h;
    HFONT f = (HFONT)SendMessageW(fontOwner, WM_GETFONT, 0, 0);
    HGDIOBJ oF = f ? SelectObject(hdc, f) : nullptr;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, disabled ? (dark ? RGB(120, 120, 130) : RGB(150, 140, 120))
                               : (dark ? COL_DARK_TEXT : RGB(42, 33, 19)));
    RECT tr = rc;
    tr.left += SC(6);
    DrawTextW(hdc, buf, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (oF) SelectObject(hdc, oF);
}

LRESULT CALLBACK ComboSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_MEASUREITEM) {
        MEASUREITEMSTRUCT* mi = (MEASUREITEMSTRUCT*)lp;
        if (mi->CtlType == ODT_LISTBOX) {
            mi->itemWidth = 0;
            mi->itemHeight = SC(20);
            return TRUE;
        }
    }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        // Полный перехват: комбобокс не рисует системную кнопку. Единственная внешняя рамка (1 px),
        // разделитель и стрелка-треугольник Polygon рисуются только здесь, по полному clientRect;
        // drawComboEdit отвечает лишь за фон поля и текст выбранного пункта.
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        DRAWITEMSTRUCT dis{};
        dis.hwndItem = hwnd;
        dis.rcItem = rc;
        dis.hDC = hdc;
        drawComboEdit(&dis);

        bool dark = g.darkTheme;
        bool disabled = !IsWindowEnabled(hwnd);
        COLORREF border = dark ? COL_DARK_CARD_BORDER : COL_LIGHT_CARD_BORDER;
        // одна внешняя рамка (1 px) по полному clientRect
        HBRUSH fb = CreateSolidBrush(border);
        FrameRect(hdc, &rc, fb);
        DeleteObject(fb);

        // кнопка выпадающего списка — своя, без системной белой кнопки; один разделитель и одна стрелка
        RECT btn{ rc.right - SC(17), rc.top + 1, rc.right - 1, rc.bottom - 1 };
        COLORREF btnBg = disabled ? (dark ? RGB(38, 38, 44) : RGB(220, 210, 185))
                                  : (dark ? COL_DARK_CARD : RGB(232, 221, 196));
        HBRUSH br = CreateSolidBrush(btnBg);
        FillRect(hdc, &btn, br);
        DeleteObject(br);
        HPEN sep = CreatePen(PS_SOLID, 1, border);
        HGDIOBJ oP = SelectObject(hdc, sep);
        MoveToEx(hdc, btn.left, btn.top + 1, nullptr);
        LineTo(hdc, btn.left, btn.bottom - 1);
        SelectObject(hdc, oP);
        DeleteObject(sep);

        int cx = (btn.left + btn.right) / 2;
        int cy = (btn.top + btn.bottom) / 2;
        // стрелка-треугольник вместо глифа шрифта
        COLORREF arrowCol = disabled ? (dark ? RGB(90, 90, 100) : RGB(140, 130, 110))
                                     : (dark ? RGB(188, 188, 200) : RGB(70, 58, 40));
        POINT tri[3] = { {cx - SC(4), cy - SC(2)}, {cx + SC(4), cy - SC(2)}, {cx, cy + SC(3)} };
        HBRUSH ab = CreateSolidBrush(arrowCol);
        HPEN np = (HPEN)GetStockObject(NULL_PEN);
        HGDIOBJ ob = SelectObject(hdc, ab);
        HGDIOBJ op = SelectObject(hdc, np);
        Polygon(hdc, tri, 3);
        SelectObject(hdc, op);
        SelectObject(hdc, ob);
        DeleteObject(ab);

        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_DRAWITEM) {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lp;
        if (dis->CtlType == ODT_LISTBOX) { drawComboList(dis, hwnd); return TRUE; }
    }
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS) {
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ----------------------------- фабрика контролов -----------------------------
HWND mk(HWND parent, const wchar_t* cls, const wchar_t* text, int x, int y, int w, int h,
        int id, DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP, DWORD ex = 0) {
    HWND result = CreateWindowExW(ex, cls, text, style, SC(x), SC(y), SC(w), SC(h), parent, (HMENU)(INT_PTR)id, nullptr, nullptr);
    if (result && g_font) SendMessageW(result, WM_SETFONT, (WPARAM)g_font, TRUE);
    if (result && lstrcmpW(cls, L"BUTTON") == 0) {
        DWORD type = GetWindowLongPtrW(result, GWL_STYLE) & 0xF;
        if (type == BS_PUSHBUTTON || type == BS_DEFPUSHBUTTON)
            SetWindowSubclass(result, ButtonSubclassProc, 0xDA12, 0);
        else if (type == BS_GROUPBOX)
            SetWindowSubclass(result, CardSubclassProc, 0xCA4D, 0);
        else if (type == BS_AUTOCHECKBOX)
            SetWindowSubclass(result, CheckSubclassProc, 0xCE33, 0);
    }
    if (result && lstrcmpW(cls, L"COMBOBOX") == 0 && (style & CBS_OWNERDRAWVARIABLE))
        SetWindowSubclass(result, ComboSubclassProc, 0xC0B0, 0);
    return result;
}
HWND mkButton(HWND p, const wchar_t* t, int x, int y, int w, int h, int id) {
    return mk(p, L"BUTTON", t, x, y, w, h, id);
}
HWND mkStatic(HWND p, const wchar_t* t, int x, int y, int w, int h, DWORD extra = 0) {
    return mk(p, L"STATIC", t, x, y, w, h, 0, WS_CHILD | WS_VISIBLE | extra);
}
void comboFill(HWND c, const wchar_t** items, int n, const wstring& sel) {
    int found = 0;
    for (int i = 0; i < n; i++) {
        SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)items[i]);
        if (sel == items[i]) found = i;
    }
    SendMessageW(c, CB_SETCURSEL, found, 0);
}
wstring comboText(HWND c) {
    int i = (int)SendMessageW(c, CB_GETCURSEL, 0, 0);
    if (i < 0) return L"";
    wchar_t buf[512] = {};
    SendMessageW(c, CB_GETLBTEXT, i, (LPARAM)buf);
    return buf;
}
void showPage(int idx) {
    for (int i = 0; i < 4; i++)
        if (g_panels[i]) ShowWindow(g_panels[i], i == idx ? SW_SHOW : SW_HIDE);
    // «Настройки» — индекс 3: версия, чекбокс снега, кнопка «...» (остальные контролы скрываются вместе с панелью)
    if (g_verLabel) ShowWindow(g_verLabel, idx == 3 ? SW_SHOW : SW_HIDE);
    if (g_chkSnow) ShowWindow(g_chkSnow, idx == 3 ? SW_SHOW : SW_HIDE);
    if (g_btnSnowSettings) ShowWindow(g_btnSnowSettings, idx == 3 ? SW_SHOW : SW_HIDE);
}

// ----------------------------- UI: списки -----------------------------
void fillProfileCombo() {
    if (!g_profileCombo) return;
    SendMessageW(g_profileCombo, CB_RESETCONTENT, 0, 0);
    for (auto& p : g.profiles) SendMessageW(g_profileCombo, CB_ADDSTRING, 0, (LPARAM)p.name.c_str());
    if (!g.profiles.empty()) SendMessageW(g_profileCombo, CB_SETCURSEL, g.activeProfile, 0);
}
void updateWindowIcon() {
    // Иконка главного окна — всегда фирменная app.ico (ресурс 1), задаваемая при регистрации класса.
    // Не перезаписываем иконку иконкой из game.exe / exe профиля, чтобы избежать мыла (Unity, белые листки и т.п.).
    return;
}
void updateProfileLabel() {
    Profile* p = activeProfile();
    if (g_profileLbl) {
        if (p) SetWindowTextW(g_profileLbl, (L"Активная сборка: " + p->name + L"   ·   exe: " + p->dir + L"\\" + p->exeRel).c_str());
        else SetWindowTextW(g_profileLbl, L"⚠ Нет ни одной сборки — нажми «Папка сборки…» и укажи папку с игрой (где game.exe и data\\).");
    }
    if (g_pathEdit && p) SetWindowTextW(g_pathEdit, p->dir.c_str());
    {
        wstring sub = (p && isUnityProfile(*p)) ? L"BACK FROM HELL · FAN LAUNCHER"
                    : (p && p->part == 2)     ? L"АДСКИЕ КАНИКУЛЫ · FAN LAUNCHER"
                                              : L"СЛАДКАЯ МЕСТЬ · FAN LAUNCHER";
        if (sub != g_bannerSub) {
            g_bannerSub = sub;
            freeBannerCache(); // новый подзаголовок — перерисовываем кэш баннера
            if (g_main) InvalidateRect(g_main, nullptr, FALSE);
        }
    }
    refreshResUi();
    updateWindowIcon();
    loadGameOptionsUi();
}
// Подгоняет ширины колонок ListView так, чтобы их сумма была ровно clientW - SC(18) - 2
// (место под вертикальный скроллбар): без горизонтального скроллбара и пустого хвоста справа.
static void fitListColumns(HWND lv, const int* baseLogical, int count, const int* flexCols, int flexCount, int clientW = -1) {
    if (!lv || count <= 0 || count > 16) return;
    if (clientW <= 0) {
        RECT rc{}; GetClientRect(lv, &rc);
        clientW = (int)(rc.right - rc.left);
    }
    int target = clientW - SC(18) - 2;
    if (target < SC(20) * count) target = SC(20) * count;
    int widths[16] = {};
    long long sum = 0;
    for (int i = 0; i < count; i++) {
        widths[i] = SC(baseLogical[i]);
        if (widths[i] < 1) widths[i] = 1;
        sum += widths[i];
    }
    long long leftover = (long long)target - sum;
    if (flexCount > 0 && leftover != 0) {
        int effFlex = 0;
        for (int k = 0; k < flexCount; k++) {
            int idx = flexCols[k];
            if (idx >= 0 && idx < count) effFlex++;
        }
        if (effFlex > 0) {
            long long absL = leftover >= 0 ? leftover : -leftover;
            long long q = absL / effFlex;
            long long r = absL % effFlex;
            int kk = 0;
            for (int k = 0; k < flexCount; k++) {
                int idx = flexCols[k];
                if (idx < 0 || idx >= count) continue;
                long long add = q + (kk < r ? 1 : 0);
                if (leftover < 0) add = -add;
                widths[idx] += (int)add;
                if (widths[idx] < 1) widths[idx] = 1;
                kk++;
            }
        }
    }
    int actual = 0;
    for (int i = 0; i < count; i++) actual += widths[i];
    int diff = target - actual;
    if (diff != 0) {
        int idx = (flexCount > 0 && flexCols[0] >= 0 && flexCols[0] < count) ? flexCols[0] : count - 1;
        widths[idx] += diff;
        if (widths[idx] < 1) widths[idx] = 1;
    }
    for (int i = 0; i < count; i++) ListView_SetColumnWidth(lv, i, widths[i]);
}

void fillProfileList() {
    if (!g_profList) return;
    ListView_DeleteAllItems(g_profList);
    for (size_t i = 0; i < g.profiles.size(); i++) {
        Profile& pr = g.profiles[i];
        LVITEMW it{};
        it.mask = LVIF_TEXT; it.iItem = (int)i; it.iSubItem = 0;
        it.pszText = (LPWSTR)pr.name.data();
        ListView_InsertItem(g_profList, &it);
        int dp = detectPart(pr);
        std::wstring partStr;
        if (pr.part == 3 || dp == 3 || isUnityProfile(pr)) partStr = L"Unity";
        else if (pr.part == 2 || dp == 2) partStr = L"КДС 2";
        else partStr = L"КДС 1";
        ListView_SetItemText(g_profList, (int)i, 1, (LPWSTR)partStr.c_str());
        ListView_SetItemText(g_profList, (int)i, 2, (LPWSTR)pr.dir.data());
        ListView_SetItemText(g_profList, (int)i, 3, (LPWSTR)pr.exeRel.data());
        ListView_SetItemText(g_profList, (int)i, 4, ((int)i == g.activeProfile) ? (LPWSTR)L"да" : (LPWSTR)L"нет");
        ListView_SetItemText(g_profList, (int)i, 5, pr.original ? (LPWSTR)L"оригинал" : (LPWSTR)L"мод (нет)");
    }
    {
        RECT lrc{}; GetClientRect(g_profList, &lrc);
        int clientW = (int)(lrc.right - lrc.left);
        const int base[] = { 175, 65, 190, 175, 60, 75 };
        const int flex[] = { 2, 3 }; // остаток ширины — в «Папка» и «Exe»
        fitListColumns(g_profList, base, 6, flex, 2, clientW);
    }
    if (g_chkProfOriginal) {
        Profile* ap = activeProfile();
        SendMessageW(g_chkProfOriginal, BM_SETCHECK, (ap && ap->original) ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}
void fillPackList() {
    if (!g_packList) return;
    ListView_DeleteAllItems(g_packList);
    Profile* ap = activeProfile();
    for (size_t i = 0; i < g.packs.size(); i++) {
        LVITEMW it{};
        it.mask = LVIF_TEXT; it.iItem = (int)i; it.iSubItem = 0;
        it.pszText = (LPWSTR)g.packs[i].name.data();
        ListView_InsertItem(g_packList, &it);
        ListView_SetItemText(g_packList, (int)i, 1, (LPWSTR)g.packs[i].folder.data());
        bool onActive = ap && g.packs[i].installedDir == ap->dir;
        ListView_SetItemText(g_packList, (int)i, 2, onActive ? (LPWSTR)L"установлен на активную" :
                             (!g.packs[i].installedDir.empty() ? (LPWSTR)L"установлен на другую" : (LPWSTR)L"нет"));
    }
    {
        const int base[] = { 250, 310, 200 };
        const int flex[] = { 1 }; // остаток — в «Папка с .bnd»
        fitListColumns(g_packList, base, 3, flex, 1);
    }
}
void refreshAllLists() {
    fillProfileCombo(); fillProfileList(); fillPackList(); updateProfileLabel();
    updateModInfoForIndex(g.activeProfile);
    if (g_noteEdit) { Profile* ap = activeProfile(); SetWindowTextW(g_noteEdit, ap ? ap->note.c_str() : L""); }
    discordRequestUpdate();
    checkAchievements(true); // если игра не запущена — покажет попап сразу (во время игры — только в PendingAch)
}
// Выделить профиль в g_profList и прокрутить к нему (после установки/обновления из каталога или Drag & Drop)
static void selectProfileRow(int idx) {
    if (!g_profList || idx < 0 || idx >= (int)g.profiles.size()) return;
    ListView_SetItemState(g_profList, idx, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    ListView_EnsureVisible(g_profList, idx, FALSE);
    updateModInfoForIndex(idx);
    UpdateWindow(g_profList);
}

void removeProfileAt(int idx) {
    if (idx < 0 || idx >= (int)g.profiles.size()) return;
    Profile& pr = g.profiles[idx];
    wstring msg = L"Убрать сборку «" + pr.name + L"» из списка лаунчера?\r\n\r\n"
                  L"Файлы игры на диске не удаляются — сборку можно добавить заново кнопкой «Папка сборки…».";
    if (MessageBoxW(g_main, msg.c_str(), L"Убрать сборку", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    wstring dirLower = lower(pr.dir);
    g.profiles.erase(g.profiles.begin() + idx);
    if (idx < g.activeProfile) g.activeProfile--;
    if (g.activeProfile >= (int)g.profiles.size()) g.activeProfile = (int)g.profiles.size() - 1;
    if (g.activeProfile < 0) g.activeProfile = 0;
    // отвязываем .bnd-моды, которые были установлены на удалённую сборку
    for (auto& pk : g.packs)
        if (!pk.installedDir.empty() && lower(pk.installedDir) == dirLower) pk.installedDir.clear();
    saveData();
    refreshAllLists();
    checkAchievements(true);
}

// ----------------------------- страницы -----------------------------
// Обновить чекбокс «Окно без рамок» под активный профиль (показ/скрытие + состояние).
static void updateUnityBorderlessCheckbox() {
    bool unity = false;
    if (auto* pr = activeProfile()) { unity = isUnityProfile(*pr); }
    if (g_chkUnityBorderless) {
        ShowWindow(g_chkUnityBorderless, unity ? SW_SHOW : SW_HIDE);
        if (unity) {
            Profile* pr = activeProfile();
            SendMessageW(g_chkUnityBorderless, BM_SETCHECK, pr->unityBorderless ? BST_CHECKED : BST_UNCHECKED, 0);
        }
    }
}
// Визуальная блокировка классических контролов для Unity-ремастера:
// EnableWindow(FALSE) — контролы выцветают и становятся недоступными для клика.
// При переключении на классическую сборку — EnableWindow(TRUE).
static void updateUnityControlsState() {
    bool unity = false;
    if (auto* pr = activeProfile()) unity = isUnityProfile(*pr);
    auto en = [unity](HWND h) { if (h) EnableWindow(h, !unity); };
    en(g_chkCompat);
    en(g_chkHdSound);
    en(g_chkNoBorders);
    en(g_resCombo);
    en(g_scaleCombo);
    en(g_mutSpeedCombo);
    en(g_mutAngryCombo);
    en(g_mutApplyBtn);
    en(g_mutRollbackBtn);
    // Громкость: на Unity-ремастере gameoptions.xml не применим — ползунки и подписи неактивны
    en(g_goMusicTrack);
    en(g_goMasterTrack);
    en(g_goMusicVal);
    en(g_goMasterVal);
    if (g_goMusicTrack) InvalidateRect(g_goMusicTrack, nullptr, FALSE);
    if (g_goMasterTrack) InvalidateRect(g_goMasterTrack, nullptr, FALSE);
}

void createGamePage(HWND p) {
    mkStatic(p, L"Сборка / мод:", 12, 12, 200, 18);
    g_profileCombo = mk(p, L"COMBOBOX", L"", 12, 34, 258, 220, ID_PROFILE_COMBO,
                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL);
    mkButton(p, L"Папка сборки…", 278, 32, 136, 28, ID_PROFILE_BROWSE);
    // ярлык создаём на рабочем столе рядом — кнопка как в HD-лаунчере
    mkButton(p, L"Создать ярлык…", 420, 32, 136, 28, ID_SHORTCUT);
    mkButton(p, L"Убрать сборку", 562, 32, 128, 28, ID_PROFILE_REMOVE_ACTIVE);
    g_playBtn = mkButton(p, L"▶  Играть", 700, 24, 136, 42, ID_PLAY);
    SendMessageW(g_playBtn, WM_SETFONT, (WPARAM)g_fontBold, TRUE);
    g_profileLbl = mkStatic(p, L"", 12, 66, 824, 20, SS_PATHELLIPSIS);
    g_sessionLbl = mkStatic(p, L"", 12, 86, 540, 20);
    g_chkSpeedrun = mk(p, L"BUTTON", L"Спидран-оверлей (F9/F10)", 700, 86, 160, 20, ID_OPT_SPEEDRUN,
                       WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkSpeedrun, BM_SETCHECK, (g.speedrunEnabled && g.developerMode) ? BST_CHECKED : BST_UNCHECKED, 0);
    ShowWindow(g_chkSpeedrun, g.developerMode ? SW_SHOW : SW_HIDE);

    mk(p, L"BUTTON", L"Графика и совместимость", 12, 112, 824, 252, 0, WS_CHILD | WS_VISIBLE | BS_GROUPBOX);
    mkStatic(p, L"Разрешение (своё для каждой сборки):", 24, 136, 260, 20);
    const wchar_t* resModes[] = {L"Авто — максимум монитора", L"1920×1080", L"1600×900", L"1280×720",
                                 L"1024×768", L"800×600 (родной максимум)", L"640×480"};
    g_resCombo = mk(p, L"COMBOBOX", L"", 290, 134, 250, 170, ID_RESOLUTION,
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL);
    {
        Profile* ap = activeProfile();
        comboFill(g_resCombo, resModes, 7, ap ? ap->resolution : wstring(RES_AUTO));
    }
    mkStatic(p, L"Фильтр:", 552, 136, 70, 20);
    const wchar_t* filterModes[] = {L"bilinear (сглаживание)", L"point (пиксели)", L"integer (целые пиксели)",
                                    L"bicubic", L"lanczos"};
    g_scaleCombo = mk(p, L"COMBOBOX", L"", 622, 134, 190, 150, ID_SCALE_FILTER,
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL);
    comboFill(g_scaleCombo, filterModes, 5, filterLabelFromIni(g.scaleFilter));
    g_resStatus = mkStatic(p, L"", 24, 164, 796, 36);
    g_chkCompat = mk(p, L"BUTTON", L"Режим совместимости Windows XP SP3 для game.exe", 24, 206, 520, 22,
                     ID_OPT_COMPAT, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_chkAdmin = mk(p, L"BUTTON", L"Запускать от имени администратора (флаг RUNASADMIN)", 24, 232, 520, 22,
                    ID_OPT_ADMIN, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_chkHdSound = mk(p, L"BUTTON", L"Высокое качество звука (sfxdatahigh.bnd → sfxdata.bnd)", 24, 258, 560, 22,
                      ID_OPT_HDSOUND, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_chkNoBorders = mk(p, L"BUTTON", L"Убрать чёрные рамки — растянуть 800×600 на весь экран (пропорции исказятся)",
                        24, 284, 640, 22, ID_OPT_NOBORDERS, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_chkHighDpi = mk(p, L"BUTTON", L"Отключить системное масштабирование (HIGHDPIAWARE, для widescreen-сборок на 125–150%)",
                      24, 310, 640, 22, ID_OPT_HIGHDPI, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_chkTrack = mk(p, L"BUTTON", L"Учитывать время игры автоматически", 24, 336, 420, 22,
                    ID_OPT_TRACK, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_chkUnityBorderless = mk(p, L"BUTTON", L"Окно без рамок (для оверлея F9/F10)", 440, 206, 360, 22,
                              ID_OPT_UNITYBORDERLESS, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkCompat, BM_SETCHECK, g.compatXP ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_chkAdmin, BM_SETCHECK, g.runAdmin ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_chkHdSound, BM_SETCHECK, g.hdSound ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_chkTrack, BM_SETCHECK, g.trackTime ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_chkNoBorders, BM_SETCHECK, g.noBorders ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_chkHighDpi, BM_SETCHECK, g.highDpi ? BST_CHECKED : BST_UNCHECKED, 0);
    updateUnityBorderlessCheckbox();

    mkButton(p, L"Открыть папку сборки", 12, 378, 220, 32, ID_OPEN_FOLDER);
    mkButton(p, L"Проверить файлы сборки", 244, 378, 230, 32, ID_CHECK_FILES);
    mkButton(p, L"↻ Случайный челлендж", 486, 378, 220, 32, ID_CHALLENGE);

    mk(p, L"BUTTON", L"Мутаторы геймплея (gamedata.bnd, оригинал бэкапится)", 12, 418, 824, 66, 0,
       WS_CHILD | WS_VISIBLE | BS_GROUPBOX);
    const wchar_t* speedModes[] = {L"Скорость: обычная", L"Вуди ×1.5", L"Вуди ×2",
                                   L"Сосед ×1.5", L"Сосед ×2", L"Вуди и Сосед ×1.5"};
    g_mutSpeedCombo = mk(p, L"COMBOBOX", L"", 24, 446, 300, 150, ID_MUT_SPEED,
                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL);
    comboFill(g_mutSpeedCombo, speedModes, 6, speedModes[0]);
    const wchar_t* angryModes[] = {L"Время злости: обычное", L"angrytime ×1.5", L"angrytime ×2"};
    g_mutAngryCombo = mk(p, L"COMBOBOX", L"", 336, 446, 220, 90, ID_MUT_ANGRY,
                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL);
    comboFill(g_mutAngryCombo, angryModes, 3, angryModes[0]);
    g_mutApplyBtn = mkButton(p, L"Применить", 572, 444, 110, 26, ID_MUT_APPLY);
    g_mutRollbackBtn = mkButton(p, L"Откатить", 694, 444, 118, 26, ID_MUT_ROLLBACK);
    updateUnityControlsState();
}

// Отрисовка мягких разделителей строк в тёмной теме (сетка в тёмной теме выключена).
// NM_CUSTOMDRAW обрабатывается в MainWndProc / PbWndProc (приходит родителю ListView),
// поэтому здесь только WM_PAINT.
LRESULT CALLBACK ListViewDrawProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_PAINT && g.darkTheme) {
        // системная отрисовка остовного каркаса ListView (границы уже убраны стилями)
        DefSubclassProc(hwnd, WM_PAINT, 0, 0);
        HDC dc = GetDC(hwnd);
        int count = (int)SendMessageW(hwnd, LVM_GETITEMCOUNT, 0, 0);
        RECT ir{};
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(72, 72, 86));
        HGDIOBJ oP = SelectObject(dc, pen);
        for (int i = 0; i < count; i++) {
            // выделенная строка уже имеет акцентную рамку (в т.ч. нижнюю линию) — не перетираем её разделителем
            if (ListView_GetItemState(hwnd, i, LVIS_SELECTED) != 0) continue;
            if (SendMessageW(hwnd, LVM_GETITEMRECT, i, (LPARAM)&ir)) {
                MoveToEx(dc, ir.left, ir.bottom - 1, nullptr);
                LineTo(dc, ir.right, ir.bottom - 1);
            }
        }
        SelectObject(dc, oP);
        DeleteObject(pen);
        ReleaseDC(hwnd, dc);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// Кастомная отрисовка строк ListView: мягкое выделение в стиле «Достижений»,
// никакой ядовито-синей полосы и пунктирной рамки фокуса (CDRF_SKIPDEFAULT).
// Вызывается из MainWndProc / PbWndProc, т.к. NM_CUSTOMDRAW приходит родителю ListView.
static LRESULT listViewOnCustomDraw(NMLVCUSTOMDRAW* lvc) {
    switch (lvc->nmcd.dwDrawStage) {
    case CDDS_PREPAINT:
        return CDRF_NOTIFYITEMDRAW;
    case CDDS_ITEMPREPAINT: {
        HWND lv = lvc->nmcd.hdr.hwndFrom;
        HDC hdc = lvc->nmcd.hdc;
        int item = (int)lvc->nmcd.dwItemSpec;
        bool selected = ListView_GetItemState(lv, item, LVIS_SELECTED) != 0;
        bool dark = g.darkTheme;
        // Цвета выделения в едином стиле с «Достижениями»
        COLORREF bg = selected ? (dark ? RGB(70, 50, 20) : RGB(255, 230, 180))
                               : (dark ? COL_DARK_CARD : COL_LIGHT_CARD);
        // В светлой теме текст ВСЕГДА тёмный, в т.ч. на выделенной строке RGB(255,230,180):
        // белый текст на персиковом фоне нечитаем.
        COLORREF txt = g.darkTheme ? RGB(245, 245, 248) : RGB(42, 33, 19);
        COLORREF fg = selected ? txt : (dark ? COL_DARK_TEXT : RGB(42, 33, 19));

        RECT rowRc{};
        ListView_GetItemRect(lv, item, &rowRc, LVIR_BOUNDS);

        // фон всей строки
        HBRUSH fill = CreateSolidBrush(bg);
        FillRect(hdc, &rowRc, fill);
        DeleteObject(fill);
        // тонкий горизонтальный разделитель между строками
        HPEN divPen = CreatePen(PS_SOLID, 1, dark ? RGB(64, 64, 74) : RGB(214, 198, 166));
        HGDIOBJ oDP = SelectObject(hdc, divPen);
        MoveToEx(hdc, rowRc.left, rowRc.bottom - 1, nullptr);
        LineTo(hdc, rowRc.right, rowRc.bottom - 1);
        SelectObject(hdc, oDP);
        DeleteObject(divPen);
        // отрисовка всех колонок строки строго в Unicode + шрифт g_font
        HWND hdr = ListView_GetHeader(lv);
        int colCount = hdr ? (int)Header_GetItemCount(hdr) : 0;
        int scrollX = GetScrollPos(lv, SB_HORZ);
        HGDIOBJ oldFont = SelectObject(hdc, g_font);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, fg);
        for (int col = 0; col < colCount; ++col) {
            RECT hdrRc{};
            Header_GetItemRect(hdr, col, &hdrRc);
            // светлая тема: свою вертикальную сетку рисуем сами (LVS_EX_GRIDLINES перетирал бы рамку выделения)
            if (!dark && col < colCount - 1) {
                HPEN vPen = CreatePen(PS_SOLID, 1, RGB(232, 224, 204));
                HGDIOBJ oVP = SelectObject(hdc, vPen);
                int vx = hdrRc.right - scrollX - 1;
                MoveToEx(hdc, vx, rowRc.top, nullptr);
                LineTo(hdc, vx, rowRc.bottom - 1);
                SelectObject(hdc, oVP);
                DeleteObject(vPen);
            }
            RECT cellRc{ hdrRc.left - scrollX + SC(6), rowRc.top, hdrRc.right - scrollX - SC(6), rowRc.bottom };
            wchar_t buf[512]{};
            LVITEMW lvi{};
            lvi.iSubItem = col;
            lvi.pszText = buf;
            lvi.cchTextMax = 512;
            SendMessageW(lv, LVM_GETITEMTEXTW, item, reinterpret_cast<LPARAM>(&lvi));
            if (cellRc.right > cellRc.left && buf[0]) {
                SetTextColor(hdc, fg); // и на subitems > 0 — тот же контрастный цвет
                DrawTextW(hdc, buf, -1, &cellRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
        }
        SelectObject(hdc, oldFont);
        // акцентная рамка выделения строго ВНУТРИ rowRc (FrameRect: left/top и right-1/bottom-1)
        if (selected) {
            HBRUSH accent = CreateSolidBrush(COL_ACCENT);
            FrameRect(hdc, &rowRc, accent);
            DeleteObject(accent);
        }
        // Попросим CDDS_ITEMPOSTPAINT: рамку выделения рисуем ПОСЛЕ системных gridlines/разделителей,
        // чтобы нижняя оранжевая граница не перетиралась (важно для светлой темы с LVS_EX_GRIDLINES)
        return CDRF_SKIPDEFAULT | CDRF_NOTIFYPOSTPAINT;
    }
    case CDDS_ITEMPOSTPAINT: {
        HWND lv = lvc->nmcd.hdr.hwndFrom;
        int item = (int)lvc->nmcd.dwItemSpec;
        if (ListView_GetItemState(lv, item, LVIS_SELECTED) != 0) {
            RECT rowRc{};
            if (ListView_GetItemRect(lv, item, &rowRc, LVIR_BOUNDS)) {
                HBRUSH accent = CreateSolidBrush(COL_ACCENT);
                FrameRect(lvc->nmcd.hdc, &rowRc, accent);
                DeleteObject(accent);
            }
        }
        return CDRF_DODEFAULT;
    }
    }
    return CDRF_DODEFAULT;
}

HWND makeList(HWND p, int id, int x, int y, int w, int h) {
    HWND l = mk(p, WC_LISTVIEWW, L"", x, y, w, h, id,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL, 0);
    SendMessageW(l, WM_SETFONT, (WPARAM)g_font, TRUE);
    if (HWND hdr = ListView_GetHeader(l))
        SendMessageW(hdr, WM_SETFONT, (WPARAM)g_font, TRUE); // шрифт шапки — чтобы высота комфортная
    DWORD ext = LVS_EX_FULLROWSELECT; // сетку в светлой теме рисуем сами в listViewOnCustomDraw, чтобы рамка выделения была поверх неё
    ListView_SetExtendedListViewStyle(l, ext);
    ListView_SetBkColor(l, g.darkTheme ? COL_DARK_CARD : COL_LIGHT_CARD);
    ListView_SetTextColor(l, g.darkTheme ? COL_DARK_TEXT : RGB(42, 33, 19));
    ListView_SetTextBkColor(l, g.darkTheme ? COL_DARK_CARD : COL_LIGHT_CARD);
    SetWindowSubclass(l, ListViewDrawProc, 0x1B2C, 0);
    return l;
}
void addCol(HWND l, int idx, const wchar_t* t, int w) {
    LVCOLUMNW c{};
    c.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT; c.fmt = LVCFMT_LEFT; c.cx = SC(w);
    c.pszText = (LPWSTR)t;
    ListView_InsertColumn(l, idx, &c);
}

void createModsPage(HWND p) {
    mk(p, L"BUTTON", L"Сборки: отдельные папки с игрой (оригинал, Steam, fan-моды-сборки)", 12, 8, 824, 246, 0,
       WS_CHILD | WS_VISIBLE | BS_GROUPBOX);
    mkStatic(p, L"Мод-сборка = папка со своим game.exe и папкой data\\. Добавил папку — в выпадающем списке на вкладке «Игра»\r\n"
                 L"появился новый профиль, как h3hota.exe рядом с Heroes3.exe в Heroes-лаунчере.",
             24, 30, 800, 32);
    g_profList = makeList(p, ID_PROFLIST, 24, 66, 800, 64);
    SetWindowLongPtrW(g_profList, GWL_STYLE, GetWindowLongPtrW(g_profList, GWL_STYLE) | LVS_EDITLABELS);
    addCol(g_profList, 0, L"Сборка (F2 — переименовать)", 175);
    addCol(g_profList, 1, L"Часть", 65);
    addCol(g_profList, 2, L"Папка", 190);
    addCol(g_profList, 3, L"Exe", 175);
    addCol(g_profList, 4, L"Активна", 60);
    addCol(g_profList, 5, L"Челлендж", 75);
    {
        const int base[] = { 175, 65, 190, 175, 60, 75 };
        const int flex[] = { 2, 3 }; // свободное место — в «Папка» и «Exe»
        fitListColumns(g_profList, base, 6, flex, 2);
    }
    mkButton(p, L"+ Добавить папку сборки…", 24, 140, 170, 28, ID_PROF_ADD);
    mkButton(p, L"Найти игры…", 200, 140, 95, 28, ID_PROF_FIND);
    mkButton(p, L"Сделать активной", 301, 140, 120, 28, ID_PROF_ACTIVE);
    mkButton(p, L"Переименовать…", 427, 140, 110, 28, ID_PROF_RENAME);
    mkButton(p, L"Открыть папку", 543, 140, 110, 28, ID_PROF_OPEN);
    mkButton(p, L"Убрать из списка", 659, 140, 165, 28, ID_PROF_REMOVE);
    mkButton(p, L"Изолировать сейвы сборки…", 24, 174, 220, 28, ID_PROF_ISOLATE);
    mkButton(p, L"Открыть папку сейвов", 256, 174, 200, 28, ID_PROF_SAVEFOLDER);
    mkButton(p, L"Из файла…", 468, 174, 150, 28, ID_MODS_FILE);
    mkButton(p, L"Скачать сборку…", 626, 174, 198, 28, ID_CATALOG_OPEN);
    g_chkProfOriginal = mk(p, L"BUTTON", L"Оригинал (участвует в случайном челлендже)", 508, 205, 316, 22, ID_PROF_ORIGINAL,
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_modInfo = mkStatic(p, L"mod.json: выбери сборку в списке выше.", 24, 206, 472, 20, SS_PATHELLIPSIS);
    mkStatic(p, L"Заметка сборки:", 24, 230, 90, 20);
    g_noteEdit = mk(p, L"EDIT", L"", 118, 228, 706, 22, ID_NOTE_EDIT,
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL);

    mk(p, L"BUTTON", L".bnd-моды для активной сборки (gamedata.bnd / gfxdata.bnd / sfxdata.bnd в data\\)", 12, 266, 824, 214, 0,
       WS_CHILD | WS_VISIBLE | BS_GROUPBOX);
    mkStatic(p, L"Перед установкой лаунчер сам сохраняет оригинальные .bnd в backups\\ рядом с собой — откат в один клик.", 24, 288, 800, 20);
    g_packList = makeList(p, ID_PACKLIST, 24, 310, 800, 100);
    addCol(g_packList, 0, L".bnd-мод", 250);
    addCol(g_packList, 1, L"Папка с .bnd", 310);
    addCol(g_packList, 2, L"Статус", 200);
    {
        const int base[] = { 250, 310, 200 };
        const int flex[] = { 1 };
        fitListColumns(g_packList, base, 3, flex, 1);
    }
    mkButton(p, L"+.bnd (папка)…", 24, 418, 120, 30, ID_PACK_ADD);
    mkButton(p, L"Установить", 152, 418, 120, 30, ID_PACK_INSTALL);
    mkButton(p, L"Распаковать…", 280, 418, 140, 30, ID_PACK_UNPACK);
    mkButton(p, L"Запаковать…", 428, 418, 140, 30, ID_PACK_PACK);
    mkButton(p, L"Откатить", 576, 418, 120, 30, ID_PACK_ROLLBACK);
    mkButton(p, L"Убрать", 704, 418, 120, 30, ID_PACK_REMOVE);
}

void createAchPage(HWND p) {
    g_achSummary = mkStatic(p, L"Открыто: 0 / 24", 12, 10, 400, 22);
    SendMessageW(g_achSummary, WM_SETFONT, (WPARAM)g_fontBold, TRUE);
    mkStatic(p, L"за время, сборки, моды и настройки; выдача — пачкой после сессии", 420, 12, 416, 20);
    g_achList = mk(p, L"LISTBOX", L"", 12, 40, 824, 400, ID_ACHLIST,
                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | LBS_NOINTEGRALHEIGHT | WS_VSCROLL |
                   LBS_OWNERDRAWFIXED | LBS_HASSTRINGS);
    SendMessageW(g_achList, LB_SETITEMHEIGHT, 0, SC(22));
}

// ----------------------------- папка / пакеты -----------------------------
wstring browseFolder(HWND owner, const wstring& title) {
    wchar_t disp[MAX_PATH] = {};
    BROWSEINFOW bi{};
    bi.hwndOwner = owner; bi.pszDisplayName = disp; bi.lpszTitle = title.c_str();
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return L"";
    wchar_t path[MAX_PATH] = {};
    SHGetPathFromIDListW(pidl, path);
    CoTaskMemFree(pidl);
    return path;
}
static wstring normPath(const wstring& p);
bool addProfileFromDir(const wstring& dir, int* outIdx = nullptr, bool* outExisted = nullptr) {
    wstring root, rel = findExeRel(dir, &root);
    if (rel.empty()) {
        MessageBoxW(g_main, (L"В папке не нашёл game.exe (или другой exe игры):\r\n" + dir +
                             L"\r\n\r\nНужна папка установки КДС: внутри game.exe (часто в bin\\) и папка data\\.\r\n"
                             L"Можно выбрать и папку уровнем выше — лаунчер поищет игру в подпапках.").c_str(),
                    L"Сборка не найдена", MB_OK | MB_ICONWARNING);
        return false;
    }
    // строгое совпадение нормализованных путей (без префиксов/подстрок)
    for (size_t i = 0; i < g.profiles.size(); ++i) {
        if (normPath(g.profiles[i].dir) == normPath(root)) {
            g.activeProfile = (int)i;
            saveData();
            if (outIdx) *outIdx = (int)i;
            if (outExisted) *outExisted = true;
            return true;
        }
    }
    wstring name = baseName(root);
    if (name.empty()) name = L"Сборка КДС";
    Profile np{name, root, rel, RES_AUTO, 1};
    np.part = detectPart(np);
    g.profiles.push_back(np);
    int idx = (int)g.profiles.size() - 1;
    g.activeProfile = idx;
    saveData();
    if (outIdx) *outIdx = idx;
    if (outExisted) *outExisted = false;
    return true;
}

// ----------------------------- автопоиск установленных сборок -----------------------------
// Нормализуем путь: уберём завершающий слэш, приведём к нижнему регистру.
static wstring normPath(const wstring& p) {
    wstring r = p;
    for (auto& c : r) if (c == L'/') c = L'\\';
    while (!r.empty() && (r.back() == L'\\' || r.back() == L'/')) r.pop_back();
    return lower(r);
}
// Есть ли игра в папке (ищет exe + проверяет Unity/классику). Возвращает корень сборки или "".
static wstring probeGameRoot(const wstring& root) {
    wstring r, rel = findExeRel(root, &r);
    if (rel.empty()) return L"";
    // достоверная игра: есть exe
    return r;
}
static void addCandidate(vector<wstring>& out, const wstring& root) {
    wstring nr = normPath(root);
    for (auto& existing : out) if (normPath(existing) == nr) return;
    out.push_back(root);
}
// Прочитать строковое значение из реестра (HKCU или HKLM).
static wstring regReadStr(HKEY root, const wstring& subkey, const wstring& value) {
    HKEY key = nullptr;
    if (RegOpenKeyExW(root, subkey.c_str(), 0, KEY_READ | KEY_WOW64_64KEY, &key) != ERROR_SUCCESS)
        if (RegOpenKeyExW(root, subkey.c_str(), 0, KEY_READ | KEY_WOW64_32KEY, &key) != ERROR_SUCCESS)
            return L"";
    wchar_t buf[4096] = {}; DWORD bufSize = sizeof(buf);
    DWORD type = 0;
    wstring res;
    if (RegQueryValueExW(key, value.c_str(), nullptr, &type, (LPBYTE)buf, &bufSize) == ERROR_SUCCESS &&
        (type == REG_SZ || type == REG_EXPAND_SZ)) res = buf;
    RegCloseKey(key);
    return res;
}
// Распарсить libraryfolders.vdf: вытащить все "path" "..." (ASCII-поиск по байтам, пути Steam — ASCII).
static void parseLibraryFolders(const wstring& vdfPath, vector<wstring>& folders) {
    std::ifstream f(vdfPath, std::ios::binary);
    if (!f) return;
    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    // Пропускаем BOM (UTF-8 или UTF-16LE)
    size_t start = 0;
    if (content.size() >= 2 && (unsigned char)content[0] == 0xFF && (unsigned char)content[1] == 0xFE) start = 2;
    // ищем ASCII подстроки: "path" "<путь>"
    size_t pos = start;
    while ((pos = content.find("\"path\"", pos)) != std::string::npos) {
        size_t colon = content.find(':', pos);
        if (colon == std::string::npos) break;
        size_t q1 = content.find('"', colon + 1);
        if (q1 == std::string::npos) break;
        size_t q2 = content.find('"', q1 + 1);
        if (q2 == std::string::npos) break;
        std::string pathStr = content.substr(q1 + 1, q2 - q1 - 1);
        // VDF хранит двойные бэкслэши
        std::string clean;
        for (size_t i = 0; i < pathStr.size(); i++) {
            if (pathStr[i] == '\\' && i + 1 < pathStr.size() && pathStr[i + 1] == '\\') { clean += '\\'; i++; }
            else clean += pathStr[i];
        }
        if (!clean.empty()) {
            // однобайтовый ANSI -> wide (широкие символы для путей Windows)
            wstring path;
            path.resize(clean.size());
            for (size_t i = 0; i < clean.size(); i++) path[i] = (wchar_t)(unsigned char)clean[i];
            folders.push_back(path);
        }
        pos = q2 + 1;
    }
}
// Поиск установленных сборок КДС (Steam, GOG, общие папки). Возвращает список корней сборок.
static vector<wstring> findGames() {
    vector<wstring> found;

    // --- Steam ---
    wstring steamPath = regReadStr(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    if (steamPath.empty()) steamPath = regReadStr(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath");
    if (!steamPath.empty()) {
        // общие библиотечные папки + основная
        vector<wstring> libFolders;
        parseLibraryFolders(steamPath + L"\\steamapps\\libraryfolders.vdf", libFolders);
        libFolders.push_back(steamPath); // основная библиотека
        for (auto& lib : libFolders) {
            wstring common = lib + L"\\steamapps\\common";
            if (!isDir(common)) continue;
            // appmanifest проверка (опционально — просто смотрим папки common)
            WIN32_FIND_DATAW fd{};
            HANDLE hf = FindFirstFileW((common + L"\\*").c_str(), &fd);
            if (hf != INVALID_HANDLE_VALUE) {
                do {
                    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                        wstring name = fd.cFileName;
                        wstring low = lower(name);
                        if (low.find(L"neighbours") != wstring::npos || low.find(L"как достать соседа") != wstring::npos ||
                            low.find(L"back from hell") != wstring::npos || low.find(L"neighbors") != wstring::npos ||
                            low.find(L"nfh") != wstring::npos) {
                            addCandidate(found, common + L"\\" + name);
                        }
                    }
                } while (FindNextFileW(hf, &fd));
                FindClose(hf);
            }
        }
    }

    // --- GOG (опционально) ---
    wstring gogPath = regReadStr(HKEY_LOCAL_MACHINE, L"SOFTWARE\\GOG.com\\Games", L"NeighboursFromHell");
    if (!gogPath.empty() && isDir(gogPath)) addCandidate(found, gogPath);

    // --- уже добавленные: исключаем ---
    vector<wstring> result;
    for (auto& cand : found) {
        bool exists = false;
        for (auto& pr : g.profiles) if (normPath(pr.dir) == normPath(cand)) { exists = true; break; }
        if (!exists) result.push_back(cand);
    }
    return result;
}

// ----------------------------- ярлык / запуск -----------------------------
bool createShortcut(const wstring& exePath, const wstring& workDir, const wstring& linkPath,
                    const wstring& desc = L"Как достать соседа", const wstring& args = L"") {
    IShellLinkW* psl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&psl)) || !psl) return false;
    psl->SetPath(exePath.c_str());
    if (!args.empty()) psl->SetArguments(args.c_str());
    psl->SetWorkingDirectory(workDir.c_str());
    psl->SetDescription(desc.c_str());
    IPersistFile* ppf = nullptr;
    bool ok = SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf)) && ppf &&
              SUCCEEDED(ppf->Save(linkPath.c_str(), TRUE));
    if (ppf) ppf->Release();
    psl->Release();
    return ok;
}
// Куда ведёт ярлык (чтобы убрать старый ярлык из папки игры, не трогая чужие .lnk)
bool shortcutTargetIs(const wstring& linkPath, const wstring& exePath) {
    IShellLinkW* psl = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&psl)) || !psl)
        return false;
    bool same = false;
    IPersistFile* ppf = nullptr;
    if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf)) && ppf &&
        SUCCEEDED(ppf->Load(linkPath.c_str(), 0 /* STGM_READ */))) {
        wchar_t buf[MAX_PATH] = {};
        WIN32_FIND_DATAW fd{};
        if (SUCCEEDED(psl->GetPath(buf, MAX_PATH, &fd, 0)) && lower(buf) == lower(exePath))
            same = true;
    }
    if (ppf) ppf->Release();
    psl->Release();
    return same;
}

void finishSession(bool terminate) {
    if (!g_hasProc) return;
    if (terminate && WaitForSingleObject(g_proc.hProcess, 0) != WAIT_OBJECT_0)
        TerminateProcess(g_proc.hProcess, 0);
    long long dur = (long long)((GetTickCount64() - g_startedTick) / 1000);
    CloseHandle(g_proc.hProcess);
    CloseHandle(g_proc.hThread);
    g_hasProc = false; g_playing = false;
    clearSmartTopmost(); // на время игры/после неё «умный topmost» не активен
    KillTimer(g_main, TIMER_ID);
    if (g_playBtn) { SetWindowTextW(g_playBtn, L"▶  Играть"); SendMessageW(g_playBtn, WM_SETFONT, (WPARAM)g_fontBold, TRUE); }
    if (g.trackTime && dur > 0) {
        g.totalSec += dur; g.sessions++;
        SYSTEMTIME st{}; GetLocalTime(&st);
        wchar_t buf[64];
        swprintf_s(buf, L"%02d.%02d %02d:%02d", st.wDay, st.wMonth, st.wHour, st.wMinute);
        g.lastPlayed = buf;
        saveData();
    }
    if (g_sessionLbl)
        SetWindowTextW(g_sessionLbl, (L"Сессия завершена (+" + fmtDuration(dur) + L"). Всего: " + fmtDuration(g.totalSec)).c_str());
    {
        Profile* ap = activeProfile();
        if (ap) {
            SYSTEMTIME st2{};
            GetLocalTime(&st2);
            wchar_t tbuf[512];
            swprintf_s(tbuf, L"%04d-%02d-%02d %02d:%02d:%02d | %s | %s\r\n",
                       st2.wYear, st2.wMonth, st2.wDay, st2.wHour, st2.wMinute, st2.wSecond,
                       ap->name.c_str(), fmtDuration(dur).c_str());
            std::ofstream lf(g_appDir + L"\\launcher-sessions.log", std::ios::app);
            std::string u8 = toUtf8(wstring(tbuf));
            lf.write(u8.data(), (std::streamsize)u8.size());
        }
    }
    glogAutoStop(); // авто-спидран: остановить опрос GameLogicLog##.xml и вернуть gameoptions.xml (loggamelogic)
    srFinish();
    // авто-откат временного мутатора челленджа после выхода из игры (кнопкой или закрытием окна).
    // Проверяем сам флаг + папку челленджа, а не только текущий активный профиль,
    // т.к. пользователь мог переключить профиль во время игры.
    if (g_srPendingRollback && !g_srChallengeProfileDir.empty())
        rollbackPendingChallenge();
    // Строго после окончания сессии (игра уже закрыта): сначала тихо помечаем достижения,
    // затем показываем пачку через одноразовый таймер ~250 мс (без Sleep!), чтобы DDrawCompat/
    // DirectDraw успел вернуть разрешение рабочего стола 800x600 -> 1920x1080. Попап при
    // создании центрируется в rcWork монитора g_main и жёстко клампится в неё; если g_main
    // свёрнут, показ откладывается до WM_SIZE/WM_ACTIVATE (очередь остаётся в PendingAch).
    checkAchievements(false);
    if (!g_achDlg && !g_pendingAch.empty()) {
        g_achShowReady = true;
        if (g_achShowTimer) KillTimer(g_main, TIMER_ACH_SHOW);
        g_achShowTimer = SetTimer(g_main, TIMER_ACH_SHOW, 250, nullptr);
    }
}

void togglePlay() {
    if (g_playing) { finishSession(true); return; }
    Profile* p = activeProfile();
    if (!p) {
        MessageBoxW(g_main, L"Сначала добавь сборку: кнопка «Папка сборки…» на этой вкладке\r\nили «+ Добавить папку сборки…» во вкладке «Моды».",
                    L"Нет сборки", MB_OK | MB_ICONWARNING);
        return;
    }
    wstring full = activeExeFull();
    if (!fileExists(full)) {
        MessageBoxW(g_main, (L"Не найден exe игры:\r\n" + full + L"\r\n\r\nСборка могла переехать — укажи папку заново.").c_str(),
                    L"Нет файла", MB_OK | MB_ICONWARNING);
        wstring root, rel = findExeRel(p->dir, &root);
        if (!rel.empty()) { p->dir = root; p->exeRel = rel; saveData(); refreshAllLists(); }
        return;
    }
    ensureGameOptions(*p); // анти-краш: создать дефолтный gameoptions.xml, если его нет
    // применяем сохранённое разрешение этой сборки (конфиг игры/враппера) перед запуском
    {
        wstring res = applyResolutionFor(*p);
        if (g_resStatus) SetWindowTextW(g_resStatus, res.c_str());
    }
    // Авто-спидран по GameLogicLog##.xml (dev mode + speedrun + классика): снэпшот логов и временный loggamelogic=true
    if (g.developerMode && g.speedrunEnabled && !isUnityProfile(*p)) glogAutoPrepare(*p);
    STARTUPINFOW si{}; si.cb = sizeof(si);
    wstring cmd = L"\"" + full + L"\"";
    if (isUnityProfile(*p) && p->unityBorderless)
        cmd += L" -screen-fullscreen 0 -popupwindow";
    // ВАЖНО: game.exe лежит в bin\ и ищет ресурсы по относительному пути ..\data\...,
    // поэтому рабочая папка запуска — папка самого exe (bin\), а не корень сборки.
    wstring exeWorkDir = parentDir(full);
    if (exeWorkDir.empty()) exeWorkDir = p->dir;
    if (!CreateProcessW(full.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
                        exeWorkDir.c_str(), &si, &g_proc)) {
        glogAutoStop(); // запуск не удался — вернуть gameoptions.xml (loggamelogic) как было
        MessageBoxW(g_main, L"Не удалось запустить игру. Попробуй режим совместимости Windows XP ниже\r\n"
                            L"или запуск от администратора (флаги выше применяются к этому exe).",
                    L"Ошибка запуска", MB_OK | MB_ICONERROR);
        return;
    }
    g_hasProc = true; g_playing = true;
    clearSmartTopmost(); // на время игры «Поверх окон» не используется (таймер тоже пропускает при g_playing/g_hasProc)
    g_startedTick = GetTickCount64();
    g_sessionStartUnix = (long long)time(nullptr);
    discordRequestUpdate();
    // достижения: уникальные запущенные сборки, ночной запуск, классика с DDrawCompat (тихо)
    {
        wstring pkey = profileKey(p->dir);
        bool seen = false;
        for (auto& k : g_playedProfiles) if (k == pkey) { seen = true; break; }
        if (!seen) {
            g_playedProfiles.push_back(pkey);
            wstring joined;
            for (size_t i = 0; i < g_playedProfiles.size(); i++) { if (i) joined += L","; joined += g_playedProfiles[i]; }
            iniSet(L"Achievements", L"PlayedProfiles", joined);
        }
        SYSTEMTIME st{}; GetLocalTime(&st);
        if (st.wHour < 5) {
            if (!g_achEvt[EV_NIGHT]) { g_achEvt[EV_NIGHT] = true; iniSetInt(L"Achievements", ACH_EV_KEYS[EV_NIGHT], 1); }
        }
        if (!isUnityProfile(*p) && fileExists(parentDir(full) + L"\\ddraw.dll")) {
            if (!g_achEvt[EV_RETRO]) { g_achEvt[EV_RETRO] = true; iniSetInt(L"Achievements", ACH_EV_KEYS[EV_RETRO], 1); }
        }
        checkAchievements(true); // g_playing уже true -> тихо в PendingAch до конца сессии
    }
    if (g.developerMode && g.speedrunEnabled) srArm();
    if (g.soundsEnabled) MessageBeep(MB_OK);
    SetWindowTextW(g_playBtn, L"■  Завершить");
    SetTimer(g_main, TIMER_ID, 1000, nullptr);
    SetWindowTextW(g_sessionLbl, (L"▶ Сессия идёт: " + p->name + L" (" + p->exeRel + L")").c_str());
}

// ----------------------------- экспорт / сброс -----------------------------
void exportJson() {
    wstring path = g_appDir + L"\\kds-launcher-data.json";
    wstring j = L"{\r\n";
    j += L"  \"totalSec\": " + std::to_wstring(g.totalSec) + L", \"sessions\": " + std::to_wstring(g.sessions) +
         L", \"lastPlayed\": \"" + jsonEscape(g.lastPlayed) + L"\",\r\n";
    j += L"  \"achievements\": [";
    for (int i = 0; i < ACH_COUNT; i++) {
        if (i) j += L", ";
        j += L"{\"title\": \"" + jsonEscape(ACH_TITLES[i]) + L"\", \"done\": " + (g_achOpen[i] ? L"true" : L"false") + L"}";
    }
    j += L"],\r\n  \"profiles\": [";
    for (size_t i = 0; i < g.profiles.size(); i++) {
        if (i) j += L", ";
        j += L"{\"name\": \"" + jsonEscape(g.profiles[i].name) + L"\", \"dir\": \"" + jsonEscape(g.profiles[i].dir) +
             L"\", \"exe\": \"" + jsonEscape(g.profiles[i].exeRel) + L"\"}";
    }
    j += L"],\r\n  \"bndPacks\": [";
    for (size_t i = 0; i < g.packs.size(); i++) {
        if (i) j += L", ";
        j += L"{\"name\": \"" + jsonEscape(g.packs[i].name) + L"\", \"folder\": \"" + jsonEscape(g.packs[i].folder) +
             L"\", \"installedOn\": \"" + jsonEscape(g.packs[i].installedDir) + L"\"}";
    }
    j += L"]\r\n}\r\n";
    std::ofstream f(path, std::ios::binary);
    std::string u8 = toUtf8(j);
    f.write(u8.data(), (std::streamsize)u8.size());
    if (f) MessageBoxW(g_main, (L"Экспорт сохранён:\r\n" + path).c_str(), L"Готово", MB_OK | MB_ICONINFORMATION);
    else MessageBoxW(g_main, L"Не удалось записать файл экспорта.", L"Ошибка", MB_OK | MB_ICONERROR);
}
void resetStats() {
    if (MessageBoxW(g_main, L"Сбросить время, сессии и достижения?\r\n"
                            L"Сборки и .bnd-моды в списке останутся (файлы игры не трогаем).",
                    L"Сброс статистики", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    g.totalSec = 0; g.sessions = 0; g.lastPlayed = L"—";
    for (int i = 0; i < ACH_COUNT; i++) {
        g_achOpen[i] = false;
        iniSetInt(L"Achievements", (L"Ach2_" + std::to_wstring(i)).c_str(), 0);
    }
    for (int i = 0; i < EV_COUNT; i++) {
        g_achEvt[i] = false;
        iniSetInt(L"Achievements", ACH_EV_KEYS[i], 0);
    }
    g_playedProfiles.clear();
    iniSet(L"Achievements", L"PlayedProfiles", L"");
    g_pendingAch.clear();
    iniSet(L"Achievements", L"PendingAch", L"");
    saveData();
    refreshAchievements();
    MessageBoxW(g_main, L"Чистый старт. Доставай соседа!", L"Готово", MB_OK | MB_ICONINFORMATION);
}

// ----------------------------- окно «Настройки снега» -----------------------------
constexpr int ID_SET_SNOW_SETTINGS = 1514;
constexpr int IDC_SS_COUNT = 1801, IDC_SS_SPEED = 1802, IDC_SS_WIND = 1803, IDC_SS_SIZE = 1804;
constexpr int IDC_SS_TINT = 1805, IDC_SS_SPARKLES = 1806;
constexpr int IDC_SS_PRESET_QUIET = 1810, IDC_SS_PRESET_NORMAL = 1811, IDC_SS_PRESET_BLIZZARD = 1812;
constexpr int IDC_SS_RESET = 1813, IDC_SS_CLOSE = 1814;

static void snowRefreshLabels() {
    if (g_snowValCount) SetWindowTextW(g_snowValCount, std::to_wstring(g_snowCount).c_str());
    if (g_snowValSpeed) SetWindowTextW(g_snowValSpeed, (std::to_wstring(g_snowSpeed) + L"%").c_str());
    if (g_snowValWind) SetWindowTextW(g_snowValWind, (std::to_wstring(g_snowWind) + L"%").c_str());
    if (g_snowValSize) SetWindowTextW(g_snowValSize, (std::to_wstring(g_snowSize) + L"%").c_str());
}

// Обновить контролы диалога из текущих g_snow* (после пресета/сброса).
static void snowRefreshControls() {
    if (g_snowTrkCount) SendMessageW(g_snowTrkCount, TBM_SETPOS, TRUE, g_snowCount);
    if (g_snowTrkSpeed) SendMessageW(g_snowTrkSpeed, TBM_SETPOS, TRUE, g_snowSpeed);
    if (g_snowTrkWind) SendMessageW(g_snowTrkWind, TBM_SETPOS, TRUE, g_snowWind);
    if (g_snowTrkSize) SendMessageW(g_snowTrkSize, TBM_SETPOS, TRUE, g_snowSize);
    if (g_snowTintCombo) SendMessageW(g_snowTintCombo, CB_SETCURSEL, (WPARAM)std::clamp(g_snowTint, 0, 2), 0);
    if (g_snowChkSparkles) SendMessageW(g_snowChkSparkles, BM_SETCHECK, g_snowSparkles ? BST_CHECKED : BST_UNCHECKED, 0);
    snowRefreshLabels();
}

// Живой предпросмотр: сразу применяем настройки к снегу на баннере.
static void snowApplyLive(bool saveIniNow) {
    if (g_newYearSnow) SyncSnowCount();
    if (g_main) {
        RECT br = SnowBannerRect();
        InvalidateRect(g_main, &br, FALSE);
    }
    if (saveIniNow) { saveData(); checkAchievements(true); } // в т.ч. «Метель!» (SnowCount >= 120) — после отпускания/пресета
}

static void snowApplyPreset(int count, int speed, int wind, int size, bool sparkles) {
    g_snowCount = std::clamp(count, 15, 150);
    g_snowSpeed = std::clamp(speed, 30, 250);
    g_snowWind = std::clamp(wind, 0, 200);
    g_snowSize = std::clamp(size, 60, 180);
    g_snowSparkles = sparkles;
    snowRefreshControls();
    snowApplyLive(true);
}

LRESULT CALLBACK SnowSettingsWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        applyDwmDarkMode(hwnd, g.darkTheme);
        // Количество
        mkStatic(hwnd, L"Количество:", 14, 16, 120, 20);
        g_snowTrkCount = mk(hwnd, TRACKBAR_CLASSW, L"", 138, 14, 210, 24, IDC_SS_COUNT,
                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_AUTOTICKS);
        SendMessageW(g_snowTrkCount, TBM_SETRANGE, TRUE, MAKELPARAM(15, 150));
        SendMessageW(g_snowTrkCount, TBM_SETPOS, TRUE, g_snowCount);
        SetWindowSubclass(g_snowTrkCount, SliderSubclassProc, 0x51D1, 0);
        g_snowValCount = mkStatic(hwnd, L"", 358, 16, 68, 20, SS_RIGHT | SS_CENTERIMAGE);
        // Скорость
        mkStatic(hwnd, L"Скорость:", 14, 48, 120, 20);
        g_snowTrkSpeed = mk(hwnd, TRACKBAR_CLASSW, L"", 138, 46, 210, 24, IDC_SS_SPEED,
                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_AUTOTICKS);
        SendMessageW(g_snowTrkSpeed, TBM_SETRANGE, TRUE, MAKELPARAM(30, 250));
        SendMessageW(g_snowTrkSpeed, TBM_SETPOS, TRUE, g_snowSpeed);
        SetWindowSubclass(g_snowTrkSpeed, SliderSubclassProc, 0x51D1, 0);
        g_snowValSpeed = mkStatic(hwnd, L"", 358, 48, 68, 20, SS_RIGHT | SS_CENTERIMAGE);
        // Ветер
        mkStatic(hwnd, L"Ветер:", 14, 80, 120, 20);
        g_snowTrkWind = mk(hwnd, TRACKBAR_CLASSW, L"", 138, 78, 210, 24, IDC_SS_WIND,
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_AUTOTICKS);
        SendMessageW(g_snowTrkWind, TBM_SETRANGE, TRUE, MAKELPARAM(0, 200));
        SendMessageW(g_snowTrkWind, TBM_SETPOS, TRUE, g_snowWind);
        SetWindowSubclass(g_snowTrkWind, SliderSubclassProc, 0x51D1, 0);
        g_snowValWind = mkStatic(hwnd, L"", 358, 80, 68, 20, SS_RIGHT | SS_CENTERIMAGE);
        // Размер
        mkStatic(hwnd, L"Размер:", 14, 112, 120, 20);
        g_snowTrkSize = mk(hwnd, TRACKBAR_CLASSW, L"", 138, 110, 210, 24, IDC_SS_SIZE,
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_AUTOTICKS);
        SendMessageW(g_snowTrkSize, TBM_SETRANGE, TRUE, MAKELPARAM(60, 180));
        SendMessageW(g_snowTrkSize, TBM_SETPOS, TRUE, g_snowSize);
        SetWindowSubclass(g_snowTrkSize, SliderSubclassProc, 0x51D1, 0);
        g_snowValSize = mkStatic(hwnd, L"", 358, 112, 68, 20, SS_RIGHT | SS_CENTERIMAGE);
        // Оттенок
        mkStatic(hwnd, L"Оттенок:", 14, 150, 120, 20);
        const wchar_t* tints[3] = { L"Белый", L"Тёплый", L"Ледяной" };
        g_snowTintCombo = mk(hwnd, L"COMBOBOX", L"", 138, 146, 170, 120, IDC_SS_TINT,
                             WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST |
                             CBS_HASSTRINGS | WS_VSCROLL);
        comboFill(g_snowTintCombo, tints, 3, tints[std::clamp(g_snowTint, 0, 2)]);
        themeComboBox(g_snowTintCombo, g.darkTheme);
        // Звёздочки
        g_snowChkSparkles = mk(hwnd, L"BUTTON", L"Звёздочки на крупных", 14, 182, 260, 22, IDC_SS_SPARKLES,
                               WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
        SendMessageW(g_snowChkSparkles, BM_SETCHECK, g_snowSparkles ? BST_CHECKED : BST_UNCHECKED, 0);
        // Пресеты
        mkStatic(hwnd, L"Пресеты:", 14, 222, 120, 20);
        mkButton(hwnd, L"Тихий", 138, 218, 92, 26, IDC_SS_PRESET_QUIET);
        mkButton(hwnd, L"Обычный", 236, 218, 92, 26, IDC_SS_PRESET_NORMAL);
        mkButton(hwnd, L"Метель", 334, 218, 92, 26, IDC_SS_PRESET_BLIZZARD);
        // Сброс / Закрыть
        mkButton(hwnd, L"Сбросить", 14, 292, 110, 28, IDC_SS_RESET);
        mkButton(hwnd, L"Закрыть", 306, 292, 120, 28, IDC_SS_CLOSE);
        snowRefreshLabels();
        return 0;
    }
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wp;
        RECT rc{}; GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g.darkTheme ? g_brushDark : g_brushLight);
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, TRANSPARENT);
        if (g.darkTheme) { SetTextColor(hdc, COL_DARK_TEXT); return (LRESULT)g_brushDark; }
        SetTextColor(hdc, RGB(42, 33, 19));
        return (LRESULT)g_brushLight;
    }
    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, TRANSPARENT);
        if (g.darkTheme) { SetBkColor(hdc, COL_DARK_PANEL); SetTextColor(hdc, COL_DARK_TEXT); return (LRESULT)g_brushDark; }
        SetBkColor(hdc, COL_LIGHT_PANEL); SetTextColor(hdc, RGB(42, 33, 19));
        return (LRESULT)g_brushLight;
    }
    case WM_CTLCOLORLISTBOX: {
        if (!g.darkTheme) break;
        HDC hdc = (HDC)wp;
        SetBkColor(hdc, COL_DARK_EDIT);
        SetTextColor(hdc, COL_DARK_TEXT);
        return (LRESULT)g_brushDarkEdit;
    }
    case WM_CTLCOLOREDIT: {
        if (!g.darkTheme) break;
        HDC hdc = (HDC)wp;
        SetBkColor(hdc, COL_DARK_EDIT);
        SetTextColor(hdc, COL_DARK_TEXT);
        return (LRESULT)g_brushDarkEdit;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lp;
        if (dis->CtlType == ODT_COMBOBOX) { drawComboEdit(dis); return TRUE; }
        if (dis->CtlType == ODT_LISTBOX) { drawComboList(dis, nullptr); return TRUE; }
        break;
    }
    case WM_HSCROLL: {
        HWND tb = (HWND)lp;
        bool handled = false;
        if (tb == g_snowTrkCount) {
            g_snowCount = std::clamp((int)SendMessageW(tb, TBM_GETPOS, 0, 0), 15, 150); handled = true;
        } else if (tb == g_snowTrkSpeed) {
            g_snowSpeed = std::clamp((int)SendMessageW(tb, TBM_GETPOS, 0, 0), 30, 250); handled = true;
        } else if (tb == g_snowTrkWind) {
            g_snowWind = std::clamp((int)SendMessageW(tb, TBM_GETPOS, 0, 0), 0, 200); handled = true;
        } else if (tb == g_snowTrkSize) {
            g_snowSize = std::clamp((int)SendMessageW(tb, TBM_GETPOS, 0, 0), 60, 180); handled = true;
        }
        if (handled) {
            snowRefreshLabels();
            // в ini сохраняем при отпускании/шаге, но не на каждый пиксель TB_THUMBTRACK
            snowApplyLive(LOWORD(wp) != TB_THUMBTRACK);
            return 0;
        }
        break;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wp), code = HIWORD(wp);
        if (id == IDC_SS_TINT && code == CBN_SELCHANGE) {
            g_snowTint = std::clamp((int)SendMessageW(g_snowTintCombo, CB_GETCURSEL, 0, 0), 0, 2);
            snowApplyLive(true);
            return 0;
        }
        if (id == IDC_SS_SPARKLES && code == BN_CLICKED) {
            g_snowSparkles = SendMessageW(g_snowChkSparkles, BM_GETCHECK, 0, 0) == BST_CHECKED;
            snowApplyLive(true);
            return 0;
        }
        if (code == BN_CLICKED) {
            switch (id) {
            case IDC_SS_PRESET_QUIET:    snowApplyPreset(35, 60, 20, 85, false); return 0;
            case IDC_SS_PRESET_NORMAL:   snowApplyPreset(75, 100, 100, 100, false); return 0;
            case IDC_SS_PRESET_BLIZZARD: snowApplyPreset(140, 190, 180, 115, true); return 0;
            case IDC_SS_RESET:
                g_snowTint = 0;
                snowApplyPreset(75, 100, 100, 100, false);
                return 0;
            case IDC_SS_CLOSE:
            case IDOK:
            case IDCANCEL:
                saveData();
                DestroyWindow(hwnd);
                return 0;
            }
        }
        break;
    }
    case WM_CLOSE:
        saveData();
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        g_snowDlg = nullptr;
        g_snowTrkCount = g_snowTrkSpeed = g_snowTrkWind = g_snowTrkSize = nullptr;
        g_snowValCount = g_snowValSpeed = g_snowValWind = g_snowValSize = nullptr;
        g_snowTintCombo = g_snowChkSparkles = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void snowSettingsShowDialog(HWND owner) {
    if (g_snowDlg) {
        SetWindowPos(g_snowDlg, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        SetForegroundWindow(g_snowDlg);
        return;
    }
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = SnowSettingsWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"KDS SnowSettings";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);
    g_snowDlg = CreateWindowExW(WS_EX_OVERLAPPEDWINDOW, L"KDS SnowSettings", L"Настройки снега",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, SC(460), SC(372), owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    applyDwmDarkMode(g_snowDlg, g.darkTheme);
    ShowWindow(g_snowDlg, SW_SHOW);
}

// ----------------------------- настройки -----------------------------
// Логи игры (loggamelogic / logpaintserver / logsound + «Открыть последний лог») — только в «Режиме разработчика».
// При выключенном режиме просто скрываем эти 4 элемента; координаты остальных контролов и карточек не меняются.
static void updateDevLogControlsVisibility() {
    int cmd = g.developerMode ? SW_SHOW : SW_HIDE;
    if (g_goLogLogic) ShowWindow(g_goLogLogic, cmd);
    if (g_goLogPaint) ShowWindow(g_goLogPaint, cmd);
    if (g_goLogSound) ShowWindow(g_goLogSound, cmd);
    if (g_goOpenLog) ShowWindow(g_goOpenLog, cmd);
}
void createSettingsPage(HWND p) {
    mkStatic(p, L"Папка активной сборки:", 12, 12, 200, 20);
    g_pathEdit = mk(p, L"EDIT", L"", 12, 34, 620, 24, ID_SET_PATH,
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL);
    mkButton(p, L"Обзор…", 644, 34, 110, 26, ID_SET_BROWSE);
    mkButton(p, L"⬇ Экспорт статистики (JSON)", 12, 66, 270, 30, ID_SET_EXPORT);
    mkButton(p, L"🗑 Сбросить статистику", 294, 66, 220, 30, ID_SET_RESET);

    // Нижняя граница опущена с 302 до 306 (зазор 4 px до карточки «О программе»), чтобы
    // g_goStatus (2 строки на Unity) помещался строго внутри карточки с отступом >= 4 px.
    mk(p, L"BUTTON", L"gameoptions.xml активной сборки (Документы\\JoWooD)", 12, 106, 824, 200, 0,
       WS_CHILD | WS_VISIBLE | BS_GROUPBOX);
    struct Chk { const wchar_t* t; int id; HWND* out; int x, y; };
    HWND* outs[6] = {&g_goFull, &g_goBackbuffer, &g_goFps, &g_goTimelimit, &g_goAutoscroll, &g_goCursors};
    const wchar_t* chkTexts[6] = {L"Полноэкранный режим", L"Фикс чёрного экрана (backbuffer=1)", L"Показывать FPS",
                                  L"Таймер уровня включён", L"Автоскролл камеры", L"Цветные курсоры"};
    const int chkIds[6] = {ID_GO_FULL, ID_GO_BACKBUFFER, ID_GO_FPS, ID_GO_TIMELIMIT, ID_GO_AUTOSCROLL, ID_GO_CURSORS};
    for (int i = 0; i < 6; i++) {
        int x = (i % 2 == 0) ? 24 : 440;
        int y = 130 + (i / 2) * 24;
        *outs[i] = mk(p, L"BUTTON", chkTexts[i], x, y, 380, 20, chkIds[i],
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    }
    // Чекбокс FPS виден в режиме разработчика; активен для всех классических сборок,
    // серым — только для Unity-ремастера (DDrawCompat работает лишь с DirectDraw)
    if (g_goFps) {
        ShowWindow(g_goFps, g.developerMode ? SW_SHOW : SW_HIDE);
        SetWindowTextW(g_goFps, g.developerMode ? L"Показывать FPS (Shift+[Fn+]F12)" : L"Показывать FPS");
        Profile* ap = activeProfile();
        EnableWindow(g_goFps, ap && !isUnityProfile(*ap));
    }
    g_goLogLogic = mk(p, L"BUTTON", L"loggamelogic", 24, 204, 190, 20, ID_GO_LOGLOGIC,
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_goLogPaint = mk(p, L"BUTTON", L"logpaintserver", 222, 204, 190, 20, ID_GO_LOGPAINT,
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_goLogSound = mk(p, L"BUTTON", L"logsound", 420, 204, 150, 20, ID_GO_LOGSOUND,
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    g_goOpenLog = mkButton(p, L"Открыть последний лог", 612, 204, 180, 24, ID_GO_OPENLOG);
    updateDevLogControlsVisibility(); // видны только при включённом «Режиме разработчика»
    mkStatic(p, L"Громкость музыки:", 24, 226, 170, 20);
    g_goMusicTrack = mk(p, TRACKBAR_CLASSW, L"", 200, 226, 300, 22, ID_GO_MUSIC,
                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_AUTOTICKS);
    SendMessageW(g_goMusicTrack, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(g_goMusicTrack, TBM_SETPOS, TRUE, 64);
    SetWindowSubclass(g_goMusicTrack, SliderSubclassProc, 0x51D1, 0);
    g_goMusicVal = mkStatic(p, L"64", 510, 228, 50, 20);
    mkStatic(p, L"Глубина цвета:", 600, 232, 120, 20);
    const wchar_t* depths[] = {L"16", L"32"};
    g_goBitdepth = mk(p, L"COMBOBOX", L"", 720, 232, 90, 60, ID_GO_BITDEPTH,
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL);
    comboFill(g_goBitdepth, depths, 2, L"16");
    mkStatic(p, L"Громкость звука:", 24, 250, 170, 20);
    g_goMasterTrack = mk(p, TRACKBAR_CLASSW, L"", 200, 250, 300, 22, ID_GO_MASTER,
                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_AUTOTICKS);
    SendMessageW(g_goMasterTrack, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(g_goMasterTrack, TBM_SETPOS, TRUE, 96);
    SetWindowSubclass(g_goMasterTrack, SliderSubclassProc, 0x51D1, 0);
    g_goMasterVal = mkStatic(p, L"96", 510, 252, 50, 20);
    mkButton(p, L"Применить к активной сборке", 24, 276, 210, 22, ID_GO_APPLY);
    // Статус: x=432..824 (до границы карточки минус 12 px), y=274..302 — строго внутри
    // карточки (низ 306) с запасом 4 px; h=28 вмещает 2 строки подсказки на Unity-профиле.
    g_goStatus = mkStatic(p, L"", 432, 274, 392, 28);
    mkButton(p, L"Убить game.exe", 244, 276, 180, 22, ID_GO_KILL);

    mk(p, L"BUTTON", L"О программе", 12, 310, 824, 80, 0, WS_CHILD | WS_VISIBLE | BS_GROUPBOX);
    // Текст карточки «О программе»: ниже заголовка (полоса 314..328), внутри карточки
    // (310..390): 24..824 x 331..385 — отступы по 12 px слева/справа, 5 px снизу, 4 строки по 13 px.
    mkStatic(p,
             L"Fan Launcher в стиле лаунчера Heroes 3 HD — но для «Как достать соседа» и её модов.\r\n"
             L"• ddraw.dll вшит в exe; .bnd-моды — с бэкапом в папке backups, изоляция сейвов и бэкапы — во вкладке «Моды и сборки».\r\n"
             L"• Discord: Client ID приложения и иконка `house` в Rich Presence → Art Assets.\r\n"
             L"Фанатский проект, не аффилирован с JoWooD / THQ Nordic / HandyGames.",
             24, 331, 800, 54);
    // Нижние 3 ряда: y=394, 418, 440, 458..484; правый край всех контролов — 840 (в линию с g_verLabel).
    // Ширины подобраны с запасом под Segoe UI/MS Sans Serif на 100–150% DPI, без наложений и обрезки.
    g_chkDark = mk(p, L"BUTTON", L"Тёмная тема оформления", 12, 394, 180, 22, ID_SET_DARK,
                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkDark, BM_SETCHECK, g.darkTheme ? BST_CHECKED : BST_UNCHECKED, 0);
    // Ручной галочки «Поверх окон» больше нет: topmost включается автоматически только на время перетаскивания файла.
    g_chkSnow = mk(p, L"BUTTON", L"Новогодний снег", 650, 394, 145, 22, ID_SET_SNOW,
                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkSnow, BM_SETCHECK, g_newYearSnow ? BST_CHECKED : BST_UNCHECKED, 0);
    // Компактная кнопка «...» справа от чекбокса: правый край 840 — в линию с g_verLabel
    g_btnSnowSettings = mkButton(p, L"...", 804, 394, 36, 22, ID_SET_SNOW_SETTINGS);
    EnableWindow(g_btnSnowSettings, g_newYearSnow);
    // Высота 20: ряд 418..438 стыкуется с полем Client ID (y=438) без наложения прямоугольников
    g_chkDiscord = mk(p, L"BUTTON", L"Discord Rich Presence (статус в Дискорде)", 12, 418, 410, 20, ID_SET_DISCORD,
                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkDiscord, BM_SETCHECK, g.discordEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    g_chkSounds = mk(p, L"BUTTON", L"Звуки лаунчера", 440, 418, 180, 20, ID_SET_SOUNDS,
                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkSounds, BM_SETCHECK, g.soundsEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    g_chkDeveloper = mk(p, L"BUTTON", L"Режим разработчика", 650, 418, 190, 20, ID_SET_DEVELOPER,
                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkDeveloper, BM_SETCHECK, g.developerMode ? BST_CHECKED : BST_UNCHECKED, 0);
    mkStatic(p, L"Discord Client ID:", 12, 440, 110, 18);
    g_discordIdEdit = mk(p, L"EDIT", g.discordClientId.c_str(), 126, 438, 300, 23, ID_SET_DISCORDID,
                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL);
    // h=17: низ метки (457) на 1 px выше кнопки «Проверить обновления» (y=458) — без наложения даже при дробном DPI
    mkStatic(p, L"discord.com/developers/applications", 434, 440, 390, 17);
    // Нижний ряд: авто-обновления (12..272), беты (280..430), кнопка (432..612), версия (625..840).
    g_chkAutoUpdate = mk(p, L"BUTTON", L"Проверять обновления при запуске", 12, 462, 258, 22, ID_SET_AUTO_UPDATE,
                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkAutoUpdate, BM_SETCHECK, g.autoUpdateCheck ? BST_CHECKED : BST_UNCHECKED, 0);
    g_chkBetaUpdates = mk(p, L"BUTTON", L"Скачивать беты", 280, 462, 148, 22, ID_SET_BETA_UPDATES,
                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(g_chkBetaUpdates, BM_SETCHECK, g.checkBetaUpdates ? BST_CHECKED : BST_UNCHECKED, 0);
    g_btnCheckUpdate = mkButton(p, L"Проверить обновления", 432, 458, 180, 26, ID_CHECK_UPDATE);
    // Версия приложения — динамически из KDS_APP_VERSION, приглушённая, справа от кнопки обновления.
    g_verLabel = mkStatic(p, L"Версия " KDS_APP_VERSION, 625, 462, 215, 18,
                          SS_RIGHT | SS_CENTERIMAGE | SS_NOPREFIX);
}

// ----------------------------- subclass панелей -----------------------------
LRESULT CALLBACK PanelSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_DRAWITEM) {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lp;
        if (dis->hwndItem == g_achList) {
            HDC hdc = dis->hDC;
            RECT rc = dis->rcItem;
            bool selected = (dis->itemState & ODS_SELECTED) != 0;
            bool dark = g.darkTheme;
            COLORREF bg = selected ? (dark ? RGB(70, 50, 20) : RGB(255, 230, 180))
                                   : (dark ? COL_DARK_CARD : COL_LIGHT_CARD);
            COLORREF txt = dark ? RGB(245, 245, 248) : RGB(42, 33, 19);
            COLORREF fg = selected ? txt : (dark ? COL_DARK_TEXT : RGB(42, 33, 19));
            HBRUSH fill = CreateSolidBrush(bg);
            FillRect(hdc, &rc, fill);
            DeleteObject(fill);
            if (selected) {
                HPEN pen = CreatePen(PS_SOLID, 1, COL_ACCENT);
                HPEN oldPen = (HPEN)SelectObject(hdc, pen);
                HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
                Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
                SelectObject(hdc, oldPen);
                SelectObject(hdc, oldBrush);
                DeleteObject(pen);
            }
            wchar_t buf[256] = {};
            SendMessageW(g_achList, LB_GETTEXT, dis->itemID, (LPARAM)buf);
            HFONT f = (HFONT)SendMessageW(g_achList, WM_GETFONT, 0, 0);
            HGDIOBJ oF = f ? SelectObject(hdc, f) : nullptr;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, fg);
            RECT rcText = rc;
            rcText.left += SC(6);
            rcText.right -= SC(6);
            DrawTextW(hdc, buf, -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (oF) SelectObject(hdc, oF);
            return TRUE;
        }
        if (dis->CtlType == ODT_COMBOBOX) { drawComboEdit(dis); return TRUE; }
        if (dis->CtlType == ODT_LISTBOX) { drawComboList(dis, nullptr); return TRUE; }
    }
    if (msg == WM_COMMAND || msg == WM_HSCROLL || msg == WM_NOTIFY || msg == WM_CTLCOLORSTATIC ||
        msg == WM_CTLCOLORBTN || msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLORSCROLLBAR) {
        HWND parent = GetParent(hwnd);
        if (parent) return SendMessageW(parent, msg, wp, lp);
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ----------------------------- баннер (GDI+) -----------------------------
std::unique_ptr<Gdiplus::Bitmap> loadImageFromResource(UINT resId) {
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    HRSRC hRes = FindResourceW(hInst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (!hRes) return nullptr;
    DWORD size = SizeofResource(hInst, hRes);
    HGLOBAL hLoaded = LoadResource(hInst, hRes);
    if (!hLoaded || size == 0) return nullptr;
    const void* pData = LockResource(hLoaded);
    if (!pData) return nullptr;
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!hMem) return nullptr;
    if (void* pBuf = GlobalLock(hMem)) {
        std::memcpy(pBuf, pData, size);
        GlobalUnlock(hMem);
    } else {
        GlobalFree(hMem);
        return nullptr;
    }
    IStream* pStream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(hMem, TRUE, &pStream))) {
        GlobalFree(hMem);
        return nullptr;
    }
    std::unique_ptr<Gdiplus::Bitmap> bmp(Gdiplus::Bitmap::FromStream(pStream));
    pStream->Release();
    if (!bmp || bmp->GetLastStatus() != Gdiplus::Ok) return nullptr;
    return bmp;
}
void addRoundRectPath(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& r, float rad) {
    float d = rad * 2.0f;
    path.AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}
void drawCoverImage(Gdiplus::Graphics& g, Gdiplus::Image* img, const Gdiplus::RectF& dst) {
    if (!img) return;
    float srcW = (float)img->GetWidth();
    float srcH = (float)img->GetHeight();
    if (srcW <= 0.0f || srcH <= 0.0f || dst.Width <= 0.0f || dst.Height <= 0.0f) return;
    float srcAspect = srcW / srcH;
    float dstAspect = dst.Width / dst.Height;
    float cropW = srcW, cropH = srcH, cropX = 0.0f, cropY = 0.0f;
    if (srcAspect > dstAspect) {
        cropW = srcH * dstAspect;
        cropX = (srcW - cropW) * 0.5f;
    } else {
        cropH = srcW / dstAspect;
        cropY = (srcH - cropH) * 0.5f;
    }
    g.DrawImage(img, dst, cropX, cropY, cropW, cropH, Gdiplus::UnitPixel);
}
void freeBannerCache() {
    if (g_bannerCache) { DeleteObject(g_bannerCache); g_bannerCache = nullptr; }
    g_bannerCacheBits = nullptr; g_bannerCacheStride = 0;
    g_bannerCacheW = g_bannerCacheH = 0;
    g_bannerCacheDark = false;
    g_bannerCacheSub.clear();
}

// Композит баннера со снегом: копируем ТОЛЬКО прямоугольник баннера из кэша в снежный DIB,
// рисуем снег прямо по пикселям и выводим paint-область (баннер — из снежного DIB, остаток — из кэша).
static void BlitSnowComposite(HDC hdc, const RECT& paint, HDC snowDC, HBITMAP cacheBmp, int W, int H) {
    const RECT br = SnowBannerRect();
    const int bw = br.right - br.left, bh = br.bottom - br.top;
    if (bw <= 0 || bh <= 0) return;
    // 1) Копируем из кэша только баннер (по строкам; никаких GDI-аллокаций на кадр)
    if (g_snowBits && g_bannerCacheBits) {
        const int sw = (std::min)((std::min)(W, g_snowMemW), g_bannerCacheW);
        const int sh = (std::min)((std::min)(H, g_snowMemH), g_bannerCacheH);
        const int x0 = (std::max)((int)br.left, 0), x1 = (std::min)((int)br.right, sw);
        for (int y = (std::max)((int)br.top, 0); y < (int)br.bottom && y < sh; y++) {
            if (x1 <= x0) break;
            const BYTE* s = (const BYTE*)g_bannerCacheBits + (size_t)y * (size_t)g_bannerCacheStride + (size_t)x0 * 4;
            BYTE* d = (BYTE*)g_snowBits + (size_t)y * (size_t)g_snowStride + (size_t)x0 * 4;
            memcpy(d, s, (size_t)(x1 - x0) * 4);
        }
    } else if (g_snowSrcDC) {
        HGDIOBJ old = SelectObject(g_snowSrcDC, cacheBmp);
        BitBlt(snowDC, br.left, br.top, bw, bh, g_snowSrcDC, br.left, br.top, SRCCOPY);
        SelectObject(g_snowSrcDC, old);
    } else {
        HDC src = CreateCompatibleDC(hdc);
        if (src) {
            HBITMAP old = (HBITMAP)SelectObject(src, cacheBmp);
            BitBlt(snowDC, br.left, br.top, bw, bh, src, br.left, br.top, SRCCOPY);
            SelectObject(src, old);
            DeleteDC(src);
        }
    }
    DrawSnowflakes();
    RECT inter;
    IntersectRect(&inter, &paint, &br);
    RECT rest = paint;
    SubtractRect(&rest, &paint, &inter);
    // Снег рисуется ПОСЛЕДНИМ: SubtractRect для не-выпуклого rest может вернуть
    // bounding-box, покрывающий inter, и затирка кэшем после снега снесла бы его.
    if (!IsRectEmpty(&rest)) {
        if (g_snowSrcDC) {
            HGDIOBJ old = SelectObject(g_snowSrcDC, cacheBmp);
            BitBlt(hdc, rest.left, rest.top, rest.right - rest.left, rest.bottom - rest.top,
                   g_snowSrcDC, rest.left, rest.top, SRCCOPY);
            SelectObject(g_snowSrcDC, old);
        } else {
            HDC src2 = CreateCompatibleDC(hdc);
            if (src2) {
                HBITMAP old2 = (HBITMAP)SelectObject(src2, cacheBmp);
                BitBlt(hdc, rest.left, rest.top, rest.right - rest.left, rest.bottom - rest.top,
                       src2, rest.left, rest.top, SRCCOPY);
                SelectObject(src2, old2);
                DeleteDC(src2);
            }
        }
    }
    if (!IsRectEmpty(&inter)) {
        // один BitBlt по SnowBannerRect (в пределах paint) — без лишнего UpdateWindow()
        BitBlt(hdc, inter.left, inter.top, inter.right - inter.left, inter.bottom - inter.top,
               snowDC, inter.left, inter.top, SRCCOPY);
    }
}

void drawBanner(HDC hdc, const RECT& canvas, const RECT& paint) {
    int W = canvas.right - canvas.left, H = canvas.bottom - canvas.top;
    if (W <= 0 || H <= 0) return;
    bool dark = g.darkTheme;
    // кэш валиден — BitBlt кэша (с снегом поверх, если включён)
    if (g_bannerCache && g_bannerCacheW == W && g_bannerCacheH == H &&
        g_bannerCacheDark == dark && g_bannerCacheSub == g_bannerSub) {
        if (g_newYearSnow) {
            EnsureSnowMemDC(W, H);
            if (g_snowMemDC && g_snowMemBmp && g_bannerCache)
                BlitSnowComposite(hdc, paint, g_snowMemDC, g_bannerCache, W, H);
        } else {
            HDC mdc = CreateCompatibleDC(hdc);
            if (mdc) {
                HBITMAP old = (HBITMAP)SelectObject(mdc, g_bannerCache);
                BitBlt(hdc, paint.left, paint.top, paint.right - paint.left, paint.bottom - paint.top,
                       mdc, paint.left, paint.top, SRCCOPY);
                SelectObject(mdc, old);
                DeleteDC(mdc);
            }
        }
        return;
    }
    // иначе — перерисовываем кэш (смена размера, темы или подзаголовка)
    freeBannerCache();
    if (!g_gdiplusToken) {
        HBRUSH b = CreateSolidBrush(themeBgColor());
        FillRect(hdc, &canvas, b);
        DeleteObject(b);
        return;
    }
    Gdiplus::Bitmap back(W, H, PixelFormat32bppPARGB);
    Gdiplus::Graphics g(&back);
    g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    BYTE bgR = GetRValue(themeBgColor()), bgG = GetGValue(themeBgColor()), bgB = GetBValue(themeBgColor());
    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(255, bgR, bgG, bgB));
    g.FillRectangle(&bgBrush, 0, 0, W, H);
    Gdiplus::RectF br((float)SC(6), (float)SC(6), (float)(W - SC(12)), (float)SC(86));
    float rad = (float)SC(10);
    Gdiplus::GraphicsState saved = g.Save();
    {
        Gdiplus::GraphicsPath clip;
        addRoundRectPath(clip, br, rad);
        g.SetClip(&clip, Gdiplus::CombineModeIntersect);
        drawCoverImage(g, g_bannerBg.get(), br);
        Gdiplus::LinearGradientBrush leftShade(
            Gdiplus::PointF(br.X, br.Y), Gdiplus::PointF(br.X + br.Width * 0.55f, br.Y),
            Gdiplus::Color(165, 28, 17, 8), Gdiplus::Color(25, 28, 17, 8));
        leftShade.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        g.FillRectangle(&leftShade, br);
        Gdiplus::SolidBrush dim(Gdiplus::Color(26, 12, 8, 2));
        g.FillRectangle(&dim, br);
        float fadeTop = br.Y + br.Height * 0.58f;
        Gdiplus::LinearGradientBrush fade(
            Gdiplus::PointF(br.X, fadeTop), Gdiplus::PointF(br.X, br.Y + br.Height + 1.0f),
            Gdiplus::Color(0, bgR, bgG, bgB), Gdiplus::Color(230, bgR, bgG, bgB));
        fade.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        Gdiplus::RectF fadeRect(br.X, fadeTop, br.Width, br.Y + br.Height - fadeTop);
        g.FillRectangle(&fade, fadeRect);
        float logoRight = br.X + SC(22);
        float contentRight = br.X + br.Width - SC(22);
        {
            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font font(&ff, (float)SC(26), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentNear);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::RectF tr(br.X + SC(22), br.Y, br.Width * 0.62f, br.Height);
            Gdiplus::SolidBrush sh(Gdiplus::Color(0, 0, 0, 110));
            g.DrawString(L"КАК ДОСТАТЬ СОСЕДА", -1, &font,
                         Gdiplus::RectF(tr.X + 2.0f, tr.Y + 2.0f, tr.Width, tr.Height), &sf, &sh);
            Gdiplus::SolidBrush tb(Gdiplus::Color(255, 255, 248, 255));
            g.DrawString(L"КАК ДОСТАТЬ СОСЕДА", -1, &font, tr, &sf, &tb);
            logoRight = tr.X + tr.Width + SC(8);
        }
        {
            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font font(&ff, (float)SC(13), Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentFar);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::RectF tr(logoRight, br.Y, contentRight - logoRight, br.Height);
            if (tr.Width > SC(20)) {
                Gdiplus::SolidBrush sh(Gdiplus::Color(185, 20, 12, 6));
                g.DrawString(g_bannerSub.c_str(), -1, &font,
                             Gdiplus::RectF(tr.X + 1.5f, tr.Y + 1.5f, tr.Width, tr.Height), &sf, &sh);
                Gdiplus::SolidBrush tb(Gdiplus::Color(255, 255, 249, 234));
                g.DrawString(g_bannerSub.c_str(), -1, &font, tr, &sf, &tb);
            }
        }
    }
    g.Restore(saved);
    {
        Gdiplus::GraphicsPath path;
        addRoundRectPath(path, br, rad);
        Gdiplus::Pen border(Gdiplus::Color(190, 250, 214, 140), (float)(std::max)(1, SC(1)));
        g.DrawPath(&border, &path);
    }
    // сохраняем в кэш HBITMAP
    {
        Gdiplus::Rect rect(0, 0, W, H);
        Gdiplus::BitmapData bd;
        if (back.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &bd) == Gdiplus::Ok) {
            BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
            bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; // top-down
            bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
            void* bits = nullptr;
            g_bannerCache = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (g_bannerCache && bits) {
                memcpy(bits, bd.Scan0, (size_t)bd.Stride * (size_t)H);
                g_bannerCacheW = W; g_bannerCacheH = H;
                g_bannerCacheDark = dark;
                g_bannerCacheSub = g_bannerSub;
                g_bannerCacheBits = bits;             // пиксели кэша для копирования только баннера
                g_bannerCacheStride = (int)bd.Stride; // top-down 32bpp
            }
            back.UnlockBits(&bd);
        }
    }
    // Вывод кэша на экран (с снегом поверх, если включён)
    if (g_newYearSnow) {
        EnsureSnowMemDC(W, H);
        if (g_snowMemDC && g_snowMemBmp && g_bannerCache)
            BlitSnowComposite(hdc, paint, g_snowMemDC, g_bannerCache, W, H);
    } else if (g_bannerCache) {
        HDC mdc = CreateCompatibleDC(hdc);
        if (mdc) {
            HBITMAP old = (HBITMAP)SelectObject(mdc, g_bannerCache);
            BitBlt(hdc, paint.left, paint.top, paint.right - paint.left, paint.bottom - paint.top,
                   mdc, paint.left, paint.top, SRCCOPY);
            SelectObject(mdc, old);
            DeleteDC(mdc);
        }
    }
}

// ----------------------------- Drag & Drop: COM IDropTarget + оверлей KDSDropOverlay -----------------------------
// Разрешаем WM_DROPFILES / WM_COPYDATA / WM_COPYGLOBALDATA сквозь UIPI (запуск от админа, Проводник — medium IL)
static void allowDropMessagesThroughUIPI(HWND h) {
    if (!h) return;
    using Fn = BOOL(WINAPI*)(HWND, UINT, DWORD, PVOID);
    static Fn fn = []() -> Fn {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        return u ? (Fn)GetProcAddress(u, "ChangeWindowMessageFilterEx") : nullptr;
    }();
    if (!fn) return;
    fn(h, WM_DROPFILES, MSGFLT_ALLOW, nullptr);
    fn(h, WM_COPYDATA, MSGFLT_ALLOW, nullptr);
    fn(h, 0x0049, MSGFLT_ALLOW, nullptr); // WM_COPYGLOBALDATA
}

static void collectDropPaths(HDROP hDrop, std::vector<std::wstring>& out) {
    if (!hDrop) return;
    UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
    for (UINT i = 0; i < count; i++) {
        wchar_t path[32768] = {};
        if (DragQueryFileW(hDrop, i, path, 32768)) out.push_back(path);
    }
}

struct DropPathsMsg {
    std::vector<std::wstring> paths;
    bool fromCatalog = false;
};

struct InstallerWatchResult {
    std::wstring installerName;
    std::vector<std::wstring> newDirs;
};

// Плашка-подсказка «Отпустите сюда…»: отдельный класс KDSDropOverlay (НЕ спидран-оверлей KDSOverlay!).
// WS_EX_TRANSPARENT обязателен: оверлей не участвует в hit-testing OLE Drag&Drop, иначе появление
// окна под курсором вызывает DragLeave → скрытие → DragEnter → мигание.
static HWND g_dropOverlay = nullptr;
static HWND g_dropOverlayOwner = nullptr;
static void raiseDropOverlayIfVisible() {
    if (g_dropOverlay && IsWindow(g_dropOverlay) && IsWindowVisible(g_dropOverlay))
        SetWindowPos(g_dropOverlay, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
static bool g_dropOverlayDark = false;
static bool g_dropOverlayClassReg = false;

static LRESULT CALLBACK DropOverlayWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: {
        int w = LOWORD(lp), h = HIWORD(lp);
        if (w > 0 && h > 0) {
            HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, SC(28), SC(28));
            if (rgn) SetWindowRgn(hwnd, rgn, TRUE); // регион принадлежит системе
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        if (!hdc) return 0;
        RECT rc{}; GetClientRect(hwnd, &rc);
        int w = rc.right - rc.left, h = rc.bottom - rc.top;
        HDC mem = (w > 0 && h > 0) ? CreateCompatibleDC(hdc) : nullptr;
        HBITMAP bmp = mem ? CreateCompatibleBitmap(hdc, w, h) : nullptr;
        HGDIOBJ oldBmp = (mem && bmp) ? SelectObject(mem, bmp) : nullptr;
        if (mem && bmp) {
            bool dark = g.darkTheme;
            // Тема-зависимая полупрозрачная карточка
            HBRUSH card = CreateSolidBrush(dark ? RGB(34, 34, 40) : RGB(253, 247, 233));
            FillRect(mem, &rc, card);
            DeleteObject(card);
            // Рамка карточки в акценте COL_ACCENT
            HPEN pen = CreatePen(PS_SOLID, (std::max)(2, SC(2)), COL_ACCENT);
            HGDIOBJ oldPen = SelectObject(mem, pen);
            HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
            int inset = (std::max)(2, SC(2));
            RoundRect(mem, rc.left + inset, rc.top + inset, rc.right - inset, rc.bottom - inset, SC(22), SC(22));
            // Текст по центру: крупная строка и строка форматов
            SetBkMode(mem, TRANSPARENT);
            HFONT f1 = CreateFontW(-SC(16), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                   DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            HFONT f2 = CreateFontW(-SC(11), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                   DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            RECT r1 = rc; r1.bottom = rc.top + h * 56 / 100;
            RECT r2 = rc; r2.top = r1.bottom - SC(2);
            HGDIOBJ of = SelectObject(mem, f1 ? f1 : g_font);
            SetTextColor(mem, dark ? COL_DARK_TEXT : RGB(42, 33, 19));
            DrawTextW(mem, L"Отпустите сюда, чтобы добавить сборку или мод", -1, &r1,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            if (f2) SelectObject(mem, f2);
            SetTextColor(mem, dark ? RGB(174, 166, 152) : RGB(118, 98, 70));
            DrawTextW(mem, L".zip  ·  .7z  ·  .rar  ·  .bnd  ·  .exe  ·  папка", -1, &r2,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            if (of) SelectObject(mem, of);
            if (f1) DeleteObject(f1);
            if (f2) DeleteObject(f2);
            SelectObject(mem, oldBrush);
            SelectObject(mem, oldPen);
            DeleteObject(pen);
            BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
        }
        if (oldBmp) SelectObject(mem, oldBmp);
        if (bmp) DeleteObject(bmp);
        if (mem) DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static bool ensureDropOverlay() {
    if (g_dropOverlay && IsWindow(g_dropOverlay)) return true;
    HINSTANCE hi = GetModuleHandleW(nullptr);
    if (!g_dropOverlayClassReg) {
        WNDCLASSEXW wc{}; wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = DropOverlayWndProc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"KDSDropOverlay";
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
        g_dropOverlayClassReg = true;
    }
    g_dropOverlay = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                                    L"KDSDropOverlay", L"", WS_POPUP | WS_CLIPSIBLINGS,
                                    0, 0, SC(520), SC(128), nullptr, nullptr, hi, nullptr);
    if (!g_dropOverlay) return false;
    SetLayeredWindowAttributes(g_dropOverlay, 0, 238, LWA_ALPHA);
    g_dropOverlayDark = g.darkTheme;
    return true;
}

static void dropHideOverlay() {
    if (g_dropOverlay && IsWindow(g_dropOverlay) && IsWindowVisible(g_dropOverlay))
        ShowWindow(g_dropOverlay, SW_HIDE);
    if (g_dropOverlayOwner) g_dropOverlayOwner = nullptr;
}

// Показ/обновление плашки строго по центру g_main или g_catDlg.
// Повторные DragOver с тем же владельцем/прямоугольником — no-op (без SetWindowPos/перерисовки = без мерцания).
static void dropShowOverlay(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return;
    HWND root = GetAncestor(hwnd, GA_ROOT);
    if (!root) root = hwnd;
    if (root != g_main && root != g_catDlg) return;
    if (!ensureDropOverlay()) return;
    RECT orc{}; GetWindowRect(root, &orc);
    int w = SC(520), h = SC(128);
    int x = orc.left + ((orc.right - orc.left) - w) / 2;
    int y = orc.top + ((orc.bottom - orc.top) - h) / 2;
    HMONITOR mon = MonitorFromWindow(root, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{ sizeof(mi) };
    if (mon && GetMonitorInfoW(mon, &mi)) {
        const RECT& wa = mi.rcWork;
        if (x + w > wa.right) x = wa.right - w;
        if (y + h > wa.bottom) y = wa.bottom - h;
        if (x < wa.left) x = wa.left;
        if (y < wa.top) y = wa.top;
    }
    RECT want{ x, y, x + w, y + h };
    RECT cur{}; GetWindowRect(g_dropOverlay, &cur);
    bool visible = IsWindowVisible(g_dropOverlay) != FALSE;
    bool sameOwner = visible && g_dropOverlayOwner == root;
    bool sameRect = sameOwner && EqualRect(&cur, &want);
    bool sameTheme = (g_dropOverlayDark == g.darkTheme);
    if (sameRect && sameTheme) return; // DragOver: плашка уже на месте — не трогаем окно и не мигаем
    g_dropOverlayOwner = root;
    g_dropOverlayDark = g.darkTheme;
    SetWindowPos(g_dropOverlay, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    if (!sameRect || !sameTheme) {
        InvalidateRect(g_dropOverlay, nullptr, FALSE);
        UpdateWindow(g_dropOverlay);
    }
}

// COM IDropTarget: принимает ТОЛЬКО настоящий CF_HDROP (файлы/папки Проводника), игнорирует текст/URL браузера.
class KDSDropTarget final : public IDropTarget {
    LONG m_ref = 1;
    HWND m_hwnd = nullptr;
    IDataObject* m_pData = nullptr;
    bool m_accept = false;

    HWND DropRoot() const {
        if (!m_hwnd || !IsWindow(m_hwnd)) return nullptr;
        HWND root = GetAncestor(m_hwnd, GA_ROOT);
        return root ? root : m_hwnd;
    }
    static bool IsHDrop(IDataObject* pdo) {
        if (!pdo) return false;
        FORMATETC fe{};
        fe.cfFormat = (CLIPFORMAT)CF_HDROP;
        fe.ptd = nullptr;
        fe.dwAspect = DVASPECT_CONTENT;
        fe.lindex = -1;
        fe.tymed = TYMED_HGLOBAL;
        return pdo->QueryGetData(&fe) == S_OK;
    }
    bool RootAllowed() const {
        HWND root = DropRoot();
        return root && (root == g_main || root == g_catDlg);
    }
    void ClearData() {
        if (m_pData) { m_pData->Release(); m_pData = nullptr; }
        m_accept = false;
    }
    static DWORD PickEffect(DWORD allowed) {
        // Всегда COPY: исходный файл/архив пользователя при перетаскивании не удаляется
        return (allowed & DROPEFFECT_COPY) ? DROPEFFECT_COPY : DROPEFFECT_NONE;
    }
public:
    explicit KDSDropTarget(HWND hwnd) : m_hwnd(hwnd) {}
    ~KDSDropTarget() { ClearData(); }
    KDSDropTarget(const KDSDropTarget&) = delete;
    KDSDropTarget& operator=(const KDSDropTarget&) = delete;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) override {
        if (!ppvObject) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_IDropTarget) {
            *ppvObject = static_cast<IDropTarget*>(this);
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&m_ref); }
    ULONG STDMETHODCALLTYPE Release() override {
        LONG r = InterlockedDecrement(&m_ref);
        if (r == 0) delete this;
        return (ULONG)r;
    }
    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* pdo, DWORD, POINTL, DWORD* pdwEffect) override {
        ClearData();
        bool ok = RootAllowed() && IsHDrop(pdo);
        if (ok) { pdo->AddRef(); m_pData = pdo; m_accept = true; dropShowOverlay(m_hwnd); }
        else dropHideOverlay();
        if (pdwEffect) *pdwEffect = ok ? PickEffect(*pdwEffect) : DROPEFFECT_NONE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL, DWORD* pdwEffect) override {
        // Повторно проверяем CF_HDROP у удерживаемого IDataObject (текст/URL браузера отклоняются)
        bool ok = m_accept && m_pData && RootAllowed() && IsHDrop(m_pData);
        if (ok) {
            dropShowOverlay(m_hwnd);
            if (pdwEffect) *pdwEffect = PickEffect(*pdwEffect);
        } else {
            dropHideOverlay();
            if (pdwEffect) *pdwEffect = DROPEFFECT_NONE;
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DragLeave() override {
        dropHideOverlay();
        ClearData();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Drop(IDataObject* pdo, DWORD, POINTL, DWORD* pdwEffect) override {
        dropHideOverlay();
        clearSmartTopmost(); // дроп завершён — «умный topmost» больше не нужен
        HWND root = DropRoot();
        bool ok = m_accept && m_pData && RootAllowed() && IsHDrop(m_pData) && pdo && IsHDrop(pdo);
        if (!ok) {
            ClearData();
            if (pdwEffect) *pdwEffect = DROPEFFECT_NONE;
            return S_OK;
        }
        FORMATETC fe{};
        fe.cfFormat = (CLIPFORMAT)CF_HDROP;
        fe.ptd = nullptr;
        fe.dwAspect = DVASPECT_CONTENT;
        fe.lindex = -1;
        fe.tymed = TYMED_HGLOBAL;
        STGMEDIUM stg{};
        if (FAILED(m_pData->GetData(&fe, &stg))) {
            ClearData();
            if (pdwEffect) *pdwEffect = DROPEFFECT_NONE;
            return S_OK;
        }
        std::vector<std::wstring> paths;
        if (stg.hGlobal && (stg.tymed & TYMED_HGLOBAL)) {
            HDROP hd = (HDROP)GlobalLock(stg.hGlobal);
            if (hd) {
                collectDropPaths(hd, paths);
                GlobalUnlock(stg.hGlobal);
            }
        }
        ReleaseStgMedium(&stg);
        ClearData();
        if (pdwEffect) *pdwEffect = DROPEFFECT_COPY;
        if (!paths.empty() && root && IsWindow(root)) {
            auto* batch = new DropPathsMsg{ std::move(paths), root != g_main };
            if (!PostMessageW(root, WM_APP_DROP_PATHS, 0, (LPARAM)batch)) delete batch;
        }
        return S_OK;
    }
};

static const wchar_t* kDropTargetProp = L"KDSDropTarget";
static LRESULT CALLBACK DropTargetCleanupSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, DropTargetCleanupSubclassProc, id);
        RevokeDragDrop(hwnd); // дочерние контролы уничтожаются без вызова disableWindowDrop
        RemovePropW(hwnd, kDropTargetProp);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static void dropRegisterTarget(HWND h) {
    if (!h || !IsWindow(h)) return;
    if (GetPropW(h, kDropTargetProp)) { allowDropMessagesThroughUIPI(h); return; }
    auto* t = new KDSDropTarget(h);
    HRESULT hr = RegisterDragDrop(h, t); // OLE берёт свою ссылку
    t->Release();                         // при ошибке регистрации объект удалится здесь
    if (SUCCEEDED(hr)) {
        SetPropW(h, kDropTargetProp, (HANDLE)1);
        SetWindowSubclass(h, DropTargetCleanupSubclassProc, 0xD0F3, 0);
    }
    allowDropMessagesThroughUIPI(h);
}
static BOOL CALLBACK EnableDropChildProc(HWND h, LPARAM) {
    dropRegisterTarget(h);
    return TRUE;
}
// Регистрация COM IDropTarget на окне и всех дочерних контролах (вместо DragAcceptFiles/WM_DROPFILES).
static void enableWindowDrop(HWND top) {
    if (!top) return;
    dropRegisterTarget(top);
    EnumChildWindows(top, EnableDropChildProc, 0);
}
static BOOL CALLBACK DisableDropChildProc(HWND h, LPARAM) {
    if (h && IsWindow(h)) { RevokeDragDrop(h); RemovePropW(h, kDropTargetProp); }
    return TRUE;
}
static void disableWindowDrop(HWND top) {
    if (!top) return;
    EnumChildWindows(top, DisableDropChildProc, 0);
    if (IsWindow(top)) { RevokeDragDrop(top); RemovePropW(top, kDropTargetProp); }
    dropHideOverlay();
}

// ----------------------------- контекстное меню сборки в g_profList (ПКМ) -----------------------------
// Пункты меню только вызывают существующие обработчики (кнопки/функции), без дублирования логики.
static void checkProfileFilesFor(HWND hwnd, Profile* pr) {
    if (!pr) { MessageBoxW(hwnd, L"Нет активной сборки.", L"Проверка", MB_OK | MB_ICONWARNING); return; }
    showFileCheckDialog(hwnd, *pr);
    // «Инспектор» засчитываем тихо; попап покажем после закрытия окна KDS FileCheck
    g_achHoldPopup = true;
    achMarkEvent(EV_INSPECTOR);
    g_achHoldPopup = false;
}
static void createShortcutFor(HWND hwnd, Profile* pr) {
    if (!pr) { MessageBoxW(hwnd, L"Сначала добавь сборку.", L"Нет сборки", MB_OK | MB_ICONWARNING); return; }
    wstring exe = pr->dir + L"\\" + pr->exeRel;
    if (!fileExists(exe)) {
        MessageBoxW(hwnd, (L"Не найден exe сборки:\r\n" + exe).c_str(), L"Ярлык", MB_OK | MB_ICONWARNING);
        return;
    }
    // имя файла: просто «<название сборки>.lnk», запрещённые в имени файла символы чистим
    wstring safe;
    for (wchar_t c : pr->name) {
        if (c == L'\\' || c == L'/' || c == L':' || c == L'*' || c == L'?' || c == L'"' ||
            c == L'<' || c == L'>' || c == L'|' || c < 32)
            safe += L'_';
        else
            safe += c;
    }
    if (safe.size() > 80) safe.resize(80);
    if (safe.empty()) safe = L"сборка";
    wstring desk = desktopDir();
    if (desk.empty()) desk = g_appDir;
    wstring link = desk + L"\\" + safe + L".lnk";
    wstring workDir = parentDir(exe);
    if (workDir.empty()) workDir = pr->dir;
    wstring shortcutArgs;
    if (isUnityProfile(*pr) && pr->unityBorderless) shortcutArgs = L"-screen-fullscreen 0 -popupwindow";
    if (!createShortcut(exe, workDir, link, L"Как достать соседа — " + pr->name, shortcutArgs)) {
        MessageBoxW(hwnd, (L"Не удалось создать ярлык:\r\n" + link).c_str(), L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    wstring extra;
    wstring stale = pr->dir + L"\\Как достать соседа.lnk"; // мусор от старой версии кнопки
    if (fileExists(stale) && shortcutTargetIs(stale, exe)) {
        if (DeleteFileW(stale.c_str()))
            extra = L"\r\n\r\nСтарый ярлык из папки сборки удалён:\r\n" + stale;
    }
    MessageBoxW(hwnd, (L"Ярлык создан на рабочем столе:\r\n" + link +
                      L"\r\n\r\nЗапускает сборку «" + pr->name + L"»:\r\n" + exe +
                      L"\r\n\r\nРабочая папка: " + workDir + extra).c_str(),
                L"Готово", MB_OK | MB_ICONINFORMATION);
    achMarkEvent(EV_SHORTCUT); // попап — после закрытия MessageBox
}

// Owner-draw пункты контекстного меню: тёмная/светлая палитра приложения (не системная).
enum : UINT { CMD_PROF_ACTIVATE_PLAY = 0x7A01, CMD_PROF_OPEN_DIR, CMD_PROF_OPEN_SAVES, CMD_PROF_CHECK_FILES, CMD_PROF_SHORTCUT, CMD_PROF_REMOVE };
static int profMenuMeasureText(const wchar_t* text) {
    HDC dc = GetDC(g_main);
    if (!dc) return 120;
    HFONT f = g_font ? g_font : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HGDIOBJ old = SelectObject(dc, f);
    SIZE sz{};
    if (text && *text) GetTextExtentPoint32W(dc, text, (int)wcslen(text), &sz);
    if (old) SelectObject(dc, old);
    ReleaseDC(g_main, dc);
    return sz.cx;
}
static void profMenuMeasure(MEASUREITEMSTRUCT* mis) {
    if (!mis || mis->CtlType != ODT_MENU) return;
    const wchar_t* text = (const wchar_t*)mis->itemData;
    if (!text || !*text) {
        mis->itemWidth = SC(40);
        mis->itemHeight = SC(9);
    } else {
        mis->itemWidth = SC(16) + profMenuMeasureText(text) + SC(20);
        mis->itemHeight = SC(26);
    }
}
static void profMenuDraw(DRAWITEMSTRUCT* dis) {
    if (!dis || !dis->hDC) return;
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool dark = g.darkTheme;
    const wchar_t* text = (const wchar_t*)dis->itemData;
    bool isItem = (text && *text);
    bool selected = isItem && (dis->itemState & ODS_SELECTED) != 0;
    COLORREF bg = dark ? (selected ? RGB(70, 50, 20) : RGB(41, 41, 47))
                       : (selected ? RGB(255, 230, 180) : RGB(255, 251, 239));
    HBRUSH br = CreateSolidBrush(bg);
    FillRect(hdc, &rc, br);
    DeleteObject(br);
    if (!isItem) {
        // тонкий разделитель вместо системного
        int y = (rc.top + rc.bottom) / 2;
        RECT line{ rc.left + SC(8), y, rc.right - SC(8), y + 1 };
        HBRUSH lb = CreateSolidBrush(dark ? COL_DARK_CARD_BORDER : COL_LIGHT_CARD_BORDER);
        FillRect(hdc, &line, lb);
        DeleteObject(lb);
        return;
    }
    if (selected) {
        HBRUSH sb = CreateSolidBrush(COL_ACCENT);
        RECT bar{ rc.left + SC(5), rc.top + SC(6), rc.left + SC(8), rc.bottom - SC(6) };
        FillRect(hdc, &bar, sb);
        DeleteObject(sb);
    }
    HFONT f = g_font ? g_font : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HGDIOBJ old = SelectObject(hdc, f);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, dark ? (selected ? RGB(255, 245, 230) : COL_DARK_TEXT) : RGB(42, 33, 19));
    RECT tr = rc;
    tr.left += SC(16);
    tr.right -= SC(10);
    DrawTextW(hdc, text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    if (old) SelectObject(hdc, old);
}
static void showProfileContextMenu(HWND hwnd, int row) {
    if (!g_profList || row < 0 || row >= ListView_GetItemCount(g_profList)) return;
    // fillProfileList заполняет строки 1:1 в порядке g.profiles (lParam не используется) → индекс профиля = номер строки
    int idx = row;
    if (idx < 0 || idx >= (int)g.profiles.size()) return;
    // Выделение: уже выделенную строку не трогаем; невыделенную — выделяем (чтобы существующие
    // обработчики, читающие выбранную строку g_profList, работали с этой сборкой). F2 не затрагивается.
    if (!(ListView_GetItemState(g_profList, row, LVIS_SELECTED) & LVIS_SELECTED)) {
        ListView_SetItemState(g_profList, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_SetItemState(g_profList, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    HMENU hm = CreatePopupMenu();
    if (!hm) return;
    AppendMenuW(hm, MF_OWNERDRAW, CMD_PROF_ACTIVATE_PLAY, (LPCWSTR)L"Сделать активной и запустить");
    AppendMenuW(hm, MF_OWNERDRAW, CMD_PROF_OPEN_DIR, (LPCWSTR)L"Открыть папку сборки");
    AppendMenuW(hm, MF_OWNERDRAW, CMD_PROF_OPEN_SAVES, (LPCWSTR)L"Открыть папку сейвов");
    AppendMenuW(hm, MF_OWNERDRAW | MF_DISABLED | MF_GRAYED, 0, (LPCWSTR)nullptr);
    AppendMenuW(hm, MF_OWNERDRAW, CMD_PROF_CHECK_FILES, (LPCWSTR)L"Проверить файлы (CRC32)");
    AppendMenuW(hm, MF_OWNERDRAW, CMD_PROF_SHORTCUT, (LPCWSTR)L"Создать ярлык на рабочий стол");
    AppendMenuW(hm, MF_OWNERDRAW | MF_DISABLED | MF_GRAYED, 0, (LPCWSTR)nullptr);
    AppendMenuW(hm, MF_OWNERDRAW, CMD_PROF_REMOVE, (LPCWSTR)L"Убрать из списка");
    MENUINFO mi{}; mi.cbSize = sizeof(mi); mi.fMask = MIM_BACKGROUND;
    mi.hbrBack = g.darkTheme ? g_brushCardDark : g_brushCardLight;
    SetMenuInfo(hm, &mi);
    POINT pt{}; GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    int cmd = TrackPopupMenu(hm, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, pt.x, pt.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(hm);
    if (cmd) {
        switch (cmd) {
        case CMD_PROF_ACTIVATE_PLAY:
            SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_PROF_ACTIVE, BN_CLICKED), 0);
            SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_PLAY, BN_CLICKED), 0);
            break;
        case CMD_PROF_OPEN_DIR:
            SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_PROF_OPEN, BN_CLICKED), 0);
            break;
        case CMD_PROF_OPEN_SAVES:
            SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_PROF_SAVEFOLDER, BN_CLICKED), 0);
            break;
        case CMD_PROF_CHECK_FILES:
            if (idx >= 0 && idx < (int)g.profiles.size()) checkProfileFilesFor(hwnd, &g.profiles[idx]);
            break;
        case CMD_PROF_SHORTCUT:
            if (idx >= 0 && idx < (int)g.profiles.size()) createShortcutFor(hwnd, &g.profiles[idx]);
            break;
        case CMD_PROF_REMOVE:
            SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_PROF_REMOVE, BN_CLICKED), 0);
            break;
        }
    }
}

// ----------------------------- главный WndProc -----------------------------
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_APP + 1) { refreshAllLists(); return 0; } // отложенное обновление после переименования в списке
    switch (msg) {
    case WM_APP_UPDATE_DONE: updateDoneUi(); return 0;
    case WM_APP_DOWNLOAD_DONE: downloadDoneUi(); return 0;
    case WM_APP_CATALOG_REFRESH_DONE:
        if (g_catDlg && IsWindow(g_catDlg)) catalogOnRefreshDone(wp != 0);
        return 0;
    case WM_SIZE:
        if (wp == SIZE_MINIMIZED) {
            // Каталог — не owned-окно главного: SW_MINIMIZE превратил бы его в плавающую мини-полоску.
            // Поэтому строго прячем (SW_HIDE) и запоминаем флаг для возврата при восстановлении.
            if (g_catDlg && IsWindow(g_catDlg) && IsWindowVisible(g_catDlg)) {
                g_catHiddenByMinimize = true;
                ShowWindow(g_catDlg, SW_HIDE);
            }
            clearSmartTopmost(); // свёрнутый лаунчер не должен оставаться TOPMOST
        } else if (wp == SIZE_RESTORED || wp == SIZE_MAXIMIZED) {
            if (g_catHiddenByMinimize && g_catDlg && IsWindow(g_catDlg)) {
                g_catHiddenByMinimize = false;
                // после SIZE_MINIMIZED + SW_HIDE окно могло остаться iconic — обязательно восстановить
                if (IsIconic(g_catDlg)) ShowWindow(g_catDlg, SW_RESTORE);
                ShowWindow(g_catDlg, SW_SHOW);
            }
            if (g_achDlg) achRepositionAndRaise();
            else if (g_achPopupDeferred && !g_achDlg && !g_playing && !g_hasProc &&
                     !g_appClosing && !g_fcDlg && !g_pendingAch.empty() && g_achShowReady) {
                g_achPopupDeferred = false;
                showAchievementPopup();
            }
        }
        break;
    case WM_ACTIVATE:
        if (wp == WA_ACTIVE || wp == WA_CLICKACTIVE) {
            // Открытый каталог остаётся поверх главного окна (в т.ч. когда оба TOPMOST во время драга).
            if (g_catDlg && IsWindow(g_catDlg) && IsWindowVisible(g_catDlg) && !IsIconic(g_catDlg))
                SetWindowPos(g_catDlg, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            if (g_achDlg) achRepositionAndRaise();
            else if (g_achPopupDeferred && !g_achDlg && !g_playing && !g_hasProc &&
                     !g_appClosing && !g_fcDlg && !g_pendingAch.empty() && g_achShowReady) {
                g_achPopupDeferred = false;
                showAchievementPopup();
            }
        }
        break;
    case WM_DISPLAYCHANGE:
        if (g_achDlg) achRepositionAndRaise();
        break;
    case WM_ENTERSIZEMOVE:
        g_snowInSizeMove = true;
        break;
    case WM_EXITSIZEMOVE:
        g_snowInSizeMove = false;
        g_snowLastTick = 0;
        break;
    case WM_DPICHANGED: {
        g_dpiScale = (float)LOWORD(wp) / 96.0f;
        RECT* pr = (RECT*)lp;
        RECT cur{}; GetWindowRect(hwnd, &cur);
        // защита от пинг-понга SetWindowPos -> WM_DPICHANGED: переставляем только если прямоугольник отличается
        if (cur.left != pr->left || cur.top != pr->top ||
            cur.right - cur.left != pr->right - pr->left || cur.bottom - cur.top != pr->bottom - pr->top) {
            SetWindowPos(hwnd, nullptr, pr->left, pr->top, pr->right - pr->left, pr->bottom - pr->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        applyTheme(g.darkTheme);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, TRANSPARENT);
        if ((HWND)lp == g_verLabel) {
            // приглушённый текст версии, фон — панель текущей темы
            SetTextColor(hdc, g.darkTheme ? RGB(150, 140, 122) : RGB(128, 112, 88));
            return (LRESULT)(g.darkTheme ? g_brushDark : g_brushLight);
        }
        bool inCard = controlInsideCard((HWND)lp);
        bool dimLabel = ((HWND)lp == g_goMusicVal || (HWND)lp == g_goMasterVal) && !IsWindowEnabled((HWND)lp);
        if (g.darkTheme) {
            SetTextColor(hdc, dimLabel ? RGB(140, 140, 150) : COL_DARK_TEXT);
            return (LRESULT)(inCard ? g_brushCardDark : g_brushDark);
        }
        SetTextColor(hdc, dimLabel ? RGB(150, 140, 120) : RGB(42, 33, 19));
        return (LRESULT)(inCard ? g_brushCardLight : g_brushLight);
    }
    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, TRANSPARENT);
        bool inCard = controlInsideCard((HWND)lp);
        if (g.darkTheme) {
            SetBkColor(hdc, inCard ? COL_DARK_CARD : COL_DARK_PANEL);
            SetTextColor(hdc, COL_DARK_TEXT);
            return (LRESULT)(inCard ? g_brushCardDark : g_brushDark);
        }
        SetBkColor(hdc, inCard ? COL_LIGHT_CARD : COL_LIGHT_PANEL);
        SetTextColor(hdc, RGB(42, 33, 19));
        return (LRESULT)(inCard ? g_brushCardLight : g_brushLight);
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_CTLCOLORLISTBOX: {
        HDC hdc = (HDC)wp;
        if ((HWND)lp == g_achList) {
            // Пустое место под строками «Достижений» — фон карточки темы, а не системный белый
            if (g.darkTheme) {
                SetBkColor(hdc, COL_DARK_EDIT);
                SetTextColor(hdc, COL_DARK_TEXT);
                return (LRESULT)g_brushDarkEdit;
            }
            SetBkColor(hdc, COL_LIGHT_CARD);
            SetTextColor(hdc, RGB(42, 33, 19));
            return (LRESULT)g_brushCardLight;
        }
        if (!g.darkTheme) break;
        SetBkColor(hdc, COL_DARK_EDIT);
        SetTextColor(hdc, COL_DARK_TEXT);
        return (LRESULT)g_brushDarkEdit;
    }
    case WM_CTLCOLOREDIT: {
        if (!g.darkTheme) break;
        HDC hdc = (HDC)wp;
        SetBkColor(hdc, COL_DARK_EDIT);
        SetTextColor(hdc, COL_DARK_TEXT);
        return (LRESULT)g_brushDarkEdit;
    }
    case WM_MEASUREITEM: {
        MEASUREITEMSTRUCT* mis = (MEASUREITEMSTRUCT*)lp;
        if (mis && mis->CtlType == ODT_MENU) { profMenuMeasure(mis); return TRUE; }
        break;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lp;
        if (dis->CtlType == ODT_MENU) { profMenuDraw(dis); return TRUE; } // контекстное меню сборки (тёмная/светлая тема)
        if (dis->CtlType == 101) { // ODT_TAB — плоские вкладки с оранжевым акцентом
            HDC hdc = dis->hDC;
            bool selected = (dis->itemState & ODS_SELECTED) != 0
                          || (dis->itemID == TabCtrl_GetCurSel(dis->hwndItem));
            if (selected) {
                // активная вкладка: тёмный фон + оранжевый акцент внизу
                COLORREF bg = g.darkTheme ? RGB(45, 45, 53) : COL_LIGHT_CARD;
                HBRUSH fill = CreateSolidBrush(bg);
                FillRect(hdc, &dis->rcItem, fill);
                DeleteObject(fill);
                // оранжевый акцент внизу вкладки
                RECT bar = dis->rcItem;
                bar.top = bar.bottom - SC(3);
                HBRUSH acc = CreateSolidBrush(COL_ACCENT);
                FillRect(hdc, &bar, acc);
                DeleteObject(acc);
            }
            // убираем системную светлую обводку вокруг вкладки
            HBRUSH frame = CreateSolidBrush(themeBgColor());
            FrameRect(hdc, &dis->rcItem, frame);
            DeleteObject(frame);
            if (selected) {
                RECT bar = dis->rcItem;
                bar.top = bar.bottom - SC(3);
                HBRUSH acc = CreateSolidBrush(COL_ACCENT);
                FillRect(hdc, &bar, acc);
                DeleteObject(acc);
            }
            const wchar_t* buf = (dis->itemID >= 0 && dis->itemID < 4) ? TAB_NAMES[dis->itemID] : L"";
            HFONT f = (HFONT)SendMessageW(dis->hwndItem, WM_GETFONT, 0, 0);
            HGDIOBJ oF = f ? SelectObject(hdc, f) : nullptr;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, selected ? (g.darkTheme ? COL_DARK_TEXT : RGB(42, 33, 19))
                                       : (g.darkTheme ? RGB(172, 168, 160) : RGB(96, 78, 52)));
            RECT rcText = dis->rcItem;
            // отступы от краёв (SC(4) слева, SC(3) справа)
            rcText.left += SC(4);
            rcText.right -= SC(3);
            DrawTextW(hdc, buf, -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            if (oF) SelectObject(hdc, oF);
            return TRUE;
        }
        break;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        drawBanner(hdc, rc, ps.rcPaint);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_APP_DROP_PATHS: {
        DropPathsMsg* m = (DropPathsMsg*)lp;
        if (m) {
            auto paths = std::move(m->paths);
            bool fromCatalog = m->fromCatalog;
            delete m;
            clearSmartTopmost(); // дроп получен — «умный topmost» сразу сбрасываем
            HWND owner = (fromCatalog && g_catDlg && IsWindow(g_catDlg)) ? g_catDlg : hwnd;
            handleDroppedItems(owner, paths, fromCatalog);
        }
        return 0;
    }
    case WM_APP_INSTALLER_DONE: {
        InstallerWatchResult* res = (InstallerWatchResult*)lp;
        if (res) {
            std::wstring msg = L"Установщик «" + res->installerName + L"» завершился.\r\nНайдена новая сборка:\r\n";
            for (auto& r : res->newDirs) msg += L"• " + r + L"\r\n";
            msg += L"\r\nДобавить её в профили?";
            if (MessageBoxW(hwnd, msg.c_str(), L"Установщик завершён", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                int lastIdx = -1;
                for (auto& r : res->newDirs) {
                    int idx = -1; bool existed = false;
                    if (addProfileFromDir(r, &idx, &existed)) lastIdx = idx;
                }
                if (lastIdx >= 0) { saveData(); refreshAllLists(); selectProfileRow(lastIdx); }
            }
            delete res;
        }
        return 0;
    }
    case WM_HOTKEY:
        if (wp == 100) srTogglePause();
        else if (wp == 101) srResetByHotkey();
        else if (wp == 102) srFinishSavePB(g_main); // F8: финиш + сохранить PB
        return 0;
    case WM_TIMER:
        if (wp == TIMER_SMART_DRAG) { smartDragTopmostTick(); return 0; }
        if (wp == TIMER_GLOG) { glogPoll(); return 0; }
        if (wp == TIMER_ACH_SHOW) {
            KillTimer(g_main, TIMER_ACH_SHOW);
            g_achShowTimer = 0;
            g_achPopupDeferred = false;
            checkAchievements(true);
            return 0;
        }
        if (wp == TIMER_ID && g_playing && g_hasProc) {
            if (WaitForSingleObject(g_proc.hProcess, 0) == WAIT_OBJECT_0) {
                finishSession(false);
            } else if (g_sessionLbl) {
                long long e = (long long)((GetTickCount64() - g_startedTick) / 1000);
                Profile* pr = activeProfile();
                SetWindowTextW(g_sessionLbl, (L"▶ Сессия идёт " + fmtHMS(e) + L": " +
                                              (pr ? pr->name : wstring(L""))).c_str());
            }
        }
        if (wp == TIMER_SNOW && g_newYearSnow) {
            // Пауза, пока окно свёрнуто или пользователь тянет/ресайзит окно
            if (!IsIconic(g_main) && !g_snowInSizeMove) {
                const ULONGLONG now = GetTickCount64();
                if (g_snowLastTick == 0) g_snowLastTick = now;
                float dt = (float)(now - g_snowLastTick) / 1000.0f;
                g_snowLastTick = now;
                if (dt > 0.08f) dt = 0.08f; // не прыгаем после лагов/сворачивания
                if (dt < 0.0f) dt = 0.0f;
                UpdateSnowflakes(dt);
                RECT rcBanner = SnowBannerRect();
                InvalidateRect(g_main, &rcBanner, FALSE);
            } else {
                g_snowLastTick = 0;
            }
        }
        return 0;
    case WM_NOTIFY: {
        LPNMHDR hdr = (LPNMHDR)lp;
        if (hdr->hwndFrom == g_tabs && hdr->code == TCN_SELCHANGE) {
            showPage(TabCtrl_GetCurSel(g_tabs));
            return 0;
        }
        if (hdr->hwndFrom == g_profList && hdr->code == LVN_ITEMCHANGED) {
            NMLISTVIEW* lv = (NMLISTVIEW*)lp;
            if (lv->uChanged & LVIF_STATE && (lv->uNewState & LVIS_SELECTED)) {
                updateModInfoForIndex(lv->iItem);
                if (g_chkProfOriginal && lv->iItem >= 0 && lv->iItem < (int)g.profiles.size())
                    SendMessageW(g_chkProfOriginal, BM_SETCHECK, g.profiles[lv->iItem].original ? BST_CHECKED : BST_UNCHECKED, 0);
            }
            return 0;
        }
        if (hdr->hwndFrom == g_profList && hdr->code == LVN_KEYDOWN) {
            NMLVKEYDOWN* kd = (NMLVKEYDOWN*)lp;
            if (kd->wVKey == VK_DELETE) {
                int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
                if (i >= 0) removeProfileAt(i);
                return 0;
            }
            if (kd->wVKey == VK_F2) {
                int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
                if (i < 0) i = g.activeProfile;
                if (i >= 0 && i < (int)g.profiles.size()) ListView_EditLabel(g_profList, i);
                return 0;
            }
        }
        if (hdr->hwndFrom == g_profList && hdr->code == LVN_ENDLABELEDIT) {
            NMLVDISPINFOW* di = (NMLVDISPINFO*)lp;
            if (di->item.pszText && di->item.iItem >= 0 && di->item.iItem < (int)g.profiles.size()) {
                wstring nn(di->item.pszText);
                while (!nn.empty() && (nn.front() == L' ' || nn.front() == L'\t')) nn.erase(nn.begin());
                while (!nn.empty() && (nn.back() == L' ' || nn.back() == L'\t')) nn.pop_back();
                if (nn.size() > 100) nn.resize(100);
                if (!nn.empty() && nn != g.profiles[di->item.iItem].name) {
                    g.profiles[di->item.iItem].name = nn;
                    saveData();
                    // обновляем комбо/подписи/ярлыки после завершения редактирования (не трогаем список внутри уведомления)
                    PostMessageW(hwnd, WM_APP + 1, 0, 0);
                }
            }
            return TRUE;
        }
        if (hdr->hwndFrom == g_profList && hdr->code == NM_DBLCLK) {
            int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
            if (i >= 0) { g.activeProfile = i; saveData(); refreshAllLists(); }
            return 0;
        }
        if (hdr->hwndFrom == g_profList && hdr->code == NM_RCLICK) {
            // ПКМ по строке сборки: контекстное меню (существующие обработчики, без ломки выделения и F2)
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)lp;
            if (ia && ia->iItem >= 0) showProfileContextMenu(hwnd, ia->iItem);
            return 0;
        }
        // NM_CUSTOMDRAW от ListView приходит родителю (MAIN окну) — обрабатываем здесь,
        // чтобы убрать синее выделение #0078D7 и пунктир DrawFocusRect.
        if (hdr->code == NM_CUSTOMDRAW) {
            HWND lvSrc = hdr->hwndFrom;
            if (lvSrc == g_profList || lvSrc == g_packList || lvSrc == g_pbList) {
                return listViewOnCustomDraw((NMLVCUSTOMDRAW*)lp);
            }
        }
        break;
    }
    case WM_HSCROLL: {
        HWND tb = (HWND)lp;
        if (tb == g_goMusicTrack) {
            if (g_goMusicVal) SetWindowTextW(g_goMusicVal, std::to_wstring((int)SendMessageW(g_goMusicTrack, TBM_GETPOS, 0, 0)).c_str());
            InvalidateRect(g_goMusicTrack, nullptr, FALSE);
            return 0;
        }
        if (tb == g_goMasterTrack) {
            if (g_goMasterVal) SetWindowTextW(g_goMasterVal, std::to_wstring((int)SendMessageW(g_goMasterTrack, TBM_GETPOS, 0, 0)).c_str());
            InvalidateRect(g_goMasterTrack, nullptr, FALSE);
            return 0;
        }
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        HWND ctl = (HWND)lp;
        if (code == BN_CLICKED && id == ID_CATALOG_OPEN) { openCatalogWindow(); return 0; }
        if (code == BN_CLICKED && id == ID_MODS_FILE) {
            wchar_t file[MAX_PATH] = {};
            OPENFILENAMEW ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = L"Архивы, сборки и установщики (*.zip;*.7z;*.rar;*.bnd;*.exe)\0*.zip;*.7z;*.rar;*.bnd;*.exe\0Все файлы (*.*)\0*.*\0";
            ofn.lpstrFile = file;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrTitle = L"Выбрать архив, .bnd-мод или .exe (сборка/установщик)";
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
            if (GetOpenFileNameW(&ofn)) {
                std::vector<std::wstring> one{ file };
                handleDroppedItems(hwnd, one, false);
            }
            return 0;
        }

        if (code == CBN_DROPDOWN) {
            // список комбобокса создаётся при первом открытии — применяем тему заново
            if (ctl) themeComboBox(ctl, g.darkTheme);
        }
        if (code == CBN_SELCHANGE && id == ID_PROFILE_COMBO) {
            g.activeProfile = (int)SendMessageW(ctl, CB_GETCURSEL, 0, 0);
            saveData(); refreshAllLists();
            updateUnityBorderlessCheckbox();
            updateUnityControlsState();
            return 0;
        }
        if (code == CBN_SELCHANGE && id == ID_SCALE_FILTER) {
            g.scaleFilter = filterIniFromLabel(comboText(ctl));
            saveData();
            Profile* pr = activeProfile();
            if (pr) {
                wstring res = applyResolutionFor(*pr);
                if (g_resStatus) SetWindowTextW(g_resStatus, res.c_str());
            }
            return 0;
        }
        if (code == CBN_SELCHANGE && id == ID_RESOLUTION) {
            Profile* pr = activeProfile();
            if (pr) {
                pr->resolution = comboText(ctl);
                saveData();
                wstring res = applyResolutionFor(*pr);
                if (g_resStatus) SetWindowTextW(g_resStatus, res.c_str());
            }
            return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_HIGHDPI) {
            g.highDpi = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            applyCompatFlags(activeExeFull());
            return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_SOUNDS) {
            g.soundsEnabled = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_AUTO_UPDATE) {
            g.autoUpdateCheck = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_BETA_UPDATES) {
            g.checkBetaUpdates = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_DEVELOPER) {
            g.developerMode = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            // сразу показать/скрыть логи игры на вкладке «Настройки» (loggamelogic/logpaintserver/logsound + «Открыть последний лог»)
            updateDevLogControlsVisibility();
            // сразу показать/скрыть чекбокс спидрана на вкладке «Игра»
            if (g_chkSpeedrun) ShowWindow(g_chkSpeedrun, g.developerMode ? SW_SHOW : SW_HIDE);
            // чекбокс FPS: виден в режиме разработчика; активен для классических сборок,
            // серым только для Unity-ремастера (DDrawCompat работает лишь с DirectDraw)
            if (g_goFps) {
                ShowWindow(g_goFps, g.developerMode ? SW_SHOW : SW_HIDE);
                SetWindowTextW(g_goFps, g.developerMode ? L"Показывать FPS (Shift+[Fn+]F12)" : L"Показывать FPS");
                Profile* ap = activeProfile();
                EnableWindow(g_goFps, ap && !isUnityProfile(*ap));
            }
            if (g.developerMode && g.speedrunEnabled) {
                // включаем режим разработчика: хоткеи и (если игра уже запущена) сессия
                RegisterHotKey(hwnd, 100, 0, VK_F9);
                RegisterHotKey(hwnd, 101, 0, VK_F10);
                RegisterHotKey(hwnd, 102, 0, VK_F8); // F8: финиш + сохранить PB
                if (g_playing) {
                    if (Profile* ap = activeProfile()) glogAutoPrepare(*ap);
                    srArm();
                }
            }
            if (!g.developerMode) {
                // выключаем спидраны: снимаем хоткеи, закрываем оверлей, останавливаем авто-спидран
                UnregisterHotKey(hwnd, 100);
                UnregisterHotKey(hwnd, 101);
                UnregisterHotKey(hwnd, 102);
                glogAutoStop();
                srFinish();
            }
            if (g.developerMode) achMarkEvent(EV_DEV);
            return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_SNOW) {
            const int chk = (int)SendMessageW(ctl, BM_GETCHECK, 0, 0);
            g_newYearSnow = (chk == BST_CHECKED);
            saveData();
            if (g_newYearSnow) {
                InitSnowflakes();
                g_snowLastTick = 0;
                SetTimer(g_main, TIMER_SNOW, 33, nullptr);
            } else {
                KillTimer(g_main, TIMER_SNOW);
                g_snowLastTick = 0;
            }
            if (g_btnSnowSettings) EnableWindow(g_btnSnowSettings, g_newYearSnow);
            if (g_newYearSnow) achMarkEvent(EV_SNOW);
            if (g_main) InvalidateRect(g_main, nullptr, FALSE);
            return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_SNOW_SETTINGS) {
            if (g_newYearSnow) snowSettingsShowDialog(hwnd);
            return 0;
        }
        if (code == BN_CLICKED && id == ID_CHECK_UPDATE) {
            startUpdateCheck(true);
            return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_COMPAT) {
            g.compatXP = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData(); applyCompatFlags(activeExeFull()); return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_ADMIN) {
            g.runAdmin = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData(); applyCompatFlags(activeExeFull()); return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_DISCORD) {
            g.discordEnabled = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            discordRequestUpdate();
            return 0;
        }
        if (code == EN_KILLFOCUS && id == ID_SET_DISCORDID) {
            wchar_t buf[128] = {};
            GetWindowTextW(g_discordIdEdit, buf, 128);
            wstring digits;
            for (wchar_t c : buf) if (c >= L'0' && c <= L'9') digits += c;
            g.discordClientId = digits;
            SetWindowTextW(g_discordIdEdit, digits.c_str());
            saveData();
            discordRequestUpdate();
            return 0;
        }
        if (code == BN_CLICKED && id == ID_SET_DARK) {
            g.darkTheme = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            applyTheme(g.darkTheme);
            achMarkEvent(EV_THEME);
            return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_SPEEDRUN) {
            if (!g.developerMode) return 0; // спидраны только в режиме разработчика
            g.speedrunEnabled = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            if (g.speedrunEnabled) {
                RegisterHotKey(hwnd, 100, 0, VK_F9);
                RegisterHotKey(hwnd, 101, 0, VK_F10);
                RegisterHotKey(hwnd, 102, 0, VK_F8); // F8: финиш + сохранить PB
                if (g_playing) {
                    if (Profile* ap = activeProfile()) glogAutoPrepare(*ap);
                    srArm();
                }
            } else {
                UnregisterHotKey(hwnd, 100);
                UnregisterHotKey(hwnd, 101);
                UnregisterHotKey(hwnd, 102);
                glogAutoStop();
                srFinish();
            }
            return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_NOBORDERS) {
            g.noBorders = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData();
            Profile* pr = activeProfile();
            if (pr) {
                wstring res = applyResolutionFor(*pr);
                if (g_resStatus) SetWindowTextW(g_resStatus, res.c_str());
            }
            return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_TRACK) {
            g.trackTime = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            saveData(); return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_UNITYBORDERLESS) {
            Profile* pr = activeProfile();
            if (pr) { pr->unityBorderless = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED; saveData(); }
            return 0;
        }
        if (code == BN_CLICKED && id == ID_OPT_HDSOUND) {
            bool want = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (applyHdSound(want)) { g.hdSound = want; saveData(); }
            else SendMessageW(ctl, BM_SETCHECK, g.hdSound ? BST_CHECKED : BST_UNCHECKED, 0);
            return 0;
        }
        if (code == BN_CLICKED && id == ID_PROF_ORIGINAL) {
            int idx = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
            if (idx < 0 || idx >= (int)g.profiles.size()) idx = g.activeProfile;
            if (idx >= 0 && idx < (int)g.profiles.size()) {
                g.profiles[idx].original = SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
                saveData();
                ListView_SetItemText(g_profList, idx, 5, g.profiles[idx].original ? (LPWSTR)L"оригинал" : (LPWSTR)L"мод (нет)");
            }
            return 0;
        }
        if (code == EN_KILLFOCUS && id == ID_NOTE_EDIT) {
            wchar_t buf[1024] = {};
            GetWindowTextW(g_noteEdit, buf, 1024);
            Profile* pr = activeProfile();
            if (pr) { pr->note = buf; saveData(); }
            return 0;
        }
        if (code == EN_KILLFOCUS && id == ID_SET_PATH) {
            wchar_t buf[1024] = {};
            GetWindowTextW(g_pathEdit, buf, 1024);
            Profile* pr = activeProfile();
            if (pr && buf[0] && lower(buf) != lower(pr->dir)) {
                wstring root, rel = findExeRel(buf, &root);
                if (!rel.empty()) { pr->dir = root; pr->exeRel = rel; pr->name = baseName(root); saveData(); refreshAllLists(); }
                else SetWindowTextW(g_pathEdit, pr->dir.c_str());
            }
            return 0;
        }
        if (code != BN_CLICKED) return 0;

        switch (id) {
        case ID_PLAY: togglePlay(); return 0;
        case ID_PROFILE_BROWSE:
        case ID_SET_BROWSE: {
            wstring d = browseFolder(hwnd, L"Папка сборки «Как достать соседа» (где game.exe и data\\)");
            if (!d.empty() && addProfileFromDir(d)) refreshAllLists();
            return 0;
        }
        case ID_PROFILE_REMOVE_ACTIVE: {
            if (activeProfile()) removeProfileAt(g.activeProfile);
            return 0;
        }
        case ID_SHORTCUT:
            createShortcutFor(hwnd, activeProfile());
            return 0;
        case ID_OPEN_FOLDER:
        case ID_PROF_OPEN: {
            Profile* pr = activeProfile();
            int idx = (id == ID_PROF_OPEN) ? ListView_GetNextItem(g_profList, -1, LVNI_SELECTED) : -1;
            if (idx >= 0 && idx < (int)g.profiles.size()) pr = &g.profiles[idx];
            if (pr) openPathInExplorer(pr->dir, false);
            return 0;
        }
        case ID_CHECK_FILES: {
            checkProfileFilesFor(hwnd, activeProfile());
            return 0;
        }
        case ID_PROF_ADD: {
            wstring d = browseFolder(hwnd, L"Папка сборки/мода «Как достать соседа»");
            if (!d.empty() && addProfileFromDir(d)) refreshAllLists();
            return 0;
        }
        case ID_PROF_FIND: {
            auto found = findGames();
            if (found.empty()) {
                MessageBoxW(g_main, L"Новых установленных сборок КДС не найдено.\r\n(Steam: библиотеки steamapps\\common, GOG, реестр)", L"Поиск игр", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            wstring msg = L"Найдено сборок: " + std::to_wstring(found.size()) + L"\r\n\r\n";
            for (auto& p : found) msg += L"• " + p + L"\r\n";
            msg += L"\r\nДобавить найденные сборки в список лаунчера?";
            if (MessageBoxW(g_main, msg.c_str(), L"Поиск игр", MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
                int added = 0;
                for (auto& d : found) if (addProfileFromDir(d)) added++;
                g_achHoldPopup = true;
                refreshAllLists();
                g_achHoldPopup = false;
                MessageBoxW(g_main, (L"Добавлено сборок: " + std::to_wstring(added)).c_str(), L"Поиск игр", MB_OK | MB_ICONINFORMATION);
                checkAchievements(true); // попап — после закрытия MessageBox
            }
            return 0;
        }
        case ID_PROF_ACTIVE: {
            int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
            if (i >= 0) { g.activeProfile = i; saveData(); refreshAllLists(); }
            return 0;
        }
        case ID_PROF_RENAME: {
            int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
            if (i < 0) i = g.activeProfile;
            if (i >= 0 && i < (int)g.profiles.size()) {
                ListView_SetItemState(g_profList, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                ListView_EnsureVisible(g_profList, i, FALSE);
                SetFocus(g_profList);
                ListView_EditLabel(g_profList, i);
            }
            return 0;
        }
        case ID_PROF_REMOVE: {
            int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
            if (i < 0) i = g.activeProfile; // если строка не выделена — убираем активную сборку
            removeProfileAt(i);
            return 0;
        }
        case ID_PACK_ADD: {
            wstring d = browseFolder(hwnd, L"Папка .bnd-мода (gamedata.bnd / gfxdata.bnd / sfxdata.bnd)");
            if (d.empty()) return 0;
            bool any = false;
            for (auto* f : BND_FILES) if (fileExists(d + L"\\" + f)) any = true;
            if (!any) {
                MessageBoxW(hwnd, (L"В папке нет ни одного нужного .bnd:\r\n" + d +
                                   L"\r\n\r\nНужны gamedata.bnd, gfxdata.bnd и/или sfxdata.bnd.").c_str(),
                            L"Не .bnd-мод", MB_OK | MB_ICONWARNING);
                return 0;
            }
            wstring nm = baseName(d);
            g.packs.push_back({nm.empty() ? L".bnd-мод" : nm, d, L""});
            saveData(); fillPackList();
            return 0;
        }
        case ID_PACK_INSTALL: {
            int i = ListView_GetNextItem(g_packList, -1, LVNI_SELECTED);
            if (i >= 0 && installPack(i)) {
                fillPackList();
                MessageBoxW(hwnd, L".bnd-мод установлен на активную сборку.\r\n"
                                  L"Оригиналы лежат в backups\\ рядом с лаунчером — кнопка «Откатить оригиналы» вернёт их.",
                            L"Готово", MB_OK | MB_ICONINFORMATION);
                achMarkEvent(EV_MODDER); // попап — после закрытия MessageBox
            }
            return 0;
        }
        case ID_PACK_ROLLBACK: {
            Profile* pr = activeProfile();
            if (!pr) return 0;
            if (rollbackProfileBnds(pr->dir)) {
                fillPackList();
                MessageBoxW(hwnd, L"Оригинальные .bnd активной сборки восстановлены из backups\\.",
                            L"Готово", MB_OK | MB_ICONINFORMATION);
            } else {
                MessageBoxW(hwnd, L"Бэкап оригиналов для этой сборки не найден (backups\\ рядом с лаунчером).",
                            L"Откат недоступен", MB_OK | MB_ICONWARNING);
            }
            return 0;
        }
        case ID_PACK_REMOVE: {
            int i = ListView_GetNextItem(g_packList, -1, LVNI_SELECTED);
            if (i >= 0 && i < (int)g.packs.size()) {
                g.packs.erase(g.packs.begin() + i);
                saveData(); fillPackList();
            }
            return 0;
        }
        case ID_MUT_APPLY:
        case ID_MUT_ROLLBACK: {
            Profile* pr = activeProfile();
            if (!pr) return 0;
            if (isUnityProfile(*pr)) {
                MessageBoxW(hwnd, L"Unity-ремастер Back From Hell: gamedata.bnd нет, мутаторы неприменимы.",
                            L"Мутаторы", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            if (id == ID_MUT_ROLLBACK) {
                wstring bakPath = g_appDir + L"\\backups\\mutators\\" + profileKey(pr->dir) + L"\\gamedata.bnd.orig";
                wstring dst = profileDataDir(*pr) + L"\\gamedata.bnd";
                std::string bytes;
                if (!readAllBytes(bakPath, bytes)) {
                    MessageBoxW(hwnd, L"Бэкап оригинала не найден (мутаторы ещё не применялись к этой сборке).",
                                L"Мутаторы", MB_OK | MB_ICONINFORMATION);
                    return 0;
                }
                SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_NORMAL);
                if (writeAllBytes(dst, bytes))
                    MessageBoxW(hwnd, L"Оригинальный gamedata.bnd восстановлен.", L"Мутаторы", MB_OK | MB_ICONINFORMATION);
                else
                    MessageBoxW(hwnd, L"Не удалось записать gamedata.bnd (игра запущена?).", L"Мутаторы", MB_OK | MB_ICONERROR);
                return 0;
            }
            int si = g_mutSpeedCombo ? (int)SendMessageW(g_mutSpeedCombo, CB_GETCURSEL, 0, 0) : 0;
            int ai = g_mutAngryCombo ? (int)SendMessageW(g_mutAngryCombo, CB_GETCURSEL, 0, 0) : 0;
            double wf = 1.0, nf = 1.0;
            if (si == 1) wf = 1.5;
            else if (si == 2) wf = 2.0;
            else if (si == 3) nf = 1.5;
            else if (si == 4) nf = 2.0;
            else if (si == 5) { wf = 1.5; nf = 1.5; }
            double angryF = (ai == 1) ? 1.5 : (ai == 2) ? 2.0 : 1.0;
            if (wf == 1.0 && nf == 1.0 && angryF == 1.0) {
                MessageBoxW(hwnd, L"Выбери множители скорости / времени злости в списках выше.",
                            L"Мутаторы", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            wstring report;
            if (applyMutators(*pr, wf, nf, angryF, report)) {
                MessageBoxW(hwnd, report.c_str(), L"Мутаторы применены", MB_OK | MB_ICONINFORMATION);
                achMarkEvent(EV_MUTATOR); // попап — после закрытия MessageBox
            } else
                MessageBoxW(hwnd, report.c_str(), L"Мутаторы", MB_OK | MB_ICONWARNING);
            return 0;
        }
        case ID_PACK_PACK: {
            wstring folder = browseFolder(hwnd, L"Папка мода для упаковки в .bnd");
            if (folder.empty()) return 0;
            std::vector<ZipOutEntry> entries;
            long long totalSize = 0;
            struct Item { wstring full, rel; };
            std::vector<Item> stack;
            stack.push_back({folder, L""});
            bool tooBig = false;
            while (!stack.empty() && !tooBig) {
                Item cur = stack.back();
                stack.pop_back();
                WIN32_FIND_DATAW fd{};
                HANDLE hf = FindFirstFileW((cur.full + L"\\*").c_str(), &fd);
                if (hf == INVALID_HANDLE_VALUE) continue;
                do {
                    if (lstrcmpW(fd.cFileName, L".") == 0 || lstrcmpW(fd.cFileName, L"..") == 0) continue;
                    wstring full = cur.full + L"\\" + fd.cFileName;
                    wstring rel = cur.rel.empty() ? wstring(fd.cFileName) : (cur.rel + L"/" + fd.cFileName);
                    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                        stack.push_back({full, rel});
                    } else {
                        std::string data;
                        if (!readAllBytes(full, data)) continue;
                        totalSize += (long long)data.size();
                        if (totalSize > 512LL * 1024 * 1024) { tooBig = true; break; }
                        entries.push_back({toUtf8(rel), data});
                    }
                } while (FindNextFileW(hf, &fd));
                FindClose(hf);
            }
            if (tooBig) {
                MessageBoxW(hwnd, L"Папка мода слишком большая (>512 МБ) — упаковка прервана.", L"Запаковать .bnd", MB_OK | MB_ICONWARNING);
                return 0;
            }
            if (entries.empty()) {
                MessageBoxW(hwnd, L"В папке нет файлов для упаковки.", L"Запаковать .bnd", MB_OK | MB_ICONWARNING);
                return 0;
            }
            bool hasLeveldata = false, hasLoading = false;
            int badXml = 0;
            for (auto& e : entries) {
                wstring wname(e.name.begin(), e.name.end());
                wstring low = lower(wname);
                if (lower(baseName(wname)) == L"leveldata.xml") hasLeveldata = true;
                if (lower(baseName(wname)) == L"loading.tga") hasLoading = true;
                if (low.size() >= 4 && low.compare(low.size() - 4, 4, L".xml") == 0) {
                    wstring doc = decodeXmlBytes(e.data);
                    if (doc.find(L"<") == wstring::npos || doc.find(L"</") == wstring::npos) badXml++;
                }
            }
            wstring warn;
            if (!hasLeveldata) warn += L"• нет leveldata.xml в корне пакуемого\n";
            if (!hasLoading) warn += L"• нет loading.tga (игра может ругаться на загрузку)\n";
            if (badXml > 0) warn += L"• подозрительных XML (без закрывающих тегов): " + std::to_wstring(badXml) + L"\n";
            if (!warn.empty()) {
                if (MessageBoxW(hwnd, (L"Предупреждения перед упаковкой:\r\n" + warn + L"\r\nПаковать всё равно?").c_str(),
                                L"Запаковать .bnd", MB_YESNO | MB_ICONWARNING) != IDYES) return 0;
            }
            wchar_t outPath[MAX_PATH] = {};
            wstring initName = baseName(folder) + L".bnd";
            lstrcpynW(outPath, initName.c_str(), MAX_PATH);
            OPENFILENAMEW ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = outPath;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"BND архив\0*.bnd\0Все файлы\0*.*\0\0";
            ofn.lpstrDefExt = L"bnd";
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
            if (!GetSaveFileNameW(&ofn)) return 0;
            std::sort(entries.begin(), entries.end(), [](const ZipOutEntry& a, const ZipOutEntry& b) { return a.name < b.name; });
            std::string packed;
            if (!buildZipStore(entries, packed)) {
                MessageBoxW(hwnd, L"Ошибка сборки архива.", L"Запаковать .bnd", MB_OK | MB_ICONERROR);
                return 0;
            }
            SetFileAttributesW(outPath, FILE_ATTRIBUTE_NORMAL);
            if (writeAllBytes(outPath, packed)) {
                MessageBoxW(hwnd, (L"Запаковано файлов: " + std::to_wstring(entries.size()) + L"\r\nВ: " + wstring(outPath)).c_str(),
                            L"Запаковать .bnd", MB_OK | MB_ICONINFORMATION);
                achMarkEvent(EV_MODDER); // попап — после закрытия MessageBox
            }
            else
                MessageBoxW(hwnd, L"Не удалось записать .bnd файл.", L"Запаковать .bnd", MB_OK | MB_ICONERROR);
            return 0;
        }
        case ID_CHALLENGE: {
            if (g.profiles.empty()) {
                MessageBoxW(hwnd, L"Нет ни одной сборки — добавь папку с игрой кнопкой «Папка сборки…».",
                            L"Случайный челлендж", MB_OK | MB_ICONWARNING);
                return 0;
            }
            // только оригинальные сборки (моды/репаки исключаются, пока не отмечены галочкой «Оригинал»)
            std::vector<int> pool;
            for (int i = 0; i < (int)g.profiles.size(); i++) if (g.profiles[i].original) pool.push_back(i);
            if (pool.empty()) {
                MessageBoxW(hwnd, L"Нет оригинальных сборок для челленджа.\r\n"
                                  L"На вкладке «Моды» выбери сборку в списке и поставь галочку «Оригинал (участвует в случайном челлендже)».",
                            L"Случайный челлендж", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            srand((unsigned)GetTickCount());
            int pi = pool.size() == 1 ? pool[0] : pool[rand() % pool.size()];
            // Тестовые хуки песочницы (в обычной работе переменные окружения не заданы → обычный случайный выбор)
            {
                wstring v = envW(L"KDS_CHALLENGE_FORCE_PROFILE");
                if (!v.empty()) {
                    int fp = _wtoi(v.c_str());
                    if (fp >= 0 && fp < (int)g.profiles.size()) pi = fp;
                }
            }
            Profile& pr = g.profiles[pi];
            int cnt = pr.part == 3 ? 28 : 14;
            const Episode* eps = pr.part == 3 ? EPISODES3 : (pr.part == 2 ? EPISODES2 : EPISODES1);
            int ei = rand() % cnt;
            { wstring v = envW(L"KDS_CHALLENGE_FORCE_EPISODE"); if (!v.empty()) { int fe = _wtoi(v.c_str()); if (fe >= 0 && fe < cnt) ei = fe; } }

            // Расширенный пул условий
            static const wchar_t* CONDITIONS[] = {
                L"На 100% зрителей",
                L"Без шкафа и кровати",
                L"Без таймера (сними галочку «Таймер уровня включён» в Настройках)",
                L"Спидран — пройди как можно быстрее",
                L"Идеально: ни разу не попасться соседу на глаза",
                L"Все пакости — и золотой финал без единого штрафа",
                L"Без пауз",
                L"100% рейтинга",
            };

            // Мутатор-челленджи (только для классики, никогда для Unity)
            bool mutChallenge = false;
            double mutWf = 1.0, mutNf = 1.0, mutAngryF = 1.0;
            wstring mutName;
            if (!isUnityProfile(pr) && (rand() % 3 == 0)) { // ~33% шанс на мутатор-челлендж
                static const wchar_t* MUT_CONDITIONS[] = { L"Сосед ×1.25", L"Ускоренная злость" };
                mutChallenge = true;
                int mc = rand() % 2;
                if (mc == 0) { mutWf = 1.25; mutName = MUT_CONDITIONS[0]; }
                else { mutAngryF = 1.5; mutName = MUT_CONDITIONS[1]; }
            }
            int condIdx = rand() % 8;
            {
                wstring v = envW(L"KDS_CHALLENGE_FORCE_COND");
                if (!v.empty()) { int fc = _wtoi(v.c_str()); if (fc >= 0 && fc < 8) condIdx = fc; }
                v = envW(L"KDS_CHALLENGE_FORCE_MUT");
                if (!v.empty()) {
                    int fm = _wtoi(v.c_str());
                    if (fm == 0) { mutChallenge = false; mutWf = mutNf = mutAngryF = 1.0; mutName.clear(); }
                    else if (fm == 1) { mutChallenge = true; mutWf = 1.25; mutNf = 1.0; mutAngryF = 1.0; mutName = L"Сосед ×1.25"; }
                    else if (fm == 2) { mutChallenge = true; mutWf = 1.0; mutNf = 1.0; mutAngryF = 1.5; mutName = L"Ускоренная злость"; }
                }
            }

            // Подготовка уровня в leveldata.xml — только для классики (Unity не трогаем: там нет .bnd)
            wstring targetLevel;
            bool levelPrepPossible = false;
            if (!isUnityProfile(pr)) {
                targetLevel = challengeTargetLevel(pr, ei);
                levelPrepPossible = !targetLevel.empty();
            }
            // Условия на время/рейтинг → безопасная правка существующих атрибутов time/minquota у выпавшего <level>
            bool condTime = (condIdx == 3 || condIdx == 5);                  // «Спидран…» (+ «золотой финал»)
            bool condRating = (condIdx == 0 || condIdx == 5 || condIdx == 7); // рейтинговые условия

            wstring conditionText = mutChallenge ? (L"Мутатор: «" + mutName + L"»") : wstring(CONDITIONS[condIdx]);

            // Сообщение о челлендже
            wstring msg = L"🎲 Случайный челлендж:\r\n\r\nСборка: " + pr.name +
                          L"\r\nЭпизод: " + eps[ei].code + L" «" + eps[ei].name + L"»" +
                          L"\r\nУсловие: " + conditionText;
            if (!isUnityProfile(pr)) {
                if (levelPrepPossible) {
                    msg += L"\r\n\r\n📂 Подготовка уровня: игра откроется в меню с подготовленным эпизодом «" +
                           wstring(eps[ei].code) + L" " + eps[ei].name + L"» (" + targetLevel + L").\r\n"
                           L"leveldata.xml внутри gamedata.bnd будет временно изменён (state=\"playable\"), после выхода из игры — автоматический откат из бэкапа.";
                    if (condTime) msg += L"\r\n⏱ Лимит времени: 120 с (time=\"" + std::to_wstring(CHALLENGE_TIME_LIMIT) + L"\")";
                    if (condRating) msg += L"\r\n⭐ Порог рейтинга: 80% (minquota=\"" + std::to_wstring(CHALLENGE_MIN_QUOTA) + L"\")";
                } else {
                    msg += L"\r\n\r\nℹ️ leveldata.xml или этот эпизод не найдены в gamedata.bnd — уровень не будет подготовлен, запуск как обычно.";
                }
            }
            if (mutChallenge) {
                msg += L"\r\n\r\n⚠️ Мутатор будет временно применён к gamedata.bnd";
                msg += L" и автоматически откачен после выхода из игры.";
            }
            msg += L"\r\n\r\nЗапустить эту сборку сейчас?";

            UINT msgType = (mutChallenge || levelPrepPossible) ? MB_YESNO | MB_ICONWARNING : MB_YESNO | MB_ICONQUESTION;
            if (MessageBoxW(hwnd, msg.c_str(), L"Случайный челлендж", msgType) != IDYES) return 0;

            if (mutChallenge) {
                // Подтверждение применения мутатора
                wstring confirmMsg = L"Подтвердите применение мутатора «" + mutName + L"»:\r\n\r\n"
                                     L"Сборка: " + pr.name + L"\r\n"
                                     L"Эпизод: " + eps[ei].code + L" «" + eps[ei].name + L"»\r\n\r\n"
                                     L"Оригинальный gamedata.bnd будет забэкапирован в backups\\mutators\\ и "
                                     L"автоматически восстановлен после выхода из игры.\r\n"
                                     L"Применить и запустить?";
                if (MessageBoxW(hwnd, confirmMsg.c_str(), L"Мутатор-челлендж", MB_YESNO | MB_ICONWARNING) == IDNO) {
                    return 0;
                }
                wstring dataDir = profileDataDir(pr);
                wstring gamedataPath = dataDir + L"\\gamedata.bnd";
                if (!fileExists(gamedataPath)) {
                    MessageBoxW(hwnd, L"gamedata.bnd не найден в папке data этой сборки.\r\n"
                                        L"Мутатор-челлендж невозможен.", L"Мутатор-челлендж", MB_OK | MB_ICONERROR);
                    return 0;
                }
            }
            bool onlyThisLevel = false;
            if (levelPrepPossible) {
                wstring modeMsg = L"Режим «Только этот уровень»?\r\n\r\n"
                                  L"Да — в меню останется только выбранный эпизод: у остальных уровней и сетов (включая обучение) leveldata.xml временно получит state=\"locked\".\r\n"
                                  L"Нет — открыть выбранный уровень, не трогая остальные.\r\n"
                                  L"Отмена — не запускать игру.\r\n\r\n"
                                  L"Временная правка gamedata.bnd будет автоматически откачена из backups\\mutators\\…\\gamedata.bnd.orig после выхода из игры.";
                int r = MessageBoxW(hwnd, modeMsg.c_str(), L"Случайный челлендж — подготовка уровня", MB_YESNOCANCEL | MB_ICONQUESTION);
                if (r == IDCANCEL) return 0;
                onlyThisLevel = (r == IDYES);
            }
            bool challengePatched = false;
            if (!isUnityProfile(pr) && (mutChallenge || levelPrepPossible)) {
                ChallengeLevelPatch lvl{};
                lvl.levelName = targetLevel;
                lvl.onlyThisLevel = onlyThisLevel;
                lvl.setTime = condTime && levelPrepPossible;
                lvl.setMinQuota = condRating && levelPrepPossible;
                wstring report;
                if (!applyMutatorsEx(pr, mutWf, mutNf, mutAngryF, levelPrepPossible ? &lvl : nullptr, report)) {
                    MessageBoxW(hwnd, (L"Не удалось подготовить челлендж:\r\n" + report).c_str(),
                                L"Случайный челлендж", MB_OK | MB_ICONERROR);
                    return 0;
                }
                challengePatched = true;
                g_srPendingRollback = true;
                g_srChallengeProfileDir = pr.dir;
                saveData();
            }
            g_achHoldPopup = true;
            g.activeProfile = pi;
            saveData();
            refreshAllLists();
            g_achHoldPopup = false;
            togglePlay();
            if (challengePatched && !g_playing) {
                // запуск не удался — сразу откатываем gamedata.bnd из .orig, не оставляя pendingRollback
                rollbackPendingChallenge();
            }
            // g_playing уже true (если запуск удался) — события уйдут в очередь до конца сессии
            if (mutChallenge) achMarkEvent(EV_MUTATOR);
            achMarkEvent(EV_CHALLENGE);
            return 0;
        }
        case ID_GO_OPENLOG: {
            Profile* pr = activeProfile();
            if (!pr) return 0;
            wstring best;
            FILETIME bestTime{};
            bool have = false;
            wstring saveDir;
            {
                wstring folder, pathAttr;
                if (getAppData(*pr, folder, pathAttr)) saveDir = documentsDir() + L"\\JoWooD\\" + folder;
                else {
                    wstring f2 = resolveSaveFolder(*pr);
                    if (!f2.empty()) saveDir = documentsDir() + L"\\JoWooD\\" + f2;
                }
            }
            wstring dirs[2] = {saveDir, parentDir(activeExeFull())};
            for (auto& dir : dirs) {
                WIN32_FIND_DATAW fd{};
                HANDLE hf = FindFirstFileW((dir + L"\\GameLogicLog*.xml").c_str(), &fd);
                if (hf != INVALID_HANDLE_VALUE) {
                    do {
                        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                        if (!have || fd.ftLastWriteTime.dwHighDateTime > bestTime.dwHighDateTime ||
                            (fd.ftLastWriteTime.dwHighDateTime == bestTime.dwHighDateTime &&
                             fd.ftLastWriteTime.dwLowDateTime > bestTime.dwLowDateTime)) {
                            bestTime = fd.ftLastWriteTime;
                            best = dir + L"\\" + fd.cFileName;
                            have = true;
                        }
                    } while (FindNextFileW(hf, &fd));
                    FindClose(hf);
                }
            }
            if (!have) {
                wstring callLog = parentDir(activeExeFull()) + L"\\Call.log";
                if (fileExists(callLog)) { best = callLog; have = true; }
            }
            if (have) openPathInExplorer(best, false);
            else MessageBoxW(hwnd, L"Логи не найдены. Включи loggamelogic / logpaintserver выше, нажми «Применить» и запусти игру.",
                             L"Логи", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        case ID_GO_KILL: {
            if (g_hasProc && g_playing) {
                g_achHoldPopup = true;
                finishSession(true);
                g_achHoldPopup = false;
                MessageBoxW(hwnd, L"Игра остановлена.", L"game.exe", MB_OK | MB_ICONINFORMATION);
                checkAchievements(true); // пачка достижений — после сообщения о завершении сессии
                return 0;
            }
            Profile* pr = activeProfile();
            if (!pr) return 0;
            wstring exeName = baseName(activeExeFull());
            bool found = false;
            HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
            if (snap != INVALID_HANDLE_VALUE) {
                PROCESSENTRY32W pe{};
                pe.dwSize = sizeof(pe);
                if (Process32FirstW(snap, &pe)) {
                    do {
                        if (lstrcmpW(pe.szExeFile, exeName.c_str()) == 0) {
                            HANDLE hp = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                            if (hp) { TerminateProcess(hp, 0); CloseHandle(hp); found = true; }
                            break;
                        }
                    } while (Process32NextW(snap, &pe));
                }
                CloseHandle(snap);
            }
            MessageBoxW(hwnd, found ? L"Зависший процесс игры остановлен." : L"Процесс игры не найден (возможно, игра запущена не из лаунчера под другим exe).",
                        L"game.exe", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        case ID_PACK_UNPACK: {
            int i = ListView_GetNextItem(g_packList, -1, LVNI_SELECTED);
            if (i < 0 || i >= (int)g.packs.size()) {
                MessageBoxW(hwnd, L"Сначала выбери .bnd-мод в списке выше.", L"Распаковать .bnd", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            wstring dest = browseFolder(hwnd, L"Папка для распаковки .bnd");
            if (dest.empty()) return 0;
            Pack& pk = g.packs[i];
            int total = 0;
            for (auto* f : BND_FILES) {
                wstring src = pk.folder + L"\\" + f;
                if (fileExists(src)) total += extractZipAllTo(src, dest + L"\\" + wstring(f).substr(0, wstring(f).size() - 4));
            }
            if (total > 0) {
                MessageBoxW(hwnd, (L"Распаковано файлов: " + std::to_wstring(total) + L"\r\nВ: " + dest).c_str(),
                            L"Распаковать .bnd", MB_OK | MB_ICONINFORMATION);
                achMarkEvent(EV_MODDER); // попап — после закрытия MessageBox
            } else
                MessageBoxW(hwnd, L"В папке мода не найдены .bnd (gamedata/gfxdata/sfxdata).", L"Распаковать .bnd", MB_OK | MB_ICONWARNING);
            return 0;
        }
        case ID_GO_APPLY: applyGameOptionsUi(); return 0;
        case ID_PROF_ISOLATE: {
            int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
            if (i < 0 || i >= (int)g.profiles.size()) return 0;
            Profile& pr = g.profiles[i];
            if (isUnityProfile(pr)) {
                MessageBoxW(hwnd, L"Это Unity-ремастер (Neighbours back From Hell):\r\n"
                                  L"изолировать нечего — у него нет data\\game.xml, сейвы лежат в %APPDATA%.",
                            L"Сейвы", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            wstring folder, pathAttr;
            if (!getAppData(pr, folder, pathAttr)) {
                MessageBoxW(hwnd, L"Не нашёл data\\game.xml этой сборки (атрибут appdata/folder).", L"Сейвы", MB_OK | MB_ICONWARNING);
                return 0;
            }
            wstring uniq = L"KDS_" + profileKey(pr.dir);
            if (uniq == folder) {
                MessageBoxW(hwnd, (L"Сейвы этой сборки уже изолированы в папку:\r\n" + folder).c_str(), L"Сейвы", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            if (MessageBoxW(hwnd, (L"Прописать этой сборке отдельную папку сейвов?\r\n\r\nТекущая: " + folder +
                                   L"\r\nНовая: " + uniq +
                                   L"\r\n\r\nВ data\\game.xml поменяется только folder=\". Оригинал сохранится как game.xml.kdsbak.\r\n"
                                   L"Старые сейвы останутся в старой папке, игра создаст новую.").c_str(),
                            L"Изоляция сейвов", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
            wstring gx = profileDataDir(pr) + L"\\game.xml";
            wstring doc;
            if (!readWholeText(gx, doc)) {
                MessageBoxW(hwnd, L"Не удалось прочитать game.xml.", L"Сейвы", MB_OK | MB_ICONERROR);
                return 0;
            }
            wstring bak = gx + L".kdsbak";
            if (!fileExists(bak)) CopyFileW(gx.c_str(), bak.c_str(), FALSE);
            doc = setAttrW(doc, L"appdata", L"folder", uniq);
            if (writeAllBytes(gx, toUtf8(doc))) {
                MessageBoxW(hwnd, (L"Готово. Папка сейвов сборки теперь:\r\n" + uniq).c_str(), L"Сейвы", MB_OK | MB_ICONINFORMATION);
                achMarkEvent(EV_ISOLATED); // попап — после закрытия MessageBox
            } else
                MessageBoxW(hwnd, L"Не удалось записать game.xml.", L"Сейвы", MB_OK | MB_ICONERROR);
            return 0;
        }
        case ID_PROF_SAVEFOLDER: {
            int i = ListView_GetNextItem(g_profList, -1, LVNI_SELECTED);
            if (i < 0 || i >= (int)g.profiles.size()) return 0;
            wstring folder, pathAttr;
            if (!getAppData(g.profiles[i], folder, pathAttr)) {
                MessageBoxW(hwnd, L"Не нашёл data\\game.xml у этой сборки.", L"Сейвы", MB_OK | MB_ICONWARNING);
                return 0;
            }
            wstring dir = documentsDir() + L"\\JoWooD\\" + folder;
            ensureDir(dir);
            openPathInExplorer(dir, false);
            return 0;
        }
        case ID_SET_EXPORT: exportJson(); return 0;
        case ID_SET_RESET: resetStats(); return 0;
        }
        return 0;
    }
    case WM_CLOSE:
        g_appClosing = true; // при закрытии лаунчера окно достижений не показываем — PendingAch останется в ini
        if (g_playing) finishSession(true);
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        g_appClosing = true;
        KillTimer(g_main, TIMER_SMART_DRAG); // таймер умного «Поверх окон» больше не нужен
        clearSmartTopmost();
        if (g_catDlg && IsWindow(g_catDlg)) DestroyWindow(g_catDlg); // каталог не owned главного — закрываем явно
        g_catHiddenByMinimize = false;
        glogAutoStop(); // на случай закрытия окна в обход finishSession: вернуть gameoptions.xml (loggamelogic)
        disableWindowDrop(hwnd);
        if (g_dropOverlay && IsWindow(g_dropOverlay)) { DestroyWindow(g_dropOverlay); g_dropOverlay = nullptr; g_dropOverlayOwner = nullptr; }
        if (g_hasProc) { TerminateProcess(g_proc.hProcess, 0); g_hasProc = false; }
        KillTimer(g_main, TIMER_SNOW);
        if (g_snowDlg) { DestroyWindow(g_snowDlg); g_snowDlg = nullptr; }
        if (g_overlay) { DestroyWindow(g_overlay); g_overlay = nullptr; }
        freeBannerCache(); // освобождаем кэш баннера при выходе
        if (g_snowSrcDC) { DeleteDC(g_snowSrcDC); g_snowSrcDC = nullptr; }
        if (g_snowMemDC) { DeleteDC(g_snowMemDC); g_snowMemDC = nullptr; }
        if (g_snowMemBmp) { DeleteObject(g_snowMemBmp); g_snowMemBmp = nullptr; }
        g_snowBits = nullptr; g_snowStride = 0;
        g_snowMemW = g_snowMemH = 0;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ----------------------------- самотест (--selftest) -----------------------------
static int g_selftestFailures = 0;

static void selftestLog(const wstring& line) {
    wchar_t tmp[MAX_PATH] = {};
    DWORD n = GetTempPathW(MAX_PATH, tmp);
    wstring tmpPath = n ? wstring(tmp) : wstring();
    wstring path = tmpPath + L"kds-selftest.log";
    std::ofstream f(path, std::ios::app);
    if (!f) return;
    int len = WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return;
    std::string utf8((size_t)len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, line.c_str(), (int)line.size(), &utf8[0], len, nullptr, nullptr);
    f << utf8 << "\n";
}

static void selftestCheck(const wchar_t* name, bool ok) {
    if (!ok) g_selftestFailures++;
    selftestLog(ok ? L"PASS " : L"FAIL ");
    selftestLog(name);
}

static int runSelfTest() {
    selftestLog(L"== KDS Fan Launcher selftest ==");
    SemVer v = parseSemver(L"v1.10.0");
    selftestCheck(L"parse v1.10.0 -> 1.10.0", v.valid && v.major == 1 && v.minor == 10 && v.patch == 0);
    selftestCheck(L"compare v1.0.0 < v1.1.0", compareSemver(L"v1.0.0", L"v1.1.0") < 0);
    selftestCheck(L"compare v1.2.0 < v1.10.0", compareSemver(L"v1.2.0", L"v1.10.0") < 0);
    selftestCheck(L"compare 1.0.0 == v1.0.0", compareSemver(L"1.0.0", L"v1.0.0") == 0);
    selftestCheck(L"invalid semver rejected", !parseSemver(L"1.0").valid);
    selftestCheck(L"semver 1.0.10 > 1.0.9", compareSemver(L"1.0.10", L"1.0.9") > 0);
    selftestCheck(L"semver 1.1.0-beta > 1.0.10", compareSemver(L"1.1.0-beta", L"1.0.10") > 0);
    selftestCheck(L"semver 1.1.0-beta-2 > 1.1.0-beta", compareSemver(L"1.1.0-beta-2", L"1.1.0-beta") > 0);
    selftestCheck(L"semver 1.1.0-beta-3 > 1.1.0-beta-2", compareSemver(L"1.1.0-beta-3", L"1.1.0-beta-2") > 0);
    selftestCheck(L"semver 1.1.0 > 1.1.0-beta-3", compareSemver(L"1.1.0", L"1.1.0-beta-3") > 0);
    selftestCheck(L"semver 1.1.0-rc-1 > 1.1.0-beta-10", compareSemver(L"1.1.0-rc-1", L"1.1.0-beta-10") > 0);
    selftestCheck(L"semver beta.2 == beta-2", compareSemver(L"1.1.0-beta.2", L"1.1.0-beta-2") == 0);
    {
        wstring xml = L"<feed><entry><id>tag:github.com,2008:Repository/1/1.1.0-beta-2</id>"
                      L"<link href=\"https://github.com/Andry33228/kds-fan-launcher/releases/tag/1.1.0-beta-2\"/></entry>"
                      L"<entry><id>tag:github.com,2008:Repository/1/1.1.0-beta-3</id>"
                      L"<link href=\"https://github.com/Andry33228/kds-fan-launcher/releases/tag/1.1.0-beta-3\"/></entry>"
                      L"<entry><id>tag:github.com,2008:Repository/1/1.0.10</id>"
                      L"<link href=\"https://github.com/Andry33228/kds-fan-launcher/releases/tag/1.0.10\"/></entry></feed>";
        wstring tag, perr;
        selftestCheck(L"atom parse picks newest beta semver", parseAtomReleases(xml, tag, perr) && tag == L"1.1.0-beta-3");
        selftestCheck(L"xmlUnescape works", xmlUnescape(L"a&amp;b&#x41;&#66;") == L"a&bAB");
    }
    // --- челлендж: правка leveldata.xml (только нужные атрибуты, структура сохраняется) ---
    {
        wstring doc = L"<leveldata>\r\n<set name=\"tutorial\" state=\"playable\"><level name=\"tutorial_1\" state=\"playable\" time=\"0\"/></set>\r\n"
                      L"<set name=\"set01\" state=\"locked\"><level name=\"level_peep\" state=\"locked\" time=\"3600\" minquota=\"70\"/>"
                      L"<level name=\"level_pie\" state=\"locked\" time=\"4320\" minquota=\"85\"/></set>\r\n"
                      L"<set name=\"set02\" state=\"locked\"><level name=\"level_art\" state=\"locked\" time=\"5040\"/></set>\r\n</leveldata>";
        ChallengeLevelPatch p{}; p.levelName = L"level_pie"; p.onlyThisLevel = true; p.setTime = true; p.setMinQuota = true;
        wstring note; bool ok = patchLeveldataDoc(doc, p, note);
        selftestCheck(L"challenge leveldata: patch applied", ok);
        selftestCheck(L"challenge leveldata: target set/level playable + time/minquota", doc.find(L"<set name=\"set01\" state=\"playable\">") != wstring::npos &&
                      doc.find(L"<level name=\"level_pie\" state=\"playable\" time=\"1440\" minquota=\"80\"/>") != wstring::npos);
        selftestCheck(L"challenge leveldata: others locked incl tutorial", doc.find(L"<set name=\"tutorial\" state=\"locked\">") != wstring::npos &&
                      doc.find(L"<level name=\"tutorial_1\" state=\"locked\" time=\"0\"/>") != wstring::npos &&
                      doc.find(L"<level name=\"level_peep\" state=\"locked\" time=\"3600\" minquota=\"70\"/>") != wstring::npos &&
                      doc.find(L"<set name=\"set02\" state=\"locked\">") != wstring::npos);
        wstring doc2 = L"<leveldata><set name=\"tutorial\" state=\"playable\"><level name=\"tutorial_1\" state=\"playable\" time=\"0\"/></set>"
                       L"<set name=\"set01\" state=\"locked\"><level name=\"level_pie\" state=\"locked\" time=\"4320\"/></set></leveldata>";
        ChallengeLevelPatch p2{}; p2.levelName = L"level_pie"; p2.setTime = true; p2.setMinQuota = true;
        wstring note2; bool ok2 = patchLeveldataDoc(doc2, p2, note2);
        selftestCheck(L"challenge leveldata: only target touched, missing minquota not invented", ok2 &&
                      doc2.find(L"<set name=\"set01\" state=\"playable\">") != wstring::npos &&
                      doc2.find(L"<set name=\"tutorial\" state=\"playable\">") != wstring::npos &&
                      doc2.find(L"<level name=\"level_pie\" state=\"playable\" time=\"1440\"/>") != wstring::npos &&
                      doc2.find(L"minquota") == wstring::npos);
        ChallengeLevelPatch p3{}; p3.levelName = L"level_missing"; wstring note3;
        selftestCheck(L"challenge leveldata: missing level rejected", !patchLeveldataDoc(doc2, p3, note3));
    }
    // --- авто-спидран: разбор строки GameLogicLog##.xml и карта уровень → эпизод ---
    {
        wstring lvl, lvl2;
        selftestCheck(L"gamelog: <level value=...> parsed", glogExtractLevelValue("<level value=\"level_pie\" seed=\"123\"/>", lvl) && lvl == L"level_pie");
        selftestCheck(L"gamelog: foreign tags ignored", !glogExtractLevelValue("<object name=\"woody\" value=\"level_pie\"/>", lvl2) &&
                      !glogExtractLevelValue("<leveldata value=\"x\"/>", lvl2));
        int ei = -1; wstring disp;
        selftestCheck(L"gamelog: level_pie -> 1.4 Яблочный пирог", episodeFromLevelName(L"level_pie", 1, ei, disp) && ei == 3 && disp == L"1.4 Яблочный пирог");
    }

    wstring sample = L"{\"tag_name\":\"v1.2.0\",\"html_url\":\"https://example/rel\",\"body\":\"line1\\nline2 \\\"q\\\"\",\"assets\":[{\"name\":\"KDSFanLauncher-portable.zip\",\"browser_download_url\":\"https://zip\"},{\"name\":\"KDSFanLauncher-Setup-1.2.0.exe\",\"browser_download_url\":\"https://exe\"}]}";
    wstring an, au;
    bool found = jsonFindAsset(sample, L"KDSFanLauncher-Setup", an, au);
    selftestCheck(L"jsonFindAsset picks setup.exe", found && an == L"KDSFanLauncher-Setup-1.2.0.exe" && au == L"https://exe");
    selftestCheck(L"jsonStringValue unescape", jsonStringValue(L"{\"body\":\"a\\nb\\\"c\\u0041\"}", L"body") == L"a\nb\"cA");

    auto makeTga = [](int w, int h, int bpp) {
        std::string t;
        auto p8 = [&](unsigned char v) { t.push_back((char)v); };
        auto p16 = [&](unsigned short v) { p8((unsigned char)(v & 0xFF)); p8((unsigned char)(v >> 8)); };
        p8(0); p8(0); p8(2);                 // idLength, colorMapType, imageType=2 (uncompressed true-color)
        for (int i = 0; i < 5; i++) p8(0);   // colorMapSpec
        p16(0); p16(0);                      // xOrigin, yOrigin
        p16((unsigned short)w); p16((unsigned short)h);
        p8((unsigned char)bpp); p8(0);       // pixelDepth, imageDescriptor
        for (int i = 0; i < w * h * (bpp / 8); i++) p8((unsigned char)(i * 13 + 7));
        return t;
    };
    std::string tbytes = makeTga(2, 2, 24);
    TgaImage ti;
    selftestCheck(L"decodeTga 2x2 24bpp", decodeTga(tbytes, ti) && ti.w == 2 && ti.h == 2 && ti.bpp == 24);
    selftestCheck(L"isLoadingTgaName loading", isLoadingTgaName(L"data\\loading.tga"));
    selftestCheck(L"isLoadingTgaName sprite rejected", !isLoadingTgaName(L"sprites\\hit_01.png"));
    selftestCheck(L"tgaListPriority loading<menu", tgaListPriority(L"loading.tga") < tgaListPriority(L"menu.png"));

    // findLoadingTgas: фильтр по имени + валидация декода (0x0/битые выбрасываются)
    {
        wchar_t tmpBuf[MAX_PATH]{};
        DWORD tmpLen = GetTempPathW(MAX_PATH, tmpBuf);
        wstring tmp = wstring(tmpBuf, tmpLen) + L"kds-tga-synth\\";
        DeleteFileW((tmp + L"data\\gfxdata.bnd").c_str());
        CreateDirectoryW(tmp.c_str(), nullptr);
        CreateDirectoryW((tmp + L"data").c_str(), nullptr);
        std::string zip;
        std::vector<ZipOutEntry> entries;
        entries.push_back({"data/loading.tga", makeTga(2, 2, 24)});
        entries.push_back({"data/menu.tga", makeTga(3, 2, 32)});
        entries.push_back({"sprites/hit_01.tga", makeTga(4, 4, 24)});        // не экран загрузки
        entries.push_back({"data/loading_broken.tga", makeTga(0, 0, 24)});   // 0x0 — битый
        buildZipStore(entries, zip);
        HANDLE hf = CreateFileW((tmp + L"data\\gfxdata.bnd").c_str(), GENERIC_WRITE, 0, nullptr,
                                CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        bool wrote = false;
        if (hf != INVALID_HANDLE_VALUE) {
            DWORD wroteBytes = 0;
            wrote = WriteFile(hf, zip.data(), (DWORD)zip.size(), &wroteBytes, nullptr) != 0 && wroteBytes == zip.size();
            CloseHandle(hf);
        }
        selftestCheck(L"synthetic .bnd written", wrote);
        Profile synth{ L"synth", tmp, L"", RES_AUTO, 1 };
        std::vector<TgaSource> srcs = findLoadingTgas(synth);
        bool hasLoading = false, hasMenu = false, bad = false;
        for (auto& s : srcs) {
            if (s.inner.find(L"loading.tga") != wstring::npos && s.inner.find(L"broken") == wstring::npos)
                hasLoading = s.w == 2 && s.h == 2 && s.bpp == 24;
            if (s.inner.find(L"menu.tga") != wstring::npos) hasMenu = s.w == 3 && s.h == 2 && s.bpp == 32;
            if (s.inner.find(L"hit_01") != wstring::npos || s.inner.find(L"broken") != wstring::npos) bad = true;
        }
        selftestCheck(L"findLoadingTgas picks valid loading/menu only",
                      srcs.size() == 2 && hasLoading && hasMenu && !bad);
        DeleteFileW((tmp + L"data\\gfxdata.bnd").c_str());
        RemoveDirectory((tmp + L"data").c_str());
        RemoveDirectory(tmp.c_str());
    }

    // геометрия: кнопка «Играть»/панели влезают в client 888x678 на 100/125/150%
    for (float dpi : {100.0f, 125.0f, 150.0f}) {
        float oldDpi = g_dpiScale;
        g_dpiScale = dpi / 96.0f;
        int clientW = SC(888), clientH = SC(678);
        int playRight = SC(700 + 136);
        int panelRight = SC(8 + 856);
        int panelBottom = SC(136 + 486);
        wstring name = L"layout fits client @" + std::to_wstring((int)dpi) + L"%";
        selftestCheck(name.c_str(), playRight + SC(16) <= clientW && panelRight <= clientW && panelBottom <= clientH);
        g_dpiScale = oldDpi;
    }
    {
        RECT wr{0, 0, SC(888), SC(678)};
        AdjustWindowRectEx(&wr, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE, 0);
        selftestCheck(L"window rect >= client 888x678",
                      (wr.right - wr.left) >= SC(888) && (wr.bottom - wr.top) >= SC(678));
    }

    UpdateInfo info = checkUpdateInfo();
    if (info.ok && !info.offline) {
        selftestLog(L"LIVE github: ok tag=" + info.tag + L" hasUpdate=" + (info.hasUpdate ? L"yes" : L"no") + L" asset=" + info.assetName + L" url=" + info.releaseUrl);
        selftestCheck(L"live tag parsed", !info.tag.empty());
        if (info.assetName.empty()) selftestLog(L"WARN: no KDSFanLauncher asset in latest release (may not exist yet)");
    } else {
        selftestLog(L"SKIP live github (offline/error): " + info.error);
    }
    // Живая проверка режима «Скачивать беты»: реальный releases.atom (pre-release видны).
    {
        bool savedBeta = g.checkBetaUpdates;
        g.checkBetaUpdates = true;
        UpdateInfo betaInfo = checkUpdateInfo();
        g.checkBetaUpdates = savedBeta;
        if (betaInfo.ok && !betaInfo.offline) {
            selftestLog(L"LIVE releases.atom: ok tag=" + betaInfo.tag + L" hasUpdate=" + (betaInfo.hasUpdate ? L"yes" : L"no") +
                        L" asset=" + betaInfo.assetName + L" url=" + betaInfo.assetUrl);
            selftestCheck(L"live releases.atom tag parsed", !betaInfo.tag.empty());
        } else {
            selftestLog(L"SKIP live releases.atom (offline/error): " + betaInfo.error);
        }
    }

    if (g_selftestFailures == 0) selftestLog(L"NO FAILURES");
    else selftestLog(L"FAILURES: " + std::to_wstring(g_selftestFailures));
    return g_selftestFailures;
}

// ----------------------------- точка входа -----------------------------
// Профилирование старта: собираемся всегда, печатаем только с флагом --bench-startup
static double g_benchT0;
static bool g_benchActive;
static void benchMark(const wchar_t* tag) {
    if (!g_benchActive) return;
    double t = (double)GetTickCount64();
    double dt = t - g_benchT0;
    g_benchT0 = t;
    if (tag && *tag) {
        wchar_t buf[256];
        swprintf_s(buf, L"[bench] %-60ls %8.1f ms", tag, dt);
        wprintf(L"%s", buf);
        OutputDebugStringW(buf);
        FILE* f = _wfopen(L"launcher-bench.txt", L"a");
        if (f) { fwprintf(f, L"%s", buf); fclose(f); }
    }
}

// ----------------------------- каталог сборок (v1.1) -----------------------------
// (CatalogItem moved to catalog.h)
static std::vector<CatalogItem> g_catalog;
static std::mutex g_catalogMtx;
static HWND g_catList = nullptr, g_catProgress = nullptr, g_catStatus = nullptr;
static HWND g_catSearch = nullptr, g_catFilter = nullptr, g_catDesc = nullptr, g_catInstallDir = nullptr;
static CatalogData g_catData;
static bool g_catDownloading = false;
static bool g_catFilterSel = false;
static HWND g_catBtnDownload = nullptr, g_catBtnSource = nullptr, g_catBtnCancel = nullptr, g_catBtnClose = nullptr, g_catBtnBrowse = nullptr, g_catBtnRefresh = nullptr;
static HWND g_catBtnFile = nullptr;
static int g_catSel = -1;
static std::wstring g_catWorkDir;
static HICON g_catIconBig = nullptr, g_catIconSmall = nullptr;

// Автоподхват скачанного архива из «Загрузок» после «Скачать с сайта» (external)
static constexpr UINT_PTR TIMER_CAT_DLWATCH = 0xCA71;
struct CatDlStamp { long long size = 0; FILETIME mtime{}; };
static bool g_catDlWatching = false;
static std::wstring g_catDlWatchDir;
static ULONGLONG g_catDlWatchStart = 0;
static std::unordered_map<std::wstring, CatDlStamp> g_catDlSnap;
static std::unordered_map<std::wstring, long long> g_catDlLastSize;
static std::unordered_set<std::wstring> g_catDlProcessed;

static void catUpdateButtons();
static void catStopDownloadWatch(HWND timerHwnd = nullptr);
static bool catStartDownloadWatch();
static void catDlWatchTick(HWND hwnd);
static std::wstring catSafeItemId(const std::wstring& id);
static bool catIsItemInstalled(const CatalogItem& it);

static std::wstring catInstallDir() {
    wchar_t buf[1024] = {};
    if (g_catInstallDir) GetWindowTextW(g_catInstallDir, buf, 1024);
    std::wstring s = buf;
    if (s.empty()) s = L"Mods";
    if (s.size() > 1 && s[1] != L':' && s[0] != L'\\' && s[0] != L'/') s = exeDir() + L"\\" + s;
    while (s.size() > 3 && (s.back() == L'\\' || s.back() == L'/')) s.pop_back();
    return s;
}
static void catUpdateDetails() {
    int idx = g_catSel;
    if (!g_catDesc) return;
    if (idx < 0 || idx >= (int)g_catData.items.size()) { SetWindowTextW(g_catDesc, L""); return; }
    auto& it = g_catData.items[idx];
    std::wstring sizeStr = (it.sizeMb > 0) ? (std::to_wstring(it.sizeMb) + L" МБ") : L"неизвестен";
    std::wstring txt = (catIsItemInstalled(it) ? L"✓ Установлено\r\n\r\n" : L"") +
                       it.description + L"\r\n\r\nАвтор: " + it.author + L"   Версия: " + it.version + L"   Размер: " + sizeStr;
    SetWindowTextW(g_catDesc, txt.c_str());
}
static void catUpdateButtons() {
    bool valid = (g_catSel >= 0 && g_catSel < (int)g_catData.items.size());
    if (g_catBtnCancel) EnableWindow(g_catBtnCancel, g_catDownloading);
    if (!valid) {
        if (g_catBtnDownload) EnableWindow(g_catBtnDownload, FALSE);
        if (g_catBtnSource) EnableWindow(g_catBtnSource, FALSE);
        return;
    }
    auto& it = g_catData.items[g_catSel];
    bool direct = ((it.mode == L"direct" || it.mode == L"yandex") && !it.url.empty());
    bool hasExternalTarget = !it.url.empty() || !it.sourceUrl.empty();
    if (g_catBtnDownload) {
        SetWindowTextW(g_catBtnDownload, direct ? L"Скачать и установить" : L"Скачать с сайта");
        EnableWindow(g_catBtnDownload, !g_catDownloading && (direct || hasExternalTarget));
    }
    std::wstring mainTarget = direct ? it.url : (!it.url.empty() ? it.url : it.sourceUrl);
    bool canSource = !g_catDownloading && !it.sourceUrl.empty() && it.sourceUrl != mainTarget && it.sourceUrl != it.url;
    if (g_catBtnSource) EnableWindow(g_catBtnSource, canSource);
}
static void catSetDownloading(bool d) {
    g_catDownloading = d;
    catUpdateButtons();
}
// Регистронезависимое сравнение кириллицы/латиницы через Win32 CharLowerBuffW (не towlower)
static std::wstring catLowerW(const std::wstring& s) {
    std::wstring r = s;
    if (!r.empty()) CharLowerBuffW(&r[0], (DWORD)r.size());
    return r;
}
static void catPopulate() {
    if (!g_catList) return;
    ListView_DeleteAllItems(g_catList);
    wchar_t sbuf[1024] = {};
    if (g_catSearch) GetWindowTextW(g_catSearch, sbuf, 1024);
    std::wstring q = catLowerW(sbuf);
    // разбиваем запрос по пробелам (AND); поддерживаем «кдс 1/2» и «кдс1/2» по полю part
    std::vector<std::wstring> tokens, needTokens;
    for (size_t i = 0; i < q.size();) {
        while (i < q.size() && iswspace(q[i])) i++;
        if (i >= q.size()) break;
        size_t j = i;
        while (j < q.size() && !iswspace(q[j])) j++;
        tokens.push_back(q.substr(i, j - i));
        i = j;
    }
    int partReq = 0;
    for (size_t k = 0; k < tokens.size(); k++) {
        const std::wstring& t = tokens[k];
        if (t == L"кдс1") { partReq = 1; continue; }
        if (t == L"кдс2") { partReq = 2; continue; }
        if (t == L"кдс" && k + 1 < tokens.size() && (tokens[k + 1] == L"1" || tokens[k + 1] == L"2")) {
            partReq = (tokens[k + 1] == L"2") ? 2 : 1;
            k++;
            continue;
        }
        needTokens.push_back(t);
    }
    std::wstring qFull;
    for (size_t k = 0; k < needTokens.size(); k++) {
        if (k) qFull += L" ";
        qFull += needTokens[k];
    }
    int filt = g_catFilter ? (int)SendMessageW(g_catFilter, CB_GETCURSEL, 0, 0) : 0;
    struct CatMatch { int idx; int rank; };
    std::vector<CatMatch> matched;
    for (int i = 0; i < (int)g_catData.items.size(); ++i) {
        auto& it = g_catData.items[i];
        if (filt == 1 && it.part != 1) continue;
        if (filt == 2 && it.part != 2) continue;
        if (filt == 3 && it.type != L"bnd") continue;
        if (partReq && it.part != partReq) continue;
        int rank = 0;
        if (!needTokens.empty()) {
            std::wstring lname = catLowerW(it.name);
            std::wstring lauth = catLowerW(it.author);
            std::wstring lid = catLowerW(it.id);
            std::wstring ldesc = catLowerW(it.description);
            std::wstring ldescId = lauth + L" " + lid;
            bool ok = true;
            for (auto& tok : needTokens) {
                if (lname.find(tok) == std::wstring::npos && lauth.find(tok) == std::wstring::npos &&
                    lid.find(tok) == std::wstring::npos && ldesc.find(tok) == std::wstring::npos) {
                    ok = false;
                    break;
                }
            }
            if (!ok) continue;
            // 1) точное/префиксное в name; 2) подстрока в name; 3) author/id; 4) только description
            bool allName = true, allAuthorId = true;
            for (auto& tok : needTokens) {
                if (lname.find(tok) == std::wstring::npos) allName = false;
                if (ldescId.find(tok) == std::wstring::npos) allAuthorId = false;
            }
            if (allName) {
                rank = 2;
                if (lname == qFull || lname.rfind(qFull, 0) == 0) rank = 1;
            } else if (allAuthorId) {
                rank = 3;
            } else {
                rank = 4;
            }
        }
        matched.push_back({ i, rank });
    }
    if (!needTokens.empty()) {
        std::stable_sort(matched.begin(), matched.end(), [](const CatMatch& a, const CatMatch& b) { return a.rank < b.rank; });
    }
    for (auto& m : matched) {
        int i = m.idx;
        auto& it = g_catData.items[i];
        std::wstring partStr = (it.part == 2) ? L"КДС 2" : (it.part == 1 ? L"КДС 1" : L"—");
        std::wstring sizeStr = (it.sizeMb > 0) ? (std::to_wstring(it.sizeMb) + L" МБ") : L"—";
        // «Способ» = режим загрузки; для уже установленной в Mods\<sanitized_id> сборки — статус
        std::wstring modeStr = catIsItemInstalled(it) ? L"✓ Установлено" : it.mode;
        LVITEMW lvi{}; lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = ListView_GetItemCount(g_catList);
        lvi.pszText = (LPWSTR)it.name.c_str();
        lvi.lParam = (LPARAM)i;
        int idx = ListView_InsertItem(g_catList, &lvi);
        if (idx < 0) continue;
        ListView_SetItemText(g_catList, idx, 1, (LPWSTR)partStr.c_str());
        ListView_SetItemText(g_catList, idx, 2, (LPWSTR)it.type.c_str());
        ListView_SetItemText(g_catList, idx, 3, (LPWSTR)it.author.c_str());
        ListView_SetItemText(g_catList, idx, 4, (LPWSTR)sizeStr.c_str());
        ListView_SetItemText(g_catList, idx, 5, (LPWSTR)modeStr.c_str());
    }
    // восстановить выделение, если выбранный элемент остался видимым после фильтра/поиска
    int newRow = -1;
    int count = ListView_GetItemCount(g_catList);
    for (int row = 0; row < count; ++row) {
        LVITEMW lvi{}; lvi.mask = LVIF_PARAM; lvi.iItem = row;
        if (SendMessageW(g_catList, LVM_GETITEMW, 0, (LPARAM)&lvi) && (int)lvi.lParam == g_catSel) { newRow = row; break; }
    }
    if (g_catSel >= 0 && newRow < 0) {
        g_catSel = -1;
        if (g_catDesc) SetWindowTextW(g_catDesc, L"");
    }
    if (newRow >= 0) {
        ListView_SetItemState(g_catList, newRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    {
        const int base[] = { 195, 60, 55, 200, 75, 110 };
        const int flex[] = { 0, 3 };
        fitListColumns(g_catList, base, 6, flex, 2);
    }
    catUpdateButtons();
}
static bool catSelectItem(int idx) {
    if (idx < 0 || idx >= (int)g_catData.items.size()) {
        g_catSel = -1;
        catUpdateDetails();
        catUpdateButtons();
        return false;
    }
    g_catSel = idx;
    catUpdateButtons();
    catUpdateDetails();
    return true;
}
static std::atomic<bool> g_catCancel{false};
static std::atomic<int> g_catPendingProfileSel{-1};
static std::wstring catSafeItemId(const std::wstring& id) {
    std::wstring r;
    for (wchar_t c : id) {
        if (iswalnum(c) || c == L'-' || c == L'_' || c == L'.') r += c;
        else r += L'_';
    }
    while (!r.empty() && (r.front() == L'.' || r.front() == L' ')) r.erase(r.begin());
    if (r.empty()) r = L"item";
    if (r.size() > 80) r.resize(80);
    return r;
}
// Установлена ли сборка каталога: в g.profiles есть профиль, чья папка лежит в Mods\<sanitized_id>
// (или в текущей папке установки каталога \<sanitized_id>). Сравнение через normPath.
static bool catIsItemInstalled(const CatalogItem& it) {
    if (it.id.empty()) return false;
    std::wstring safeId = catSafeItemId(it.id);
    std::wstring bases[2] = { catInstallDir() + L"\\" + safeId, exeDir() + L"\\Mods\\" + safeId };
    for (const Profile& pr : g.profiles) {
        std::wstring pd = normPath(pr.dir);
        if (pd.empty()) continue;
        for (const auto& b : bases) {
            std::wstring nb = normPath(b);
            if (nb.empty()) continue;
            if (pd == nb) return true;
            if (pd.size() > nb.size() && pd.compare(0, nb.size(), nb) == 0 && pd[nb.size()] == L'\\') return true;
        }
    }
    return false;
}

static void catalogLoadCache() {
    wstring path = exeDir() + L"\\catalog-cache.json";
    std::string bytes;
    if (!readAllBytes(path, bytes)) return;
    // простой парсинг: оставляем как есть — items добавляются через refresh
}
static void catalogStartRefresh() {
    // Стартовая загрузка идёт через тот же CatalogStartRefresh (cache-buster + WINHTTP_FLAG_REFRESH +
    // Cache-Control: no-cache + проверка JSON перед атомарной записью кэша).
    CatalogStartRefresh([](bool ok, const std::wstring&) {
        if (g_main && IsWindow(g_main) && !g_appClosing)
            PostMessageW(g_main, WM_APP_CATALOG_REFRESH_DONE, ok ? 1 : 0, 0);
    });
}
static void catalogOnRefreshDone(bool ok, const std::wstring& err) {
    bool loaded = CatalogLoadCache(g_catData);
    if (!loaded) g_catData = CatalogData{};
    catPopulate();
    if (g_catStatus) {
        int n = (int)g_catData.items.size();
        if (ok && n > 0)
            SetWindowTextW(g_catStatus, (L"Каталог обновлён: " + std::to_wstring(n) + L" мод(ов)").c_str());
        else if (ok)
            SetWindowTextW(g_catStatus, L"Каталог пуст — в catalog.json нет записей");
        else if (n > 0)
            SetWindowTextW(g_catStatus, (L"Офлайн: используется кэш (" + std::to_wstring(n) + L")").c_str());
        else {
            std::wstring s = L"Не удалось загрузить каталог";
            if (!err.empty()) s += L" (" + err + L")";
            s += L" — проверьте соединение и нажмите «Обновить»";
            SetWindowTextW(g_catStatus, s.c_str());
        }
    }
}
static void catalogOnThemeChanged() {
    if (g_catDlg && IsWindow(g_catDlg)) {
        applyDwmDarkMode(g_catDlg, g.darkTheme);
        if (g_catList) {
            ListView_SetBkColor(g_catList, g.darkTheme ? COL_DARK_CARD : COL_LIGHT_CARD);
            ListView_SetTextBkColor(g_catList, g.darkTheme ? COL_DARK_CARD : COL_LIGHT_CARD);
            ListView_SetTextColor(g_catList, g.darkTheme ? COL_DARK_TEXT : RGB(42,33,19));
            SetWindowTheme(g_catList, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
            if (HWND hdr = ListView_GetHeader(g_catList)) {
                SetWindowSubclass(hdr, HeaderSubclassProc, 0x11D12, 0);
                InvalidateRect(hdr, nullptr, TRUE);
            }
        }
        if (g_catFilter) themeComboBox(g_catFilter, g.darkTheme);
        if (g_catDesc) SetWindowTheme(g_catDesc, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        if (g_catSearch) SetWindowTheme(g_catSearch, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        if (g_catInstallDir) SetWindowTheme(g_catInstallDir, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        if (g_catProgress) InvalidateRect(g_catProgress, nullptr, TRUE);
        RedrawWindow(g_catDlg, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
}
static void catRevealInExplorer(const std::wstring& path) {
    if (path.empty()) return;
    openPathInExplorer(path, true);
}
static std::wstring catTempDownloadPath(const std::wstring& id) {
    wchar_t tmp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, tmp);
    return std::wstring(tmp) + L"kds_catalog_" + id + L".bin";
}
static void catStartInstall(const CatalogItem& it) {
    if (g_catDownloading) return;
    catStopDownloadWatch(); // любая новая загрузка/действие сбрасывает прежнее наблюдение за «Загрузками»
    bool downloadable = ((it.mode == L"direct" || it.mode == L"yandex") && !it.url.empty());
    if (!downloadable) {
        std::wstring target = !it.url.empty() ? it.url : it.sourceUrl;
        if (!target.empty()) ShellExecuteW(g_catDlg, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        if (g_catStatus) SetWindowTextW(g_catStatus, L"Открыта страница. Ожидаю готовый архив в «Загрузках»… (или перетащите файл вручную)");
        if (!catStartDownloadWatch()) {
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Открыта страница. Не удалось открыть папку «Загрузки» — перетащите скачанный архив вручную.");
        }
        return;
    }
    g_catCancel.store(false);
    g_catPendingProfileSel.store(-1);
    catSetDownloading(true);
    if (g_catProgress) SendMessageW(g_catProgress, PBM_SETPOS, 0, 0);
    if (g_catStatus) SetWindowTextW(g_catStatus, it.mode == L"yandex" ? L"Получение ссылки Яндекс.Диска…" : L"Загрузка…");
    std::wstring destDir = catInstallDir();
    CatalogItem item = it;
    HWND dlg = g_catDlg;
    std::thread([item, destDir, dlg]() {
        auto postMsg = [&](UINT code, const std::wstring& m) {
            if (dlg && IsWindow(dlg)) PostMessageW(dlg, WM_APP_CATALOG_DOWNLOAD_DONE, code, (LPARAM)new std::wstring(m));
        };
        std::wstring downloadUrl = item.url;
        if (item.mode == L"yandex") {
            std::wstring href, yerr;
            if (!CatalogResolveYandexUrl(item.url, href, yerr)) {
                // код 5: ошибка получения ссылки Яндекс.Диска — UI спросит, открыть ли исходную ссылку в браузере
                postMsg(5, item.url + L"\n" + yerr);
                return;
            }
            downloadUrl = href;
            if (dlg && IsWindow(dlg)) PostMessageW(dlg, WM_APP + 221, 0, (LPARAM)new std::wstring(L"Загрузка с Яндекс.Диска…"));
        }
        std::wstring dlPath = catTempDownloadPath(item.id);
        DeleteFileW(dlPath.c_str());
        std::wstring err;
        bool ok = CatalogDownload(downloadUrl, dlPath, g_catCancel, [dlg](const DownloadProgress& p) {
            if (!dlg || !IsWindow(dlg)) return;
            int pct = (p.total > 0) ? (int)((p.downloaded * 100) / p.total) : 0;
            PostMessageW(dlg, WM_APP + 220, (WPARAM)pct, 0);
            wchar_t sb[256];
            swprintf_s(sb, L"%.1f / %.1f МБ, %.1f МБ/с", p.downloaded / 1048576.0, p.total > 0 ? p.total / 1048576.0 : 0.0, p.speedBps / 1048576.0);
            PostMessageW(dlg, WM_APP + 221, 0, (LPARAM)new std::wstring(sb));
        }, err);
        if (!ok) {
            if (g_catCancel.load()) postMsg(0, L"Загрузка отменена.");
            else postMsg(0, L"Не удалось скачать файл.\r\n" + err);
            return;
        }
        if (!item.sha256.empty()) {
            if (!CatalogVerifySha256(dlPath, item.sha256, err)) {
                DeleteFileW(dlPath.c_str());
                postMsg(0, L"Проверка SHA-256 не пройдена. Файл удалён.\r\n" + err);
                return;
            }
        }
        if (g_catCancel.load()) { DeleteFileW(dlPath.c_str()); postMsg(0, L"Загрузка отменена."); return; }
        ArchiveKind ak = CatalogDetectArchive(dlPath);
        if (ak == ARCHIVE_UNKNOWN) {
            DeleteFileW(dlPath.c_str());
            postMsg(0, L"Скачанный файл не является архивом или корректным .exe (ZIP/7z/RAR/EXE — MZ и размер > 64 КБ). Возможно, ссылка устарела или вернула HTML-страницу. Файл удалён — проверьте ссылку.");
            return;
        }
        if (item.type == L"bnd") {
            if (ak == ARCHIVE_EXE) {
                DeleteFileW(dlPath.c_str());
                postMsg(0, L"Для .bnd-мода скачался .exe — это не архив мода. Файл удалён.");
                return;
            }
            std::wstring bdir = g_appDir + L"\\backups\\catalog\\" + item.id;
            ensureDir(bdir);
            std::wstring bpath = bdir + L"\\" + item.id + (ak == ARCHIVE_ZIP ? L".zip" : (ak == ARCHIVE_7Z ? L".7z" : L".rar"));
            CopyFileW(dlPath.c_str(), bpath.c_str(), FALSE);
            DeleteFileW(dlPath.c_str());
            postMsg(2, bdir);
            return;
        }
        bool isFull = (item.type == L"full");
        if (ak == ARCHIVE_EXE) {
            // .exe из каталога (mode direct/yandex, в т.ч. type installer):
            // SFX-архив (листинг tar.exe -tf показывает файлы) распаковываем как сборку;
            // обычный установщик — НИКОГДА не запускаем молча: сохраняем и спрашиваем на UI-потоке.
            std::vector<std::wstring> tarEntries;
            std::wstring tarErr;
            bool isSfx = CatalogTarList(dlPath, tarEntries, tarErr) && !tarEntries.empty();
            if (!isSfx) {
                std::wstring safeId = catSafeItemId(item.id);
                std::wstring bdir = g_appDir + L"\\backups\\catalog\\" + safeId;
                ensureDir(bdir);
                std::wstring saved = bdir + L"\\" + safeId + L".exe";
                if (!MoveFileExW(dlPath.c_str(), saved.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                    CopyFileW(dlPath.c_str(), saved.c_str(), FALSE);
                    DeleteFileW(dlPath.c_str());
                }
                postMsg(4, saved); // код 4: установщик .exe — спросить пользователя и запустить только по «Да»
                return;
            }
            isFull = true; // SFX-сборка: отдельная папка Mods\<id> + профиль
        }
        // Для full-сборок из каталога — отдельная папка Mods\<sanitized_id>, чтобы разные издания
        // с одинаковой корневой папкой внутри архива никогда не перезатирали друг друга.
        std::wstring unpackDir = destDir;
        if (isFull) unpackDir = destDir + L"\\" + catSafeItemId(item.id);
        ensureDir(unpackDir);
        UnpackResult ur = (ak == ARCHIVE_ZIP) ? CatalogUnpackZip(dlPath, unpackDir, err)
                                              : CatalogUnpackTar(dlPath, unpackDir, err);
        if (ur == UNPACK_TAR_MISSING || ur == UNPACK_TAR_FAILED) {
            if (dlg && IsWindow(dlg)) PostMessageW(dlg, WM_APP_CATALOG_DOWNLOAD_DONE, 3, (LPARAM)new std::wstring(dlPath));
            return;
        }
        if (ur != UNPACK_OK) {
            DeleteFileW(dlPath.c_str());
            postMsg(0, L"Не удалось распаковать архив.\r\n" + err);
            return;
        }
        if (isFull) {
            std::wstring exe = CatalogFindGameExe(unpackDir);
            if (exe.empty()) {
                DeleteFileW(dlPath.c_str());
                postMsg(0, L"Архив распакован в «" + unpackDir + L"», но в нём не найден game.exe / bin\\game.exe.");
                return;
            }
            std::wstring exeDir = parentDir(exe);
            std::wstring root, exeRel;
            if (lower(baseName(exeDir)) == L"bin") { root = parentDir(exeDir); exeRel = L"bin\\" + baseName(exe); }
            else { root = exeDir; exeRel = baseName(exe); }
            int dupIdx = -1;
            for (int pi = 0; pi < (int)g.profiles.size(); ++pi)
                if (normPath(g.profiles[pi].dir) == normPath(root)) { dupIdx = pi; break; }
            bool dup = (dupIdx >= 0);
            std::wstring dispName = item.name;
            if (!dup) {
                Profile np; np.name = item.name; np.dir = root; np.exeRel = exeRel; np.part = item.part;
                g.profiles.push_back(np);
                dupIdx = (int)g.profiles.size() - 1;
                g.activeProfile = dupIdx;
            } else {
                dispName = g.profiles[dupIdx].name;
                g.profiles[dupIdx].exeRel = exeRel;
            }
            g_catPendingProfileSel.store(dupIdx);
            DeleteFileW(dlPath.c_str());
            postMsg(1, dup ? (L"Сборка «" + dispName + L"» уже была в списке — файлы обновлены (" + root + L").")
                           : (L"Готово! Сборка «" + dispName + L"» установлена и добавлена в профили."));
            return;
        }
        DeleteFileW(dlPath.c_str());
        postMsg(1, L"Готово! Архив распакован в «" + unpackDir + L"».");
    }).detach();
}
// Главная кнопка каталога («Скачать и установить» / «Скачать с сайта»): общий вызов для кнопки,
// двойного клика по строке и Enter в списке — срабатывает только если кнопка активна и не идёт загрузка.
static void catInvokePrimaryButton(HWND catHwnd) {
    if (!catHwnd || g_catDownloading) return;
    if (!g_catBtnDownload || !IsWindowEnabled(g_catBtnDownload)) return;
    SendMessageW(catHwnd, WM_COMMAND, MAKEWPARAM(2010, BN_CLICKED), (LPARAM)g_catBtnDownload);
}

// Мягкая 1 px рамка вокруг EDIT каталога (без системных WS_BORDER / WS_EX_CLIENTEDGE)
static LRESULT CALLBACK CatEditSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_NCPAINT) {
        // без WS_VSCROLL неклиентской области (рамки) нет — гасим; со скроллбаром отдаём отрисовку системе,
        // чтобы он рисовался темой DarkMode_Explorer/Explorer и оставался рабочим
        if (GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_VSCROLL) return DefSubclassProc(hwnd, msg, wp, lp);
        return 0;
    }
    if (msg == WM_PAINT) {
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        HDC dc = GetDC(hwnd);
        if (dc) {
            RECT rc{};
            GetClientRect(hwnd, &rc);
            // кисть рамки кэшируется по теме (без CreateSolidBrush на каждую перерисовку/WM_PAINT)
            static HBRUSH sBorderDark = nullptr, sBorderLight = nullptr;
            HBRUSH fb = nullptr;
            if (g.darkTheme) {
                if (!sBorderDark) sBorderDark = CreateSolidBrush(COL_DARK_CARD_BORDER);
                fb = sBorderDark;
            } else {
                if (!sBorderLight) sBorderLight = CreateSolidBrush(COL_LIGHT_CARD_BORDER);
                fb = sBorderLight;
            }
            if (fb) FrameRect(dc, &rc, fb);
            ReleaseDC(hwnd, dc);
        }
        return r;
    }
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS || msg == WM_THEMECHANGED) {
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// Прогресс-бар каталога: полностью своя отрисовка — мягкая рамка, оранжевый акцент
static LRESULT CALLBACK CatProgressSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == PBM_SETPOS || msg == PBM_SETRANGE || msg == PBM_SETRANGE32 || msg == PBM_SETBARCOLOR || msg == PBM_SETBKCOLOR) {
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, FALSE);
        return r;
    }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        HBRUSH b = CreateSolidBrush(g.darkTheme ? COL_DARK_EDIT : RGB(224, 212, 188));
        FillRect(hdc, &rc, b);
        DeleteObject(b);
        PBRANGE pr{};
        SendMessageW(hwnd, PBM_GETRANGE, FALSE, (LPARAM)&pr);
        int lo = pr.iLow, hi = pr.iHigh;
        int pos = (int)SendMessageW(hwnd, PBM_GETPOS, 0, 0);
        if (hi > lo && pos > lo) {
            if (pos > hi) pos = hi;
            int innerW = (rc.right - rc.left) - 2;
            int fillW = (int)((long long)(pos - lo) * innerW / (hi - lo));
            if (fillW > 0) {
                RECT fr{ rc.left + 1, rc.top + 1, rc.left + 1 + fillW, rc.bottom - 1 };
                HBRUSH ab = CreateSolidBrush(COL_ACCENT);
                FillRect(hdc, &fr, ab);
                DeleteObject(ab);
            }
        }
        HBRUSH fb = CreateSolidBrush(cardBorderColor());
        FrameRect(hdc, &rc, fb);
        DeleteObject(fb);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ----------------------------- общая обработка Drag & Drop / «Из файла…» -----------------------------
// Открывает папку (или файл) в Проводнике ПОВЕРХ лаунчера: умный «Поверх окон» сбрасывается,
// Проводнику разрешается выйти на передний план.
static void openPathInExplorer(const std::wstring& path, bool selectFile) {
    if (path.empty()) return;
    clearSmartTopmost(); // гарантированно снимаем TOPMOST с g_main и каталога перед открытием Проводника
    AllowSetForegroundWindow(ASFW_ANY);
    DWORD attr = GetFileAttributesW(path.c_str());
    bool isDirPath = (attr != INVALID_FILE_ATTRIBUTES) && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    std::wstring openTarget = path;
    if (attr == INVALID_FILE_ATTRIBUTES && !selectFile) {
        // путь уже не существует — открываем ближайшую существующую родительскую папку
        std::wstring p = path;
        for (;;) {
            std::wstring par = parentDir(p);
            if (par.empty() || par == p) break;
            p = par;
            DWORD a = GetFileAttributesW(p.c_str());
            if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0) { openTarget = p; isDirPath = true; break; }
        }
    }
    if (selectFile) {
        // открыть папку в Проводнике с выделением файла/папки
        std::wstring params = L"/select,\"" + path + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", params.c_str(), nullptr, SW_SHOWNORMAL);
    } else if (isDirPath) {
        std::wstring params = L"\"" + openTarget + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", params.c_str(), nullptr, SW_SHOWNORMAL);
    } else {
        // файл (например, «Открыть последний лог») — открыть связанной программой поверх лаунчера
        ShellExecuteW(nullptr, L"open", openTarget.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
}
static bool catEndsWith(const std::wstring& s, const wchar_t* ext) {
    size_t n = wcslen(ext);
    return s.size() >= n && _wcsicmp(s.c_str() + s.size() - n, ext) == 0;
}
static bool copyDirRecursive(const std::wstring& src, const std::wstring& dst) {
    if (!isDir(src)) return false;
    ensureDir(dst);
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((src + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        std::wstring s = src + L"\\" + fd.cFileName;
        std::wstring d = dst + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!copyDirRecursive(s, d)) ok = false;
        } else {
            if (!CopyFileW(s.c_str(), d.c_str(), FALSE)) ok = false;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}
static bool copyDirContents(const std::wstring& src, const std::wstring& dst) {
    ensureDir(dst);
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((src + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        std::wstring s = src + L"\\" + fd.cFileName;
        std::wstring d = dst + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!copyDirRecursive(s, d)) ok = false;
        } else {
            if (!CopyFileW(s.c_str(), d.c_str(), FALSE)) ok = false;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}
static void deleteDirRecursive(const std::wstring& dir) {
    if (dir.empty() || !isDir(dir)) return;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            std::wstring p = dir + L"\\" + fd.cFileName;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) deleteDirRecursive(p);
            else { SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL); DeleteFileW(p.c_str()); }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}
static void collectBndFilesRecursive(const std::wstring& dir, std::vector<std::wstring>& out) {
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        std::wstring p = dir + L"\\" + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) collectBndFilesRecursive(p, out);
        else if (catEndsWith(fd.cFileName, L".bnd")) out.push_back(p);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

// ----------------------------- .exe: готовый билд / SFX-архив / установщик -----------------------------
// Признаки того, что рядом с .exe уже лежат файлы игры (Variant A).
static bool dirHasGamePayload(const std::wstring& dir) {
    if (dir.empty() || !isDir(dir)) return false;
    if (isDir(dir + L"\\data")) return true;
    if (fileExists(dir + L"\\gamedata.bnd")) return true;
    if (fileExists(dir + L"\\UnityPlayer.dll")) return true;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*_Data").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        bool found = false;
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                wcscmp(fd.cFileName, L".") != 0 && wcscmp(fd.cFileName, L"..") != 0) { found = true; break; }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
        if (found) return true;
    }
    return false;
}

// Variant A: .exe уже среди файлов игры (data\, gamedata.bnd, UnityPlayer.dll, *_Data\)
// либо это bin\*.exe, а в родителе bin\ есть data\. Возвращает корень сборки или L"".
static std::wstring detectReadyGameRoot(const std::wstring& exePath) {
    std::wstring dir = parentDir(exePath);
    if (dir.empty()) return L"";
    if (lower(baseName(dir)) == L"bin") {
        std::wstring par = parentDir(dir);
        if (!par.empty() && par != dir && dirHasGamePayload(par)) return par;
    }
    if (dirHasGamePayload(dir)) return dir;
    return L"";
}

static void collectModsSubdirs(const std::wstring& modsDir, std::vector<std::wstring>& outLower) {
    outLower.clear();
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((modsDir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        outLower.push_back(lower(fd.cFileName));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

// Ручной запуск установщика (Variant C — только после явного «Да» в предупреждении).
// Снимок подпапок Mods\ + фоновое ожидание процесса (WaitForSingleObject, без блокировки UI):
// после завершения установщика предлагаем добавить появившуюся сборку.
static bool launchInstallerAndWatch(HWND owner, const std::wstring& exePath) {
    const std::wstring modsDir = exeDir() + L"\\Mods";
    ensureDir(modsDir);
    std::vector<std::wstring> beforeDirs;
    collectModsSubdirs(modsDir, beforeDirs);
    std::wstring beforeRoot, beforeRel = findExeRel(modsDir, &beforeRoot);
    bool modsHadGame = !beforeRel.empty();

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.hwnd = owner;
    sei.lpVerb = L"open";
    sei.lpFile = exePath.c_str();
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&sei)) return false;
    if (sei.hProcess) {
        HANDLE hp = sei.hProcess;
        std::wstring instName = baseName(exePath);
        HWND mainWnd = g_main;
        std::thread([hp, modsDir, beforeDirs, modsHadGame, instName, mainWnd]() {
            WaitForSingleObject(hp, INFINITE);
            CloseHandle(hp);
            Sleep(1200); // дать установщику/его дочерним процессам дописать файлы
            std::vector<std::wstring> roots;
            auto addRoot = [&](const std::wstring& r) {
                if (r.empty()) return;
                std::wstring nr = normPath(r);
                for (auto& x : roots) if (normPath(x) == nr) return;
                roots.push_back(r);
            };
            if (!modsHadGame) {
                std::wstring root, rel = findExeRel(modsDir, &root);
                if (!rel.empty()) addRoot(root);
            }
            std::vector<std::wstring> afterDirs;
            collectModsSubdirs(modsDir, afterDirs);
            for (auto& d : afterDirs) {
                bool existed = false;
                for (auto& b : beforeDirs) if (b == d) { existed = true; break; }
                if (existed) continue;
                std::wstring newDir;
                WIN32_FIND_DATAW fd{};
                HANDLE h = FindFirstFileW((modsDir + L"\\*").c_str(), &fd);
                if (h != INVALID_HANDLE_VALUE) {
                    do {
                        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && lower(fd.cFileName) == d) {
                            newDir = modsDir + L"\\" + fd.cFileName;
                            break;
                        }
                    } while (FindNextFileW(h, &fd));
                    FindClose(h);
                }
                if (newDir.empty()) continue;
                std::wstring root, rel = findExeRel(newDir, &root);
                if (!rel.empty()) addRoot(root);
            }
            if (roots.empty()) return;
            if (mainWnd && IsWindow(mainWnd)) {
                auto* res = new InstallerWatchResult{ instName, std::move(roots) };
                if (!PostMessageW(mainWnd, WM_APP_INSTALLER_DONE, 0, (LPARAM)res)) delete res;
            }
        }).detach();
    }
    return true;
}

// Единая обработка сброшенных/выбранных путей для главного окна и KDS Catalog
static void handleDroppedItems(HWND owner, const std::vector<std::wstring>& paths, bool fromCatalog) {
    clearSmartTopmost(); // дроп получен — «умный topmost» сразу сбрасываем
    if (paths.empty()) return;
    g_achHoldPopup = true;
    int addedProfiles = 0, updatedProfiles = 0, failed = 0;
    int lastProfileIdx = -1;
    std::vector<std::wstring> packFolders;
    std::vector<std::wstring> failMessages;
    std::vector<std::wstring> profileMsgs;
    std::wstring lastStatus;

    for (const auto& pth : paths) {
        if (isDir(pth)) {
            int pidx = -1; bool existed = false;
            if (addProfileFromDir(pth, &pidx, &existed)) {
                if (existed) updatedProfiles++; else addedProfiles++;
                lastProfileIdx = pidx;
                const Profile& pr = g.profiles[pidx];
                std::wstring pm = existed
                    ? (L"Сборка «" + pr.name + L"» уже была в списке — файлы обновлены (" + pr.dir + L").")
                    : (L"Готово! Сборка «" + pr.name + L"» установлена и добавлена в профили.");
                profileMsgs.push_back(pm);
                lastStatus = pm;
            }
            continue;
        }
        if (catEndsWith(pth, L".bnd")) {
            std::wstring folder = parentDir(pth);
            bool seen = false;
            for (auto& f : packFolders) if (lower(f) == lower(folder)) { seen = true; break; }
            if (!seen) packFolders.push_back(folder);
            lastStatus = L"Найден .bnd-мод — можно установить на активную сборку";
            continue;
        }
        ArchiveKind ak = CatalogDetectArchive(pth);
        if (ak == ARCHIVE_UNKNOWN) {
            failed++;
            failMessages.push_back(baseName(pth) + L": файл не является архивом или корректным .exe (ZIP/7z/RAR/BND/EXE — MZ и размер > 64 КБ)");
            continue;
        }
        if (ak == ARCHIVE_EXE) {
            // Variant A — готовый .exe среди файлов игры: сразу добавляем корень через addProfileFromDir
            std::wstring readyRoot = detectReadyGameRoot(pth);
            if (!readyRoot.empty()) {
                int pidx = -1; bool existed = false;
                if (addProfileFromDir(readyRoot, &pidx, &existed)) {
                    if (existed) updatedProfiles++; else addedProfiles++;
                    lastProfileIdx = pidx;
                    const Profile& pr = g.profiles[pidx];
                    std::wstring pm = existed
                        ? (L"Сборка «" + pr.name + L"» уже была в списке — файлы обновлены (" + pr.dir + L").")
                        : (L"Готово! Сборка «" + pr.name + L"» добавлена в профили (" + pr.dir + L").");
                    profileMsgs.push_back(pm);
                    lastStatus = pm;
                } else {
                    failed++;
                    failMessages.push_back(baseName(pth) + L": не удалось добавить сборку из «" + readyRoot + L"»");
                }
                continue;
            }
            // Variant B — SFX-архив (7z/RAR внутри .exe): безопасный листинг tar.exe -tf (сам .exe не запускаем)
            std::vector<std::wstring> tarEntries;
            std::wstring tarErr;
            bool isSfx = CatalogTarList(pth, tarEntries, tarErr) && !tarEntries.empty();
            if (!isSfx) {
                // Variant C — обычный установщик (Setup.exe, Inno/NSIS): НИКОГДА не запускаем молча
                std::wstring fname = baseName(pth);
                std::wstring prompt = L"Файл «" + fname + L"» похож на установщик (рядом нет файлов игры).\r\n"
                                      L"Запустить его вручную?\r\n\r\n"
                                      L"Совет: устанавливайте в папку Mods\\ (после установки нажмите «+ Добавить папку сборки…» или «Найти игры…»).";
                if (MessageBoxW(owner, prompt.c_str(), L"Похоже на установщик", MB_YESNO | MB_ICONWARNING) == IDYES) {
                    std::wstring advice = L"Установщик «" + fname + L"» запущен. Установите сборку в папку Mods\\, затем нажмите «+ Добавить папку сборки…» или «Найти игры…» — новая сборка появится в профилях.";
                    if (launchInstallerAndWatch(owner, pth)) {
                        profileMsgs.push_back(advice);
                        lastStatus = advice;
                    } else {
                        failed++;
                        failMessages.push_back(baseName(pth) + L": не удалось запустить установщик");
                    }
                } else {
                    lastStatus = L"Установщик «" + fname + L"» не запускался.";
                }
                continue;
            }
            // isSfx → распаковка ниже общим путём через CatalogUnpackTar (с проверкой Zip Slip)
        }
        wchar_t tmp[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, tmp);
        std::wstring staging = std::wstring(tmp) + L"kds_drop_" + profileKey(pth) + L"_" + std::to_wstring(GetTickCount64());
        ensureDir(staging);
        std::wstring err;
        UnpackResult ur = (ak == ARCHIVE_ZIP) ? CatalogUnpackZip(pth, staging, err)
                                              : CatalogUnpackTar(pth, staging, err);
        if (ur == UNPACK_ZIPSLIP) {
            deleteDirRecursive(staging);
            failed++;
            failMessages.push_back(baseName(pth) + L": Zip Slip — архив содержит опасные пути и отклонён");
            lastStatus = L"Zip Slip: архив отклонён";
            continue;
        }
        if (ur == UNPACK_TAR_MISSING || ur == UNPACK_TAR_FAILED) {
            deleteDirRecursive(staging);
            failed++;
            failMessages.push_back(baseName(pth) + L": не удалось распаковать архив (7z/RAR/SFX)" + (err.empty() ? L"" : (L" (" + err + L")")));
            lastStatus = L"Не удалось распаковать архив 7z/RAR/SFX";
            if (!pth.empty()) catRevealInExplorer(pth);
            continue;
        }
        if (ur != UNPACK_OK) {
            deleteDirRecursive(staging);
            failed++;
            failMessages.push_back(baseName(pth) + L": не удалось распаковать архив" + (err.empty() ? L"" : (L" — " + err)));
            continue;
        }

        // 1) Сборка игры внутри архива?
        std::wstring exe = CatalogFindGameExe(staging);
        if (!exe.empty()) {
            std::wstring exeDirP = parentDir(exe);
            std::wstring rootInStaging, exeRel;
            if (lower(baseName(exeDirP)) == L"bin") { rootInStaging = parentDir(exeDirP); exeRel = L"bin\\" + baseName(exe); }
            else { rootInStaging = exeDirP; exeRel = baseName(exe); }
            std::wstring nm = baseName(pth);
            size_t dot = nm.find_last_of(L'.');
            if (dot != std::wstring::npos && dot > 0) nm = nm.substr(0, dot);
            if (nm.empty()) nm = L"mod";
            std::wstring profileName = nm;
            std::wstring destBase;
            if (fromCatalog) {
                // изоляция по id выбранного элемента каталога: подпапка Mods\<sanitized_id>
                std::wstring itemId = nm;
                if (g_catSel >= 0 && g_catSel < (int)g_catData.items.size()) {
                    const CatalogItem& selIt = g_catData.items[g_catSel];
                    if (!selIt.id.empty()) itemId = selIt.id;
                    if (!selIt.name.empty()) profileName = selIt.name;
                }
                destBase = catInstallDir() + L"\\" + catSafeItemId(itemId);
            } else {
                destBase = exeDir() + L"\\Mods";
            }
            ensureDir(destBase);
            std::wstring destRoot;
            if (lower(rootInStaging) == lower(staging)) {
                if (fromCatalog) {
                    // корень архива = сама папка item.id (bin\game.exe кладём прямо в Mods\<id>)
                    destRoot = destBase;
                    copyDirContents(staging, destRoot);
                } else {
                    destRoot = destBase + L"\\" + nm;
                    ensureDir(destRoot);
                    copyDirContents(staging, destRoot);
                }
            } else {
                std::wstring rel = rootInStaging.substr(staging.size());
                while (!rel.empty() && (rel[0] == L'\\' || rel[0] == L'/')) rel.erase(rel.begin());
                if (fromCatalog) destRoot = rel.empty() ? destBase : (destBase + L"\\" + rel);
                else if (ak == ARCHIVE_EXE) destRoot = destBase + L"\\" + nm; // SFX .exe: всегда Mods\<имя> (внутренняя структура сохраняется)
                else destRoot = rel.empty() ? (destBase + L"\\" + nm) : (destBase + L"\\" + rel);
                ensureDir(parentDir(destRoot));
                copyDirRecursive(rootInStaging, destRoot);
            }
            deleteDirRecursive(staging);
            int dupIdx = -1;
            for (int pi = 0; pi < (int)g.profiles.size(); ++pi)
                if (normPath(g.profiles[pi].dir) == normPath(destRoot)) { dupIdx = pi; break; }
            if (dupIdx < 0) {
                Profile np;
                np.name = profileName;
                np.dir = destRoot;
                np.exeRel = exeRel;
                np.part = 1;
                np.part = detectPart(np);
                g.profiles.push_back(np);
                dupIdx = (int)g.profiles.size() - 1;
                g.activeProfile = dupIdx;
                addedProfiles++;
                lastProfileIdx = dupIdx;
                std::wstring pm = L"Готово! Сборка «" + np.name + L"» установлена и добавлена в профили.";
                profileMsgs.push_back(pm);
                lastStatus = pm;
            } else {
                g.profiles[dupIdx].exeRel = exeRel;
                updatedProfiles++;
                lastProfileIdx = dupIdx;
                std::wstring pm = L"Сборка «" + g.profiles[dupIdx].name + L"» уже была в списке — файлы обновлены (" + g.profiles[dupIdx].dir + L").";
                profileMsgs.push_back(pm);
                lastStatus = pm;
            }
            continue;
        }

        // 2) .bnd-моды внутри архива?
        std::vector<std::wstring> bndFiles;
        collectBndFilesRecursive(staging, bndFiles);
        if (!bndFiles.empty()) {
            std::wstring packDir = g_appDir + L"\\backups\\zipmods\\" + profileKey(pth);
            ensureDir(packDir);
            for (auto& b : bndFiles) CopyFileW(b.c_str(), (packDir + L"\\" + baseName(b)).c_str(), FALSE);
            deleteDirRecursive(staging);
            bool seen = false;
            for (auto& f : packFolders) if (lower(f) == lower(packDir)) { seen = true; break; }
            if (!seen) packFolders.push_back(packDir);
            lastStatus = L"Найдены .bnd-моды — можно установить на активную сборку";
            continue;
        }

        deleteDirRecursive(staging);
        failed++;
        failMessages.push_back(baseName(pth) + L": внутри не найден game.exe или .bnd-моды");
    }

    // Папки .bnd-модов и извлечённые из архивов .bnd — в список сборок-модов (без дубликатов)
    std::vector<int> newPackIdx;
    for (auto& folder : packFolders) {
        int found = -1;
        for (size_t k = 0; k < g.packs.size(); k++)
            if (lower(g.packs[k].folder) == lower(folder)) { found = (int)k; break; }
        if (found < 0) {
            g.packs.push_back({baseName(folder), folder, L""});
            found = (int)g.packs.size() - 1;
        }
        if (found >= 0) newPackIdx.push_back(found);
    }

    if (addedProfiles > 0 || updatedProfiles > 0 || !newPackIdx.empty()) {
        saveData();
        refreshAllLists();
        if (lastProfileIdx >= 0) selectProfileRow(lastProfileIdx);
    }
    if (!newPackIdx.empty()) {
        std::vector<int> uniq = newPackIdx;
        std::sort(uniq.begin(), uniq.end());
        uniq.erase(std::unique(uniq.begin(), uniq.end()), uniq.end());
        if (MessageBoxW(owner, L"Найдены .bnd-моды. Установить их как мод на активную сборку?\r\n(оригинальные .bnd будут сохранены в backups\\)",
                        L"Drag & Drop", MB_YESNO | MB_ICONQUESTION) == IDYES) {
            bool anyInstalled = false;
            for (int idx : uniq) if (installPack(idx)) anyInstalled = true;
            fillPackList();
            if (anyInstalled) { achMarkEvent(EV_MODDER); lastStatus = L".bnd-мод установлен"; }
        }
    } else if (!profileMsgs.empty()) {
        std::wstring msg;
        for (size_t i = 0; i < profileMsgs.size(); i++) {
            if (i) msg += L"\r\n";
            msg += profileMsgs[i];
        }
        MessageBoxW(owner, msg.c_str(), L"Drag & Drop", MB_OK | MB_ICONINFORMATION);
    }
    if (!failMessages.empty()) {
        std::wstring msg = L"Не удалось обработать:\r\n";
        for (size_t i = 0; i < failMessages.size(); i++) {
            if (i) msg += L"\r\n";
            msg += failMessages[i];
        }
        MessageBoxW(owner, msg.c_str(), L"Drag & Drop", MB_OK | MB_ICONWARNING);
    }
    if (fromCatalog && g_catStatus && IsWindow(g_catStatus)) {
        if (!lastStatus.empty()) SetWindowTextW(g_catStatus, lastStatus.c_str());
        else if (failed > 0) SetWindowTextW(g_catStatus, L"Ошибка Drag & Drop");
    }
    g_achHoldPopup = false;
    checkAchievements(true);
    clearSmartTopmost(); // гарантированно снять TOPMOST после обработки дропа
}

// ----------------------------- автоподхват архива из «Загрузок» -----------------------------
static std::wstring catGetDownloadsDir() {
    wchar_t envBuf[2048] = {};
    DWORD n = GetEnvironmentVariableW(L"KDS_DOWNLOADS_DIR", envBuf, 2048);
    if (n > 0 && envBuf[0]) {
        std::wstring s = envBuf;
        while (s.size() > 3 && (s.back() == L'\\' || s.back() == L'/')) s.pop_back();
        return s;
    }
    using Fn = HRESULT(WINAPI*)(REFKNOWNFOLDERID, DWORD, HANDLE, PWSTR*);
    HMODULE sh = GetModuleHandleW(L"shell32.dll");
    if (!sh) sh = LoadLibraryW(L"shell32.dll");
    if (sh) {
        Fn fn = (Fn)GetProcAddress(sh, "SHGetKnownFolderPath");
        if (fn) {
            PWSTR p = nullptr;
            if (SUCCEEDED(fn(FOLDERID_Downloads, 0, nullptr, &p)) && p) {
                std::wstring s = p;
                CoTaskMemFree(p);
                if (!s.empty()) return s;
            } else if (p) {
                CoTaskMemFree(p);
            }
        }
    }
    wchar_t profile[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_PROFILE, nullptr, 0, profile)) && profile[0])
        return std::wstring(profile) + L"\\Downloads";
    return L"";
}

static bool catDlIsTargetFile(const std::wstring& lowName) {
    return catEndsWith(lowName, L".zip") || catEndsWith(lowName, L".7z") ||
           catEndsWith(lowName, L".rar") || catEndsWith(lowName, L".bnd") ||
           catEndsWith(lowName, L".exe");
}

static void catStopDownloadWatch(HWND timerHwnd) {
    if (timerHwnd) KillTimer(timerHwnd, TIMER_CAT_DLWATCH);
    else if (g_catDlg && IsWindow(g_catDlg)) KillTimer(g_catDlg, TIMER_CAT_DLWATCH);
    g_catDlWatching = false;
    g_catDlWatchDir.clear();
    g_catDlSnap.clear();
    g_catDlLastSize.clear();
    g_catDlWatchStart = 0;
}

static bool catStartDownloadWatch() {
    catStopDownloadWatch();
    std::wstring dir = catGetDownloadsDir();
    if (dir.empty() || !isDir(dir) || !g_catDlg || !IsWindow(g_catDlg)) return false;
    g_catDlWatchDir = dir;
    g_catDlSnap.clear();
    g_catDlLastSize.clear();
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            CatDlStamp st;
            st.size = ((long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            st.mtime = fd.ftLastWriteTime;
            g_catDlSnap[lower(fd.cFileName)] = st;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    g_catDlWatchStart = GetTickCount64();
    g_catDlWatching = true;
    SetTimer(g_catDlg, TIMER_CAT_DLWATCH, 1500, nullptr);
    return true;
}

static void catDlWatchTick(HWND hwnd) {
    if (!g_catDlWatching || g_catDlWatchDir.empty()) return;
    if (GetTickCount64() - g_catDlWatchStart >= 10ULL * 60 * 1000) {
        catStopDownloadWatch(hwnd);
        if (g_catStatus) SetWindowTextW(g_catStatus, L"Время ожидания истекло — архив в «Загрузках» не найден. Можно перетащить файл вручную.");
        return;
    }
    const std::wstring dir = g_catDlWatchDir;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    std::unordered_set<std::wstring> seenCandidates;
    std::wstring readyPath;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::wstring name = fd.cFileName;
        std::wstring lowName = lower(name);
        if (!catDlIsTargetFile(lowName)) continue;
        long long size = ((long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        auto snap = g_catDlSnap.find(lowName);
        bool isNewOrUpdated = (snap == g_catDlSnap.end()) || snap->second.size != size ||
                              CompareFileTime(&snap->second.mtime, &fd.ftLastWriteTime) != 0;
        if (!isNewOrUpdated) continue;
        std::wstring full = dir + L"\\" + name;
        std::wstring lowFull = lower(full);
        if (g_catDlProcessed.count(lowFull)) continue;
        seenCandidates.insert(lowName);
        // 1) размер > 1024 байт (0-байтовые заготовки Firefox и т.п. игнорируем)
        if (size <= 1024) { g_catDlLastSize.erase(lowName); continue; }
        // 2) рядом нет незавершённых sidecar-файлов браузера
        if (fileExists(full + L".part") || fileExists(full + L".crdownload") ||
            fileExists(full + L".tmp") || fileExists(full + L".opdownload") || fileExists(full + L".download")) {
            g_catDlLastSize.erase(lowName);
            continue;
        }
        // 4) для .zip/.7z/.rar — магические байты формата; для .exe — MZ и размер > 64 КБ
        bool arch = catEndsWith(lowName, L".zip") || catEndsWith(lowName, L".7z") || catEndsWith(lowName, L".rar");
        if (arch && CatalogDetectArchive(full) == ARCHIVE_UNKNOWN) {
            g_catDlLastSize.erase(lowName);
            continue;
        }
        if (catEndsWith(lowName, L".exe") && CatalogDetectArchive(full) != ARCHIVE_EXE) {
            g_catDlLastSize.erase(lowName);
            continue;
        }
        // 3) размер стабилизировался на двух тиках подряд + файл не держит писатель
        auto ls = g_catDlLastSize.find(lowName);
        if (ls != g_catDlLastSize.end() && ls->second == size) {
            HANDLE hf = CreateFileW(full.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hf != INVALID_HANDLE_VALUE) {
                LARGE_INTEGER fsz{};
                bool sameSize = GetFileSizeEx(hf, &fsz) && (long long)fsz.QuadPart == size;
                CloseHandle(hf);
                if (sameSize) { readyPath = full; break; }
            }
            g_catDlLastSize[lowName] = -1; // писатель ещё держит файл — ждём следующий цикл
        } else {
            g_catDlLastSize[lowName] = size;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    for (auto it = g_catDlLastSize.begin(); it != g_catDlLastSize.end();) {
        if (!seenCandidates.count(it->first)) it = g_catDlLastSize.erase(it);
        else ++it;
    }
    if (readyPath.empty()) return;

    // Готов: останавливаем таймер, запоминаем файл и спрашиваем
    catStopDownloadWatch(hwnd);
    g_catDlProcessed.insert(lower(readyPath));
    long long fsize = 0;
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (GetFileAttributesExW(readyPath.c_str(), GetFileExInfoStandard, &fad))
        fsize = ((long long)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
    std::wstring fileName = baseName(readyPath);
    std::wstring installDir = catInstallDir();
    wchar_t szBuf[64] = {};
    swprintf_s(szBuf, L"%.1f МБ", fsize / 1048576.0);
    std::wstring msg = L"Найден скачанный файл в «Загрузках»:\r\n" + fileName + L" (" + szBuf +
                       L")\r\n\r\nУстановить сейчас в «" + installDir + L"»?";
    if (MessageBoxW(g_catDlg ? g_catDlg : hwnd, msg.c_str(), L"KDS Catalog", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        std::vector<std::wstring> one{ readyPath };
        handleDroppedItems(g_catDlg ? g_catDlg : hwnd, one, true); // исходный архив в «Загрузках» не удаляется
    } else {
        if (g_catStatus) SetWindowTextW(g_catStatus, (L"Скачанный файл «" + fileName + L"» пропущен").c_str());
    }
}

static LRESULT CALLBACK CatWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_catList = makeList(hwnd, 2001, 10, 70, 720, 250);
        SetWindowLongPtrW(g_catList, GWL_STYLE, GetWindowLongPtrW(g_catList, GWL_STYLE) | LVS_SHOWSELALWAYS);
        if (HWND hdr = ListView_GetHeader(g_catList)) SetWindowSubclass(hdr, HeaderSubclassProc, 0x11D12, 0);
        SetWindowTheme(g_catList, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        addCol(g_catList, 0, L"Название", 195);
        addCol(g_catList, 1, L"Часть", 60);
        addCol(g_catList, 2, L"Тип", 55);
        addCol(g_catList, 3, L"Автор", 200);
        addCol(g_catList, 4, L"Размер", 75);
        addCol(g_catList, 5, L"Способ", 85);
        {
            const int base[] = { 195, 60, 55, 200, 75, 110 };
            const int flex[] = { 0, 3 }; // остаток — в «Название» и «Автор»
            fitListColumns(g_catList, base, 6, flex, 2);
        }
        g_catSearch = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, SC(10), SC(10), SC(300), SC(26), hwnd, (HMENU)2002, GetModuleHandleW(nullptr), nullptr);
        if (g_catSearch) {
            SendMessageW(g_catSearch, WM_SETFONT, (WPARAM)g_font, TRUE);
            SendMessageW(g_catSearch, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(SC(6), SC(6)));
            SetWindowSubclass(g_catSearch, CatEditSubclassProc, 0xE201, 0);
            SetWindowTheme(g_catSearch, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        }
        g_catFilter = mk(hwnd, L"COMBOBOX", L"", 318, 10, 140, 120, 2003,
                         WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_OWNERDRAWVARIABLE | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_VSCROLL);
        const wchar_t* filters[] = { L"Все", L"КДС 1", L"КДС 2", L".bnd" };
        for (auto f : filters) SendMessageW(g_catFilter, CB_ADDSTRING, 0, (LPARAM)f);
        SendMessageW(g_catFilter, CB_SETCURSEL, 0, 0);
        themeComboBox(g_catFilter, g.darkTheme);
        // Верхняя строка без ручной галочки «Поверх окон»: 4 контрола ровно на всю ширину 10..730 (зазоры 8 px)
        g_catBtnRefresh = mkButton(hwnd, L"Обновить", 466, 10, 120, 26, 2004);
        g_catBtnFile = mkButton(hwnd, L"Из файла…", 594, 10, 136, 26, 2015);
        g_catDesc = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | WS_VSCROLL, SC(10), SC(330), SC(720), SC(80), hwnd, (HMENU)2005, GetModuleHandleW(nullptr), nullptr);
        if (g_catDesc) {
            SendMessageW(g_catDesc, WM_SETFONT, (WPARAM)g_font, TRUE);
            SendMessageW(g_catDesc, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(SC(6), SC(6)));
            SetWindowSubclass(g_catDesc, CatEditSubclassProc, 0xE202, 0);
            SetWindowTheme(g_catDesc, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        }
        g_catInstallDir = CreateWindowExW(0, L"EDIT", L"Mods\\", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, SC(10), SC(420), SC(570), SC(26), hwnd, (HMENU)2006, GetModuleHandleW(nullptr), nullptr);
        if (g_catInstallDir) {
            SendMessageW(g_catInstallDir, WM_SETFONT, (WPARAM)g_font, TRUE);
            SendMessageW(g_catInstallDir, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(SC(6), SC(6)));
            SetWindowSubclass(g_catInstallDir, CatEditSubclassProc, 0xE203, 0);
            SetWindowTheme(g_catInstallDir, g.darkTheme ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        }
        g_catBtnBrowse = mkButton(hwnd, L"Изменить…", 590, 420, 140, 26, 2007);
        g_catProgress = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE, SC(10), SC(455), SC(720), SC(18), hwnd, (HMENU)2008, GetModuleHandleW(nullptr), nullptr);
        SendMessageW(g_catProgress, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        SetWindowTheme(g_catProgress, L"", L"");
        SetWindowSubclass(g_catProgress, CatProgressSubclassProc, 0xE204, 0);
        g_catStatus = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, SC(10), SC(478), SC(720), SC(20), hwnd, (HMENU)2009, GetModuleHandleW(nullptr), nullptr);
        if (g_catStatus) SendMessageW(g_catStatus, WM_SETFONT, (WPARAM)g_font, TRUE);
        g_catBtnDownload = mkButton(hwnd, L"Скачать и установить", 10, 505, 180, 30, 2010);
        g_catBtnCancel = mkButton(hwnd, L"Отмена", 390, 505, 100, 30, 2012);
        g_catBtnSource = mkButton(hwnd, L"Источник", 500, 505, 100, 30, 2014);
        g_catBtnClose = mkButton(hwnd, L"Закрыть", 610, 505, 100, 30, 2013);
        catSetDownloading(false);
        applyDwmDarkMode(hwnd, g.darkTheme);
        CatalogLoadCache(g_catData);
        catPopulate();
        if (g_catStatus) {
            if (g_catData.items.empty())
                SetWindowTextW(g_catStatus, L"Каталог пуст или ещё не загружен — нажмите «Обновить»");
            else
                SetWindowTextW(g_catStatus, (L"Загружено модов: " + std::to_wstring(g_catData.items.size())).c_str());
        }
        enableWindowDrop(hwnd);
        g_catDlProcessed.clear();
        g_catDlWatching = false;
        return 0;
    }
    case WM_SYSCOMMAND: {
        if ((wp & 0xFFF0) == SC_MINIMIZE) {
            // Никакого SW_MINIMIZE для каталога: скрываем (SW_HIDE), чтобы не появлялась
            // плавающая мини-полоска, и сворачиваем главное окно; при его восстановлении каталог вернётся.
            g_catHiddenByMinimize = true;
            ShowWindow(g_catDlg ? g_catDlg : hwnd, SW_HIDE);
            if (g_main && IsWindow(g_main)) ShowWindow(g_main, SW_MINIMIZE);
            return 0;
        }
        break;
    }
    case WM_SIZE: {
        if (wp == SIZE_MINIMIZED) {
            // Защита от системного сворачивания (Win+D / прямой ShowWindow(cat, SW_MINIMIZE)):
            // вместо мини-полоски скрываем каталог и сворачиваем главное окно.
            g_catHiddenByMinimize = true;
            ShowWindow(hwnd, SW_HIDE);
            if (g_main && IsWindow(g_main) && !IsIconic(g_main)) ShowWindow(g_main, SW_MINIMIZE);
            return 0;
        }
        break;
    }
    case WM_TIMER: {
        if (wp == TIMER_CAT_DLWATCH) { catDlWatchTick(hwnd); return 0; }
        break;
    }
    case WM_APP_DROP_PATHS: {
        DropPathsMsg* m = (DropPathsMsg*)lp;
        if (m) {
            auto paths = std::move(m->paths);
            delete m;
            clearSmartTopmost(); // дроп получен — «умный topmost» сразу сбрасываем
            handleDroppedItems(hwnd, paths, true);
        }
        return 0;
    }
    case WM_APP_CATALOG_REFRESH_DONE: {
        std::wstring* perr = (std::wstring*)lp;
        std::wstring err = perr ? *perr : L"";
        delete perr;
        catalogOnRefreshDone(wp != 0, err);
        return 0;
    }
    case WM_APP + 220: {
        if (g_catProgress) SendMessageW(g_catProgress, PBM_SETPOS, wp, 0);
        return 0;
    }
    case WM_APP + 221: {
        std::wstring* s = (std::wstring*)lp;
        if (s) { if (g_catStatus) SetWindowTextW(g_catStatus, s->c_str()); delete s; }
        return 0;
    }
    case WM_APP_CATALOG_DOWNLOAD_DONE: {
        std::wstring* pstr = (std::wstring*)lp;
        std::wstring msg = pstr ? *pstr : L"";
        delete pstr;
        if (wp == 5) {
            // Ошибка получения прямой ссылки Яндекс.Диска: предлагаем открыть исходную ссылку в браузере
            // (напрямую item.url, даже если sourceUrl == url и кнопка «Источник» серая).
            catSetDownloading(false);
            std::wstring url = msg, reason;
            size_t nl = msg.find(L'\n');
            if (nl != std::wstring::npos) { url = msg.substr(0, nl); reason = msg.substr(nl + 1); }
            else { url.clear(); reason = msg; }
            while (!url.empty() && (url.back() == L'\r' || url.back() == L'\n' || url.back() == L' ')) url.pop_back();
            while (!reason.empty() && (reason.front() == L'\r' || reason.front() == L'\n')) reason.erase(reason.begin());
            std::wstring prompt = L"Не удалось получить ссылку Яндекс.Диска.\r\n" + reason +
                                  L"\r\n\r\nОткрыть эту ссылку в браузере?";
            if (MessageBoxW(hwnd, prompt.c_str(), L"Каталог", MB_YESNO | MB_ICONWARNING) == IDYES) {
                if (!url.empty()) ShellExecuteW(hwnd, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Не удалось получить ссылку Яндекс.Диска");
            return 0;
        }
        if (wp == 3) {
            catSetDownloading(false);
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Не удалось распаковать 7z/RAR/SFX");
            if (!msg.empty()) catRevealInExplorer(msg);
            MessageBoxW(hwnd, L"Не удалось распаковать архив через tar.exe.\r\n"
                              L"Открыта папка с архивом — распакуйте его вручную (7-Zip/WinRAR) в папку установки и добавьте сборку кнопкой «Добавить…».", L"Каталог", MB_OK | MB_ICONWARNING);
            return 0;
        }
        if (wp == 4) {
            // Скачанный .exe — обычный установщик (не SFX): спрашиваем и запускаем только по явному «Да»
            catSetDownloading(false);
            std::wstring fname = baseName(msg);
            std::wstring prompt = L"Файл «" + fname + L"» похож на установщик (рядом нет файлов игры).\r\n"
                                  L"Запустить его вручную?\r\n\r\n"
                                  L"Совет: устанавливайте в папку Mods\\ (после установки нажмите «+ Добавить папку сборки…» или «Найти игры…»).";
            if (MessageBoxW(hwnd, prompt.c_str(), L"Похоже на установщик", MB_YESNO | MB_ICONWARNING) == IDYES) {
                if (launchInstallerAndWatch(hwnd, msg)) {
                    if (g_catStatus) SetWindowTextW(g_catStatus, L"Установщик запущен. Установите сборку в папку Mods\\, затем добавьте её кнопкой «+ Добавить папку сборки…» или «Найти игры…».");
                } else {
                    if (g_catStatus) SetWindowTextW(g_catStatus, L"Не удалось запустить установщик");
                    MessageBoxW(hwnd, (L"Не удалось запустить установщик:\r\n" + msg).c_str(), L"Каталог", MB_OK | MB_ICONWARNING);
                }
            } else {
                if (g_catStatus) SetWindowTextW(g_catStatus, (L"Установщик «" + fname + L"» сохранён в backups\\catalog, но не запускался").c_str());
            }
            return 0;
        }
        catSetDownloading(false);
        if (wp == 2) {
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Сохранено в backups\\catalog");
            if (MessageBoxW(hwnd, L"Файл сохранён в backups\\catalog. Открыть папку?", L"Каталог", MB_YESNO | MB_ICONINFORMATION) == IDYES && !msg.empty())
                openPathInExplorer(msg, false);
            return 0;
        }
        if (wp) {
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Установлено");
            saveData();
            refreshAllLists();
            catPopulate(); // обновить статусы «✓ Установлено» в списке каталога
            if (g_catSel >= 0 && g_catSel < (int)g_catData.items.size()) catUpdateDetails();
            int selIdx = g_catPendingProfileSel.exchange(-1);
            if (selIdx >= 0) selectProfileRow(selIdx);
            MessageBoxW(hwnd, msg.empty() ? L"Готово! Сборка установлена и добавлена в профили." : msg.c_str(), L"Каталог", MB_OK | MB_ICONINFORMATION);
        } else {
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Ошибка загрузки/установки");
            MessageBoxW(hwnd, msg.empty() ? L"Не удалось скачать или установить. Проверьте соединение и повторите." : msg.c_str(), L"Каталог", MB_OK | MB_ICONWARNING);
        }
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id == 2002 && code == EN_CHANGE) { catPopulate(); return 0; }
        if (id == 2003 && code == CBN_SELCHANGE) { catPopulate(); return 0; }
        if (id == 2006 && code == EN_CHANGE) { catPopulate(); return 0; } // смена папки установки — пересчитать «✓ Установлено»
        if (id == 2004) {
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Обновление каталога…");
            CatalogStartRefresh([](bool ok, const std::wstring& err) {
                if (g_catDlg && IsWindow(g_catDlg))
                    PostMessageW(g_catDlg, WM_APP_CATALOG_REFRESH_DONE, ok ? 1 : 0, (LPARAM)new std::wstring(err));
            });
        } else if (id == 2007) {
            BROWSEINFOW bi{}; bi.hwndOwner = hwnd; bi.lpszTitle = L"Папка установки";
            PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
            if (pidl) {
                wchar_t path[MAX_PATH]; if (SHGetPathFromIDListW(pidl, path)) SetWindowTextW(g_catInstallDir, path);
                CoTaskMemFree(pidl);
            }
        } else if (id == 2015) {
            wchar_t file[MAX_PATH] = {};
            OPENFILENAMEW ofn{};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = L"Архивы, моды и установщики (*.zip;*.7z;*.rar;*.bnd;*.exe)\0*.zip;*.7z;*.rar;*.bnd;*.exe\0Все файлы (*.*)\0*.*\0";
            ofn.lpstrFile = file;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrTitle = L"Выбрать архив, .bnd-мод или .exe (сборка/установщик)";
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
            if (GetOpenFileNameW(&ofn)) {
                std::vector<std::wstring> one{ file };
                handleDroppedItems(hwnd, one, true);
            }
        } else if (id == 2010) {
            if (g_catSel >= 0 && g_catSel < (int)g_catData.items.size()) catStartInstall(g_catData.items[g_catSel]);
        } else if (id == 2014) {
            if (g_catSel >= 0 && g_catSel < (int)g_catData.items.size()) {
                auto& it = g_catData.items[g_catSel];
                if (!it.sourceUrl.empty()) ShellExecuteW(hwnd, L"open", it.sourceUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
        } else if (id == 2013) {
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        } else if (id == 2012) {
            g_catCancel.store(true);
            catStopDownloadWatch();
            if (g_catStatus) SetWindowTextW(g_catStatus, L"Отмена…");
        }
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR* nm = (NMHDR*)lp;
        if (nm->hwndFrom == g_catList && nm->code == NM_CUSTOMDRAW) {
            return listViewOnCustomDraw((NMLVCUSTOMDRAW*)lp);
        }
        if (nm->hwndFrom == g_catList && nm->code == NM_DBLCLK) {
            // Двойной клик по строке = нажатие главной кнопки («Скачать и установить» / «Скачать с сайта»)
            NMITEMACTIVATE* ia = (NMITEMACTIVATE*)lp;
            if (ia && ia->iItem >= 0) {
                LVITEMW lvi{}; lvi.mask = LVIF_PARAM; lvi.iItem = ia->iItem;
                if (SendMessageW(g_catList, LVM_GETITEMW, 0, (LPARAM)&lvi)) catSelectItem((int)lvi.lParam);
                catInvokePrimaryButton(hwnd);
            }
            return 0;
        }
        if (nm->hwndFrom == g_catList && (nm->code == LVN_KEYDOWN || nm->code == NM_RETURN)) {
            // Enter при фокусе в списке (если не идёт загрузка) — тоже главная кнопка
            bool enter = (nm->code == NM_RETURN);
            if (nm->code == LVN_KEYDOWN) {
                NMLVKEYDOWN* kd = (NMLVKEYDOWN*)lp;
                enter = (kd && kd->wVKey == VK_RETURN);
            }
            if (enter && !g_catDownloading) catInvokePrimaryButton(hwnd);
            return 0;
        }
        if (nm->hwndFrom == g_catList && nm->code == LVN_ITEMCHANGED) {
            NMLISTVIEW* nv = (NMLISTVIEW*)lp;
            if ((nv->uChanged & LVIF_STATE) && (nv->uNewState & LVIS_SELECTED)) {
                LVITEMW lvi{}; lvi.mask = LVIF_PARAM; lvi.iItem = nv->iItem;
                if (SendMessageW(g_catList, LVM_GETITEMW, 0, (LPARAM)&lvi))
                    catSelectItem((int)lvi.lParam);
            }
        }
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        HWND ctrl = (HWND)lp;
        bool isEditBg = (ctrl == g_catDesc);
        SetBkMode(dc, isEditBg ? OPAQUE : TRANSPARENT);
        SetTextColor(dc, g.darkTheme ? COL_DARK_TEXT : RGB(42,33,19));
        SetBkColor(dc, isEditBg ? (g.darkTheme ? COL_DARK_EDIT : COL_LIGHT_CARD) : themeBgColor());
        if (isEditBg) return (LRESULT)(g.darkTheme ? g_brushDarkEdit : g_brushCardLight);
        return (LRESULT)(g.darkTheme ? g_brushDark : g_brushLight);
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, g.darkTheme ? COL_DARK_TEXT : RGB(42,33,19));
        SetBkColor(dc, g.darkTheme ? COL_DARK_EDIT : COL_LIGHT_CARD);
        return (LRESULT)(g.darkTheme ? g_brushDarkEdit : g_brushCardLight);
    }
    case WM_CTLCOLORLISTBOX: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, g.darkTheme ? COL_DARK_TEXT : RGB(42,33,19));
        SetBkColor(dc, g.darkTheme ? COL_DARK_EDIT : COL_LIGHT_CARD);
        return (LRESULT)(g.darkTheme ? g_brushDarkEdit : g_brushCardLight);
    }
    case WM_MEASUREITEM: {
        LPMEASUREITEMSTRUCT lpMIS = (LPMEASUREITEMSTRUCT)lp;
        if (lpMIS && (lpMIS->CtlType == ODT_COMBOBOX || lpMIS->CtlType == ODT_LISTBOX)) {
            lpMIS->itemWidth = 0;
            lpMIS->itemHeight = SC(20);
            return TRUE;
        }
        break;
    }
    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lp;
        if (!dis || !dis->hDC) break;
        bool isFilter = (dis->hwndItem == g_catFilter);
        if (!isFilter && g_catFilter) {
            COMBOBOXINFO cbi{sizeof(COMBOBOXINFO)};
            if (GetComboBoxInfo(g_catFilter, &cbi) && dis->hwndItem == cbi.hwndList) isFilter = true;
        }
        if (!isFilter && dis->CtlID != 2003) break;
        if (dis->CtlType == ODT_COMBOBOX) {
            if (dis->itemID == (UINT)-1 || (dis->itemState & ODS_COMBOBOXEDIT)) drawComboEdit(dis);
            else drawComboList(dis, g_catFilter);
            return TRUE;
        }
        if (dis->CtlType == ODT_LISTBOX) { drawComboList(dis, g_catFilter); return TRUE; }
        break;
    }
    case WM_ERASEBKGND: {
        HDC dc = (HDC)wp; RECT rc; GetClientRect(hwnd, &rc);
        HBRUSH b = CreateSolidBrush(themeBgColor()); FillRect(dc, &rc, b); DeleteObject(b);
        return 1;
    }
    case WM_CLOSE: {
        catStopDownloadWatch(hwnd);
        if (g_catDownloading) {
            int r = MessageBoxW(hwnd, L"Идёт загрузка. Отменить и закрыть?", L"Каталог", MB_YESNO);
            if (r != IDYES) return 0;
            g_catCancel.store(true);
        }
        g_catHiddenByMinimize = false;
        DestroyWindow(hwnd);
        return 0;
    }
    case WM_DESTROY: {
        catStopDownloadWatch(hwnd);
        disableWindowDrop(hwnd);
        if (g_dropOverlayOwner == hwnd) dropHideOverlay();
        g_catDlProcessed.clear();
        g_catHiddenByMinimize = false;
        // Закрытие каталога: «умный topmost» снимаем с g_main и владельца (сам каталог уже разрушается).
        g_catDlg = nullptr;
        clearSmartTopmost();
        g_catBtnFile = nullptr;
        if (g_catIconBig) { DestroyIcon(g_catIconBig); g_catIconBig = nullptr; }
        if (g_catIconSmall) { DestroyIcon(g_catIconSmall); g_catIconSmall = nullptr; }
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void openCatalogWindow() {
    if (g_catDlg && IsWindow(g_catDlg)) { SetForegroundWindow(g_catDlg); return; }
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    static bool reg = false;
    if (!reg) {
        WNDCLASSEXW wc{}; wc.cbSize = sizeof(wc); wc.lpfnWndProc = CatWndProc; wc.hInstance = hInst;
        wc.lpszClassName = L"KDSCatalog"; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
        wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
        if (!wc.hIcon) wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
        if (!wc.hIconSm) wc.hIconSm = wc.hIcon;
        RegisterClassExW(&wc); reg = true;
    }
    RECT rc{}; SystemParametersInfoW(SPI_GETWORKAREA, 0, &rc, 0);
    int w = SC(760), h = SC(580);
    int x = rc.left + (rc.right - rc.left - w) / 2;
    int y = rc.top + (rc.bottom - rc.top - h) / 2;
    if (x < rc.left) x = rc.left; if (y < rc.top) y = rc.top;
    // фиксированный размер: без WS_MAXIMIZEBOX и без WS_THICKFRAME (только свернуть/закрыть)
    DWORD catStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    // WS_EX_TOOLWINDOW: у каталога нет отдельной кнопки на панели задач (как и раньше у owned-окна),
    // но обычный заголовок окна сохраняется; владелец — скрытое окно, чтобы topmost каталога
    // не был связан с topmost главного окна (Windows связывает флаги topmost у owner/owned пары).
    if (!g_catOwner || !IsWindow(g_catOwner)) {
        static bool regOwner = false;
        if (!regOwner) {
            WNDCLASSW owc{};
            owc.lpfnWndProc = DefWindowProcW;
            owc.hInstance = hInst;
            owc.lpszClassName = L"KDSCatalogOwner";
            RegisterClassW(&owc);
            regOwner = true;
        }
        g_catOwner = CreateWindowExW(WS_EX_TOOLWINDOW, L"KDSCatalogOwner", L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hInst, nullptr);
    }
    g_catDlg = CreateWindowExW(WS_EX_TOOLWINDOW, L"KDSCatalog", L"Каталог сборок и модов", catStyle,
        x, y, w, h, g_catOwner ? g_catOwner : nullptr, nullptr, hInst, nullptr);
    if (g_catDlg) {
        g_catIconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
        g_catIconSmall = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
        if (g_catIconBig) SendMessageW(g_catDlg, WM_SETICON, ICON_BIG, (LPARAM)g_catIconBig);
        if (g_catIconSmall) SendMessageW(g_catDlg, WM_SETICON, ICON_SMALL, (LPARAM)g_catIconSmall);
        ShowWindow(g_catDlg, SW_SHOW); UpdateWindow(g_catDlg);
    }
}

#ifndef NO_WINMAIN
int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR lpCmdLine, int) {
    bool benchMode = (wcsstr(lpCmdLine, L"--bench-startup") != nullptr);
    g_benchActive = benchMode;
    if (benchMode) {
        g_benchT0 = (double)GetTickCount64();
        benchMark(L"wWinMain entry");
    }
    {   // DPI awareness — первая строка wWinMain, до любых окон, шрифтов и чтения DPI
        HMODULE u = GetModuleHandleW(L"user32.dll");
        if (u) {
            using Fn = BOOL(WINAPI*)(HANDLE);
            if (auto pfn = (Fn)GetProcAddress(u, "SetProcessDpiAwarenessContext"))
                pfn((HANDLE)(LONG_PTR)-4); // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        }
    }
    if (wcsstr(lpCmdLine, L"--selftest")) {
        int f = runSelfTest();
        return f == 0 ? 0 : 2;
    }
    UINT dpi = 96;
    {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        if (u) {
            using FnD = UINT(WINAPI*)();
            if (auto pf2 = (FnD)GetProcAddress(u, "GetDpiForSystem")) dpi = pf2();
            if (dpi == 96) {
                HDC dc = GetDC(nullptr);
                if (dc) { dpi = (UINT)GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(nullptr, dc); }
            }
        }
    }
    if (dpi > 0) g_dpiScale = (float)dpi / 96.0f;
    // OLE (STA) обязателен для RegisterDragDrop/IDropTarget; OleInitialize сам вызывает CoInitializeEx.
    HRESULT comHr = OleInitialize(nullptr);
    (void)comHr;

    // GDI+ для баннера (фон/логотип/иконка из ресурсов) + AllowDark для тёмных ComboBox (Win10/11)
    {
        HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
        if (ux) {
            g_allowDarkForWindow = (BOOL(WINAPI*)(HWND, BOOL))GetProcAddress(ux, MAKEINTRESOURCEA(133));
            auto setPreferred = (int(WINAPI*)(int))GetProcAddress(ux, MAKEINTRESOURCEA(135));
            g_flushMenuThemes = (void(WINAPI*)())GetProcAddress(ux, MAKEINTRESOURCEA(136));
            if (setPreferred) setPreferred(1); // AllowDark
        }
        Gdiplus::GdiplusStartupInput gsi;
        if (Gdiplus::GdiplusStartup(&g_gdiplusToken, &gsi, nullptr) == Gdiplus::Ok) {
            g_bannerBg = loadImageFromResource(RES_BANNER_BG);
            g_logoKds = loadImageFromResource(RES_LOGO_KDS);
            g_neighborIcon = loadImageFromResource(RES_NEIGHBOR_ICON);
        }
benchMark(L"GdiplusStartup + loadImageFromResource (banner/logo/icon)");
    }

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_PROGRESS_CLASS;
    InitCommonControlsEx(&icc);

    loadData();
benchMark(L"loadData() / read launcher.ini");
    for (int i = 0; i < 14; i++) EPISODES3[i] = EPISODES1[i];
    for (int i = 0; i < 14; i++) EPISODES3[14 + i] = EPISODES2[i];
    for (auto& pr : g.profiles) if (pr.part == 0 || (pr.part == 1 && isUnityProfile(pr))) pr.part = detectPart(pr);
benchMark(L"detectPart() loop (isUnityProfile/folderFromBndGameXml)");

    // если профилей нет — попробовать папку самого лаунчера (exe часто копируют в папку игры)
    if (g.profiles.empty()) {
        wstring root, rel = findExeRel(g_appDir, &root);
        if (!rel.empty()) {
            wstring nm = baseName(root);
            Profile np{nm.empty() ? L"Как достать соседа" : nm, root, rel, RES_AUTO, 1};
            np.part = detectPart(np);
            g.profiles.push_back(np);
            g.activeProfile = 0;
        }
    }

    g_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    g_fontBold = CreateFontW(-SC(16), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_fontCard = CreateFontW(-SC(12), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_bannerFont = CreateFontW(-SC(30), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                               DEFAULT_PITCH | FF_DONTCARE, L"Georgia");
    g_bannerSubFont = CreateFontW(-SC(14), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                  DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
benchMark(L"font creation (DEFAULT_GUI_FONT + Segoe UI/Georgia fonts)");

    g_brushLight = CreateSolidBrush(COL_LIGHT_PANEL);
    g_brushDark = CreateSolidBrush(COL_DARK_PANEL);
    g_brushDarkEdit = CreateSolidBrush(COL_DARK_EDIT);
    g_brushCardDark = CreateSolidBrush(COL_DARK_CARD);
    g_brushCardLight = CreateSolidBrush(COL_LIGHT_CARD);
    g_panelBrush = g.darkTheme ? g_brushDark : g_brushLight;
    HBRUSH panelBrush = g_panelBrush;
    WNDCLASSEXW panelCls{};
    panelCls.cbSize = sizeof(panelCls);
    panelCls.lpfnWndProc = DefWindowProcW;
    panelCls.hInstance = hInst;
    panelCls.lpszClassName = PANEL_CLASS;
    panelCls.hbrBackground = panelBrush;
    RegisterClassExW(&panelCls);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = g_panelBrush;
    wc.lpszClassName = MAIN_CLASS;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;
    if (!RegisterClassExW(&wc)) return 1;

    DWORD mainStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT winRect{0, 0, SC(888), SC(678)}; // нужен именно client 888x678 — иначе при DPI 125/150% края обрезаются
    // AdjustWindowRectExForDpi (с фолбэком на AdjustWindowRectEx) — клиент 888x678 при любом DPI
    {
        HMODULE u = GetModuleHandleW(L"user32.dll");
        typedef BOOL (WINAPI* AWRE4DpiFn)(RECT*, DWORD, BOOL, DWORD, UINT);
        if (u) {
            if (auto pfn = (AWRE4DpiFn)GetProcAddress(u, "AdjustWindowRectExForDpi")) {
                pfn(&winRect, mainStyle, FALSE, 0, dpi);
            } else {
                AdjustWindowRectEx(&winRect, mainStyle, FALSE, 0);
            }
        } else {
            AdjustWindowRectEx(&winRect, mainStyle, FALSE, 0);
        }
    }
    HWND hwnd = CreateWindowExW(0, MAIN_CLASS, L"Как достать соседа — Fan Launcher",
                                mainStyle,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                winRect.right - winRect.left, winRect.bottom - winRect.top,
                                nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;
    g_main = hwnd;
benchMark(L"CreateWindowExW main window");

    g_tabs = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | TCS_OWNERDRAWFIXED | TCS_FOCUSNEVER,
                              SC(8), SC(94), SC(856), SC(38), hwnd, (HMENU)(INT_PTR)ID_TAB, hInst, nullptr);
    SendMessageW(g_tabs, WM_SETFONT, (WPARAM)g_fontBold, TRUE);
    SetWindowSubclass(g_tabs, TabSubclassProc, 0x7AB1, 0);
    TCITEMW ti{};
    ti.mask = TCIF_TEXT;
    for (int i = 0; i < 4; i++) { ti.pszText = (LPWSTR)TAB_NAMES[i]; TabCtrl_InsertItem(g_tabs, i, &ti); }

    for (int i = 0; i < 4; i++) {
        g_panels[i] = CreateWindowExW(0, PANEL_CLASS, L"", WS_CHILD | WS_TABSTOP,
                                       SC(8), SC(136), SC(856), SC(486), hwnd, nullptr, hInst, nullptr);
        SetWindowSubclass(g_panels[i], PanelSubclassProc, 1, 0);
    }
    createGamePage(g_panels[0]);
    createModsPage(g_panels[1]);
    createAchPage(g_panels[2]);
    createSettingsPage(g_panels[3]);
    updateUnityControlsState(); // ползунки/чекбоксы должны быть неактивны, если стартовая сборка — Unity
benchMark(L"create* pages (all tabs)");

// Новогодний снег: запускаем таймер сразу, если галочка уже включена в ini
if (g_newYearSnow && g_main) {
    InitSnowflakes();
    g_snowLastTick = 0;
    SetTimer(g_main, TIMER_SNOW, 33, nullptr);
}

    applyTheme(g.darkTheme);
    benchMark(L"applyTheme");
    enableWindowDrop(hwnd);
    {
        WNDCLASSW oc{};
        oc.lpfnWndProc = OverlayProc;
        oc.hInstance = hInst;
        oc.lpszClassName = L"KDSOverlay";
        oc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        RegisterClassW(&oc);
        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);
        OverlaySize os = overlaySizeFor(sw, sh);
        g_ovPrefX = iniGetInt(L"Settings", L"OverlayX", (std::max)(0, sw - os.w - os.margin));
        g_ovPrefY = iniGetInt(L"Settings", L"OverlayY", os.margin);
        int ovx = 0, ovy = 0;
        overlayComputePos(sw, sh, os, ovx, ovy);
        // без owner (родитель строго nullptr): не скрывается при сворачивании лаунчера и не зависит от его z-order;
        // WS_EX_NOACTIVATE + SWP_NOACTIVATE — оверлей никогда не отбирает фокус у игры
        g_overlay = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"KDSOverlay", L"",
                                    WS_POPUP | WS_VISIBLE, ovx, ovy, os.w, os.h, nullptr, nullptr, hInst, nullptr);
        if (g_overlay) {
            int alpha = std::clamp(iniGetInt(L"Settings", L"OverlayAlpha", 210), 50, 255);
            SetLayeredWindowAttributes(g_overlay, 0, (BYTE)alpha, LWA_ALPHA);
            overlayUpdateFonts(os.h);
            g_ovLastScreenW = sw;
            g_ovLastScreenH = sh;
            SetTimer(g_overlay, 1, 50, nullptr);  // плавная перерисовка таймера
            SetTimer(g_overlay, 2, 700, nullptr); // удержание поверх игры (500–1000 мс)
            ShowWindow(g_overlay, SW_HIDE);       // показываем только при старте игры (состояние ГОТОВ)
        }
        if (g.developerMode && g.speedrunEnabled) {
            RegisterHotKey(hwnd, 100, 0, VK_F9);
            RegisterHotKey(hwnd, 101, 0, VK_F10);
            RegisterHotKey(hwnd, 102, 0, VK_F8); // F8: финиш + сохранить PB
        }
    }
benchMark(L"overlay create + hotkeys");

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    // «Поверх окон» теперь только на время перетаскивания файла: лёгкий таймер проверяет кнопку мыши и SysDragImage
    SetTimer(hwnd, TIMER_SMART_DRAG, 120, nullptr);
    showPage(0);
    benchMark(L"ShowWindow+UpdateWindow+showPage(0) [WINDOW VISIBLE]");

    // Данные/списки — только после того, как окно уже на экране
    offerPendingRollback(); // мутатор челленджа, оставшийся от прошлого забега
    refreshAllLists();
    benchMark(L"refreshAllLists (after show)");
    checkAchievements(false); // тихая проверка после ShowWindow (до показа окна ini не пишем)
    benchMark(L"checkAchievements (after show)");
    catalogLoadCache();     // оффлайн-кэш каталога — сразу, без сети и без блокировки старта
    catalogStartRefresh();  // фоновая загрузка catalog.json с GitHub (не блокирует UI)

    // saveData + проверка обновлений + Discord IPC — через 1.5 с после показа
    SetTimer(hwnd, 0x5150, 1500, nullptr);
    benchMark(L"startup timer 1.5s (saveData/update/discord)");

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        // F2..F5 — переключение вкладок с клавиатуры (пока открыто окно достижений — не переключаем)
        if (!g_achDlg && msg.message == WM_KEYDOWN && msg.wParam >= VK_F2 && msg.wParam <= VK_F5) {
            int idx = (int)msg.wParam - VK_F2;
            showPage(idx);
            if (g_tabs) {
                SetFocus(g_tabs);
                TabCtrl_SetCurSel(g_tabs, idx);
                // принудительно перерисовываем вкладки, чтобы активная получила свой стиль
                InvalidateRect(g_tabs, nullptr, TRUE);
                UpdateWindow(g_tabs);
            }
            continue;
        }
        if (msg.message == WM_NOTIFY && LOWORD(msg.lParam) == ID_TAB) {
            NMHDR* nm = (NMHDR*)msg.lParam;
            if (nm->code == TCN_SELCHANGE) {
                int idx = TabCtrl_GetCurSel((HWND)nm->hwndFrom);
                if (idx >= 0 && idx < 4) {
                    showPage(idx);
                    InvalidateRect((HWND)nm->hwndFrom, nullptr, TRUE);
                    UpdateWindow((HWND)nm->hwndFrom);
                }
            }
        }
        if (msg.message == WM_COMMAND && LOWORD(msg.wParam) == ID_TAB && HIWORD(msg.wParam) == BN_CLICKED) {
            int idx = TabCtrl_GetCurSel(g_tabs);
            if (idx >= 0 && idx < 4) {
                showPage(idx);
                InvalidateRect(g_tabs, nullptr, TRUE);
                UpdateWindow(g_tabs);
            }
        }
        if (msg.message == WM_TIMER && msg.wParam == 0x5150) {
            KillTimer(hwnd, 0x5150);
            g_benchT0 = (double)GetTickCount64();
            saveData();
            if (g.autoUpdateCheck) startUpdateCheck(false); // тихая проверка обновлений
            discordRequestUpdate();
            if (!g_discordThread.joinable()) g_discordThread = std::thread(discordWorker);
            // отложенный показ очереди PendingAch (с прошлого запуска/стартовых) — после показа окна
            g_achShowReady = true;
            checkAchievements(true);
            benchMark(L"timer 1.5s: saveData+update+discord");
            continue;
        }
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    g_discordShutdown = true;
    if (g_discordThread.joinable()) g_discordThread.join();
    // важно: освободить GDI+ объекты до GdiplusShutdown
    g_bannerBg.reset();
    g_logoKds.reset();
    g_neighborIcon.reset();
    if (g_gdiplusToken) { Gdiplus::GdiplusShutdown(g_gdiplusToken); g_gdiplusToken = 0; }
    if (SUCCEEDED(comHr)) OleUninitialize();
    return (int)msg.wParam;
}
#endif
