#pragma once

#include "Common/ProjectManager.h"
#include <optional>

namespace TAS
{
    // 成员 3 的独立编辑会话。只改变参数和已有节点坐标，不改变数组顺序或拓扑。
    class ParameterDocument
    {
    public:
        ProjectManager* manager() { return &m_manager; }
        std::optional<double> poisson(int row) const { return m_poisson.at(row); }
        void setPoisson(int row, std::optional<double> value) { m_poisson[row] = value; }

        bool fromJson(const QJsonObject& root, QString* error = nullptr);
        QJsonObject toJson() const;
        bool openProjectFile(const QString& path, QString* error = nullptr);
        bool saveProjectAsFile(const QString& path, QString* error = nullptr);

    private:
        ProjectManager m_manager;
        QJsonObject m_source;
        QVector<std::optional<double>> m_poisson;
    };
}
