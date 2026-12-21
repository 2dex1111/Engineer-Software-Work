#pragma once

#include <QWidget>
#include <QString>

namespace TAS
{
    /**
     * @brief 模块占位页面。成员2～成员6完成模块后，由成员1通过
     *        MainWindow::registerModulePage() 替换为正式页面。
     */
    class ModulePlaceholderPage : public QWidget
    {
    public:
        ModulePlaceholderPage(const QString& title, const QString& owner, const QString& description,
                              QWidget* parent = nullptr);
    };
}
