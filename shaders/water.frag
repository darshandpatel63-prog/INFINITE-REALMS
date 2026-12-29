in vec3 v_world_pos;
in vec3 v_wave_normal;
out vec4 fragColor;

uniform vec3 u_sun_dir;
uniform vec3 u_camera_pos;
uniform vec3 u_fog_color;
uniform float u_fog_density;
uniform float u_time;

void main() {
    vec3 N = normalize(v_wave_normal);
    // Add crisp shimmering micro-ripples
    float r1 = sin(v_world_pos.x * 1.7 + u_time * 2.1 + v_world_pos.z * 1.3);
    float r2 = cos(v_world_pos.z * 2.3 - u_time * 1.8 + v_world_pos.x * 0.9);
    N = normalize(N + vec3(r1 * 0.045, 0.0, r2 * 0.045));

    vec3 V = normalize(u_camera_pos - v_world_pos);
    vec3 L = normalize(u_sun_dir);
    vec3 H = normalize(L + V);
    float dist = length(u_camera_pos - v_world_pos);

    float fresnel = pow(max(1.0 - max(dot(N, V), 0.0), 0.0001), 4.0);
    vec3 deepCol = vec3(0.02, 0.16, 0.30);
    vec3 shallowCol = vec3(0.07, 0.44, 0.56);
    vec3 skyReflect = mix(u_fog_color, vec3(0.22, 0.50, 0.85), clamp(reflect(-V, N).y, 0.0, 1.0));

    float shoreWave = smoothstep(0.65, 0.95, sin(v_world_pos.x * 0.25 + v_world_pos.z * 0.22 + u_time * 1.4));
    vec3 waterBase = mix(deepCol, shallowCol, clamp(fresnel * 1.4 + 0.18, 0.0, 1.0));
    vec3 color = mix(waterBase, skyReflect, clamp(fresnel * 0.85, 0.08, 0.82));
    color += vec3(0.85, 0.95, 1.0) * shoreWave * 0.04;

    // Crisp sun specular glitter path
    float spec = pow(max(dot(N, H), 0.0001), 140.0);
    color += vec3(1.0, 0.95, 0.82) * spec * 1.9;

    float fog = 1.0 - exp(-pow(max(dist * u_fog_density, 0.0001), 1.5));
    color = mix(color, u_fog_color, clamp(fog, 0.0, 1.0));

    fragColor = vec4(clamp(color, 0.0, 1.0), 0.88);
}
