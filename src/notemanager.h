#ifndef NOTEMANAGER_H
#define NOTEMANAGER_H

#include "noterepository.h"

#include <QObject>
#include <QSqlDatabase>

class NoteModel;
class QTimer;

/**
 * @brief Ядро бизнес-логики приложения «Менеджер заметок».
 *
 * Аналог класса Calculator из вводной лабораторной работы: класс-ядро,
 * построенный на QObject, сигналах и слотах. Владеет моделью данных
 * (NoteModel), таймером автосохранения (QTimer) и репозиторием SQLite.
 * Предоставляет операции CRUD как слоты и уведомляет об изменениях
 * через сигналы, отделяя логику от интерфейса (паттерн Observer).
 */
class NoteManager : public QObject
{
    Q_OBJECT

public:
    explicit NoteManager(QObject *parent = nullptr);
    ~NoteManager() override;

    NoteModel *model() const { return m_model; }
    int noteCount() const;

    /// Инициализирует хранилище и загружает заметки из базы.
    bool initialize(const QString &dbPath, QString *error = nullptr);

    QString databasePath() const { return m_repository.databasePath(); }
    QSqlDatabase database() const { return m_repository.database(); }

    // ── Автосохранение ────────────────────────────────────────
    int autosaveInterval() const { return m_autosaveIntervalSeconds; }
    bool autosaveEnabled() const { return m_autosaveEnabled; }

    // ── Экспорт / импорт (возвращают true при успехе) ─────────
    bool exportJson(const QString &filePath, QString *error = nullptr) const;
    bool importJson(const QString &filePath, QString *error = nullptr);
    bool exportXml(const QString &filePath, QString *error = nullptr) const;
    bool exportCsv(const QString &filePath, QString *error = nullptr) const;
    bool exportPdf(const QString &filePath, QString *error = nullptr) const;

    /// Формирует HTML-представление всех заметок (для PDF-экспорта).
    QString toHtml() const;

public slots:
    void addNote(const Note &note);
    void removeNoteAt(int row);
    void updateNoteAt(int row, const Note &note);
    void clearNotes();
    void save();
    void load();
    void setAutosaveEnabled(bool enabled);
    void setAutosaveInterval(int seconds);

signals:
    void noteAdded(int row);
    void noteRemoved(int row);
    void noteUpdated(int row);
    void notesCleared();
    void saved();
    void loaded(int count);
    void errorOccurred(const QString &message);
    void statusMessage(const QString &message);

private:
    /// Возвращает уникальный идентификатор для новой заметки.
    quint64 generateUniqueId() const;

    NoteModel *m_model = nullptr;
    QTimer *m_autosaveTimer = nullptr;
    NoteRepository m_repository;
    bool m_autosaveEnabled = true;
    int m_autosaveIntervalSeconds = 60;
};

#endif // NOTEMANAGER_H
