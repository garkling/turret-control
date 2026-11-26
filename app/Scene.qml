import QtQuick
import QtQuick3D
import TurretApp

// the arena, cm, Y up
View3D {
    id: view

    required property TurretViewModel vm
    required property ArenaModel arena
    // the turret stands on a platform this high
    readonly property real mount: arena.mountHeight

    readonly property real floorSize: 1000
    readonly property real gridStep: 100
    readonly property real ringRadius: 45
    // the ghost shows only when the target is visibly away from the turret
    readonly property real ghostThreshold: 0.5

    // cameras: "overview" and "top" share the orbit rig, "behind" rides on the turret's yaw,
    // "barrel" sits over the barrel like a gun sight
    property string cameraMode: "overview"
    readonly property PerspectiveCamera barrelCamera: barrelCam
    property real orbitYaw: 0
    property real orbitPitch: -25
    property real orbitDistance: 180

    // degrees per pixel of drag
    readonly property real orbitSpeed: 0.3

    function orbit(dx, dy) {
        if (cameraMode === "behind" || cameraMode === "barrel")
            return
        orbitYaw -= dx * orbitSpeed
        orbitPitch = Math.max(-89, Math.min(-3, orbitPitch - dy * orbitSpeed))
    }

    // wheel steps, + zooms in
    function zoom(steps) {
        if (cameraMode === "behind" || cameraMode === "barrel")
            return
        orbitDistance = Math.max(50, Math.min(900, orbitDistance * Math.pow(0.9, steps)))
    }

    // index of the target under a point of the view, -1 if none
    function targetAt(x, y) {
        const hit = pick(x, y)
        return hit.objectHit && hit.objectHit.targetIndex !== undefined ? hit.objectHit.targetIndex : -1
    }

    // where the ray through a point of the view crosses the horizontal plane at height,
    // null when it doesn't
    function planePoint(x, y, height) {
        const near = mapTo3DScene(Qt.vector3d(x, y, 0))
        const far = mapTo3DScene(Qt.vector3d(x, y, 1000))
        const dy = far.y - near.y
        if (Math.abs(dy) < 1e-6)
            return null
        const t = (height - near.y) / dy
        return t < 0 ? null : near.plus(far.minus(near).times(t))
    }

    // rotation that turns +Y (a #Cylinder's axis) along the segment a -> b
    function segmentRotation(a, b) {
        const d = b.minus(a).normalized()
        const axis = Qt.vector3d(0, 1, 0).crossProduct(d)
        const sin = axis.length()
        const cos = d.y
        if (sin < 1e-6)
            return cos > 0 ? Qt.quaternion(1, 0, 0, 0) : Qt.quaternion(0, 1, 0, 0)
        const half = Math.atan2(sin, cos) / 2
        const n = axis.times(Math.sin(half) / sin)
        return Qt.quaternion(Math.cos(half), n.x, n.y, n.z)
    }

    // green: the centre can be hit, yellow: only the edge at a pitch limit, red: nothing
    function reachColor(reach) {
        return reach === "centre" ? "#6abf69" : reach === "edge" ? "#e8c33b" : "#e05a4f"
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

    camera: cameraMode === "behind" ? behindCam : cameraMode === "barrel" ? sightCam : orbitCam

    // the rig turns around a point above the turret, the camera sits on it looking at that point
    Node {
        position: Qt.vector3d(0, view.mount + 15, 0)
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
        y: view.mount
        eulerRotation.y: -view.vm.yaw

        PerspectiveCamera {
            id: behindCam

            position: Qt.vector3d(0, 45, 80)
            eulerRotation.x: -12
            clipNear: 2
            clipFar: 5000
        }
    }

    // first person over the barrel, for the whole view in "barrel" mode
    PerspectiveCamera {
        id: sightCam

        position: turret.sight.scenePosition
        rotation: turret.sight.sceneRotation
        fieldOfView: 50
        clipNear: 1
        clipFar: 5000
    }

    // at the muzzle, looking along the barrel: the inset view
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

    // the zone targets can stand in
    component ZoneRing: Node {
        id: ring

        required property real radius
        required property int segments

        Repeater3D {
            model: ring.segments

            delegate: Node {
                required property int index

                eulerRotation.y: index * 360 / ring.segments

                Model {
                    source: "#Cube"
                    position: Qt.vector3d(0, 0.15, -ring.radius)
                    scale: Qt.vector3d(2 * Math.PI * ring.radius / ring.segments / 100, 0.001, 0.008)
                    castsShadows: false
                    materials: PrincipledMaterial {
                        baseColor: "#55606b"
                        lighting: PrincipledMaterial.NoLighting
                    }
                }
            }
        }
    }

    ZoneRing { radius: view.arena.zoneMin; segments: 48 }
    ZoneRing { radius: view.arena.zoneMax; segments: 180 }

    // targets: a ball, a stand down to the floor when it is lifted, a disc on the floor
    // green when a shot can reach it
    Repeater3D {
        // the count, not the list: a new list on every change would rebuild the targets mid-drag
        model: view.arena.targets.length

        delegate: Node {
            required property int index
            // a removed target's delegate may still read once before it goes
            readonly property var modelData: view.arena.targets[index] ?? (
                { x: 0, y: 0, z: 0, radius: 0, lift: 0, bearing: 0, distance: 0, pitch: 0, reach: "none" }
            )

            position: Qt.vector3d(modelData.x, modelData.y, modelData.z)

            Model {
                // read by targetAt()
                property int targetIndex: index

                source: "#Sphere"
                pickable: true
                scale: Qt.vector3d(modelData.radius / 50, modelData.radius / 50, modelData.radius / 50)
                castsShadows: true
                materials: PrincipledMaterial {
                    baseColor: "#d9534f"
                    roughness: 0.4
                }
            }

            Model {
                visible: modelData.lift > 0
                source: "#Cylinder"
                y: -modelData.y + modelData.lift / 2
                scale: Qt.vector3d(0.015, modelData.lift / 100, 0.015)
                materials: PrincipledMaterial {
                    baseColor: "#6a7077"
                    roughness: 0.6
                }
            }

            Model {
                source: "#Cylinder"
                y: -modelData.y + 0.3
                scale: Qt.vector3d(modelData.radius * 1.4 / 50, 0.002, modelData.radius * 1.4 / 50)
                castsShadows: false
                opacity: 0.8
                materials: PrincipledMaterial {
                    baseColor: view.reachColor(modelData.reach)
                    lighting: PrincipledMaterial.NoLighting
                }
            }

            // the label turns to the camera so it always reads
            Node {
                y: modelData.radius + 12
                rotation: view.camera.sceneRotation

                Text {
                    anchors.centerIn: parent
                    text: "T" + (index + 1)
                    color: "#c8ccd0"
                    font.pixelSize: 10
                }
            }
        }
    }

    // shots: the path fades out quickly, the mark where it ended stays a little longer
    Repeater3D {
        // a fixed count of slots
        model: view.arena.shotSlots

        delegate: Node {
            id: shotNode

            required property int index
            readonly property var shot: view.arena.shots[index] ?? null
            property int shownId: -1
            property real trail: 0
            property real mark: 0

            function show() {
                if (!shot || shot.id === shownId)
                    return
                shownId = shot.id
                trailFade.restart()
                markFade.restart()
            }

            onShotChanged: show()
            Component.onCompleted: show()

            NumberAnimation on trail { id: trailFade; running: false; from: 1; to: 0; duration: 800 }
            NumberAnimation on mark { id: markFade; running: false; from: 1; to: 0; duration: 3000; easing.type: Easing.InQuad }

            Repeater3D {
                model: shotNode.shot ? shotNode.shot.points.length - 1 : 0

                delegate: Model {
                    required property int index
                    readonly property vector3d a: {
                        const p = shotNode.shot.points[index]
                        return Qt.vector3d(p.x, p.y, p.z)
                    }
                    readonly property vector3d b: {
                        const p = shotNode.shot.points[index + 1]
                        return Qt.vector3d(p.x, p.y, p.z)
                    }

                    visible: shotNode.trail > 0
                    opacity: shotNode.trail
                    source: "#Cylinder"
                    position: a.plus(b).times(0.5)
                    rotation: view.segmentRotation(a, b)
                    scale: Qt.vector3d(0.006, b.minus(a).length() / 100, 0.006)
                    castsShadows: false
                    materials: PrincipledMaterial {
                        baseColor: "#ffb347"
                        lighting: PrincipledMaterial.NoLighting
                    }
                }
            }

            // a hit: a green spark on the ball
            // a miss: a red spot on the floor
            Model {
                visible: shotNode.shot !== null && shotNode.shot.result !== "none" && shotNode.mark > 0
                opacity: shotNode.mark
                source: shotNode.shot && shotNode.shot.result === "hit" ? "#Sphere" : "#Cylinder"
                position: shotNode.shot
                    ? Qt.vector3d(shotNode.shot.impact.x, shotNode.shot.impact.y + (shotNode.shot.result === "miss" ? 0.4 : 0), shotNode.shot.impact.z)
                    : Qt.vector3d(0, 0, 0)
                scale: shotNode.shot && shotNode.shot.result === "hit" ? Qt.vector3d(0.05, 0.05, 0.05) : Qt.vector3d(0.06, 0.002, 0.06)
                castsShadows: false
                materials: PrincipledMaterial {
                    baseColor: shotNode.shot && shotNode.shot.result === "hit" ? "#6abf69" : "#e05a4f"
                    lighting: PrincipledMaterial.NoLighting
                }
            }
        }
    }

    // platform under the turret
    Model {
        visible: view.mount > 0
        source: "#Cube"
        y: view.mount / 2
        scale: Qt.vector3d(0.4, view.mount / 100, 0.4)
        castsShadows: true
        receivesShadows: true
        materials: PrincipledMaterial {
            baseColor: "#4a5057"
            roughness: 0.8
        }
    }

    Turret {
        id: turret

        y: view.mount
        yaw: view.vm.yaw
        pitch: view.vm.pitch
    }

    Turret {
        y: view.mount
        ghost: true
        visible: view.vm.active
            && (Math.abs(view.vm.targetYaw - view.vm.yaw) > view.ghostThreshold
                || Math.abs(view.vm.targetPitch - view.vm.pitch) > view.ghostThreshold)
        yaw: view.vm.targetYaw
        pitch: view.vm.targetPitch
    }
}
