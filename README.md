# Как достать соседа — Fan Launcher v1.0.5

Лаунчер в стиле Heroes 3 HD (выбор exe/профиля, настройки, кнопка «Играть»),
но для игры **«Как достать соседа»** (Neighbours from Hell) и её модов.
Чистый C++17 + Win32 API, один exe, без Python и рантаймов.
Удобно держать моды и сборки без ярлыков — всё из одного окна.

## Быстрый старт

1. Скачай `dist\KDSFanLauncher-portable.zip` и распакуй.
2. Запусти `KDSFanLauncher.exe`.
3. На вкладке «Игра» нажми «Папка сборки…» → папку с игрой (где `game.exe` и `data\`).
4. Нажми «▶ Играть».

## Основные возможности

- Выбор сборки/мода, своя папка и разрешение для каждой сборки.
- «Играть» запускает `game.exe` активной сборки с учетом разрешений и враппера (`ddraw.dll`).
- Галочки: совместимость XP SP3, админ-права, HD-звук, без рамок, HIGHDPIAWARE (125–150%).
- Проверка файлов сборки, превью loading.tga из `.bnd`-архивов, парсер сейвов `userdata.ngh`.
- Мутаторы скорости и angrytime с бэкапом `gamedata.bnd` в `backups\`.
- Спидран-оверлей (▶/⏸ F9, ■/PB F8, ↺ F10) и таблица PB — только в режиме разработчика (вкл. на вкладке «Настройки»).
- «Показывать FPS» (Shift+F12) — на классических сборках: DDrawCompat-оверлей с настройками в `DDrawCompat.ini` рядом с `game.exe`; на ноутбуках `Shift+Fn+F12` работает как `Shift+F12`. Файл `DDrawCompat.ini` пишется рядом с `game.exe` (например `bin\`), без INI-секций. На Unity-ремастере пункт неактивен.
- Меню DDrawCompat (FPS/разрешения) — Shift+F11.
- Тёмная и светлая кремовая тема, Per-Monitor DPI aware (не мылится на 125–150%).

## Ограничения

- Steam NFH1: `userdata.ngh` имеет другой формат — парсер не расшифровывает его.
- КДС 2 («Адские каникулы»): число пакостей/эпизодов по walkthrough-подсчётам, живой проверки нет.
- Только Windows (Win32 API, без внешних зависимостей).

## Сборка из исходников

Нужен MSVC (Visual Studio Build Tools C++). Запусти `build.bat` — он собирает
`kds.rc` (ресурсы + иконка `app.ico`) и компилирует `main.cpp` ключом
`/MT` (статический CRT, VC++ Redistributable не нужен). Для пересборки нужен
`wrappers\ddraw.dll` (DDrawCompat v0.7.2: https://github.com/narzoul/DDrawCompat, лицензия 0BSD).

`release.bat` — то же, плюс упаковка в `dist\KDSFanLauncher-portable.zip`
(`KDSFanLauncher.exe`, `README.md`, `house-512.png`). NSIS-инсталлятор опционально (`makensis installer.nsi`).

---

DDrawCompat (v0.7.2, 0BSD) — вшит в exe как ресурс 201.
Фанатский проект, не аффилирован с Ubisoft / JoWooD / THQ Nordic / HandyGames.
