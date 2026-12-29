layout(location = 0) in vec2 a_pos;
layout(location = 1) in vec2 a_uv;

uniform vec2 u_screen;
uniform vec4 u_rect; // x, y, w, h in pixels

out vec2 v_local;
out vec2 v_size;

void main() {
    vec2 px = u_rect.xy + a_pos * u_rect.zw;
    v_local = a_uv * u_rect.zw;
    v_size = u_rect.zw;
    vec2 ndc = (px / u_screen) * 2.0 - 1.0;
    gl_Position = vec4(ndc.x, -ndc.y, 0.0, 1.0);
}
