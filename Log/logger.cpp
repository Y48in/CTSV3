#include "logger.h"

Logger::Logger()
{
    qRegisterMetaType<Logger::LogDetails>("Logger::LogDetails");
    initialize();
}

bool Logger::announceGrayMessages()
{
    return m_announceGrayMessages;
}

void Logger::setAnnounceGrayMessages(bool newAnnounceGrayMessages)
{
    m_announceGrayMessages = newAnnounceGrayMessages;
}

bool Logger::recordGrayMessages()
{
    return m_recordGrayMessages;
}

void Logger::setRecordGrayMessages(bool newRecordGrayMessages)
{
    m_recordGrayMessages = newRecordGrayMessages;
}

QDir Logger::logDir()
{
    return m_logDir;
}

void Logger::setLogDir(const QDir &newLogDir)
{
    m_logDir = newLogDir;
}

bool Logger::initialize()
{
    m_logDir.setPath("Log");
    logStream.setDevice(&logFile);
    if(!m_logDir.mkpath("."))
    {
        recordLog(LogDetails("Logger", LogSeverity::Yellow, LogCategory::Infrastructural, QStringLiteral("Cannot create directory path %1").arg(m_logDir.path())));
        return false;
    }
    auto currentTime = QDateTime::currentDateTime();
    todayLogDir.setPath(QStringLiteral("%1/%2").arg(m_logDir.path(), currentTime.toString("yyyy-MM-dd")));
    if(!todayLogDir.mkpath("."))
    {
        recordLog(LogDetails("Logger", LogSeverity::Yellow, LogCategory::Infrastructural, QStringLiteral("Cannot create directory path %1").arg(todayLogDir.path())));
        return false;
    }
    logFile.setFileName(todayLogDir.filePath(QStringLiteral("%1.log").arg(currentTime.toString("hh.mm.ss"))));
    if(!logFile.open(QIODeviceBase::WriteOnly | QIODeviceBase::Text | QIODeviceBase::Truncate))
    {
        recordLog(LogDetails("Logger", LogSeverity::Yellow, LogCategory::Infrastructural, QStringLiteral("Cannot open file %1").arg(logFile.fileName())));
        return false;
    }
    return true;
}

void Logger::recordLog(LogDetails details)
{
    if(details.source == "BingX")
        return;
    // for multi-thread
    // static QMutex mutex;
    // QMutexLocker locker(&mutex);
    static QMetaEnum severityMetaEnum = QMetaEnum::fromType<LogSeverity>();
    static QMetaEnum categoryMetaEnum = QMetaEnum::fromType<LogCategory>();
    QString finalMessage = QStringLiteral("%1 [%2] %3 %4: %5").arg(QDateTime::currentDateTime().toString("hh:mm:ss.zzz"), details.source, severityMetaEnum.valueToKey(details.severity), categoryMetaEnum.valueToKey(details.category), details.message);

    if(details.severity == LogSeverity::Red || details.severity == LogSeverity::Yellow)
        m_lastErrorString = finalMessage;

    bool recorded = false;
    if(logFile.isOpen())
    {
        bool recordMessage = true;
        if(details.severity == LogSeverity::Gray && !m_recordGrayMessages)
            recordMessage = false;
        if(recordMessage)
        {
            logStream << finalMessage;
            Qt::endl(logStream);
            recorded = true;
        }
    }
    if(m_announceToConsole || !recorded)
    {
        if(details.severity == LogSeverity::Gray && !m_announceGrayMessages)
            return;
        qDebug().noquote() << finalMessage;
    }
}
