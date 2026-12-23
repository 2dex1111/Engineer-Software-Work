#pragma once

#include "Common/TASProject.h"

#include <QHash>
#include <QString>
#include <QStringList>

namespace TAS
{
    struct SolverValidationResult
    {
        QStringList errors;
        QStringList warnings;

        bool ok() const { return errors.isEmpty(); }
    };

    /**
     * @brief 求解前的最小输入校验。
     *
     * 该检查用于保证求解器输入卡可以生成、模型具备基本可解条件。
     * 更完整的输入合法性校验由成员7的统一验证入口负责；本类只做求解层必需检查，
     * 并对可合并项（同一节点多条荷载/约束）给出警告。
     */
    class SolverInputValidator
    {
    public:
        static bool isSupportedUnitSystem(const QString& unitSystem);
        static SolverValidationResult validateModel(const TASProject& project);
        static SolverValidationResult validateSettings(const TASProject& project);
        static SolverValidationResult validateAll(const TASProject& project);

        /** 按节点合并当前工况的节点荷载（同一节点多条荷载求和）。 */
        static QHash<int, Load> mergedLoads(const TASProject& project, QStringList* warnings = nullptr);

        /** 按节点合并约束（同一节点多条约束按 OR 合并）。 */
        static QHash<int, BoundaryCondition> mergedBoundaries(const TASProject& project,
                                                              QStringList* warnings = nullptr);

        static QString activeLoadCaseName(const TASProject& project);
    };
}
