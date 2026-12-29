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
        // front
        -0.5f,-0.5f, 0.5f, 0,0,1,  0.5f,-0.5f, 0.5f, 0,0,1,  0.5f, 0.5f, 0.5f, 0,0,1, -0.5f, 0.5f, 0.5f, 0,0,1,
        // back
         0.5f,-0.5f,-0.5f, 0,0,-1,-0.5f,-0.5f,-0.5f, 0,0,-1,-0.5f, 0.5f,-0.5f, 0,0,-1, 0.5f, 0.5f,-0.5f, 0,0,-1,
        // left
        -0.5f,-0.5f,-0.5f,-1,0,0, -0.5f,-0.5f, 0.5f,-1,0,0, -0.5f, 0.5f, 0.5f,-1,0,0, -0.5f, 0.5f,-0.5f,-1,0,0,
        // right
         0.5f,-0.5f, 0.5f, 1,0,0,  0.5f,-0.5f,-0.5f, 1,0,0,  0.5f, 0.5f,-0.5f, 1,0,0,  0.5f, 0.5f, 0.5f, 1,0,0,
        // top
        -0.5f, 0.5f, 0.5f, 0,1,0,  0.5f, 0.5f, 0.5f, 0,1,0,  0.5f, 0.5f,-0.5f, 0,1,0, -0.5f, 0.5f,-0.5f, 0,1,0,
        // bottom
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
        float phi = static_cast<float>(r) / static_cast<float>(rings) * 3.14159265f;
        for (int s = 0; s <= segs; ++s) {
            float theta = static_cast<float>(s) / static_cast<float>(segs) * 6.2831853f;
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
        float a0 = static_cast<float>(s) / static_cast<float>(segs) * 6.2831853f;
        float a1 = static_cast<float>(s + 1) / static_cast<float>(segs) * 6.2831853f;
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

MeshHandle make_cylinder(int segs = 12) {
    std::vector<float> verts;
    std::vector<uint32_t> idxs;
    for (int s = 0; s <= segs; ++s) {
        float a = static_cast<float>(s) / static_cast<float>(segs) * 6.2831853f;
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

} // namespace

float InfiniteRealmsEngine::sample_terrain_height(float x, float z) {
    // Rich scenic coastline + rolling meadow + mountain ridges around landing site.
    float dist_center = std::sqrt(x * x + (z - 12.0f) * (z - 12.0f));
    float safe_pad = std::clamp((dist_center - 10.0f) / 22.0f, 0.0f, 1.0f);

    float big_ridge = std::sin(x * 0.017f + 0.6f) * std::cos(z * 0.015f - 0.4f) * 14.0f;
    float mid_hills = std::sin((x + z) * 0.032f) * 5.2f + std::cos(x * 0.045f - z * 0.038f) * 3.1f;
    float peak_back = std::exp(-((x + 28.0f) * (x + 28.0f) + (z + 75.0f) * (z + 75.0f)) / 2400.0f) * 26.0f
                    + std::exp(-((x - 52.0f) * (x - 52.0f) + (z + 68.0f) * (z + 68.0f)) / 2800.0f) * 23.0f;
    // Ocean bay on the front-right so shimmering water is clearly visible from spawn!
    float bay = std::exp(-((x - 36.0f) * (x - 36.0f) + (z + 8.0f) * (z + 8.0f)) / 1800.0f) * -7.8f;

    return 0.6f + (big_ridge * 0.65f + mid_hills * 0.55f + peak_back + bay) * safe_pad;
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
    build_geometry();
    build_hud_quad();
    update_layout();

    uint64_t tok = 0;
    int rc = ir_core_health_check(42ULL, &tok);
    if (rc != 0) {
        last_error_ = "ir_core_health_check failed rc=" + std::to_string(rc);
        return false;
    }
    IR_LOGI("ENGINE_INIT OK %dx%d abi=%u rc=%d health=%llu",
            width_, height_, ir_core_abi_version(), rc, static_cast<unsigned long long>(tok));

    float start_y = sample_terrain_height(player_pos_.x, player_pos_.z);
    player_pos_.y = start_y;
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
    auto del_mesh = [](MeshHandle& m) {
        if (m.vao) glDeleteVertexArrays(1, &m.vao);
        if (m.vbo) glDeleteBuffers(1, &m.vbo);
        if (m.ebo) glDeleteBuffers(1, &m.ebo);
        m = {};
    };
    del_mesh(mesh_terrain_);
    del_mesh(mesh_water_);
    del_mesh(mesh_cube_);
    del_mesh(mesh_sphere_);
    del_mesh(mesh_cone_);
    del_mesh(mesh_cyl_);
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

void InfiniteRealmsEngine::build_geometry() {
    // Sky fullscreen triangle.
    const float sky_verts[] = {-1.0f, -1.0f, 3.0f, -1.0f, -1.0f, 3.0f};
    glGenVertexArrays(1, &sky_vao_);
    glGenBuffers(1, &sky_vbo_);
    glBindVertexArray(sky_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, sky_vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sky_verts), sky_verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glBindVertexArray(0);

    // Terrain mesh (112x112 grid across 360x360 m).
    const int N = 112;
    const float half = 180.0f;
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

    // Water plane grid for animated wave vertices.
    const int WN = 48;
    const float whalf = 220.0f;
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
    mesh_cyl_ = make_cylinder(12);

    // Deterministic Varuna-Minor props (alien conifer trees, faceted boulders, glowing survey beacons).
    props_.clear();
    for (int i = 0; i < 110; ++i) {
        uint64_t h1 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 7 + 11));
        uint64_t h2 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 7 + 17));
        uint64_t h3 = ir_core_mix64(kWorldSeed ^ (uint64_t)(i * 7 + 23));
        float px = (static_cast<float>(h1 & 0xFFFFU) / 65535.0f * 2.0f - 1.0f) * 115.0f;
        float pz = (static_cast<float>(h2 & 0xFFFFU) / 65535.0f * 2.0f - 1.0f) * 115.0f - 12.0f;
        if (std::sqrt(px * px + (pz - 16.0f) * (pz - 16.0f)) < 12.0f) continue;
        float py = sample_terrain_height(px, pz);
        if (py < kWaterLevel + 1.2f || py > 13.0f) continue;
        float sc = 0.75f + (static_cast<float>(h3 & 0xFFU) / 255.0f) * 0.9f;
        float yaw = (static_cast<float>((h3 >> 8) & 0xFFU) / 255.0f) * 6.28318f;
        if (i % 3 == 0) {
            props_.push_back({{px, py - 0.1f, pz}, sc, yaw, 0}); // boulder
        } else {
            props_.push_back({{px, py - 0.1f, pz}, sc, yaw, 1}); // trunk
            props_.push_back({{px, py + sc * 1.4f, pz}, sc, yaw, 2}); // layered foliage
        }
    }
    // 3 hero glowing survey beacons framing the vista.
    const Vec2 beacons[] = {{-11.0f, -6.0f}, {10.0f, -14.0f}, {-2.0f, -34.0f}};
    for (const auto& b : beacons) {
        float by = sample_terrain_height(b.x, b.y);
        props_.push_back({{b.x, by, b.y}, 1.0f, 0.0f, 3});
        props_.push_back({{b.x, by + 5.8f, b.y}, 1.0f, 0.0f, 4});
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
    btn_play_ = {w * 0.5f - 180.0f * s, h * 0.56f, 220.0f * s, 60.0f * s};
    btn_start_settings_ = {w * 0.5f + 56.0f * s, h * 0.56f, 140.0f * s, 60.0f * s};

    // Real smooth analog draggable joystick (bottom-left).
    joy_radius_ = 84.0f * s;
    joy_cx_ = 36.0f * s + joy_radius_;
    joy_cy_ = h - 34.0f * s - joy_radius_;

    // Right-side action buttons (mobile thumb arc).
    btn_jump_ = {w - 134.0f * s, h - 138.0f * s, 106.0f * s, 106.0f * s};
    btn_sprint_ = {w - 252.0f * s, h - 112.0f * s, 102.0f * s, 62.0f * s};
    btn_crouch_ = {w - 228.0f * s, h - 190.0f * s, 102.0f * s, 56.0f * s};

    // Top-right controls.
    btn_menu_ = {w - 104.0f * s, 18.0f * s, 86.0f * s, 42.0f * s};
    btn_settings_ = {w - 222.0f * s, 18.0f * s, 108.0f * s, 42.0f * s};
    btn_cam_ = {w - 322.0f * s, 18.0f * s, 90.0f * s, 42.0f * s};

    // Settings modal buttons.
    float cw = 460.0f * s;
    float cx = w * 0.5f - cw * 0.5f;
    float cy = h * 0.5f - 160.0f * s;
    float bw = (cw - 64.0f * s) / 3.0f;
    btn_q_low_ = {cx + 22.0f * s, cy + 120.0f * s, bw, 46.0f * s};
    btn_q_bal_ = {cx + 32.0f * s + bw, cy + 120.0f * s, bw, 46.0f * s};
    btn_q_high_ = {cx + 42.0f * s + bw * 2.0f, cy + 120.0f * s, bw, 46.0f * s};
    btn_close_settings_ = {cx + 22.0f * s, cy + 250.0f * s, cw - 44.0f * s, 50.0f * s};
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
        else if (btn_close_settings_.contains(x, y)) settings_open_ = false;
        return;
    }

    if (mode_ == ScreenMode::StartScreen) {
        if (btn_play_.contains(x, y)) enter_world();
        else if (btn_start_settings_.contains(x, y)) settings_open_ = true;
        return;
    }

    if (btn_jump_.contains(x, y)) { jump_queued_ = true; return; }
    if (btn_sprint_.contains(x, y)) { sprint_toggle_ = !sprint_toggle_; return; }
    if (btn_crouch_.contains(x, y)) { crouch_toggle_ = !crouch_toggle_; return; }
    if (btn_cam_.contains(x, y)) { toggle_camera(); return; }
    if (btn_settings_.contains(x, y)) { settings_open_ = true; return; }
    if (btn_menu_.contains(x, y)) { mode_ = ScreenMode::StartScreen; return; }

    // Left bottom region OR inside joystick ring grabs the smooth analog joystick.
    float jdx = x - joy_cx_;
    float jdy = y - joy_cy_;
    if (joy_pointer_ < 0 && (std::sqrt(jdx * jdx + jdy * jdy) <= joy_radius_ * 1.45f ||
                             (x < width_ * 0.42f && y > height_ * 0.42f))) {
        joy_pointer_ = pointer_id;
        IrJoystickOutput jo = ir_c_eval_joystick(jdx, jdy, joy_radius_, 0.08f);
        joy_out_x_ = jo.x;
        joy_out_y_ = jo.y;
        joy_mag_ = jo.magnitude;
        return;
    }

    // Anywhere else rotates the camera smoothly.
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
    if (pointer_id == look_pointer_) {
        look_pointer_ = -1;
    }
}

