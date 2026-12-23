#pragma once

#include "Common/TASProject.h"
#include "Result/ResultAnalyzer.h"

#include <QStringList>
#include <QWidget>

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace TAS
{
    class ProjectManager;
    class ResultDeformedView;

    /**
     * @brief 结果模块页面（成员6：后处理、结果展示与数据管理）。
     *
     * 功能：
     * - 变形图：未变形轮廓 + 按轴力着色的变形轮廓，可调变形放大系数；
     * - 节点位移表、杆件轴力表：结果数据提取与查看；
     * - 数据管理：导入 `.tasres` 结果文件、导出 CSV / `.tasres`；
     * - 异常处理：无结果、结果与模型不匹配、数值非法时给出明确提示。
     *
     * 通过 ProjectManager 读写工程数据，导入结果后调用 markModified()。
     */
    class ResultPage : public QWidget
    {
        Q_OBJECT
    public:
        explicit ResultPage(QWidget* parent = nullptr);

        /** 绑定工程数据源；传 nullptr 时页面进入只读空态（供测试使用）。 */
        void setProjectManager(ProjectManager* manager);
        ProjectManager* projectManager() const { return m_projectManager; }

        /** 按当前工程数据刷新摘要、表格与变形图。 */
        void refresh();

        /** 导入结果文件到工程；成功返回 true（不弹对话框，便于测试）。 */
        bool importResultFile(const QString& filePath, QString* error = nullptr);
        bool exportCsvFile(const QString& filePath, QString* error = nullptr);
        bool exportJsonFile(const QString& filePath, QString* error = nullptr);

        int nodeTableRowCount() const;
        int elementTableRowCount() const;
        ResultDeformedView* deformedView() const { return m_view; }
        QStringList currentProblems() const { return m_problems; }

    public slots:
        void chooseImportFile();
        void chooseExportCsv();
        void chooseExportJson();
        void applyScale(double scale);
        void autoScale();

    private:
        void buildUi();
        void updateSummary(const ResultSummary& summary);
        void updateTables();
        void updateProblems(const QStringList& problems);
        void setHint(const QString& text);

        ProjectManager* m_projectManager = nullptr;
        QVector<DisplacedNode> m_displaced;
        QStringList m_problems;

        QLabel* m_statusLabel = nullptr;
        QLabel* m_maxDisplacementLabel = nullptr;
        QLabel* m_maxTensionLabel = nullptr;
        QLabel* m_maxCompressionLabel = nullptr;
        QLabel* m_forceCountLabel = nullptr;
        QLabel* m_unitLabel = nullptr;
        QLabel* m_problemLabel = nullptr;
        QLabel* m_hintLabel = nullptr;

        QPushButton* m_importButton = nullptr;
        QPushButton* m_exportCsvButton = nullptr;
        QPushButton* m_exportJsonButton = nullptr;
        QPushButton* m_autoScaleButton = nullptr;

        QDoubleSpinBox* m_scaleSpin = nullptr;
        QCheckBox* m_showUndeformedBox = nullptr;
        QCheckBox* m_showNodeIdsBox = nullptr;

        ResultDeformedView* m_view = nullptr;
        QTableWidget* m_nodeTable = nullptr;
        QTableWidget* m_elementTable = nullptr;
    };
}
