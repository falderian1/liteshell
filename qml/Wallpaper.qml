import QtQuick

Rectangle {
    id: root

    color: "#1b1e23"

    gradient: Gradient {
        GradientStop { position: 0.0; color: Qt.lighter(theme.window, 1.35) }
        GradientStop { position: 1.0; color: Qt.darker(theme.window, 2.0) }
    }

    Component.onCompleted: console.log("[wallpaper] qml loaded", width, height,
                                       "screen:", Screen.width, Screen.height,
                                       "url:", appConfig.wallpaperUrl)

    Image {
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        sourceSize.width: width
        sourceSize.height: height
        source: appConfig.wallpaperUrl
        onStatusChanged: console.log("[wallpaper] image status", status,
                                     "size:", width, height, "implicit:", implicitWidth,
                                     implicitHeight, "painted:", paintedWidth, paintedHeight,
                                     "source:", source)
    }
}
