#pragma once

#include "Common/TASProject.h"

#include <QObject>
#include <QString>

namespace TAS
{
    /**
     * @brief 管理当前工程的生命周期、文件读写和修改状态。
     *
     * 约定：
     * - 模块通过 mutableProject() 修改工程数据后，必须调用 markModified() 通知界面刷新；
     * - 新工程/打开工程/保存工程会发出 projectChanged() 信号；
     * - 界面层只通过本类读写当前工程，不直接持有文件状态。
     */
    class ProjectManager : public QObject
    {
        Q_OBJECT
    public:
        explicit ProjectManager(QObject* parent = nullptr);

        bool newProject(const QString& name = QStringLiteral("未命名工程"),
                        const QString& description = QString(),
                        const QString& unitSystem = QStringLiteral("m-N-Pa"),
                        bool markAsModified = true);

        bool openProject(const QString& filePath, QString* error = nullptr);
        bool saveProject(QString* error = nullptr);
        bool saveProjectAs(const QString& filePath, QString* error = nullptr);

        const TASProject& project() const { return m_project; }
        TASProject& mutableProject() { return m_project; }

        /**
         * @brief 标记当前工程被修改，并通知观察者刷新工程摘要。
         * @note 仅修改数据后调用；保存/打开/新建由本类内部维护状态。
         */
        void markModified(bool modified = true);

        bool isModified() const { return m_modified; }
        QString filePath() const { return m_filePath; }
        QString displayName() const;
        bool hasFile() const { return !m_filePath.isEmpty(); }

    signals:
        void projectChanged();
        void modificationChanged(bool modified);
        void filePathChanged(const QString& filePath);

    private:
        TASProject m_project;
        QString m_filePath;
        bool m_modified = false;
    };
}
