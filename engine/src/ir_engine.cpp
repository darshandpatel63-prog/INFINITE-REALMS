#include "ir_engine.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

#include "embedded_shaders.hpp"
#include "infinite_realms_core.h"
#include "ir_engine_c.h"
#include "ir_font5x7.hpp"
#include "ir_gl.hpp"

#if defined(__ANDROID__)
#include <android/log.h>
#define IR_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "InfiniteRealms", __VA_ARGS__)
#define IR_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "InfiniteRealms", __VA_ARGS__)
#else
#define IR_LOGI(...) do { std::fprintf(stdout, __VA_ARGS__); std::fprintf(stdout, "\n"); std::fflush(stdout); } while (0)
#define IR_LOGE(...) do { std::fprintf(stderr, __VA_ARGS__); std::fprintf(stderr, "\n"); std::fflush(stderr); } while (0)
#endif

namespace ir {
using namespace ir::math;

namespace {

constexpr float kWaterLevel = -1.6f;
constexpr uint64_t kWorldSeed = 20261229ULL;
constexpr float kInteractRange = 5.2f;
constexpr float kPi = 3.14159265f;
constexpr float kTau = 6.28318530f;

GLuint compile_shader(GLenum type, const char* body, const char* debug_name, std::string* out_err) {
#if IR_GLES
    std::string src = "#version 300 es\nprecision highp float;\nprecision highp int;\n";
#else
    std::string src = "#version 330 core\n";
#endif
    src += body;
    const char* csrc = src.c_str();
    GLuint s = glCreateShader(type);
    if (!s) {
        if (out_err) *out_err = std::string("glCreateShader failed for ") + debug_name;
        return 0;
    }
    glShaderSource(s, 1, &csrc, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024]{};
        glGetShaderInfoLog(s, sizeof(log) - 1, nullptr, log);
        IR_LOGE("Shader compile error (%s): %s", debug_name, log);
        if (out_err) *out_err = std::string("Shader compile (") + debug_name + "): " + log;
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint link_program(const char* vs_src, const char* fs_src, const char* name, std::string* out_err) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_src, name, out_err);
    GLuint fs = vs ? compile_shader(GL_FRAGMENT_SHADER, fs_src, name, out_err) : 0;
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0;
    }
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024]{};
        glGetProgramInfoLog(prog, sizeof(log) - 1, nullptr, log);
        IR_LOGE("Program link error (%s): %s", name, log);
        if (out_err) *out_err = std::string("Program link (") + name + "): " + log;
        glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

MeshHandle upload_pn_mesh(const std::vector<float>& verts, const std::vector<uint32_t>& idxs) {
    MeshHandle h{};
    glGenVertexArrays(1, &h.vao);
    glGenBuffers(1, &h.vbo);
    glGenBuffers(1, &h.ebo);
    glBindVertexArray(h.vao);
    glBindBuffer(GL_ARRAY_BUFFER, h.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(verts.size() * sizeof(float)), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, h.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idxs.size() * sizeof(uint32_t)), idxs.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(3 * sizeof(float)));
    glBindVertexArray(0);
    h.index_count = static_cast<int32_t>(idxs.size());
    return h;
}

MeshHandle make_cube() {
    const float v[] = {
        -0.5f,-0.5f, 0.5f, 0,0,1,  0.5f,-0.5f, 0.5f, 0,0,1,  0.5f, 0.5f, 0.5f, 0,0,1, -0.5f, 0.5f, 0.5f, 0,0,1,
         0.5f,-0.5f,-0.5f, 0,0,-1,-0.5f,-0.5f,-0.5f, 0,0,-1,-0.5f, 0.5f,-0.5f, 0,0,-1, 0.5f, 0.5f,-0.5f, 0,0,-1,
        -0.5f,-0.5f,-0.5f,-1,0,0, -0.5f,-0.5f, 0.5f,-1,0,0, -0.5f, 0.5f, 0.5f,-1,0,0, -0.5f, 0.5f,-0.5f,-1,0,0,
         0.5f,-0.5f, 0.5f, 1,0,0,  0.5f,-0.5f,-0.5f, 1,0,0,  0.5f, 0.5f,-0.5f, 1,0,0,  0.5f, 0.5f, 0.5f, 1,0,0,
        -0.5f, 0.5f, 0.5f, 0,1,0,  0.5f, 0.5f, 0.5f, 0,1,0,  0.5f, 0.5f,-0.5f, 0,1,0, -0.5f, 0.5f,-0.5f, 0,1,0,
        -0.5f,-0.5f,-0.5f, 0,-1,0, 0.5f,-0.5f,-0.5f, 0,-1,0, 0.5f,-0.5f, 0.5f, 0,-1,0,-0.5f,-0.5f, 0.5f, 0,-1,0,
    };
    const uint32_t i[] = {
        0,1,2,0,2,3, 4,5,6,4,6,7, 8,9,10,8,10,11,
        12,13,14,12,14,15, 16,17,18,16,18,19, 20,21,22,20,22,23
    };
    return upload_pn_mesh(std::vector<float>(std::begin(v), std::end(v)),
                          std::vector<uint32_t>(std::begin(i), std::end(i)));
}

MeshHandle make_sphere(int segs = 14, int rings = 10) {
    std::vector<float> verts;
    std::vector<uint32_t> idxs;
    for (int r = 0; r <= rings; ++r) {
        float phi = static_cast<float>(r) / static_cast<float>(rings) * kPi;
        for (int s = 0; s <= segs; ++s) {
            float theta = static_cast<float>(s) / static_cast<float>(segs) * kTau;
            float nx = std::sin(phi) * std::cos(theta);
            float ny = std::cos(phi);
            float nz = std::sin(phi) * std::sin(theta);
            verts.insert(verts.end(), {nx * 0.5f, ny * 0.5f, nz * 0.5f, nx, ny, nz});
        }
    }
    int stride = segs + 1;
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < segs; ++s) {
            uint32_t a = r * stride + s;
            uint32_t b = a + 1;
            uint32_t c = a + stride;
            uint32_t d = c + 1;
            idxs.insert(idxs.end(), {a, c, b, b, c, d});
        }
    }
    return upload_pn_mesh(verts, idxs);
}

MeshHandle make_cone(int segs = 12) {
    std::vector<float> verts;
    std::vector<uint32_t> idxs;
    for (int s = 0; s < segs; ++s) {
        float a0 = static_cast<float>(s) / static_cast<float>(segs) * kTau;
        float a1 = static_cast<float>(s + 1) / static_cast<float>(segs) * kTau;
        float am = 0.5f * (a0 + a1);
        Vec3 n = normalize({std::cos(am), 0.5f, std::sin(am)});
        uint32_t base = static_cast<uint32_t>(verts.size() / 6);
        verts.insert(verts.end(), {0.0f, 1.0f, 0.0f, n.x, n.y, n.z});
        verts.insert(verts.end(), {0.5f * std::cos(a1), 0.0f, 0.5f * std::sin(a1), n.x, n.y, n.z});
        verts.insert(verts.end(), {0.5f * std::cos(a0), 0.0f, 0.5f * std::sin(a0), n.x, n.y, n.z});
        idxs.insert(idxs.end(), {base, base + 1, base + 2});
    }
    return upload_pn_mesh(verts, idxs);
}

MeshHandle make_cylinder(int segs = 14) {
    std::vector<float> verts;
    std::vector<uint32_t> idxs;
    for (int s = 0; s <= segs; ++s) {
        float a = static_cast<float>(s) / static_cast<float>(segs) * kTau;
        float c = std::cos(a), sn = std::sin(a);
        verts.insert(verts.end(), {0.5f * c, 0.0f, 0.5f * sn, c, 0.0f, sn});
        verts.insert(verts.end(), {0.5f * c, 1.0f, 0.5f * sn, c, 0.0f, sn});
    }
    for (int s = 0; s < segs; ++s) {
        uint32_t i = s * 2;
        idxs.insert(idxs.end(), {i, i + 2, i + 1, i + 1, i + 2, i + 3});
    }
    return upload_pn_mesh(verts, idxs);
}

