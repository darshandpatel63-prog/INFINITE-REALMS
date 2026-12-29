layout(location = 0) in vec3 a_pos;
uniform mat4 u_mvp;
uniform mat4 u_model;
uniform float u_time;

out vec3 v_world_pos;
out vec3 v_wave_normal;

void main() {
    vec4 wp = u_model * vec4(a_pos, 1.0);
    float w1 = sin(wp.x * 0.14 + u_time * 1.25) * cos(wp.z * 0.11 + u_time * 0.95);
    float w2 = sin(wp.x * 0.31 - wp.z * 0.23 + u_time * 1.85);
    wp.y += w1 * 0.16 + w2 * 0.06;

    float dx = cos(wp.x * 0.14 + u_time * 1.25) * 0.14 * 0.16 * cos(wp.z * 0.11 + u_time * 0.95)
             + cos(wp.x * 0.31 - wp.z * 0.23 + u_time * 1.85) * 0.31 * 0.06;
    float dz = -sin(wp.x * 0.14 + u_time * 1.25) * sin(wp.z * 0.11 + u_time * 0.95) * 0.11 * 0.16
             - cos(wp.x * 0.31 - wp.z * 0.23 + u_time * 1.85) * 0.23 * 0.06;
    v_wave_normal = normalize(vec3(-dx * 2.2, 1.0, -dz * 2.2));
    v_world_pos = wp.xyz;
    gl_Position = u_mvp * vec4(a_pos.x, wp.y - (u_model[3][1]), a_pos.z, 1.0);
}
