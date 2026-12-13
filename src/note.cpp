#include "note.h"

#include <QJsonArray>

Note::Note() = default;

Note::Note(quint64 id,
           const QString &title,
           const QString &text,
           const QStringList &tags,
           const QDateTime &created,
           const QDateTime &modified)
    : m_id(id)
    , m_title(title)
    , m_text(text)
    , m_tags(tags)
    , m_created(created)
    , m_modified(modified)
{
}

QJsonObject Note::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), QString::number(m_id));
    obj.insert(QStringLiteral("title"), m_title);
    obj.insert(QStringLiteral("text"), m_text);
    obj.insert(QStringLiteral("tags"), QJsonArray::fromStringList(m_tags));
    obj.insert(QStringLiteral("created"), m_created.toString(Qt::ISODate));
    obj.insert(QStringLiteral("modified"), m_modified.toString(Qt::ISODate));
    return obj;
}

Note Note::fromJson(const QJsonObject &obj)
{
    Note note;
    note.m_id = obj.value(QStringLiteral("id")).toString().toULongLong();
    note.m_title = obj.value(QStringLiteral("title")).toString();
    note.m_text = obj.value(QStringLiteral("text")).toString();

    const QJsonArray tags = obj.value(QStringLiteral("tags")).toArray();
    QStringList list;
    list.reserve(tags.size());
    for (const auto &tag : tags)
        list << tag.toString();
    note.m_tags = list;

    note.m_created =
        QDateTime::fromString(obj.value(QStringLiteral("created")).toString(), Qt::ISODate);
    note.m_modified =
        QDateTime::fromString(obj.value(QStringLiteral("modified")).toString(), Qt::ISODate);
    return note;
}
