#pragma once

#include "Common/TASProject.h"

#include <QString>
#include <QVector>

namespace TAS
{
    enum class IssueSeverity
    {
        Info,
        Warning,
        Error
    };

    enum class IssueCategory
    {
        Project,
        Model,
        MaterialSection,
        Load,
        BoundaryCondition,
        Structure,
        Solver,
        Filesystem
    };

    /**
     * @brief 一条可定位、可测试的工程校验问题。
     *
     * code 供自动化测试和缺陷追踪使用，message/suggestion 面向用户。
     */
    struct ValidationIssue
    {
        QString code;
        IssueSeverity severity = IssueSeverity::Error;
        IssueCategory category = IssueCategory::Project;
        QString objectType;
        int objectId = 0;
        QString field;
        QString message;
        QString suggestion;
    };

    struct ValidationOptions
    {
        bool checkSolverConfiguration = true;
        bool checkFilesystemPaths = false;
        /** 求解服务允许启动器和默认工作目录自动探测时设为 true。 */
        bool allowExecutableAutoDetection = false;
        bool allowDefaultWorkingDirectory = false;
        /**
         * @brief 有效刚度矩阵秩判定时，主元不大于
         *        maxAbs(K) * max(1, n) * singularityTolerance 则视为零主元。
         */
        double singularityTolerance = 1.0e-10;
    };

    /**
     * @brief 成员 7 的求解前统一输入校验器。
     *
     * 校验边界：
     * - 这是求解前检查，不检查工程中是否已有结果；
     * - 先检查数据完整性，再对每个杆件连通分量做约束后的有效刚度矩阵秩检查；
     * - 荷载模块已有的刚体约束提示属于页面局部检查，本类仍以统一问题码汇总；
     * - 不依赖 GUI、求解器或具体材料库，可直接用于自动测试和后续求解页。
     */
    class InputValidator
    {
    public:
        static QVector<ValidationIssue> validate(
            const TASProject& project,
            const ValidationOptions& options = ValidationOptions());

        static bool canSolve(
            const TASProject& project,
            QVector<ValidationIssue>* issues = nullptr,
            const ValidationOptions& options = ValidationOptions());

        static bool hasErrors(const QVector<ValidationIssue>& issues);

        static QString severityKey(IssueSeverity severity);
        static QString categoryKey(IssueCategory category);
    };
}
