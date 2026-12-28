#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlContext>
#include <QScreen>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QtWebEngineQuick>
#include <QQuickWebEngineProfile>
#include <LayerShellQt/window.h>
#include <QMap>
#include <QSet>
#include <QTimer>
#include <QVector>
#include <QRect>
#include <QRegion>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>

#include "systemstats.h"

static QString getSocketPath() {
    QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtimeDir.isEmpty()) {
        runtimeDir = QDir::tempPath();
    }
    return runtimeDir + "/omarchy-html-wallpaper.sock";
}

static QString sampleWallpaperPath() {
    return QDir::homePath() + "/.config/omarchy/wallpapers/hdmi.html";
}

struct MonitorConfig {
    QString url;
    bool interactive = false;
    QVector<QRect> regions;
};

class WallpaperManager : public QObject {
    Q_OBJECT
public:
    explicit WallpaperManager(QObject *parent = nullptr) : QObject(parent) {
        loadConfig();
        m_statsTimer.setInterval(2000);
        connect(&m_statsTimer, &QTimer::timeout, this, &WallpaperManager::publishSystemStats);
        connect(qApp, &QGuiApplication::screenAdded, this, &WallpaperManager::onScreenAdded);
        connect(qApp, &QGuiApplication::screenRemoved, this, &WallpaperManager::onScreenRemoved);
        setupScreens();
        setupIpcServer();
    }

    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::MouseButtonPress) {
            QMouseEvent *me = static_cast<QMouseEvent*>(event);
            qDebug() << "[omarchy-html-wallpaper] MousePress at:" << me->pos() << "button:" << me->button();
        } else if (event->type() == QEvent::MouseButtonRelease) {
            QMouseEvent *me = static_cast<QMouseEvent*>(event);
            qDebug() << "[omarchy-html-wallpaper] MouseRelease at:" << me->pos();
        }
        return QObject::eventFilter(watched, event);
    }

    void loadConfig() {
        QString configPath = QDir::homePath() + "/.config/omarchy/html-backgrounds.json";
        QFile file(configPath);
        if (file.open(QIODevice::ReadOnly)) {
            QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
            QJsonObject obj = doc.object();
            QJsonObject monitors = obj.value("monitors").toObject();
            for (auto it = monitors.begin(); it != monitors.end(); ++it) {
                QString screenName = it.key();
                QJsonObject monObj = it.value().toObject();
                QString url = monObj.value("url").toString();
                if (url.startsWith("~/")) {
                    url = QUrl::fromLocalFile(QDir::homePath() + url.mid(1)).toString();
                }
                bool interactive = monObj.value("interactive").toBool(false);

                QVector<QRect> regions;
                QJsonArray regArr = monObj.value("regions").toArray();
                for (const QJsonValue &v : regArr) {
                    QJsonObject ro = v.toObject();
                    int x = ro.value("x").toInt(0);
                    int y = ro.value("y").toInt(0);
                    int w = ro.value("width").toInt(0);
                    int h = ro.value("height").toInt(0);
                    if (w > 0 && h > 0) {
                        regions.append(QRect(x, y, w, h));
                    }
                }

                if (!url.isEmpty()) {
                    m_configs[screenName] = { url, interactive, regions };
                }
            }
        }

        // Default fallback specifically for HDMI-A-1 if not explicitly in config:
        if (!m_configs.contains("HDMI-A-1")) {
            m_configs["HDMI-A-1"] = {
                QUrl::fromLocalFile(sampleWallpaperPath()).toString(),
                false,
                {}
            };
        }
    }

    void setupScreens() {
        for (QScreen *screen : QGuiApplication::screens()) {
            setupScreen(screen);
        }
    }

    void setupScreen(QScreen *screen) {
        if (!screen) return;
        QString name = screen->name();
        if (!m_configs.contains(name)) return;
        if (m_views.contains(name)) return;

        const QUrl url(m_configs[name].url);
        const bool isSample = url.isLocalFile() && QDir::cleanPath(url.toLocalFile()) == sampleWallpaperPath();
        qDebug() << "[omarchy-html-wallpaper] Initializing wallpaper for screen:" << name << "URL:" << url;

        QQuickView *view = new QQuickView();
        view->QObject::setParent(this);
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setScreen(screen);
        view->rootContext()->setContextProperty("wallpaperUrl", url);
        view->rootContext()->setContextProperty("wallpaperManager", this);
        view->rootContext()->setContextProperty("wallpaperProfile",
            isSample ? sampleProfile(name) : QQuickWebEngineProfile::defaultProfile());
        view->setSource(QUrl("qrc:/wallpaper.qml"));
        view->setColor(QColor(Qt::transparent));
        view->installEventFilter(this);

        // Configure LayerShellQt on LayerBottom (above static wallpaper, below windows)
        LayerShellQt::Window *lsw = LayerShellQt::Window::get(view);
        if (lsw) {
            lsw->setLayer(LayerShellQt::Window::LayerBottom);
            lsw->setAnchors(LayerShellQt::Window::Anchors(
                LayerShellQt::Window::AnchorTop |
                LayerShellQt::Window::AnchorBottom |
                LayerShellQt::Window::AnchorLeft |
                LayerShellQt::Window::AnchorRight
            ));
            lsw->setExclusiveZone(-1);
            lsw->setScope("html-wallpaper-" + name);
            lsw->setScreen(screen);
        }

        view->show();
        m_views[name] = view;

        if (isSample && view->rootObject()) {
            m_statsViews.insert(view);
            if (!m_statsTimer.isActive()) {
                m_systemStats.sample();
                m_statsTimer.start();
            }
        }

        connect(view, &QWindow::widthChanged, this, [this, name]() { applyInteraction(name); });
        connect(view, &QWindow::heightChanged, this, [this, name]() { applyInteraction(name); });

        // Apply input masking & keyboard interactivity based on config
        applyInteraction(name);
    }

    void applyInteraction(const QString &screenName) {
        if (!m_views.contains(screenName)) return;
        QQuickView *view = m_views[screenName];
        if (!view) return;

        const MonitorConfig &cfg = m_configs[screenName];
        LayerShellQt::Window *lsw = LayerShellQt::Window::get(view);

        QScreen *screen = view->screen();
        int screenW = 1080;
        int screenH = 1920;
        if (screen) {
            screenW = screen->geometry().width();
            screenH = screen->geometry().height();
        }
        int w = qMax(view->width(), screenW);
        int h = qMax(view->height(), screenH);

        if (!cfg.interactive) {
            // Mode 1: Passthrough
            // In QtWayland, an empty QRegion() resets wl_surface_set_input_region(NULL),
            // which tells Wayland that the ENTIRE surface accepts input.
            // Setting an offscreen 1x1 region ensures Wayland receives a valid wl_region
            // with 0 intersection on screen, granting 100% click passthrough.
            view->setMask(QRegion(QRect(-10, -10, 1, 1)));
            if (lsw) {
                lsw->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            }
            qDebug() << "[omarchy-html-wallpaper] Interaction on" << screenName << "set to: PASSTHROUGH (off)";
        } else {
            // Mode 2 & 3: Interactive
            if (!cfg.regions.isEmpty() && !m_fullInteraction.contains(screenName)) {
                // Selective Region Masking: only specified bounding boxes receive mouse events
                QRegion selectiveMask;
                for (const QRect &r : cfg.regions) {
                    selectiveMask += r;
                }
                view->setMask(selectiveMask);
                qDebug() << "[omarchy-html-wallpaper] Interaction on" << screenName
                         << "set to: SELECTIVE REGIONS (" << cfg.regions.size() << "regions)";
            } else {
                // Full Screen Interactive: entire desktop receives clicks for the web app
                int maxDim = qMax(w, h);
                view->setMask(QRegion(0, 0, maxDim, maxDim));
                qDebug() << "[omarchy-html-wallpaper] Interaction on" << screenName
                         << "set to: FULL INTERACTIVE (mask:" << maxDim << "x" << maxDim << ")";
            }

            if (lsw) {
                // OnDemand keyboard interactivity: receives keys when clicking an input,
                // but releases back immediately when clicking other windows.
                lsw->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
            }
        }
    }

    void toggleInteractive(const QString &targetScreen = QString()) {
        QString screenName = targetScreen;
        if (screenName.isEmpty()) {
            if (!m_configs.isEmpty()) {
                screenName = m_configs.firstKey();
            }
        }

        if (screenName.isEmpty() || !m_configs.contains(screenName)) {
            qDebug() << "[omarchy-html-wallpaper] No matching screen to toggle.";
            return;
        }

        bool nextState = !m_configs[screenName].interactive;
        m_configs[screenName].interactive = nextState;
        m_fullInteraction.remove(screenName);
        applyInteraction(screenName);

        if (nextState && m_views.contains(screenName)) {
            m_views[screenName]->requestActivate();
        }

        QString statusText = nextState ? "Tương tác: BẬT (Interactive ON)" : "Tương tác: TẮT (Passthrough)";
        QProcess::startDetached("notify-send", {
            "-a", "HTML Wallpaper",
            "-t", "2000",
            "HTML Wallpaper (" + screenName + ")",
            statusText
        });
    }

    bool toggleEditor(const QString &targetScreen) {
        const QString screenName = targetScreen.isEmpty() && !m_views.isEmpty()
            ? m_views.firstKey() : targetScreen;
        if (!m_views.contains(screenName) || !m_views[screenName]->rootObject()) return false;

        return QMetaObject::invokeMethod(m_views[screenName]->rootObject(), "toggleEditor",
                                         Q_ARG(QVariant, screenName));
    }

    // Called from wallpaper.qml once the page reports whether its editor is open.
    Q_INVOKABLE void setEditing(const QString &screenName, bool editing) {
        if (!m_views.contains(screenName)) return;

        MonitorConfig &cfg = m_configs[screenName];
        if (editing) {
            if (!m_fullInteraction.contains(screenName)) {
                m_fullInteraction.insert(screenName, cfg.interactive);
            }
            cfg.interactive = true;
        } else if (m_fullInteraction.contains(screenName)) {
            cfg.interactive = m_fullInteraction.take(screenName);
        }
        applyInteraction(screenName);
        if (editing) m_views[screenName]->requestActivate();
    }

    void reloadConfig() {
        qDebug() << "[omarchy-html-wallpaper] Reloading configuration...";
        m_fullInteraction.clear();
        loadConfig();
        for (auto it = m_views.begin(); it != m_views.end(); ++it) {
            applyInteraction(it.key());
        }
        QProcess::startDetached("notify-send", {
            "-a", "HTML Wallpaper",
            "-t", "1500",
            "HTML Wallpaper",
            "Đã tải lại cấu hình (Config reloaded)"
        });
    }

    QString getStatusJson() const {
        QJsonObject root;
        QJsonObject mons;
        for (auto it = m_configs.begin(); it != m_configs.end(); ++it) {
            QJsonObject m;
            m["url"] = it.value().url;
            m["interactive"] = it.value().interactive;
            m["regions_count"] = it.value().regions.size();
            m["active"] = m_views.contains(it.key());
            mons[it.key()] = m;
        }
        root["monitors"] = mons;
        return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    }

    void onScreenAdded(QScreen *screen) {
        qDebug() << "[omarchy-html-wallpaper] Screen connected:" << (screen ? screen->name() : "unknown");
        setupScreen(screen);
    }

    void onScreenRemoved(QScreen *screen) {
        for (auto it = m_views.begin(); it != m_views.end(); ) {
            if (it.value()->screen() == screen) {
                qDebug() << "[omarchy-html-wallpaper] Screen disconnected, cleanup:" << it.key();
                m_fullInteraction.remove(it.key());
                m_statsViews.remove(it.value());
                it.value()->deleteLater();
                it = m_views.erase(it);
            } else {
                ++it;
            }
        }
        if (m_statsViews.isEmpty()) {
            m_statsTimer.stop();
            m_systemStats.reset();
        }
    }

