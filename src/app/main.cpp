#include "app/actions.h"
#include "app/brightness.h"
#include "input/keylabels.h"
#include "input/remote.h"
#include "obs/shortcuts.h"
#include "obs/tools.h"
#include "twitch/twitch.h"
#include "app/control.h"
#include "app/extrascreens.h"
#include "app/placer.h"
#include "app/setup.h"
#include "app/typing.h"
#include "app/updater.h"
#include "apps/apps.h"
#include "notify/notifications.h"
#include "obs/mixer.h"
#include "obs/obs.h"
#include "obs/studio.h"
#include "power/batteries.h"
#include "weather/weather.h"
#include "web/engine.h"
#include "app/shellwindow.h"
#include "audio/appvolumes.h"
#include "audio/spectrum.h"
#include "audio/volume.h"
#include "calendar/calendar.h"
#include "extras/clocks.h"
#include "extras/notes.h"
#include "games/friends.h"
#include "home/assistant.h"
#include "rgb/openrgb.h"
#include "extras/photos.h"
#include "extras/sounds.h"
#include "extras/sysupdates.h"
#include "extras/pads.h"
#include "extras/todos.h"
#include "audio/miclevel.h"
#include "games/downloads.h"
#include "sensors/drives.h"
#include "sensors/processes.h"
#include "games/games.h"
#include "media/cover.h"
#include "media/players.h"
#include "plugins/detector.h"
#include "plugins/checker.h"
#include "plugins/installer.h"
#include "plugins/plugins.h"
#include "plugins/sidestage.h"
#include "plugins/stage.h"
#include "sensors/monitor.h"
#include "settings/look.h"

#include <QSettings>
#include <QApplication>
#include <QCommandLineParser>
#include <QQmlContext>
#include <QQmlEngine>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QQmlComponent>
#include <QSslSocket>
#include <QTimer>

