#include "Quality/ErrorHandler.h"

#include <QStringList>

#include <QStringList>

namespace
{
    QString severityLabel(TAS::IssueSeverity severity)
    {
        switch (severity)
        {
        case TAS::IssueSeverity::Info: return QStringLiteral("提示");
        case TAS::IssueSeverity::Warning: return QStringLiteral("警告");
        case TAS::IssueSeverity::Error: return QStringLiteral("错误");
        }
        return QStringLiteral("问题");
    }
}

namespace TAS
{
    AppError ErrorHandler::fromIssue(const ValidationIssue& issue)
    {
        AppError error;
        error.module = InputValidator::categoryKey(issue.category);
        error.code = issue.code;
        error.userMessage = issue.message;
        error.technicalDetails = QStringLiteral("object=%1[%2], field=%3, severity=%4")
            .arg(issue.objectType)
            .arg(issue.objectId)
            .arg(issue.field, InputValidator::severityKey(issue.severity));
        error.suggestion = issue.suggestion;
        return error;
    }

    QString ErrorHandler::formatError(const AppError& error)
    {
        QString text;
        if (!error.code.isEmpty())
            text += QStringLiteral("[%1] ").arg(error.code);
        text += error.userMessage;
        if (!error.suggestion.isEmpty())
            text += QStringLiteral("\n建议：%1").arg(error.suggestion);
        if (!error.technicalDetails.isEmpty())
            text += QStringLiteral("\n技术信息：%1").arg(error.technicalDetails);
        return text;
    }

    QString ErrorHandler::formatIssues(const QVector<ValidationIssue>& issues, int maxItems)
    {
        if (issues.isEmpty())
            return QString();
        const int limit = maxItems > 0 ? maxItems : issues.size();
        QStringList lines;
        const int count = qMin(limit, issues.size());
        for (int index = 0; index < count; ++index)
        {
            const ValidationIssue& issue = issues[index];
            QString line = QStringLiteral("%1 [%2] %3")
                .arg(severityLabel(issue.severity), issue.code, issue.message);
            if (!issue.suggestion.isEmpty())
                line += QStringLiteral(" 建议：%1").arg(issue.suggestion);
            lines.append(line);
        }
        if (issues.size() > count)
            lines.append(QStringLiteral("其余 %1 条问题已省略。").arg(issues.size() - count));
        return lines.join(QLatin1Char('\n'));
    }

    QString ErrorHandler::formatIssueLine(const ValidationIssue& issue)
    {
        QString line = QStringLiteral("[%1] %2").arg(issue.code, issue.message);
        if (!issue.suggestion.isEmpty())
            line += QStringLiteral(" 建议：%1").arg(issue.suggestion);
        return line;
    }
}
