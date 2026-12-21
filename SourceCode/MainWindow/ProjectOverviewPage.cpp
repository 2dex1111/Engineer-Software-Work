#include "MainWindow/ProjectOverviewPage.h"

#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace TAS
{
    namespace
    {
        QLabel* createValueLabel(const QString& objectName, QWidget* parent)
        {
            auto* label = new QLabel(parent);
            label->setObjectName(objectName);
            label->setTextInteractionFlags(Qt::TextSelectableByMouse);
            label->setWordWrap(true);
            return label;
        }

        QGroupBox* createGroup(const QString& title, QWidget* parent)
        {
            auto* group = new QGroupBox(title, parent);
            return group;
        }
    }

    ProjectOverviewPage::ProjectOverviewPage(QWidget* parent)
        : QWidget(parent)
    {
        auto* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(24, 24, 24, 24);
        rootLayout->setSpacing(16);

        auto* banner = new QLabel(QStringLiteral("TAS — 二维桁架结构受力分析软件"), this);
        QFont bannerFont = banner->font();
        bannerFont.setPointSize(20);
        bannerFont.setBold(true);
        banner->setFont(bannerFont);
        banner->setObjectName(QStringLiteral("overviewBanner"));
        rootLayout->addWidget(banner);

        auto* subtitle = new QLabel(
            QStringLiteral("基于 FastCAE 应用框架的课程设计项目 · 成员1：主界面与工程管理"), this);
        subtitle->setObjectName(QStringLiteral("overviewSubtitle"));
        subtitle->setStyleSheet(QStringLiteral("color: #555555;"));
        rootLayout->addWidget(subtitle);

        auto* groupsLayout = new QHBoxLayout();
        groupsLayout->setSpacing(16);

        auto* projectGroup = createGroup(QStringLiteral("工程信息"), this);
        auto* projectForm = new QFormLayout(projectGroup);
        projectForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_nameLabel = createValueLabel(QStringLiteral("overviewProjectName"), projectGroup);
        m_filePathLabel = createValueLabel(QStringLiteral("overviewFilePath"), projectGroup);
        m_descriptionLabel = createValueLabel(QStringLiteral("overviewDescription"), projectGroup);
        m_unitSystemLabel = createValueLabel(QStringLiteral("overviewUnitSystem"), projectGroup);
        m_modifiedLabel = createValueLabel(QStringLiteral("overviewModifiedState"), projectGroup);
        projectForm->addRow(QStringLiteral("工程名称："), m_nameLabel);
        projectForm->addRow(QStringLiteral("工程文件："), m_filePathLabel);
        projectForm->addRow(QStringLiteral("工程描述："), m_descriptionLabel);
        projectForm->addRow(QStringLiteral("单位体系："), m_unitSystemLabel);
        projectForm->addRow(QStringLiteral("修改状态："), m_modifiedLabel);
        projectGroup->setMinimumWidth(360);
        groupsLayout->addWidget(projectGroup, 2);

        auto* dataGroup = createGroup(QStringLiteral("模型数据摘要"), this);
        auto* dataForm = new QFormLayout(dataGroup);
        dataForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_nodeCountLabel = createValueLabel(QStringLiteral("overviewNodeCount"), dataGroup);
        m_elementCountLabel = createValueLabel(QStringLiteral("overviewElementCount"), dataGroup);
        m_loadCountLabel = createValueLabel(QStringLiteral("overviewLoadCount"), dataGroup);
        m_boundaryCountLabel = createValueLabel(QStringLiteral("overviewConstraintCount"), dataGroup);
        m_nodeResultCountLabel = createValueLabel(QStringLiteral("overviewNodeResultCount"), dataGroup);
        m_elementResultCountLabel = createValueLabel(QStringLiteral("overviewElementResultCount"), dataGroup);
        dataForm->addRow(QStringLiteral("节点："), m_nodeCountLabel);
        dataForm->addRow(QStringLiteral("杆件："), m_elementCountLabel);
        dataForm->addRow(QStringLiteral("节点荷载："), m_loadCountLabel);
        dataForm->addRow(QStringLiteral("支座约束："), m_boundaryCountLabel);
        dataForm->addRow(QStringLiteral("节点结果："), m_nodeResultCountLabel);
        dataForm->addRow(QStringLiteral("杆件结果："), m_elementResultCountLabel);
        dataGroup->setMinimumWidth(220);
        groupsLayout->addWidget(dataGroup, 1);

        auto* solverGroup = createGroup(QStringLiteral("求解器配置"), this);
        auto* solverForm = new QFormLayout(solverGroup);
        solverForm->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_solverNameLabel = createValueLabel(QStringLiteral("overviewSolverName"), solverGroup);
        m_solverPathLabel = createValueLabel(QStringLiteral("overviewSolverPath"), solverGroup);
        m_solverWorkingDirLabel = createValueLabel(QStringLiteral("overviewSolverWorkingDir"), solverGroup);
        m_solverInputFileLabel = createValueLabel(QStringLiteral("overviewSolverInputFile"), solverGroup);
        m_solverOutputFileLabel = createValueLabel(QStringLiteral("overviewSolverOutputFile"), solverGroup);
        solverForm->addRow(QStringLiteral("求解器："), m_solverNameLabel);
        solverForm->addRow(QStringLiteral("程序路径："), m_solverPathLabel);
        solverForm->addRow(QStringLiteral("工作目录："), m_solverWorkingDirLabel);
        solverForm->addRow(QStringLiteral("输入文件："), m_solverInputFileLabel);
        solverForm->addRow(QStringLiteral("输出文件："), m_solverOutputFileLabel);
        solverGroup->setMinimumWidth(280);
        groupsLayout->addWidget(solverGroup, 2);

        rootLayout->addLayout(groupsLayout);

        auto* hintLabel = new QLabel(
            QStringLiteral("提示：请使用左侧“工程与模块”树切换模块页面。模型、材料/截面、荷载、约束、求解与结果页面"
                           "由对应成员完成后接入；当前工程文件格式为 .tasproj（JSON）。"),
            this);
        hintLabel->setObjectName(QStringLiteral("overviewHint"));
        hintLabel->setWordWrap(true);
        hintLabel->setStyleSheet(QStringLiteral("color: #666666;"));
        rootLayout->addWidget(hintLabel);

        rootLayout->addStretch(1);

        updateFromProject(TASProject(), QString(), false);
    }

    void ProjectOverviewPage::updateFromProject(const TASProject& project, const QString& filePath, bool modified)
    {
        m_nameLabel->setText(project.name.trimmed().isEmpty() ? QStringLiteral("未命名工程") : project.name);
        m_filePathLabel->setText(filePath.isEmpty() ? QStringLiteral("（未保存）") : filePath);
        m_descriptionLabel->setText(project.description.trimmed().isEmpty() ? QStringLiteral("（无）")
                                                                           : project.description);
        m_unitSystemLabel->setText(project.unitSystem.isEmpty() ? QStringLiteral("（未设置）")
                                                                : project.unitSystem);
        m_modifiedLabel->setText(modified ? QStringLiteral("已修改（未保存）")
                                           : QStringLiteral("未修改 / 已保存"));

        m_nodeCountLabel->setText(QString::number(project.nodes.size()));
        m_elementCountLabel->setText(QString::number(project.elements.size()));
        m_loadCountLabel->setText(QString::number(project.loads.size()));
        m_boundaryCountLabel->setText(QString::number(project.boundaryConditions.size()));
        m_nodeResultCountLabel->setText(QString::number(project.nodeResults.size()));
        m_elementResultCountLabel->setText(QString::number(project.elementResults.size()));

        m_solverNameLabel->setText(project.solver.solverName.trimmed().isEmpty()
                                       ? QStringLiteral("（未配置）")
                                       : project.solver.solverName);
        m_solverPathLabel->setText(project.solver.executablePath.trimmed().isEmpty()
                                       ? QStringLiteral("（未配置）")
                                       : project.solver.executablePath);
        m_solverWorkingDirLabel->setText(project.solver.workingDirectory.trimmed().isEmpty()
                                             ? QStringLiteral("（未配置）")
                                             : project.solver.workingDirectory);
        m_solverInputFileLabel->setText(project.solver.inputFileName.trimmed().isEmpty()
                                            ? QStringLiteral("（未配置）")
                                            : project.solver.inputFileName);
        m_solverOutputFileLabel->setText(project.solver.outputFileName.trimmed().isEmpty()
                                             ? QStringLiteral("（未配置）")
                                             : project.solver.outputFileName);
    }
}
