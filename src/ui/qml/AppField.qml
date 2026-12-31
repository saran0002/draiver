import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: field
    implicitHeight: 46
    leftPadding: 14
    rightPadding: 14
    font.pixelSize: 16
    color: Theme.text
    placeholderTextColor: Theme.muted
    background: Rectangle {
        radius: 12
        color: Theme.surface
        border.color: field.activeFocus ? Theme.accent : Theme.outline
    }
}
