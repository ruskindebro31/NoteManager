#ifndef IMPORTWORKER_H
#define IMPORTWORKER_H

#include "note.h"

#include <QObject>

#include <atomic>

/**
 * @brief Рабочий объект для фонового импорта заметок из большого файла.
 *
 * Не наследует QThread, а перемещается в поток через moveToThread() —
 * рекомендуемый подход в Qt. Длительный разбор файла выполняется в
 * отдельном потоке, прогресс передаётся в GUI через сигналы (это даёт
 * тип соединения Qt::QueuedConnection автоматически).
 *
 * Формат файла: одна заметка на строку, поля разделены табуляцией:
 *   заголовок\tтекст\tтег1,тег2
 */
class ImportWorker : public QObject
{
    Q_OBJECT

public:
    explicit ImportWorker(QObject *parent = nullptr);

    /// Запрашивает отмену операции (потокобезопасно).
    void cancel();

public slots:
    /// Запускает разбор файла (вызывается в потоке-исполнителе).
    void run(const QString &filePath);

signals:
    void progressChanged(int percent);
    void finished(const QList<Note> &notes);
    void errorOccurred(const QString &message);

private:
    std::atomic<bool> m_cancelled{false};
};

#endif // IMPORTWORKER_H
