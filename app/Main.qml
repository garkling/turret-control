import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import TurretApp

ApplicationWindow {
    id: root

    required property TurretViewModel vm
    required property ArenaModel arena
    readonly property bool controlling: vm.active && !vm.replay

    function clock(seconds) {
        const s = Math.floor(seconds)
        return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0")
    }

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
                arena: root.arena
            }

            // while control is off: drag a target to move it, drag elsewhere to orbit the camera,
            // the wheel zooms, a click away from the targets takes control
            MouseArea {
                property point last
                property bool dragged: false
                property int dragTarget: -1

                anchors.fill: parent
                enabled: !root.controlling

                onPressed: mouse => {
                    last = Qt.point(mouse.x, mouse.y)
                    dragged = false
                    dragTarget = scene.targetAt(mouse.x, mouse.y)
                }
                onPositionChanged: mouse => {
                    if (!dragged && Math.hypot(mouse.x - last.x, mouse.y - last.y) < 5)
                        return
                    if (dragTarget >= 0) {
                        dragged = true
                        // a lifted target slides in the plane of its centre, so it stays under the cursor
                        const p = scene.planePoint(mouse.x, mouse.y, root.arena.targets[dragTarget].y)
                        if (p)
                            root.arena.moveTarget(dragTarget, p.x, p.z)
                        return
                    }
                    dragged = true
                    scene.orbit(mouse.x - last.x, mouse.y - last.y)
                    last = Qt.point(mouse.x, mouse.y)
                }
                // on release, so the press that activates never fires
                onReleased: {
                    if (!dragged && dragTarget < 0 && !root.vm.replay)
                        root.vm.activate(viewport.mapToItem(null, viewport.width / 2, viewport.height / 2))
                    dragTarget = -1
                }
                onWheel: wheel => scene.zoom(wheel.angleDelta.y / 120)
            }

            Row {
                id: cameras

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.margins: 12
                spacing: 6

                Repeater {
                    model: [
                        { mode: "overview", label: qsTr("Overview") },
                        { mode: "behind", label: qsTr("Behind") },
                        { mode: "top", label: qsTr("Top") },
                        { mode: "barrel", label: qsTr("Barrel") }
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

            // Qt draws only on change, so a still scene reads 1-2 fps
            Label {
                id: fps

                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 12
                text: Math.round(scene.renderStats.fps) + " fps"
                font.family: "Consolas"
                font.pixelSize: 14
                color: "white"
            }

            // first person: the scene itself is the barrel view, so the inset goes away
            Crosshair {
                anchors.centerIn: parent
                visible: scene.cameraMode === "barrel"
                size: 64
            }

            BarrelView {
                visible: scene.cameraMode !== "barrel"
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 12
                width: Math.min(parent.width * 0.35, 360)
                height: width * 0.6
                source: scene
                onClicked: {
                    if (!root.controlling)
                        scene.preset("barrel")
                }
            }

            // recording or replay, one place and one look; the dot blinks in steps, so a still
            // scene is redrawn twice a second rather than on every frame
            Badge {
                id: badge

                property bool blink: true
                readonly property real gapLeft: cameras.x + cameras.width + 12
                readonly property real gapRight: fps.x - 12
                readonly property bool fits: gapRight - gapLeft >= width

                x: fits ? gapLeft + (gapRight - gapLeft - width) / 2 : cameras.x
                y: fits ? cameras.y + (cameras.height - height) / 2 : cameras.y + cameras.height + 8
                visible: root.vm.replay || root.vm.recording
                icon: root.vm.replay ? (root.vm.replayFinished ? "stop" : "play")
                                     : (root.vm.recordingOk ? "dot" : "stop")

                tint: root.vm.replay ? "#e8743b" : (root.vm.recordingOk ? "#e5484d" : "#8a9097")
                iconShown: !root.vm.recording || !root.vm.recordingOk || blink
                text: root.vm.replay
                      ? (root.vm.replayFinished
                         ? qsTr("REPLAY finished")
                         : qsTr("REPLAY %1 / %2").arg(root.clock(root.vm.replayPosition)).arg(root.clock(root.vm.replayDuration)))
                      : (root.vm.recordingOk ? qsTr("REC %1").arg(root.clock(root.vm.recordingSeconds)) : qsTr("REC stopped"))

                Timer {
                    interval: 500
                    repeat: true
                    running: root.vm.recording && root.vm.recordingOk
                    onTriggered: badge.blink = !badge.blink
                }
            }

            Label {
                readonly property bool orbit: scene.cameraMode === "overview" || scene.cameraMode === "top"

                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.margins: 16
                text: root.vm.replay
                      ? (orbit ? qsTr("Replay: drag to orbit or move a target, wheel to zoom") : qsTr("Replay: drag to move a target"))
                      : root.controlling ? qsTr("Control active, Esc to leave")
                      : (orbit ? qsTr("Click to take control, drag to orbit or move a target, wheel to zoom")
                               : qsTr("Click to take control, drag to move a target"))
                font.pixelSize: 18
                color: root.controlling ? "#e8743b" : "#c8ccd0"
            }
        }

        SidePanel {
            vm: root.vm
            arena: root.arena
            Layout.preferredWidth: 300
            Layout.fillHeight: true
        }
    }
}
