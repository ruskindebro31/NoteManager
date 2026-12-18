# ================================================================
# NoteKeeper — Менеджер заметок (сквозной проект, вариант 1)
# Альтернативная сборка через qmake (Qt 6.5+).
#
# По ЛР 16 проект переведён на CMake (см. CMakeLists.txt); этот .pro
# оставлен как эквивалентная qmake-сборка и для совместимости с
# материалами курса (.pro → CMakeLists.txt).
#
# Сборка (Windows, MSVC):
#   qmake NoteKeeper.pro
#   jom            (или nmake)
#   release\NoteKeeper.exe
#
# Сборка (Linux, GCC):
#   qmake NoteKeeper.pro
#   make -j$(nproc)
# ================================================================

QT += core gui widgets sql network xml printsupport

CONFIG += c++17
CONFIG -= debug_and_release
CONFIG += release

TARGET = NoteKeeper
TEMPLATE = app

# Исходники в UTF-8 (MSVC); C4828 от rcc при кириллическом пути подавляем.
win32-msvc* {
    QMAKE_CXXFLAGS += /utf-8 /wd4828
    QMAKE_CFLAGS += /utf-8
}

# GUI-приложение без консольного окна на Windows
win32: CONFIG += windows

SOURCES += \
    src/main.cpp \
    src/note.cpp \
    src/notemanager.cpp \
    src/notemodel.cpp \
    src/notedelegate.cpp \
    src/notefilterproxymodel.cpp \
    src/noterepository.cpp \
    src/notedialog.cpp \
    src/settingsdialog.cpp \
    src/mainwindow.cpp \
    src/filebrowserdialog.cpp \
    src/tagchartwidget.cpp \
    src/spinnerwidget.cpp \
    src/numericfilter.cpp \
    src/importworker.cpp \
    src/quoteclient.cpp \
    src/notesync.cpp \
    src/logger.cpp

HEADERS += \
    src/note.h \
    src/notemanager.h \
    src/notemodel.h \
    src/notedelegate.h \
    src/notefilterproxymodel.h \
    src/noterepository.h \
    src/notedialog.h \
    src/settingsdialog.h \
    src/mainwindow.h \
    src/filebrowserdialog.h \
    src/tagchartwidget.h \
    src/spinnerwidget.h \
    src/numericfilter.h \
    src/importworker.h \
    src/quoteclient.h \
    src/notesync.h \
    src/logger.h

RESOURCES += resources/resources.qrc
