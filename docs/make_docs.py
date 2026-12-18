# -*- coding: utf-8 -*-
"""Генерация .docx-версий документов проекта NoteKeeper.

Создаёт:
  - docs/план-и-процесс.docx   (личный отчёт)
  - docs/вопросы-защиты.docx   (типовые вопросы к защите)
"""
from docx import Document
from docx.shared import Pt
import os
import sys

OUT_DIR = sys.argv[1] if len(sys.argv) > 1 else "docs"


def set_cell(cell, text, bold=False):
    cell.text = text
    if bold:
        for p in cell.paragraphs:
            for r in p.runs:
                r.bold = True


def add_table(doc, header, rows):
    table = doc.add_table(rows=1, cols=len(header))
    table.style = "Table Grid"
    hdr = table.rows[0].cells
    for i, h in enumerate(header):
        set_cell(hdr[i], h, bold=True)
    for row in rows:
        cells = table.add_row().cells
        for i, val in enumerate(row):
            set_cell(cells[i], val)
    return table


def add_qa(doc, q, a):
    p = doc.add_paragraph()
    r = p.add_run("Вопрос: ")
    r.bold = True
    p.add_run(q)
    p2 = doc.add_paragraph()
    r2 = p2.add_run("Ответ: ")
    r2.bold = True
    p2.add_run(a)