void InfiniteRealmsEngine::set_key_state(float move_x, float move_y, bool sprint, bool crouch, bool jump) {
    key_move_x_ = move_x;
    key_move_y_ = move_y;
    key_sprint_ = sprint;
    key_crouch_ = crouch;
    if (jump) jump_queued_ = true;
}

void InfiniteRealmsEngine::toggle_camera() { first_person_ = !first_person_; }
void InfiniteRealmsEngine::toggle_settings() { settings_open_ = !settings_open_; }
void InfiniteRealmsEngine::enter_world() { mode_ = ScreenMode::World; settings_open_ = false; }

void InfiniteRealmsEngine::step(float raw_dt) {
    float dt = ir_c_clamp_dt(raw_dt);
    time_ += dt;
    frame_ms_ = raw_dt * 1000.0f;
    if (raw_dt > 0.0001f) {
        fps_ = fps_ * 0.9f + (1.0f / raw_dt) * 0.1f;
    }

    if (mode_ != ScreenMode::World || settings_open_) {
        return;
    }

    float mx = joy_out_x_ + key_move_x_;
    float my = joy_out_y_ + key_move_y_;
    float mlen = std::sqrt(mx * mx + my * my);
    if (mlen > 1.0f) { mx /= mlen; my /= mlen; mlen = 1.0f; }

    bool want_sprint = key_sprint_ || sprint_toggle_;
    bool want_crouch = key_crouch_ || crouch_toggle_;
    bool want_jump = jump_queued_;
    jump_queued_ = false;

    bool in_water = player_pos_.y < kWaterLevel + 0.15f;

    // SINGLE SOURCE OF TRUTH: Rust core decides MoveState, speed, stamina, jump impulse.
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

    // Move relative to camera yaw.
    if (mlen > 0.03f) {
        float sy = std::sin(cam_yaw_);
        float cy = std::cos(cam_yaw_);
        float wx = mx * cy + my * sy;
        float wz = -mx * sy + my * cy;
        player_pos_.x = std::clamp(player_pos_.x + wx * out.speed_m_s * dt, -140.0f, 140.0f);
        player_pos_.z = std::clamp(player_pos_.z + wz * out.speed_m_s * dt, -140.0f, 140.0f);
        player_yaw_ = std::atan2(-wx, -wz);
    }

    player_vel_y_ -= 9.4f * dt; // Varuna-Minor gravity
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
        anim_phase_ += dt * (move_state_ == 2 ? 12.0f : 7.5f);
    }
}

