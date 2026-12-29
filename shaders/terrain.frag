in vec3 v_world_pos;
in vec3 v_world_normal;
out vec4 fragColor;

uniform vec3 u_sun_dir;
uniform vec3 u_sun_color;
uniform vec3 u_hemi_sky;
uniform vec3 u_hemi_ground;
uniform vec3 u_camera_pos;
uniform vec3 u_fog_color;
uniform float u_fog_density;
uniform float u_water_level;
uniform float u_time;

float hash21(vec2 p) {
    p = fract(p * vec2(234.34, 435.345));
    p += dot(p, p + 34.23);
    return fract(p.x * p.y);
}

float detailNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(
        mix(hash21(i), hash21(i + vec2(1.0, 0.0)), u.x),
        mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), u.x),
        u.y
    );
}

void main() {
    vec3 N = normalize(v_world_normal);
    vec3 L = normalize(u_sun_dir);
    vec3 V = normalize(u_camera_pos - v_world_pos);
    float dist = length(u_camera_pos - v_world_pos);

    float h = v_world_pos.y - u_water_level;
    float slope = N.y;

    float nMacro = detailNoise(v_world_pos.xz * 0.045);
    float nMid = detailNoise(v_world_pos.xz * 0.19);
    float nMicro = detailNoise(v_world_pos.xz * 0.72);
    float texVar = (nMacro * 0.50 + nMid * 0.30 + nMicro * 0.20) - 0.5;

    // Multi-biome colors with subtle sedimentary rock strata
    vec3 wetSand = vec3(0.40, 0.33, 0.24);
    vec3 drySand = vec3(0.76, 0.67, 0.49);
    vec3 grassLow = vec3(0.15, 0.40, 0.17);
    vec3 grassHigh = vec3(0.28, 0.52, 0.20);
    vec3 rockBase = vec3(0.36, 0.34, 0.33);
    float strata = sin(v_world_pos.y * 2.1 + nMacro * 3.0) * 0.06;
    vec3 rockCol = rockBase + vec3(strata, strata * 0.85, strata * 0.65);
    vec3 snowCol = vec3(0.92, 0.95, 0.99);

    vec3 grass = mix(grassLow, grassHigh, clamp(nMacro * 1.15 + nMid * 0.25, 0.0, 1.0));
    vec3 albedo = mix(wetSand, drySand, smoothstep(-0.35, 0.95, h));
    albedo = mix(albedo, grass, smoothstep(1.15, 2.7, h));
    float rockMask = 1.0 - smoothstep(0.56, 0.80, slope);
    albedo = mix(albedo, rockCol + texVar * 0.12, rockMask);
    float snowMask = smoothstep(10.5, 16.0, h) * smoothstep(0.50, 0.78, slope);
    albedo = mix(albedo, snowCol, snowMask);
    albedo *= (1.0 + texVar * 0.20);

    // Subtle shoreline wet-foam edge
    float shoreFoam = (1.0 - smoothstep(-0.08, 0.35, h)) * smoothstep(-0.35, -0.05, h);
    albedo = mix(albedo, vec3(0.84, 0.92, 0.96), shoreFoam * 0.35);

    // Micro-detail normal perturbation
    vec3 Np = normalize(N + vec3((nMicro - 0.5) * 0.20 + (nMid - 0.5) * 0.12, 0.0,
                                 (nMacro - 0.5) * 0.12 + (nMicro - 0.5) * 0.18));

    float ndl = max(dot(Np, L), 0.0);
    // Soft drifting cloud shadows across terrain
    float cloudShad = detailNoise(v_world_pos.xz * 0.022 + vec2(u_time * 0.04, u_time * 0.02));
    float sunAtten = mix(1.0, 0.62, smoothstep(0.52, 0.76, cloudShad));

    float hemi = clamp(N.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 ambient = mix(u_hemi_ground, u_hemi_sky, hemi) * 0.68;
    float ao = smoothstep(-2.0, 2.2, h) * 0.22 + 0.78;

    vec3 H = normalize(L + V);
    float specPower = mix(20.0, 56.0, snowMask);
    float specStrength = mix(0.05, 0.30, max(snowMask, 1.0 - smoothstep(-0.2, 0.8, h)));
    float spec = pow(max(dot(Np, H), 0.0001), specPower) * specStrength * ndl * sunAtten;

    vec3 color = albedo * (ambient * ao + u_sun_color * ndl * sunAtten) + u_sun_color * spec;

    float fog = 1.0 - exp(-pow(max(dist * u_fog_density, 0.0001), 1.5));
    color = mix(color, u_fog_color, clamp(fog, 0.0, 1.0));

    // ACES-inspired filmic curve + gamma
    vec3 num = color * (2.51 * color + 0.03);
    vec3 den = color * (2.43 * color + 0.59) + 0.14;
    fragColor = vec4(pow(clamp(num / den, 0.0001, 1.0), vec3(1.0 / 2.2)), 1.0);
}
