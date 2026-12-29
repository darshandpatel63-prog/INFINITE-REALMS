#ifndef INFINITE_REALMS_TERRAIN_MESH_CORE_HPP
#define INFINITE_REALMS_TERRAIN_MESH_CORE_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ir::terrain {

struct Vec3 {
    float x;
    float y;
    float z;
};

struct ChunkMeshData {
    std::vector<Vec3> vertices;
    std::vector<Vec3> normals;
    std::vector<int32_t> indices;
};

inline uint64_t mix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

inline float hash01(uint64_t seed, int32_t gx, int32_t gz) {
    uint64_t coords = (static_cast<uint64_t>(static_cast<uint32_t>(gx)) << 32) |
                      static_cast<uint64_t>(static_cast<uint32_t>(gz));
    uint64_t key = mix64(seed ^ mix64(coords));
    return static_cast<float>((key >> 40) & 0xFFFFFFU) / static_cast<float>(0x1000000U);
}

inline float smoothstep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

inline float value_noise2d(uint64_t seed, float x, float z) {
    int32_t ix = static_cast<int32_t>(std::floor(x));
    int32_t iz = static_cast<int32_t>(std::floor(z));
    float fx = smoothstep(x - static_cast<float>(ix));
    float fz = smoothstep(z - static_cast<float>(iz));

    float v00 = hash01(seed, ix, iz);
    float v10 = hash01(seed, ix + 1, iz);
    float v01 = hash01(seed, ix, iz + 1);
    float v11 = hash01(seed, ix + 1, iz + 1);

    float nx0 = v00 + (v10 - v00) * fx;
    float nx1 = v01 + (v11 - v01) * fx;
    return nx0 + (nx1 - nx0) * fz;
}

inline float sample_height(uint64_t seed, float world_x, float world_z, float height_scale) {
    float n1 = value_noise2d(seed, world_x * 0.015f, world_z * 0.015f);
    float n2 = value_noise2d(seed ^ 0xA5A5A5A5A5A5A5A5ULL, world_x * 0.05f, world_z * 0.05f) * 0.35f;
    float ridge = std::abs(value_noise2d(seed ^ 0x5A5A5A5A5A5A5A5AULL, world_x * 0.008f, world_z * 0.008f) * 2.0f - 1.0f);
    return (n1 * 0.65f + n2 - 0.35f + (1.0f - ridge) * 0.25f) * height_scale;
}

inline Vec3 normalize_vec(float x, float y, float z) {
    float len = std::sqrt(x * x + y * y + z * z);
    if (len < 1e-6f) {
        return {0.0f, 1.0f, 0.0f};
    }
    return {x / len, y / len, z / len};
}

inline ChunkMeshData generate_chunk_mesh(
    uint64_t chunk_seed,
    int32_t cells_per_side,
    float cell_size,
    float height_scale,
    float origin_x = 0.0f,
    float origin_z = 0.0f
) {
    ChunkMeshData out;
    if (cells_per_side < 1 || cell_size <= 0.0f) {
        return out;
    }
    int32_t verts_per_side = cells_per_side + 1;
    size_t vcount = static_cast<size_t>(verts_per_side) * static_cast<size_t>(verts_per_side);
    out.vertices.resize(vcount);
    out.normals.resize(vcount);
    out.indices.reserve(static_cast<size_t>(cells_per_side) * static_cast<size_t>(cells_per_side) * 6u);

    for (int32_t z = 0; z < verts_per_side; ++z) {
        for (int32_t x = 0; x < verts_per_side; ++x) {
            float lx = static_cast<float>(x) * cell_size;
            float lz = static_cast<float>(z) * cell_size;
            float wx = origin_x + lx;
            float wz = origin_z + lz;
            float y = sample_height(chunk_seed, wx, wz, height_scale);
            float hL = sample_height(chunk_seed, wx - cell_size, wz, height_scale);
            float hR = sample_height(chunk_seed, wx + cell_size, wz, height_scale);
            float hD = sample_height(chunk_seed, wx, wz - cell_size, height_scale);
            float hU = sample_height(chunk_seed, wx, wz + cell_size, height_scale);
            size_t idx = static_cast<size_t>(z * verts_per_side + x);
            out.vertices[idx] = {lx, y, lz};
            out.normals[idx] = normalize_vec(hL - hR, 2.0f * cell_size, hD - hU);
        }
    }

    for (int32_t z = 0; z < cells_per_side; ++z) {
        for (int32_t x = 0; x < cells_per_side; ++x) {
            int32_t i0 = z * verts_per_side + x;
            int32_t i1 = i0 + 1;
            int32_t i2 = i0 + verts_per_side;
            int32_t i3 = i2 + 1;
            out.indices.push_back(i0);
            out.indices.push_back(i1);
            out.indices.push_back(i2);
            out.indices.push_back(i1);
            out.indices.push_back(i3);
            out.indices.push_back(i2);
        }
    }

    return out;
}

} // namespace ir::terrain

#endif // INFINITE_REALMS_TERRAIN_MESH_CORE_HPP
