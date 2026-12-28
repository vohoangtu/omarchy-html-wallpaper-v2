import QtQuick
import QtWebEngine

Item {
    id: root
    focus: true

    function publishSystemStats(snapshot) {
        if (webview.loading || webview.url.toString() !== wallpaperUrl.toString())
            return

        webview.runJavaScript("window.dispatchEvent(new CustomEvent('omarchy-system-stats', { detail: "
                              + snapshot + " }));")
    }

    function toggleEditor(screenName) {
        // Pages without an editor just become interactive.
        webview.runJavaScript("typeof window.toggleEditor === 'function' ? window.toggleEditor() : true",
                              editing => wallpaperManager.setEditing(screenName, editing !== false))
    }

    WebEngineView {
        id: webview
        anchors.fill: parent
        profile: wallpaperProfile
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
