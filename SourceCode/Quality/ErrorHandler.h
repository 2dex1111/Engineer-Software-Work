#pragma once

#include "Quality/InputValidator.h"

#include <QString>
#include <QVector>

namespace TAS
{
    /**
     * @brief 面向界面的统一错误描述。
     */
    struct AppError
    {
        QString module;
        QString code;
        QString userMessage;
        QString technicalDetails;
        QString suggestion;
    };

    /**
     * @brief 把校验问题和技术错误转换为稳定、可读的用户提示。
     */
    class ErrorHandler
    {
    public:
        static AppError fromIssue(const ValidationIssue& issue);
        static QString formatError(const AppError& error);
        static QString formatIssueLine(const ValidationIssue& issue);
        static QString formatIssues(const QVector<ValidationIssue>& issues, int maxItems = 20);
    };
}
