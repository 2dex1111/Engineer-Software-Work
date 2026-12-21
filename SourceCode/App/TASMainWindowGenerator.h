#pragma once

#include "FITK_Kernel/FITKAppFramework/FITKAbstractMainWinGenerator.h"

namespace TAS
{
    /**
     * @brief 将 TAS 主界面接入 FastCAE FITKApplication 的主窗口生成器。
     */
    class TASMainWindowGenerator final : public AppFrame::FITKAbstractMainwindowGenerator
    {
    public:
        explicit TASMainWindowGenerator();

        QWidget* genMainWindow() override;
    };
}
