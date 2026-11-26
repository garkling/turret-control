import QtQuick
import QtQuick3D
import TurretApp

// the arena, cm, Y up
View3D {
    id: view

    required property TurretViewModel vm
    // the turret stands on a platform this high
    property real platformHeight: 0

    readonly property real floorSize: 1000
    readonly property real gridStep: 100
    readonly property real ringRadius: 45
    // the ghost shows only when the target is visibly away from the turret
    readonly property real ghostThreshold: 0.5

    // cameras: "overview" and "top" share the orbit rig, "behind" rides on the turret's yaw
    property string cameraMode: "overview"
    readonly property PerspectiveCamera barrelCamera: barrelCam
    property real orbitYaw: 0
    property real orbitPitch: -25
    property real orbitDistance: 180

    // degrees per pixel of drag
    readonly property real orbitSpeed: 0.3

    function orbit(dx, dy) {
        if (cameraMode === "behind")
            return
        orbitYaw -= dx * orbitSpeed
        orbitPitch = Math.max(-89, Math.min(-3, orbitPitch - dy * orbitSpeed))
    }

    // wheel steps, + zooms in
    function zoom(steps) {
        if (cameraMode === "behind")
            return
        orbitDistance = Math.max(50, Math.min(900, orbitDistance * Math.pow(0.9, steps)))
    }

    function preset(mode) {
        cameraMode = mode
        if (mode === "overview") {
            orbitYaw = 0
            orbitPitch = -25
            orbitDistance = 180
        } else if (mode === "top") {
            orbitYaw = 0
            orbitPitch = -89
            orbitDistance = 450
        }
    }

    environment: SceneEnvironment {
        backgroundMode: SceneEnvironment.Color
        clearColor: "#1e2226"
        antialiasingMode: SceneEnvironment.MSAA
        antialiasingQuality: SceneEnvironment.High
    }

    camera: cameraMode === "behind" ? behindCam : orbitCam

    // the rig turns around a point above the turret, the camera sits on it looking at that point
    Node {
        position: Qt.vector3d(0, view.platformHeight + 15, 0)
        eulerRotation: Qt.vector3d(view.orbitPitch, view.orbitYaw, 0)

        PerspectiveCamera {
            id: orbitCam

            z: view.orbitDistance
            clipNear: 2
            clipFar: 5000
        }
    }

    // behind and above the turret, turning with it
    Node {
        y: view.platformHeight
        eulerRotation.y: -view.vm.yaw

        PerspectiveCamera {
            id: behindCam

            position: Qt.vector3d(0, 45, 80)
            eulerRotation.x: -12
            clipNear: 2
            clipFar: 5000
        }
    }

    // at the muzzle, looking along the barrel; drawn in the inset view
    PerspectiveCamera {
        id: barrelCam

        position: turret.muzzle.scenePosition
        rotation: turret.muzzle.sceneRotation
        fieldOfView: 30
        clipNear: 1
        clipFar: 5000
    }

    DirectionalLight {
        eulerRotation: Qt.vector3d(-55, -35, 0)
        brightness: 1.4
        castsShadow: true
        shadowMapQuality: Light.ShadowMapQualityVeryHigh
        shadowFactor: 60
    }

    DirectionalLight {
        eulerRotation: Qt.vector3d(-25, 150, 0)
        brightness: 0.5
    }

    // floor and grid
    Model {
        source: "#Rectangle"
        eulerRotation.x: -90
        scale: Qt.vector3d(view.floorSize / 100, view.floorSize / 100, 1)
        receivesShadows: true
        materials: PrincipledMaterial {
            baseColor: "#2a2f34"
            roughness: 0.95
        }
    }

    // inline components don't see the ids of this file, so everything about the view is passed in
    component GridLine: Model {
        source: "#Cube"
        y: 0.1
        castsShadows: false
        materials: PrincipledMaterial {
            baseColor: "#454d55"
            lighting: PrincipledMaterial.NoLighting
        }
    }

    Repeater3D {
        model: view.floorSize / view.gridStep + 1

        delegate: GridLine {
            required property int index
            x: (index - view.floorSize / view.gridStep / 2) * view.gridStep
            scale: Qt.vector3d(0.006, 0.001, view.floorSize / 100)
        }
    }

    Repeater3D {
        model: view.floorSize / view.gridStep + 1

        delegate: GridLine {
            required property int index
            z: (index - view.floorSize / view.gridStep / 2) * view.gridStep
            scale: Qt.vector3d(view.floorSize / 100, 0.001, 0.006)
        }
    }

    // yaw ring: the front sector is reachable both ways round, the rear one only one way
    Repeater3D {
        model: 120

        delegate: Node {
            required property int index
            readonly property real bearing: index * 3 - 180

            eulerRotation.y: -bearing

            Model {
                source: "#Cube"
                position: Qt.vector3d(0, 0.2, -view.ringRadius)
                scale: Qt.vector3d(0.024, 0.002, 0.03)
                castsShadows: false
                materials: PrincipledMaterial {
                    baseColor: Math.abs(bearing) <= 360 - view.vm.yawMax ? "#6f8399" : "#3a4048"
                    lighting: PrincipledMaterial.NoLighting
                }
            }
        }
    }

    component Mark: Node {
        id: mark

        required property real bearing
        required property string label
        required property real radius
        property color color: "#c0504d"
        readonly property real angle: bearing * Math.PI / 180

        Node {
            eulerRotation.y: -mark.bearing

            Model {
                source: "#Cube"
                position: Qt.vector3d(0, 0.3, -mark.radius - 6)
                scale: Qt.vector3d(0.015, 0.003, 0.16)
                castsShadows: false
                materials: PrincipledMaterial {
                    baseColor: mark.color
                    lighting: PrincipledMaterial.NoLighting
                }
            }
        }

        // the label lies on the floor unrotated, so it reads from the default camera side
        Node {
            position: Qt.vector3d((mark.radius + 24) * Math.sin(mark.angle), 0.5, -(mark.radius + 24) * Math.cos(mark.angle))
            eulerRotation.x: -90

            Text {
                anchors.centerIn: parent
                text: mark.label
                color: mark.color
                font.pixelSize: 8
            }
        }
    }

    // a stop at +-max is at the same bearing as -+(360 - max)
    Mark { bearing: view.vm.yawMax - 360; radius: view.ringRadius; label: "+" + view.vm.yawMax.toFixed(0) + "°" }
    Mark { bearing: view.vm.yawMin + 360; radius: view.ringRadius; label: view.vm.yawMin.toFixed(0) + "°" }
    Mark { bearing: 0; radius: view.ringRadius; label: "0°"; color: "#8a9097" }

    // platform under the turret
    Model {
        visible: view.platformHeight > 0
        source: "#Cube"
        y: view.platformHeight / 2
        scale: Qt.vector3d(0.4, view.platformHeight / 100, 0.4)
        castsShadows: true
        receivesShadows: true
        materials: PrincipledMaterial {
            baseColor: "#4a5057"
            roughness: 0.8
        }
    }

    Turret {
        id: turret

        y: view.platformHeight
        yaw: view.vm.yaw
        pitch: view.vm.pitch
    }

    Turret {
        y: view.platformHeight
        ghost: true
        visible: view.vm.active
            && (Math.abs(view.vm.targetYaw - view.vm.yaw) > view.ghostThreshold
                || Math.abs(view.vm.targetPitch - view.vm.pitch) > view.ghostThreshold)
        yaw: view.vm.targetYaw
        pitch: view.vm.targetPitch
    }
}
