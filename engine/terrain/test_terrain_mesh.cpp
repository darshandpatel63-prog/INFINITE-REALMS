#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "terrain_mesh_core.hpp"

#define REQUIRE(cond)                                                               \
    do {                                                                            \
        if (!(cond)) {                                                              \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
            std::exit(1);                                                           \
        }                                                                           \
    } while (0)

int main() {
    auto a = ir::terrain::generate_chunk_mesh(12345ULL, 16, 2.0f, 12.0f, 0.0f, 0.0f);
    auto b = ir::terrain::generate_chunk_mesh(12345ULL, 16, 2.0f, 12.0f, 0.0f, 0.0f);
    auto c = ir::terrain::generate_chunk_mesh(99999ULL, 16, 2.0f, 12.0f, 0.0f, 0.0f);

    REQUIRE(a.vertices.size() == 17u * 17u);
    REQUIRE(a.normals.size() == a.vertices.size());
    REQUIRE(a.indices.size() == 16u * 16u * 6u);

    bool diff_found = false;
    for (size_t i = 0; i < a.vertices.size(); ++i) {
        REQUIRE(a.vertices[i].x == b.vertices[i].x);
        REQUIRE(a.vertices[i].y == b.vertices[i].y);
        REQUIRE(a.vertices[i].z == b.vertices[i].z);
        REQUIRE(std::isfinite(a.vertices[i].y));
        float nlen = std::sqrt(a.normals[i].x * a.normals[i].x +
                               a.normals[i].y * a.normals[i].y +
                               a.normals[i].z * a.normals[i].z);
        REQUIRE(std::fabs(nlen - 1.0f) < 1e-4f);
        if (std::fabs(a.vertices[i].y - c.vertices[i].y) > 1e-4f) {
            diff_found = true;
        }
    }
    REQUIRE(diff_found);

    auto empty = ir::terrain::generate_chunk_mesh(1ULL, 0, 1.0f, 1.0f);
    REQUIRE(empty.vertices.empty());

    std::printf("CPP_TERRAIN_OK verts=%zu tris=%zu y0=%.4f\n",
                a.vertices.size(), a.indices.size() / 3u, a.vertices[0].y);
    return 0;
}
