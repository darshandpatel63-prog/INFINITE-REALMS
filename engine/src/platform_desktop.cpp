#include "ir_engine.hpp"

#include <SDL2/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

struct Args {
    std::string autotest;
    std::string shot_dir = ".";
    int width = 1280;
    int height = 720;
};

Args parse_args(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        std::string s = argv[i];
        if (s.rfind("--autotest=", 0) == 0) a.autotest = s.substr(11);
        else if (s.rfind("--shot-dir=", 0) == 0) a.shot_dir = s.substr(11);
        else if (s.rfind("--width=", 0) == 0) a.width = std::atoi(s.substr(8).c_str());
        else if (s.rfind("--height=", 0) == 0) a.height = std::atoi(s.substr(9).c_str());
    }
    return a;
}

bool save_shot(const ir::InfiniteRealmsEngine& eng, const std::string& dir, const char* name) {
    std::filesystem::create_directories(dir);
    std::string path = dir + "/" + name;
    bool ok = eng.save_framebuffer_ppm(path);
    if (!ok) std::fprintf(stderr, "AUTOTEST_FAIL: failed to write %s\n", path.c_str());
    return ok;
}

int run_autotest_all(ir::InfiniteRealmsEngine& eng, SDL_Window* win, const Args& args) {
    constexpr float kFixedDt = 1.0f / 60.0f;
    auto tick = [&](int frames) {
        for (int i = 0; i < frames; ++i) {
            SDL_PumpEvents();
            eng.step(kFixedDt);
            eng.render();
            SDL_GL_SwapWindow(win);
        }
    };

    std::string save_dir = args.shot_dir + "/save_tmp";
    std::filesystem::remove_all(save_dir);
    std::filesystem::create_directories(save_dir);
    eng.set_save_dir(save_dir);

    // 1. Start screen cinematic orbit over Kite shuttle + beacons + ringed planet Aegis.
    eng.set_time_mode(1); // Bright Noon
    tick(8);
    if (eng.mode() != ir::ScreenMode::StartScreen) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: expected StartScreen\n");
        return 2;
    }
    if (!save_shot(eng, args.shot_dir, "g3_start_screen.ppm")) return 3;

    // 2. New Game -> kite shuttle & Mira Kest vista.
    eng.start_new_game();
    eng.set_camera_angles(0.28f, 0.22f);
    tick(10);
    if (!save_shot(eng, args.shot_dir, "g3_kite_mira.ppm")) return 4;

    // 3. G1 strict analog joystick drag check + Sprint/Jump check.
    float w = static_cast<float>(args.width);
    float h = static_cast<float>(args.height);
    float s = std::clamp(std::min(w / 1280.0f, h / 720.0f), 0.72f, 1.55f);
    float joy_r = 84.0f * s;
    float joy_cx = 36.0f * s + joy_r;
    float joy_cy = h - 34.0f * s - joy_r;

    eng.set_camera_angles(0.0f, 0.22f);
    ir::math::Vec3 start_pos = eng.player_pos();
    eng.on_pointer_down(1, joy_cx, joy_cy);
    eng.on_pointer_move(1, joy_cx + 8.0f * s, joy_cy - joy_r * 0.98f);
    bool saw_walk = false;
    float min_joy_y = 0.0f;
    for (int i = 0; i < 48; ++i) {
        SDL_PumpEvents();
        eng.step(kFixedDt);
        if (eng.rust_move_state() == 1 || eng.rust_move_state() == 2) saw_walk = true;
        if (eng.joystick_y() < min_joy_y) min_joy_y = eng.joystick_y();
        eng.render();
        SDL_GL_SwapWindow(win);
    }
    if (!save_shot(eng, args.shot_dir, "g1_world_joystick.ppm")) return 5;
    ir::math::Vec3 after_joy = eng.player_pos();
    float move_dist = std::sqrt((after_joy.x - start_pos.x) * (after_joy.x - start_pos.x) +
                                (after_joy.z - start_pos.z) * (after_joy.z - start_pos.z));
    eng.on_pointer_up(1, joy_cx, joy_cy);
    if (min_joy_y > -0.5f || move_dist < 1.8f || !saw_walk) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: joyY=%.3f dist=%.2f sawWalk=%d\n", min_joy_y, move_dist, saw_walk);
        return 6;
    }

    // Strict jump baseline reset right BEFORE trigger_jump.
    tick(6);
    float y_before_jump = eng.player_pos().y;
    float max_y = y_before_jump;
    bool saw_jump = false;
    eng.set_virtual_joystick(0.0f, -1.0f);
    eng.set_sprint_toggle(true);
    eng.trigger_jump();
    for (int i = 0; i < 54; ++i) {
        SDL_PumpEvents();
        eng.step(kFixedDt);
        if (eng.player_pos().y > max_y) max_y = eng.player_pos().y;
        if (eng.rust_move_state() == 3) saw_jump = true;
        eng.render();
        SDL_GL_SwapWindow(win);
    }
    eng.set_virtual_joystick(0.0f, 0.0f);
    eng.set_sprint_toggle(false);
    if (max_y <= y_before_jump + 0.5f || !saw_jump) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: yBefore=%.2f maxY=%.2f sawJump=%d\n", y_before_jump, max_y, saw_jump);
        return 7;
    }

    // 4. G2 Save v3 + primary file corruption + automatic backup recovery!
    eng.teleport_player(5.5f, 12.2f);
    tick(4);
    if (!eng.trigger_interact() || eng.crystal_shards() != 1) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g2]: expected crystal harvest (got %u)\n", eng.crystal_shards());
        return 8;
    }
    // Save twice so .bak holds valid v3 state from save #1, then corrupt primary save #2.
    eng.teleport_player(6.2f, 11.8f);
    eng.save_game();
    std::string primary = save_dir + "/slot0_v3.irsv";
    {
        std::fstream fs(primary, std::ios::binary | std::ios::in | std::ios::out);
        if (!fs) { std::fprintf(stderr, "AUTOTEST_FAIL [g2]: missing primary save\n"); return 9; }
        fs.seekp(20);
        char bad = 0x5A;
        fs.write(&bad, 1);
    }
    if (!eng.load_game() || !eng.backup_recovered() || eng.crystal_shards() != 1) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g2]: backup recovery failed bak=%d crystal=%u\n",
                     eng.backup_recovered() ? 1 : 0, eng.crystal_shards());
        return 10;
    }

    // 5. G3 Full Silent Relay Playthrough (Mira -> 3 Beacons -> 2 Cores -> Relay Dish -> Reload).
    eng.start_new_game();
    // Step 0: Talk to Mira
    auto mpos = ir::InfiniteRealmsEngine::mira_pos();
    eng.teleport_player(mpos.x + 1.4f, mpos.z + 1.4f);
    tick(4);
    if (!eng.trigger_interact() || eng.mission_stage() != 1) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g3]: Mira briefing failed stage=%u\n", eng.mission_stage());
        return 11;
    }
    // Step 1: Scan all 3 Survey Beacons
    for (int i = 0; i < 3; ++i) {
        auto bp = ir::InfiniteRealmsEngine::marker_pos(i);
        eng.teleport_player(bp.x, bp.z + 2.0f);
        tick(3);
        if (!eng.trigger_interact()) {
            std::fprintf(stderr, "AUTOTEST_FAIL [g3]: failed scanning marker %d\n", i);
            return 12;
        }
    }
    if (eng.mission_stage() != 2 || eng.scanned_mask() != 7u) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g3]: expected stage 2 scanned=7 got %u/%u\n", eng.mission_stage(), eng.scanned_mask());
        return 13;
    }

    // Capture golden sunset vista at the Relay Station before repairing!
    auto rpos = ir::InfiniteRealmsEngine::relay_dish_pos();
    eng.set_time_mode(2); // Golden Sunset
    eng.teleport_player(rpos.x + 0.5f, rpos.z + 9.2f);
    eng.set_camera_angles(0.05f, 0.14f);
    tick(8);
    if (!save_shot(eng, args.shot_dir, "g3_relay_sunset.ppm")) return 14;

    // Step 2: Repair both Relay Cores
    for (int i = 0; i < 2; ++i) {
        auto cp = ir::InfiniteRealmsEngine::core_pos(i);
        eng.teleport_player(cp.x, cp.z + 2.1f);
        tick(3);
        if (!eng.trigger_interact()) {
            std::fprintf(stderr, "AUTOTEST_FAIL [g3]: failed repairing core %d\n", i);
            return 15;
        }
    }
    if (eng.mission_stage() != 3 || eng.repaired_mask() != 3u) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g3]: expected stage 3 repaired=3 got %u/%u\n", eng.mission_stage(), eng.repaired_mask());
        return 16;
    }

    // Capture starry night vista showing ringed planet Aegis + beacons + restored green cores!
    eng.set_time_mode(3); // Starry Night
    eng.teleport_player(0.0f, 12.0f);
    eng.set_camera_angles(0.18f, -0.08f);
    tick(8);
    if (!save_shot(eng, args.shot_dir, "g3_night_vista.ppm")) return 17;

    // Step 3: Transmit signal at Relay Dish -> Mission Complete!
    eng.set_time_mode(1);
    eng.teleport_player(rpos.x, rpos.z + 3.0f);
    eng.set_camera_angles(0.0f, 0.08f);
    tick(4);
    if (!eng.trigger_interact() || eng.mission_stage() != 4 || eng.xp() < 250 || eng.alloy_plates() < 4) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g3]: transmit failed stage=%u xp=%u alloy=%u\n",
                     eng.mission_stage(), eng.xp(), eng.alloy_plates());
        return 18;
    }
    eng.teleport_player(rpos.x + 1.0f, rpos.z + 10.5f);
    eng.set_camera_angles(0.08f, 0.12f);
    tick(6);
    if (!save_shot(eng, args.shot_dir, "g3_mission_complete.ppm")) return 19;

    // Verify Save v3 persists mission completion cleanly on reload!
    eng.start_new_game();
    if (!eng.load_game() || eng.mission_stage() != 4 || eng.xp() < 250 || eng.alloy_plates() < 4) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g3]: completion reload failed stage=%u xp=%u alloy=%u\n",
                     eng.mission_stage(), eng.xp(), eng.alloy_plates());
        return 20;
    }

    std::printf(
        "AUTOTEST_PASS [g1g2g3]: joyY=%.3f moveDist=%.2fm yBeforeJump=%.2f jumpMaxY=%.2f bakRecovered=1 missionStage=%u xp=%u alloy=%u\n",
        min_joy_y, move_dist, y_before_jump, max_y, eng.mission_stage(), eng.xp(), eng.alloy_plates());
    std::fflush(stdout);
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    Args args = parse_args(argc, argv);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window* win = SDL_CreateWindow(
        "Infinite Realms (Native C++20/GLSL/Rust)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        args.width, args.height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
    if (!win) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(1);

    ir::InfiniteRealmsEngine engine;
    if (!engine.init(args.width, args.height)) {
        std::fprintf(stderr, "Engine init failed: %s\n", engine.last_error().c_str());
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    int exit_code = 0;
    if (args.autotest == "g1" || args.autotest == "g1g2g3") {
        exit_code = run_autotest_all(engine, win, args);
    } else if (!args.autotest.empty()) {
        std::fprintf(stderr, "Unknown autotest: %s\n", args.autotest.c_str());
        exit_code = 1;
    } else {
        engine.set_save_dir(".");
        bool running = true;
        Uint64 last_ticks = SDL_GetPerformanceCounter();
        double freq = static_cast<double>(SDL_GetPerformanceFrequency());

        while (running) {
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) running = false;
                else if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_RESIZED)
                    engine.resize(ev.window.data1, ev.window.data2);
                else if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
                    if (ev.key.keysym.sym == SDLK_v) engine.toggle_camera();
                    else if (ev.key.keysym.sym == SDLK_e) engine.trigger_interact();
                    else if (ev.key.keysym.sym == SDLK_ESCAPE) engine.toggle_settings();
                    else if (ev.key.keysym.sym == SDLK_SPACE) engine.trigger_jump();
                } else if (ev.type == SDL_MOUSEBUTTONDOWN)
                    engine.on_pointer_down(100 + ev.button.button, static_cast<float>(ev.button.x), static_cast<float>(ev.button.y));
                else if (ev.type == SDL_MOUSEMOTION)
                    engine.on_pointer_move(101, static_cast<float>(ev.motion.x), static_cast<float>(ev.motion.y));
                else if (ev.type == SDL_MOUSEBUTTONUP)
                    engine.on_pointer_up(100 + ev.button.button, static_cast<float>(ev.button.x), static_cast<float>(ev.button.y));
            }
            const Uint8* keys = SDL_GetKeyboardState(nullptr);
            float kx = 0.0f, ky = 0.0f;
            if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) kx -= 1.0f;
            if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) kx += 1.0f;
            if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) ky -= 1.0f;
            if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) ky += 1.0f;
            engine.set_key_state(kx, ky, keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT],
                                 keys[SDL_SCANCODE_C] || keys[SDL_SCANCODE_LCTRL], false);
            Uint64 now = SDL_GetPerformanceCounter();
            float dt = static_cast<float>((now - last_ticks) / freq);
            last_ticks = now;
            engine.step(dt);
            engine.render();
            SDL_GL_SwapWindow(win);
        }
    }

    engine.shutdown();
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return exit_code;
}
