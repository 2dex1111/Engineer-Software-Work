#include "Common/ProjectManager.h"

#include <QFileInfo>

namespace TAS
{
    ProjectManager::ProjectManager(QObject* parent)
        : QObject(parent)
    {
    }

    bool ProjectManager::newProject(const QString& name, const QString& description, const QString& unitSystem,
                                    bool markAsModified)
    {
        const bool oldModified = m_modified;
        const bool pathChanged = !m_filePath.isEmpty();

        m_project = TASProject();
        m_project.name = name.trimmed().isEmpty() ? QStringLiteral("未命名工程") : name;
        m_project.description = description;
        m_project.unitSystem = unitSystem.trimmed().isEmpty() ? QStringLiteral("m-N-Pa") : unitSystem;
        m_filePath.clear();
        m_modified = markAsModified;

        if (m_modified != oldModified)
            emit modificationChanged(m_modified);
        if (pathChanged)
            emit filePathChanged(m_filePath);
        emit projectChanged();
        return true;
    }

    bool ProjectManager::openProject(const QString& filePath, QString* error)
    {
        const QString absolutePath = QFileInfo(filePath).absoluteFilePath();
        if (!QFileInfo::exists(absolutePath))
        {
            if (error != nullptr)
                *error = QStringLiteral("工程文件不存在：%1").arg(absolutePath);
            return false;
        }

        TASProject loaded;
        QString loadError;
        if (!TASProject::load(absolutePath, loaded, &loadError))
        {
            if (error != nullptr)
                *error = loadError;
            return false;
        }

        const bool oldModified = m_modified;
        const bool pathChanged = absolutePath != m_filePath;

        m_project = loaded;
        if (m_project.name.trimmed().isEmpty())
            m_project.name = QFileInfo(absolutePath).completeBaseName();
        m_filePath = absolutePath;
        m_modified = false;

        if (oldModified)
            emit modificationChanged(false);
        if (pathChanged)
            emit filePathChanged(m_filePath);
        emit projectChanged();
        return true;
    }

    bool ProjectManager::saveProject(QString* error)
    {
        if (m_filePath.isEmpty())
        {
            if (error != nullptr)
                *error = QStringLiteral("当前工程尚未指定保存路径。");
            return false;
        }
        return saveProjectAs(m_filePath, error);
    }

    bool ProjectManager::saveProjectAs(const QString& filePath, QString* error)
    {
        if (filePath.trimmed().isEmpty())
        {
            if (error != nullptr)
                *error = QStringLiteral("保存路径为空。");
            return false;
        }

        const QString absolutePath = QFileInfo(filePath).absoluteFilePath();
        QString saveError;
        if (!m_project.save(absolutePath, &saveError))
        {
            if (error != nullptr)
                *error = saveError;
            return false;
        }

        const bool oldModified = m_modified;
        const bool pathChanged = absolutePath != m_filePath;
        m_filePath = absolutePath;
        m_modified = false;

        if (oldModified)
            emit modificationChanged(false);
        if (pathChanged)
            emit filePathChanged(m_filePath);
        emit projectChanged();
        return true;
    }

    void ProjectManager::markModified(bool modified)
    {
        if (m_modified != modified)
        {
            m_modified = modified;
            emit modificationChanged(m_modified);
        }
        // 数据内容可能已经由调用者通过 mutableProject() 改变，需要刷新界面摘要。
        emit projectChanged();
    }

    QString ProjectManager::displayName() const
    {
        const QString trimmedName = m_project.name.trimmed();
        return trimmedName.isEmpty() ? QStringLiteral("未命名工程") : trimmedName;
    }
}