MeshHandle make_disc(int segs = 16) {
    std::vector<float> verts = {0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    std::vector<uint32_t> idxs;
    for (int s = 0; s <= segs; ++s) {
        float a = static_cast<float>(s) / static_cast<float>(segs) * kTau;
        verts.insert(verts.end(), {0.5f * std::cos(a), 0.0f, 0.5f * std::sin(a), 0.0f, 1.0f, 0.0f});
    }
    for (int s = 1; s <= segs; ++s) {
        idxs.insert(idxs.end(), {0, static_cast<uint32_t>(s + 1), static_cast<uint32_t>(s)});
    }
    return upload_pn_mesh(verts, idxs);
}

MeshHandle make_octahedron() {
    const Vec3 pts[6] = {{0, 0.7f, 0}, {0, -0.7f, 0}, {0.42f, 0, 0}, {-0.42f, 0, 0}, {0, 0, 0.42f}, {0, 0, -0.42f}};
    const uint32_t tris[8][3] = {
        {0, 4, 2}, {0, 2, 5}, {0, 5, 3}, {0, 3, 4},
        {1, 2, 4}, {1, 5, 2}, {1, 3, 5}, {1, 4, 3},
    };
    std::vector<float> verts;
    std::vector<uint32_t> idxs;
    for (int t = 0; t < 8; ++t) {
        Vec3 a = pts[tris[t][0]], b = pts[tris[t][1]], c = pts[tris[t][2]];
        Vec3 n = normalize(cross(b - a, c - a));
        uint32_t base = static_cast<uint32_t>(t * 3);
        verts.insert(verts.end(), {a.x, a.y, a.z, n.x, n.y, n.z});
        verts.insert(verts.end(), {b.x, b.y, b.z, n.x, n.y, n.z});
        verts.insert(verts.end(), {c.x, c.y, c.z, n.x, n.y, n.z});
        idxs.insert(idxs.end(), {base, base + 1, base + 2});
    }
    return upload_pn_mesh(verts, idxs);
}

const char* move_state_name(uint32_t s) {
    switch (s) {
        case 1: return "WALK";
        case 2: return "SPRINT";
        case 3: return "JUMP";
        case 4: return "CROUCH";
        case 5: return "CLIMB";
        case 6: return "SWIM";
        case 7: return "FALL";
        default: return "IDLE";
    }
}

Vec3 lerp3(Vec3 a, Vec3 b, float t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

} // namespace

float InfiniteRealmsEngine::sample_terrain_height(float x, float z) {
    float dist_spawn = ir_c_dist_xz(x, z, -2.0f, 13.0f);
    float safe_pad = ir_c_smoothstep(9.0f, 24.0f, dist_spawn);

    float dist_relay = ir_c_dist_xz(x, z, -2.0f, -38.0f);
    float relay_plateau = 1.0f - ir_c_smoothstep(7.0f, 18.0f, dist_relay);

    float big_ridge = std::sin(x * 0.017f + 0.6f) * std::cos(z * 0.015f - 0.4f) * 14.0f;
    float mid_hills = std::sin((x + z) * 0.032f) * 5.0f + std::cos(x * 0.045f - z * 0.038f) * 3.0f;
    float peak_back = std::exp(-((x + 34.0f) * (x + 34.0f) + (z + 82.0f) * (z + 82.0f)) / 2400.0f) * 28.0f
                    + std::exp(-((x - 52.0f) * (x - 52.0f) + (z + 74.0f) * (z + 74.0f)) / 2800.0f) * 25.0f;
    float bay = std::exp(-((x - 38.0f) * (x - 38.0f) + (z + 6.0f) * (z + 6.0f)) / 1800.0f) * -8.2f;

    float base_h = 0.6f + (big_ridge * 0.65f + mid_hills * 0.55f + peak_back + bay) * safe_pad;
    return base_h * (1.0f - relay_plateau) + 3.4f * relay_plateau;
}

Vec3 InfiniteRealmsEngine::shuttle_pos() {
    float x = -7.0f, z = 11.5f;
    return {x, sample_terrain_height(x, z), z};
}

Vec3 InfiniteRealmsEngine::mira_pos() {
    float x = -2.4f, z = 13.5f;
    return {x, sample_terrain_height(x, z), z};
}

Vec3 InfiniteRealmsEngine::marker_pos(int idx) {
    static const float kM[3][2] = {{-11.0f, -4.0f}, {10.0f, -12.0f}, {-2.0f, -24.5f}};
    int i = std::clamp(idx, 0, 2);
    return {kM[i][0], sample_terrain_height(kM[i][0], kM[i][1]), kM[i][1]};
}

Vec3 InfiniteRealmsEngine::core_pos(int idx) {
    static const float kC[2][2] = {{-6.8f, -35.2f}, {2.8f, -35.2f}};
    int i = std::clamp(idx, 0, 1);
    return {kC[i][0], sample_terrain_height(kC[i][0], kC[i][1]), kC[i][1]};
}

Vec3 InfiniteRealmsEngine::relay_dish_pos() {
    float x = -2.0f, z = -39.0f;
    return {x, sample_terrain_height(x, z), z};
}

bool InfiniteRealmsEngine::init(int width, int height) {
    width_ = width > 0 ? width : 1280;
    height_ = height > 0 ? height : 720;
    last_error_.clear();

    if (initialized_) {
        shutdown();
    }
    if (!init_shaders()) {
        if (last_error_.empty()) last_error_ = "init_shaders() failed";
        return false;
    }
    cache_uniforms();
    build_geometry();
    build_hud_quad();
    update_layout();

    uint64_t tok = 0;
    int rc = ir_core_health_check(42ULL, &tok);
    if (rc != 0) {
        last_error_ = "ir_core_health_check failed rc=" + std::to_string(rc);
        return false;
    }

    player_pos_.y = sample_terrain_height(player_pos_.x, player_pos_.z);
    refresh_mission_state();
    IR_LOGI("ENGINE_INIT OK %dx%d abi=%u save_schema=%u health=%llu",
            width_, height_, ir_core_abi_version(), ir_save_schema_version(),
            static_cast<unsigned long long>(tok));
    initialized_ = true;
    return true;
}

void InfiniteRealmsEngine::resize(int width, int height) {
    width_ = width > 0 ? width : 1;
    height_ = height > 0 ? height : 1;
    update_layout();
}

void InfiniteRealmsEngine::shutdown() {
    if (!initialized_) return;
    auto del = [](MeshHandle& m) {
        if (m.vao) glDeleteVertexArrays(1, &m.vao);
        if (m.vbo) glDeleteBuffers(1, &m.vbo);
        if (m.ebo) glDeleteBuffers(1, &m.ebo);
        m = {};
    };
    del(mesh_terrain_); del(mesh_water_); del(mesh_cube_); del(mesh_sphere_);
    del(mesh_cone_); del(mesh_cyl_); del(mesh_disc_); del(mesh_octa_);
    if (sky_vao_) { glDeleteVertexArrays(1, &sky_vao_); sky_vao_ = 0; }
    if (sky_vbo_) { glDeleteBuffers(1, &sky_vbo_); sky_vbo_ = 0; }
    if (hud_vao_) { glDeleteVertexArrays(1, &hud_vao_); hud_vao_ = 0; }
    if (hud_vbo_) { glDeleteBuffers(1, &hud_vbo_); hud_vbo_ = 0; }
    if (prog_sky_) { glDeleteProgram(prog_sky_); prog_sky_ = 0; }
    if (prog_terrain_) { glDeleteProgram(prog_terrain_); prog_terrain_ = 0; }
    if (prog_water_) { glDeleteProgram(prog_water_); prog_water_ = 0; }
    if (prog_lit_) { glDeleteProgram(prog_lit_); prog_lit_ = 0; }
    if (prog_hud_) { glDeleteProgram(prog_hud_); prog_hud_ = 0; }
    initialized_ = false;
}

bool InfiniteRealmsEngine::init_shaders() {
    prog_sky_ = link_program(ir::shaders::kSkyVert, ir::shaders::kSkyFrag, "sky", &last_error_);
    if (!prog_sky_) return false;
    prog_terrain_ = link_program(ir::shaders::kTerrainVert, ir::shaders::kTerrainFrag, "terrain", &last_error_);
    if (!prog_terrain_) return false;
    prog_water_ = link_program(ir::shaders::kWaterVert, ir::shaders::kWaterFrag, "water", &last_error_);
    if (!prog_water_) return false;
    prog_lit_ = link_program(ir::shaders::kLitVert, ir::shaders::kLitFrag, "lit", &last_error_);
    if (!prog_lit_) return false;
    prog_hud_ = link_program(ir::shaders::kHudVert, ir::shaders::kHudFrag, "hud", &last_error_);
    return prog_hud_ != 0;
}

void InfiniteRealmsEngine::cache_uniforms() {
    sky_loc_.inv_vp = glGetUniformLocation(prog_sky_, "u_inv_view_proj");
    sky_loc_.sun_dir = glGetUniformLocation(prog_sky_, "u_sun_dir");
    sky_loc_.time = glGetUniformLocation(prog_sky_, "u_time");
    sky_loc_.cloud_amount = glGetUniformLocation(prog_sky_, "u_cloud_amount");

    ter_loc_.mvp = glGetUniformLocation(prog_terrain_, "u_mvp");
    ter_loc_.model = glGetUniformLocation(prog_terrain_, "u_model");
    ter_loc_.sun_dir = glGetUniformLocation(prog_terrain_, "u_sun_dir");
    ter_loc_.sun_color = glGetUniformLocation(prog_terrain_, "u_sun_color");
    ter_loc_.hemi_sky = glGetUniformLocation(prog_terrain_, "u_hemi_sky");
    ter_loc_.hemi_ground = glGetUniformLocation(prog_terrain_, "u_hemi_ground");
    ter_loc_.cam_pos = glGetUniformLocation(prog_terrain_, "u_camera_pos");
    ter_loc_.fog_color = glGetUniformLocation(prog_terrain_, "u_fog_color");
    ter_loc_.fog_density = glGetUniformLocation(prog_terrain_, "u_fog_density");
    ter_loc_.water_level = glGetUniformLocation(prog_terrain_, "u_water_level");
    ter_loc_.time = glGetUniformLocation(prog_terrain_, "u_time");

    wat_loc_.mvp = glGetUniformLocation(prog_water_, "u_mvp");
    wat_loc_.model = glGetUniformLocation(prog_water_, "u_model");
    wat_loc_.sun_dir = glGetUniformLocation(prog_water_, "u_sun_dir");
    wat_loc_.sun_color = glGetUniformLocation(prog_water_, "u_sun_color");
    wat_loc_.hemi_sky = glGetUniformLocation(prog_water_, "u_hemi_sky");
    wat_loc_.cam_pos = glGetUniformLocation(prog_water_, "u_camera_pos");
    wat_loc_.fog_color = glGetUniformLocation(prog_water_, "u_fog_color");
    wat_loc_.fog_density = glGetUniformLocation(prog_water_, "u_fog_density");
    wat_loc_.time = glGetUniformLocation(prog_water_, "u_time");

    lit_loc_.mvp = glGetUniformLocation(prog_lit_, "u_mvp");
    lit_loc_.model = glGetUniformLocation(prog_lit_, "u_model");
    lit_loc_.albedo = glGetUniformLocation(prog_lit_, "u_albedo");
    lit_loc_.emissive = glGetUniformLocation(prog_lit_, "u_emissive");
    lit_loc_.roughness = glGetUniformLocation(prog_lit_, "u_roughness");
    lit_loc_.alpha = glGetUniformLocation(prog_lit_, "u_alpha");
    lit_loc_.sun_dir = glGetUniformLocation(prog_lit_, "u_sun_dir");
    lit_loc_.sun_color = glGetUniformLocation(prog_lit_, "u_sun_color");
    lit_loc_.hemi_sky = glGetUniformLocation(prog_lit_, "u_hemi_sky");
    lit_loc_.hemi_ground = glGetUniformLocation(prog_lit_, "u_hemi_ground");
    lit_loc_.cam_pos = glGetUniformLocation(prog_lit_, "u_camera_pos");
    lit_loc_.fog_color = glGetUniformLocation(prog_lit_, "u_fog_color");
    lit_loc_.fog_density = glGetUniformLocation(prog_lit_, "u_fog_density");

    hud_loc_.screen = glGetUniformLocation(prog_hud_, "u_screen");
    hud_loc_.rect = glGetUniformLocation(prog_hud_, "u_rect");
    hud_loc_.color = glGetUniformLocation(prog_hud_, "u_color");
    hud_loc_.border_color = glGetUniformLocation(prog_hud_, "u_border_color");
    hud_loc_.radius = glGetUniformLocation(prog_hud_, "u_radius");
    hud_loc_.border_width = glGetUniformLocation(prog_hud_, "u_border_width");
    hud_loc_.mode = glGetUniformLocation(prog_hud_, "u_mode");
}

void InfiniteRealmsEngine::build_geometry() {
    const float sky_verts[] = {-1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f};
    glGenVertexArrays(1, &sky_vao_);
    glGenBuffers(1, &sky_vbo_);
    glBindVertexArray(sky_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, sky_vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sky_verts), sky_verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glBindVertexArray(0);

    // Higher-resolution 132x132 Varuna-Minor terrain mesh.
    const int N = 132;
    const float half = 185.0f;
    const float step = (half * 2.0f) / static_cast<float>(N);
    std::vector<float> tverts;
    std::vector<uint32_t> tidxs;
    tverts.reserve((N + 1) * (N + 1) * 6);
    for (int z = 0; z <= N; ++z) {
        for (int x = 0; x <= N; ++x) {
            float wx = -half + x * step;
            float wz = -half + z * step;
            float wy = sample_terrain_height(wx, wz);
            float hL = sample_terrain_height(wx - step, wz);
            float hR = sample_terrain_height(wx + step, wz);
            float hD = sample_terrain_height(wx, wz - step);
            float hU = sample_terrain_height(wx, wz + step);
            Vec3 n = normalize({hL - hR, 2.0f * step, hD - hU});
            tverts.insert(tverts.end(), {wx, wy, wz, n.x, n.y, n.z});
        }
    }
    int stride = N + 1;
    for (int z = 0; z < N; ++z) {
        for (int x = 0; x < N; ++x) {
            uint32_t i0 = z * stride + x;
            tidxs.insert(tidxs.end(), {i0, i0 + stride, i0 + 1, i0 + 1, i0 + stride, i0 + stride + 1});
        }
    }
    mesh_terrain_ = upload_pn_mesh(tverts, tidxs);

    const int WN = 48;
    const float whalf = 225.0f;
    const float wstep = (whalf * 2.0f) / static_cast<float>(WN);
    std::vector<float> wverts;
    std::vector<uint32_t> widxs;
    for (int z = 0; z <= WN; ++z) {
        for (int x = 0; x <= WN; ++x) {
            wverts.insert(wverts.end(), {-whalf + x * wstep, kWaterLevel, -whalf + z * wstep});
        }
    }
    for (int z = 0; z < WN; ++z) {
        for (int x = 0; x < WN; ++x) {
            uint32_t i0 = z * (WN + 1) + x;
            widxs.insert(widxs.end(), {i0, i0 + (WN + 1), i0 + 1, i0 + 1, i0 + (WN + 1), i0 + (WN + 1) + 1});
        }
    }
    glGenVertexArrays(1, &mesh_water_.vao);
    glGenBuffers(1, &mesh_water_.vbo);
    glGenBuffers(1, &mesh_water_.ebo);
    glBindVertexArray(mesh_water_.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh_water_.vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(wverts.size() * sizeof(float)), wverts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh_water_.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(widxs.size() * sizeof(uint32_t)), widxs.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glBindVertexArray(0);
    mesh_water_.index_count = static_cast<int32_t>(widxs.size());

    mesh_cube_ = make_cube();
    mesh_sphere_ = make_sphere(14, 10);
    mesh_cone_ = make_cone(12);
    mesh_cyl_ = make_cylinder(14);
    mesh_disc_ = make_disc(18);
    mesh_octa_ = make_octahedron();

    // Biome props (alien conifers, mossy boulders, shrub tufts) avoiding landmarks & paths.
    props_.clear();
    for (int i = 0; i < 150; ++i) {
        uint64_t h1 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 11 + 11));
        uint64_t h2 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 11 + 17));
        uint64_t h3 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 11 + 23));
        float px = (static_cast<float>(h1 & 0xFFFFU) / 65535.0f * 2.0f - 1.0f) * 120.0f;
        float pz = (static_cast<float>(h2 & 0xFFFFU) / 65535.0f * 2.0f - 1.0f) * 120.0f - 14.0f;
        if (ir_c_dist_xz(px, pz, -2.5f, 13.5f) < 13.5f) continue; // Keep landing pad & Mira clear
        if (ir_c_dist_xz(px, pz, -2.0f, -38.0f) < 13.0f) continue; // Keep Relay Station clear
        if (std::fabs(px) < 4.0f && pz > -34.0f && pz < 18.0f) continue; // Keep sightline clear
        float py = sample_terrain_height(px, pz);
        if (py < kWaterLevel + 1.1f || py > 13.5f) continue;
        float sc = 0.72f + (static_cast<float>(h3 & 0xFFU) / 255.0f) * 0.95f;
        float yaw = (static_cast<float>((h3 >> 8) & 0xFFU) / 255.0f) * kTau;
        int m = i % 5;
        if (m == 0) {
            props_.push_back({{px, py - 0.1f, pz}, sc, yaw, 0}); // boulder
        } else if (m == 4) {
            props_.push_back({{px, py, pz}, sc, yaw, 3}); // shrub tuft
        } else {
            props_.push_back({{px, py - 0.1f, pz}, sc, yaw, 1}); // trunk
            props_.push_back({{px, py + sc * 1.4f, pz}, sc, yaw, 2}); // foliage
        }
    }

    // 6 harvestable resource nodes (3 glowing cyan crystals, 3 metallic iron ore outcrops).
    nodes_.clear();
    const float res_coords[6][3] = {
        {5.5f, 11.5f, 1.0f}, {-13.5f, 4.0f, 1.0f}, {12.5f, -22.0f, 1.0f},
        {8.8f, 2.5f, 0.0f},  {-9.5f, -18.0f, 0.0f}, {6.8f, -29.0f, 0.0f},
    };
    for (int i = 0; i < 6; ++i) {
        float x = res_coords[i][0], z = res_coords[i][1];
        nodes_.push_back({{x, sample_terrain_height(x, z), z}, res_coords[i][2] > 0.5f, i});
    }

    // Atmospheric dust / firefly motes floating around landing site and valley.
    motes_.clear();
    for (int i = 0; i < 48; ++i) {
        uint64_t h1 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 19 + 5));
        uint64_t h2 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 19 + 9));
        uint64_t h3 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 19 + 13));
        float mx = (static_cast<float>(h1 & 0xFFFFU) / 65535.0f * 2.0f - 1.0f) * 34.0f;
        float mz = (static_cast<float>(h2 & 0xFFFFU) / 65535.0f * 2.0f - 1.0f) * 44.0f - 8.0f;
        float my = sample_terrain_height(mx, mz) + 1.0f + (static_cast<float>(h3 & 0xFFU) / 255.0f) * 6.5f;
        motes_.push_back({mx, my, mz});
    }
}

