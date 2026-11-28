import QtQuick
import QtQuick.Shapes

// a status pill over the scene: an icon and a line of text, one look for recording and replay
Rectangle {
    id: badge

    property string icon: "dot"
    property color tint: "#e5484d"
    property string text

    property bool iconShown: true

    implicitWidth: row.implicitWidth + 24
    implicitHeight: 32
    radius: height / 2
    color: "#b31a1e22"
    border.color: Qt.rgba(tint.r, tint.g, tint.b, 0.6)
    border.width: 1

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 8

        Item {
            width: 12
            height: 12
            anchors.verticalCenter: parent.verticalCenter
            opacity: badge.iconShown ? 1 : 0

            Rectangle {
                anchors.fill: parent
                visible: badge.icon === "dot"
                radius: width / 2
                color: badge.tint
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: 1
                visible: badge.icon === "stop"
                radius: 2
                color: badge.tint
            }

            Shape {
                anchors.fill: parent
                visible: badge.icon === "play"
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    fillColor: badge.tint
                    strokeColor: "transparent"
                    startX: 1; startY: 0
                    PathLine { x: 12; y: 6 }
                    PathLine { x: 1; y: 12 }
                    PathLine { x: 1; y: 0 }
                }
            }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: badge.text
            font.family: "Consolas"
            font.pixelSize: 16
            font.bold: true
            color: badge.tint
        }
    }
}
