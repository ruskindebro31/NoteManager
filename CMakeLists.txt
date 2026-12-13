cmake_minimum_required(VERSION 3.16)

project(NoteKeeper
    VERSION 1.0.0
    DESCRIPTION "Менеджер заметок — сквозной Qt-проект"
    LANGUAGES CXX
)

# Стандарт языка — не ниже C++17 (требование курса)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Автоматический запуск moc / rcc / uic
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Подключаемые модули Qt
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    Network
    Xml
    PrintSupport
)

# Стандартная настройка Qt-проекта (AUTOMOC и т.п.)
qt_standard_project_setup()

# Цель сборки
qt_add_executable(NoteKeeper
    src/main.cpp
    src/note.h
    src/note.cpp
    src/notemanager.h
    src/notemanager.cpp
    src/notemodel.h
    src/notemodel.cpp
    src/notedelegate.h
    src/notedelegate.cpp
    src/notefilterproxymodel.h
    src/notefilterproxymodel.cpp
    src/notedialog.h
    src/notedialog.cpp
    src/settingsdialog.h
    src/settingsdialog.cpp
    src/mainwindow.h
    src/mainwindow.cpp
    src/filebrowserdialog.h
    src/filebrowserdialog.cpp
    src/tagchartwidget.h
    src/tagchartwidget.cpp
    src/spinnerwidget.h
    src/spinnerwidget.cpp
    src/numericfilter.h
    src/numericfilter.cpp
    src/noterepository.h
    src/noterepository.cpp
    src/importworker.h
    src/importworker.cpp
    src/quoteclient.h
    src/quoteclient.cpp
    src/notesync.h
    src/notesync.cpp
    src/logger.h
    src/logger.cpp
    resources/resources.qrc
)

target_link_libraries(NoteKeeper PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::Xml
    Qt6::PrintSupport
)

# Исходники в UTF-8, чтобы кириллические строковые литералы
# корректно интерпретировались компилятором MSVC.
if(MSVC)
    target_compile_options(NoteKeeper PRIVATE /utf-8 /W3 /EHsc)
    # rcc встраивает в сгенерированный qrc_*.cpp абсолютный путь к .qrc.
    # Если каталог проекта содержит кириллицу (например, «сквозной проект»),
    # путь попадает в файл в кодировке CP1251 и вызывает предупреждение C4828
    # при /utf-8. Сами ресурсы при этом корректны, поэтому подавляем C4828.
    target_compile_options(NoteKeeper PRIVATE /wd4828)
endif()

# GUI-приложение без консольного окна на Windows
set_target_properties(NoteKeeper PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# Установка исполняемого файла
install(TARGETS NoteKeeper
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION .
)
