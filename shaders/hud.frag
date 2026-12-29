in vec2 v_local;
in vec2 v_size;
out vec4 fragColor;

uniform vec4 u_color;
uniform vec4 u_border_color;
uniform float u_radius;
uniform float u_border_width;
uniform int u_mode; // 0 = filled rounded rect, 1 = ring (joystick base), 2 = solid circle (knob)

float sdRoundBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

void main() {
    vec2 halfSize = v_size * 0.5;
    vec2 p = v_local - halfSize;

    if (u_mode == 1) {
        float outerR = min(halfSize.x, halfSize.y) - 1.0;
        float dist = length(p);
        float fillMask = 1.0 - smoothstep(outerR - 1.5, outerR + 0.5, dist);
        float ringDist = abs(dist - (outerR - u_border_width * 0.5));
        float ringMask = 1.0 - smoothstep(u_border_width * 0.5 - 1.0, u_border_width * 0.5 + 1.0, ringDist);
        vec4 col = mix(vec4(u_color.rgb, u_color.a * fillMask), vec4(u_border_color.rgb, u_border_color.a), ringMask);
        fragColor = col;
        return;
    }

    if (u_mode == 2) {
        float r = min(halfSize.x, halfSize.y) - 1.0;
        float d = length(p) - r;
        float mask = 1.0 - smoothstep(-1.5, 1.0, d);
        float glow = smoothstep(-r, 0.0, d) * 0.25;
        vec3 rgb = u_color.rgb + u_border_color.rgb * glow;
        fragColor = vec4(rgb, u_color.a * mask);
        return;
    }

    float r = min(u_radius, min(halfSize.x, halfSize.y));
    float d = sdRoundBox(p, halfSize, r);
    float outer = 1.0 - smoothstep(-0.75, 1.0, d);
    float inner = 1.0 - smoothstep(-u_border_width - 0.75, -u_border_width + 0.75, d);
    vec4 col = mix(u_border_color, u_color, inner);
    col.a *= outer;
    fragColor = col;
}
