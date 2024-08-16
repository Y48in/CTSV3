#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QString>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QMetaEnum>
#include <QTextStream>
#include <QMetaType>

class Logger : public QObject
{
    Q_OBJECT
public:
    explicit Logger(QObject *parent = nullptr);

    enum LogSeverity {
        Red,
        Yellow,
        Green,
        Gray,
    };
    Q_ENUM(LogSeverity)

    enum LogCategory {
        Informational,
        Infrastructural,
        Operational,
        ProgrammerDebug
    };
    Q_ENUM(LogCategory)

    struct LogDetails {
        LogDetails() {}
        LogDetails(QString source, LogSeverity severity, LogCategory category, QString message)
            : source(source), severity(severity), category(category), message(message)
        {}
        QString source;
        LogSeverity severity {Green};
        LogCategory category {ProgrammerDebug};
        QString message;
    };

    static bool announceGrayMessages();
    static void setAnnounceGrayMessages(bool newAnnounceGrayMessages);

    static bool recordGrayMessages();
    static void setRecordGrayMessages(bool newRecordGrayMessages);

    static QDir logDir();
    static void setLogDir(const QDir &newLogDir);

    static bool initialize();

    static void recordLog(LogDetails details);

signals:

public slots:

private:
    static QDir m_logDir;
    static QDir todayLogDir;
    static QFile logFile;
    static QTextStream logStream;
    static bool m_alwaysPrintToConsole;
    static bool m_announceGrayMessages;
    static bool m_recordGrayMessages;

};

#endif // LOGGER_H
