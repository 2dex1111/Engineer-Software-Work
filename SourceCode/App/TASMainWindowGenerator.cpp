#include "TASMainWindowGenerator.h"

#include "MainWindow/TASMainWindow.h"
#include "TASModuleInstaller.h"

#include <QCoreApplication>
#include <QFileInfo>

namespace TAS
{
    TASMainWindowGenerator::TASMainWindowGenerator()
    {
        showMaximize(false);
    }

    QWidget* TASMainWindowGenerator::genMainWindow()
    {
        auto* window = new MainWindow();
        installModulePages(window);

        // 支持命令行传入工程文件：TASApp.exe path/to/model.tasproj
        const QStringList arguments = QCoreApplication::arguments();
        for (int index = 1; index < arguments.size(); ++index)
        {
            const QString& argument = arguments.at(index);
            if (argument.startsWith(QLatin1Char('-')))
                continue;
            const QFileInfo info(argument);
            if (info.exists() && info.isFile() &&
                info.suffix().compare(QStringLiteral("tasproj"), Qt::CaseInsensitive) == 0)
            {
                window->openProjectFile(info.absoluteFilePath());
                break;
            }
        }
        return window;
    }
}
