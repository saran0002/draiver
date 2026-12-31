import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: page
    signal opened(string videoId)
    property var videos
    property string emptyText
    property bool clearable: false

    AppButton {
        Layout.alignment: Qt.AlignRight
        Layout.margins: 8
        visible: page.clearable && page.videos.count > 0
        text: qsTr("Clear history")
        onClicked: confirm.open()
    }
    Text {
        Layout.fillWidth: true
        Layout.margins: 24
        visible: page.videos.count === 0
        text: page.emptyText
        color: Theme.muted
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter
    }
    VideoGrid {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.margins: 8
        model: page.videos
        onOpened: videoId => page.opened(videoId)
    }

    Dialog {
        id: confirm
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("Clear watch history?")
        standardButtons: Dialog.Yes | Dialog.No
        onAccepted: App.clearHistory()
    }
}
