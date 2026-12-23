#pragma once

namespace TAS
{
    class MainWindow;

    /**
     * @brief 把已完成的模块页面注册到主窗口。
     *
     * 当前已接入：模型模块（成员2）、结果模块（成员6）。其余模块（材料/荷载/约束/求解）仍保留占位页，
     * 由对应成员完成后在各自分支上补一行注册代码即可。
     *
     * @note 页面由主窗口接管所有权，注册后不要再手动 delete。
     */
    void installModulePages(MainWindow* window);
}
