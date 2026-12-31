import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Flickable {
    id: page
    signal watch()
    readonly property var video: App.current
    contentHeight: content.implicitHeight + 24
    clip: true
    ScrollBar.vertical: ScrollBar {}

    ColumnLayout {
        id: content
        width: Math.min(page.width - 24, 720)
        x: (page.width - width) / 2
        y: 12
        spacing: 10

        Image {
            Layout.fillWidth: true
            Layout.preferredHeight: width * 9 / 16
            source: page.video.thumbnail
            fillMode: Image.PreserveAspectCrop
            clip: true
        }
        Text {
            Layout.fillWidth: true
            text: page.video.title
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 20
            font.weight: Font.Bold
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            text: page.video.channel
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 15
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            text: page.video.duration + " · " + page.video.details
            color: Theme.muted
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }
        AppButton {
            Layout.fillWidth: true
            primary: true
            visible: App.hasEmbeddedPlayer
            text: qsTr("Watch here")
            onClicked: page.watch()
        }
        AppButton {
            Layout.fillWidth: true
            text: page.video.favorite ? qsTr("Remove from favorites") : qsTr("Add to favorites")
            onClicked: App.toggleFavorite()
        }
        Text {
            text: qsTr("Open in external player")
            color: Theme.muted
            font.pixelSize: 14
        }
        Repeater {
            model: App.players
            AppButton {
                required property var modelData
                Layout.fillWidth: true
                text: modelData.installed ? modelData.label
                                          : qsTr("%1 (not installed)").arg(modelData.label)
                // Stays tappable so the user gets an explanation.
                opacity: modelData.installed ? 1 : 0.5
                onClicked: App.openIn(modelData.key)
            }
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Third-party players receive the normal YouTube link. Whether they can play it depends on the player.")
            color: Theme.muted
            font.pixelSize: 12
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            text: page.video.description
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 14
            wrapMode: Text.Wrap
        }
    }
}
