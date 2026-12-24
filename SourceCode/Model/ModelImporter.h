#pragma once

#include "Common/TASDataTypes.h"

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

namespace TAS
{
    struct ImportedGeometry
    {
        QVector<Node> nodes;
        QVector<Element> elements;
        QString formatName;
        QStringList warnings;
    };

    class ModelImporter
    {
    public:
        static bool importFile(const QString& filePath, ImportedGeometry& geometry,
                               QString* error = nullptr, QString* errorCode = nullptr);

        static bool parseCsv(const QByteArray& utf8Data, ImportedGeometry& geometry,
                             QString* error = nullptr, QString* errorCode = nullptr);

        static bool parseGmsh22(const QByteArray& utf8Data, ImportedGeometry& geometry,
                                QString* error = nullptr, QString* errorCode = nullptr);

        static bool validateGeometry(const QVector<Node>& nodes, const QVector<Element>& elements,
                                     QString* error = nullptr, QString* errorCode = nullptr);
    };
}
