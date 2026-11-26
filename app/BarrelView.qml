import QtQuick
import QtQuick.Controls
import QtQuick3D

// what the barrel looks at: the main scene through the camera at the muzzle, with a crosshair
Rectangle {
    id: inset

    required property View3D source

    color: "#1e2226"
    border.color: "#4a5057"
    border.width: 1

    View3D {
        anchors.fill: parent
        anchors.margins: 1
        importScene: inset.source.scene
        camera: inset.source.barrelCamera
        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Color
            clearColor: "#1e2226"
            antialiasingMode: SceneEnvironment.MSAA
        }
    }

    Item {
        anchors.centerIn: parent
        width: 40
        height: 40

        Rectangle { anchors.centerIn: parent; width: 40; height: 1; color: "#e8743b" }
        Rectangle { anchors.centerIn: parent; width: 1; height: 40; color: "#e8743b" }
        Rectangle {
            anchors.centerIn: parent
            width: 14
            height: 14
            radius: 7
            color: "transparent"
            border.color: "#e8743b"
        }
    }

    Label {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 6
        text: qsTr("Barrel")
        color: "#8a9097"
    }
}
