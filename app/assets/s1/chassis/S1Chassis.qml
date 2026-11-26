import QtQuick
import QtQuick3D

Node {
    id: root
    objectName: "Root"

    // Resources
    property url textureData: "maps/textureData.png"
    property url textureData8: "maps/textureData8.png"
    property url textureData11: "maps/textureData11.png"
    property url textureData14: "maps/textureData14.png"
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
        source: root.textureData8
    }
    Texture {
        id: _2_texture
        generateMipmaps: true
        mipFilter: Texture.Linear
        source: root.textureData11
    }
    Texture {
        id: _3_texture
        generateMipmaps: true
        mipFilter: Texture.Linear
        source: root.textureData14
    }
    PrincipledMaterial {
        id: material_284_2_material
        objectName: "Material_284_2"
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
        id: material_284_3_material
        objectName: "Material_284_3"
        baseColorMap: _1_texture
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_210_material
        objectName: "Material_210"
        baseColorMap: _2_texture
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_284_4_material
        objectName: "Material_284_4"
        baseColorMap: _3_texture
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_235_material
        objectName: "Material_235"
        baseColor: "#ff000000"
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
    PrincipledMaterial {
        id: material_231_material
        objectName: "Material_231"
        baseColorMap: _1_texture
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_284_5_material
        objectName: "Material_284_5"
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_258_material
        objectName: "Material_258"
        baseColor: "#ffff9600"
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }
    PrincipledMaterial {
        id: material_297_material
        objectName: "Material_297"
        baseColor: "#ffd90000"
        roughness: 0.9577085375785828
        cullMode: PrincipledMaterial.NoCulling
        alphaMode: PrincipledMaterial.Opaque
    }

    // Nodes:
    Model {
        id: s1Chassis
        objectName: "S1Chassis"
        source: "meshes/s1Chassis_mesh.mesh"
        materials: [
            material_284_2_material,
            material_269_material,
            material_284_3_material,
            material_210_material,
            material_284_4_material,
            material_235_material,
            material_198_material,
            material_231_material,
            material_284_5_material,
            material_258_material,
            material_297_material
        ]
    }

    // Animations:
}
