#include "Solver/OpenRadiossDeck.h"

#include "Solver/SolverInputValidator.h"

#include <QFileInfo>
#include <QHash>
#include <QPair>
#include <QRegularExpression>
#include <QSet>
#include <QVector>

#include <cmath>

namespace TAS
{
    namespace
    {
        constexpr double Pi = 3.14159265358979323846;
        constexpr double DefaultPoisson = 0.3;

        struct BcGroup
        {
            bool fixX = false;
            bool fixY = false;
            bool fixZ = true;
            QVector<int> nodes;
        };

        struct LoadGroup
        {
            int nodeId = 0;
            double fx = 0.0;
            double fy = 0.0;
            int groupId = 0;
        };

        struct PartGroup
        {
            int matId = 0;
            int propId = 0;
            QVector<const Element*> elements;
        };

    }

    bool OpenRadiossDeck::isSupportedUnitSystem(const QString& unitSystem)
    {
        return SolverInputValidator::isSupportedUnitSystem(unitSystem);
    }

    double OpenRadiossDeck::defaultDensity(const QString& unitSystem)
    {
        if (unitSystem.compare(QStringLiteral("mm-N-MPa"), Qt::CaseInsensitive) == 0)
            return 7.85e-9; // t/mm3
        return 7850.0;      // kg/m3
    }

    bool OpenRadiossDeck::unitCodes(const QString& unitSystem, QString* mass, QString* length,
                                    QString* time, QString* error)
    {
        if (!isSupportedUnitSystem(unitSystem))
        {
            if (error != nullptr)
                *error = QStringLiteral("不支持的单位体系：%1。").arg(unitSystem);
            return false;
        }
        if (unitSystem.compare(QStringLiteral("mm-N-MPa"), Qt::CaseInsensitive) == 0)
        {
            *mass = QStringLiteral("Mg");
            *length = QStringLiteral("mm");
        }
        else
        {
            *mass = QStringLiteral("kg");
            *length = QStringLiteral("m");
        }
        *time = QStringLiteral("s");
        return true;
    }

    bool OpenRadiossDeck::resolveRunRoot(const QString& inputFileName, QString* root, QString* error)
    {
        const QString trimmed = inputFileName.trimmed();
        if (trimmed.isEmpty())
        {
            if (error != nullptr)
                *error = QStringLiteral("求解输入文件名不能为空。");
            return false;
        }
        if (trimmed.contains(QLatin1Char('/')) || trimmed.contains(QLatin1Char('\\')))
        {
            if (error != nullptr)
                *error = QStringLiteral("求解输入文件名只能填写文件名，不能包含目录：%1。").arg(trimmed);
            return false;
        }

        QString base = trimmed;
        if (base.endsWith(QStringLiteral(".rad"), Qt::CaseInsensitive))
            base.chop(4);
        if (base.endsWith(QStringLiteral("_0000")) || base.endsWith(QStringLiteral("_0001")))
            base.chop(5);
        static const QRegularExpression namePattern(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9_.-]*$"));
        if (base.isEmpty() || !namePattern.match(base).hasMatch())
        {
            if (error != nullptr)
                *error = QStringLiteral("运行根名无效：%1。请使用字母、数字、下划线、点或连字符。").arg(base);
            return false;
        }
        if (root != nullptr)
            *root = base;
        return true;
    }

    QString OpenRadiossDeck::starterFileName(const QString& root)
    {
        return root + QStringLiteral("_0000.rad");
    }

    QString OpenRadiossDeck::engineFileName(const QString& root)
    {
        return root + QStringLiteral("_0001.rad");
    }

    QString OpenRadiossDeck::real(double value)
    {
        if (!std::isfinite(value))
            return QString(20, QLatin1Char(' '));
        for (int decimals = 13; decimals >= 0; --decimals)
        {
            const QString candidate = QString::number(value, 'E', decimals);
            if (candidate.size() <= 20)
                return candidate.rightJustified(20, QLatin1Char(' '));
        }
        return QString(20, QLatin1Char(' '));
    }

    QString OpenRadiossDeck::integer(int value)
    {
        return QString::number(value).rightJustified(10, QLatin1Char(' '));
    }

    QString OpenRadiossDeck::textField(const QString& value)
    {
        return value.rightJustified(10, QLatin1Char(' ')).left(10);
    }

