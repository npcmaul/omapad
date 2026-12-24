#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickStyle>
#include <QUrl>
#include <QWindow>

#include "backend.h"
#include "cli.h"
#include "folderbrowser.h"
#include "portalfilepicker.h"
#include "systemtheme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    // Answered before the application exists, so it needs no display.
    if (const std::optional<int> exitCode = Cli::handleArguments(argc, argv))
        return *exitCode;

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("omapad"));
    app.setDesktopFileName(QStringLiteral("omapad"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("omapad")));

    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/IBMPlexMono-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/IBMPlexMono-Italic.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/IBMPlexMono-Bold.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/IBMPlexMono-BoldItalic.ttf"));
    app.setOrganizationName(QStringLiteral("Omapad"));
    app.setOrganizationDomain(QStringLiteral("omapad.local"));

    QQuickStyle::setStyle(QStringLiteral("Material"));

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Backend backend(&app);
    FolderBrowser folderBrowser(&app);
    PortalFilePicker filePicker(&app);
    SystemTheme systemTheme(&app);
    backend.setDarkMode(systemTheme.darkMode());
    backend.setThemeRadius(systemTheme.windowRadius());
    QObject::connect(&systemTheme, &SystemTheme::darkModeChanged, &backend,
                     &Backend::setDarkMode);
    QObject::connect(&systemTheme, &SystemTheme::windowRadiusChanged, &backend,
                     &Backend::setThemeRadius);

    // Carry the text scale into the default font, so the chrome that inherits
    // it (dialog titles, buttons) grows along with the writing area.
    const QFont interfaceFont(QStringLiteral("IBM Plex Mono"));
    const qreal basePointSize = interfaceFont.pointSizeF() > 0
        ? interfaceFont.pointSizeF()
        : app.font().pointSizeF();
    const int basePixelSize = interfaceFont.pixelSize() > 0
        ? interfaceFont.pixelSize()
        : app.font().pixelSize();
    const auto applyInterfaceFont = [&app, interfaceFont, basePointSize, basePixelSize](qreal textScale) {
        QFont scaled = interfaceFont;
        if (basePointSize > 0)
            scaled.setPointSizeF(basePointSize * textScale);
        else if (basePixelSize > 0)
            scaled.setPixelSize(qMax(1, qRound(basePixelSize * textScale)));
        else
            scaled.setPointSizeF(10.0 * textScale);
        app.setFont(scaled);
    };

    // The desktop sets the baseline; the backend folds the user's own text
    // size into it and reports the total.
    backend.setDesktopTextScale(systemTheme.textScale());
    applyInterfaceFont(backend.textScale());
    QObject::connect(&systemTheme, &SystemTheme::textScaleChanged, &backend,
                     &Backend::setDesktopTextScale);
    QObject::connect(&backend, &Backend::textScaleChanged, &app,
                     [&backend, applyInterfaceFont]() {
        applyInterfaceFont(backend.textScale());
    });

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app,
                     [](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings)
            qWarning().noquote() << warning.toString();
    });
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    QObject::connect(&translator, &Translator::changed, &backend, &Backend::retranslate);
    engine.rootContext()->setContextProperty(QStringLiteral("translator"), &translator);
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.rootContext()->setContextProperty(QStringLiteral("folderBrowser"), &folderBrowser);
    engine.rootContext()->setContextProperty(QStringLiteral("filePicker"), &filePicker);

    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "Could not load the Omapad interface; resource available:"
                    << QFile::exists(QStringLiteral(":/Main.qml"));
        return -1;
    }

    backend.setParentWindow(qobject_cast<QWindow *>(engine.rootObjects().constFirst()));

    const QStringList args = app.arguments();
    if (args.size() > 1) {
        const QFileInfo argInfo(args.at(1));
        if (argInfo.exists() && argInfo.isDir()) {
            folderBrowser.setRootPath(argInfo.canonicalFilePath());
            folderBrowser.setSidebarOpen(true);
            const QString newest = folderBrowser.newestNotePath();
            if (!newest.isEmpty())
                backend.openOrStartFile(QUrl::fromLocalFile(newest));
        } else {
            backend.openOrStartFile(QUrl::fromLocalFile(args.at(1)));
            if (!folderBrowser.hasRoot() && argInfo.exists())
                folderBrowser.setRootPath(argInfo.absolutePath());
        }
    } else if (folderBrowser.hasRoot()) {
        const QString lastFile = folderBrowser.lastOpenFile();
        if (!lastFile.isEmpty() && QFileInfo::exists(lastFile)) {
            backend.openOrStartFile(QUrl::fromLocalFile(lastFile));
        } else {
            const QString newest = folderBrowser.newestNotePath();
            if (!newest.isEmpty())
                backend.openOrStartFile(QUrl::fromLocalFile(newest));
        }
    }

    return app.exec();
}
