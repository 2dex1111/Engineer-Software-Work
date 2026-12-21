#include "MainWindow/ModulePlaceholderPage.h"

#include <QFont>
#include <QLabel>
#include <QVBoxLayout>

namespace TAS
{
    ModulePlaceholderPage::ModulePlaceholderPage(const QString& title, const QString& owner,
                                                 const QString& description, QWidget* parent)
        : QWidget(parent)
    {
        auto* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 24, 24, 24);
        rootLayout->setSpacing(12);

        auto* titleLabel = new QLabel(title, this);
        QFont titleFont = titleLabel->font();
        titleFont.setPointSize(16);
        titleFont.setBold(true);
        titleLabel->setFont(titleFont);
        rootLayout->addWidget(titleLabel);

        auto* ownerLabel = new QLabel(QStringLiteral("负责成员：%1").arg(owner), this);
        ownerLabel->setStyleSheet(QStringLiteral("color: #555555;"));
        rootLayout->addWidget(ownerLabel);

        auto* descriptionLabel = new QLabel(description, this);
        descriptionLabel->setWordWrap(true);
        rootLayout->addWidget(descriptionLabel);

        auto* statusLabel = new QLabel(
            QStringLiteral("模块开发中：此页面为成员1主界面的集成占位页面。正式页面完成后，"
                           "将替换当前页面。"),
            this);
        statusLabel->setWordWrap(true);
        statusLabel->setStyleSheet(QStringLiteral("color: #7a5a00; background-color: #fff7e0; "
                                                  "border: 1px solid #e6cf8b; padding: 8px;"));
        rootLayout->addWidget(statusLabel);

        rootLayout->addStretch(1);
    }
}
