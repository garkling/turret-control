import QtQuick
import QtQuick.Controls
import QtQuick3D

// what the barrel looks at: the main scene through the camera at the muzzle, with a crosshair.
// Clicking it asks for the full first-person view
Rectangle {
    id: inset

    required property View3D source

    signal clicked()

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

    Crosshair {
        anchors.centerIn: parent
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: inset.clicked()
    }

    Label {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 6
        text: qsTr("Barrel")
        color: "#8a9097"
    }
}
