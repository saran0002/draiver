import QtQuick
import QtQuick.Controls.Basic

// Responsive grid: one column on phones, more on tablets and in landscape.
GridView {
    id: grid
    signal opened(string videoId)
    readonly property int columns: Math.max(1, Math.floor(width / 340))
    clip: true
    cellWidth: width / columns
    cellHeight: (cellWidth - 24) * 9 / 16 + 112
    ScrollBar.vertical: ScrollBar {}

    delegate: Item {
        id: card
        required property string videoId
        required property string title
        required property string channel
        required property string duration
        required property string details
        required property string thumbnail
        required property bool live
        width: grid.cellWidth
        height: grid.cellHeight

        Rectangle {
            anchors.fill: parent
            anchors.margins: 6
            radius: 14
            color: Theme.surface
            border.color: Theme.outline
            opacity: tap.pressed ? 0.75 : 1

            Rectangle {
                id: preview
                x: 6
                y: 6
                width: parent.width - 12
                height: width * 9 / 16
                color: "#000000"
                clip: true
                Image {
                    anchors.fill: parent
                    source: card.thumbnail
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    sourceSize.width: 640
                }
                Rectangle {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 6
                    width: badge.implicitWidth + 10
                    height: badge.implicitHeight + 4
                    radius: 5
                    color: card.live ? Theme.accent : "#cc000000"
                    Text {
                        id: badge
                        anchors.centerIn: parent
                        text: card.live ? qsTr("LIVE") : card.duration
                        color: "white"
                        font.pixelSize: 12
                    }
                }
            }
            Column {
                anchors.top: preview.bottom
                anchors.left: preview.left
                anchors.right: preview.right
                anchors.topMargin: 8
                spacing: 3
                Text {
                    width: parent.width
                    text: card.title
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: card.channel
                    textFormat: Text.PlainText
                    color: Theme.muted
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: card.details
                    color: Theme.muted
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }
        }
        TapHandler {
            id: tap
            onTapped: grid.opened(card.videoId)
        }
    }
}
