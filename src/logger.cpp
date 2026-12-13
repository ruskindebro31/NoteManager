#include "logger.h"

#include <QDateTime>
#include <QFile>
#include <QMutex>
#include <QTextStream>

namespace {
QFile *g_logFile = nullptr;
QTextStream *g_logStream = nullptr;
QMutex g_logMutex;
} // namespace

bool Logger::install(const QString &filePath)
{
    auto *file = new QFile(filePath);
    if (!file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        delete file;
        return false;
    }

    g_logFile = file;
    g_logStream = new QTextStream(g_logFile);
    g_logStream->setEncoding(QStringConverter::Utf8);

    qInstallMessageHandler(&Logger::messageHandler);
    qInfo("=== Логирование запущено ===");
    return true;
}

void Logger::messageHandler(QtMsgType type,
                            const QMessageLogContext &context,
                            const QString &msg)
{
    // Сериализация записи в файл из разных потоков.
    QMutexLocker locker(&g_logMutex);
    if (!g_logStream)
        return;

    QString level;
    switch (type) {
    case QtDebugMsg:
        level = QStringLiteral("DEBUG");
        break;
    case QtInfoMsg:
        level = QStringLiteral("INFO");
        break;
    case QtWarningMsg:
        level = QStringLiteral("WARNING");
        break;
    case QtCriticalMsg:
        level = QStringLiteral("CRITICAL");
        break;
    case QtFatalMsg:
        level = QStringLiteral("FATAL");
        break;
    }

    const QString time =
        QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    QString location;
    if (context.file)
        location = QStringLiteral("(%1:%2)").arg(QString::fromUtf8(context.file))
                       .arg(context.line);

    *g_logStream << time << QStringLiteral(" [") << level << QStringLiteral("] ")
                 << msg << QLatin1Char(' ') << location << QLatin1Char('\n');
    g_logStream->flush();

    if (type == QtFatalMsg)
        abort();
}
