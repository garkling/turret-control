import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TurretApp

// status while operating and the operator settings
Pane {
    id: panel

    required property TurretViewModel vm

    function ms(value) {
        return value < 0 ? "—" : value.toFixed(1) + " ms"
    }

    // actual -> target
    function angle(actual, target) {
        return actual.toFixed(1) + "° → " + target.toFixed(1) + "°"
    }

    function statusColor(status) {
        switch (status) {
        case "Ready": return "#6abf69"
        case "Fault": return "#e05a4f"
        default: return "#8a9097"
        }
    }

    function fireColor(state) {
        switch (state) {
        case "Armed": return "#e8c33b"
        case "Firing": return "#e05a4f"
        case "Cooldown": return "#e8743b"
        default: return "#8a9097"
        }
    }

    component InfoRow: RowLayout {
        property alias name: nameLabel.text
        property alias value: valueLabel.text
        property alias valueColor: valueLabel.color

        Layout.fillWidth: true
        Label { id: nameLabel; color: "#8a9097"; Layout.fillWidth: true }
        Label { id: valueLabel; font.family: "Consolas"; color: "#c8ccd0" }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        GroupBox {
            title: qsTr("Link")
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                InfoRow { name: panel.vm.linkName; value: panel.vm.status; valueColor: panel.statusColor(panel.vm.status) }
                Label {
                    visible: panel.vm.fault.length > 0
                    text: panel.vm.fault
                    color: "#e05a4f"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
                InfoRow { name: qsTr("Input latency"); value: panel.ms(panel.vm.inputLatencyMs) }
                InfoRow { name: qsTr("Link latency"); value: panel.ms(panel.vm.linkLatencyMs) }
            }
        }

        GroupBox {
            title: qsTr("Aim")
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                InfoRow { name: qsTr("Yaw"); value: panel.angle(panel.vm.yaw, panel.vm.targetYaw) }
                InfoRow { name: qsTr("Pitch"); value: panel.angle(panel.vm.pitch, panel.vm.targetPitch) }
            }
        }

        GroupBox {
            title: qsTr("Fire")
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                InfoRow { name: qsTr("State"); value: panel.vm.fireState; valueColor: panel.fireColor(panel.vm.fireState) }
                InfoRow { name: qsTr("Burst"); value: panel.vm.burst }
                InfoRow { name: qsTr("Shots"); value: panel.vm.shots }
            }
        }

        GroupBox {
            title: qsTr("Mouse")
            Layout.fillWidth: true

            GridLayout {
                anchors.fill: parent
                columns: 2

                Label { text: qsTr("cm per 360°"); color: "#8a9097"; Layout.fillWidth: true }
                SpinBox {
                    // tenths of a cm
                    from: 10
                    to: 2000
                    stepSize: 5
                    editable: true
                    value: Math.round(panel.vm.cmPer360 * 10)
                    textFromValue: (value, locale) => (value / 10).toFixed(1)
                    valueFromText: (text, locale) => Math.round(parseFloat(text) * 10)
                    onValueModified: panel.vm.cmPer360 = value / 10
                }

                Label { text: qsTr("DPI"); color: "#8a9097"; Layout.fillWidth: true }
                SpinBox {
                    from: 100
                    to: 32000
                    stepSize: 100
                    editable: true
                    value: panel.vm.dpi
                    onValueModified: panel.vm.dpi = value
                }

                Label { text: qsTr("Invert pitch"); color: "#8a9097"; Layout.fillWidth: true }
                Switch {
                    checked: panel.vm.invertPitch
                    onToggled: panel.vm.invertPitch = checked
                }
            }
        }

        Item { Layout.fillHeight: true }

        Label {
            text: qsTr("Right button arms, left fires, wheel sets the burst")
            color: "#6a7077"
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
    }
}