void InfiniteRealmsEngine::build_hud_quad() {
    const float q[] = {
        0,0, 0,0,  1,0, 1,0,  1,1, 1,1,
        0,0, 0,0,  1,1, 1,1,  0,1, 0,1
    };
    glGenVertexArrays(1, &hud_vao_);
    glGenBuffers(1, &hud_vbo_);
    glBindVertexArray(hud_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, hud_vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(q), q, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);
}

void InfiniteRealmsEngine::update_layout() {
    float w = static_cast<float>(width_);
    float h = static_cast<float>(height_);
    float s = std::clamp(std::min(w / 1280.0f, h / 720.0f), 0.72f, 1.55f);

    // Start screen buttons.
    btn_play_ = {w * 0.5f - 236.0f * s, h * 0.57f, 190.0f * s, 58.0f * s};
    btn_continue_ = {w * 0.5f - 32.0f * s, h * 0.57f, 152.0f * s, 58.0f * s};
    btn_start_settings_ = {w * 0.5f + 134.0f * s, h * 0.57f, 102.0f * s, 58.0f * s};

    // Bottom-left analog joystick.
    joy_radius_ = 84.0f * s;
    joy_cx_ = 36.0f * s + joy_radius_;
    joy_cy_ = h - 34.0f * s - joy_radius_;

    // Right-side thumb arc.
    btn_jump_ = {w - 134.0f * s, h - 138.0f * s, 106.0f * s, 106.0f * s};
    btn_act_ = {w - 144.0f * s, h - 252.0f * s, 114.0f * s, 96.0f * s};
    btn_sprint_ = {w - 256.0f * s, h - 108.0f * s, 104.0f * s, 58.0f * s};
    btn_crouch_ = {w - 256.0f * s, h - 178.0f * s, 104.0f * s, 54.0f * s};

    // Top-right controls.
    btn_menu_ = {w - 98.0f * s, 16.0f * s, 82.0f * s, 40.0f * s};
    btn_settings_ = {w - 186.0f * s, 16.0f * s, 78.0f * s, 40.0f * s};
    btn_save_ = {w - 282.0f * s, 16.0f * s, 86.0f * s, 40.0f * s};
    btn_cam_ = {w - 364.0f * s, 16.0f * s, 72.0f * s, 40.0f * s};

    // Settings modal.
    float cw = 500.0f * s;
    float cx = w * 0.5f - cw * 0.5f;
    float cy = h * 0.5f - 185.0f * s;
    float bw3 = (cw - 64.0f * s) / 3.0f;
    btn_q_low_ = {cx + 22.0f * s, cy + 114.0f * s, bw3, 44.0f * s};
    btn_q_bal_ = {cx + 32.0f * s + bw3, cy + 114.0f * s, bw3, 44.0f * s};
    btn_q_high_ = {cx + 42.0f * s + bw3 * 2.0f, cy + 114.0f * s, bw3, 44.0f * s};

    float bw4 = (cw - 74.0f * s) / 4.0f;
    btn_t_auto_ = {cx + 22.0f * s, cy + 206.0f * s, bw4, 44.0f * s};
    btn_t_noon_ = {cx + 32.0f * s + bw4, cy + 206.0f * s, bw4, 44.0f * s};
    btn_t_sunset_ = {cx + 42.0f * s + bw4 * 2.0f, cy + 206.0f * s, bw4, 44.0f * s};
    btn_t_night_ = {cx + 52.0f * s + bw4 * 3.0f, cy + 206.0f * s, bw4, 44.0f * s};
    btn_close_settings_ = {cx + 22.0f * s, cy + 286.0f * s, cw - 44.0f * s, 48.0f * s};
}

void InfiniteRealmsEngine::set_save_dir(const std::string& dir) {
    if (dir.empty()) return;
    save_path_ = dir + "/slot0_v3.irsv";
}

bool InfiniteRealmsEngine::has_save_file() const {
    if (save_path_.empty()) return false;
    std::ifstream f(save_path_, std::ios::binary);
    if (f.good()) return true;
    std::ifstream fb(save_path_ + ".bak", std::ios::binary);
    return fb.good();
}

bool InfiniteRealmsEngine::save_game() {
    if (save_path_.empty()) return false;
    IrSaveRecordV3 rec{};
    rec.world_seed = kWorldSeed;
    rec.slot_id = 0;
    rec.pos_x = player_pos_.x;
    rec.pos_y = player_pos_.y;
    rec.pos_z = player_pos_.z;
    rec.health = health_;
    rec.stamina = stamina_;
    rec.playtime_sec = playtime_sec_;
    rec.oxygen = oxygen_;
    rec.temperature_c = 19.5f;
    rec.body_id = 1;
    rec.flags = 0;
    rec.mission_stage = mission_stage_;
    rec.mission_briefed = mission_briefed_;
    rec.scanned_mask = scanned_mask_;
    rec.repaired_mask = repaired_mask_;
    rec.transmitted = transmitted_;
    rec.collected_mask = collected_mask_;
    rec.xp = xp_;
    rec.alloy_plates = alloy_plates_;
    rec.crystal_shards = crystal_shards_;
    rec.iron_ore = iron_ore_;
    rec.day_time_norm = day_time_;
    rec.quality_level = static_cast<uint32_t>(quality_);
    rec.cam_first_person = first_person_ ? 1u : 0u;

    IrStatus rc = ir_save_write_v3(save_path_.c_str(), &rec);
    if (rc == IR_STATUS_OK) {
        IR_LOGI("SAVE_V3 OK path=%s stage=%u xp=%u crystal=%u",
                save_path_.c_str(), mission_stage_, xp_, crystal_shards_);
        return true;
    }
    IR_LOGE("SAVE_V3 FAIL rc=%d path=%s", rc, save_path_.c_str());
    return false;
}

bool InfiniteRealmsEngine::load_game() {
    if (save_path_.empty()) return false;
    IrSaveRecordV3 rec{};
    int32_t used_bak = 0;
    IrStatus rc = ir_save_read_v3(save_path_.c_str(), &rec, &used_bak);
    if (rc != IR_STATUS_OK) {
        return false;
    }
    player_pos_ = {rec.pos_x, std::max(rec.pos_y, sample_terrain_height(rec.pos_x, rec.pos_z)), rec.pos_z};
    health_ = rec.health;
    stamina_ = rec.stamina;
    playtime_sec_ = rec.playtime_sec;
    oxygen_ = rec.oxygen;
    mission_briefed_ = rec.mission_briefed;
    scanned_mask_ = rec.scanned_mask;
    repaired_mask_ = rec.repaired_mask;
    transmitted_ = rec.transmitted;
    collected_mask_ = rec.collected_mask;
    xp_ = rec.xp;
    alloy_plates_ = rec.alloy_plates;
    crystal_shards_ = rec.crystal_shards;
    iron_ore_ = rec.iron_ore;
    day_time_ = rec.day_time_norm;
    quality_ = std::clamp(static_cast<int>(rec.quality_level), 0, 2);
    first_person_ = rec.cam_first_person != 0;
    mission_reward_granted_ = (transmitted_ != 0);
    backup_recovered_ = (used_bak != 0);
    refresh_mission_state();

    if (backup_recovered_) {
        show_toast("RECOVERED FROM BACKUP", 4.5f);
    } else {
        show_toast("SAVE LOADED", 2.4f);
    }
    IR_LOGI("LOAD_V3 OK bak=%d stage=%u xp=%u crystal=%u pos=(%.2f,%.2f)",
            used_bak, mission_stage_, xp_, crystal_shards_, player_pos_.x, player_pos_.z);
    return true;
}

bool InfiniteRealmsEngine::consume_haptic_event() {
    bool v = haptic_queued_;
    haptic_queued_ = false;
    return v;
}

void InfiniteRealmsEngine::show_toast(const std::string& msg, float duration) {
    toast_text_ = msg;
    toast_timer_ = duration;
}

void InfiniteRealmsEngine::set_time_mode(int m) {
    time_mode_ = std::clamp(m, 0, 3);
    if (time_mode_ == 1) day_time_ = 0.24f;      // bright noon
    else if (time_mode_ == 2) day_time_ = 0.49f; // golden sunset
    else if (time_mode_ == 3) day_time_ = 0.78f; // starry night
}

void InfiniteRealmsEngine::teleport_player(float x, float z) {
    player_pos_ = {x, sample_terrain_height(x, z), z};
    player_vel_y_ = 0.0f;
    grounded_ = true;
}

void InfiniteRealmsEngine::refresh_mission_state() {
    IrMissionStatus ms = ir_mission_eval_silent_relay(
        mission_briefed_ ? 1 : 0, scanned_mask_, repaired_mask_, transmitted_ ? 1 : 0);
    mission_stage_ = ms.stage;
    if (ms.complete && !mission_reward_granted_) {
        mission_reward_granted_ = true;
        xp_ += ms.xp_reward;
        alloy_plates_ += ms.alloy_reward;
    }
}

void InfiniteRealmsEngine::start_new_game() {
    player_pos_ = {0.0f, sample_terrain_height(0.0f, 18.0f), 18.0f};
    player_vel_y_ = 0.0f;
    player_yaw_ = 0.0f;
    cam_yaw_ = 0.0f;
    cam_pitch_ = 0.22f;
    health_ = 100.0f;
    stamina_ = 100.0f;
    oxygen_ = 100.0f;
    playtime_sec_ = 0.0f;
    mission_briefed_ = 0;
    scanned_mask_ = 0;
    repaired_mask_ = 0;
    transmitted_ = 0;
    collected_mask_ = 0;
    xp_ = 0;
    alloy_plates_ = 0;
    crystal_shards_ = 0;
    iron_ore_ = 0;
    mission_reward_granted_ = false;
    backup_recovered_ = false;
    first_person_ = false;
    refresh_mission_state();
    mode_ = ScreenMode::World;
    settings_open_ = false;
    show_toast("TALK TO MIRA NEAR SHUTTLE", 4.0f);
}

void InfiniteRealmsEngine::enter_world(bool continue_save) {
    if (continue_save && load_game()) {
        mode_ = ScreenMode::World;
        settings_open_ = false;
        return;
    }
    mode_ = ScreenMode::World;
    settings_open_ = false;
}

