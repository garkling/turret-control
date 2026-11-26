import QtQuick

// where the barrel points: a cross with a ring in the middle, outlined so it reads on any background
Item {
    id: crosshair

    property real size: 40
    property color color: "#e8743b"
    property color outline: "#c0101315"

    width: size
    height: size

    component Cross: Item {
        id: cross

        required property real thickness
        required property color tint

        anchors.fill: parent

        Rectangle { anchors.centerIn: parent; width: parent.width; height: cross.thickness; color: cross.tint }
        Rectangle { anchors.centerIn: parent; width: cross.thickness; height: parent.height; color: cross.tint }
        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.35
            height: width
            radius: width / 2
            color: "transparent"
            border.width: cross.thickness
            border.color: cross.tint
        }
    }

    Cross { thickness: 3; tint: crosshair.outline }
    Cross { thickness: 1; tint: crosshair.color }
}
