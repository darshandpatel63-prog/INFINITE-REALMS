in vec3 v_world_pos;
in vec3 v_wave_normal;
out vec4 fragColor;

uniform vec3 u_sun_dir;
uniform vec3 u_sun_color;
uniform vec3 u_hemi_sky;
uniform vec3 u_camera_pos;
uniform vec3 u_fog_color;
uniform float u_fog_density;
uniform float u_time;

void main() {
    vec3 N = normalize(v_wave_normal);
    float r1 = sin(v_world_pos.x * 1.7 + u_time * 2.1 + v_world_pos.z * 1.3);
    float r2 = cos(v_world_pos.z * 2.3 - u_time * 1.8 + v_world_pos.x * 0.9);
    N = normalize(N + vec3(r1 * 0.055, 0.0, r2 * 0.055));

    vec3 V = normalize(u_camera_pos - v_world_pos);
    vec3 L = normalize(u_sun_dir);
    vec3 H = normalize(L + V);
    float dist = length(u_camera_pos - v_world_pos);

    float dayFactor = smoothstep(-0.15, 0.25, L.y);
    float fresnel = pow(max(1.0 - max(dot(N, V), 0.0), 0.0001), 3.8);
    vec3 deepCol = mix(vec3(0.01, 0.04, 0.10), vec3(0.02, 0.16, 0.30), dayFactor);
    vec3 shallowCol = mix(vec3(0.02, 0.10, 0.18), vec3(0.07, 0.48, 0.60), dayFactor);
    vec3 skyReflect = mix(u_fog_color, u_hemi_sky * 1.15, clamp(reflect(-V, N).y, 0.0, 1.0));

    float foamWave = smoothstep(0.62, 0.95, sin(v_world_pos.x * 0.28 + v_world_pos.z * 0.24 + u_time * 1.55));
    vec3 waterBase = mix(deepCol, shallowCol, clamp(fresnel * 1.35 + 0.18, 0.0, 1.0));
    vec3 color = mix(waterBase, skyReflect, clamp(fresnel * 0.88, 0.08, 0.85));
    color += mix(vec3(0.25, 0.35, 0.45), vec3(0.86, 0.96, 1.0), dayFactor) * foamWave * 0.06;

    float spec = pow(max(dot(N, H), 0.0001), 160.0);
    color += u_sun_color * spec * 2.1 * smoothstep(-0.06, 0.08, L.y);

    float fog = 1.0 - exp(-pow(max(dist * u_fog_density, 0.0001), 1.5));
    color = mix(color, u_fog_color, clamp(fog, 0.0, 1.0));

    fragColor = vec4(clamp(color, 0.0, 1.0), 0.88);
}
