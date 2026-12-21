#pragma once

namespace TAS
{
    /**
     * @brief 主界面模块页面标识。成员2～成员6通过 MainWindow::registerModulePage()
     *        使用这些键替换对应的占位页面。
     */
    namespace ModuleKeys
    {
        inline constexpr const char* Overview = "overview";
        inline constexpr const char* Model = "model";
        inline constexpr const char* Material = "material";
        inline constexpr const char* Load = "load";
        inline constexpr const char* Constraint = "constraint";
        inline constexpr const char* Solver = "solver";
        inline constexpr const char* Result = "result";
    }
}
