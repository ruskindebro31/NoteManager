#ifndef NOTE_H
#define NOTE_H

#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QStringList>

/**
 * @brief Класс-значение, описывающий одну заметку.
 *
 * Заметка — ключевая сущность сквозного проекта «Менеджер заметок»
 * (вариант 1). Содержит заголовок, текст, список тегов и метки времени
 * создания и последнего изменения. Является «чистой» структурой данных
 * и не зависит от интерфейса и хранилища.
 */
class Note
{
public:
    Note();
    Note(quint64 id,
         const QString &title,
         const QString &text,
         const QStringList &tags,
         const QDateTime &created,
         const QDateTime &modified);

    // ── Геттеры / сеттеры ─────────────────────────────────────
    quint64 id() const { return m_id; }
    void setId(quint64 id) { m_id = id; }

    QString title() const { return m_title; }
    void setTitle(const QString &title) { m_title = title; }

    QString text() const { return m_text; }
    void setText(const QString &text) { m_text = text; }

    QStringList tags() const { return m_tags; }
    void setTags(const QStringList &tags) { m_tags = tags; }

    QDateTime created() const { return m_created; }
    void setCreated(const QDateTime &created) { m_created = created; }

    QDateTime modified() const { return m_modified; }
    void setModified(const QDateTime &modified) { m_modified = modified; }

    /// Удобное строковое представление тегов («работа, учёба»).
    QString tagsString() const { return m_tags.join(QStringLiteral(", ")); }

    /// Сериализация заметки в JSON-объект (используется для экспорта/импорта).
    QJsonObject toJson() const;

    /// Десериализация заметки из JSON-объекта.
    static Note fromJson(const QJsonObject &obj);

private:
    quint64 m_id = 0;
    QString m_title;
    QString m_text;
    QStringList m_tags;
    QDateTime m_created;
    QDateTime m_modified;
};

// Регистрация типов для передачи через сигналы/слоты между потоками
// (QueuedConnection) и для хранения в QVariant.
Q_DECLARE_METATYPE(Note)
Q_DECLARE_METATYPE(QList<Note>)

#endif // NOTE_H
