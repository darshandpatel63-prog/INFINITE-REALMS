in vec3 v_world_pos;
in vec3 v_world_normal;
out vec4 fragColor;

uniform vec3 u_sun_dir;
uniform vec3 u_camera_pos;
uniform vec3 u_fog_color;
uniform float u_fog_density;
uniform float u_water_level;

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

    float nMacro = detailNoise(v_world_pos.xz * 0.06);
    float nMicro = detailNoise(v_world_pos.xz * 0.42);
    float texVar = (nMacro * 0.65 + nMicro * 0.35) - 0.5;

    // Multi-biome colors
    vec3 wetSand = vec3(0.46, 0.39, 0.28);
    vec3 drySand = vec3(0.74, 0.66, 0.48);
    vec3 grassLow = vec3(0.18, 0.44, 0.19);
    vec3 grassHigh = vec3(0.28, 0.52, 0.22);
    vec3 rockCol = vec3(0.38, 0.36, 0.34);
    vec3 snowCol = vec3(0.90, 0.94, 0.98);

    vec3 grass = mix(grassLow, grassHigh, clamp(nMacro * 1.1, 0.0, 1.0));
    vec3 albedo = mix(wetSand, drySand, smoothstep(-0.4, 1.0, h));
    albedo = mix(albedo, grass, smoothstep(1.2, 2.8, h));
    float rockMask = 1.0 - smoothstep(0.58, 0.80, slope);
    albedo = mix(albedo, rockCol + texVar * 0.12, rockMask);
    float snowMask = smoothstep(11.5, 16.5, h) * smoothstep(0.52, 0.78, slope);
    albedo = mix(albedo, snowCol, snowMask);
    albedo *= (1.0 + texVar * 0.16);

    // Subtle micro normal modulation for crisp realism
    vec3 Np = normalize(N + vec3((nMicro - 0.5) * 0.16, 0.0, (nMacro - 0.5) * 0.16));

    float ndl = max(dot(Np, L), 0.0);
    // Soft hemisphere sky/ground ambient bounce
    float hemi = clamp(N.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 ambient = mix(vec3(0.18, 0.19, 0.16), vec3(0.42, 0.54, 0.68), hemi) * 0.58;
    // Slight cavity darkening near waterline/valleys
    float ao = smoothstep(-2.0, 2.0, h) * 0.22 + 0.78;

    // Gentle snow/wet-sand specular
    vec3 H = normalize(L + V);
    float specPower = mix(18.0, 48.0, snowMask);
    float specStrength = mix(0.05, 0.25, max(snowMask, 1.0 - smoothstep(-0.2, 0.8, h)));
    float spec = pow(max(dot(Np, H), 0.0001), specPower) * specStrength * ndl;

    vec3 sunCol = vec3(1.0, 0.95, 0.86) * 1.18;
    vec3 color = albedo * (ambient * ao + sunCol * ndl) + sunCol * spec;

    // Atmospheric distance fog
    float fog = 1.0 - exp(-pow(max(dist * u_fog_density, 0.0001), 1.5));
    color = mix(color, u_fog_color, clamp(fog, 0.0, 1.0));

    // Gentle Reinhard-like tone curve + gamma
    color = color / (color + vec3(0.75)) * 1.48;
    fragColor = vec4(pow(clamp(color, 0.0001, 1.0), vec3(1.0 / 2.2)), 1.0);
}
