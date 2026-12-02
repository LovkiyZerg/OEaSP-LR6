# Lab06 — Поиск разделов реестра по имени

## Вариант
Вариант 1 (раздел А): рекурсивный поиск подразделов реестра по части имени.
Учебная область: HKCU\Software\OSiSP\Lab06\Student_008\Run_<RUN_ID>

## Назначение программы
Консольная утилита поиска подразделов реестра по части имени без учёта регистра
с ограничением глубины обхода и экспортом результатов в CSV.

## Используемые Windows API
RegOpenKeyEx, RegEnumKeyEx, RegQueryInfoKey, RegCloseKey,
FormatMessage, QueryPerformanceCounter, GetLocalTime.

## Требования к среде разработки
Visual Studio 2019/2022, рабочая нагрузка «Разработка классических приложений на C++».
C++20, x64, Unicode, Warning Level 4.

## Порядок сборки
1. Открыть lab06-system.sln в Visual Studio.
2. Выбрать конфигурацию Release | x64.
3. Собрать решение (Ctrl+Shift+B).

## Параметры запуска
Lab06.exe --help
Lab06.exe --gen-test-tree --run-id <ID>
Lab06.exe --root <путь> --pattern <образец> --max-depth <N> --out <file.csv>

## Порядок воспроизведения экспериментов
1. Lab06.exe --gen-test-tree --run-id exp01
2. Три прогона для глубин 2, 4, 6, данные в data/experiments.csv
3. python scripts/plot_results.py

## Ограничения доступа и безопасности
Изменение и удаление данных разрешены только внутри
HKCU\Software\OSiSP\Lab06\Student_008.
Системные разделы читаются только в режиме чтения.
Глобальные хуки и внедрение DLL в сторонние процессы не используются.