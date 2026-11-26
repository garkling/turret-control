import QtQuick
import QtQuick3D

Node {
    id: root
    objectName: "Root"

    // Resources
    property url textureData: "maps/textureData.png"
    property url textureData9: "maps/textureData9.png"
    Texture {
        id: _0_texture
        generateMipmaps: true
        mipFilter: Texture.Linear
        source: root.textureData
    }
    Texture {
        id: _1_texture
        generateMipmaps: true
        mipFilter: Texture.Linear
        source: root.textureData9
    }
    PrincipledMaterial {
        id: material_191_material
        objectName: "Material_191"
        baseColor: "#ff474747"
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_284_0_material
        objectName: "Material_284_0"
        baseColorMap: _0_texture
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_269_material
        objectName: "Material_269"
        baseColor: "#ff626262"
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_284_1_material
        objectName: "Material_284_1"
        baseColorMap: _1_texture
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_198_material
        objectName: "Material_198"
        baseColor: "#ff00fbfb"
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }

    // Nodes:
    Model {
        id: s1Pitch
        objectName: "S1Pitch"
        source: "meshes/s1Pitch_mesh.mesh"
        materials: [
            material_191_material,
            material_284_0_material,
            material_269_material,
            material_284_1_material,
            material_198_material
        ]
    }

    // Animations:
}
