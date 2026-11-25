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

            MouseArea {
                anchors.fill: parent
                enabled: !root.vm.active
                // on release, so the press that activates never fires
                onClicked: root.vm.activate(viewport.mapToItem(null, viewport.width / 2, viewport.height / 2))
            }

            RowLayout {
                anchors.fill: parent
                anchors.margins: 24
                anchors.bottomMargin: 64

                // seen from above: 0° ahead, yaw+ to the right
                Dial {
                    label: qsTr("Yaw")
                    minimum: root.vm.yawMin
                    maximum: root.vm.yawMax
                    value: root.vm.yaw
                    target: root.vm.targetYaw
                    zeroAngle: -90
                    direction: 1
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }

                // seen from the left side: 0° level, pitch+ up
                Dial {
                    label: qsTr("Pitch")
                    minimum: root.vm.pitchMin
                    maximum: root.vm.pitchMax
                    value: root.vm.pitch
                    target: root.vm.targetPitch
                    zeroAngle: 0
                    direction: -1
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }

            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 20
                text: root.vm.active ? qsTr("Control active, Esc to leave") : qsTr("Click to take control")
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