int main(int argc, char *argv[]) {
    // The engine for the video player has to be in before the application is made.
    WebEngine::load(QFile::exists(QFileInfo(QStringLiteral("/proc/self/exe")).canonicalPath() + "/../VERSION"));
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
    const QCommandLineOption side(QStringLiteral("side"), QStringLiteral("With --preview, draw an extra screen."));
    const QCommandLineOption setTouch(QStringLiteral("setup-touch"), QStringLiteral("Match the Edge's touchscreen to it and quit."));
    const QCommandLineOption resetTouch(QStringLiteral("reset-touch"), QStringLiteral("Undo --setup-touch and quit."));
    const QCommandLineOption selfCheck(QStringLiteral("self-check"), QStringLiteral("Load everything, then quit."));
    parser.addOptions({screen, grab, preview, side, setTouch, resetTouch, selfCheck});
    parser.process(app);

    const bool offscreen = parser.isSet(preview) || parser.isSet(selfCheck);
    if (!offscreen && QGuiApplication::platformName() != QLatin1String("wayland")) {
        qCritical("Underdeck needs a Wayland session.");
        return 1;
    }

    if (parser.isSet(setTouch) || parser.isSet(resetTouch)) {
        return Setup::installTouch(parser.isSet(resetTouch));
    }

    Control control;
    // Previews and pictures run beside the real dashboard.
    const bool single = !offscreen && !parser.isSet(grab);
    if (single && !control.claim()) {
        return 0;
    }

    // Cover art is the only thing fetched from the network, and it can be turned off.
    Cover cover(control.covers());
    QObject::connect(&control, &Control::coversChanged, &cover, [&] { cover.setAllowNetwork(control.covers()); });
    Players players;
    QSettings kept(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
    players.setLock(kept.value("media/lock").toString(), kept.value("media/lockName").toString());
    QObject::connect(&players, &Players::lockChanged, &players, [&] {
        kept.setValue("media/lock", players.lockKey());
        kept.setValue("media/lockName", players.lockedName());
    });
    Volume volume;
    AppVolumes appVolumes(volume);
    Spectrum spectrum(volume);
    MicLevel mic(volume);
    Drives drives;
    Downloads downloads(QDir::homePath() + "/.local/share/Steam");
    Processes processes;
    Calendar calendar;
    Clocks clocks;
    Photos photos;
    Sounds sounds;
    SystemUpdates sysUpdates;
    const LibChips chips;
    Monitor monitor(chips);
    Games games(QDir::homePath() + "/.local/share/Steam");
    Friends friends(QDir::homePath() + "/.local/share/Steam", QUrl(QStringLiteral("https://api.steampowered.com")));
    QObject::connect(&games, &Games::runningChanged, &friends, [&] { friends.setGame(games.runningApp()); });
    HomeAssistant homeAssistant;
    OpenRgb rgb;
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
    Todos todos(data + "/todo.json");
    Pads pads(data + "/shortcuts.json");
    Notes notes(data + "/notes.txt");
    Plugins plugins(data + "/plugins", data, python);
    Stage stage(plugins);
    Detector detector(plugins);
    QObject::connect(&detector, &Detector::playing, &games, &Games::setOther);
    Installer installer(plugins, data);
    PluginChecker pluginChecker(plugins);

    monitor.setFahrenheit(control.fahrenheit());
    QObject::connect(&control, &Control::fahrenheitChanged, &monitor,
                     [&] { monitor.setFahrenheit(control.fahrenheit()); });

    Actions actions;
    Typing typing;
    Batteries batteries;
    Notifications notifications;
    Weather weather;
    const QString obsSettings = "/obs-studio/plugin_config/obs-websocket/config.json";
    Obs obs({QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + obsSettings,
             QDir::homePath() + "/.var/app/com.obsproject.Studio/config" + obsSettings});
    ObsStudio obsStudio(obs);
    ObsMixer obsMixer(obs);
    ObsTools obsTools(obs);
    ObsShortcuts obsShortcuts(obs);
    QObject::connect(&games, &Games::runningChanged, &obsShortcuts,
                     [&] { obsShortcuts.gameRunning(games.running().value("name").toString()); });
    Apps apps;
    const auto nameGames = [&] {
        QStringList names;
        for (const QVariant &app : apps.all()) {
            if (app.toMap().value("game").toBool()) {
                names << app.toMap().value("name").toString();
            }
        }
        games.setKnown(names);
    };
    QObject::connect(&apps, &Apps::changed, &games, nameGames);
    nameGames();
    Setup setup;
    ExtraScreens extraScreens(stage, setup);
    Updater updater;
    QObject::connect(&updater, &Updater::installed, &control, [&](const QString &program) {
        control.release();
        QProcess::startDetached(program, {});
        app.quit();
    });
    // Without a window, as in a preview, an Edge is assumed if there is one.
    std::function<QScreen *()> dashboardScreen;
    Brightness brightness([&dashboardScreen] {
        const QScreen *screen = dashboardScreen ? dashboardScreen() : nullptr;
        return screen ? Brightness::Screen{screen->model(), screen->name()}
                      : Brightness::Screen{QStringLiteral("XENEON EDGE"), {}};
    });

    Remote remote;
    KeyLabels keyLabels;
    // Underdeck's own registration with Twitch; public by design. Another can be set instead.
    const QSettings chosen(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
    Twitch twitch(chosen.value("twitch/client_id", QStringLiteral("g8asqsz62ax0vmqpu49tc4uucwpp16")).toString());
    QObject::connect(twitch.watch(), &TwitchWatch::chosen, &app, [](const QString &login) {
        QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck")).setValue("twitch/watching", login);
    });
    const QString watched = chosen.value("twitch/watching").toString();
    if (!watched.isEmpty()) {
        twitch.watch()->restore(watched);
    }
    twitch.resume();
    WebEngine webEngine(QStringLiteral(UNDERDECK_VERSION));

    const auto prepare = [&](QQuickView *view) {
        if (!WebEngine::imports().isEmpty()) {
            view->engine()->addImportPath(WebEngine::imports());
        }
        view->engine()->addImageProvider(QStringLiteral("cover"), new CoverProvider(&cover));
        view->engine()->addImageProvider(QStringLiteral("icon"), new IconProvider);
        view->rootContext()->setContextProperty(QStringLiteral("apps"), &apps);
        view->rootContext()->setContextProperty(QStringLiteral("desktop"), &actions);
        view->rootContext()->setContextProperty(QStringLiteral("obs"), &obs);
        view->rootContext()->setContextProperty(QStringLiteral("notifications"), &notifications);
        view->rootContext()->setContextProperty(QStringLiteral("batteries"), &batteries);
        view->rootContext()->setContextProperty(QStringLiteral("obsStudio"), &obsStudio);
        view->rootContext()->setContextProperty(QStringLiteral("obsMixer"), &obsMixer);
        view->rootContext()->setContextProperty(QStringLiteral("obsTools"), &obsTools);
        view->rootContext()->setContextProperty(QStringLiteral("obsShortcuts"), &obsShortcuts);
        view->rootContext()->setContextProperty(QStringLiteral("weather"), &weather);
        QQmlContext *context = view->rootContext();
        context->setContextProperty(QStringLiteral("media"), &players);
        context->setContextProperty(QStringLiteral("cover"), &cover);
        context->setContextProperty(QStringLiteral("volume"), &volume);
        context->setContextProperty(QStringLiteral("appVolumes"), &appVolumes);
        context->setContextProperty(QStringLiteral("monitor"), &monitor);
        context->setContextProperty(QStringLiteral("spectrum"), &spectrum);
        context->setContextProperty(QStringLiteral("processes"), &processes);
        context->setContextProperty(QStringLiteral("calendar"), &calendar);
        context->setContextProperty(QStringLiteral("clocks"), &clocks);
        context->setContextProperty(QStringLiteral("photos"), &photos);
        context->setContextProperty(QStringLiteral("sounds"), &sounds);
        context->setContextProperty(QStringLiteral("sysUpdates"), &sysUpdates);
        context->setContextProperty(QStringLiteral("todos"), &todos);
        context->setContextProperty(QStringLiteral("pads"), &pads);
        context->setContextProperty(QStringLiteral("mic"), &mic);
        context->setContextProperty(QStringLiteral("brightness"), &brightness);
        context->setContextProperty(QStringLiteral("remote"), &remote);
        context->setContextProperty(QStringLiteral("twitch"), &twitch);
        context->setContextProperty(QStringLiteral("webEngine"), &webEngine);
        context->setContextProperty(QStringLiteral("keyLabels"), &keyLabels);
        context->setContextProperty(QStringLiteral("drives"), &drives);
        context->setContextProperty(QStringLiteral("downloads"), &downloads);
        context->setContextProperty(QStringLiteral("notes"), &notes);
        context->setContextProperty(QStringLiteral("friends"), &friends);
        context->setContextProperty(QStringLiteral("homeAssistant"), &homeAssistant);
        context->setContextProperty(QStringLiteral("rgb"), &rgb);
        context->setContextProperty(QStringLiteral("look"), &look);
        context->setContextProperty(QStringLiteral("app"), &control);
        context->setContextProperty(QStringLiteral("games"), &games);
        context->setContextProperty(QStringLiteral("plugins"), &plugins);
        context->setContextProperty(QStringLiteral("typing"), &typing);
        context->setContextProperty(QStringLiteral("pluginScreen"), &stage);
        context->setContextProperty(QStringLiteral("installer"), &installer);
        context->setContextProperty(QStringLiteral("pluginChecker"), &pluginChecker);
        context->setContextProperty(QStringLiteral("extraScreens"), &extraScreens);
        context->setContextProperty(QStringLiteral("setup"), &setup);
        context->setContextProperty(QStringLiteral("updater"), &updater);
        context->setContextProperty(QStringLiteral("home"), QDir::homePath());
    };

    std::unique_ptr<ShellWindow> window;
    std::unique_ptr<QQuickView> welcome;
    std::unique_ptr<QQuickView> plain;
    if (offscreen) {
        const QStringList size = parser.value(preview).split(QLatin1Char('x'));
        plain = std::make_unique<QQuickView>();
        plain->setResizeMode(QQuickView::SizeRootObjectToView);
        plain->resize(size.value(0, "2560").toInt(), size.value(1, "720").toInt());
        prepare(plain.get());
        if (parser.isSet(side)) {
            plain->rootContext()->setContextProperty(QStringLiteral("pluginScreen"),
                                                     new SideStage(stage, 1, {}, plain.get()));
        }
        plain->setSource(QUrl(parser.isSet(side) ? QStringLiteral("qrc:/qml/SideScreen.qml")
                                                 : QStringLiteral("qrc:/qml/Dashboard.qml")));
        if (parser.isSet(selfCheck)) {
            // A missing library or QML module shows up here.
            if (QFile::exists(QCoreApplication::applicationDirPath() + "/../qml/QtMultimedia/qmldir")) {
                // A package carries video support; say so if this system cannot load it.
                QQmlComponent video(plain->engine());
                video.setData("import QtMultimedia\nMediaPlayer {}", QUrl());
                const std::unique_ptr<QObject> player(video.create());
                if (!player) {
                    qWarning("Video backgrounds will not work here: %s", qPrintable(video.errorString()));
                }
            }
            if (!QSslSocket::supportsSsl()) {
                qWarning("No secure connections, so no updates: OpenSSL could not be loaded.");
                return 1;
            }
            return plain->status() == QQuickView::Ready && plain->rootObject() ? 0 : 1;
        }
        plain->show();
    } else {
        window = std::make_unique<ShellWindow>(parser.value(screen), setup, prepare);
        QObject::connect(&setup, &Setup::screenChosen, window.get(), &ShellWindow::refresh);
        QObject::connect(&typing, &Typing::wantedChanged, window.get(),
                         [&] { window->setTyping(typing.wanted()); });
        if (single) {
            control.manage([&](bool hidden) {
                window->setHidden(hidden);
                extraScreens.setHidden(hidden);
            });
            extraScreens.start(*window, prepare);
            QObject::connect(&app, &QCoreApplication::aboutToQuit, &extraScreens, &ExtraScreens::stop);
        }
        // An Edge's touch is set up without asking, now or when one is plugged in later.
        if (single) {
            setup.autoTouch();
            QObject::connect(&setup, &Setup::changed, &setup, &Setup::autoTouch, Qt::QueuedConnection);
        }
        // Ask for a screen on first run, even with an Edge found; offer touch again only if setting it failed.
        if (single && parser.value(screen).isEmpty() && (setup.needsScreen() || setup.needsTouch())) {
            welcome = std::make_unique<QQuickView>();
            welcome->setTitle(QStringLiteral("Set up Underdeck"));
            welcome->setResizeMode(QQuickView::SizeRootObjectToView);
            welcome->resize(640, 460);
            welcome->rootContext()->setContextProperty(QStringLiteral("setup"), &setup);
            welcome->setSource(QUrl(QStringLiteral("qrc:/qml/Welcome.qml")));
            welcome->show();
            QObject::connect(&setup, &Setup::changed, welcome.get(), [&] {
                if (!setup.needsScreen() && !setup.needsTouch()) {
                    welcome->close();
                }
            });
        }
    }

    dashboardScreen = [&window] { return window ? window->screen() : nullptr; };

    Placer placer([&] { return window ? window->screen() : nullptr; });
    QObject::connect(&apps, &Apps::launching, &placer, &Placer::prepare);
    QObject::connect(&sysUpdates, &SystemUpdates::opening, &placer, &Placer::prepare);
    QObject::connect(&pads, &Pads::openApp, &apps, &Apps::launch);
    // What a shortcut starts opens on the main screen, like anything else started from here.
    QObject::connect(&pads, &Pads::run, &placer, [&](const QString &program, const QStringList &arguments) {
        placer.prepare();
        QProcess::startDetached(program, arguments, QDir::homePath());
    });
    QObject::connect(&games, &Games::launching, &placer, &Placer::prepare);
    QObject::connect(&calendar, &Calendar::opening, &placer, &Placer::prepare);

    if (single) {
        updater.start();
        // Plugins follow the same choice as the app: looked for daily, or not at all.
        pluginChecker.setAutomatic(updater.automatic());
        QObject::connect(&updater, &Updater::changed, &pluginChecker,
                         [&] { pluginChecker.setAutomatic(updater.automatic()); });
        weather.refresh();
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
