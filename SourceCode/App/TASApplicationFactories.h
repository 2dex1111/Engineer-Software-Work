#pragma once

#include "FITK_Kernel/FITKAppFramework/FITKAbstractGlobalDataFactory.h"
#include "FITK_Kernel/FITKAppFramework/FITKComponentFactory.h"
#include "FITK_Kernel/FITKAppFramework/FITKComponentInterface.h"

namespace TAS
{
    /**
     * @brief 最小全局数据工厂。
     *
     * TAS 的工程数据由 ProjectManager 管理；FastCAE 全局数据槽位当前保持为空。
     * 后续若需要接入 FastCAE 的几何/网格/后处理数据对象，在此返回对应对象。
     */
    class TASGlobalDataFactory final : public AppFrame::FITKAbstractGlobalDataFactory
    {
    };

    /**
     * @brief 最小组件工厂。当前不注册 FastCAE 组件，后续可在此扩展插件/组件。
     */
    class TASComponentFactory final : public AppFrame::FITKComponentFactory
    {
    private:
        QList<AppFrame::FITKComponentInterface*> createComponents() override
        {
            return QList<AppFrame::FITKComponentInterface*>();
        }
    };
}
