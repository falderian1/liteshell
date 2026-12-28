import QtQuick

Rectangle {
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#14202e" }
        GradientStop { position: 1.0; color: "#05070a" }
    }

    Image {
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        visible: wallpaperPath.length > 0
        source: visible ? "file://" + wallpaperPath : ""
    }
}
