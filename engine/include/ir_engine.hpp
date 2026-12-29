#ifndef IR_ENGINE_HPP
#define IR_ENGINE_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "ir_math.hpp"

namespace ir {

enum class ScreenMode {
    StartScreen,
    World,
};

struct UiRect {
    float x, y, w, h;
    bool contains(float px, float py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct MeshHandle {
    uint32_t vao = 0;
    uint32_t vbo = 0;
    uint32_t ebo = 0;
    int32_t index_count = 0;
};

struct WorldProp {
    ir::math::Vec3 pos;
    float scale;
    float yaw;
    int kind; // 0 = rock, 1 = pine trunk, 2 = pine tier, 3 = beacon pylon, 4 = beacon ring
};

class InfiniteRealmsEngine {
public:
    bool init(int width, int height);
    void resize(int width, int height);
    void shutdown();

    void step(float raw_dt);
    void render();

    // Multi-touch & pointer input (shared by Android GLSurfaceView and Desktop SDL2).
    void on_pointer_down(int pointer_id, float x, float y);
    void on_pointer_move(int pointer_id, float x, float y);
    void on_pointer_up(int pointer_id, float x, float y);

    // Keyboard input for desktop play.
    void set_key_state(float move_x, float move_y, bool sprint, bool crouch, bool jump);
    void toggle_camera();
    void toggle_settings();
    void enter_world();

    // Autotest screenshot capture (writes binary PPM P6, converted to PNG in CI).
    bool save_framebuffer_ppm(const std::string& path) const;
    const std::string& last_error() const { return last_error_; }

    // State getters for scripted tests.
    ScreenMode mode() const { return mode_; }
    ir::math::Vec3 player_pos() const { return player_pos_; }
    bool is_first_person() const { return first_person_; }
    bool settings_open() const { return settings_open_; }
    uint32_t rust_move_state() const { return move_state_; }
    float stamina() const { return stamina_; }
    float joystick_x() const { return joy_out_x_; }
    float joystick_y() const { return joy_out_y_; }
    int quality_level() const { return quality_; }
    void set_quality_level(int q) { quality_ = q < 0 ? 0 : (q > 2 ? 2 : q); }
    void set_virtual_joystick(float nx, float ny);
    void trigger_jump() { jump_queued_ = true; }
    void set_sprint_toggle(bool v) { sprint_toggle_ = v; }
    void set_crouch_toggle(bool v) { crouch_toggle_ = v; }
    void set_camera_angles(float yaw, float pitch) { cam_yaw_ = yaw; cam_pitch_ = pitch; }

    static float sample_terrain_height(float x, float z);

private:
    bool init_shaders();
    void build_geometry();
    void build_hud_quad();
    void update_layout();
    void draw_hud_rect(float x, float y, float w, float h, float r, float g, float b, float a,
                       float br, float bg, float bb, float ba, float radius, float bw, int mode);
    void draw_text(const char* text, float x, float y, float scale, float r, float g, float b, float a);
    void draw_text_centered(const char* text, float cx, float cy, float scale, float r, float g, float b, float a);
    void draw_mesh(const MeshHandle& mesh, const ir::math::Mat4& model, const ir::math::Mat4& vp,
                   ir::math::Vec3 albedo, ir::math::Vec3 emissive, float roughness,
                   ir::math::Vec3 sun_dir, ir::math::Vec3 cam_pos, ir::math::Vec3 fog_col, float fog_dens);

    int width_ = 1280;
    int height_ = 720;
    bool initialized_ = false;
    std::string last_error_;
    ScreenMode mode_ = ScreenMode::StartScreen;
    bool settings_open_ = false;
    bool first_person_ = false;
    int quality_ = 2; // 0 Low, 1 Balanced, 2 High
    float look_sens_ = 0.0055f;

    float time_ = 0.0f;
    float fps_ = 60.0f;
    float frame_ms_ = 16.6f;

    // Rust-driven player simulation state (single source of truth in core/src/movement.rs).
    ir::math::Vec3 player_pos_{0.0f, 0.2f, 18.0f};
    float player_vel_y_ = 0.0f;
    float player_yaw_ = 0.0f;
    bool grounded_ = true;
    uint32_t move_state_ = 0;
    float stamina_ = 100.0f;
    float anim_phase_ = 0.0f;

    // Camera orbit angles.
    float cam_yaw_ = 0.0f;
    float cam_pitch_ = 0.24f;

    // Controls state (touch + keyboard).
    int joy_pointer_ = -1;
    int look_pointer_ = -1;
    float last_look_x_ = 0.0f;
    float last_look_y_ = 0.0f;
    float joy_out_x_ = 0.0f;
    float joy_out_y_ = 0.0f;
    float joy_mag_ = 0.0f;
    float key_move_x_ = 0.0f;
    float key_move_y_ = 0.0f;
    bool key_sprint_ = false;
    bool key_crouch_ = false;
    bool sprint_toggle_ = false;
    bool crouch_toggle_ = false;
    bool jump_queued_ = false;

    // HUD geometry in pixels (computed on resize).
    float joy_cx_ = 160.0f, joy_cy_ = 560.0f, joy_radius_ = 92.0f;
    UiRect btn_play_{}, btn_start_settings_{};
    UiRect btn_jump_{}, btn_sprint_{}, btn_crouch_{}, btn_cam_{}, btn_settings_{}, btn_menu_{};
    UiRect btn_q_low_{}, btn_q_bal_{}, btn_q_high_{}, btn_close_settings_{};

    // GL handles.
    uint32_t prog_sky_ = 0;
    uint32_t prog_terrain_ = 0;
    uint32_t prog_water_ = 0;
    uint32_t prog_lit_ = 0;
    uint32_t prog_hud_ = 0;
    uint32_t sky_vao_ = 0, sky_vbo_ = 0;
    uint32_t hud_vao_ = 0, hud_vbo_ = 0;

    MeshHandle mesh_terrain_{};
    MeshHandle mesh_water_{};
    MeshHandle mesh_cube_{};
    MeshHandle mesh_sphere_{};
    MeshHandle mesh_cone_{};
    MeshHandle mesh_cyl_{};

    std::vector<WorldProp> props_;
};

} // namespace ir

#endif
