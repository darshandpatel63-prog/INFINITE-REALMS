in vec3 v_world_pos;
in vec3 v_world_normal;
out vec4 fragColor;

uniform vec3 u_albedo;
uniform vec3 u_emissive;
uniform float u_roughness;
uniform vec3 u_sun_dir;
uniform vec3 u_camera_pos;
uniform vec3 u_fog_color;
uniform float u_fog_density;

void main() {
    vec3 N = normalize(v_world_normal);
    vec3 L = normalize(u_sun_dir);
    vec3 V = normalize(u_camera_pos - v_world_pos);
    vec3 H = normalize(L + V);
    float dist = length(u_camera_pos - v_world_pos);

    float ndl = max(dot(N, L), 0.0);
    float hemi = clamp(N.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 ambient = mix(vec3(0.20, 0.22, 0.24), vec3(0.45, 0.56, 0.72), hemi) * 0.62;

    float shininess = mix(96.0, 12.0, clamp(u_roughness, 0.0, 1.0));
    float spec = pow(max(dot(N, H), 0.0001), shininess) * (1.0 - u_roughness) * 0.65 * ndl;
    float rim = pow(max(1.0 - max(dot(N, V), 0.0), 0.0001), 3.0) * 0.22;

    vec3 sunCol = vec3(1.0, 0.95, 0.86) * 1.15;
    vec3 color = u_albedo * (ambient + sunCol * ndl) + sunCol * spec + vec3(0.55, 0.78, 1.0) * rim + u_emissive;

    float fog = 1.0 - exp(-pow(max(dist * u_fog_density, 0.0001), 1.5));
    color = mix(color, u_fog_color, clamp(fog, 0.0, 1.0));
    color = color / (color + vec3(0.75)) * 1.45;
    fragColor = vec4(pow(clamp(color, 0.0001, 1.0), vec3(1.0 / 2.2)), 1.0);
}
