#pragma once

#include "Common/TASProject.h"

#include <QString>
#include <QVector>

namespace TAS
{
    /**
     * @brief OpenRadioss / OpenCourant 结果读取与轴力换算。
     *
     * 求解器输出：
     * - .sty（ASCII）中的 /NODAL /VECTOR /DISPLACEMENT 段给出节点位移；
     * - 本类按理想二维杆单元公式 N = EA/L * (u2-u1)·e 计算杆件轴力，
     *   约定受拉为正、受压为负，供成员6的 ResultAnalyzer/ResultFileIO 使用。
     */
    class OpenRadiossResult
    {
    public:
        static bool parseStyText(const QString& text, QVector<NodeResult>& results,
                                 double* time = nullptr, QString* error = nullptr);
        static bool readStyFile(const QString& filePath, QVector<NodeResult>& results,
                                double* time = nullptr, QString* error = nullptr);
        static bool findLatestSty(const QString& directory, const QString& runRoot,
                                  QString* filePath, QVector<NodeResult>& results,
                                  double* time = nullptr, QString* error = nullptr);

        static bool computeElementForces(const TASProject& project,
                                         const QVector<NodeResult>& nodeResults,
                                         QVector<ElementResult>& elementResults,
                                         QString* error = nullptr);
        static bool buildResults(const TASProject& project,
                                 const QVector<NodeResult>& nodeResults,
                                 QVector<ElementResult>& elementResults,
                                 QString* error = nullptr);
    };
}
