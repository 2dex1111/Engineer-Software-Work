#pragma once

#include "Common/TASProject.h"
#include <QStringList>

namespace TAS
{
    class ProjectManager;

    /** 成员4统一写入/校验接口。失败不修改工程；成功统一发出 projectChanged。 */
    class LoadConditionService
    {
    public:
        explicit LoadConditionService(ProjectManager& manager) : m_manager(manager) {}

        // row=-1 新增；否则替换指定行。每一工况中每节点一条合力。
        bool setLoad(int row, const Load& load, QString* error = nullptr);
        bool removeLoad(int row, QString* error = nullptr);
        bool setBoundary(int row, const BoundaryCondition& boundary, QString* error = nullptr);
        bool removeBoundary(int row, QString* error = nullptr);

        bool createCase(const QString& name, QString* error = nullptr);
        bool switchCase(const QString& name, QString* error = nullptr);
        bool renameActiveCase(const QString& name, QString* error = nullptr);
        bool removeActiveCase(QString* error = nullptr);

        static QStringList caseNames(const TASProject& project);
        // FR-06 对接：分别检测当前工况/指定工况与支座；供成员7调用。
        static QStringList validateLoads(const TASProject& project, const QVector<Load>& loads);
        static QStringList validateBoundaries(const TASProject& project);
        static QStringList validateActiveCase(const TASProject& project);
        static QStringList validateAllCases(const TASProject& project);

    private:
        void changed(bool invalidateResults);
        bool uniqueCaseName(const QString& name, bool allowActive, QString* error) const;
        ProjectManager& m_manager;
    };
}
