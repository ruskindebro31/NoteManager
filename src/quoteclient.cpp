#include "quoteclient.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>

namespace {
const QUrl kQuoteUrl(QStringLiteral("https://api.quotable.io/random"));
const QString kCacheFileName = QStringLiteral("quote_cache.json");
} // namespace

QuoteClient::QuoteClient(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
}

void QuoteClient::fetchQuote()
{
    QNetworkRequest request(kQuoteUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("NoteKeeper/1.0"));
    request.setTransferTimeout(10000); // таймаут 10 секунд

    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [this, reply]() { onReplyFinished(reply); });
}

void QuoteClient::onReplyFinished(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        // Фолбэк: пробуем загрузить последний ответ из кэша.
        QString content;
        QString author;
        if (loadCache(&content, &author)) {
            emit quoteReceived(content, author + QStringLiteral(" (из кэша)"));
            return;
        }
        emit errorOccurred(reply->errorString());
        return;
    }

    const QByteArray data = reply->readAll();

    QString content;
    QString author;
    if (!parseQuote(data, &content, &author)) {
        emit errorOccurred(QStringLiteral("Не удалось разобрать JSON-ответ API"));
        return;
    }

    // Сохраняем ответ в кэш для работы без интернета.
    QFile file(cachePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(data);
        file.close();
    }

    emit quoteReceived(content, author);
}

bool QuoteClient::parseQuote(const QByteArray &data, QString *content, QString *author)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return false;

    const QJsonObject obj = doc.object();
    *content = obj.value(QStringLiteral("content")).toString();
    if (content->isEmpty())
        *content = obj.value(QStringLiteral("quote")).toString();
    *author = obj.value(QStringLiteral("author")).toString();

    return !content->isEmpty();
}

QString QuoteClient::cachePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dir + QLatin1Char('/') + kCacheFileName;
}

bool QuoteClient::loadCache(QString *content, QString *author)
{
    QFile file(cachePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    const bool ok = parseQuote(file.readAll(), content, author);
    file.close();
    return ok;
}
