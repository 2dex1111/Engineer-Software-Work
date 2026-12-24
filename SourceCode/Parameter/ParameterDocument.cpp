#include "Parameter/ParameterDocument.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <cmath>

namespace
{
    bool fail(QString* error, const QString& text)
    {
        if (error) *error = text;
        return false;
    }
}

namespace TAS
{
    bool ParameterDocument::fromJson(const QJsonObject& root, QString* error)
    {
        TASProject loaded;
        if (!TASProject::fromJson(root, loaded, error)) return false;

        // 公共 Element 不包含 nu。按原文件的杆件行保存，缺省和 0 分开处理。
        const auto elements = root["elements"].toArray();
        QVector<std::optional<double>> ratios(elements.size());
        for (int i = 0; i < elements.size(); ++i)
        {
            const auto nu = elements[i].toObject().value("nu");
            if (nu.isUndefined()) continue;
            if (!nu.isDouble() || !std::isfinite(nu.toDouble()))
                return fail(error, QString("elements[%1].nu 必须是有限数。").arg(i));
            ratios[i] = nu.toDouble();
        }
        m_source = root;
        m_poisson = ratios;
        m_manager.mutableProject() = loaded;
        m_manager.markModified(false);
        return true;
    }

    QJsonObject ParameterDocument::toJson() const
    {
        // 在输入副本上更新字段，原样保留工况、求解配置和本模块不认识的扩展字段。
        auto root = m_source;
        const auto& project = m_manager.project();
        auto nodes = root["nodes"].toArray();
        for (int i = 0; i < nodes.size(); ++i)
        {
            auto node = nodes[i].toObject();
            node["x"] = project.nodes.at(i).x;
            node["y"] = project.nodes.at(i).y;
            nodes[i] = node;
        }
        if (!nodes.isEmpty()) root["nodes"] = nodes;

        auto elements = root["elements"].toArray();
        for (int i = 0; i < elements.size(); ++i)
        {
            auto item = elements[i].toObject();
            const auto& e = project.elements.at(i);
            item["E"] = e.E;
            item["A"] = e.A;
            if (m_poisson.at(i)) item["nu"] = *m_poisson.at(i);
            else item.remove("nu");
            elements[i] = item;
        }
        if (!elements.isEmpty()) root["elements"] = elements;

        if (root.contains("results") && m_manager.isModified())
        {
            auto results = root["results"].toObject();
            results["nodeResults"] = QJsonArray();
            results["elementResults"] = QJsonArray();
            root["results"] = results;
        }
        return root;
    }

    bool ParameterDocument::openProjectFile(const QString& path, QString* error)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) return fail(error, file.errorString());
        QJsonParseError parse;
        const auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
        if (parse.error != QJsonParseError::NoError) return fail(error, parse.errorString());
        if (!doc.isObject()) return fail(error, "工程文件必须是 JSON 对象。");
        return fromJson(doc.object(), error);
    }

    bool ParameterDocument::saveProjectAsFile(const QString& path, QString* error)
    {
        if (m_source.isEmpty()) return fail(error, "请先打开工程。");
        const auto root = toJson();
        const auto data = QJsonDocument(root).toJson(QJsonDocument::Indented);
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
            return fail(error, file.errorString());
        m_source = root;
        m_manager.markModified(false);
        return true;
    }
}
