#pragma once

namespace TAS
{
    class MainWindow;

    /**
     * @brief 把已完成的模块页面注册到主窗口。
     *
     * 当前已接入：模型模块（成员2）、节点荷载与支座约束（成员4）、求解计算（成员5）、
     * 结果模块（成员6）。材料/截面（成员3）仍保留占位页，由对应成员完成后在同一函数内补充注册。
     *
     * @note 页面由主窗口接管所有权，注册后不要再手动 delete。
     */
    void installModulePages(MainWindow* window);
}
