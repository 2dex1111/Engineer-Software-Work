#pragma once

#include "Common/TASModuleKeys.h"
#include "MainWindow/TASMainWindow.h"
#include "Parameter/MaterialPage.h"

namespace TAS
{
    // 仅由主程序或集成测试引用，独立编辑器无需链接 TASGui。
    inline bool installMaterialPage(MainWindow& window)
    {
        auto* page = new MaterialPage(*window.projectManager(), &window);
        if (window.registerModulePage(QString::fromLatin1(ModuleKeys::Material), page))
            return true;
        delete page;
        return false;
    }
}
