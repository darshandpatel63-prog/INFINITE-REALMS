#include "terrain_mesh_core.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

using namespace godot;

class TerrainMeshBuilder : public RefCounted {
    GDCLASS(TerrainMeshBuilder, RefCounted);

protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("hello_mesh_version"), &TerrainMeshBuilder::hello_mesh_version);
        ClassDB::bind_method(
            D_METHOD("build_chunk_mesh", "chunk_seed", "cells_per_side", "cell_size", "height_scale", "origin_x", "origin_z"),
            &TerrainMeshBuilder::build_chunk_mesh
        );
    }

public:
    String hello_mesh_version() const {
        return "IR_GDEXT_OK v1";
    }

    Ref<ArrayMesh> build_chunk_mesh(
        int64_t chunk_seed,
        int32_t cells_per_side,
        float cell_size,
        float height_scale,
        float origin_x,
        float origin_z
    ) const {
        auto data = ir::terrain::generate_chunk_mesh(
            static_cast<uint64_t>(chunk_seed),
            cells_per_side,
            cell_size,
            height_scale,
            origin_x,
            origin_z
        );

        PackedVector3Array verts;
        PackedVector3Array norms;
        PackedInt32Array idxs;
        verts.resize(static_cast<int64_t>(data.vertices.size()));
        norms.resize(static_cast<int64_t>(data.normals.size()));
        idxs.resize(static_cast<int64_t>(data.indices.size()));

        for (size_t i = 0; i < data.vertices.size(); ++i) {
            const auto &v = data.vertices[i];
            const auto &n = data.normals[i];
            verts.set(static_cast<int64_t>(i), Vector3(v.x, v.y, v.z));
            norms.set(static_cast<int64_t>(i), Vector3(n.x, n.y, n.z));
        }
        for (size_t i = 0; i < data.indices.size(); ++i) {
            idxs.set(static_cast<int64_t>(i), data.indices[i]);
        }

        Array arrays;
        arrays.resize(Mesh::ARRAY_MAX);
        arrays[Mesh::ARRAY_VERTEX] = verts;
        arrays[Mesh::ARRAY_NORMAL] = norms;
        arrays[Mesh::ARRAY_INDEX] = idxs;

        Ref<ArrayMesh> mesh;
        mesh.instantiate();
        mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
        return mesh;
    }
};

extern "C" {
void initialize_terrain_mesh_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
    ClassDB::register_class<TerrainMeshBuilder>();
}

void uninitialize_terrain_mesh_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
}

GDExtensionBool GDE_EXPORT terrain_mesh_library_init(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization *r_initialization
) {
    GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(initialize_terrain_mesh_module);
    init_obj.register_terminator(uninitialize_terrain_mesh_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_obj.init();
}
}
