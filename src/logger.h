#ifndef LOGGER_H
#define LOGGER_H

#include <QtGlobal>

/**
 * @brief Утилита настройки логирования приложения в файл.
 *
 * Устанавливает глобальный обработчик сообщений через
 * qInstallMessageHandler(), который записывает все qDebug/qInfo/qWarning/
 * qCritical сообщения с меткой времени и уровнем в файл log.txt.
 * Логирование работает и в Release-сборке (в отличие от Q_ASSERT).
 */
class Logger
{
public:
    /// Устанавливает обработчик и открывает файл журнала.
    static bool install(const QString &filePath);

private:
    static void messageHandler(QtMsgType type,
                               const QMessageLogContext &context,
                               const QString &msg);
};

#endif // LOGGER_H
