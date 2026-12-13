#ifndef NOTEREPOSITORY_H
#define NOTEREPOSITORY_H

#include "note.h"

#include <QList>
#include <QSqlDatabase>
#include <QString>

class QSqlTableModel;

/**
 * @brief Репозиторий для хранения заметок в базе данных SQLite.
 *
 * Инкапсулирует всю работу с QSqlDatabase/QSqlQuery: создание схемы,
 * запись и чтение заметок. Отделяет бизнес-логику (NoteManager) от
 * деталей хранения, что соответствует принципу единственной ответственности.
 * Файл базы размещается через QStandardPaths (см. NoteManager::initialize).
 */
class NoteRepository
{
public:
    NoteRepository();
    ~NoteRepository();

    /// Открывает (или создаёт) базу данных по указанному пути.
    bool open(const QString &dbPath, QString *error = nullptr);
    void close();
    bool isOpen() const;

    /// Создаёт таблицу заметок, если её ещё нет.
    bool createSchema(QString *error = nullptr);

    /// Атомарно сохраняет все заметки (транзакция: очистка + вставка).
    bool saveAll(const QList<Note> &notes, QString *error = nullptr);

    /// Загружает все заметки из базы (в порядке возрастания id).
    QList<Note> loadAll(QString *error = nullptr);

    QString databasePath() const { return m_dbPath; }

    /// Возвращает подключение для демонстрации QSqlTableModel (ЛР 11).
    QSqlDatabase database() const;

    /// Создаёт QSqlTableModel поверх таблицы notes (демонстрация ЛР 11).
    QSqlTableModel *createTableModel(QObject *parent = nullptr, QString *error = nullptr);

private:
    QString m_connectionName;
    QString m_dbPath;
};

#endif // NOTEREPOSITORY_H
