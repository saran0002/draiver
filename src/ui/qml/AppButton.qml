import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control
    property bool primary: false
    implicitHeight: 46
    leftPadding: 16
    rightPadding: 16
    font.pixelSize: 15
    opacity: enabled ? 1 : 0.45
    contentItem: Text {
        text: control.text
        font: control.font
        color: control.primary ? "white" : Theme.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    background: Rectangle {
        radius: 12
        color: control.primary ? Theme.accent : Theme.surface
        border.color: control.primary ? Theme.accent : Theme.outline
        opacity: control.down ? 0.7 : 1
    }
}