# ─────────────────────────────────────────────────────────────────────
# 1. Личный отчёт
# ─────────────────────────────────────────────────────────────────────
def build_report():
    doc = Document()
    doc.add_heading("План действий и процесс выполнения", level=0)

    note = doc.add_paragraph()
    r = note.add_run(
        "Личный отчёт по сквозному проекту «Менеджер заметок» (вариант 1). "
        "18 лабораторных работ использованы только как справочник технологий — "
        "всё собрано в единое приложение."
    )
    r.italic = True

    doc.add_heading("1. Цель", level=1)
    doc.add_paragraph(
        "Создать полноценное кроссплатформенное Qt-приложение «Менеджер заметок», "
        "закрывающее все обязательные модули сквозного проекта:"
    )
    modules = [
        "Главное окно с меню, панелью инструментов, статус-баром",
        "Список сущностей (Model-View)",
        "Форма добавления/редактирования",
        "Поиск и фильтрация",
        "Хранение данных (SQLite + JSON/XML экспорт)",
        "Автосохранение",
        "Горячие клавиши (Ctrl+N, Ctrl+S, Ctrl+F)",
        "Валидация ввода",
        "Экспорт/импорт данных",
        "Логирование действий",
        "Работа на Windows и Linux",
        "Дистрибутив с инструкцией",
    ]
    for i, m in enumerate(modules, 1):
        doc.add_paragraph(f"{i}. {m}")
    doc.add_paragraph("Плюс функции варианта: CRUD, поиск по тегам, экспорт в PDF, автосохранение.")

    doc.add_heading("2. План действий", level=1)
    doc.add_paragraph("Выбран подход «единый проект, развивающийся по слоям»:")
    plan = [
        ("1", "Проверка окружения (Qt, CMake, компилятор) и smoke-сборка", "—"),
        ("2", "Каркас проекта: CMakeLists, .gitignore, структура, ресурсы", "ЛР 16 (CMake)"),
        ("3", "Ядро: Note, NoteManager (сигналы/слоты, автосохранение)", "ЛР 1, 3"),
        ("4", "Model-View: NoteModel, NoteFilterProxyModel, NoteDelegate", "ЛР 5"),
        ("5", "Интерфейс: MainWindow (меню/тулбар/статус-бар), NoteDialog, SettingsDialog", "ЛР 2, 4"),
        ("6", "Хранение: NoteRepository (SQLite) + экспорт JSON/XML/CSV/PDF + FileBrowserDialog", "ЛР 10, 11, 14"),
        ("7", "Графика/анимации: TagChartWidget (QPainter), SpinnerWidget (QPropertyAnimation)", "ЛР 6, 8"),
        ("8", "События/валидация: NumericFilter (eventFilter), горячие клавиши", "ЛР 7, 15"),
        ("9", "Фон и сеть: ImportWorker (QThread), QuoteClient (HTTP), NoteSync (UDP)", "ЛР 9, 12, 13"),
        ("10", "Логирование в файл, документация, Git-история", "ЛР 15, 18"),
    ]
    add_table(doc, ["Шаг", "Что делаем", "Технологии из лаб"], plan)

    doc.add_heading("3. Процесс выполнения (кратко)", level=1)
    process = [
        "Окружение. Qt 6.5.3 (MSVC 2022) установлен в C:\\Qt\\6.5.3\\msvc2022_64, "
        "Qt Creator 21 — в C:\\Qt\\Tools\\QtCreator, Ninja и jom — в C:\\Qt\\Tools. "
        "Сборка через CMake 4.3 + «Visual Studio 17 2022» (MSVC 19.44) либо kit Qt Creator "
        "(NMake Makefiles JOM). Проверено пробной сборкой.",
        "Архитектура. Данные — в NoteModel (QAbstractListModel), бизнес-логика — в NoteManager "
        "(QObject с сигналами/слотами и таймером автосохранения), хранение — в NoteRepository (SQLite).",
        "Реализация. Написаны все модули, ресурсы (SVG-иконки, QSS-темы), проект собран без "
        "ошибок и предупреждений. Добавлен режим --smoke-test для проверки ядра без GUI.",
        "Проверка. Чистая сборка даёт 0 ошибок / 0 предупреждений; приложение создаёт notes.db "
        "и log.txt, экспорт JSON/XML/CSV/PDF корректен.",
    ]
    for p in process:
        doc.add_paragraph(p, style="List Bullet")

    doc.add_heading("4. Возникшие проблемы и их решения", level=1)
    problems = [
        ("1", "Текст из PDF-заданий извлекался «кракозябрами» (шрифты без Unicode-маппинга)",
         "Извлечение через pdfminer.six вместо pypdf"),
        ("2", "Qt отсутствовал в PATH и стандартных папках", "Найден на рабочем столе; сборка через CMAKE_PREFIX_PATH"),
        ("3", "Связка CMake+MSVC+Qt не проверена", "Пробная сборка мини-приложения перед основным кодом"),
        ("4", "Ошибка: QHostAddress не объявлен в заголовке (moc)", "Добавлено предварительное объявление class QHostAddress;"),
        ("5", "Ошибка: инлайн-метод noteCount() использует неполный тип NoteModel", "Метод вынесен из заголовка в .cpp"),
        ("6", "Ошибка: qInfo(\"...%1\").arg(...) — qInfo возвращает void", "Заменено на qInfo(\"...%d\", n)"),
        ("7", "Ошибка: QPushButton неполный тип (нет #include)", "Добавлен #include <QPushButton> в два файла"),
        ("8", "Предупреждение C4996: устаревший порядок аргументов QMenu::addAction",
         "Переписано на явный QAction + setShortcut"),
        ("9", "Предупреждения C4828 при сборке",
         "rcc встраивает путь к .qrc (кириллица в имени каталога) в CP1251; подавлено /wd4828"),
        ("10", "Консоль показывала логи «кракозябрами»", "Логи пишутся в UTF-8 корректно; искажение было только в выводе PowerShell"),
        ("11", "NoteKeeper.exe из dist не запускался: «не обнаружена libcrypto-3-x64.dll»",
         "Qt6Network требует OpenSSL, windeployqt его не копирует; добавлены libcrypto-3-x64.dll и libssl-3-x64.dll из Qt\\bin и deploy.ps1"),
        ("12", "Qt 6 и Qt Creator стояли не в стандартном C:\\Qt (рабочий стол и Downloads); Qt Creator не видел Qt, в kit'ах не было Ninja/jom",
         "Перенесены в C:\\Qt\\6.5.3\\msvc2022_64 и C:\\Qt\\Tools\\QtCreator; bin Qt, Ninja и jom добавлены в PATH; Qt Creator определил Qt и привязал к kit'ам; сборка NMake+JOM проверена"),
        ("13", "Qt Creator не собирал проект: CMake падал на тестовой компиляции из-за кириллического пути «сквозной проект» + генератор NMake/JOM",
         "Kit переключён на генератор Ninja (проверено: конфигурация и сборка из этого пути проходят); в README добавлено предупреждение"),
        ("14", "В проекте не было файла .pro (qmake) — сборка велась только через CMakeLists.txt",
         "Добавлен NoteKeeper.pro (эквивалентная qmake-сборка; ЛР 16 — .pro → CMake); проверено: qmake + jom собирает проект (in-source и теневой каталог внутри проекта)"),
    ]
    add_table(doc, ["№", "Проблема", "Решение"], problems)

    doc.add_heading("5. Что готово / что осталось", level=1)
    doc.add_paragraph(
        "Готово: весь код, ресурсы, README, руководство пользователя, файловый менеджер "
        "(QFileSystemModel), типовые вопросы к защите, чистый билд, smoke-тест ядра, дистрибутив dist/."
    )
    doc.add_paragraph("Осталось студенту:")
    for item in [
        "вписать ФИО/группу в форму выбора темы (README);",
        "собрать на Linux и проверить кроссплатформенность (КТ-6.3);",
        "подготовить презентацию (5–7 слайдов) к защите (КТ-6.5).",
    ]:
        doc.add_paragraph(item, style="List Bullet")

    doc.add_heading("6. Вывод", level=1)
    doc.add_paragraph(
        "Проект реализован как единое приложение, покрывающее все 12 обязательных модулей "
        "и функции варианта «Менеджер заметок». Архитектура разделяет данные (Model), логику "
        "(Manager) и представление (View), что соответствует принципам Model-View и облегчает "
        "расширение. Сборка чистая, ядро проверено smoke-тестом."
    )

    doc.save(os.path.join(OUT_DIR, "план-и-процесс.docx"))
    print("план-и-процесс.docx created")


