in vec3 v_world_pos;
in vec3 v_world_normal;
out vec4 fragColor;

uniform vec3 u_albedo;
uniform vec3 u_emissive;
uniform float u_roughness;
uniform float u_alpha;
uniform vec3 u_sun_dir;
uniform vec3 u_sun_color;
uniform vec3 u_hemi_sky;
uniform vec3 u_hemi_ground;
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
    vec3 ambient = mix(u_hemi_ground, u_hemi_sky, hemi) * 0.72;

    float shininess = mix(112.0, 10.0, clamp(u_roughness, 0.0, 1.0));
    float spec = pow(max(dot(N, H), 0.0001), shininess) * (1.0 - u_roughness) * 0.75 * ndl;
    float rim = pow(max(1.0 - max(dot(N, V), 0.0), 0.0001), 3.0) * 0.24;

    vec3 color = u_albedo * (ambient + u_sun_color * ndl)
               + u_sun_color * spec
               + u_hemi_sky * rim
               + u_emissive;

    float fog = 1.0 - exp(-pow(max(dist * u_fog_density, 0.0001), 1.5));
    color = mix(color, u_fog_color, clamp(fog, 0.0, 1.0));

    vec3 num = color * (2.51 * color + 0.03);
    vec3 den = color * (2.43 * color + 0.59) + 0.14;
    fragColor = vec4(pow(clamp(num / den, 0.0001, 1.0), vec3(1.0 / 2.2)), u_alpha);
}
