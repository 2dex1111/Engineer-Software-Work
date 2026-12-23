#include "TASModuleInstaller.h"

#include "Common/ProjectManager.h"
#include "Common/TASModuleKeys.h"
#include "MainWindow/TASMainWindow.h"
#include "Result/ResultPage.h"
#include "Solver/SolverPage.h"

#include <QObject>

namespace TAS
{
    void installModulePages(MainWindow* window)
    {
        if (window == nullptr)
            return;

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
