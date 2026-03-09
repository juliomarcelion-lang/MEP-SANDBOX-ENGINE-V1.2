#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;

uniform mat4 u_Model;
uniform mat4 u_ViewProjection;

// Noise uniforms
uniform int   u_Seed;
uniform float u_HeightScale;   // e.g. 0.18 (fraction of radius)
uniform float u_WaterLevel;    // 0..1 fraction below which is sea

out vec3 v_WorldPos;
out vec3 v_Normal;
out float v_Height;            // 0..1 normalised height above water

// ── Noise helpers (same algorithm as ChunkedTerrain) ─────────────
float hash(float px, float pz) {
    float n = sin(px * 127.1 + pz * 311.7) * 43758.5453;
    return fract(n);
}

float smoothNoise(float x, float z) {
    float seed_off = float(u_Seed) * 0.1;
    float ix = floor(x), iz = floor(z);
    float fx = x - ix, fz = z - iz;
    fx = fx * fx * (3.0 - 2.0 * fx);
    fz = fz * fz * (3.0 - 2.0 * fz);
    float a = hash(ix + seed_off,       iz);
    float b = hash(ix + seed_off + 1.0, iz);
    float c = hash(ix + seed_off,       iz + 1.0);
    float d = hash(ix + seed_off + 1.0, iz + 1.0);
    return a + (b-a)*fx + (c-a)*fz + (a-b-c+d)*fx*fz;
}

float fbm(float x, float z, int octaves) {
    float val = 0.0, amp = 1.0, freq = 1.0, maxV = 0.0;
    for (int i = 0; i < octaves; i++) {
        val  += amp * smoothNoise(x * freq, z * freq);
        maxV += amp;
        amp  *= 0.45;
        freq *= 2.1;
    }
    return val / maxV;
}

float ridgedNoise(float x, float z, int octaves) {
    float val = 0.0, amp = 1.0, freq = 1.0, maxV = 0.0;
    for (int i = 0; i < octaves; i++) {
        float n = smoothNoise(x * freq + 100.0, z * freq + 100.0);
        n = 1.0 - abs(n * 2.0 - 1.0);
        n = n * n;
        val  += amp * n;
        maxV += amp;
        amp  *= 0.45;
        freq *= 2.1;
    }
    return val / maxV;
}

float globeHeight(vec3 dir) {
    // Map sphere direction to noise coordinates
    float freq = 2.5;
    vec3 d = dir * freq;

    float continental = fbm(d.x * 0.4, d.z * 0.4 + d.y * 0.3, 6);
    float ridged       = ridgedNoise(d.x * 0.7 + d.y * 0.5, d.z * 0.7, 4);
    float detail       = fbm(d.x * 2.0 + 50.0, d.z * 2.0 + 50.0, 3);

    float h = continental * 0.50
            + ridged       * 0.35
            + detail       * 0.15;

    // Remap to -1..1
    return h * 2.0 - 1.0;
}

void main() {
    // aPosition is already on a unit sphere (normalized)
    vec3 dir = normalize(aPosition);

    float rawH = globeHeight(dir);          // -1 .. 1
    float normH = rawH * 0.5 + 0.5;        // 0 .. 1

    // Displace vertex outward
    float displacement = rawH * u_HeightScale;
    vec3 displaced = dir * (1.0 + displacement);

    v_Height   = normH;
    v_Normal   = normalize(mat3(transpose(inverse(u_Model))) * dir);
    v_WorldPos = vec3(u_Model * vec4(displaced, 1.0));

    gl_Position = u_ViewProjection * vec4(v_WorldPos, 1.0);
}
