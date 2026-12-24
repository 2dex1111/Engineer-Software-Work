#include "TASModuleInstaller.h"

#include "Common/ProjectManager.h"
#include "Common/TASModuleKeys.h"
#include "Load/BoundaryPage.h"
#include "Load/LoadPage.h"
#include "MainWindow/TASMainWindow.h"
#include "Model/ModelManagerPage.h"
#include "Parameter/MaterialModule.h"
#include "Result/ResultPage.h"
#include "Solver/SolverPage.h"

#include <QObject>

namespace TAS
{
    void installModulePages(MainWindow* window)
    {
        if (window == nullptr)
            return;

        // 成员2：工程模型管理。页面直接复用 MainWindow 的 ProjectManager。
        auto* modelPage = new ModelManagerPage(window->projectManager(), window);
        window->registerModulePage(QString::fromLatin1(ModuleKeys::Model), modelPage);

        // 成员3：材料与截面。嵌入模式复用主窗口工程；公共数据模型暂无 nu 字段，界面会禁用泊松比。
        installMaterialPage(*window);

        // 成员4：节点荷载与支座约束。
        auto* loadPage = new LoadPage(*window->projectManager());
        window->registerModulePage(QString::fromLatin1(ModuleKeys::Load), loadPage);
        auto* boundaryPage = new BoundaryPage(*window->projectManager());
        window->registerModulePage(QString::fromLatin1(ModuleKeys::Constraint), boundaryPage);

        // 成员6：结果展示与数据管理。
        auto* resultPage = new ResultPage(window);
        resultPage->setProjectManager(window->projectManager());
        window->registerModulePage(QString::fromLatin1(ModuleKeys::Result), resultPage);

        // 成员5：求解计算模块。
        auto* solverPage = new SolverPage(*window->projectManager(), window);
        window->registerModulePage(QString::fromLatin1(ModuleKeys::Solver), solverPage);
        QObject::connect(solverPage, &SolverPage::resultRequested, window, [window]() {
            window->showModulePage(QString::fromLatin1(ModuleKeys::Result));
        });
    }
}
