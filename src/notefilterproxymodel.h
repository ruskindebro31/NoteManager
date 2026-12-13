#ifndef NOTEFILTERPROXYMODEL_H
#define NOTEFILTERPROXYMODEL_H

#include <QSortFilterProxyModel>

/**
 * @brief Прокси-модель для поиска и фильтрации заметок.
 *
 * Реализует поиск по заголовку/тексту (без учёта регистра) и
 * фильтрацию по тегу. Использование QSortFilterProxyModel позволяет
 * фильтровать данные, не изменяя исходную модель — ещё одна демонстрация
 * преимущества архитектуры Model-View.
 */
class NoteFilterProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit NoteFilterProxyModel(QObject *parent = nullptr);

    /// Устанавливает поисковую строку (по заголовку и тексту).
    void setFilterText(const QString &text);
    /// Устанавливает тег, по которому фильтруются заметки.
    void setFilterTag(const QString &tag);

    QString filterText() const { return m_filterText; }
    QString filterTag() const { return m_filterTag; }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_filterText;
    QString m_filterTag;
};

#endif // NOTEFILTERPROXYMODEL_H