private:
    void publishSystemStats() {
        const QVariant snapshot(QString::fromUtf8(QJsonDocument(m_systemStats.sample()).toJson(QJsonDocument::Compact)));
        for (auto *view : m_statsViews) {
            QMetaObject::invokeMethod(view->rootObject(), "publishSystemStats", Q_ARG(QVariant, snapshot));
        }
    }

    QQuickWebEngineProfile *sampleProfile(const QString &screenName) {
        auto *&profile = m_sampleProfiles[screenName];
        if (!profile) {
            const QString storageName = "wallpaper-" + QString::fromLatin1(screenName.toUtf8().toHex());
            profile = new QQuickWebEngineProfile(storageName, qApp);
        }
        return profile;
    }

    void setupIpcServer() {
        QString sockPath = getSocketPath();
        QLocalServer::removeServer(sockPath);

        m_ipcServer = new QLocalServer(this);
        connect(m_ipcServer, &QLocalServer::newConnection, this, [this]() {
            QLocalSocket *client = m_ipcServer->nextPendingConnection();
            if (!client) return;
            connect(client, &QLocalSocket::readyRead, this, [this, client]() {
                QString cmd = QString::fromUtf8(client->readAll()).trimmed();
                QStringList parts = cmd.split(" ", Qt::SkipEmptyParts);
                QString action = parts.value(0).toLower();
                QString arg = parts.value(1);

                if (action == "toggle") {
                    toggleInteractive(arg);
                    client->write("OK\n");
                } else if (action == "edit") {
                    client->write(toggleEditor(arg) ? "OK\n" : "ERROR: No active wallpaper on the requested monitor\n");
                } else if (action == "reload") {
                    reloadConfig();
                    client->write("OK\n");
                } else if (action == "status") {
                    client->write(getStatusJson().toUtf8() + "\n");
                } else {
                    client->write("ERROR: Unknown command\n");
                }
                client->flush();
                client->disconnectFromServer();
            });
        });

        if (m_ipcServer->listen(sockPath)) {
            qDebug() << "[omarchy-html-wallpaper] IPC listening on" << sockPath;
        } else {
            qWarning() << "[omarchy-html-wallpaper] Failed to start IPC server:" << m_ipcServer->errorString();
        }
    }

    QMap<QString, MonitorConfig> m_configs;
    QMap<QString, QQuickView*> m_views;
    // Screens being edited -> whether they were interactive before.
    QMap<QString, bool> m_fullInteraction;
    QMap<QString, QQuickWebEngineProfile*> m_sampleProfiles;
    QSet<QQuickView*> m_statsViews;
    QTimer m_statsTimer;
    SystemStats m_systemStats;
    QLocalServer *m_ipcServer = nullptr;
};