void InfiniteRealmsEngine::draw_mesh(const MeshHandle& mesh, const Mat4& model, const Mat4& vp,
                                     Vec3 albedo, Vec3 emissive, float roughness,
                                     Vec3 sun_dir, Vec3 cam_pos, Vec3 fog_col, float fog_dens) {
    Mat4 mvp = vp * model;
    glUniformMatrix4fv(glGetUniformLocation(prog_lit_, "u_mvp"), 1, GL_FALSE, mvp.m);
    glUniformMatrix4fv(glGetUniformLocation(prog_lit_, "u_model"), 1, GL_FALSE, model.m);
    glUniform3f(glGetUniformLocation(prog_lit_, "u_albedo"), albedo.x, albedo.y, albedo.z);
    glUniform3f(glGetUniformLocation(prog_lit_, "u_emissive"), emissive.x, emissive.y, emissive.z);
    glUniform1f(glGetUniformLocation(prog_lit_, "u_roughness"), roughness);
    glUniform3f(glGetUniformLocation(prog_lit_, "u_sun_dir"), sun_dir.x, sun_dir.y, sun_dir.z);
    glUniform3f(glGetUniformLocation(prog_lit_, "u_camera_pos"), cam_pos.x, cam_pos.y, cam_pos.z);
    glUniform3f(glGetUniformLocation(prog_lit_, "u_fog_color"), fog_col.x, fog_col.y, fog_col.z);
    glUniform1f(glGetUniformLocation(prog_lit_, "u_fog_density"), fog_dens);
    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, nullptr);
}

