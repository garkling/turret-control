import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TurretApp

ApplicationWindow {
    id: root

    required property TurretViewModel vm

    function ms(value) {
        return value < 0 ? "—" : value.toFixed(1) + " ms"
    }

    width: 1100
    height: 700
    visible: true
    title: qsTr("Turret Control")
    color: "#1e2226"

    Shortcut {
        sequence: "Esc"
        onActivated: root.vm.deactivate()
    }

    MouseArea {
        id: viewport

        anchors.fill: parent
        enabled: !root.vm.active
        // on release, so the press that activates never fires
        onClicked: root.vm.activate(viewport.mapToItem(null, viewport.width / 2, viewport.height / 2))
    }

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 6

        Label {
            text: root.vm.active ? qsTr("Control active, Esc to leave") : qsTr("Click to take control")
            font.pixelSize: 20
            color: root.vm.active ? "#e8743b" : "#c8ccd0"
        }
        Label { text: qsTr("Link: %1, %2").arg(root.vm.linkName).arg(root.vm.status) + (root.vm.fault ? " (" + root.vm.fault + ")" : "") }
        Label { text: qsTr("Yaw: %1° (target %2°)").arg(root.vm.yaw.toFixed(1)).arg(root.vm.targetYaw.toFixed(1)) }
        Label { text: qsTr("Pitch: %1° (target %2°)").arg(root.vm.pitch.toFixed(1)).arg(root.vm.targetPitch.toFixed(1)) }
        Label { text: qsTr("Fire: %1, burst %2, shots %3").arg(root.vm.fireState).arg(root.vm.burst).arg(root.vm.shots) }
        Label { text: qsTr("Latency: input %1, link %2").arg(root.ms(root.vm.inputLatencyMs)).arg(root.ms(root.vm.linkLatencyMs)) }
    }
}
