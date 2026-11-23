import QtQuick
import QtWebEngine

Item {
    id: root
    anchors.fill: parent

    WebEngineView {
        id: webview
        anchors.fill: parent
        url: wallpaperUrl
        backgroundColor: "transparent"

        settings.showScrollBars: false
        settings.localContentCanAccessRemoteUrls: true
        settings.localContentCanAccessFileUrls: true
        settings.autoLoadImages: true
        settings.javascriptEnabled: true
    }
}