    bool OpenRadiossDeck::generateStarter(const TASProject& project, QString* text, QString* error)
    {
        const SolverValidationResult validation = SolverInputValidator::validateModel(project);
        if (!validation.ok())
        {
            if (error != nullptr)
                *error = validation.errors.join(QLatin1Char('\n'));
            return false;
        }
        if (text == nullptr)
        {
            if (error != nullptr)
                *error = QStringLiteral("Starter 输入输出缓冲区为空。");
            return false;
        }

        QString massCode, lengthCode, timeCode;
        if (!unitCodes(project.unitSystem, &massCode, &lengthCode, &timeCode, error))
            return false;

        const QHash<int, Load> loads = SolverInputValidator::mergedLoads(project, nullptr);
        const QHash<int, BoundaryCondition> boundaries =
            SolverInputValidator::mergedBoundaries(project, nullptr);

        // 材料/截面/部件：按唯一 (E,nu)、唯一 A、唯一 (E,nu,A) 分组。
        // nu 缺省沿用 0.3（旧工程与既有标准算例保持兼容），显式 0 也是有效值。
        QVector<QPair<double, double>> materials;
        QVector<double> aValues;
        QVector<PartGroup> parts;
        for (const Element& element : project.elements)
        {
            const double nu = element.nu.value_or(DefaultPoisson);
            int matIndex = -1;
            for (int i = 0; i < materials.size(); ++i)
            {
                if (materials.at(i).first == element.E && materials.at(i).second == nu)
                {
                    matIndex = i;
                    break;
                }
            }
            if (matIndex < 0)
            {
                materials.append(qMakePair(element.E, nu));
                matIndex = materials.size() - 1;
            }
            int propIndex = aValues.indexOf(element.A);
            if (propIndex < 0)
            {
                aValues.append(element.A);
                propIndex = aValues.size() - 1;
            }
            const QPair<int, int> key(matIndex + 1, propIndex + 1);
            int partIndex = -1;
            for (int i = 0; i < parts.size(); ++i)
            {
                if (parts.at(i).matId == key.first && parts.at(i).propId == key.second)
                {
                    partIndex = i;
                    break;
                }
            }
            if (partIndex < 0)
            {
                PartGroup part;
                part.matId = key.first;
                part.propId = key.second;
                parts.append(part);
                partIndex = parts.size() - 1;
            }
            parts[partIndex].elements.append(&element);
        }

        // 约束分组：每个节点只进入一个 /BCS 组，避免重复约束警告。
        QVector<BcGroup> bcGroups;
        for (const Node& node : project.nodes)
        {
            const BoundaryCondition bc = boundaries.value(node.id);
            const bool fixX = bc.fixX;
            const bool fixY = bc.fixY;
            int groupIndex = -1;
            for (int i = 0; i < bcGroups.size(); ++i)
            {
                if (bcGroups.at(i).fixX == fixX && bcGroups.at(i).fixY == fixY)
                {
                    groupIndex = i;
                    break;
                }
            }
            if (groupIndex < 0)
            {
                BcGroup group;
                group.fixX = fixX;
                group.fixY = fixY;
                bcGroups.append(group);
                groupIndex = bcGroups.size() - 1;
            }
            bcGroups[groupIndex].nodes.append(node.id);
        }

        QVector<LoadGroup> loadGroups;
        for (const Node& node : project.nodes)
        {
            const Load load = loads.value(node.id);
            if (load.fx == 0.0 && load.fy == 0.0)
                continue;
            LoadGroup group;
            group.nodeId = node.id;
            group.fx = load.fx;
            group.fy = load.fy;
            group.groupId = bcGroups.size() + loadGroups.size() + 1;
            loadGroups.append(group);
        }

        const double density = project.solver.density > 0.0
                                   ? project.solver.density
                                   : defaultDensity(project.unitSystem);

        QString output;
        output += QStringLiteral("#RADIOSS STARTER\n");
        output += QStringLiteral("/BEGIN\n");
        output += QString::fromLatin1(DefaultRunName) + QLatin1Char('\n');
        output += integer(2022) + integer(0) + QLatin1Char('\n');
        output += massCode.rightJustified(20, QLatin1Char(' ')) +
                  lengthCode.rightJustified(20, QLatin1Char(' ')) +
                  timeCode.rightJustified(20, QLatin1Char(' ')) + QLatin1Char('\n');
        output += massCode.rightJustified(20, QLatin1Char(' ')) +
                  lengthCode.rightJustified(20, QLatin1Char(' ')) +
                  timeCode.rightJustified(20, QLatin1Char(' ')) + QLatin1Char('\n');
        output += QStringLiteral("/TITLE\n");
        output += QStringLiteral("TAS 2D truss model\n");

        output += QStringLiteral("/NODE\n");
        for (const Node& node : project.nodes)
            output += integer(node.id) + real(node.x) + real(node.y) + real(0.0) + QLatin1Char('\n');

        for (int i = 0; i < materials.size(); ++i)
        {
            output += QStringLiteral("/MAT/LAW1/%1\n").arg(i + 1);
            output += QStringLiteral("TAS material %1\n").arg(i + 1);
            output += real(density) + QLatin1Char('\n');
            output += real(materials.at(i).first) + real(materials.at(i).second) + QLatin1Char('\n');
        }
        for (int i = 0; i < aValues.size(); ++i)
        {
            output += QStringLiteral("/PROP/TYPE2/%1\n").arg(i + 1);
            output += QStringLiteral("TAS section %1\n").arg(i + 1);
            output += real(aValues.at(i)) + real(0.0) + QLatin1Char('\n');
        }
        for (int i = 0; i < parts.size(); ++i)
        {
            output += QStringLiteral("/PART/%1\n").arg(i + 1);
            output += QStringLiteral("TAS part %1\n").arg(i + 1);
            output += integer(parts.at(i).propId) + integer(parts.at(i).matId) + QLatin1Char('\n');
        }
        for (int i = 0; i < parts.size(); ++i)
        {
            output += QStringLiteral("/TRUSS/%1\n").arg(i + 1);
            for (const Element* element : parts.at(i).elements)
                output += integer(element->id) + integer(element->node1) + integer(element->node2) +
                          QLatin1Char('\n');
        }

        // 常量时间函数：F(t) = 1，实际荷载大小放在 /CLOAD 的 Fscaley。
        output += QStringLiteral("/FUNCT/1\n");
        output += QStringLiteral("TAS constant unit load\n");
        output += real(0.0) + real(1.0) + QLatin1Char('\n');
        output += real(1.0) + real(1.0) + QLatin1Char('\n');

        for (int i = 0; i < bcGroups.size(); ++i)
        {
            const BcGroup& group = bcGroups.at(i);
            output += QStringLiteral("/GRNOD/NODE/%1\n").arg(i + 1);
            output += QStringLiteral("TAS boundary node group %1\n").arg(i + 1);
            for (int index = 0; index < group.nodes.size(); ++index)
            {
                output += integer(group.nodes.at(index));
                if ((index + 1) % 10 == 0 || index + 1 == group.nodes.size())
                    output += QLatin1Char('\n');
            }
        }
        for (int i = 0; i < loadGroups.size(); ++i)
        {
            const LoadGroup& group = loadGroups.at(i);
            output += QStringLiteral("/GRNOD/NODE/%1\n").arg(group.groupId);
            output += QStringLiteral("TAS load node %1\n").arg(group.nodeId);
            output += integer(group.nodeId) + QLatin1Char('\n');
        }
        for (int i = 0; i < bcGroups.size(); ++i)
        {
            const BcGroup& group = bcGroups.at(i);
            const QString trarot = QStringLiteral("   ") +
                                   (group.fixX ? QLatin1Char('1') : QLatin1Char('0')) +
                                   (group.fixY ? QLatin1Char('1') : QLatin1Char('0')) +
                                   (group.fixZ ? QLatin1Char('1') : QLatin1Char('0')) +
                                   QStringLiteral(" 000");
            output += QStringLiteral("/BCS/%1\n").arg(i + 1);
            output += QStringLiteral("TAS boundary condition %1\n").arg(i + 1);
            output += trarot + integer(0) + integer(i + 1) + QLatin1Char('\n');
        }

        int loadId = 1;
        for (const LoadGroup& group : loadGroups)
        {
            if (group.fx != 0.0)
            {
                output += QStringLiteral("/CLOAD/%1\n").arg(loadId++);
                output += QStringLiteral("TAS load node %1 FX\n").arg(group.nodeId);
                output += integer(1) + textField(QStringLiteral("X")) + integer(0) + integer(0) +
                          integer(group.groupId) + QString(10, QLatin1Char(' ')) +
                          real(1.0) + real(group.fx) + QLatin1Char('\n');
            }
            if (group.fy != 0.0)
            {
                output += QStringLiteral("/CLOAD/%1\n").arg(loadId++);
                output += QStringLiteral("TAS load node %1 FY\n").arg(group.nodeId);
                output += integer(1) + textField(QStringLiteral("Y")) + integer(0) + integer(0) +
                          integer(group.groupId) + QString(10, QLatin1Char(' ')) +
                          real(1.0) + real(group.fy) + QLatin1Char('\n');
            }
        }
        output += QStringLiteral("/END\n");
        *text = output;
        return true;
    }

