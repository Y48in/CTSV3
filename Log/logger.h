#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QString>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QMetaEnum>
#include <QTextStream>

class Logger : public QObject
{
    Q_OBJECT
public:
    static Logger& getInstance() {
        static Logger instance;  // Guaranteed to be destroyed and instantiated on first use
        return instance;
    }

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

    bool announceGrayMessages();
    void setAnnounceGrayMessages(bool newAnnounceGrayMessages);

    bool recordGrayMessages();
    void setRecordGrayMessages(bool newRecordGrayMessages);

    QDir logDir();
    void setLogDir(const QDir &newLogDir);

    bool initialize();

    void recordLog(LogDetails details);

signals:

public slots:

private:
    Logger(QObject *parent = nullptr);
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    QDir m_logDir;
    QDir todayLogDir;
    QFile logFile;
    QTextStream logStream;
    bool m_alwaysPrintToConsole {false};
    bool m_announceGrayMessages {false};
    bool m_recordGrayMessages {false};

};

#endif // LOGGER_H
