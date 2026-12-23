#include "TASModuleInstaller.h"

#include "Common/ProjectManager.h"
#include "Common/TASModuleKeys.h"
#include "MainWindow/TASMainWindow.h"
#include "Model/ModelManagerPage.h"
#include "Result/ResultPage.h"

namespace TAS
{
    void installModulePages(MainWindow* window)
    {
        if (window == nullptr)
            return;

        // 成员2：工程模型管理。页面直接复用 MainWindow 的 ProjectManager。
        auto* modelPage = new ModelManagerPage(window->projectManager(), window);
        window->registerModulePage(QString::fromLatin1(ModuleKeys::Model), modelPage);

        // 成员6：结果展示与数据管理。
        auto* resultPage = new ResultPage(window);
        resultPage->setProjectManager(window->projectManager());
        window->registerModulePage(QString::fromLatin1(ModuleKeys::Result), resultPage);
    }
}
