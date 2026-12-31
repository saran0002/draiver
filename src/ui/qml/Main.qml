import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// ApplicationWindow keeps header, content and footer inside the safe area
// (notches, home indicator, Android edge-to-edge).
ApplicationWindow {
    id: window
    width: 390
    height: 780
    visible: true
    title: "Draiver"
    color: Theme.background
    flags: Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint

    palette.window: Theme.surface
    palette.windowText: Theme.text
    palette.base: Theme.surface
    palette.text: Theme.text
    palette.button: Theme.surface
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent

    property int tab: 0
    readonly property var tabNames: [qsTr("Search"), qsTr("History"), qsTr("Favorites"), qsTr("Settings")]

    function goBack() {
        if (stack.depth > 1)
            stack.pop()
        else if (tab !== 0)
            tab = 0
        else
            return false
        return true
    }

    function openVideo(videoId) {
        App.select(videoId)
        stack.push(detailsComponent)
    }

    // Android back button and gesture.
    onClosing: close => {
        if (Qt.platform.os === "android" && goBack())
            close.accepted = false
    }
    Shortcut {
        sequence: "Escape" // not StandardKey: Android Back is handled in onClosing
        onActivated: window.goBack()
    }
    // Players may have been installed while the app was in the background.
    Connections {
        target: Application
        function onStateChanged() {
            if (Application.state === Qt.ApplicationActive)
                App.refreshPlayers()
        }
    }

    header: Item {
        implicitHeight: 52 + window.SafeArea.margins.top
        RowLayout {
            anchors.fill: parent
            anchors.topMargin: window.SafeArea.margins.top
            anchors.leftMargin: 8 + window.SafeArea.margins.left
            anchors.rightMargin: 8 + window.SafeArea.margins.right
            AppButton {
                visible: stack.depth > 1
                text: "←"
                Accessible.name: qsTr("Back")
                onClicked: stack.pop()
            }
            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 6
                text: stack.depth > 1 ? "Draiver" : window.tabNames[window.tab]
                color: Theme.text
                font.pixelSize: 22
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: StackLayout {
            currentIndex: window.tab
            SearchPage {
                onOpened: videoId => window.openVideo(videoId)
                onOpenSettings: window.tab = 3
            }
            LibraryPage {
                videos: App.history
                clearable: true
                emptyText: qsTr("Videos you watch will appear here.")
                onOpened: videoId => window.openVideo(videoId)
            }
            LibraryPage {
                videos: App.favorites
                emptyText: qsTr("Favorite videos will appear here.")
                onOpened: videoId => window.openVideo(videoId)
            }
            SettingsPage {}
        }
    }

    Component {
        id: detailsComponent
        DetailsPage {
            onWatch: stack.push("EmbeddedPlayer.qml", {html: App.watchEmbedded()})
        }
    }

    footer: Rectangle {
        implicitHeight: 58 + window.SafeArea.margins.bottom
        visible: stack.depth === 1
        color: Theme.surface
        RowLayout {
            anchors.fill: parent
            anchors.bottomMargin: window.SafeArea.margins.bottom
            spacing: 0
            Repeater {
                model: window.tabNames
                AbstractButton {
                    id: tabButton
                    required property int index
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 1
                    Accessible.name: modelData
                    onClicked: window.tab = index
                    contentItem: Text {
                        text: tabButton.modelData
                        color: window.tab === tabButton.index ? Theme.accent : Theme.muted
                        font.pixelSize: 13
                        font.weight: window.tab === tabButton.index ? Font.Bold : Font.Normal
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    Popup {
        id: toast
        property string message
        parent: Overlay.overlay
        x: (parent.width - width) / 2
        y: parent.height - height - 90
        width: Math.min(parent.width - 32, 400)
        padding: 14
        closePolicy: Popup.CloseOnPressOutside
        background: Rectangle { radius: 12; color: "#323440" }
        contentItem: Text {
            text: toast.message
            color: "white"
            wrapMode: Text.Wrap
        }
        Timer {
            id: toastTimer
            interval: 3500
            onTriggered: toast.close()
        }
    }
    Connections {
        target: App
        function onNotify(message) {
            toast.message = message
            toast.open()
            toastTimer.restart()
        }
    }
}
