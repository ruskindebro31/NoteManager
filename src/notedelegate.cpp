#include "notedelegate.h"

#include "notemodel.h"

#include <QPainter>
#include <QStyle>
#include <QTextOption>

namespace {
constexpr int kHorizontalMargin = 10;
constexpr int kVerticalMargin = 8;
constexpr int kLineSpacing = 4;
constexpr int kMaxTextLines = 2;
} // namespace

NoteDelegate::NoteDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void NoteDelegate::paint(QPainter *painter,
                         const QStyleOptionViewItem &option,
                         const QModelIndex &index) const
{
    painter->save();

    // Фон: выделение или обычный.
    if (option.state & QStyle::State_Selected)
        painter->fillRect(option.rect, option.palette.highlight());
    else if (option.state & QStyle::State_MouseOver)
        painter->fillRect(option.rect, option.palette.alternateBase());

    const QColor titleColor = (option.state & QStyle::State_Selected)
                                  ? option.palette.highlightedText().color()
                                  : option.palette.text().color();
    const QColor secondaryColor = (option.state & QStyle::State_Selected)
                                      ? option.palette.highlightedText().color()
                                      : option.palette.placeholderText().color();

    const QString title = index.data(NoteModel::TitleRole).toString();
    const QString text = index.data(NoteModel::TextRole).toString();
    const QString tags = index.data(NoteModel::TagsStringRole).toString();
    const QDateTime modified = index.data(NoteModel::ModifiedRole).toDateTime();
    const QString dateText =
        modified.isValid() ? modified.toString(QStringLiteral("dd.MM.yyyy HH:mm"))
                           : QString();

    const QRect contentRect = option.rect.adjusted(kHorizontalMargin, kVerticalMargin,
                                                   -kHorizontalMargin, -kVerticalMargin);

    QFont titleFont = option.font;
    titleFont.setBold(true);
    QFontMetrics titleMetrics(titleFont);
    const QRect titleRect = contentRect.adjusted(0, 0, 0, 0);
    const QString elidedTitle = titleMetrics.elidedText(title, Qt::ElideRight,
                                                        contentRect.width());
    painter->setFont(titleFont);
    painter->setPen(titleColor);
    painter->drawText(titleRect, Qt::AlignLeft | Qt::AlignTop, elidedTitle);

    // Строка «теги · дата».
    int y = contentRect.top() + titleMetrics.height() + kLineSpacing;
    QFont secondaryFont = option.font;
    secondaryFont.setPointSizeF(secondaryFont.pointSizeF() * 0.9);
    QFontMetrics secondaryMetrics(secondaryFont);
    painter->setFont(secondaryFont);
    painter->setPen(QPen(option.palette.link().color()));
    const QString metaLine = tags.isEmpty() ? dateText
                                            : tags + QStringLiteral("  ·  ") + dateText;
    const QString elidedMeta =
        secondaryMetrics.elidedText(metaLine, Qt::ElideRight, contentRect.width());
    painter->drawText(QRect(contentRect.left(), y, contentRect.width(),
                            secondaryMetrics.height()),
                      Qt::AlignLeft | Qt::AlignTop, elidedMeta);

    // Несколько строк текста.
    if (!text.isEmpty()) {
        y += secondaryMetrics.height() + kLineSpacing;
        painter->setPen(secondaryColor);
        const QString singleLine = text.simplified();
        const QString wrapped = secondaryMetrics.elidedText(
            singleLine, Qt::ElideRight,
            contentRect.width() * kMaxTextLines); // грубое ограничение длины
        painter->drawText(QRect(contentRect.left(), y, contentRect.width(),
                                secondaryMetrics.height() * kMaxTextLines),
                          Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, wrapped);
    }

    painter->restore();
}

QSize NoteDelegate::sizeHint(const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    return QSize(option.rect.width(), contentHeight(option, index));
}

int NoteDelegate::contentHeight(const QStyleOptionViewItem &option,
                                const QModelIndex &index) const
{
    QFont titleFont = option.font;
    titleFont.setBold(true);
    QFontMetrics titleMetrics(titleFont);

    QFont secondaryFont = option.font;
    secondaryFont.setPointSizeF(secondaryFont.pointSizeF() * 0.9);
    QFontMetrics secondaryMetrics(secondaryFont);

    const bool hasText = !index.data(NoteModel::TextRole).toString().isEmpty();
    const int textLines = hasText ? kMaxTextLines : 0;

    return 2 * kVerticalMargin + titleMetrics.height() + kLineSpacing +
           secondaryMetrics.height() +
           (textLines > 0 ? kLineSpacing + secondaryMetrics.height() * textLines : 0);
}
