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

enum class InteractKind {
    None,
    TalkMira,
    ScanMarker,
    RepairCore,
    TransmitDish,
    HarvestCrystal,
    HarvestOre,
};

struct UiRect {
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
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
    int kind; // 0 = rock, 1 = pine trunk, 2 = pine tier, 3 = bush tuft
};

struct ResourceNode {
    ir::math::Vec3 pos;
    bool is_crystal;
    int index;
};

struct InteractTarget {
    InteractKind kind = InteractKind::None;
    int index = -1;
    float dist = 999.0f;
    const char* label = "";
};

struct SkyLocs {
    int inv_vp = -1, sun_dir = -1, time = -1, cloud_amount = -1;
};
struct TerrainLocs {
    int mvp = -1, model = -1, sun_dir = -1, sun_color = -1, hemi_sky = -1, hemi_ground = -1;
    int cam_pos = -1, fog_color = -1, fog_density = -1, water_level = -1, time = -1;
};
struct WaterLocs {
    int mvp = -1, model = -1, sun_dir = -1, sun_color = -1, hemi_sky = -1;
    int cam_pos = -1, fog_color = -1, fog_density = -1, time = -1;
};
struct LitLocs {
    int mvp = -1, model = -1, albedo = -1, emissive = -1, roughness = -1, alpha = -1;
    int sun_dir = -1, sun_color = -1, hemi_sky = -1, hemi_ground = -1;
    int cam_pos = -1, fog_color = -1, fog_density = -1;
};
struct HudLocs {
    int screen = -1, rect = -1, color = -1, border_color = -1, radius = -1, border_width = -1, mode = -1;
};

struct EnvLighting {
    ir::math::Vec3 sun_dir;
    ir::math::Vec3 sun_color;
    ir::math::Vec3 hemi_sky;
    ir::math::Vec3 hemi_ground;
    ir::math::Vec3 fog_color;
    float fog_density;
    float night_factor;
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

    // Keyboard & action controls.
    void set_key_state(float move_x, float move_y, bool sprint, bool crouch, bool jump);
    void toggle_camera();
    void toggle_settings();
    void enter_world(bool continue_save = false);
    void start_new_game();
    bool trigger_interact();

    // Save v3 persistence (G2) backed by Rust core/.
    void set_save_dir(const std::string& dir);
    bool has_save_file() const;
    bool save_game();
    bool load_game();

    // Haptics signal consumed by Kotlin host after jumps/interactions/rewards.
    bool consume_haptic_event();

    // Autotest screenshot capture & diagnostics.
    bool save_framebuffer_ppm(const std::string& path) const;
    const std::string& last_error() const { return last_error_; }

    // State getters & helpers for scripted tests (G1/G2/G3).
    ScreenMode mode() const { return mode_; }
    ir::math::Vec3 player_pos() const { return player_pos_; }
    void teleport_player(float x, float z);
    bool is_first_person() const { return first_person_; }
    bool settings_open() const { return settings_open_; }
    uint32_t rust_move_state() const { return move_state_; }
    float stamina() const { return stamina_; }
    float joystick_x() const { return joy_out_x_; }
    float joystick_y() const { return joy_out_y_; }
    int quality_level() const { return quality_; }
    int time_mode() const { return time_mode_; }
    void set_quality_level(int q) { quality_ = q < 0 ? 0 : (q > 2 ? 2 : q); }
    void set_time_mode(int m);
    void set_day_time(float t) { day_time_ = t; }
    void set_virtual_joystick(float nx, float ny);
    void trigger_jump() { jump_queued_ = true; haptic_queued_ = true; }
    void set_sprint_toggle(bool v) { sprint_toggle_ = v; }
    void set_crouch_toggle(bool v) { crouch_toggle_ = v; }
    void set_camera_angles(float yaw, float pitch) { cam_yaw_ = yaw; cam_pitch_ = pitch; }

    // Mission & inventory getters (G2/G3).
    uint32_t mission_stage() const { return mission_stage_; }
    uint32_t scanned_mask() const { return scanned_mask_; }
    uint32_t repaired_mask() const { return repaired_mask_; }
    uint32_t transmitted() const { return transmitted_; }
    uint32_t xp() const { return xp_; }
    uint32_t alloy_plates() const { return alloy_plates_; }
    uint32_t crystal_shards() const { return crystal_shards_; }
    uint32_t iron_ore() const { return iron_ore_; }
    bool backup_recovered() const { return backup_recovered_; }
    const std::string& toast_text() const { return toast_text_; }

    static float sample_terrain_height(float x, float z);
    static ir::math::Vec3 mira_pos();
    static ir::math::Vec3 shuttle_pos();
    static ir::math::Vec3 marker_pos(int idx);
    static ir::math::Vec3 core_pos(int idx);
    static ir::math::Vec3 relay_dish_pos();

private:
    bool init_shaders();
    void cache_uniforms();
    void build_geometry();
    void build_hud_quad();
    void update_layout();
    void refresh_mission_state();
    void show_toast(const std::string& msg, float duration = 3.6f);
    EnvLighting compute_lighting() const;
    InteractTarget find_interact_target() const;
    ir::math::Vec3 active_objective_pos() const;

