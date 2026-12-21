#pragma once

#include <QHash>
#include <QMainWindow>
#include <QStringList>

class QAction;
class QCloseEvent;
class QDockWidget;
class QLabel;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;

namespace TAS
{
    class ProjectManager;
    class ProjectOverviewPage;

    /**
     * @brief TAS 主窗口：菜单/工具栏、工程/模块导航树、模块页面容器、状态栏。
     *
     * 成员2～成员6通过 registerModulePage() 替换对应模块的占位页面；
     * 通过 projectManager() 获取统一工程数据访问入口。
     */
    class MainWindow : public QMainWindow
    {
        Q_OBJECT
    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

        ProjectManager* projectManager() const { return m_projectManager; }

        /** 打开工程文件；在界面中显示错误提示。供菜单动作和测试调用。 */
        bool openProjectFile(const QString& filePath);

        /** 另存为指定路径；在界面中显示错误提示。供菜单动作和测试调用。 */
        bool saveProjectAsFile(const QString& filePath);

        /** 取得模块页面（含 overview）。key 无效时返回 nullptr。 */
        QWidget* modulePage(const QString& key) const;

        /**
         * @brief 用正式页面替换模块占位页面。
         * @param key ModuleKeys 中的模块键；overview 不允许替换。
         * @param page 新页面，MainWindow 接管其所有权。
         * @return 成功返回 true。
         */
        bool registerModulePage(const QString& key, QWidget* page);

        /** 显示指定模块页面并同步左侧导航。 */
        void showModulePage(const QString& key);

    public slots:
        void newProject();
        void openProject();
        void saveProject();
        void saveProjectAs();
        void showAbout();

    protected:
        void closeEvent(QCloseEvent* event) override;

    private slots:
        void refreshProjectUi();

    private:
        void createActions();
        void createDockAndCentral();
        void createMenus();
        void createToolBar();
        void createStatusBar();
        void addModulePageItem(const QString& key, const QString& title, QWidget* page);

        bool maybeSave();
        bool saveCurrentProject();
        bool saveProjectToPath(const QString& filePath);
        bool saveProjectAsInteractive();
        static QString ensureProjectExtension(const QString& filePath);

        void updateWindowTitle();
        void updateStatusBar();

        ProjectManager* m_projectManager = nullptr;
        ProjectOverviewPage* m_overviewPage = nullptr;
        QTreeWidget* m_moduleTree = nullptr;
        QTreeWidgetItem* m_rootItem = nullptr;
        QStackedWidget* m_pageStack = nullptr;
        QDockWidget* m_moduleDock = nullptr;

        QHash<QString, QWidget*> m_modulePages;
        QHash<QString, QTreeWidgetItem*> m_moduleItems;
        QHash<QString, QString> m_moduleTitles;
        QStringList m_moduleOrder;

        QAction* m_newAction = nullptr;
        QAction* m_openAction = nullptr;
        QAction* m_saveAction = nullptr;
        QAction* m_saveAsAction = nullptr;

        QLabel* m_projectStatusLabel = nullptr;
        QLabel* m_countsStatusLabel = nullptr;
        QLabel* m_solverStatusLabel = nullptr;
    };
}
