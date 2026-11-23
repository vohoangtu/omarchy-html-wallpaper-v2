import QtQuick
import QtWebEngine

Item {
    id: root
    focus: true

    WebEngineView {
        id: webview
        anchors.fill: parent
        url: wallpaperUrl
        backgroundColor: "transparent"
        focus: true

        settings.showScrollBars: false
        settings.localContentCanAccessRemoteUrls: true
        settings.localContentCanAccessFileUrls: true
        settings.autoLoadImages: true
        settings.javascriptEnabled: true

        onJavaScriptConsoleMessage: function(level, message, lineNumber, sourceID) {
            console.log("[WebEngine JS]", message);
        }
    }
}
