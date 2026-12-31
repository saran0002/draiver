pragma Singleton
import QtQuick

QtObject {
    readonly property bool dark: App.theme === "dark"
        || (App.theme === "system" && Application.styleHints.colorScheme === Qt.Dark)
    readonly property color background: dark ? "#0f1014" : "#f5f5f7"
    readonly property color surface: dark ? "#1b1d24" : "#ffffff"
    readonly property color text: dark ? "#f2f2f5" : "#15161a"
    readonly property color muted: dark ? "#9a9ca8" : "#60636e"
    readonly property color accent: "#e5383b"
    readonly property color outline: dark ? "#2c2f39" : "#dfe0e5"
}
