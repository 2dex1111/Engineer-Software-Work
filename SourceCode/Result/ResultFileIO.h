#pragma once

#include "Common/TASProject.h"

#include <QJsonObject>
#include <QString>
#include <QVector>

namespace TAS
{
    /**
     * @brief 计算结果文件的读写（后处理数据管理）。
     *
     * 支持两种交付格式：
     * - `.tasres`（JSON）：TAS 结果交换格式，可再导入回工程，便于成员5的求解适配层输出；
     * - `.csv`：面向 Excel/报告的表格导出（UTF-8 BOM，含节点位移与杆件轴力两节）。
     *
     * 约定：轴力受拉为正、受压为负；位移使用工程单位体系中的长度单位。
     */
    class ResultFileIO
    {
    public:
        static constexpr const char* FormatName = "TAS-Result";
        static constexpr int FormatVersion = 1;

        /** 组装结果 JSON（含工程名、单位体系、求解器与时间戳等元信息）。 */
        static QJsonObject toJson(const TASProject& project);

        /**
         * @brief 解析结果 JSON。
         * @param[out] nodeResults 节点位移结果
         * @param[out] elementResults 杆件轴力结果
         * @return 解析成功返回 true；格式/版本/字段错误时返回 false 并写入 error。
         */
        static bool fromJson(const QJsonObject& root, QVector<NodeResult>& nodeResults,
                             QVector<ElementResult>& elementResults, QString* error = nullptr);

        /** 读取 .tasres 文件。 */
        static bool readFile(const QString& filePath, QVector<NodeResult>& nodeResults,
                             QVector<ElementResult>& elementResults, QString* error = nullptr);

        /**
         * @brief 读取结果文件并写入工程（不负责 markModified，由调用方处理）。
         * @note 解析失败时不会修改 project。
         */
        static bool importInto(const QString& filePath, TASProject& project, QString* error = nullptr);

        /** 写出 .tasres 结果文件。 */
        static bool exportJson(const TASProject& project, const QString& filePath, QString* error = nullptr);

        /** 写出 .csv 结果表（节点位移 + 杆件轴力两节）。 */
        static bool exportCsv(const TASProject& project, const QString& filePath, QString* error = nullptr);
    };
}
