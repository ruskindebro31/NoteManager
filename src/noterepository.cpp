#include "noterepository.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QVariant>

namespace {
constexpr const char *kTableName = "notes";
} // namespace

NoteRepository::NoteRepository()
    : m_connectionName(QStringLiteral("notekeeper_connection"))
{
}

NoteRepository::~NoteRepository()
{
    close();
}

bool NoteRepository::open(const QString &dbPath, QString *error)
{
    m_dbPath = dbPath;

    // Переиспользуем уже существующее соединение, иначе создаём новое.
    QSqlDatabase db;
    if (QSqlDatabase::contains(m_connectionName))
        db = QSqlDatabase::database(m_connectionName);
    else
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);

    db.setDatabaseName(dbPath);
    if (!db.open()) {
        if (error)
            *error = db.lastError().text();
        return false;
    }
    return true;
}

void NoteRepository::close()
{
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool NoteRepository::isOpen() const
{
    return QSqlDatabase::contains(m_connectionName) &&
           QSqlDatabase::database(m_connectionName).isOpen();
}

bool NoteRepository::createSchema(QString *error)
{
    QSqlDatabase db = database();
    QSqlQuery query(db);
    const QString sql = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS %1 ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT NOT NULL,"
        "text TEXT,"
        "tags TEXT,"
        "created TEXT,"
        "modified TEXT)")
                            .arg(QString::fromLatin1(kTableName));
    if (!query.exec(sql)) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

bool NoteRepository::saveAll(const QList<Note> &notes, QString *error)
{
    QSqlDatabase db = database();
    if (!db.isOpen()) {
        if (error)
            *error = QStringLiteral("База данных не открыта");
        return false;
    }

    // Транзакция гарантирует целостность данных при массовой записи.
    if (!db.transaction()) {
        if (error)
            *error = db.lastError().text();
        return false;
    }

    QSqlQuery clearQuery(db);
    const QString clearSql =
        QStringLiteral("DELETE FROM %1").arg(QString::fromLatin1(kTableName));
    if (!clearQuery.exec(clearSql)) {
        if (error)
            *error = clearQuery.lastError().text();
        db.rollback();
        return false;
    }

    QSqlQuery insertQuery(db);
    insertQuery.prepare(QStringLiteral(
        "INSERT INTO %1 (id, title, text, tags, created, modified) "
        "VALUES (:id, :title, :text, :tags, :created, :modified)")
                            .arg(QString::fromLatin1(kTableName)));

    for (const Note &note : notes) {
        insertQuery.bindValue(QStringLiteral(":id"), note.id());
        insertQuery.bindValue(QStringLiteral(":title"), note.title());
        insertQuery.bindValue(QStringLiteral(":text"), note.text());
        insertQuery.bindValue(QStringLiteral(":tags"),
                              QString::fromUtf8(
                                  QJsonDocument(QJsonArray::fromStringList(note.tags()))
                                      .toJson(QJsonDocument::Compact)));
        insertQuery.bindValue(QStringLiteral(":created"),
                              note.created().toString(Qt::ISODate));
        insertQuery.bindValue(QStringLiteral(":modified"),
                              note.modified().toString(Qt::ISODate));
        if (!insertQuery.exec()) {
            if (error)
                *error = insertQuery.lastError().text();
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        if (error)
            *error = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

QList<Note> NoteRepository::loadAll(QString *error)
{
    QList<Note> result;
    QSqlDatabase db = database();
    if (!db.isOpen()) {
        if (error)
            *error = QStringLiteral("База данных не открыта");
        return result;
    }

    QSqlQuery query(db);
    const QString sql = QStringLiteral(
        "SELECT id, title, text, tags, created, modified FROM %1 ORDER BY id")
                            .arg(QString::fromLatin1(kTableName));
    if (!query.exec(sql)) {
        if (error)
            *error = query.lastError().text();
        return result;
    }

    while (query.next()) {
        Note note;
        note.setId(query.value(0).toULongLong());
        note.setTitle(query.value(1).toString());
        note.setText(query.value(2).toString());

        // Теги хранятся в поле как компактный JSON-массив.
        const QJsonDocument tagsDoc =
            QJsonDocument::fromJson(query.value(3).toString().toUtf8());
        QStringList tags;
        for (const auto &tag : tagsDoc.array())
            tags << tag.toString();
        note.setTags(tags);

        note.setCreated(QDateTime::fromString(query.value(4).toString(), Qt::ISODate));
        note.setModified(QDateTime::fromString(query.value(5).toString(), Qt::ISODate));
        result << note;
    }
    return result;
}

QSqlDatabase NoteRepository::database() const
{
    return QSqlDatabase::database(m_connectionName);
}

QSqlTableModel *NoteRepository::createTableModel(QObject *parent, QString *error)
{
    auto *model = new QSqlTableModel(parent, database());
    model->setTable(QString::fromLatin1(kTableName));
    model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    if (!model->select()) {
        if (error)
            *error = model->lastError().text();
    }
    return model;
}
