#include "ir_engine.hpp"

#include <SDL2/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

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
        if (s.rfind("--autotest=", 0) == 0) {
            a.autotest = s.substr(11);
        } else if (s.rfind("--shot-dir=", 0) == 0) {
            a.shot_dir = s.substr(11);
        } else if (s.rfind("--width=", 0) == 0) {
            a.width = std::atoi(s.substr(8).c_str());
        } else if (s.rfind("--height=", 0) == 0) {
            a.height = std::atoi(s.substr(9).c_str());
        }
    }
    return a;
}

bool save_shot(const ir::InfiniteRealmsEngine& eng, const std::string& dir, const char* name) {
    std::filesystem::create_directories(dir);
    std::string path = dir + "/" + name;
    bool ok = eng.save_framebuffer_ppm(path);
    if (!ok) {
        std::fprintf(stderr, "AUTOTEST_FAIL: failed to write %s\n", path.c_str());
    }
    return ok;
}

int run_autotest_g1(ir::InfiniteRealmsEngine& eng, SDL_Window* win, const Args& args) {
    constexpr float kFixedDt = 1.0f / 60.0f;
    auto tick = [&](int frames) {
        for (int i = 0; i < frames; ++i) {
            SDL_PumpEvents();
            eng.step(kFixedDt);
            eng.render();
            SDL_GL_SwapWindow(win);
        }
    };

    // 1. Start Screen over live 3D world.
    tick(6);
    if (eng.mode() != ir::ScreenMode::StartScreen) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: expected StartScreen initially\n");
        return 2;
    }
    if (!save_shot(eng, args.shot_dir, "g1_start_screen.ppm")) return 3;

    // 2. Click Play Guest -> Varuna-Minor 3P world.
    eng.enter_world();
    tick(12);
    if (eng.mode() != ir::ScreenMode::World) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: failed to enter World\n");
        return 4;
    }
    if (!save_shot(eng, args.shot_dir, "g1_world_3p.ppm")) return 5;

    // 3. Real pointer drag on the bottom-left SDF analog joystick.
    float w = static_cast<float>(args.width);
    float h = static_cast<float>(args.height);
    float s = std::min(w / 1280.0f, h / 720.0f);
    if (s < 0.72f) s = 0.72f;
    if (s > 1.55f) s = 1.55f;
    float joy_r = 84.0f * s;
    float joy_cx = 36.0f * s + joy_r;
    float joy_cy = h - 34.0f * s - joy_r;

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
    if (!save_shot(eng, args.shot_dir, "g1_world_joystick.ppm")) return 6;

    ir::math::Vec3 after_joy_pos = eng.player_pos();
    float dx = after_joy_pos.x - start_pos.x;
    float dz = after_joy_pos.z - start_pos.z;
    float move_dist = std::sqrt(dx * dx + dz * dz);
    eng.on_pointer_up(1, joy_cx, joy_cy);

    if (min_joy_y > -0.5f || move_dist < 1.8f || !saw_walk) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: joystick check failed joyY=%.3f moveDist=%.3f sawWalk=%d\n",
                     min_joy_y, move_dist, saw_walk ? 1 : 0);
        return 7;
    }

    // 4. Sprint + Jump: strictly reset baseline right BEFORE jump trigger!
    tick(6);
    float y_before_jump = eng.player_pos().y;
    float max_y_during_jump = y_before_jump;
    bool saw_jump = false;
    eng.set_virtual_joystick(0.0f, -1.0f);
    eng.set_sprint_toggle(true);
    eng.trigger_jump();
    for (int i = 0; i < 54; ++i) {
        SDL_PumpEvents();
        eng.step(kFixedDt);
        if (eng.player_pos().y > max_y_during_jump) max_y_during_jump = eng.player_pos().y;
        if (eng.rust_move_state() == 3) saw_jump = true;
        eng.render();
        SDL_GL_SwapWindow(win);
    }
    eng.set_virtual_joystick(0.0f, 0.0f);
    eng.set_sprint_toggle(false);

    if (max_y_during_jump <= y_before_jump + 0.5f || !saw_jump) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: jump check failed yBefore=%.3f maxY=%.3f sawJump=%d\n",
                     y_before_jump, max_y_during_jump, saw_jump ? 1 : 0);
        return 8;
    }

    // 5. Switch to 1P camera.
    eng.toggle_camera();
    tick(10);
    if (!eng.is_first_person()) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: expected 1P camera mode\n");
        return 9;
    }
    if (!save_shot(eng, args.shot_dir, "g1_world_1p.ppm")) return 10;

    // 6. Open Settings and switch quality to Low (0).
    eng.toggle_settings();
    eng.set_quality_level(0);
    tick(4);
    if (!eng.settings_open() || eng.quality_level() != 0) {
        std::fprintf(stderr, "AUTOTEST_FAIL [g1]: settings check failed\n");
        return 11;
    }
    if (!save_shot(eng, args.shot_dir, "g1_settings.ppm")) return 12;

    std::printf(
        "AUTOTEST_PASS [g1]: joyY=%.3f moveDist=%.2fm sawWalk=%d yBeforeJump=%.2f jumpMaxY=%.2f sawJump=%d quality=%d\n",
        min_joy_y, move_dist, saw_walk ? 1 : 0, y_before_jump, max_y_during_jump, saw_jump ? 1 : 0,
        eng.quality_level());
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
        "Infinite Realms (Native C++20/GL3.3/Rust)",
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
        std::fprintf(stderr, "Engine init failed\n");
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    int exit_code = 0;
    if (args.autotest == "g1") {
        exit_code = run_autotest_g1(engine, win, args);
    } else if (!args.autotest.empty()) {
        std::fprintf(stderr, "Unknown autotest: %s\n", args.autotest.c_str());
        exit_code = 1;
    } else {
        bool running = true;
        Uint64 last_ticks = SDL_GetPerformanceCounter();
        double freq = static_cast<double>(SDL_GetPerformanceFrequency());

        while (running) {
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) {
                    running = false;
                } else if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_RESIZED) {
                    engine.resize(ev.window.data1, ev.window.data2);
                } else if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
                    if (ev.key.keysym.sym == SDLK_v) engine.toggle_camera();
                    else if (ev.key.keysym.sym == SDLK_ESCAPE) engine.toggle_settings();
                    else if (ev.key.keysym.sym == SDLK_SPACE) engine.trigger_jump();
                } else if (ev.type == SDL_MOUSEBUTTONDOWN) {
                    engine.on_pointer_down(100 + ev.button.button,
                                           static_cast<float>(ev.button.x),
                                           static_cast<float>(ev.button.y));
                } else if (ev.type == SDL_MOUSEMOTION) {
                    engine.on_pointer_move(101, static_cast<float>(ev.motion.x),
                                           static_cast<float>(ev.motion.y));
                } else if (ev.type == SDL_MOUSEBUTTONUP) {
                    engine.on_pointer_up(100 + ev.button.button,
                                         static_cast<float>(ev.button.x),
                                         static_cast<float>(ev.button.y));
                }
            }

            const Uint8* keys = SDL_GetKeyboardState(nullptr);
            float kx = 0.0f, ky = 0.0f;
            if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) kx -= 1.0f;
            if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) kx += 1.0f;
            if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) ky -= 1.0f;
            if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) ky += 1.0f;
            bool sprint = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
            bool crouch = keys[SDL_SCANCODE_C] || keys[SDL_SCANCODE_LCTRL];
            engine.set_key_state(kx, ky, sprint, crouch, false);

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
