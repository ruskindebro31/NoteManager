#ifndef NOTEMODEL_H
#define NOTEMODEL_H

#include "note.h"

#include <QAbstractListModel>
#include <QList>

/**
 * @brief Модель списка заметок (архитектура Model-View).
 *
 * Хранит все заметки в памяти и предоставляет данные представлению
 * (QListView) через стандартные роли. Реализует операции CRUD с
 * корректной генерацией сигналов begin/end для обновления представления.
 * Использование QAbstractListModel (вместо QListWidget) отделяет данные
 * от их отображения — это центральная идея Model-View.
 */
class NoteModel : public QAbstractListModel
{
    Q_OBJECT

public:
    /// Роли данных, доступные представлению и делегату.
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        TextRole,
        TagsRole,
        TagsStringRole,
        CreatedRole,
        ModifiedRole
    };

    explicit NoteModel(QObject *parent = nullptr);

    // ── Реализация QAbstractListModel ─────────────────────────
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // ── Операции CRUD ─────────────────────────────────────────
    void addNote(const Note &note);
    void removeNote(int row);
    void updateNote(int row, const Note &note);
    void clear();

    // ── Доступ к данным ───────────────────────────────────────
    const QList<Note> &notes() const { return m_notes; }
    Note noteAt(int row) const;
    int count() const { return m_notes.size(); }
    int rowOfId(quint64 id) const;

    /// Заменяет всё содержимое модели (используется при загрузке).
    void setNotes(const QList<Note> &notes);

private:
    QList<Note> m_notes;
};

#endif // NOTEMODEL_H
