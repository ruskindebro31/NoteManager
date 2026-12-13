#include "notemodel.h"

NoteModel::NoteModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int NoteModel::rowCount(const QModelIndex &parent) const
{
    // Корневой индекс — размер списка; дочерних индексов у плоской модели нет.
    return parent.isValid() ? 0 : m_notes.size();
}

QVariant NoteModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_notes.size())
        return QVariant();

    const Note &note = m_notes.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole:
        return note.title();
    case TextRole:
        return note.text();
    case TagsRole:
        return note.tags();
    case TagsStringRole:
        return note.tagsString();
    case CreatedRole:
        return note.created();
    case ModifiedRole:
        return note.modified();
    case IdRole:
        return QString::number(note.id());
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> NoteModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "id";
    roles[TitleRole] = "title";
    roles[TextRole] = "text";
    roles[TagsRole] = "tags";
    roles[TagsStringRole] = "tagsString";
    roles[CreatedRole] = "created";
    roles[ModifiedRole] = "modified";
    return roles;
}

void NoteModel::addNote(const Note &note)
{
    const int row = m_notes.size();
    beginInsertRows(QModelIndex(), row, row);
    m_notes.append(note);
    endInsertRows();
}

void NoteModel::removeNote(int row)
{
    if (row < 0 || row >= m_notes.size())
        return;
    beginRemoveRows(QModelIndex(), row, row);
    m_notes.removeAt(row);
    endRemoveRows();
}

void NoteModel::updateNote(int row, const Note &note)
{
    if (row < 0 || row >= m_notes.size())
        return;
    m_notes[row] = note;
    emit dataChanged(index(row), index(row));
}

void NoteModel::clear()
{
    if (m_notes.isEmpty())
        return;
    beginResetModel();
    m_notes.clear();
    endResetModel();
}

Note NoteModel::noteAt(int row) const
{
    // Инвариант: индекс должен быть в пределах списка (Q_ASSERT активен в Debug).
    Q_ASSERT(row >= 0 && row < m_notes.size());
    if (row < 0 || row >= m_notes.size())
        return Note();
    return m_notes.at(row);
}

int NoteModel::rowOfId(quint64 id) const
{
    for (int i = 0; i < m_notes.size(); ++i) {
        if (m_notes.at(i).id() == id)
            return i;
    }
    return -1;
}

void NoteModel::setNotes(const QList<Note> &notes)
{
    beginResetModel();
    m_notes = notes;
    endResetModel();
}