InteractTarget InfiniteRealmsEngine::find_interact_target() const {
    InteractTarget best{};
    auto consider = [&](InteractKind k, int idx, Vec3 p, const char* label) {
        float d = ir_c_dist_xz(player_pos_.x, player_pos_.z, p.x, p.z);
        if (d < kInteractRange && d < best.dist) {
            best = {k, idx, d, label};
        }
    };

    if (!mission_briefed_) {
        consider(InteractKind::TalkMira, 0, mira_pos(), "TALK");
    } else if (mission_stage_ == 1) {
        for (int i = 0; i < 3; ++i) {
            if ((scanned_mask_ & (1u << i)) == 0) consider(InteractKind::ScanMarker, i, marker_pos(i), "SCAN");
        }
    } else if (mission_stage_ == 2) {
        for (int i = 0; i < 2; ++i) {
            if ((repaired_mask_ & (1u << i)) == 0) consider(InteractKind::RepairCore, i, core_pos(i), "REPAIR");
        }
    } else if (mission_stage_ == 3) {
        consider(InteractKind::TransmitDish, 0, relay_dish_pos(), "TX");
    }

    for (const auto& n : nodes_) {
        if ((collected_mask_ & (1u << n.index)) == 0) {
            consider(n.is_crystal ? InteractKind::HarvestCrystal : InteractKind::HarvestOre,
                     n.index, n.pos, "MINE");
        }
    }
    return best;
}

Vec3 InfiniteRealmsEngine::active_objective_pos() const {
    if (mission_stage_ == 0) return mira_pos();
    if (mission_stage_ == 1) {
        for (int i = 0; i < 3; ++i) if ((scanned_mask_ & (1u << i)) == 0) return marker_pos(i);
    }
    if (mission_stage_ == 2) {
        for (int i = 0; i < 2; ++i) if ((repaired_mask_ & (1u << i)) == 0) return core_pos(i);
    }
    return relay_dish_pos();
}

bool InfiniteRealmsEngine::trigger_interact() {
    InteractTarget t = find_interact_target();
    if (t.kind == InteractKind::None) return false;
    haptic_queued_ = true;

    if (t.kind == InteractKind::TalkMira) {
        mission_briefed_ = 1;
        refresh_mission_state();
        show_toast("MIRA: SCAN 3 BEACONS", 3.8f);
        save_game();
        return true;
    }
    if (t.kind == InteractKind::ScanMarker) {
        scanned_mask_ |= (1u << t.index);
        xp_ += 20;
        refresh_mission_state();
        int cnt = ((scanned_mask_ & 1) ? 1 : 0) + ((scanned_mask_ & 2) ? 1 : 0) + ((scanned_mask_ & 4) ? 1 : 0);
        if (cnt == 3) show_toast("ALL SCANNED: REPAIR 2 CORES", 3.8f);
        else show_toast("BEACON SCANNED " + std::to_string(cnt) + "/3", 3.0f);
        save_game();
        return true;
    }
    if (t.kind == InteractKind::RepairCore) {
        repaired_mask_ |= (1u << t.index);
        xp_ += 30;
        refresh_mission_state();
        int cnt = ((repaired_mask_ & 1) ? 1 : 0) + ((repaired_mask_ & 2) ? 1 : 0);
        if (cnt == 2) show_toast("CORES ONLINE: TRANSMIT DISH", 3.8f);
        else show_toast("CORE REPAIRED " + std::to_string(cnt) + "/2", 3.0f);
        save_game();
        return true;
    }
    if (t.kind == InteractKind::TransmitDish) {
        transmitted_ = 1;
        refresh_mission_state();
        show_toast("MISSION COMPLETE +250 XP", 5.5f);
        save_game();
        return true;
    }
    if (t.kind == InteractKind::HarvestCrystal) {
        collected_mask_ |= (1u << t.index);
        crystal_shards_ += 1;
        xp_ += 10;
        show_toast("CRYSTAL SHARD +1", 2.5f);
        save_game();
        return true;
    }
    if (t.kind == InteractKind::HarvestOre) {
        collected_mask_ |= (1u << t.index);
        iron_ore_ += 2;
        xp_ += 10;
        show_toast("IRON ORE +2", 2.5f);
        save_game();
        return true;
    }
    return false;
}

void InfiniteRealmsEngine::set_virtual_joystick(float nx, float ny) {
    IrJoystickOutput jo = ir_c_eval_joystick(nx, ny, 1.0f, 0.08f);
    joy_out_x_ = jo.x;
    joy_out_y_ = jo.y;
    joy_mag_ = jo.magnitude;
}

void InfiniteRealmsEngine::on_pointer_down(int pointer_id, float x, float y) {
    if (settings_open_) {
        if (btn_q_low_.contains(x, y)) quality_ = 0;
        else if (btn_q_bal_.contains(x, y)) quality_ = 1;
        else if (btn_q_high_.contains(x, y)) quality_ = 2;
        else if (btn_t_auto_.contains(x, y)) set_time_mode(0);
        else if (btn_t_noon_.contains(x, y)) set_time_mode(1);
        else if (btn_t_sunset_.contains(x, y)) set_time_mode(2);
        else if (btn_t_night_.contains(x, y)) set_time_mode(3);
        else if (btn_close_settings_.contains(x, y)) { settings_open_ = false; save_game(); }
        return;
    }

    if (mode_ == ScreenMode::StartScreen) {
        if (btn_play_.contains(x, y)) { start_new_game(); return; }
        if (btn_continue_.contains(x, y) && has_save_file()) { enter_world(true); return; }
        if (btn_start_settings_.contains(x, y)) { settings_open_ = true; return; }
        return;
    }

    if (btn_jump_.contains(x, y)) { trigger_jump(); return; }
    if (btn_act_.contains(x, y)) {
        if (trigger_interact()) return;
    }
    if (btn_sprint_.contains(x, y)) { sprint_toggle_ = !sprint_toggle_; return; }
    if (btn_crouch_.contains(x, y)) { crouch_toggle_ = !crouch_toggle_; return; }
    if (btn_cam_.contains(x, y)) { toggle_camera(); return; }
    if (btn_save_.contains(x, y)) {
        if (save_game()) show_toast("GAME SAVED (V3)", 2.6f);
        else show_toast("SAVE UNAVAILABLE", 2.6f);
        return;
    }
    if (btn_settings_.contains(x, y)) { settings_open_ = true; return; }
    if (btn_menu_.contains(x, y)) { save_game(); mode_ = ScreenMode::StartScreen; return; }

    float jdx = x - joy_cx_;
    float jdy = y - joy_cy_;
    if (joy_pointer_ < 0 && (std::sqrt(jdx * jdx + jdy * jdy) <= joy_radius_ * 1.45f ||
                             (x < width_ * 0.42f && y > height_ * 0.40f))) {
        joy_pointer_ = pointer_id;
        IrJoystickOutput jo = ir_c_eval_joystick(jdx, jdy, joy_radius_, 0.08f);
        joy_out_x_ = jo.x;
        joy_out_y_ = jo.y;
        joy_mag_ = jo.magnitude;
        return;
    }

    if (look_pointer_ < 0) {
        look_pointer_ = pointer_id;
        last_look_x_ = x;
        last_look_y_ = y;
    }
}

void InfiniteRealmsEngine::on_pointer_move(int pointer_id, float x, float y) {
    if (pointer_id == joy_pointer_) {
        IrJoystickOutput jo = ir_c_eval_joystick(x - joy_cx_, y - joy_cy_, joy_radius_, 0.08f);
        joy_out_x_ = jo.x;
        joy_out_y_ = jo.y;
        joy_mag_ = jo.magnitude;
    } else if (pointer_id == look_pointer_) {
        float dx = x - last_look_x_;
        float dy = y - last_look_y_;
        last_look_x_ = x;
        last_look_y_ = y;
        cam_yaw_ -= dx * look_sens_;
        cam_pitch_ = std::clamp(cam_pitch_ + dy * look_sens_, -0.35f, 1.05f);
    }
}

void InfiniteRealmsEngine::on_pointer_up(int pointer_id, float, float) {
    if (pointer_id == joy_pointer_) {
        joy_pointer_ = -1;
        joy_out_x_ = 0.0f;
        joy_out_y_ = 0.0f;
        joy_mag_ = 0.0f;
    }
    if (pointer_id == look_pointer_) look_pointer_ = -1;
}

void InfiniteRealmsEngine::set_key_state(float move_x, float move_y, bool sprint, bool crouch, bool jump) {
    key_move_x_ = move_x;
    key_move_y_ = move_y;
    key_sprint_ = sprint;
    key_crouch_ = crouch;
    if (jump) trigger_jump();
}

void InfiniteRealmsEngine::toggle_camera() { first_person_ = !first_person_; }
void InfiniteRealmsEngine::toggle_settings() { settings_open_ = !settings_open_; }

EnvLighting InfiniteRealmsEngine::compute_lighting() const {
    float sx = 0.48f, sy = 0.42f, sz = -0.77f;
    ir_day_sun_dir(day_time_, &sx, &sy, &sz);
    Vec3 sun_dir = normalize({sx, sy, sz});

    float day = ir_c_smoothstep(-0.18f, 0.28f, sun_dir.y);
    float sunset = ir_c_smoothstep(0.32f, 0.02f, std::fabs(sun_dir.y - 0.04f)) *
                   ir_c_smoothstep(-0.22f, 0.0f, sun_dir.y);
    float night = 1.0f - ir_c_smoothstep(-0.20f, 0.14f, sun_dir.y);

    Vec3 sun_col = lerp3({0.20f, 0.28f, 0.48f}, {1.05f, 0.96f, 0.85f}, day);
    sun_col = lerp3(sun_col, {1.25f, 0.56f, 0.26f}, sunset * 0.85f);

    Vec3 hemi_sky = lerp3({0.07f, 0.12f, 0.24f}, {0.46f, 0.60f, 0.80f}, day);
    hemi_sky = lerp3(hemi_sky, {0.65f, 0.42f, 0.48f}, sunset * 0.45f);

    Vec3 hemi_gnd = lerp3({0.03f, 0.04f, 0.08f}, {0.20f, 0.22f, 0.18f}, day);
    Vec3 fog_col = lerp3({0.05f, 0.09f, 0.18f}, {0.68f, 0.80f, 0.93f}, day);
    fog_col = lerp3(fog_col, {0.82f, 0.46f, 0.30f}, sunset * 0.65f);

    float fog_dens = quality_ == 0 ? 0.0085f : (quality_ == 1 ? 0.0062f : 0.0046f);
    return {sun_dir, sun_col, hemi_sky, hemi_gnd, fog_col, fog_dens, night};
}

void InfiniteRealmsEngine::step(float raw_dt) {
    float dt = ir_c_clamp_dt(raw_dt);
    time_ += dt;
    if (toast_timer_ > 0.0f) {
        toast_timer_ = std::max(0.0f, toast_timer_ - dt);
        if (toast_timer_ == 0.0f) toast_text_.clear();
    }
    if (raw_dt > 0.0001f) fps_ = fps_ * 0.9f + (1.0f / raw_dt) * 0.1f;

    if (time_mode_ == 0) {
        day_time_ = std::fmod(day_time_ + dt * 0.0045f, 1.0f);
    }

    if (mode_ != ScreenMode::World || settings_open_) return;
    playtime_sec_ += dt;

    float mx = joy_out_x_ + key_move_x_;
    float my = joy_out_y_ + key_move_y_;
    float mlen = std::sqrt(mx * mx + my * my);
    if (mlen > 1.0f) { mx /= mlen; my /= mlen; mlen = 1.0f; }

    bool want_sprint = key_sprint_ || sprint_toggle_;
    bool want_crouch = key_crouch_ || crouch_toggle_;
    bool want_jump = jump_queued_;
    jump_queued_ = false;
    bool in_water = player_pos_.y < kWaterLevel + 0.15f;

    IrMoveInput in{};
    in.move_magnitude = mlen;
    in.sprint = want_sprint ? 1 : 0;
    in.crouch = want_crouch ? 1 : 0;
    in.jump = want_jump ? 1 : 0;
    in.grounded = grounded_ ? 1 : 0;
    in.in_water = in_water ? 1 : 0;
    in.on_ladder = 0;
    in.vertical_vel = player_vel_y_;
    in.dt = dt;

    IrMoveOutput out = ir_move_step(move_state_, stamina_, in);
    move_state_ = out.state;
    stamina_ = out.stamina;

    if (out.jump_impulse > 0.0f) {
        player_vel_y_ = out.jump_impulse;
        grounded_ = false;
    }

    if (mlen > 0.03f) {
        float sy = std::sin(cam_yaw_), cy = std::cos(cam_yaw_);
        float wx = mx * cy + my * sy;
        float wz = -mx * sy + my * cy;
        player_pos_.x = std::clamp(player_pos_.x + wx * out.speed_m_s * dt, -145.0f, 145.0f);
        player_pos_.z = std::clamp(player_pos_.z + wz * out.speed_m_s * dt, -145.0f, 145.0f);
        float target_yaw = std::atan2(-wx, -wz);
        player_yaw_ = ir_c_lerp_angle(player_yaw_, target_yaw, std::min(1.0f, dt * 12.0f));
    }

    player_vel_y_ -= 9.4f * dt;
    player_pos_.y += player_vel_y_ * dt;
    float ground_y = sample_terrain_height(player_pos_.x, player_pos_.z);
    if (player_pos_.y <= ground_y) {
        player_pos_.y = ground_y;
        player_vel_y_ = 0.0f;
        grounded_ = true;
    } else {
        grounded_ = false;
    }

    if (move_state_ == 1 || move_state_ == 2 || move_state_ == 6) {
        anim_phase_ += dt * (move_state_ == 2 ? 12.5f : 7.8f);
    }
}

