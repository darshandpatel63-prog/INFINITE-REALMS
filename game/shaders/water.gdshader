shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 shallow_color : source_color = vec3(0.08, 0.42, 0.56);
uniform vec3 deep_color : source_color = vec3(0.02, 0.14, 0.28);
uniform float wave_speed : hint_range(0.1, 3.0) = 0.7;
uniform float wave_height : hint_range(0.0, 0.5) = 0.08;

void vertex() {
    float wave = sin(VERTEX.x * 0.22 + TIME * wave_speed) * cos(VERTEX.z * 0.19 + TIME * wave_speed * 0.8);
    VERTEX.y += wave * wave_height;
}

void fragment() {
    float fresnel = pow(1.0 - max(dot(NORMAL, VIEW), 0.0), 3.0);
    ALBEDO = mix(deep_color, shallow_color, clamp(fresnel + 0.25, 0.0, 1.0));
    ROUGHNESS = 0.18;
    METALLIC = 0.05;
    ALPHA = 0.84;
}
