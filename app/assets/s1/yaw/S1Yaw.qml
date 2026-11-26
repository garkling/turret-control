import QtQuick
import QtQuick3D

Node {
    id: root
    objectName: "Root"

    // Resources
    property url textureData: "maps/textureData.png"
    Texture {
        id: _0_texture
        generateMipmaps: true
        mipFilter: Texture.Linear
        source: root.textureData
    }
    PrincipledMaterial {
        id: material_284_2_material
        objectName: "Material_284_2"
        baseColorMap: _0_texture
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }

    // Nodes:
    Model {
        id: s1Yaw
        objectName: "S1Yaw"
        source: "meshes/s1Yaw_mesh.mesh"
        materials: [
            material_284_2_material
        ]
    }

    // Animations:
}
