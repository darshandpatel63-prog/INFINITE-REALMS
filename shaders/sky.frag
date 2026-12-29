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

    float sunH = sunDir.y;
    float dayFactor = smoothstep(-0.18, 0.28, sunH);
    float sunsetFactor = smoothstep(0.32, 0.02, abs(sunH - 0.04)) * smoothstep(-0.22, 0.0, sunH);
    float nightFactor = 1.0 - smoothstep(-0.20, 0.14, sunH);

    // Dynamic sky palette: azure day -> warm amber/rose sunset -> deep indigo night
    vec3 dayZenith = vec3(0.06, 0.22, 0.56);
    vec3 dayMid = vec3(0.24, 0.52, 0.84);
    vec3 dayHorizon = vec3(0.74, 0.85, 0.96);

    vec3 nightZenith = vec3(0.015, 0.025, 0.075);
    vec3 nightMid = vec3(0.03, 0.06, 0.14);
    vec3 nightHorizon = vec3(0.07, 0.12, 0.22);

    vec3 zenithCol = mix(nightZenith, dayZenith, dayFactor);
    vec3 midCol = mix(nightMid, dayMid, dayFactor);
    vec3 horizonCol = mix(nightHorizon, dayHorizon, dayFactor);
    horizonCol = mix(horizonCol, vec3(0.95, 0.46, 0.24), sunsetFactor * 0.72);
    midCol = mix(midCol, vec3(0.45, 0.30, 0.52), sunsetFactor * 0.38);

    float elev = clamp(dir.y, 0.0, 1.0);
    vec3 sky = mix(horizonCol, midCol, pow(max(elev, 0.0001), 0.42));
    sky = mix(sky, zenithCol, pow(max(elev, 0.0001), 1.15));

    // Twinkling starfield (strong at night/dusk, subtle high-altitude daytime tint)
    float starMask = smoothstep(0.05, 0.35, dir.y) * max(nightFactor * 0.95, 0.0);
    if (starMask > 0.01) {
        vec2 suv = dir.xz / (dir.y + 0.35) * 140.0;
        vec2 cell = floor(suv);
        vec2 f = fract(suv) - 0.5;
        float h = hash21(cell);
        if (h > 0.965) {
            float twinkle = 0.65 + 0.35 * sin(u_time * 3.0 + h * 90.0);
            float d = length(f);
            float star = smoothstep(0.26, 0.03, d) * twinkle;
            vec3 starCol = mix(vec3(0.78, 0.88, 1.0), vec3(1.0, 0.92, 0.80), fract(h * 17.3));
            sky += starCol * star * starMask * 1.45;
        }
    }

    // Giant ringed gas giant ("Aegis") hovering dramatically in the sky above Varuna-Minor
    vec3 planetDir = normalize(vec3(-0.36, 0.34, -0.87));
    float pDot = dot(dir, planetDir);
    if (pDot > 0.955 && dir.y > -0.02) {
        vec3 pRight = normalize(cross(vec3(0.0, 1.0, 0.0), planetDir));
        vec3 pUp = normalize(cross(planetDir, pRight));
        vec2 pLocal = vec2(dot(dir, pRight), dot(dir, pUp));
        float pRadius = 0.088;
        float pr = length(pLocal) / pRadius;

        // Tilted ring plane
        float tilt = 0.34;
        vec2 rCoord = vec2(
            pLocal.x * cos(tilt) - pLocal.y * sin(tilt),
            pLocal.x * sin(tilt) + pLocal.y * cos(tilt)
        );
        vec2 rEll = vec2(rCoord.x, rCoord.y * 3.4);
        float rr = length(rEll) / pRadius;
        float ringMask = smoothstep(1.22, 1.32, rr) * (1.0 - smoothstep(2.02, 2.15, rr));
        float ringBand = 0.65 + 0.35 * sin(rr * 24.0) * cos(rr * 9.0);
        vec3 ringCol = mix(vec3(0.55, 0.68, 0.82), vec3(0.92, 0.82, 0.68), ringBand);
        ringCol *= mix(0.28, 1.05, dayFactor * 0.85 + sunsetFactor * 0.35);

        bool behindPlanet = rCoord.y > 0.0 && pr < 1.0;
        if (ringMask > 0.01 && !behindPlanet) {
            sky = mix(sky, ringCol, ringMask * smoothstep(0.0, 0.14, dir.y) * 0.72);
        }
        if (pr < 1.0) {
            float pz = sqrt(max(1.0 - pr * pr, 0.0001));
            vec3 pNormal = normalize(pRight * (pLocal.x / pRadius) + pUp * (pLocal.y / pRadius) + planetDir * (-pz));
            float pLit = clamp(dot(pNormal, sunDir) * 1.15 + 0.18, 0.08, 1.0);
            float bands = 0.5 + 0.5 * sin(pLocal.y / pRadius * 14.0 + fbm(pLocal * 22.0) * 2.2);
            vec3 pAlb = mix(vec3(0.26, 0.44, 0.66), vec3(0.68, 0.74, 0.84), bands);
            float limb = pow(max(1.0 - pz, 0.0001), 2.5);
            vec3 pCol = pAlb * pLit + vec3(0.32, 0.64, 1.0) * limb * 0.38;
            float alpha = smoothstep(1.0, 0.96, pr) * smoothstep(0.0, 0.12, dir.y) * mix(0.88, 0.62, dayFactor);
            sky = mix(sky, pCol, alpha);
        }
    }

    // Sun halo + crisp glowing solar disc (above horizon)
    float sunVis = smoothstep(-0.08, 0.05, sunH);
    float sunDot = max(dot(dir, sunDir), 0.0);
    vec3 scatterCol = mix(vec3(1.0, 0.45, 0.18), vec3(1.0, 0.76, 0.46), dayFactor);
    sky += scatterCol * pow(max(sunDot, 0.0001), 6.0) * (0.36 + sunsetFactor * 0.38) * sunVis;
    sky += vec3(1.0, 0.93, 0.78) * pow(max(sunDot, 0.0001), 64.0) * 0.85 * sunVis;
    float disc = smoothstep(0.9985, 0.9993, sunDot) * sunVis;
    sky = mix(sky, vec3(1.85, 1.65, 1.32), disc);

    // Dual-layer drifting FBM clouds
    if (dir.y > 0.025) {
        vec2 uv = dir.xz / (dir.y + 0.14) * 1.45;
        uv += vec2(u_time * 0.016, u_time * 0.008);
        float c1 = fbm(uv);
        float c2 = fbm(uv * 2.15 - vec2(u_time * 0.011, 0.0));
        float cloud = smoothstep(0.45, 0.78, c1 * 0.74 + c2 * 0.36) * u_cloud_amount;
        float horizonFade = smoothstep(0.025, 0.22, dir.y);
        vec3 cloudBase = mix(vec3(0.07, 0.11, 0.20), vec3(0.60, 0.69, 0.82), dayFactor);
        vec3 cloudTop = mix(vec3(0.18, 0.25, 0.40), vec3(0.94, 0.96, 1.0), dayFactor);
        cloudTop = mix(cloudTop, vec3(1.0, 0.62, 0.36), sunsetFactor * 0.85);
        vec3 cloudLit = mix(cloudBase, cloudTop, smoothstep(0.44, 0.82, c1) + pow(max(sunDot, 0.0001), 3.0) * 0.28 * sunVis);
        sky = mix(sky, cloudLit, cloud * horizonFade * 0.84);
    }

    if (dir.y < 0.0) {
        vec3 below = mix(vec3(0.02, 0.05, 0.10), vec3(0.14, 0.28, 0.38), dayFactor);
        sky = mix(horizonCol, below, clamp(-dir.y * 4.0, 0.0, 1.0));
    }

    fragColor = vec4(sky, 1.0);
}