    bool OpenRadiossDeck::estimateRelaxation(const TASProject& project, const SolverSettings& settings,
                                             double* period, double* stopTime, QString* error)
    {
        if (period == nullptr || stopTime == nullptr)
        {
            if (error != nullptr)
                *error = QStringLiteral("动力松弛参数输出缓冲区为空。");
            return false;
        }
        const double density = settings.density > 0.0 ? settings.density
                                                      : defaultDensity(project.unitSystem);
        QHash<int, Node> nodeMap;
        for (const Node& node : project.nodes)
            nodeMap.insert(node.id, node);

        double mass = 0.0;
        double stiffness = 0.0;
        for (const Element& element : project.elements)
        {
            const Node first = nodeMap.value(element.node1);
            const Node second = nodeMap.value(element.node2);
            const double length = std::hypot(second.x - first.x, second.y - first.y);
            if (length <= 0.0 || !std::isfinite(length))
                continue;
            mass += density * element.A * length;
            stiffness += element.E * element.A / length;
        }

        double calculatedPeriod = 0.0;
        if (mass > 0.0 && stiffness > 0.0)
            calculatedPeriod = 2.0 * Pi * std::sqrt(mass / stiffness);
        if (settings.relaxationPeriod > 0.0)
            calculatedPeriod = settings.relaxationPeriod;
        if (!std::isfinite(calculatedPeriod) || calculatedPeriod <= 0.0)
        {
            if (error != nullptr)
                *error = QStringLiteral("无法确定动力松弛周期，请手动填写松弛周期。");
            return false;
        }

        double calculatedStop = settings.relaxationTime > 0.0 ? settings.relaxationTime
                                                              : 20.0 * calculatedPeriod;
        if (!std::isfinite(calculatedStop) || calculatedStop <= 0.0)
        {
            if (error != nullptr)
                *error = QStringLiteral("动力松弛总时长无效。");
            return false;
        }
        *period = calculatedPeriod;
        *stopTime = calculatedStop;
        return true;
    }