static int handleClientCommand(const QString &command, const QString &arg) {
    QLocalSocket socket;
    socket.connectToServer(getSocketPath());
    if (!socket.waitForConnected(1000)) {
        std::cerr << "Lỗi: Không kết nối được với tiến trình omarchy-html-wallpaper đang chạy." << std::endl;
        std::cerr << "(Dịch vụ có thể chưa khởi động: systemctl --user start omarchy-html-wallpaper)" << std::endl;
        return 1;
    }

    QString msg = command;
    if (!arg.isEmpty()) {
        msg += " " + arg;
    }
    socket.write(msg.toUtf8() + "\n");
    socket.flush();

    if (!socket.bytesAvailable() && !socket.waitForReadyRead(2000)) {
        std::cerr << "Lỗi: Không nhận được phản hồi từ dịch vụ.\n";
        return 1;
    }
    const QByteArray response = socket.readAll();
    socket.disconnectFromServer();
    if (response.startsWith("ERROR:")) {
        std::cerr << response.constData();
        return 1;
    }
    std::cout << response.constData();
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc >= 2) {
        QString firstArg = QString::fromLocal8Bit(argv[1]).trimmed();
        if (firstArg == "toggle" || firstArg == "--toggle") {
            QCoreApplication app(argc, argv);
            QString target = (argc >= 3) ? QString::fromLocal8Bit(argv[2]) : "";
            return handleClientCommand("toggle", target);
        }
        if (firstArg == "edit" || firstArg == "--edit") {
            QCoreApplication app(argc, argv);
            QString target = (argc >= 3) ? QString::fromLocal8Bit(argv[2]) : "";
            return handleClientCommand("edit", target);
        }
        if (firstArg == "reload" || firstArg == "--reload") {
            QCoreApplication app(argc, argv);
            return handleClientCommand("reload", "");
        }
        if (firstArg == "status" || firstArg == "--status") {
            QCoreApplication app(argc, argv);
            return handleClientCommand("status", "");
        }
        if (firstArg == "-h" || firstArg == "--help" || firstArg == "help") {
            std::cout << "Sử dụng: omarchy-html-wallpaper [lệnh]\n\n"
                      << "Lệnh điều khiển:\n"
                      << "  toggle [tên_màn_hình]   Bật / Tắt chế độ tương tác (Interactive Toggle)\n"
                      << "  edit [tên_màn_hình]     Mở / Đóng bảng Chỉnh sửa trên wallpaper\n"
                      << "  reload                  Tải lại cấu hình html-backgrounds.json\n"
                      << "  status                  Xem trạng thái các màn hình dạng JSON\n"
                      << "  (không có tham số)      Khởi chạy daemon dịch vụ hình nền\n";
            return 0;
        }
    }

    QtWebEngineQuick::initialize();

    QGuiApplication app(argc, argv);
    app.setApplicationName("omarchy-html-wallpaper");
    app.setOrganizationName("Omarchy");

    WallpaperManager manager;
    return app.exec();
}

#include "main.moc"
