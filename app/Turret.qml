import QtQuick
import QtQuick3D

// RoboMaster S1 model; the parts are in metres, the scene in cm.
// Origin on the yaw axis at the floor, forward is -Z
Node {
    id: turret

    // degrees: yaw+ turns right seen from above, pitch+ raises the barrel
    property real yaw: 0
    property real pitch: 0
    // only the moving parts, see-through: where the turret is told to go
    property bool ghost: false
    readonly property Node muzzle: muzzleNode

    // pivots from app/assets/s1/geometry.json
    readonly property real yawPivotY: 0.1065
    readonly property vector3d pitchPivot: Qt.vector3d(0, 0.16737, 0.00012)
    readonly property vector3d muzzlePoint: Qt.vector3d(0, 0.15885, -0.12985)

    scale: Qt.vector3d(100, 100, 100)
    opacity: ghost ? 0.3 : 1

    S1Chassis {
        visible: !turret.ghost
    }

    Node {
        y: turret.yawPivotY
        eulerRotation.y: -turret.yaw

        S1Yaw {}

        Node {
            position: turret.pitchPivot.minus(Qt.vector3d(0, turret.yawPivotY, 0))
            eulerRotation.x: turret.pitch

            S1Pitch {}

            Node {
                id: muzzleNode
                position: turret.muzzlePoint.minus(turret.pitchPivot)
            }
        }
    }
}
