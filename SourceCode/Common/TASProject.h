#pragma once

#include "Common/TASDataTypes.h"

#include <QJsonObject>
#include <QString>
#include <QVector>

namespace TAS
{
    /**
     * @brief TAS 工程数据。
     *
     * 工程数据与界面/求解器适配制解耦。当前格式版本为 2（兼容读取 v1）。
     * 单位体系采用字符串标识，例如 "m-N-Pa"、"mm-N-MPa"。
     */
    class TASProject
    {
    public:
        static constexpr int FormatVersion = 2;
        static constexpr const char* FormatName = "TAS-Project";

        QString name = QStringLiteral("未命名工程");
        QString description;
        QString unitSystem = QStringLiteral("m-N-Pa");
        SolverSettings solver;

        QVector<Node> nodes;
        QVector<Element> elements;
        QVector<Load> loads;  // 当前工况，供现有求解器接口直接读取
        QString activeLoadCaseName = QStringLiteral("默认工况");
        QVector<LoadCase> inactiveLoadCases;
        QVector<BoundaryCondition> boundaryConditions;
        QVector<NodeResult> nodeResults;
        QVector<ElementResult> elementResults;

        QJsonObject toJson() const;

        static bool fromJson(const QJsonObject& root, TASProject& project, QString* error = nullptr);

        bool save(const QString& filePath, QString* error = nullptr) const;
        static bool load(const QString& filePath, TASProject& project, QString* error = nullptr);
    };
}
