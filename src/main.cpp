#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <QScreen>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QtWebEngineQuick>
#include <LayerShellQt/window.h>
#include <QMap>

struct MonitorConfig {
    QString url;
};

class WallpaperManager : public QObject {
    Q_OBJECT
public:
    explicit WallpaperManager(QObject *parent = nullptr) : QObject(parent) {
        loadConfig();
        connect(qApp, &QGuiApplication::screenAdded, this, &WallpaperManager::onScreenAdded);
        connect(qApp, &QGuiApplication::screenRemoved, this, &WallpaperManager::onScreenRemoved);
        setupScreens();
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
                QString url = it.value().toObject().value("url").toString();
                if (!url.isEmpty()) {
                    m_configs[screenName] = { url };
                }
            }
        }

        // Fallback default specifically for HDMI-A-1 if not explicitly overridden:
        if (!m_configs.contains("HDMI-A-1")) {
            m_configs["HDMI-A-1"] = { "file://" + QDir::homePath() + "/.config/omarchy/wallpapers/hdmi.html" };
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

        QString url = m_configs[name].url;
        qDebug() << "[omarchy-html-wallpaper] Initializing wallpaper for screen:" << name << "URL:" << url;

        QQuickView *view = new QQuickView();
        view->setScreen(screen);
        view->rootContext()->setContextProperty("wallpaperUrl", url);
        view->setSource(QUrl("qrc:/wallpaper.qml"));
        view->setColor(QColor(Qt::transparent));

        // Configure Wayland Layer Shell
        LayerShellQt::Window *lsw = LayerShellQt::Window::get(view);
        if (lsw) {
            // LayerBottom: Sits strictly above the desktop wallpaper layer (LayerBackground),
            // but stays beneath all normal and tiled application windows.
            lsw->setLayer(LayerShellQt::Window::LayerBottom);
            lsw->setAnchors(LayerShellQt::Window::Anchors(
                LayerShellQt::Window::AnchorTop |
                LayerShellQt::Window::AnchorBottom |
                LayerShellQt::Window::AnchorLeft |
                LayerShellQt::Window::AnchorRight
            ));
            lsw->setExclusiveZone(-1);
            lsw->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            lsw->setScope("html-wallpaper-" + name);
            lsw->setScreen(screen);
        }

        // Set empty input mask so all mouse clicks/drags pass through cleanly to the desktop
        view->setMask(QRegion());
        view->show();
        view->setMask(QRegion());

        m_views[name] = view;
    }

    void onScreenAdded(QScreen *screen) {
        qDebug() << "[omarchy-html-wallpaper] Screen connected:" << (screen ? screen->name() : "unknown");
        setupScreen(screen);
    }

    void onScreenRemoved(QScreen *screen) {
        for (auto it = m_views.begin(); it != m_views.end(); ) {
            if (it.value()->screen() == screen) {
                qDebug() << "[omarchy-html-wallpaper] Screen removed, releasing view for:" << it.key();
                it.value()->deleteLater();
                it = m_views.erase(it);
            } else {
                ++it;
            }
        }
    }

private:
    QMap<QString, MonitorConfig> m_configs;
    QMap<QString, QQuickView*> m_views;
};

int main(int argc, char *argv[]) {
    // Chromium base::CommandLine requires valid argc/argv from main()
    QtWebEngineQuick::initialize();
    
    QGuiApplication app(argc, argv);
    app.setApplicationName("omarchy-html-wallpaper");
    app.setOrganizationName("Omarchy");

    WallpaperManager manager;
    return app.exec();
}

#include "main.moc"
