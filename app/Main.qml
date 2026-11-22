import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick3D

ApplicationWindow {
    width: 1100
    height: 700
    visible: true
    title: qsTr("Turret Control")

    View3D {
        anchors.fill: parent

        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Color
            clearColor: "#1e2226"
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.High
        }

        PerspectiveCamera {
            position: Qt.vector3d(260, 220, 420)
            eulerRotation: Qt.vector3d(-18, 32, 0)
        }

        DirectionalLight {
            eulerRotation: Qt.vector3d(-50, 30, 0)
            brightness: 1.2
        }

        Model {
            source: "#Rectangle"
            eulerRotation.x: -90
            scale: Qt.vector3d(8, 8, 1)
            materials: PrincipledMaterial { baseColor: "#2a2f34"; roughness: 0.9 }
        }

        Node {
            Model {
                source: "#Cylinder"
                y: 15
                scale: Qt.vector3d(1.4, 0.3, 1.4)
                materials: PrincipledMaterial { baseColor: "#4a5057"; roughness: 0.6 }
            }

            // yaw+ turns right when seen from above
            Node {
                y: 30
                eulerRotation.y: -yawSlider.value

                Model {
                    source: "#Cube"
                    y: 35
                    scale: Qt.vector3d(1.0, 0.7, 1.0)
                    materials: PrincipledMaterial { baseColor: "#5d646c"; roughness: 0.5 }
                }

                Node {
                    y: 50
                    eulerRotation.x: pitchSlider.value

                    Model {
                        source: "#Cylinder"
                        z: -80
                        eulerRotation.x: 90
                        scale: Qt.vector3d(0.18, 1.6, 0.18)
                        materials: PrincipledMaterial { baseColor: "#e8743b"; roughness: 0.4 }
                    }
                }
            }
        }
    }

    Pane {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        GridLayout {
            width: parent.width
            columns: 3

            Label { text: qsTr("Yaw") }
            Slider { id: yawSlider; from: -250; to: 250; value: 0; Layout.fillWidth: true }
            Label { text: yawSlider.value.toFixed(1) + "°"; Layout.preferredWidth: 64 }

            Label { text: qsTr("Pitch") }
            Slider { id: pitchSlider; from: -25; to: 30; value: 0; Layout.fillWidth: true }
            Label { text: pitchSlider.value.toFixed(1) + "°"; Layout.preferredWidth: 64 }
        }
    }
}
