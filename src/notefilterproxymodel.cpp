#include "notefilterproxymodel.h"

#include "notemodel.h"

NoteFilterProxyModel::NoteFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
    setFilterKeyColumn(-1); // фильтрация по всем колонкам/ролям
}

void NoteFilterProxyModel::setFilterText(const QString &text)
{
    if (m_filterText == text)
        return;
    m_filterText = text;
    invalidateFilter();
}

void NoteFilterProxyModel::setFilterTag(const QString &tag)
{
    if (m_filterTag == tag)
        return;
    m_filterTag = tag;
    invalidateFilter();
}

bool NoteFilterProxyModel::filterAcceptsRow(int sourceRow,
                                            const QModelIndex &sourceParent) const
{
    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);

    // 1. Фильтр по тегу.
    if (!m_filterTag.isEmpty()) {
        const QStringList tags =
            sourceModel()->data(idx, NoteModel::TagsRole).toStringList();
        if (!tags.contains(m_filterTag, Qt::CaseInsensitive))
            return false;
    }

    // 2. Поиск по заголовку и тексту.
    if (!m_filterText.isEmpty()) {
        const QString title = sourceModel()->data(idx, NoteModel::TitleRole).toString();
        const QString text = sourceModel()->data(idx, NoteModel::TextRole).toString();
        const bool titleMatch = title.contains(m_filterText, Qt::CaseInsensitive);
        const bool textMatch = text.contains(m_filterText, Qt::CaseInsensitive);
        if (!titleMatch && !textMatch)
            return false;
    }

    return true;
}