    void draw_hud_rect(float x, float y, float w, float h, float r, float g, float b, float a,
                       float br, float bg, float bb, float ba, float radius, float bw, int mode);
    void draw_text(const char* text, float x, float y, float scale, float r, float g, float b, float a);
    void draw_text_centered(const char* text, float cx, float cy, float scale, float r, float g, float b, float a);
    void draw_mesh(const MeshHandle& mesh, const ir::math::Mat4& model, const ir::math::Mat4& vp,
                   ir::math::Vec3 albedo, ir::math::Vec3 emissive, float roughness,
                   const EnvLighting& env, ir::math::Vec3 cam_pos, float alpha = 1.0f);
    void render_kite_shuttle(const ir::math::Mat4& vp, const EnvLighting& env, ir::math::Vec3 cam_pos);
    void render_relay_station(const ir::math::Mat4& vp, const EnvLighting& env, ir::math::Vec3 cam_pos);
    void render_mira_npc(const ir::math::Mat4& vp, const EnvLighting& env, ir::math::Vec3 cam_pos);
    void render_character(const ir::math::Mat4& vp, const EnvLighting& env, ir::math::Vec3 cam_pos);

    int width_ = 1280;
    int height_ = 720;
    bool initialized_ = false;
    std::string last_error_;
    std::string save_path_;

    ScreenMode mode_ = ScreenMode::StartScreen;
    bool settings_open_ = false;
    bool first_person_ = false;
    int quality_ = 2;    // 0 Low, 1 Balanced, 2 High
    int time_mode_ = 1;  // 0 Auto, 1 Noon, 2 Sunset, 3 Night
    float day_time_ = 0.24f;
    float look_sens_ = 0.0055f;

    float time_ = 0.0f;
    float playtime_sec_ = 0.0f;
    float fps_ = 60.0f;
    bool haptic_queued_ = false;

    // Toast notification banner.
    std::string toast_text_;
    float toast_timer_ = 0.0f;
    bool backup_recovered_ = false;

    // Rust-driven player simulation state (single source of truth in core/).
    ir::math::Vec3 player_pos_{0.0f, 0.6f, 18.0f};
    float player_vel_y_ = 0.0f;
    float player_yaw_ = 0.0f;
    bool grounded_ = true;
    uint32_t move_state_ = 0;
    float health_ = 100.0f;
    float stamina_ = 100.0f;
    float oxygen_ = 100.0f;
    float anim_phase_ = 0.0f;

    // G3 Silent Relay mission + inventory (evaluated authoritatively by Rust core/).
    uint32_t mission_briefed_ = 0;
    uint32_t mission_stage_ = 0;
    uint32_t scanned_mask_ = 0;
    uint32_t repaired_mask_ = 0;
    uint32_t transmitted_ = 0;
    uint32_t collected_mask_ = 0;
    uint32_t xp_ = 0;
    uint32_t alloy_plates_ = 0;
    uint32_t crystal_shards_ = 0;
    uint32_t iron_ore_ = 0;
    bool mission_reward_granted_ = false;

    // Camera orbit angles.
    float cam_yaw_ = 0.0f;
    float cam_pitch_ = 0.22f;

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
    float joy_cx_ = 120.0f, joy_cy_ = 600.0f, joy_radius_ = 84.0f;
    UiRect btn_play_{}, btn_continue_{}, btn_start_settings_{};
    UiRect btn_jump_{}, btn_act_{}, btn_sprint_{}, btn_crouch_{};
    UiRect btn_cam_{}, btn_save_{}, btn_settings_{}, btn_menu_{};
    UiRect btn_q_low_{}, btn_q_bal_{}, btn_q_high_{};
    UiRect btn_t_auto_{}, btn_t_noon_{}, btn_t_sunset_{}, btn_t_night_{};
    UiRect btn_close_settings_{};

    // GL handles & cached uniforms.
    uint32_t prog_sky_ = 0, prog_terrain_ = 0, prog_water_ = 0, prog_lit_ = 0, prog_hud_ = 0;
    SkyLocs sky_loc_{};
    TerrainLocs ter_loc_{};
    WaterLocs wat_loc_{};
    LitLocs lit_loc_{};
    HudLocs hud_loc_{};

    uint32_t sky_vao_ = 0, sky_vbo_ = 0;
    uint32_t hud_vao_ = 0, hud_vbo_ = 0;

    MeshHandle mesh_terrain_{};
    MeshHandle mesh_water_{};
    MeshHandle mesh_cube_{};
    MeshHandle mesh_sphere_{};
    MeshHandle mesh_cone_{};
    MeshHandle mesh_cyl_{};
    MeshHandle mesh_disc_{};
    MeshHandle mesh_octa_{};

    std::vector<WorldProp> props_;
    std::vector<ResourceNode> nodes_;
    std::vector<ir::math::Vec3> motes_;
};

} // namespace ir

#endif
