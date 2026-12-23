#include <QApplication>
#include <QFileInfo>
#include <QStringList>

#include "MainWindow/TASMainWindow.h"
#include "TASModuleInstaller.h"

#ifdef TAS_WITH_FASTCAE
#include "FITK_Kernel/FITKAppFramework/FITKAppFramework.h"
#include "TASApplicationFactories.h"
#include "TASMainWindowGenerator.h"
#endif

int main(int argc, char* argv[])
{
#ifdef TAS_WITH_FASTCAE
    AppFrame::FITKAbstractMainwindowGenerator::EnableHighDPIScaling();

    AppFrame::FITKApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("TrussAnalysisSystem"));
    app.setApplicationName(QStringLiteral("TAS"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setStyle(QStringLiteral("Fusion"));

    app.regMainWindowGenerator(new TAS::TASMainWindowGenerator());
    app.regGlobalDataFactory(new TAS::TASGlobalDataFactory());
    app.regComponentsFactory(new TAS::TASComponentFactory());
    app.setPluginKey(QStringLiteral("TASPlugin"));

    return app.exec();
#else
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("TrussAnalysisSystem"));
    app.setApplicationName(QStringLiteral("TAS"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setStyle(QStringLiteral("Fusion"));

    TAS::MainWindow window;
    TAS::installModulePages(&window);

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
            window.openProjectFile(info.absoluteFilePath());
            break;
        }
    }

    // 便于测试与文档截图：TAS_START_PAGE=result 可直接打开指定模块页面。
    const QString startPage = qEnvironmentVariable("TAS_START_PAGE");
    if (!startPage.isEmpty())
        window.showModulePage(startPage);

    window.show();
    return app.exec();
#endif
}
