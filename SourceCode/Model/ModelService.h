#pragma once

#include "Common/ProjectManager.h"
#include "Common/TASDataTypes.h"
#include "Model/ModelImporter.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace TAS
{
    struct GeometryReport
    {
        int nodeCount = 0;
        int elementCount = 0;
        int connectedComponentCount = 0;
        double minX = 0.0;
        double minY = 0.0;
        double maxX = 0.0;
        double maxY = 0.0;
        double minLength = 0.0;
        double maxLength = 0.0;
        QVector<int> isolatedNodeIds;
        QStringList warnings;

        bool hasGeometry() const { return nodeCount > 0 || elementCount > 0; }
        double width() const { return maxX - minX; }
        double height() const { return maxY - minY; }
    };

    class ModelService
    {
    public:
        static bool validateNode(const Node& node, QString* error = nullptr);
        static bool validateElement(const QVector<Node>& nodes, const Element& element,
                                    QString* error = nullptr);

        static bool replaceGeometry(ProjectManager& manager, const ImportedGeometry& geometry,
                                    QString* error = nullptr);

        static bool addNode(ProjectManager& manager, const Node& node, QString* error = nullptr);
        static bool updateNode(ProjectManager& manager, int originalId, const Node& updated,
                               QString* error = nullptr);
        static bool removeNode(ProjectManager& manager, int id, QString* error = nullptr);

        static bool addElement(ProjectManager& manager, const Element& element, QString* error = nullptr);
        static bool updateElement(ProjectManager& manager, int originalId, const Element& updated,
                                  QString* error = nullptr);
        static bool removeElement(ProjectManager& manager, int id, QString* error = nullptr);

        static double elementLength(const TASProject& project, const Element& element);
        static GeometryReport analyze(const TASProject& project);

    private:
        static void clearResults(TASProject& project);
        static bool fail(QString* error, const QString& message);
    };
}
