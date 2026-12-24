#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QVector>

namespace TAS
{
    enum class LogLevel
    {
        Debug,
        Info,
        Warning,
        Error
    };

    struct LogEntry
    {
        QDateTime timestampUtc;
        LogLevel level = LogLevel::Info;
        QString module;
        QString action;
        QString code;
        QString message;
        QString details;
    };

    /**
     * @brief 成员 7 的统一日志基础。
     *
     * 日志始终保留在内存 entries() 中；配置了日志目录时同时追加为
     * UTF-8 JSON Lines 文件。磁盘写入失败不会丢失内存记录，也不会覆盖
     * 调用者正在处理的原始错误。
     */
    class AppLogger
    {
    public:
        explicit AppLogger(const QString& logDirectory = QString());

        void setLogDirectory(const QString& logDirectory);
        QString logDirectory() const { return m_logDirectory; }

        const QVector<LogEntry>& entries() const { return m_entries; }
        void clearEntries() { m_entries.clear(); }

        bool log(LogLevel level,
                 const QString& module,
                 const QString& action,
                 const QString& code,
                 const QString& message,
                 const QString& details = QString(),
                 QString* error = nullptr);

        /**
         * @brief 记录一次外部求解器运行，stdout/stderr 默认各截断到 64 KiB。
         */
        bool logSolverRun(const QString& solverName,
                          const QString& command,
                          const QString& workingDirectory,
                          int exitCode,
                          bool normalExit,
                          bool timedOut,
                          qint64 elapsedMs,
                          const QByteArray& standardOutput,
                          const QByteArray& standardError,
                          QString* error = nullptr);

        QString logFilePath(const QDate& utcDate) const;

        static QString levelKey(LogLevel level);
        static QJsonObject toJson(const LogEntry& entry);

    private:
        bool appendToDisk(const LogEntry& entry, QString* error);

        QString m_logDirectory;
        QVector<LogEntry> m_entries;
    };
}