void InfiniteRealmsEngine::draw_hud_rect(float x, float y, float w, float h,
                                         float r, float g, float b, float a,
                                         float br, float bg, float bb, float ba,
                                         float radius, float bw, int mode) {
    glUseProgram(prog_hud_);
    glUniform2f(glGetUniformLocation(prog_hud_, "u_screen"), static_cast<float>(width_), static_cast<float>(height_));
    glUniform4f(glGetUniformLocation(prog_hud_, "u_rect"), x, y, w, h);
    glUniform4f(glGetUniformLocation(prog_hud_, "u_color"), r, g, b, a);
    glUniform4f(glGetUniformLocation(prog_hud_, "u_border_color"), br, bg, bb, ba);
    glUniform1f(glGetUniformLocation(prog_hud_, "u_radius"), radius);
    glUniform1f(glGetUniformLocation(prog_hud_, "u_border_width"), bw);
    glUniform1i(glGetUniformLocation(prog_hud_, "u_mode"), mode);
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
    for (const char* p = text; *p; ++p) {
        width += (*p == ' ') ? 4.0f * scale : 6.0f * scale;
    }
    draw_text(text, cx - width * 0.5f, cy - 3.5f * scale, scale, r, g, b, a);
}

void InfiniteRealmsEngine::render() {
    if (!initialized_) return;
    glViewport(0, 0, width_, height_);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glClearColor(0.55f, 0.72f, 0.90f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    Vec3 sun_dir = normalize({0.48f, 0.42f, -0.77f});
    Vec3 fog_col = {0.66f, 0.79f, 0.92f};
    float fog_dens = quality_ == 0 ? 0.0095f : (quality_ == 1 ? 0.0068f : 0.0052f);

    float aspect = static_cast<float>(width_) / static_cast<float>(height_ > 0 ? height_ : 1);
    Mat4 proj = Mat4::perspective(62.0f * 3.14159265f / 180.0f, aspect, 0.15f, 600.0f);

    Vec3 cam_pos;
    Vec3 cam_target;
    if (mode_ == ScreenMode::StartScreen) {
        // Cinematic slow orbit over the real Varuna-Minor world behind the start menu!
        float orbit = time_ * 0.14f + 0.55f;
        cam_pos = {std::sin(orbit) * 38.0f, 17.5f, std::cos(orbit) * 34.0f - 6.0f};
        cam_target = {0.0f, 3.0f, -24.0f};
    } else if (first_person_) {
        float eye_h = (move_state_ == 4 ? 1.1f : 1.72f);
        cam_pos = {player_pos_.x, player_pos_.y + eye_h, player_pos_.z};
        Vec3 fwd = {
            -std::sin(cam_yaw_) * std::cos(cam_pitch_),
            -std::sin(cam_pitch_),
            -std::cos(cam_yaw_) * std::cos(cam_pitch_),
        };
        cam_target = cam_pos + fwd * 10.0f;
    } else {
        float dist = 6.8f;
        Vec3 pivot = {player_pos_.x, player_pos_.y + 1.85f, player_pos_.z};
        cam_pos = {
            pivot.x + std::sin(cam_yaw_) * std::cos(cam_pitch_) * dist,
            pivot.y + std::sin(cam_pitch_) * dist,
            pivot.z + std::cos(cam_yaw_) * std::cos(cam_pitch_) * dist,
        };
        float terrain_under_cam = sample_terrain_height(cam_pos.x, cam_pos.z) + 0.8f;
        if (cam_pos.y < terrain_under_cam) cam_pos.y = terrain_under_cam;
        cam_target = pivot + Vec3{0.0f, 0.2f, 0.0f};
    }

    Mat4 view = Mat4::look_at(cam_pos, cam_target, {0.0f, 1.0f, 0.0f});
    Mat4 vp = proj * view;
    Mat4 inv_vp = Mat4::identity();
    invert(vp, inv_vp);

    // 1. Sky dome (depth write off).
    glDepthMask(GL_FALSE);
    glUseProgram(prog_sky_);
    glUniformMatrix4fv(glGetUniformLocation(prog_sky_, "u_inv_view_proj"), 1, GL_FALSE, inv_vp.m);
    glUniform3f(glGetUniformLocation(prog_sky_, "u_sun_dir"), sun_dir.x, sun_dir.y, sun_dir.z);
    glUniform1f(glGetUniformLocation(prog_sky_, "u_time"), time_);
    glUniform1f(glGetUniformLocation(prog_sky_, "u_cloud_amount"), quality_ == 0 ? 0.35f : 0.92f);
    glBindVertexArray(sky_vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDepthMask(GL_TRUE);

    // 2. Multi-biome rolling terrain.
    Mat4 id = Mat4::identity();
    glUseProgram(prog_terrain_);
    glUniformMatrix4fv(glGetUniformLocation(prog_terrain_, "u_mvp"), 1, GL_FALSE, vp.m);
    glUniformMatrix4fv(glGetUniformLocation(prog_terrain_, "u_model"), 1, GL_FALSE, id.m);
    glUniform3f(glGetUniformLocation(prog_terrain_, "u_sun_dir"), sun_dir.x, sun_dir.y, sun_dir.z);
    glUniform3f(glGetUniformLocation(prog_terrain_, "u_camera_pos"), cam_pos.x, cam_pos.y, cam_pos.z);
    glUniform3f(glGetUniformLocation(prog_terrain_, "u_fog_color"), fog_col.x, fog_col.y, fog_col.z);
    glUniform1f(glGetUniformLocation(prog_terrain_, "u_fog_density"), fog_dens);
    glUniform1f(glGetUniformLocation(prog_terrain_, "u_water_level"), kWaterLevel);
    glBindVertexArray(mesh_terrain_.vao);
    glDrawElements(GL_TRIANGLES, mesh_terrain_.index_count, GL_UNSIGNED_INT, nullptr);

    // 3. Props: boulders, multi-tier alien conifers, pulsing survey beacons.
    glUseProgram(prog_lit_);
    for (const auto& pr : props_) {
        if (pr.kind == 0) {
            Mat4 m = Mat4::translate(pr.pos.x, pr.pos.y + pr.scale * 0.45f, pr.pos.z)
                   * Mat4::rotate_y(pr.yaw) * Mat4::scale(pr.scale * 1.9f, pr.scale * 1.15f, pr.scale * 1.55f);
            draw_mesh(mesh_sphere_, m, vp, {0.42f, 0.41f, 0.39f}, {0,0,0}, 0.88f, sun_dir, cam_pos, fog_col, fog_dens);
        } else if (pr.kind == 1) {
            Mat4 m = Mat4::translate(pr.pos.x, pr.pos.y, pr.pos.z) * Mat4::scale(0.45f * pr.scale, 2.0f * pr.scale, 0.45f * pr.scale);
            draw_mesh(mesh_cyl_, m, vp, {0.32f, 0.21f, 0.13f}, {0,0,0}, 0.92f, sun_dir, cam_pos, fog_col, fog_dens);
        } else if (pr.kind == 2) {
            Mat4 m1 = Mat4::translate(pr.pos.x, pr.pos.y, pr.pos.z) * Mat4::scale(3.4f * pr.scale, 3.2f * pr.scale, 3.4f * pr.scale);
            draw_mesh(mesh_cone_, m1, vp, {0.10f, 0.34f, 0.22f}, {0,0,0}, 0.78f, sun_dir, cam_pos, fog_col, fog_dens);
            Mat4 m2 = Mat4::translate(pr.pos.x, pr.pos.y + 1.55f * pr.scale, pr.pos.z) * Mat4::scale(2.5f * pr.scale, 2.7f * pr.scale, 2.5f * pr.scale);
            draw_mesh(mesh_cone_, m2, vp, {0.14f, 0.43f, 0.26f}, {0,0,0}, 0.76f, sun_dir, cam_pos, fog_col, fog_dens);
            Mat4 m3 = Mat4::translate(pr.pos.x, pr.pos.y + 2.85f * pr.scale, pr.pos.z) * Mat4::scale(1.65f * pr.scale, 2.2f * pr.scale, 1.65f * pr.scale);
            draw_mesh(mesh_cone_, m3, vp, {0.20f, 0.50f, 0.30f}, {0,0,0}, 0.72f, sun_dir, cam_pos, fog_col, fog_dens);
        } else if (pr.kind == 3) {
            Mat4 m = Mat4::translate(pr.pos.x, pr.pos.y, pr.pos.z) * Mat4::scale(0.55f, 5.4f, 0.55f);
            draw_mesh(mesh_cyl_, m, vp, {0.72f, 0.78f, 0.85f}, {0,0,0}, 0.35f, sun_dir, cam_pos, fog_col, fog_dens);
        } else if (pr.kind == 4) {
            float pulse = 0.7f + 0.3f * std::sin(time_ * 3.5f);
            Mat4 m = Mat4::translate(pr.pos.x, pr.pos.y, pr.pos.z) * Mat4::scale(1.05f, 1.05f, 1.05f);
            draw_mesh(mesh_sphere_, m, vp, {0.18f, 0.85f, 1.0f}, {0.12f * pulse, 0.65f * pulse, 0.95f * pulse},
                      0.18f, sun_dir, cam_pos, fog_col, fog_dens);
        }
    }

    // 4. Articulated 3D Explorer Character (hidden in 1P mode so camera never clips helmet).
    if (!(mode_ == ScreenMode::World && first_person_)) {
        float crouch_scale = (move_state_ == 4 ? 0.72f : 1.0f);
        float swing = (move_state_ == 1 || move_state_ == 2) ? std::sin(anim_phase_) * 0.45f : 0.0f;
        float bob = (move_state_ == 1 || move_state_ == 2) ? std::fabs(std::cos(anim_phase_)) * 0.08f : 0.0f;
        Mat4 root = Mat4::translate(player_pos_.x, player_pos_.y + bob, player_pos_.z)
                  * Mat4::rotate_y(player_yaw_) * Mat4::scale(1.0f, crouch_scale, 1.0f);

        Vec3 suit = {0.88f, 0.91f, 0.95f};
        Vec3 armor = {0.18f, 0.32f, 0.56f};
        Vec3 dark = {0.16f, 0.18f, 0.22f};
        // Legs
        draw_mesh(mesh_cube_, root * Mat4::translate(-0.15f, 0.45f, 0.0f) * Mat4::rotate_x(swing) * Mat4::scale(0.22f, 0.82f, 0.24f),
                  vp, dark, {0,0,0}, 0.65f, sun_dir, cam_pos, fog_col, fog_dens);
        draw_mesh(mesh_cube_, root * Mat4::translate(0.15f, 0.45f, 0.0f) * Mat4::rotate_x(-swing) * Mat4::scale(0.22f, 0.82f, 0.24f),
                  vp, dark, {0,0,0}, 0.65f, sun_dir, cam_pos, fog_col, fog_dens);
        // Torso + armor vest
        draw_mesh(mesh_cube_, root * Mat4::translate(0.0f, 1.12f, 0.0f) * Mat4::scale(0.56f, 0.68f, 0.32f),
                  vp, suit, {0,0,0}, 0.42f, sun_dir, cam_pos, fog_col, fog_dens);
        draw_mesh(mesh_cube_, root * Mat4::translate(0.0f, 1.18f, -0.04f) * Mat4::scale(0.60f, 0.40f, 0.34f),
                  vp, armor, {0,0,0}, 0.34f, sun_dir, cam_pos, fog_col, fog_dens);
        // Jetpack + thruster glow
        draw_mesh(mesh_cube_, root * Mat4::translate(0.0f, 1.18f, 0.26f) * Mat4::scale(0.42f, 0.52f, 0.20f),
                  vp, dark, {0,0,0}, 0.40f, sun_dir, cam_pos, fog_col, fog_dens);
        draw_mesh(mesh_sphere_, root * Mat4::translate(0.0f, 1.18f, 0.37f) * Mat4::scale(0.16f, 0.16f, 0.10f),
                  vp, {0.2f, 0.85f, 1.0f}, {0.1f, 0.65f, 0.95f}, 0.15f, sun_dir, cam_pos, fog_col, fog_dens);
        // Arms
        draw_mesh(mesh_cube_, root * Mat4::translate(-0.38f, 1.10f, 0.0f) * Mat4::rotate_x(-swing * 0.8f) * Mat4::scale(0.18f, 0.62f, 0.18f),
                  vp, suit, {0,0,0}, 0.45f, sun_dir, cam_pos, fog_col, fog_dens);
        draw_mesh(mesh_cube_, root * Mat4::translate(0.38f, 1.10f, 0.0f) * Mat4::rotate_x(swing * 0.8f) * Mat4::scale(0.18f, 0.62f, 0.18f),
                  vp, suit, {0,0,0}, 0.45f, sun_dir, cam_pos, fog_col, fog_dens);
        // Helmet + glowing cyan visor
        draw_mesh(mesh_sphere_, root * Mat4::translate(0.0f, 1.66f, 0.0f) * Mat4::scale(0.44f, 0.44f, 0.44f),
                  vp, suit, {0,0,0}, 0.25f, sun_dir, cam_pos, fog_col, fog_dens);
        draw_mesh(mesh_sphere_, root * Mat4::translate(0.0f, 1.66f, -0.15f) * Mat4::scale(0.34f, 0.22f, 0.22f),
                  vp, {0.10f, 0.72f, 0.96f}, {0.08f, 0.48f, 0.82f}, 0.10f, sun_dir, cam_pos, fog_col, fog_dens);
    }

    // 5. Shimmering animated ocean water (alpha blended).
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(prog_water_);
    glUniformMatrix4fv(glGetUniformLocation(prog_water_, "u_mvp"), 1, GL_FALSE, vp.m);
    glUniformMatrix4fv(glGetUniformLocation(prog_water_, "u_model"), 1, GL_FALSE, id.m);
    glUniform3f(glGetUniformLocation(prog_water_, "u_sun_dir"), sun_dir.x, sun_dir.y, sun_dir.z);
    glUniform3f(glGetUniformLocation(prog_water_, "u_camera_pos"), cam_pos.x, cam_pos.y, cam_pos.z);
    glUniform3f(glGetUniformLocation(prog_water_, "u_fog_color"), fog_col.x, fog_col.y, fog_col.z);
    glUniform1f(glGetUniformLocation(prog_water_, "u_fog_density"), fog_dens);
    glUniform1f(glGetUniformLocation(prog_water_, "u_time"), time_);
    glBindVertexArray(mesh_water_.vao);
    glDrawElements(GL_TRIANGLES, mesh_water_.index_count, GL_UNSIGNED_INT, nullptr);

    // 6. Crisp SDF 2D Overlay (Start Screen OR Analog Joystick + Touch HUD + Settings).
    glDisable(GL_DEPTH_TEST);
    float w = static_cast<float>(width_);
    float h = static_cast<float>(height_);
    float s = std::clamp(std::min(w / 1280.0f, h / 720.0f), 0.72f, 1.55f);

    if (mode_ == ScreenMode::StartScreen) {
        draw_hud_rect(0, 0, w, h, 0.02f, 0.05f, 0.11f, 0.42f, 0,0,0,0, 0, 0, 0);
        draw_hud_rect(w * 0.5f - 280.0f * s, h * 0.25f, 560.0f * s, 300.0f * s,
                      0.06f, 0.11f, 0.20f, 0.78f, 0.30f, 0.65f, 1.0f, 0.65f, 20.0f * s, 2.5f * s, 0);
        draw_text_centered("INFINITE REALMS", w * 0.5f, h * 0.36f, 5.2f * s, 0.94f, 0.98f, 1.0f, 1.0f);
        draw_text_centered("VARUNA-MINOR  |  ASTER SYSTEM", w * 0.5f, h * 0.45f, 2.1f * s, 0.56f, 0.80f, 1.0f, 0.95f);
        draw_hud_rect(btn_play_.x, btn_play_.y, btn_play_.w, btn_play_.h,
                      0.14f, 0.52f, 0.95f, 0.95f, 0.55f, 0.85f, 1.0f, 0.95f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("PLAY GUEST", btn_play_.x + btn_play_.w * 0.5f, btn_play_.y + btn_play_.h * 0.5f,
                           2.6f * s, 1, 1, 1, 1);
        draw_hud_rect(btn_start_settings_.x, btn_start_settings_.y, btn_start_settings_.w, btn_start_settings_.h,
                      0.10f, 0.17f, 0.28f, 0.90f, 0.45f, 0.70f, 0.95f, 0.70f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("SET", btn_start_settings_.x + btn_start_settings_.w * 0.5f,
                           btn_start_settings_.y + btn_start_settings_.h * 0.5f, 2.5f * s, 0.92f, 0.96f, 1.0f, 1.0f);
    } else {
        // Real smooth draggable ANALOG JOYSTICK (SDF outer ring + crosshair ticks + glowing thumb knob).
        float d = joy_radius_ * 2.0f;
        draw_hud_rect(joy_cx_ - joy_radius_, joy_cy_ - joy_radius_, d, d,
                      0.05f, 0.12f, 0.22f, 0.42f, 0.48f, 0.82f, 1.0f, 0.88f, joy_radius_, 3.5f * s, 1);
        draw_hud_rect(joy_cx_ - joy_radius_ * 0.62f, joy_cy_ - 1.5f * s, joy_radius_ * 1.24f, 3.0f * s,
                      0.6f, 0.85f, 1.0f, 0.25f, 0,0,0,0, 0, 0, 0);
        draw_hud_rect(joy_cx_ - 1.5f * s, joy_cy_ - joy_radius_ * 0.62f, 3.0f * s, joy_radius_ * 1.24f,
                      0.6f, 0.85f, 1.0f, 0.25f, 0,0,0,0, 0, 0, 0);
        float knob_r = 34.0f * s;
        float kx = joy_cx_ + joy_out_x_ * (joy_radius_ * 0.68f);
        float ky = joy_cy_ + joy_out_y_ * (joy_radius_ * 0.68f);
        draw_hud_rect(kx - knob_r, ky - knob_r, knob_r * 2.0f, knob_r * 2.0f,
                      0.26f, 0.72f, 1.0f, joy_mag_ > 0.05f ? 0.92f : 0.72f,
                      0.85f, 0.97f, 1.0f, 0.95f, knob_r, 0.0f, 2);

        // Right-side thumb buttons.
        draw_hud_rect(btn_jump_.x, btn_jump_.y, btn_jump_.w, btn_jump_.h,
                      0.14f, 0.56f, 0.92f, 0.62f, 0.68f, 0.92f, 1.0f, 0.90f, btn_jump_.w * 0.5f, 3.0f * s, 1);
        draw_text_centered("JUMP", btn_jump_.x + btn_jump_.w * 0.5f, btn_jump_.y + btn_jump_.h * 0.5f, 2.2f * s, 1,1,1,1);

        draw_hud_rect(btn_sprint_.x, btn_sprint_.y, btn_sprint_.w, btn_sprint_.h,
                      sprint_toggle_ ? 0.20f : 0.08f, sprint_toggle_ ? 0.66f : 0.16f, sprint_toggle_ ? 0.48f : 0.28f, 0.76f,
                      0.55f, 0.85f, 1.0f, 0.78f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("SPRINT", btn_sprint_.x + btn_sprint_.w * 0.5f, btn_sprint_.y + btn_sprint_.h * 0.5f, 2.0f * s, 1,1,1,1);

        draw_hud_rect(btn_crouch_.x, btn_crouch_.y, btn_crouch_.w, btn_crouch_.h,
                      crouch_toggle_ ? 0.65f : 0.08f, crouch_toggle_ ? 0.45f : 0.16f, crouch_toggle_ ? 0.16f : 0.28f, 0.76f,
                      0.55f, 0.85f, 1.0f, 0.78f, 14.0f * s, 2.0f * s, 0);
        draw_text_centered("CROUCH", btn_crouch_.x + btn_crouch_.w * 0.5f, btn_crouch_.y + btn_crouch_.h * 0.5f, 2.0f * s, 1,1,1,1);

        // Top-right utility pills.
        draw_hud_rect(btn_cam_.x, btn_cam_.y, btn_cam_.w, btn_cam_.h,
                      0.07f, 0.14f, 0.25f, 0.78f, 0.45f, 0.78f, 1.0f, 0.75f, 10.0f * s, 2.0f * s, 0);
        draw_text_centered(first_person_ ? "1P" : "3P", btn_cam_.x + btn_cam_.w * 0.5f, btn_cam_.y + btn_cam_.h * 0.5f, 2.2f * s, 1,1,1,1);

        draw_hud_rect(btn_settings_.x, btn_settings_.y, btn_settings_.w, btn_settings_.h,
                      0.07f, 0.14f, 0.25f, 0.78f, 0.45f, 0.78f, 1.0f, 0.75f, 10.0f * s, 2.0f * s, 0);
        draw_text_centered("SET", btn_settings_.x + btn_settings_.w * 0.5f, btn_settings_.y + btn_settings_.h * 0.5f, 2.1f * s, 1,1,1,1);

        draw_hud_rect(btn_menu_.x, btn_menu_.y, btn_menu_.w, btn_menu_.h,
                      0.07f, 0.14f, 0.25f, 0.78f, 0.45f, 0.78f, 1.0f, 0.75f, 10.0f * s, 2.0f * s, 0);
        draw_text_centered("MENU", btn_menu_.x + btn_menu_.w * 0.5f, btn_menu_.y + btn_menu_.h * 0.5f, 2.0f * s, 1,1,1,1);

        // Top-left debug telemetry + stamina bar.
        char dbg[96];
        std::snprintf(dbg, sizeof(dbg), "%s  FPS:%d  STAM:%d", move_state_name(move_state_),
                      static_cast<int>(fps_ + 0.5f), static_cast<int>(stamina_ + 0.5f));
        draw_hud_rect(18.0f * s, 18.0f * s, 320.0f * s, 44.0f * s,
                      0.05f, 0.10f, 0.18f, 0.72f, 0.35f, 0.68f, 0.96f, 0.65f, 10.0f * s, 1.5f * s, 0);
        draw_text(dbg, 30.0f * s, 26.0f * s, 1.9f * s, 0.90f, 0.97f, 1.0f, 1.0f);
        draw_hud_rect(30.0f * s, 47.0f * s, 294.0f * s, 7.0f * s, 0.15f, 0.22f, 0.32f, 0.9f, 0,0,0,0, 3.0f * s, 0, 0);
        draw_hud_rect(30.0f * s, 47.0f * s, 294.0f * s * (stamina_ / 100.0f), 7.0f * s,
                      0.24f, 0.85f, 0.62f, 0.95f, 0,0,0,0, 3.0f * s, 0, 0);

        if (first_person_) {
            draw_hud_rect(w * 0.5f - 4.0f * s, h * 0.5f - 4.0f * s, 8.0f * s, 8.0f * s,
                          1.0f, 1.0f, 1.0f, 0.75f, 0,0,0,0, 4.0f * s, 0, 2);
        }
    }

    if (settings_open_) {
        float cw = 460.0f * s;
        float cx = w * 0.5f - cw * 0.5f;
        float cy = h * 0.5f - 160.0f * s;
        draw_hud_rect(0, 0, w, h, 0.01f, 0.02f, 0.05f, 0.60f, 0,0,0,0, 0, 0, 0);
        draw_hud_rect(cx, cy, cw, 320.0f * s, 0.07f, 0.12f, 0.22f, 0.95f, 0.35f, 0.72f, 1.0f, 0.90f, 18.0f * s, 2.5f * s, 0);
        draw_text_centered("SETTINGS", w * 0.5f, cy + 44.0f * s, 3.4f * s, 0.95f, 0.98f, 1.0f, 1.0f);
        draw_text_centered("GRAPHICS QUALITY", w * 0.5f, cy + 92.0f * s, 2.0f * s, 0.65f, 0.82f, 1.0f, 1.0f);
        const UiRect* qbtns[3] = {&btn_q_low_, &btn_q_bal_, &btn_q_high_};
        const char* qnames[3] = {"LOW", "BALANCED", "HIGH"};
        for (int i = 0; i < 3; ++i) {
            bool act = (quality_ == i);
            draw_hud_rect(qbtns[i]->x, qbtns[i]->y, qbtns[i]->w, qbtns[i]->h,
                          act ? 0.18f : 0.10f, act ? 0.58f : 0.17f, act ? 0.96f : 0.28f, 0.92f,
                          0.6f, 0.88f, 1.0f, 0.85f, 10.0f * s, 2.0f * s, 0);
            draw_text_centered(qnames[i], qbtns[i]->x + qbtns[i]->w * 0.5f, qbtns[i]->y + qbtns[i]->h * 0.5f, 1.9f * s, 1,1,1,1);
        }
        draw_hud_rect(btn_close_settings_.x, btn_close_settings_.y, btn_close_settings_.w, btn_close_settings_.h,
                      0.14f, 0.58f, 0.92f, 0.94f, 0.6f, 0.9f, 1.0f, 0.9f, 12.0f * s, 2.0f * s, 0);
        draw_text_centered("SAVE CLOSE", w * 0.5f, btn_close_settings_.y + btn_close_settings_.h * 0.5f, 2.3f * s, 1,1,1,1);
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
