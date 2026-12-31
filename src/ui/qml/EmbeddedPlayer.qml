import QtQuick
import QtWebView

// Official YouTube IFrame player inside the system web view.
Item {
    id: page
    required property string html

    Rectangle { anchors.fill: parent; color: "black" }
    WebView {
        id: web
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height * 16 / 9)
        height: width * 9 / 16
        Component.onCompleted: loadHtml(page.html, App.embedBaseUrl())
    }
}
