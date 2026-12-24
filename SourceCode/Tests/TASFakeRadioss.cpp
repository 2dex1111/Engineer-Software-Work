#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QThread>

namespace
{
    QString realText(double value)
    {
        return QString::number(value, 'E', 13).rightJustified(20, QLatin1Char(' '));
    }

    QString nodeLine(int id, double x, double y)
    {
        return QString::number(id).rightJustified(10, QLatin1Char(' ')) +
               realText(x) + realText(y) + realText(0.0) + QLatin1Char('\n');
    }

    bool writeFile(const QString& path, const QByteArray& contents)
    {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return false;
        file.write(contents);
        file.close();
        return true;
    }

    QString displacementText()
    {
        QString text;
        text += QStringLiteral("#RADIOSS OUTPUT FILE V21 fake\n");
        text += QStringLiteral("/GLOBAL\n");
        text += QStringLiteral("#FORMAT: (1P5E16.9)\n");
        text += QStringLiteral(" 1.000000000E+00 0.000000000E+00 0.000000000E+00 "
                               "0.000000000E+00 0.000000000E+00\n");
        text += QStringLiteral("/NODAL     /VECTOR    /DISPLACEME\n");
        text += QStringLiteral(" Displacement\n");
        text += QStringLiteral("#FORMAT: (I10,1P3E20.13)\n");
        text += QStringLiteral("# USRNOD               X               Y               Z\n");
        text += nodeLine(1, 0.0, 0.0);
        text += nodeLine(2, 6.6666666666667e-05, 0.0);
        text += nodeLine(3, 3.3333333333333e-05, -1.5243e-04);
        text += QStringLiteral("/ENDDATA\n");
        return text;
    }
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    const QStringList arguments = QCoreApplication::arguments();
    QString inputFile;
    for (int index = 1; index + 1 < arguments.size(); ++index)
    {
        if (arguments.at(index) == QStringLiteral("-i") &&
            index + 1 < arguments.size())
        {
            inputFile = arguments.at(index + 1);
            break;
        }
    }
    if (inputFile.isEmpty())
        return 64;

    const QString fileName = QFileInfo(inputFile).fileName();
    const bool starter = fileName.endsWith(QStringLiteral("_0000.rad"), Qt::CaseInsensitive);
    const bool engine = fileName.endsWith(QStringLiteral("_0001.rad"), Qt::CaseInsensitive);
    if (!starter && !engine)
        return 65;

    QString root = fileName;
    root.chop(4);
    root.chop(5);
    const QString mode = qEnvironmentVariable("TAS_FAKE_MODE",
                                              QStringLiteral("ok"));
    const QDir workingDirectory = QDir::current();
    writeFile(workingDirectory.filePath(QStringLiteral("tas_fake_environment.txt")),
              QByteArray("TEMP=") + qgetenv("TEMP") + QByteArray("\nTMP=") +
                  qgetenv("TMP") + QByteArray("\n"));

    if (mode == QStringLiteral("hang"))
    {
        QThread::sleep(30);
        return 0;
    }

    if (starter)
    {
        if (mode == QStringLiteral("starter-fail"))
        {
            writeFile(workingDirectory.filePath(root + QStringLiteral("_0000.out")),
                      " ERROR TERMINATION \n");
            return 1;
        }
        writeFile(workingDirectory.filePath(root + QStringLiteral("_0000.out")),
                  " NORMAL TERMINATION \n");
        return 0;
    }

    if (mode == QStringLiteral("engine-fail"))
    {
        writeFile(workingDirectory.filePath(root + QStringLiteral("_0001.out")),
                  " ERROR TERMINATION \n");
        return 2;
    }
    if (mode == QStringLiteral("engine-no-normal"))
    {
        writeFile(workingDirectory.filePath(root + QStringLiteral("_0001.out")),
                  " RUN ENDED \n");
        return 0;
    }

    writeFile(workingDirectory.filePath(root + QStringLiteral("_0001.out")),
              " NORMAL TERMINATION \n");
    if (mode == QStringLiteral("engine-no-output"))
        return 0;
    if (mode == QStringLiteral("engine-bad-output"))
    {
        writeFile(workingDirectory.filePath(root + QStringLiteral("_0001.sty")),
                  "not a displacement output\n");
        return 0;
    }

    writeFile(workingDirectory.filePath(root + QStringLiteral("_0001.sty")),
              displacementText().toLatin1());
    return 0;
}
