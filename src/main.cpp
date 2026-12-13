#include "logger.h"
#include "mainwindow.h"
#include "note.h"
#include "notemanager.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

/**
 * Проверка ядра без запуска GUI: CRUD, сохранение в SQLite, перезагрузка
 * и все виды экспорта. Используется режимом --smoke-test. Результат
 * записывается в smoke_result.txt, код возврата 0 — успех, 1 — ошибка.
 */
static int runSmokeTest()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString dbPath = dir + QStringLiteral("/notekeeper_smoke.db");
    QFile::remove(dbPath);

    QString error;
    NoteManager manager;
    if (!manager.initialize(dbPath, &error)) {
        qCritical() << "SMOKE: init failed:" << error;
        return 1;
    }

    Note n1;
    n1.setTitle(QStringLiteral("Первая заметка"));
    n1.setText(QStringLiteral("Текст первой заметки."));
    n1.setTags(QStringList{QStringLiteral("работа"), QStringLiteral("идеи")});
    manager.addNote(n1);

    Note n2;
    n2.setTitle(QStringLiteral("Вторая заметка"));
    n2.setText(QStringLiteral("Текст второй заметки."));
    n2.setTags(QStringList{QStringLiteral("учёба")});
    manager.addNote(n2);

    if (manager.noteCount() != 2) {
        qCritical("SMOKE: wrong note count after add");
        return 1;
    }
    manager.save();

    // Перезагрузка из базы.
    NoteManager reloaded;
    if (!reloaded.initialize(dbPath, &error)) {
        qCritical() << "SMOKE: reload failed:" << error;
        return 1;
    }
    if (reloaded.noteCount() != 2) {
        qCritical("SMOKE: wrong note count after reload");
        return 1;
    }

    const bool jsonOk = reloaded.exportJson(dir + QStringLiteral("/smoke.json"), &error);
    const bool xmlOk = reloaded.exportXml(dir + QStringLiteral("/smoke.xml"), &error);
    const bool csvOk = reloaded.exportCsv(dir + QStringLiteral("/smoke.csv"), &error);
    const bool pdfOk = reloaded.exportPdf(dir + QStringLiteral("/smoke.pdf"), &error);

    const bool ok = jsonOk && xmlOk && csvOk && pdfOk;

    QFile result(dir + QStringLiteral("/smoke_result.txt"));
    if (result.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&result);
        out.setEncoding(QStringConverter::Utf8);
        out << "count=" << reloaded.noteCount() << '\n'
            << "json=" << jsonOk << '\n'
            << "xml=" << xmlOk << '\n'
            << "csv=" << csvOk << '\n'
            << "pdf=" << pdfOk << '\n'
            << "result=" << (ok ? "OK" : "FAIL") << '\n';
        result.close();
    }

    qInfo("SMOKE TEST %s", ok ? "OK" : "FAIL");
    return ok ? 0 : 1;
}

int main(int argc, char *argv[])
{
    // Глобальные идентификаторы приложения (используются QSettings,
    // QStandardPaths и т.д.).
    QCoreApplication::setOrganizationName(QStringLiteral("NoteKeeper"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("notekeeper.local"));
    QCoreApplication::setApplicationName(QStringLiteral("NoteKeeper"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    QApplication app(argc, argv);

    // Регистрация пользовательских типов для сигналов/слотов между потоками.
    qRegisterMetaType<Note>("Note");
    qRegisterMetaType<QList<Note>>("QList<Note>");

    // Логирование в файл (папка данных приложения, кросс-платформенно).
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    if (!Logger::install(dataDir + QStringLiteral("/log.txt")))
        qWarning() << "Не удалось открыть файл журнала";

    qInfo("=== Приложение NoteKeeper запущено ===");

    // Режим самопроверки ядра без GUI.
    if (app.arguments().contains(QStringLiteral("--smoke-test")))
        return runSmokeTest();

    MainWindow window;
    window.show();
    return app.exec();
}