# ─────────────────────────────────────────────────────────────────────
# 2. Вопросы к защите
# ─────────────────────────────────────────────────────────────────────
def build_defense():
    doc = Document()
    doc.add_heading("Типовые вопросы к защите проекта", level=0)
    doc.add_paragraph("Менеджер заметок (NoteKeeper) · вариант 1")

    sections = [
        ("1. QObject, Q_OBJECT, сигналы и слоты", [
            ("Что делает макрос Q_OBJECT и что такое MOC?",
             "Q_OBJECT объявляет метаобъектные возможности класса: сигналы, слоты, свойства "
             "(Q_PROPERTY), tr() и qobject_cast. Meta-Object Compiler (MOC) на этапе сборки "
             "генерирует moc_*.cpp с таблицей метаинформации, которая позволяет выполнять "
             "соединения и интроспекцию во время выполнения."),
            ("Что такое сигналы и слоты? Чем лучше колбэков?",
             "Механизм связи объектов (паттерн Observer). Сигнал — событие, слот — обработчик. "
             "Преимущества: типобезопасность, автоматический разрыв при удалении объекта, работа "
             "между потоками через очередь событий. В проекте NoteManager излучает noteAdded, "
             "saved, errorOccurred, а MainWindow их обрабатывает."),
            ("Чем новый синтаксис connect лучше старого SIGNAL/SLOT?",
             "Новый синтаксис (указатели на методы и лямбды) проверяет сигнатуры на этапе "
             "компиляции, а не по строковому имени в рантайме. В проекте используется только "
             "новый синтаксис."),
        ]),
        ("2. Дерево объектов Qt, владение, setParent", [
            ("Как работает владение объектами через родителя?",
             "Каждый QObject может иметь родителя; при уничтожении родителя Qt автоматически "
             "удаляет всех детей. В проекте все виджеты создаются с родителем, а в деструкторах "
             "стоит qDebug, чтобы в логе был виден порядок уничтожения."),
            ("Какие типичные ошибки связаны с setParent и удалением?",
             "Двойное удаление (стековый объект + родитель), висячие указатели на удалённый "
             "объект, setParent без переназначения. Правило: объект либо на стеке без родителя, "
             "либо в new с родителем."),
        ]),
        ("3. QTimer и лямбда-слоты", [
            ("Как работает QTimer в проекте?",
             "В NoteManager есть QTimer, который с интервалом (по умолчанию 60 с) вызывает слот "
             "save(). Интервал настраивается в окне настроек — это реализует автосохранение."),
            ("Зачем нужен параметр-контекст в connect с лямбдой?",
             "Контекст (this) гарантирует, что лямбда не вызовется после уничтожения объекта — "
             "Qt автоматически разрывает соединение."),
        ]),
        ("4. Layouts, sizePolicy, stretch", [
            ("Чем отличаются QVBoxLayout, QHBoxLayout, QFormLayout?",
             "Вертикальное/горизонтальное расположение и «форма» (метка + поле). В проекте "
             "главное окно — QVBoxLayout, панель поиска — QHBoxLayout, диалоги — QFormLayout."),
            ("Что такое sizePolicy, stretch, setContentsMargins?",
             "sizePolicy задаёт реакцию на изменение размера; addStretch — растяжимый отступ; "
             "setContentsMargins — поля вокруг содержимого. В SettingsDialog форма прижимается "
             "к верху через addStretch(1)."),
        ]),
        ("5. Model-View и делегат", [
            ("Почему QAbstractListModel + QListView, а не QListWidget?",
             "Model-View разделяет данные и отображение: одна модель может отображаться в "
             "нескольких представлениях, данные меняются без переписывания UI. QListWidget "
             "хранит данные внутри себя."),
            ("Что делает делегат и зачем save/restore при рисовании?",
             "Делегат рисует элементы списка. save/restore сохраняют/восстанавливают состояние "
             "QPainter, чтобы не портить оформление соседних ячеек. NoteDelegate рисует "
             "заголовок, теги, дату и фрагмент текста."),
            ("Как модель уведомляет представление об изменениях?",
             "Через beginInsertRows/endInsertRows, beginRemoveRows/endRemoveRows, dataChanged."),
        ]),
        ("6. QPainter", [
            ("Что такое paintEvent, QPaintDevice, QPainter?",
             "QPaintDevice — поверхность рисования, QPainter — инструмент, paintEvent — метод, "
             "вызываемый системой при необходимости перерисовки. TagChartWidget рисует диаграмму "
             "тегов с градиентом и сглаживанием."),
            ("Почему нельзя вызывать paintEvent напрямую?",
             "Перерисовку запускает цикл событий. Прямой вызов игнорирует состояние Qt. Вместо "
             "этого вызывают update(), который ставит перерисовку в очередь."),
            ("QPen vs QBrush?",
             "QPen — контур (толщина, стиль, цвет), QBrush — заливка (сплошная, градиент)."),
        ]),
        ("7. eventFilter", [
            ("Чем event() отличается от eventFilter()?",
             "event() переопределяется в подклассе и обрабатывает события самого объекта. "
             "eventFilter() — внешний наблюдатель, устанавливаемый через installEventFilter. "
             "В проекте NumericFilter блокирует буквы в числовом поле."),
            ("Что означает return true и return false?",
             "true — событие «съедено» (не дойдёт до виджета), false — пропускается. Фильтр "
             "пропускает цифры, служебные клавиши и Ctrl-комбинации, блокирует остальное."),
        ]),
        ("8. QPropertyAnimation", [
            ("Как анимировать свойство и зачем Q_PROPERTY?",
             "QPropertyAnimation плавно меняет значение свойства по времени. Пользовательское "
             "свойство объявляется через Q_PROPERTY с READ/WRITE — так анимация находит "
             "сеттер/геттер через метаобъектную систему. SpinnerWidget анимирует свойство angle."),
            ("Почему анимации не блокируют GUI?",
             "Они работают через таймер в цикле событий и только периодически меняют значение "
             "свойства, не «крутя цикл» в потоке."),
        ]),
        ("9. QThread и moveToThread", [
            ("Почему GUI живёт только в главном потоке?",
             "Цикл событий Qt в главном потоке обрабатывает события GUI; обращение к виджетам "
             "из других потоков приводит к гонкам и краху."),
            ("Наследование QThread vs moveToThread?",
             "Наследование — устаревший подход. Рекомендуется рабочий объект + moveToThread(). "
             "В проекте ImportWorker перемещается в QThread, прогресс передаётся сигналом."),
            ("DirectConnection vs QueuedConnection?",
             "Direct — слот вызывается сразу в потоке отправителя; Queued — через очередь "
             "событий потока-получателя (безопасно для GUI). AutoConnection выбирает сам."),
            ("Как корректно завершить поток?",
             "quit() → wait() → удаление объектов. Деструктор MainWindow вызывает cancel(), "
             "quit(), wait() и удаляет worker и поток."),
        ]),
        ("10. Файлы, QFileSystemModel, QStandardPaths, JSON", [
            ("Чем QTextStream отличается от QDataStream?",
             "QTextStream — текстовый (с кодировками), QDataStream — бинарный (сериализация "
             "типов). Для экспорта CSV/JSON/XML используется текстовый поток."),
            ("Как устроен файловый менеджер?",
             "FileBrowserDialog использует QFileSystemModel + QTreeView, показывает "
             "метаинформацию через QFileInfo и операции копирования/удаления/переименования "
             "через контекстное меню."),
            ("Зачем QStandardPaths?",
             "Даёт кросс-платформенные пути к стандартным папкам вместо ручных C:\\... или "
             "/home/... База notes.db и лог размещаются через AppDataLocation."),
        ]),
        ("11. SQLite, QSqlTableModel", [
            ("QSqlQuery vs QSqlTableModel?",
             "QSqlQuery — ручные SQL-запросы (CRUD и транзакции), QSqlTableModel — готовая "
             "модель таблицы для QTableView (окно «Таблица заметок»)."),
            ("Зачем транзакции?",
             "Гарантируют целостность: группа операций применяется целиком или откатывается. "
             "saveAll оборачивает очистку+вставку в transaction/commit, при ошибке — rollback."),
            ("Почему SQLite?",
             "Встроенная (без сервера), файл-ориентированная, ноль настройки — оптимально для "
             "настольных приложений."),
        ]),
        ("12. UDP", [
            ("UDP vs TCP?",
             "UDP — без соединения, быстрый, без гарантии доставки и порядка; TCP — с "
             "соединением, гарантирует доставку. UDP подходит для локальной синхронизации."),
            ("Как работает обмен в NoteSync?",
             "bind на порт (ShareAddress), writeDatagram в QHostAddress::Broadcast для «я здесь» "
             "и JSON-заметок, приём через readyRead → readDatagram → парсинг."),
        ]),
        ("13. HTTP + JSON", [
            ("Почему HTTP-запросы не блокируют GUI?",
             "QNetworkAccessManager работает асинхронно: get() сразу возвращается, ответ приходит "
             "позже через сигнал finished(). QuoteClient так получает цитату."),
            ("Как парсится и кэшируется ответ?",
             "reply->readAll() → QJsonDocument::fromJson → QJsonObject. Ответ сохраняется в файл; "
             "при отсутствии сети загружается кэш с пометкой «из кэша»."),
        ]),
        ("14. JSON/XML", [
            ("JSON vs XML — когда что?",
             "JSON компактнее и проще, стандарт для REST API; XML — для документов/конфигураций. "
             "В проекте экспорт есть в оба формата: JSON через QJsonDocument, XML через "
             "QXmlStreamWriter."),
            ("DOM vs потоковый разбор?",
             "DOM (QJsonDocument) загружает всё в память; потоковый (QXmlStreamReader/Writer) "
             "обрабатывает по мере чтения — для больших файлов."),
        ]),
        ("15. Отладка, валидация, логирование", [
            ("Уровни логирования Qt?",
             "qDebug, qInfo, qWarning, qCritical, qFatal (завершает). Logger через "
             "qInstallMessageHandler пишет все сообщения в log.txt с меткой времени."),
            ("Q_ASSERT vs логирование?",
             "Q_ASSERT — проверка инвариантов только в Debug (в Release вырезается). Логирование "
             "работает и в Release. В проекте Q_ASSERT проверяет границы индексов."),
            ("Какие валидаторы используются?",
             "QIntValidator (диапазон автосохранения), NumericFilter (eventFilter, только цифры), "
             "проверка обязательного заголовка в NoteDialog."),
        ]),
        ("16. CMake и deploy", [
            (".pro (qmake) vs CMakeLists.txt?",
             "CMake — современный стандарт, независим от Qt, шире экосистема. Проект собирается "
             "через find_package(Qt6 ...), qt_add_executable, AUTOMOC/AUTORCC."),
            ("Зачем windeployqt?",
             "Копирует DLL и плагины (платформы, SQLite, SVG) рядом с exe, чтобы приложение "
             "работало на машине без Qt."),
            ("Статическая vs динамическая линковка?",
             "Динамическая — меньше размер, но нужны DLL рядом; статическая — один бинарник, но "
             "больше. Проект использует динамическую + windeployqt."),
        ]),
        ("17. Кроссплатформенность", [
            ("Как обеспечить кроссплатформенность?",
             "Стандартные средства Qt вместо платформенных: QStandardPaths (пути), "
             "QKeySequence::StandardKey (Ctrl на Win/Linux, Cmd на macOS), условная компиляция "
             "#ifdef Q_OS_WIN для специфичного кода."),
        ]),
        ("18. Архитектура проекта", [
            ("Какие классы и за что отвечают?",
             "Note — сущность; NoteModel — модель списка; NoteManager — бизнес-логика; "
             "NoteRepository — SQLite; MainWindow + диалоги — представление; вспомогательные "
             "ImportWorker, QuoteClient, NoteSync, Logger, TagChartWidget, SpinnerWidget, "
             "NumericFilter, FileBrowserDialog."),
            ("Как разделены данные/логика/представление?",
             "Model-View: данные в NoteModel, логика в NoteManager (не зависит от UI), отображение "
             "в MainWindow/делегате. Хранилище вынесено в NoteRepository."),
            ("Опишите поток данных при добавлении заметки.",
             "MainWindow::addNote → NoteDialog → NoteManager::addNote (назначает id, метки "
             "времени) → NoteModel::addNote (beginInsertRows) → сигнал noteAdded → "
             "MainWindow::refreshUiFromData обновляет счётчик и диаграмму → автосохранение в SQLite."),
        ]),
    ]

    for title, qas in sections:
        doc.add_heading(title, level=1)
        for q, a in qas:
            add_qa(doc, q, a)

    doc.save(os.path.join(OUT_DIR, "вопросы-защиты.docx"))
    print("вопросы-защиты.docx created")


if __name__ == "__main__":
    build_report()
    build_defense()
