shader_type spatial;
render_mode blend_add, depth_draw_never, cull_front, unshaded;

uniform vec3 scatter_color : source_color = vec3(0.28, 0.58, 0.98);
uniform float density : hint_range(0.0, 1.0) = 0.85;
uniform float power : hint_range(1.0, 8.0) = 3.2;

void fragment() {
    float rim = pow(clamp(1.0 - dot(NORMAL, VIEW), 0.0, 1.0), power);
    ALBEDO = scatter_color * rim * density;
    ALPHA = rim * density;
}
