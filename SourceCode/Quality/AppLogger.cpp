#include "Quality/AppLogger.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>

#include <algorithm>

namespace
{
    constexpr int kMaximumStreamBytes = 64 * 1024;

    QString boundedText(const QByteArray& data)
    {
        if (data.size() <= kMaximumStreamBytes)
            return QString::fromUtf8(data);
        return QString::fromUtf8(data.left(kMaximumStreamBytes)) +
               QStringLiteral("\n...[truncated %1 bytes]").arg(data.size() - kMaximumStreamBytes);
    }
}

namespace TAS
{
    AppLogger::AppLogger(const QString& logDirectory)
        : m_logDirectory(logDirectory)
    {
    }

    void AppLogger::setLogDirectory(const QString& logDirectory)
    {
        m_logDirectory = logDirectory;
    }

    bool AppLogger::log(LogLevel level,
                        const QString& module,
                        const QString& action,
                        const QString& code,
                        const QString& message,
                        const QString& details,
                        QString* error)
    {
        if (error)
            error->clear();
        LogEntry entry;
        entry.timestampUtc = QDateTime::currentDateTimeUtc();
        entry.level = level;
        entry.module = module;
        entry.action = action;
        entry.code = code;
        entry.message = message;
        entry.details = details;
        m_entries.append(entry);
        return appendToDisk(entry, error);
    }

    bool AppLogger::logSolverRun(const QString& solverName,
                                 const QString& command,
                                 const QString& workingDirectory,
                                 int exitCode,
                                 bool normalExit,
                                 bool timedOut,
                                 qint64 elapsedMs,
                                 const QByteArray& standardOutput,
                                 const QByteArray& standardError,
                                 QString* error)
    {
        const bool failed = timedOut || !normalExit || exitCode != 0;
        QJsonObject detailObject;
        detailObject.insert(QStringLiteral("solver"), solverName);
        detailObject.insert(QStringLiteral("command"), command);
        detailObject.insert(QStringLiteral("workingDirectory"), workingDirectory);
        detailObject.insert(QStringLiteral("exitCode"), exitCode);
        detailObject.insert(QStringLiteral("normalExit"), normalExit);
        detailObject.insert(QStringLiteral("timedOut"), timedOut);
        detailObject.insert(QStringLiteral("elapsedMs"), static_cast<double>(elapsedMs));
        detailObject.insert(QStringLiteral("stdout"), boundedText(standardOutput));
        detailObject.insert(QStringLiteral("stderr"), boundedText(standardError));

        QString message;
        if (timedOut)
            message = QStringLiteral("%1 求解超时，耗时 %2 ms。").arg(solverName).arg(elapsedMs);
        else if (failed)
            message = QStringLiteral("%1 求解失败，退出码 %2，耗时 %3 ms。")
                          .arg(solverName).arg(exitCode).arg(elapsedMs);
        else
            message = QStringLiteral("%1 求解完成，耗时 %2 ms。").arg(solverName).arg(elapsedMs);

        return log(failed ? LogLevel::Error : LogLevel::Info,
                   QStringLiteral("solver"),
                   QStringLiteral("run"),
                   failed ? QStringLiteral("SOLVER_RUN_FAILED") : QStringLiteral("SOLVER_RUN_OK"),
                   message,
                   QString::fromUtf8(QJsonDocument(detailObject).toJson(QJsonDocument::Compact)),
                   error);
    }

    QString AppLogger::logFilePath(const QDate& utcDate) const
    {
        if (m_logDirectory.trimmed().isEmpty())
            return QString();
        return QDir(m_logDirectory).filePath(
            QStringLiteral("tas-%1.log").arg(utcDate.toString(QStringLiteral("yyyyMMdd"))));
    }

    QString AppLogger::levelKey(LogLevel level)
    {
        switch (level)
        {
        case LogLevel::Debug: return QStringLiteral("debug");
        case LogLevel::Info: return QStringLiteral("info");
        case LogLevel::Warning: return QStringLiteral("warning");
        case LogLevel::Error: return QStringLiteral("error");
        }
        return QStringLiteral("unknown");
    }

    QJsonObject AppLogger::toJson(const LogEntry& entry)
    {
        QJsonObject object;
        object.insert(QStringLiteral("timestampUtc"),
                      entry.timestampUtc.toUTC().toString(Qt::ISODateWithMs));
        object.insert(QStringLiteral("level"), levelKey(entry.level));
        object.insert(QStringLiteral("module"), entry.module);
        object.insert(QStringLiteral("action"), entry.action);
        object.insert(QStringLiteral("code"), entry.code);
        object.insert(QStringLiteral("message"), entry.message);
        object.insert(QStringLiteral("details"), entry.details);
        return object;
    }

    bool AppLogger::appendToDisk(const LogEntry& entry, QString* error)
    {
        if (m_logDirectory.trimmed().isEmpty())
            return true;
        if (!QDir().mkpath(m_logDirectory))
        {
            if (error)
                *error = QStringLiteral("无法创建日志目录：%1").arg(m_logDirectory);
            return false;
        }

        const QString path = logFilePath(entry.timestampUtc.date());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        {
            if (error)
                *error = QStringLiteral("无法打开日志文件 %1：%2").arg(path, file.errorString());
            return false;
        }
        const QByteArray line = QJsonDocument(toJson(entry)).toJson(QJsonDocument::Compact) + '\n';
        if (file.write(line) != line.size() || !file.flush())
        {
            if (error)
                *error = QStringLiteral("写入日志文件 %1 失败：%2").arg(path, file.errorString());
            return false;
        }
        return true;
    }
}
