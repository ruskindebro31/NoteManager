#include "importworker.h"

#include <QFile>
#include <QTextStream>

ImportWorker::ImportWorker(QObject *parent)
    : QObject(parent)
{
}

void ImportWorker::cancel()
{
    m_cancelled.store(true);
}

void ImportWorker::run(const QString &filePath)
{
    m_cancelled.store(false);

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit errorOccurred(file.errorString());
        return;
    }

    QList<Note> notes;
    const QDateTime now = QDateTime::currentDateTime();

    QTextStream in(&file);
    in.setAutoDetectUnicode(true);

    const qint64 totalBytes = file.size();
    qint64 processedBytes = 0;
    int lastPercent = -1;

    QString line;
    while (in.readLineInto(&line)) {
        processedBytes += line.size() + 1; // +1 символ перевода строки

        // Периодическая проверка отмены, чтобы не блокировать завершение.
        if (m_cancelled.load()) {
            file.close();
            return;
        }

        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty())
            continue;

        // Формат строки: заголовок \t текст \t теги
        const QStringList parts = trimmed.split(QLatin1Char('\t'));
        if (parts.first().trimmed().isEmpty())
            continue;

        Note note;
        note.setTitle(parts.value(0).trimmed());
        note.setText(parts.value(1));
        if (parts.size() > 2) {
            QStringList tags;
            const QStringList raw =
                parts.value(2).split(QLatin1Char(','), Qt::SkipEmptyParts);
            for (const QString &tag : raw) {
                const QString t = tag.trimmed();
                if (!t.isEmpty())
                    tags << t;
            }
            note.setTags(tags);
        }
        note.setCreated(now);
        note.setModified(now);
        notes << note;

        const int percent =
            totalBytes > 0 ? static_cast<int>(processedBytes * 100 / totalBytes) : 0;
        if (percent != lastPercent) {
            lastPercent = percent;
            emit progressChanged(percent);
        }
    }

    file.close();
    emit progressChanged(100);
    emit finished(notes);
}
