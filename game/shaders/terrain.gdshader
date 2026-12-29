shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, diffuse_burley, specular_schlick_ggx;

uniform vec3 grass_color : source_color = vec3(0.24, 0.42, 0.22);
uniform vec3 rock_color : source_color = vec3(0.38, 0.36, 0.33);
uniform vec3 snow_color : source_color = vec3(0.86, 0.90, 0.94);
uniform float snow_height : hint_range(5.0, 80.0) = 16.0;
uniform float slope_threshold : hint_range(0.0, 1.0) = 0.72;

varying float v_world_y;
varying float v_slope;

void vertex() {
    vec4 world_pos = MODEL_MATRIX * vec4(VERTEX, 1.0);
    vec3 world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
    v_world_y = world_pos.y;
    v_slope = world_normal.y;
}

void fragment() {
    float rock_blend = 1.0 - smoothstep(slope_threshold - 0.12, slope_threshold + 0.08, v_slope);
    float snow_blend = smoothstep(snow_height - 3.0, snow_height + 4.0, v_world_y) * smoothstep(0.55, 0.8, v_slope);
    vec3 albedo = mix(grass_color, rock_color, rock_blend);
    albedo = mix(albedo, snow_color, snow_blend);
    ALBEDO = albedo;
    ROUGHNESS = mix(0.85, 0.65, snow_blend);
    METALLIC = 0.0;
}
