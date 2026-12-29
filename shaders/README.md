# INFINITE REALMS — Cross-Platform Shaders

All shaders in this directory are authored without a `#version` line so the C++20 engine prepends:
- **Android (OpenGL ES 3.0):** `#version 300 es` + `precision highp float;`
- **Linux / Windows (OpenGL 3.3 Core):** `#version 330 core`

| Shader Pair | Purpose |
|---|---|
| `sky.vert` / `sky.frag` | Atmospheric Rayleigh gradient, glowing sun disc & halo, drifting layered clouds |
| `terrain.vert` / `terrain.frag` | Multi-biome Varuna-Minor terrain (wet sand, beach, lush grass, cliffs, snow peaks, fog) |
| `water.vert` / `water.frag` | Animated multi-wave ocean with Fresnel sky reflection, sun specular glint, shoreline foam |
| `lit.vert` / `lit.frag` | Stylized PBR-like shader with rim lighting, emissive glow, hemisphere fill & fog |
| `hud.vert` / `hud.frag` | Anti-aliased SDF rounded rects, rings, circles for analog joystick & mobile touch HUD |

## HLSL / Direct3D / Vulkan Note
Future Direct3D 12 or Vulkan backends can compile HLSL equivalents using `DXC` / `glslangValidator` behind the same engine uniform contract.
