import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TurretApp

ApplicationWindow {
    id: root

    required property TurretViewModel vm

    width: 1100
    height: 700
    visible: true
    title: qsTr("Turret Control")
    color: "#1e2226"

    palette {
        window: "#262b30"
        windowText: "#c8ccd0"
        base: "#1e2226"
        alternateBase: "#2a2f34"
        text: "#c8ccd0"
        button: "#323940"
        buttonText: "#c8ccd0"
        highlight: "#e8743b"
        highlightedText: "#1e2226"
        light: "#4a5057"
        midlight: "#3a4148"
        mid: "#30363c"
        dark: "#1a1e22"
        shadow: "#101315"
        placeholderText: "#6a7077"
    }

    Shortcut {
        sequence: "Esc"
        onActivated: root.vm.deactivate()
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Item {
            id: viewport

            Layout.fillWidth: true
            Layout.fillHeight: true

            Scene {
                id: scene

                anchors.fill: parent
                vm: root.vm
            }

            // while control is off: drag orbits the camera, the wheel zooms, a click takes control
            MouseArea {
                property point last
                property bool dragged: false

                anchors.fill: parent
                enabled: !root.vm.active

                onPressed: mouse => {
                    last = Qt.point(mouse.x, mouse.y)
                    dragged = false
                }
                onPositionChanged: mouse => {
                    if (!dragged && Math.hypot(mouse.x - last.x, mouse.y - last.y) < 5)
                        return
                    dragged = true
                    scene.orbit(mouse.x - last.x, mouse.y - last.y)
                    last = Qt.point(mouse.x, mouse.y)
                }
                // on release, so the press that activates never fires
                onReleased: {
                    if (!dragged)
                        root.vm.activate(viewport.mapToItem(null, viewport.width / 2, viewport.height / 2))
                }
                onWheel: wheel => scene.zoom(wheel.angleDelta.y / 120)
            }

            Row {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.margins: 12
                spacing: 6

                Repeater {
                    model: [
                        { mode: "overview", label: qsTr("Overview") },
                        { mode: "behind", label: qsTr("Behind") },
                        { mode: "top", label: qsTr("Top") }
                    ]

                    delegate: Button {
                        required property var modelData

                        text: modelData.label
                        checkable: true
                        checked: scene.cameraMode === modelData.mode
                        highlighted: checked
                        focusPolicy: Qt.NoFocus
                        onClicked: scene.preset(modelData.mode)
                    }
                }
            }

            BarrelView {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 12
                width: Math.min(parent.width * 0.35, 360)
                height: width * 0.6
                source: scene
            }

            Label {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.margins: 16
                text: root.vm.active ? qsTr("Control active, Esc to leave") : qsTr("Click to take control, drag to orbit, wheel to zoom")
                font.pixelSize: 18
                color: root.vm.active ? "#e8743b" : "#c8ccd0"
            }
        }

        SidePanel {
            vm: root.vm
            Layout.preferredWidth: 300
            Layout.fillHeight: true
        }
    }
}
