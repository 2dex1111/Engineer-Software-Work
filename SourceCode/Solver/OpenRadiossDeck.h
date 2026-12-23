#pragma once

#include "Common/TASProject.h"

#include <QString>
#include <QStringList>

namespace TAS
{
    /**
     * @brief OpenRadioss / OpenCourant 输入卡生成器。
     *
     * 生成：
     * - Starter 输入：Runname_0000.rad
     * - Engine 输入：Runname_0001.rad
     *
     * 仅使用 TAS 工程数据，不读取界面状态；生成结果可通过 QString 直接比较/测试。
     */
    class OpenRadiossDeck
    {
    public:
        static constexpr const char* DefaultRunName = "TAS_TRUSS";

        static bool isSupportedUnitSystem(const QString& unitSystem);
        static double defaultDensity(const QString& unitSystem);
        static bool unitCodes(const QString& unitSystem, QString* mass, QString* length,
                              QString* time, QString* error = nullptr);

        /** 将输入文件名规范化为 OpenRadioss 的运行根名。 */
        static bool resolveRunRoot(const QString& inputFileName, QString* root, QString* error = nullptr);
        static QString starterFileName(const QString& root);
        static QString engineFileName(const QString& root);

        static bool generateStarter(const TASProject& project, QString* text, QString* error = nullptr);
        static bool generateEngine(const TASProject& project, const SolverSettings& settings,
                                   QString* text, QString* error = nullptr);

        /** 动力松弛的阻尼周期和总时长；0 表示根据质量/刚度自动估算。 */
        static bool estimateRelaxation(const TASProject& project, const SolverSettings& settings,
                                       double* period, double* stopTime, QString* error = nullptr);

        /** Radioss 固定格式：实数占两个 10 字符字段（20 字符）。 */
        static QString real(double value);
        /** Radioss 固定格式：整数占一个 10 字符字段。 */
        static QString integer(int value);

    private:
        static QString textField(const QString& value);
    };
}
