#ifndef QUOTECLIENT_H
#define QUOTECLIENT_H

#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;

/**
 * @brief HTTP-клиент для получения данных из внешнего API.
 *
 * Отправляет асинхронный GET-запрос через QNetworkAccessManager (запрос
 * не блокирует GUI), парсит ответ JSON через QJsonDocument и излучает
 * сигналы. Реализует кэширование ответа в файл: при отсутствии сети
 * используется последний сохранённый ответ (с пометкой «из кэша»).
 */
class QuoteClient : public QObject
{
    Q_OBJECT

public:
    explicit QuoteClient(QObject *parent = nullptr);

public slots:
    /// Запрашивает цитату у внешнего API (с фолбэком на кэш).
    void fetchQuote();

signals:
    void quoteReceived(const QString &content, const QString &author);
    void errorOccurred(const QString &message);

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    /// Разбирает JSON-ответ API в пару (текст, автор).
    static bool parseQuote(const QByteArray &data, QString *content, QString *author);
    static QString cachePath();
    bool loadCache(QString *content, QString *author);

    QNetworkAccessManager *m_nam = nullptr;
};

#endif // QUOTECLIENT_H