void InfiniteRealmsEngine::draw_mesh(const MeshHandle& mesh, const Mat4& model, const Mat4& vp,
                                     Vec3 albedo, Vec3 emissive, float roughness,
                                     const EnvLighting& env, Vec3 cam_pos, float alpha) {
    Mat4 mvp = vp * model;
    glUniformMatrix4fv(lit_loc_.mvp, 1, GL_FALSE, mvp.m);
    glUniformMatrix4fv(lit_loc_.model, 1, GL_FALSE, model.m);
    glUniform3f(lit_loc_.albedo, albedo.x, albedo.y, albedo.z);
    glUniform3f(lit_loc_.emissive, emissive.x, emissive.y, emissive.z);
    glUniform1f(lit_loc_.roughness, roughness);
    glUniform1f(lit_loc_.alpha, alpha);
    glUniform3f(lit_loc_.sun_dir, env.sun_dir.x, env.sun_dir.y, env.sun_dir.z);
    glUniform3f(lit_loc_.sun_color, env.sun_color.x, env.sun_color.y, env.sun_color.z);
    glUniform3f(lit_loc_.hemi_sky, env.hemi_sky.x, env.hemi_sky.y, env.hemi_sky.z);
    glUniform3f(lit_loc_.hemi_ground, env.hemi_ground.x, env.hemi_ground.y, env.hemi_ground.z);
    glUniform3f(lit_loc_.cam_pos, cam_pos.x, cam_pos.y, cam_pos.z);
    glUniform3f(lit_loc_.fog_color, env.fog_color.x, env.fog_color.y, env.fog_color.z);
    glUniform1f(lit_loc_.fog_density, env.fog_density);
    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, nullptr);
}

void InfiniteRealmsEngine::render_kite_shuttle(const Mat4& vp, const EnvLighting& env, Vec3 cam_pos) {
    Vec3 sp = shuttle_pos();
    Mat4 pad = Mat4::translate(sp.x, sp.y + 0.12f, sp.z);
    // Octagonal/box concrete landing deck + cyan trim stripes + 4 glowing corner lights
    draw_mesh(mesh_cyl_, pad * Mat4::scale(7.6f, 0.24f, 7.6f), vp, {0.26f, 0.29f, 0.34f}, {0,0,0}, 0.78f, env, cam_pos);
    draw_mesh(mesh_cyl_, pad * Mat4::translate(0, 0.25f, 0) * Mat4::scale(5.2f, 0.04f, 5.2f), vp, {0.36f, 0.40f, 0.46f}, {0,0,0}, 0.65f, env, cam_pos);
    float pulse = 0.65f + 0.35f * std::sin(time_ * 3.0f);
    for (int i = 0; i < 4; ++i) {
        float a = (static_cast<float>(i) + 0.5f) * 1.570796f;
        draw_mesh(mesh_sphere_, pad * Mat4::translate(std::cos(a) * 3.4f, 0.42f, std::sin(a) * 3.4f) * Mat4::scale(0.32f, 0.32f, 0.32f),
                  vp, {1.0f, 0.62f, 0.18f}, {1.0f * pulse, 0.52f * pulse, 0.12f * pulse}, 0.2f, env, cam_pos);
    }

    // Sleek Kite shuttle body
    Mat4 sroot = pad * Mat4::translate(0.0f, 1.35f, 0.0f) * Mat4::rotate_y(0.45f);
    Vec3 hull = {0.84f, 0.88f, 0.94f};
    Vec3 accent = {0.16f, 0.38f, 0.68f};
    Vec3 dark = {0.16f, 0.19f, 0.24f};
    // Fuselage + nose
    draw_mesh(mesh_cube_, sroot * Mat4::scale(2.1f, 1.15f, 4.4f), vp, hull, {0,0,0}, 0.30f, env, cam_pos);
    draw_mesh(mesh_cone_, sroot * Mat4::translate(0.0f, 0.0f, -2.2f) * Mat4::rotate_x(-kPi * 0.5f) * Mat4::scale(2.0f, 2.2f, 1.15f),
              vp, accent, {0,0,0}, 0.26f, env, cam_pos);
    // Cockpit canopy glass
    draw_mesh(mesh_sphere_, sroot * Mat4::translate(0.0f, 0.52f, -1.05f) * Mat4::scale(1.45f, 0.72f, 1.85f),
              vp, {0.10f, 0.45f, 0.68f}, {0.04f, 0.28f, 0.48f}, 0.08f, env, cam_pos);
    // Swept delta wings + vertical tail fin
    draw_mesh(mesh_cube_, sroot * Mat4::translate(0.0f, -0.10f, 0.45f) * Mat4::scale(6.2f, 0.18f, 2.2f), vp, hull, {0,0,0}, 0.34f, env, cam_pos);
    draw_mesh(mesh_cube_, sroot * Mat4::translate(-2.7f, -0.10f, 0.75f) * Mat4::scale(1.1f, 0.22f, 1.6f), vp, accent, {0,0,0}, 0.32f, env, cam_pos);
    draw_mesh(mesh_cube_, sroot * Mat4::translate(2.7f, -0.10f, 0.75f) * Mat4::scale(1.1f, 0.22f, 1.6f), vp, accent, {0,0,0}, 0.32f, env, cam_pos);
    draw_mesh(mesh_cube_, sroot * Mat4::translate(0.0f, 1.05f, 1.65f) * Mat4::scale(0.20f, 1.55f, 1.35f), vp, accent, {0,0,0}, 0.30f, env, cam_pos);
    // Dual ion engine pods + cyan thruster glow
    for (int side = -1; side <= 1; side += 2) {
        float sx = static_cast<float>(side) * 1.45f;
        draw_mesh(mesh_cyl_, sroot * Mat4::translate(sx, 0.0f, 1.3f) * Mat4::rotate_x(kPi * 0.5f) * Mat4::scale(0.72f, 1.45f, 0.72f),
                  vp, dark, {0,0,0}, 0.35f, env, cam_pos);
        draw_mesh(mesh_sphere_, sroot * Mat4::translate(sx, 0.0f, 2.76f) * Mat4::scale(0.56f, 0.56f, 0.28f),
                  vp, {0.25f, 0.88f, 1.0f}, {0.18f * pulse, 0.82f * pulse, 1.35f * pulse}, 0.1f, env, cam_pos);
        // Landing struts
        draw_mesh(mesh_cube_, sroot * Mat4::translate(sx * 0.9f, -0.78f, -0.7f) * Mat4::scale(0.22f, 0.95f, 0.22f), vp, dark, {0,0,0}, 0.5f, env, cam_pos);
        draw_mesh(mesh_cube_, sroot * Mat4::translate(sx * 0.9f, -0.78f, 1.0f) * Mat4::scale(0.22f, 0.95f, 0.22f), vp, dark, {0,0,0}, 0.5f, env, cam_pos);
    }
}

void InfiniteRealmsEngine::render_relay_station(const Mat4& vp, const EnvLighting& env, Vec3 cam_pos) {
    Vec3 rp = relay_dish_pos();
    Mat4 base = Mat4::translate(rp.x, rp.y, rp.z);
    // Concrete plinth & tower lattice
    draw_mesh(mesh_cyl_, base * Mat4::scale(10.5f, 0.45f, 10.5f), vp, {0.30f, 0.33f, 0.38f}, {0,0,0}, 0.82f, env, cam_pos);
    draw_mesh(mesh_cyl_, base * Mat4::translate(0.0f, 0.45f, 0.0f) * Mat4::scale(1.6f, 6.4f, 1.6f), vp, {0.68f, 0.74f, 0.82f}, {0,0,0}, 0.38f, env, cam_pos);
    for (int i = 0; i < 4; ++i) {
        float a = static_cast<float>(i) * 1.570796f + 0.785f;
        draw_mesh(mesh_cube_, base * Mat4::translate(std::cos(a) * 1.9f, 2.2f, std::sin(a) * 1.9f) * Mat4::rotate_y(-a) * Mat4::rotate_x(0.32f) * Mat4::scale(0.35f, 4.6f, 0.35f),
                  vp, {0.42f, 0.46f, 0.52f}, {0,0,0}, 0.45f, env, cam_pos);
    }

    // Giant rotating parabolic dish
    float spin = (transmitted_ ? time_ * 0.65f : time_ * 0.10f);
    Mat4 dish = base * Mat4::translate(0.0f, 7.2f, 0.0f) * Mat4::rotate_y(spin) * Mat4::rotate_x(-0.55f);
    draw_mesh(mesh_cyl_, dish * Mat4::scale(5.8f, 0.42f, 5.8f), vp, {0.86f, 0.90f, 0.95f}, {0,0,0}, 0.25f, env, cam_pos);
    draw_mesh(mesh_cyl_, dish * Mat4::translate(0.0f, 0.42f, 0.0f) * Mat4::scale(0.28f, 2.6f, 0.28f), vp, {0.26f, 0.30f, 0.36f}, {0,0,0}, 0.4f, env, cam_pos);
    float pulse = 0.7f + 0.3f * std::sin(time_ * 4.2f);
    Vec3 dish_em = transmitted_ ? Vec3{0.18f * pulse, 1.05f * pulse, 1.45f * pulse}
                                : (mission_stage_ == 3 ? Vec3{0.95f * pulse, 0.78f * pulse, 0.12f * pulse}
                                                       : Vec3{0.55f * pulse, 0.15f * pulse, 0.10f * pulse});
    draw_mesh(mesh_sphere_, dish * Mat4::translate(0.0f, 3.0f, 0.0f) * Mat4::scale(0.95f, 0.95f, 0.95f),
              vp, {0.9f, 0.95f, 1.0f}, dish_em, 0.15f, env, cam_pos);

    // 2 repairable relay core generators
    for (int i = 0; i < 2; ++i) {
        Vec3 cp = core_pos(i);
        bool repaired = (repaired_mask_ & (1u << i)) != 0;
        Mat4 cm = Mat4::translate(cp.x, cp.y, cp.z);
        draw_mesh(mesh_cube_, cm * Mat4::translate(0.0f, 0.95f, 0.0f) * Mat4::scale(1.6f, 1.9f, 1.6f),
                  vp, {0.28f, 0.32f, 0.38f}, {0,0,0}, 0.45f, env, cam_pos);
        Vec3 col = repaired ? Vec3{0.18f, 0.95f, 0.56f} : Vec3{1.0f, 0.48f, 0.10f};
        Vec3 em = repaired ? Vec3{0.10f, 0.85f * pulse, 0.45f * pulse} : Vec3{0.95f * pulse, 0.35f * pulse, 0.05f};
        draw_mesh(mesh_octa_, cm * Mat4::translate(0.0f, 2.55f + 0.18f * std::sin(time_ * 3.0f + i), 0.0f) * Mat4::rotate_y(time_ * 1.4f) * Mat4::scale(0.9f, 0.9f, 0.9f),
                  vp, col, em, 0.15f, env, cam_pos);
    }
}

