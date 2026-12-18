# NoteKeeper — Менеджер заметок

Сквозной проект по дисциплине **«Основы кроссплатформенного программирования»**.
Тема: **Менеджер заметок** (вариант 1).

> Форма выбора темы (КТ-1.1):
> - **ФИО студента:** _________________________
> - **Группа:** _________________________
> - **Тема проекта:** Менеджер заметок
> - **Краткое описание:** настольное приложение для ведения личных заметок с
>   тегами, поиском, автосохранением и экспортом. Заметки хранятся в SQLite,
>   поддерживается импорт/экспорт в JSON/XML/CSV/PDF и синхронизация по сети.
> - **Основные сущности:** Заметка (заголовок, текст, теги, дата).
> - **Предполагаемые функции:** CRUD, поиск по тегам и тексту, автосохранение,
>   экспорт в PDF/JSON/XML/CSV, статистика по тегам, фоновая загрузка,
>   HTTP-цитата дня, UDP-синхронизация, тёмная/светлая тема.

---

## Возможности

| Модуль | Реализация |
| --- | --- |
| Главное окно | `QMainWindow` с меню, панелью инструментов и статус-баром |
| Список сущностей (Model-View) | `QListView` + `NoteModel` (QAbstractListModel) + делегат `NoteDelegate` |
| Форма добавления/редактирования | `NoteDialog` на `QFormLayout` с валидацией |
| Поиск и фильтрация | `NoteFilterProxyModel` (по заголовку/тексту + по тегу) |
| Хранение данных | SQLite через `NoteRepository` (QSqlDatabase/QSqlQuery) |
| Экспорт/импорт | JSON, XML, CSV, PDF + импорт JSON и текстового файла |
| Автосохранение | `QTimer` (настраиваемый интервал, по умолчанию 60 с) |
| Горячие клавиши | `Ctrl+N` — новая, `Ctrl+S` — сохранить, `Ctrl+F` — поиск, `Del` — удалить |
| Валидация ввода | `QIntValidator`, `NumericFilter` (eventFilter), проверка обязательных полей |
| Логирование | `qInstallMessageHandler` → файл `log.txt` |
| Кроссплатформенность | `QStandardPaths`, стандартные `QKeySequence`, CMake |
| Дистрибутив | `windeployqt` (Windows), инструкция в README |
| Кастомный виджет (QPainter) | `TagChartWidget` — диаграмма «заметки по тегам» |
| Анимации | `SpinnerWidget` (QPropertyAnimation), плавные уведомления |
| Многопоточность | `ImportWorker` + `QThread::moveToThread` (фоновый импорт с прогресс-баром) |
| Сеть | `QuoteClient` (HTTP+JSON), `NoteSync` (UDP broadcast) |
| Файловый менеджер | `FileBrowserDialog` (QFileSystemModel + QTreeView, копирование/удаление/переименование) |

## Технологии

Qt 6.5 (Core, Gui, Widgets, Sql, Network, Xml, PrintSupport), C++17, CMake 3.16+,
Git. Использован новый синтаксис сигналов/слотов (указатели на методы и
лямбда-слоты) — без устаревшего `SIGNAL`/`SLOT`.

## Структура проекта

```
├── CMakeLists.txt              # система сборки (основная, ЛР 16)
├── NoteKeeper.pro              # qmake-сборка (эквивалент .pro → CMake)
├── README.md
├── .gitignore
├── src/
│   ├── main.cpp                # точка входа + режим --smoke-test
│   ├── note.h/.cpp             # сущность «Заметка» + JSON-сериализация
│   ├── notemanager.h/.cpp      # ядро бизнес-логики (сигналы/слоты, автосохранение)
│   ├── notemodel.h/.cpp        # QAbstractListModel (Model-View)
│   ├── notefilterproxymodel.h/.cpp  # поиск/фильтрация
│   ├── notedelegate.h/.cpp     # кастомный делегат списка
│   ├── noterepository.h/.cpp   # хранение в SQLite
│   ├── mainwindow.h/.cpp       # главное окно
│   ├── filebrowserdialog.h/.cpp  # файловый менеджер (QFileSystemModel)
│   ├── notedialog.h/.cpp       # форма добавления/редактирования
│   ├── settingsdialog.h/.cpp   # окно настроек (тема, автосохранение)
│   ├── tagchartwidget.h/.cpp   # кастомный виджет QPainter
│   ├── spinnerwidget.h/.cpp    # спиннер QPropertyAnimation
│   ├── numericfilter.h/.cpp    # eventFilter (только цифры)
│   ├── importworker.h/.cpp     # фоновый импорт (QThread)
│   ├── quoteclient.h/.cpp      # HTTP-клиент + кэширование
│   ├── notesync.h/.cpp         # UDP-синхронизация
│   └── logger.h/.cpp           # логирование в файл
├── resources/
│   ├── resources.qrc
│   ├── icons/                  # SVG-иконки
│   └── styles/                 # QSS (светлая/тёмная тема)
└── docs/
    ├── план-и-процесс.md       # план действий и ход выполнения (личный)
    ├── план-и-процесс.docx     # то же в формате Word
    ├── вопросы-защиты.md       # типовые вопросы и ответы к защите
    └── user-guide.md           # руководство пользователя
```

