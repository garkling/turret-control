import QtQuick
import QtQuick.Controls
import QtQuick.Shapes

// one axis: the allowed range, the turret's angle (solid) and the target (ghost)
Item {
    id: dial

    property string label
    property real minimum
    property real maximum
    property real value
    property real target
    // screen angle of 0° (clockwise from 3 o'clock) and the screen direction of +
    property real zeroAngle: 0
    property real direction: 1

    readonly property real radius: Math.min(width, height) / 2 - 24
    readonly property point center: Qt.point(width / 2, height / 2)

    function screenAngle(degrees) {
        return zeroAngle + direction * degrees
    }

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "#3a4148"
            strokeWidth: 10
            fillColor: "transparent"
            capStyle: ShapePath.FlatCap

            PathAngleArc {
                centerX: dial.center.x
                centerY: dial.center.y
                radiusX: dial.radius
                radiusY: dial.radius
                startAngle: dial.screenAngle(dial.minimum)
                // a range wider than a full turn overlaps itself, the stop marks show both ends
                sweepAngle: dial.direction * (dial.maximum - dial.minimum)
            }
        }
    }

    // inline components don't see the ids of this file, so the geometry is passed in
    component Needle: Rectangle {
        required property point origin
        required property real screenAngle
        required property real length

        x: origin.x
        y: origin.y - height / 2
        width: length
        transformOrigin: Item.Left
        rotation: screenAngle
        antialiasing: true
    }

    Repeater {
        model: [dial.minimum, dial.maximum]

        delegate: Needle {
            required property real modelData
            origin: dial.center
            screenAngle: dial.screenAngle(modelData)
            length: dial.radius + 12
            height: 2
            color: "#c0504d"
        }
    }

    Needle {
        origin: dial.center
        screenAngle: dial.screenAngle(dial.target)
        length: dial.radius
        height: 4
        color: "#e8743b"
        opacity: 0.35
    }

    Needle {
        origin: dial.center
        screenAngle: dial.screenAngle(dial.value)
        length: dial.radius
        height: 5
        radius: 2
        color: "#e8743b"
    }

    Rectangle {
        x: dial.center.x - width / 2
        y: dial.center.y - height / 2
        width: 14
        height: 14
        radius: 7
        color: "#5d646c"
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom

        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: dial.label
            font.pixelSize: 16
            color: "#c8ccd0"
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("%1° → %2°").arg(dial.value.toFixed(1)).arg(dial.target.toFixed(1))
            font.pixelSize: 14
            font.family: "Consolas"
            color: "#8a9097"
        }
    }
}