void InfiniteRealmsEngine::render_mira_npc(const Mat4& vp, const EnvLighting& env, Vec3 cam_pos) {
    Vec3 mp = mira_pos();
    Mat4 root = Mat4::translate(mp.x, mp.y, mp.z) * Mat4::rotate_y(0.45f);
    float wave = std::sin(time_ * 3.2f) * 0.25f;
    Vec3 jacket = {0.92f, 0.48f, 0.16f};
    Vec3 dark = {0.16f, 0.19f, 0.24f};
    Vec3 helmet = {0.88f, 0.92f, 0.96f};
    draw_mesh(mesh_cube_, root * Mat4::translate(-0.14f, 0.44f, 0.0f) * Mat4::scale(0.20f, 0.82f, 0.22f), vp, dark, {0,0,0}, 0.6f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(0.14f, 0.44f, 0.0f) * Mat4::scale(0.20f, 0.82f, 0.22f), vp, dark, {0,0,0}, 0.6f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(0.0f, 1.12f, 0.0f) * Mat4::scale(0.52f, 0.66f, 0.30f), vp, jacket, {0,0,0}, 0.42f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(-0.35f, 1.10f, 0.0f) * Mat4::scale(0.16f, 0.58f, 0.16f), vp, jacket, {0,0,0}, 0.42f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(0.35f, 1.32f, 0.0f) * Mat4::rotate_x(-2.4f + wave) * Mat4::scale(0.16f, 0.58f, 0.16f), vp, jacket, {0,0,0}, 0.42f, env, cam_pos);
    draw_mesh(mesh_sphere_, root * Mat4::translate(0.0f, 1.65f, 0.0f) * Mat4::scale(0.42f, 0.42f, 0.42f), vp, helmet, {0,0,0}, 0.22f, env, cam_pos);
    draw_mesh(mesh_sphere_, root * Mat4::translate(0.0f, 1.65f, 0.14f) * Mat4::scale(0.32f, 0.20f, 0.20f), vp, {0.10f, 0.72f, 0.96f}, {0.08f, 0.48f, 0.85f}, 0.1f, env, cam_pos);

    if (!mission_briefed_) {
        float bob = 2.45f + std::sin(time_ * 4.0f) * 0.14f;
        draw_mesh(mesh_octa_, root * Mat4::translate(0.0f, bob, 0.0f) * Mat4::rotate_y(time_ * 2.2f) * Mat4::scale(0.45f, 0.45f, 0.45f),
                  vp, {0.20f, 0.90f, 1.0f}, {0.18f, 0.95f, 1.3f}, 0.1f, env, cam_pos);
    }
}

void InfiniteRealmsEngine::render_character(const Mat4& vp, const EnvLighting& env, Vec3 cam_pos) {
    float crouch_scale = (move_state_ == 4 ? 0.72f : 1.0f);
    float swing = (move_state_ == 1 || move_state_ == 2) ? std::sin(anim_phase_) * 0.48f : 0.0f;
    float bob = (move_state_ == 1 || move_state_ == 2) ? std::fabs(std::cos(anim_phase_)) * 0.09f : std::sin(time_ * 2.2f) * 0.015f;
    Mat4 root = Mat4::translate(player_pos_.x, player_pos_.y + bob, player_pos_.z)
              * Mat4::rotate_y(player_yaw_) * Mat4::scale(1.0f, crouch_scale, 1.0f);

    Vec3 suit = {0.88f, 0.91f, 0.95f};
    Vec3 armor = {0.16f, 0.34f, 0.62f};
    Vec3 dark = {0.15f, 0.18f, 0.22f};
    draw_mesh(mesh_cube_, root * Mat4::translate(-0.15f, 0.45f, 0.0f) * Mat4::rotate_x(swing) * Mat4::scale(0.22f, 0.82f, 0.24f), vp, dark, {0,0,0}, 0.62f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(0.15f, 0.45f, 0.0f) * Mat4::rotate_x(-swing) * Mat4::scale(0.22f, 0.82f, 0.24f), vp, dark, {0,0,0}, 0.62f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(0.0f, 1.12f, 0.0f) * Mat4::scale(0.56f, 0.68f, 0.32f), vp, suit, {0,0,0}, 0.38f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(0.0f, 1.18f, -0.04f) * Mat4::scale(0.62f, 0.42f, 0.36f), vp, armor, {0,0,0}, 0.30f, env, cam_pos);
    // Shoulder pauldrons
    draw_mesh(mesh_sphere_, root * Mat4::translate(-0.37f, 1.35f, 0.0f) * Mat4::scale(0.28f, 0.22f, 0.28f), vp, armor, {0,0,0}, 0.28f, env, cam_pos);
    draw_mesh(mesh_sphere_, root * Mat4::translate(0.37f, 1.35f, 0.0f) * Mat4::scale(0.28f, 0.22f, 0.28f), vp, armor, {0,0,0}, 0.28f, env, cam_pos);
    // Jetpack + thruster flames when sprinting or airborne
    draw_mesh(mesh_cube_, root * Mat4::translate(0.0f, 1.18f, 0.26f) * Mat4::scale(0.44f, 0.54f, 0.22f), vp, dark, {0,0,0}, 0.38f, env, cam_pos);
    bool thrust = (move_state_ == 2 || move_state_ == 3 || !grounded_);
    Vec3 j_em = thrust ? Vec3{0.25f, 1.1f, 1.65f} : Vec3{0.10f, 0.60f, 0.95f};
    draw_mesh(mesh_sphere_, root * Mat4::translate(-0.12f, thrust ? 0.96f : 1.18f, 0.36f) * Mat4::scale(0.14f, thrust ? 0.34f : 0.14f, 0.14f), vp, {0.25f, 0.88f, 1.0f}, j_em, 0.12f, env, cam_pos);
    draw_mesh(mesh_sphere_, root * Mat4::translate(0.12f, thrust ? 0.96f : 1.18f, 0.36f) * Mat4::scale(0.14f, thrust ? 0.34f : 0.14f, 0.14f), vp, {0.25f, 0.88f, 1.0f}, j_em, 0.12f, env, cam_pos);
    // Arms
    draw_mesh(mesh_cube_, root * Mat4::translate(-0.38f, 1.08f, 0.0f) * Mat4::rotate_x(-swing * 0.8f) * Mat4::scale(0.18f, 0.60f, 0.18f), vp, suit, {0,0,0}, 0.42f, env, cam_pos);
    draw_mesh(mesh_cube_, root * Mat4::translate(0.38f, 1.08f, 0.0f) * Mat4::rotate_x(swing * 0.8f) * Mat4::scale(0.18f, 0.60f, 0.18f), vp, suit, {0,0,0}, 0.42f, env, cam_pos);
    // Helmet + glowing visor + headlamp at dusk/night
    draw_mesh(mesh_sphere_, root * Mat4::translate(0.0f, 1.66f, 0.0f) * Mat4::scale(0.45f, 0.45f, 0.45f), vp, suit, {0,0,0}, 0.22f, env, cam_pos);
    float visor_boost = 1.0f + env.night_factor * 0.9f;
    draw_mesh(mesh_sphere_, root * Mat4::translate(0.0f, 1.66f, -0.15f) * Mat4::scale(0.35f, 0.22f, 0.22f),
              vp, {0.10f, 0.72f, 0.96f}, {0.10f * visor_boost, 0.56f * visor_boost, 1.0f * visor_boost}, 0.08f, env, cam_pos);
}