## Сборка

Требования: Qt 6.5+ (модули Core/Gui/Widgets/Sql/Network/Xml/PrintSupport),
CMake 3.16+, компилятор с поддержкой C++17 (MSVC 2019+, GCC 9+, Clang 10+).

В этом проекте Qt 6.5.3 установлен в `C:\Qt\6.5.3\msvc2022_64`, Qt Creator —
в `C:\Qt\Tools\QtCreator\bin\qtcreator.exe`. Каталоги `bin` Qt, `C:\Qt\Tools\Ninja`
и `C:\Qt\Tools\jom` добавлены в пользовательский `PATH`.

### Qt Creator (рекомендуется)

1. Запустить `C:\Qt\Tools\QtCreator\bin\qtcreator.exe`.
2. **File → Open File or Project** → выбрать `CMakeLists.txt`.
3. На странице **Configure Project** выбрать kit **Desktop (Qt 6.5.3, MSVC 2022 64-bit)**
   и нажать **Configure Project**.
4. Нажать зелёный треугольник **Run** (`Ctrl+R`).

> Kit использует генератор **Ninja**: он корректно работает с кириллическим путём
> `C:\Users\vacba\Desktop\сквозной проект`. Генератор NMake/JOM в этом пути падает
> на тестовой компиляции CMake (`cl.exe` не читает кириллицу в response-файле),
> поэтому не переключайте kit на NMake/JOM. Альтернатива — держать проект в
> ASCII-пути (например, `C:\projects\NoteKeeper`).

### Windows (MSVC) из командной строки

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_PREFIX_PATH="C:/Qt/6.5.3/msvc2022_64"
cmake --build build --config Release
```

Либо с Ninja (из окружения `vcvarsall.bat amd64`):

```powershell
cmake -S . -B build-ninja -G Ninja -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_PREFIX_PATH="C:/Qt/6.5.3/msvc2022_64"
cmake --build build-ninja
```

### qmake (`NoteKeeper.pro`)

У проекта есть и qmake-сборка — `NoteKeeper.pro` (эквивалент `CMakeLists.txt`;
ЛР 16 — `.pro` переписан на CMake). Из окружения `vcvarsall.bat amd64`:

```powershell
$env:PATH = "C:\Qt\6.5.3\msvc2022_64\bin;C:\Qt\Tools\jom;" + $env:PATH
qmake NoteKeeper.pro
jom
.\NoteKeeper.exe
```

> При кириллическом пути `сквозной проект` qmake-сборка работает **in-source**
> (из папки проекта) или с теневым каталогом **внутри** проекта (например,
> `build-qmake`). Теневая сборка во внешнем каталоге (как делает Qt Creator
> по умолчанию для `.pro`) ломается: `rcc` получает путь с `???`.
> Поэтому в Qt Creator открывайте `CMakeLists.txt` (kit с Ninja), а `.pro`
> используйте для qmake из командной строки.

### Linux (GCC)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH=$HOME/Qt/6.5.3/gcc_64
cmake --build build -j$(nproc)
```

Исполняемый файл: `build/Release/NoteKeeper.exe` (Windows) или
`build/NoteKeeper` (Linux).

## Запуск и данные

При первом запуске приложение создаёт в папке данных
(`QStandardPaths::AppDataLocation`) базу `notes.db` и журнал `log.txt`:

- Windows: `%APPDATA%/NoteKeeper/NoteKeeper/`
- Linux: `~/.local/share/NoteKeeper/NoteKeeper/`

## Самопроверка ядра

```powershell
NoteKeeper.exe --smoke-test
```

Режим без GUI выполняет CRUD, сохранение/загрузку из SQLite и все виды
экспорта, записывая результат в `smoke_result.txt` (код возврата 0 — успех).

## Формат файла для фонового импорта

Одна заметка на строку, поля разделены табуляцией (`\t`):

```
Заголовок<TAB>Текст заметки<TAB>тег1,тег2
```

## Дистрибутив (Windows)

```powershell
.\deploy.ps1 -QtDir "C:\Qt\6.5.3\msvc2022_64"
```

Скрипт копирует `NoteKeeper.exe` в `dist\NoteKeeper`, запускает `windeployqt`
(платформы, SQLite, SVG-иконки) и **докопирует OpenSSL** — `libcrypto-3-x64.dll`
и `libssl-3-x64.dll`. Они нужны `Qt6Network.dll`, но `windeployqt` их не
копирует; без них приложение падает с ошибкой «не обнаружена
libcrypto-3-x64.dll».

Вручную то же самое:

```powershell
windeployqt --release build/Release/NoteKeeper.exe
copy "<Qt>\bin\libcrypto-3-x64.dll" dist\NoteKeeper\
copy "<Qt>\bin\libssl-3-x64.dll"    dist\NoteKeeper\
```

Для переноса на «чистую» машину дополнительно установите **распространяемый
пакет Visual C++** (Microsoft Visual C++ Redistributable) либо укажите
`VCINSTALLDIR` перед запуском `windeployqt`, чтобы он скопировал `msvcp140.dll`
и `vcruntime140.dll`.
