import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: page
    signal opened(string videoId)
    signal openSettings()
    property bool byChannel: false
    readonly property var orders: ["relevance", "date", "viewCount"]

    function submit(text) {
        field.text = text
        field.focus = false
        Qt.inputMethod.hide()
        App.search(text, byChannel, orders[orderBox.currentIndex])
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            AppField {
                id: field
                Layout.fillWidth: true
                placeholderText: page.byChannel ? qsTr("Channel name") : qsTr("Title, author or keywords")
                inputMethodHints: Qt.ImhNoPredictiveText
                EnterKey.type: Qt.EnterKeySearch
                onAccepted: page.submit(text)
            }
            AppButton {
                primary: true
                text: qsTr("Search")
                enabled: field.text.trim().length > 0 || field.preeditText.length > 0
                onClicked: {
                    Qt.inputMethod.commit()
                    page.submit(field.text)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            AppButton {
                text: qsTr("Videos")
                primary: !page.byChannel
                onClicked: page.byChannel = false
            }
            AppButton {
                text: qsTr("Channel")
                primary: page.byChannel
                onClicked: page.byChannel = true
            }
            Item { Layout.fillWidth: true }
            ComboBox {
                id: orderBox
                Layout.preferredWidth: 184
                model: [qsTr("Relevance"), qsTr("Newest"), qsTr("Most viewed")]
            }
        }

        // Missing key or request failure, with the matching action.
        Rectangle {
            Layout.fillWidth: true
            visible: App.error.length > 0 || App.needsApiKey
            implicitHeight: banner.implicitHeight + 24
            radius: 12
            color: Theme.surface
            border.color: Theme.accent
            ColumnLayout {
                id: banner
                anchors.fill: parent
                anchors.margins: 12
                Text {
                    Layout.fillWidth: true
                    text: App.error.length > 0 ? App.error : qsTr("Add a YouTube Data API key in Settings to search.")
                    color: Theme.text
                    wrapMode: Text.Wrap
                    font.pixelSize: 14
                }
                AppButton {
                    text: App.needsApiKey ? qsTr("Open Settings") : qsTr("Try again")
                    onClicked: App.needsApiKey ? page.openSettings() : App.retry()
                }
            }
        }

        // Recent queries, shown until the first results arrive.
        ListView {
            id: recent
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: App.results.count === 0 && !App.busy && !App.searched
            clip: true
            model: App.recentSearches
            header: RowLayout {
                width: recent.width
                visible: recent.count > 0
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Recent searches")
                    color: Theme.muted
                    font.pixelSize: 14
                }
                AppButton {
                    text: qsTr("Clear")
                    onClicked: App.clearSearches()
                }
            }
            delegate: ItemDelegate {
                required property string modelData
                width: recent.width
                height: 48
                contentItem: Text {
                    text: parent.modelData
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 16
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                onClicked: page.submit(modelData)
            }
        }

        Text {
            Layout.fillWidth: true
            visible: App.searched && App.results.count === 0 && !App.busy && App.error.length === 0
            text: qsTr("Nothing found")
            color: Theme.muted
            horizontalAlignment: Text.AlignHCenter
        }

        VideoGrid {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !recent.visible
            model: App.results
            onOpened: videoId => page.opened(videoId)
            footer: Item {
                width: grid.width
                height: more.visible ? 66 : 0
                AppButton {
                    id: more
                    anchors.centerIn: parent
                    visible: App.hasMore && !App.busy && App.results.count > 0 && App.error.length === 0
                    text: qsTr("Load more")
                    onClicked: App.loadMore()
                }
            }
        }

        BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: App.busy
            visible: running
        }
    }
}
