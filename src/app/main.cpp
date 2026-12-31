#include "app/control.h"
#include "app/shellwindow.h"
#include "audio/volume.h"
#include "games/games.h"
#include "media/cover.h"
#include "media/players.h"
#include "plugins/plugins.h"
#include "sensors/monitor.h"
#include "settings/look.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QQmlContext>
#include <QQmlEngine>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QTimer>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("underdeck"));
    // The window is destroyed while its screen is away; that must not end the program.
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption screen(QStringLiteral("screen"), QStringLiteral("Use this connector instead of the Edge."),
                                    QStringLiteral("name"));
    const QCommandLineOption grab(QStringLiteral("grab"), QStringLiteral("Save a picture of the window and quit."),
                                  QStringLiteral("file"));
    // For checking layouts without the screen they are for.
    const QCommandLineOption preview(QStringLiteral("preview"), QStringLiteral("Draw in a plain window of this size."),
                                     QStringLiteral("WxH"));
    parser.addOptions({screen, grab, preview});
    parser.process(app);

    if (!parser.isSet(preview) && QGuiApplication::platformName() != QLatin1String("wayland")) {
        qCritical("Underdeck needs a Wayland session.");
        return 1;
    }

    Control control;
    // Previews and pictures run beside the real dashboard.
    const bool single = !parser.isSet(preview) && !parser.isSet(grab);
    if (single && !control.claim()) {
        return 0;
    }

    // Cover art is the only thing fetched from the network, and it can be turned off.
    Cover cover(control.covers());
    QObject::connect(&control, &Control::coversChanged, &cover, [&] { cover.setAllowNetwork(control.covers()); });
    Players players;
    Volume volume;
    const LibChips chips;
    Monitor monitor(chips);
    Games games(QDir::homePath() + "/.local/share/Steam");
    Look look(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/underdeck");
    QObject::connect(&players, &Players::trackChanged, &cover,
                     [&] { cover.load(players.current() ? players.current()->artUrl() : QString()); });
    cover.load(players.current() ? players.current()->artUrl() : QString());

    // Installed beside the program, or straight from the source tree while developing.
    QString python = QDir::cleanPath(app.applicationDirPath() + "/../share/underdeck/python");
    if (!QFile::exists(python + "/underdeck.py")) {
        python = QStringLiteral(SOURCE_PYTHON);
    }
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/underdeck";
    Plugins plugins(data + "/plugins", data, python);

    const auto prepare = [&](QQuickView *view) {
        view->engine()->addImageProvider(QStringLiteral("cover"), new CoverProvider(&cover));
        QQmlContext *context = view->rootContext();
        context->setContextProperty(QStringLiteral("media"), &players);
        context->setContextProperty(QStringLiteral("cover"), &cover);
        context->setContextProperty(QStringLiteral("volume"), &volume);
        context->setContextProperty(QStringLiteral("monitor"), &monitor);
        context->setContextProperty(QStringLiteral("look"), &look);
        context->setContextProperty(QStringLiteral("app"), &control);
        context->setContextProperty(QStringLiteral("games"), &games);
        context->setContextProperty(QStringLiteral("plugins"), &plugins);
        context->setContextProperty(QStringLiteral("home"), QDir::homePath());
    };

    std::unique_ptr<ShellWindow> window;
    std::unique_ptr<QQuickView> plain;
    if (parser.isSet(preview)) {
        const QStringList size = parser.value(preview).split(QLatin1Char('x'));
        plain = std::make_unique<QQuickView>();
        plain->setResizeMode(QQuickView::SizeRootObjectToView);
        plain->resize(size.value(0).toInt(), size.value(1).toInt());
        prepare(plain.get());
        plain->setSource(QUrl(QStringLiteral("qrc:/qml/Dashboard.qml")));
        plain->show();
    } else {
        window = std::make_unique<ShellWindow>(parser.value(screen), prepare);
        if (single) {
            control.manage([&](bool hidden) { window->setHidden(hidden); });
        }
    }

    if (parser.isSet(grab)) {
        QTimer::singleShot(3000, &app, [&] {
            QQuickView *view = plain ? plain.get() : window->view();
            const bool saved = view && view->grabWindow().save(parser.value(grab));
            app.exit(saved ? 0 : 1);
        });
    }
    return app.exec();
}