    bool OpenRadiossDeck::generateEngine(const TASProject& project, const SolverSettings& settings,
                                         QString* text, QString* error)
    {
        if (text == nullptr)
        {
            if (error != nullptr)
                *error = QStringLiteral("Engine 输入输出缓冲区为空。");
            return false;
        }

        const QString method = settings.analysisMethod.trimmed();
        const bool implicit = method.compare(QStringLiteral("implicit-linear"), Qt::CaseInsensitive) == 0;
        QString output;
        output += QStringLiteral("#RADIOSS ENGINE\n");
        output += QStringLiteral("/TITLE\n");
        output += QStringLiteral("TAS 2D truss analysis\n");
        output += QStringLiteral("/VERS/140\n");
        output += QStringLiteral("/RUN/%1/1\n").arg(QString::fromLatin1(DefaultRunName));

        if (implicit)
        {
            output += real(1.0) + QLatin1Char('\n');
            output += QStringLiteral("/PRINT/-1\n");
            output += QStringLiteral("/IMPL/LINEAR\n");
            output += QStringLiteral("/IMPL/SOLVER/2\n");
            output += QStringLiteral("/IMPL/PRINT/LINEAR/-1\n");
            output += QStringLiteral("/OUTP/VECT/DIS\n");
            output += QStringLiteral("/OUTP/DT\n");
            output += real(0.0) + real(1.0) + QLatin1Char('\n');
        }
        else
        {
            if (!method.isEmpty() &&
                method.compare(QStringLiteral("dynamic-relaxation"), Qt::CaseInsensitive) != 0)
            {
                if (error != nullptr)
                    *error = QStringLiteral("不支持的分析方式：%1。").arg(method);
                return false;
            }
            double period = 0.0;
            double stopTime = 0.0;
            if (!estimateRelaxation(project, settings, &period, &stopTime, error))
                return false;
            const double outputInterval = stopTime / 20.0;
            output += real(stopTime) + QLatin1Char('\n');
            output += QStringLiteral("/PRINT/-1\n");
            output += QStringLiteral("/DYREL\n");
            output += real(1.0) + real(period) + QLatin1Char('\n');
            output += QStringLiteral("/OUTP/VECT/DIS\n");
            output += QStringLiteral("/OUTP/DT\n");
            output += real(0.0) + real(outputInterval) + QLatin1Char('\n');
        }
        *text = output;
        return true;
    }
}
