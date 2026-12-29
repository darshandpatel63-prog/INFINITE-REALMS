in vec2 v_ndc;
out vec4 fragColor;

uniform mat4 u_inv_view_proj;
uniform vec3 u_sun_dir;
uniform float u_time;
uniform float u_cloud_amount;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(
        mix(hash21(i), hash21(i + vec2(1.0, 0.0)), u.x),
        mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), u.x),
        u.y
    );
}

float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.5;
    mat2 rot = mat2(0.80, 0.60, -0.60, 0.80);
    for (int i = 0; i < 4; i++) {
        v += a * noise(p);
        p = rot * p * 2.05;
        a *= 0.5;
    }
    return v;
}

void main() {
    vec4 worldFar = u_inv_view_proj * vec4(v_ndc, 1.0, 1.0);
    vec3 dir = normalize(worldFar.xyz / max(abs(worldFar.w), 0.0001));
    vec3 sunDir = normalize(u_sun_dir);

    float elev = clamp(dir.y, 0.0, 1.0);
    vec3 zenithCol = vec3(0.08, 0.24, 0.58);
    vec3 midCol = vec3(0.26, 0.54, 0.85);
    vec3 horizonCol = vec3(0.76, 0.86, 0.96);

    vec3 sky = mix(horizonCol, midCol, pow(max(elev, 0.0001), 0.45));
    sky = mix(sky, zenithCol, pow(max(elev, 0.0001), 1.15));

    // Warm sun-side atmospheric scatter
    float sunDot = max(dot(dir, sunDir), 0.0);
    sky += vec3(1.0, 0.72, 0.42) * pow(max(sunDot, 0.0001), 6.0) * 0.38;
    sky += vec3(1.0, 0.92, 0.75) * pow(max(sunDot, 0.0001), 64.0) * 0.85;
    // Crisp glowing sun disc
    float disc = smoothstep(0.9985, 0.9993, sunDot);
    sky = mix(sky, vec3(1.8, 1.65, 1.35), disc);

    // Drifting layered clouds above the horizon
    if (dir.y > 0.03) {
        vec2 uv = dir.xz / (dir.y + 0.14) * 1.45;
        uv += vec2(u_time * 0.018, u_time * 0.009);
        float c1 = fbm(uv);
        float c2 = fbm(uv * 2.1 - vec2(u_time * 0.012, 0.0));
        float cloud = smoothstep(0.46, 0.78, c1 * 0.75 + c2 * 0.35) * u_cloud_amount;
        float horizonFade = smoothstep(0.03, 0.22, dir.y);
        vec3 cloudLit = mix(vec3(0.84, 0.89, 0.95), vec3(1.0, 0.95, 0.88), sunDot * sunDot);
        cloudLit = mix(vec3(0.62, 0.70, 0.82), cloudLit, smoothstep(0.45, 0.82, c1));
        sky = mix(sky, cloudLit, cloud * horizonFade * 0.82);
    }

    // Subtle below-horizon ground haze
    if (dir.y < 0.0) {
        sky = mix(horizonCol, vec3(0.14, 0.28, 0.38), clamp(-dir.y * 4.0, 0.0, 1.0));
    }

    fragColor = vec4(sky, 1.0);
}