void InfiniteRealmsEngine::draw_hud_rect(float x, float y, float w, float h,
                                         float r, float g, float b, float a,
                                         float br, float bg, float bb, float ba,
                                         float radius, float bw, int mode) {
    glUseProgram(prog_hud_);
    glUniform2f(hud_loc_.screen, static_cast<float>(width_), static_cast<float>(height_));
    glUniform4f(hud_loc_.rect, x, y, w, h);
    glUniform4f(hud_loc_.color, r, g, b, a);
    glUniform4f(hud_loc_.border_color, br, bg, bb, ba);
    glUniform1f(hud_loc_.radius, radius);
    glUniform1f(hud_loc_.border_width, bw);
    glUniform1i(hud_loc_.mode, mode);
    glBindVertexArray(hud_vao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void InfiniteRealmsEngine::draw_text(const char* text, float x, float y, float scale,
                                     float r, float g, float b, float a) {
    float cx = x;
    for (const char* p = text; *p; ++p) {
        if (*p == ' ') { cx += 4.0f * scale; continue; }
        const uint8_t* col = ir::font::lookup(*p);
        for (int c = 0; c < 5; ++c) {
            uint8_t bits = col[c];
            for (int row = 0; row < 7; ++row) {
                if (bits & (1 << row)) {
                    draw_hud_rect(cx + c * scale, y + row * scale, scale * 0.96f, scale * 0.96f,
                                  r, g, b, a, r, g, b, a, 0.0f, 0.0f, 0);
                }
            }
        }
        cx += 6.0f * scale;
    }
}

void InfiniteRealmsEngine::draw_text_centered(const char* text, float cx, float cy, float scale,
                                              float r, float g, float b, float a) {
    float width = 0.0f;
    for (const char* p = text; *p; ++p) width += (*p == ' ') ? 4.0f * scale : 6.0f * scale;
    draw_text(text, cx - width * 0.5f, cy - 3.5f * scale, scale, r, g, b, a);
}

void InfiniteRealmsEngine::render() {
    if (!initialized_) return;
    glViewport(0, 0, width_, height_);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(0.10f, 0.16f, 0.28f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    EnvLighting env = compute_lighting();
    float aspect = static_cast<float>(width_) / static_cast<float>(height_ > 0 ? height_ : 1);
    Mat4 proj = Mat4::perspective(62.0f * kPi / 180.0f, aspect, 0.15f, 650.0f);

    Vec3 cam_pos, cam_target;
    if (mode_ == ScreenMode::StartScreen) {
        float orbit = time_ * 0.12f + 0.35f;
        cam_pos = {std::sin(orbit) * 26.0f - 2.0f, 12.5f, std::cos(orbit) * 22.0f + 12.0f};
        cam_target = {-2.5f, 4.0f, -20.0f};
    } else if (first_person_) {
        float eye_h = (move_state_ == 4 ? 1.1f : 1.72f);
        cam_pos = {player_pos_.x, player_pos_.y + eye_h, player_pos_.z};
        Vec3 fwd = {-std::sin(cam_yaw_) * std::cos(cam_pitch_), -std::sin(cam_pitch_), -std::cos(cam_yaw_) * std::cos(cam_pitch_)};
        cam_target = cam_pos + fwd * 10.0f;
    } else {
        float dist = 7.2f;
        Vec3 pivot = {player_pos_.x, player_pos_.y + 1.9f, player_pos_.z};
        cam_pos = {
            pivot.x + std::sin(cam_yaw_) * std::cos(cam_pitch_) * dist,
            pivot.y + std::sin(cam_pitch_) * dist,
            pivot.z + std::cos(cam_yaw_) * std::cos(cam_pitch_) * dist,
        };
        float terrain_under_cam = sample_terrain_height(cam_pos.x, cam_pos.z) + 0.85f;
        if (cam_pos.y < terrain_under_cam) cam_pos.y = terrain_under_cam;
        cam_target = pivot + Vec3{0.0f, 0.25f, 0.0f};
    }

    Mat4 view = Mat4::look_at(cam_pos, cam_target, {0.0f, 1.0f, 0.0f});
    Mat4 vp = proj * view;
    Mat4 inv_vp = Mat4::identity();
    invert(vp, inv_vp);

    // 1. Sky dome (stars, ringed gas giant Aegis, sun halo, drifting FBM clouds).
    glDepthMask(GL_FALSE);
    glUseProgram(prog_sky_);
    glUniformMatrix4fv(sky_loc_.inv_vp, 1, GL_FALSE, inv_vp.m);
    glUniform3f(sky_loc_.sun_dir, env.sun_dir.x, env.sun_dir.y, env.sun_dir.z);
    glUniform1f(sky_loc_.time, time_);
    glUniform1f(sky_loc_.cloud_amount, quality_ == 0 ? 0.35f : 0.92f);
    glBindVertexArray(sky_vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDepthMask(GL_TRUE);

    // 2. Terrain with cloud shadows & dynamic lighting.
    Mat4 id = Mat4::identity();
    glUseProgram(prog_terrain_);
    glUniformMatrix4fv(ter_loc_.mvp, 1, GL_FALSE, vp.m);
    glUniformMatrix4fv(ter_loc_.model, 1, GL_FALSE, id.m);
    glUniform3f(ter_loc_.sun_dir, env.sun_dir.x, env.sun_dir.y, env.sun_dir.z);
    glUniform3f(ter_loc_.sun_color, env.sun_color.x, env.sun_color.y, env.sun_color.z);
    glUniform3f(ter_loc_.hemi_sky, env.hemi_sky.x, env.hemi_sky.y, env.hemi_sky.z);
    glUniform3f(ter_loc_.hemi_ground, env.hemi_ground.x, env.hemi_ground.y, env.hemi_ground.z);
    glUniform3f(ter_loc_.cam_pos, cam_pos.x, cam_pos.y, cam_pos.z);
    glUniform3f(ter_loc_.fog_color, env.fog_color.x, env.fog_color.y, env.fog_color.z);
    glUniform1f(ter_loc_.fog_density, env.fog_density);
    glUniform1f(ter_loc_.water_level, kWaterLevel);
    glUniform1f(ter_loc_.time, time_);
    glBindVertexArray(mesh_terrain_.vao);
    glDrawElements(GL_TRIANGLES, mesh_terrain_.index_count, GL_UNSIGNED_INT, nullptr);

    // 3. Solid props, landmarks, NPC, resource nodes, explorer.
    glUseProgram(prog_lit_);
    for (const auto& pr : props_) {
        if (pr.kind == 0) {
            Mat4 m = Mat4::translate(pr.pos.x, pr.pos.y + pr.scale * 0.45f, pr.pos.z)
                   * Mat4::rotate_y(pr.yaw) * Mat4::scale(pr.scale * 1.9f, pr.scale * 1.15f, pr.scale * 1.55f);
            draw_mesh(mesh_sphere_, m, vp, {0.42f, 0.41f, 0.39f}, {0,0,0}, 0.88f, env, cam_pos);
        } else if (pr.kind == 1) {
            Mat4 m = Mat4::translate(pr.pos.x, pr.pos.y, pr.pos.z) * Mat4::scale(0.45f * pr.scale, 2.0f * pr.scale, 0.45f * pr.scale);
            draw_mesh(mesh_cyl_, m, vp, {0.32f, 0.21f, 0.13f}, {0,0,0}, 0.92f, env, cam_pos);
        } else if (pr.kind == 2) {
            draw_mesh(mesh_cone_, Mat4::translate(pr.pos.x, pr.pos.y, pr.pos.z) * Mat4::scale(3.4f * pr.scale, 3.2f * pr.scale, 3.4f * pr.scale),
                      vp, {0.10f, 0.34f, 0.22f}, {0,0,0}, 0.78f, env, cam_pos);
            draw_mesh(mesh_cone_, Mat4::translate(pr.pos.x, pr.pos.y + 1.55f * pr.scale, pr.pos.z) * Mat4::scale(2.5f * pr.scale, 2.7f * pr.scale, 2.5f * pr.scale),
                      vp, {0.14f, 0.43f, 0.26f}, {0,0,0}, 0.76f, env, cam_pos);
            draw_mesh(mesh_cone_, Mat4::translate(pr.pos.x, pr.pos.y + 2.85f * pr.scale, pr.pos.z) * Mat4::scale(1.65f * pr.scale, 2.2f * pr.scale, 1.65f * pr.scale),
                      vp, {0.20f, 0.50f, 0.30f}, {0,0,0}, 0.72f, env, cam_pos);
        } else if (pr.kind == 3) {
            draw_mesh(mesh_sphere_, Mat4::translate(pr.pos.x, pr.pos.y + 0.35f * pr.scale, pr.pos.z) * Mat4::scale(1.4f * pr.scale, 0.8f * pr.scale, 1.4f * pr.scale),
                      vp, {0.16f, 0.42f, 0.22f}, {0,0,0}, 0.85f, env, cam_pos);
        }
    }

    // Survey Marker Beacons (3 interactive Silent Relay objectives).
    float pulse = 0.70f + 0.30f * std::sin(time_ * 3.8f);
    for (int i = 0; i < 3; ++i) {
        Vec3 mp = marker_pos(i);
        bool done = (scanned_mask_ & (1u << i)) != 0;
        draw_mesh(mesh_cyl_, Mat4::translate(mp.x, mp.y, mp.z) * Mat4::scale(0.55f, 4.4f, 0.55f),
                  vp, {0.72f, 0.78f, 0.85f}, {0,0,0}, 0.32f, env, cam_pos);
        Vec3 col = done ? Vec3{0.20f, 0.92f, 0.56f} : Vec3{0.18f, 0.85f, 1.0f};
        Vec3 em = done ? Vec3{0.10f * pulse, 0.72f * pulse, 0.38f * pulse}
                       : Vec3{0.18f * pulse, 0.88f * pulse, 1.35f * pulse};
        draw_mesh(mesh_octa_, Mat4::translate(mp.x, mp.y + 5.1f + std::sin(time_ * 2.5f + i) * 0.22f, mp.z)
                              * Mat4::rotate_y(time_ * 1.8f + i) * Mat4::scale(0.95f, 0.95f, 0.95f),
                  vp, col, em, 0.15f, env, cam_pos);
    }

    // Harvestable Crystal Shards & Iron Ore outcrops.
    for (const auto& n : nodes_) {
        if ((collected_mask_ & (1u << n.index)) != 0) continue;
        if (n.is_crystal) {
            draw_mesh(mesh_octa_, Mat4::translate(n.pos.x, n.pos.y + 0.85f, n.pos.z) * Mat4::rotate_y(time_ * 1.2f + n.index) * Mat4::scale(0.75f, 1.25f, 0.75f),
                      vp, {0.22f, 0.88f, 1.0f}, {0.16f * pulse, 0.80f * pulse, 1.25f * pulse}, 0.12f, env, cam_pos);
        } else {
            draw_mesh(mesh_sphere_, Mat4::translate(n.pos.x, n.pos.y + 0.45f, n.pos.z) * Mat4::scale(1.35f, 0.95f, 1.25f),
                      vp, {0.50f, 0.38f, 0.30f}, {0.10f, 0.05f, 0.02f}, 0.55f, env, cam_pos);
        }
    }

    render_kite_shuttle(vp, env, cam_pos);
    render_relay_station(vp, env, cam_pos);
    render_mira_npc(vp, env, cam_pos);
    if (!(mode_ == ScreenMode::World && first_person_)) {
        render_character(vp, env, cam_pos);
    }

    // 4. Transparent pass: soft contact shadows, beacon sky-beams, motes, and water.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(prog_lit_);
    if (!(mode_ == ScreenMode::World && first_person_)) {
        float gy = sample_terrain_height(player_pos_.x, player_pos_.z);
        draw_mesh(mesh_disc_, Mat4::translate(player_pos_.x, gy + 0.05f, player_pos_.z) * Mat4::scale(1.35f, 1.0f, 1.35f),
                  vp, {0.02f, 0.03f, 0.05f}, {0,0,0}, 1.0f, env, cam_pos, 0.38f);
    }
    Vec3 mp0 = mira_pos();
    draw_mesh(mesh_disc_, Mat4::translate(mp0.x, mp0.y + 0.05f, mp0.z) * Mat4::scale(1.25f, 1.0f, 1.25f),
              vp, {0.02f, 0.03f, 0.05f}, {0,0,0}, 1.0f, env, cam_pos, 0.35f);
    // Vertical sky beams for un-scanned survey beacons
    glDepthMask(GL_FALSE);
    for (int i = 0; i < 3; ++i) {
        if ((scanned_mask_ & (1u << i)) != 0) continue;
        Vec3 mp = marker_pos(i);
        draw_mesh(mesh_cyl_, Mat4::translate(mp.x, mp.y + 5.2f, mp.z) * Mat4::scale(0.18f, 22.0f, 0.18f),
                  vp, {0.2f, 0.9f, 1.0f}, {0.2f, 0.95f, 1.4f}, 0.1f, env, cam_pos, 0.22f);
    }
    // Floating dust / firefly motes
    if (quality_ >= 1) {
        float mote_em = 0.45f + env.night_factor * 1.1f;
        for (size_t i = 0; i < motes_.size(); ++i) {
            const auto& m = motes_[i];
            float y = m.y + std::sin(time_ * 1.1f + static_cast<float>(i)) * 0.45f;
            float x = m.x + std::cos(time_ * 0.6f + static_cast<float>(i) * 1.7f) * 0.6f;
            draw_mesh(mesh_sphere_, Mat4::translate(x, y, m.z) * Mat4::scale(0.14f, 0.14f, 0.14f),
                      vp, {0.8f, 1.0f, 0.9f}, {0.4f * mote_em, 0.95f * mote_em, 0.72f * mote_em}, 0.2f, env, cam_pos, 0.62f);
        }
    }
    glDepthMask(GL_TRUE);

    glUseProgram(prog_water_);
    glUniformMatrix4fv(wat_loc_.mvp, 1, GL_FALSE, vp.m);
    glUniformMatrix4fv(wat_loc_.model, 1, GL_FALSE, id.m);
    glUniform3f(wat_loc_.sun_dir, env.sun_dir.x, env.sun_dir.y, env.sun_dir.z);
    glUniform3f(wat_loc_.sun_color, env.sun_color.x, env.sun_color.y, env.sun_color.z);
    glUniform3f(wat_loc_.hemi_sky, env.hemi_sky.x, env.hemi_sky.y, env.hemi_sky.z);
    glUniform3f(wat_loc_.cam_pos, cam_pos.x, cam_pos.y, cam_pos.z);
    glUniform3f(wat_loc_.fog_color, env.fog_color.x, env.fog_color.y, env.fog_color.z);
    glUniform1f(wat_loc_.fog_density, env.fog_density);
    glUniform1f(wat_loc_.time, time_);
    glBindVertexArray(mesh_water_.vao);
    glDrawElements(GL_TRIANGLES, mesh_water_.index_count, GL_UNSIGNED_INT, nullptr);

    // 5. Crisp SDF HUD overlay.
    glDisable(GL_DEPTH_TEST);
    float w = static_cast<float>(width_);
    float h = static_cast<float>(height_);
    float s = std::clamp(std::min(w / 1280.0f, h / 720.0f), 0.72f, 1.55f);

    if (mode_ == ScreenMode::StartScreen) {
        draw_hud_rect(0, 0, w, h, 0.02f, 0.04f, 0.10f, 0.34f, 0,0,0,0, 0, 0, 0);
        draw_hud_rect(w * 0.5f - 292.0f * s, h * 0.25f, 584.0f * s, 304.0f * s,
                      0.05f, 0.10f, 0.19f, 0.78f, 0.30f, 0.72f, 1.0f, 0.70f, 20.0f * s, 2.5f * s, 0);
        draw_text_centered("INFINITE REALMS", w * 0.5f, h * 0.36f, 5.2f * s, 0.94f, 0.98f, 1.0f, 1.0f);
        draw_text_centered("VARUNA-MINOR  |  SILENT RELAY", w * 0.5f, h * 0.45f, 2.1f * s, 0.56f, 0.84f, 1.0f, 0.95f);

        draw_hud_rect(btn_play_.x, btn_play_.y, btn_play_.w, btn_play_.h,
                      0.14f, 0.54f, 0.96f, 0.95f, 0.62f, 0.88f, 1.0f, 0.95f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("NEW GAME", btn_play_.x + btn_play_.w * 0.5f, btn_play_.y + btn_play_.h * 0.5f, 2.4f * s, 1,1,1,1);

        bool can_cont = has_save_file();
        draw_hud_rect(btn_continue_.x, btn_continue_.y, btn_continue_.w, btn_continue_.h,
                      can_cont ? 0.12f : 0.08f, can_cont ? 0.60f : 0.12f, can_cont ? 0.44f : 0.18f, can_cont ? 0.92f : 0.55f,
                      0.50f, 0.82f, 0.92f, can_cont ? 0.88f : 0.35f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("CONT", btn_continue_.x + btn_continue_.w * 0.5f, btn_continue_.y + btn_continue_.h * 0.5f, 2.2f * s, 1,1,1, can_cont ? 1.0f : 0.5f);

        draw_hud_rect(btn_start_settings_.x, btn_start_settings_.y, btn_start_settings_.w, btn_start_settings_.h,
                      0.10f, 0.17f, 0.28f, 0.90f, 0.45f, 0.70f, 0.95f, 0.70f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("SET", btn_start_settings_.x + btn_start_settings_.w * 0.5f, btn_start_settings_.y + btn_start_settings_.h * 0.5f, 2.2f * s, 0.92f, 0.96f, 1.0f, 1.0f);
    } else {
        // Draggable SDF Analog Joystick.
        float d = joy_radius_ * 2.0f;
        draw_hud_rect(joy_cx_ - joy_radius_, joy_cy_ - joy_radius_, d, d,
                      0.05f, 0.12f, 0.22f, 0.42f, 0.48f, 0.84f, 1.0f, 0.90f, joy_radius_, 3.5f * s, 1);
        draw_hud_rect(joy_cx_ - joy_radius_ * 0.60f, joy_cy_ - 1.5f * s, joy_radius_ * 1.20f, 3.0f * s, 0.6f, 0.85f, 1.0f, 0.24f, 0,0,0,0, 0, 0, 0);
        draw_hud_rect(joy_cx_ - 1.5f * s, joy_cy_ - joy_radius_ * 0.60f, 3.0f * s, joy_radius_ * 1.20f, 0.6f, 0.85f, 1.0f, 0.24f, 0,0,0,0, 0, 0, 0);
        float knob_r = 34.0f * s;
        float kx = joy_cx_ + joy_out_x_ * (joy_radius_ * 0.68f);
        float ky = joy_cy_ + joy_out_y_ * (joy_radius_ * 0.68f);
        draw_hud_rect(kx - knob_r, ky - knob_r, knob_r * 2.0f, knob_r * 2.0f,
                      0.26f, 0.74f, 1.0f, joy_mag_ > 0.05f ? 0.94f : 0.74f, 0.88f, 0.98f, 1.0f, 0.95f, knob_r, 0.0f, 2);

        // Context-sensitive ACT button + JUMP / SPRINT / CROUCH.
        InteractTarget target = find_interact_target();
        bool has_act = target.kind != InteractKind::None;
        draw_hud_rect(btn_act_.x, btn_act_.y, btn_act_.w, btn_act_.h,
                      has_act ? 0.14f : 0.08f, has_act ? 0.72f : 0.16f, has_act ? 0.50f : 0.26f, has_act ? 0.88f : 0.42f,
                      has_act ? 0.62f : 0.40f, has_act ? 1.0f : 0.58f, has_act ? 0.80f : 0.74f, has_act ? 0.98f : 0.45f,
                      btn_act_.h * 0.5f, 3.0f * s, 1);
        draw_text_centered(has_act ? target.label : "ACT", btn_act_.x + btn_act_.w * 0.5f, btn_act_.y + btn_act_.h * 0.5f, 2.1f * s, 1,1,1, has_act ? 1.0f : 0.55f);

        draw_hud_rect(btn_jump_.x, btn_jump_.y, btn_jump_.w, btn_jump_.h,
                      0.14f, 0.56f, 0.92f, 0.64f, 0.68f, 0.92f, 1.0f, 0.92f, btn_jump_.w * 0.5f, 3.0f * s, 1);
        draw_text_centered("JUMP", btn_jump_.x + btn_jump_.w * 0.5f, btn_jump_.y + btn_jump_.h * 0.5f, 2.2f * s, 1,1,1,1);

        draw_hud_rect(btn_sprint_.x, btn_sprint_.y, btn_sprint_.w, btn_sprint_.h,
                      sprint_toggle_ ? 0.20f : 0.08f, sprint_toggle_ ? 0.66f : 0.16f, sprint_toggle_ ? 0.48f : 0.28f, 0.78f,
                      0.55f, 0.85f, 1.0f, 0.80f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("SPRINT", btn_sprint_.x + btn_sprint_.w * 0.5f, btn_sprint_.y + btn_sprint_.h * 0.5f, 1.9f * s, 1,1,1,1);

        draw_hud_rect(btn_crouch_.x, btn_crouch_.y, btn_crouch_.w, btn_crouch_.h,
                      crouch_toggle_ ? 0.65f : 0.08f, crouch_toggle_ ? 0.45f : 0.16f, crouch_toggle_ ? 0.16f : 0.28f, 0.78f,
                      0.55f, 0.85f, 1.0f, 0.80f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("CROUCH", btn_crouch_.x + btn_crouch_.w * 0.5f, btn_crouch_.y + btn_crouch_.h * 0.5f, 1.9f * s, 1,1,1,1);

        // Top-right controls.
        auto pill = [&](const UiRect& r, const char* txt) {
            draw_hud_rect(r.x, r.y, r.w, r.h, 0.06f, 0.13f, 0.24f, 0.78f, 0.45f, 0.78f, 1.0f, 0.75f, 10.0f * s, 1.8f * s, 0);
            draw_text_centered(txt, r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.85f * s, 1,1,1,1);
        };
        pill(btn_cam_, first_person_ ? "1P" : "3P");
        pill(btn_save_, "SAVE");
        pill(btn_settings_, "SET");
        pill(btn_menu_, "MENU");

        // Top-center Compass Bar with live objective diamond waypoint.
        float comp_w = 290.0f * s, comp_x = w * 0.5f - comp_w * 0.5f, comp_y = 16.0f * s;
        draw_hud_rect(comp_x, comp_y, comp_w, 34.0f * s, 0.05f, 0.10f, 0.19f, 0.70f, 0.35f, 0.68f, 0.96f, 0.62f, 10.0f * s, 1.5f * s, 0);
        Vec3 obj = active_objective_pos();
        float obj_angle = std::atan2(-(obj.x - player_pos_.x), -(obj.z - player_pos_.z));
        float rel = std::remainder(obj_angle - cam_yaw_, kTau);
        float frac = std::clamp(rel / (kPi * 0.6f), -1.0f, 1.0f);
        float wp_x = w * 0.5f - frac * (comp_w * 0.42f);
        draw_hud_rect(wp_x - 7.0f * s, comp_y + 10.0f * s, 14.0f * s, 14.0f * s,
                      0.22f, 0.92f, 1.0f, 0.95f, 1,1,1,1, 7.0f * s, 0, 2);
        char dist_buf[24];
        std::snprintf(dist_buf, sizeof(dist_buf), "%dM", static_cast<int>(ir_c_dist_xz(player_pos_.x, player_pos_.z, obj.x, obj.z) + 0.5f));
        draw_text_centered(dist_buf, w * 0.5f, comp_y + 17.0f * s, 1.5f * s, 0.88f, 0.96f, 1.0f, 0.92f);

        // Top-left Mission Tracker + Vitals + XP/Resources.
        draw_hud_rect(16.0f * s, 16.0f * s, 326.0f * s, 96.0f * s,
                      0.05f, 0.10f, 0.19f, 0.74f, 0.35f, 0.70f, 0.98f, 0.66f, 12.0f * s, 1.8f * s, 0);
        int sc_cnt = ((scanned_mask_ & 1) ? 1 : 0) + ((scanned_mask_ & 2) ? 1 : 0) + ((scanned_mask_ & 4) ? 1 : 0);
        int rp_cnt = ((repaired_mask_ & 1) ? 1 : 0) + ((repaired_mask_ & 2) ? 1 : 0);
        char mline[64];
        if (mission_stage_ == 0) std::snprintf(mline, sizeof(mline), "TALK TO MIRA");
        else if (mission_stage_ == 1) std::snprintf(mline, sizeof(mline), "SCAN BEACONS %d/3", sc_cnt);
        else if (mission_stage_ == 2) std::snprintf(mline, sizeof(mline), "REPAIR CORES %d/2", rp_cnt);
        else if (mission_stage_ == 3) std::snprintf(mline, sizeof(mline), "TRANSMIT AT DISH");
        else std::snprintf(mline, sizeof(mline), "RELAY RESTORED");
        draw_text("SILENT RELAY", 28.0f * s, 26.0f * s, 1.65f * s, 0.48f, 0.86f, 1.0f, 1.0f);
        draw_text(mline, 28.0f * s, 44.0f * s, 1.80f * s, mission_stage_ == 4 ? 0.35f : 0.95f, mission_stage_ == 4 ? 0.98f : 0.97f, mission_stage_ == 4 ? 0.62f : 1.0f, 1.0f);

        char stats[64];
        std::snprintf(stats, sizeof(stats), "XP:%u CR:%u ORE:%u ALLOY:%u", xp_, crystal_shards_, iron_ore_, alloy_plates_);
        draw_text(stats, 28.0f * s, 66.0f * s, 1.45f * s, 0.82f, 0.90f, 0.98f, 0.95f);

        // Stamina + O2 + State compact bar
        draw_hud_rect(28.0f * s, 88.0f * s, 185.0f * s, 8.0f * s, 0.14f, 0.22f, 0.32f, 0.92f, 0,0,0,0, 4.0f * s, 0, 0);
        draw_hud_rect(28.0f * s, 88.0f * s, 185.0f * s * (stamina_ / 100.0f), 8.0f * s, 0.24f, 0.88f, 0.62f, 0.95f, 0,0,0,0, 4.0f * s, 0, 0);
        char fps_txt[32];
        std::snprintf(fps_txt, sizeof(fps_txt), "%s %dFPS", move_state_name(move_state_), static_cast<int>(fps_ + 0.5f));
        draw_text(fps_txt, 222.0f * s, 86.0f * s, 1.35f * s, 0.72f, 0.86f, 0.96f, 0.92f);

        // Toast banner.
        if (!toast_text_.empty() && toast_timer_ > 0.0f) {
            float tw = std::max(300.0f * s, static_cast<float>(toast_text_.size()) * 13.0f * s);
            draw_hud_rect(w * 0.5f - tw * 0.5f, 64.0f * s, tw, 40.0f * s,
                          0.06f, 0.22f, 0.36f, 0.92f, 0.42f, 0.88f, 1.0f, 0.92f, 12.0f * s, 2.0f * s, 0);
            draw_text_centered(toast_text_.c_str(), w * 0.5f, 84.0f * s, 1.9f * s, 1,1,1,1);
        }

        if (first_person_) {
            draw_hud_rect(w * 0.5f - 4.0f * s, h * 0.5f - 4.0f * s, 8.0f * s, 8.0f * s, 1,1,1,0.78f, 0,0,0,0, 4.0f * s, 0, 2);
        }
    }

    if (settings_open_) {
        float cw = 500.0f * s;
        float cx = w * 0.5f - cw * 0.5f;
        float cy = h * 0.5f - 185.0f * s;
        draw_hud_rect(0, 0, w, h, 0.01f, 0.02f, 0.05f, 0.62f, 0,0,0,0, 0, 0, 0);
        draw_hud_rect(cx, cy, cw, 360.0f * s, 0.06f, 0.11f, 0.21f, 0.96f, 0.35f, 0.72f, 1.0f, 0.90f, 18.0f * s, 2.5f * s, 0);
        draw_text_centered("SETTINGS", w * 0.5f, cy + 42.0f * s, 3.2f * s, 0.95f, 0.98f, 1.0f, 1.0f);

        draw_text_centered("GRAPHICS QUALITY", w * 0.5f, cy + 88.0f * s, 1.9f * s, 0.65f, 0.82f, 1.0f, 1.0f);
        const UiRect* qbtns[3] = {&btn_q_low_, &btn_q_bal_, &btn_q_high_};
        const char* qnames[3] = {"LOW", "BALANCED", "HIGH"};
        for (int i = 0; i < 3; ++i) {
            bool act = (quality_ == i);
            draw_hud_rect(qbtns[i]->x, qbtns[i]->y, qbtns[i]->w, qbtns[i]->h,
                          act ? 0.18f : 0.10f, act ? 0.58f : 0.17f, act ? 0.96f : 0.28f, 0.92f,
                          0.6f, 0.88f, 1.0f, 0.85f, 10.0f * s, 2.0f * s, 0);
            draw_text_centered(qnames[i], qbtns[i]->x + qbtns[i]->w * 0.5f, qbtns[i]->y + qbtns[i]->h * 0.5f, 1.85f * s, 1,1,1,1);
        }

        draw_text_centered("TIME OF DAY", w * 0.5f, cy + 182.0f * s, 1.9f * s, 0.65f, 0.82f, 1.0f, 1.0f);
        const UiRect* tbtns[4] = {&btn_t_auto_, &btn_t_noon_, &btn_t_sunset_, &btn_t_night_};
        const char* tnames[4] = {"AUTO", "NOON", "SUNSET", "NIGHT"};
        for (int i = 0; i < 4; ++i) {
            bool act = (time_mode_ == i);
            draw_hud_rect(tbtns[i]->x, tbtns[i]->y, tbtns[i]->w, tbtns[i]->h,
                          act ? 0.88f : 0.10f, act ? 0.52f : 0.17f, act ? 0.18f : 0.28f, 0.92f,
                          0.95f, 0.82f, 0.55f, act ? 0.95f : 0.45f, 10.0f * s, 2.0f * s, 0);
            draw_text_centered(tnames[i], tbtns[i]->x + tbtns[i]->w * 0.5f, tbtns[i]->y + tbtns[i]->h * 0.5f, 1.65f * s, 1,1,1,1);
        }

        draw_hud_rect(btn_close_settings_.x, btn_close_settings_.y, btn_close_settings_.w, btn_close_settings_.h,
                      0.14f, 0.58f, 0.92f, 0.94f, 0.6f, 0.9f, 1.0f, 0.9f, 12.0f * s, 2.0f * s, 0);
        draw_text_centered("SAVE CLOSE", w * 0.5f, btn_close_settings_.y + btn_close_settings_.h * 0.5f, 2.2f * s, 1,1,1,1);
    }
}

bool InfiniteRealmsEngine::save_framebuffer_ppm(const std::string& path) const {
    std::vector<uint8_t> rgba(static_cast<size_t>(width_) * static_cast<size_t>(height_) * 4u);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width_, height_, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());

    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n" << width_ << " " << height_ << "\n255\n";
    std::vector<uint8_t> row(static_cast<size_t>(width_) * 3u);
    for (int y = height_ - 1; y >= 0; --y) {
        const uint8_t* src = &rgba[static_cast<size_t>(y) * static_cast<size_t>(width_) * 4u];
        for (int x = 0; x < width_; ++x) {
            row[x * 3 + 0] = src[x * 4 + 0];
            row[x * 3 + 1] = src[x * 4 + 1];
            row[x * 3 + 2] = src[x * 4 + 2];
        }
        out.write(reinterpret_cast<const char*>(row.data()), static_cast<std::streamsize>(row.size()));
    }
    return out.good();
}

} // namespace ir
