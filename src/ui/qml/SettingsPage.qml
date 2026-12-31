import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Flickable {
    id: page
    contentHeight: content.implicitHeight + 32
    clip: true

    component Caption: Text {
        Layout.fillWidth: true
        Layout.topMargin: 12
        color: Theme.text
        font.pixelSize: 16
        font.weight: Font.DemiBold
        wrapMode: Text.Wrap
    }

    component Choices: Flow {
        id: choices
        property var options: []
        property string value
        signal picked(string key)
        Layout.fillWidth: true
        spacing: 8
        Repeater {
            model: choices.options
            AppButton {
                required property var modelData
                text: modelData.label
                primary: choices.value === modelData.key
                onClicked: choices.picked(modelData.key)
            }
        }
    }

    ColumnLayout {
        id: content
        width: Math.min(page.width - 32, 640)
        x: (page.width - width) / 2
        y: 8
        spacing: 8

        Caption { text: qsTr("Theme") }
        Choices {
            value: App.theme
            options: [{key: "system", label: qsTr("System")},
                      {key: "light", label: qsTr("Light")},
                      {key: "dark", label: qsTr("Dark")}]
            onPicked: key => App.theme = key
        }

        Caption { text: qsTr("Language") }
        Choices {
            value: App.language
            options: [{key: "system", label: qsTr("Auto")},
                      {key: "en", label: "English"},
                      {key: "ru", label: "Русский"},
                      {key: "uk", label: "Українська"}]
            onPicked: key => App.language = key
        }

        Caption { text: qsTr("YouTube Data API key") }
        AppField {
            id: keyField
            Layout.fillWidth: true
            text: App.apiKey
            echoMode: TextInput.Password
            inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
            placeholderText: App.hasBuiltInKey ? qsTr("Built-in key is used") : qsTr("Paste your key")
        }
        AppButton {
            primary: true
            text: qsTr("Save key")
            onClicked: {
                Qt.inputMethod.commit()
                App.apiKey = keyField.text
                keyField.focus = false
                saved.visible = true
            }
        }
        Text {
            id: saved
            visible: false
            text: qsTr("Saved")
            color: Theme.muted
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("Create a key in Google Cloud Console with YouTube Data API v3 enabled. It is stored only on this device.")
            color: Theme.muted
            font.pixelSize: 13
            wrapMode: Text.Wrap
        }
        Text {
            Layout.topMargin: 24
            text: "Draiver " + App.version
            color: Theme.muted
        }
    }
}
