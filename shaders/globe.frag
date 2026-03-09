#version 330 core

in vec3  v_WorldPos;
in vec3  v_Normal;
in float v_Height;    // 0..1 normalised height

uniform vec3  u_LightDir;
uniform float u_WaterLevel;   // 0..1 fraction – below = ocean
uniform float u_SnowLevel;    // 0..1 fraction – above = snow cap

out vec4 FragColor;

void main() {
    // ── Biome colours ────────────────────────────────────────────
    vec3 deepSea    = vec3(0.05, 0.12, 0.35);
    vec3 shallowSea = vec3(0.10, 0.30, 0.60);
    vec3 beach      = vec3(0.76, 0.70, 0.50);
    vec3 grassLow   = vec3(0.15, 0.45, 0.12);
    vec3 grassHigh  = vec3(0.20, 0.55, 0.18);
    vec3 forest     = vec3(0.07, 0.28, 0.10);
    vec3 rock       = vec3(0.42, 0.38, 0.32);
    vec3 snowCol    = vec3(0.92, 0.94, 0.98);

    float h = v_Height;
    float waterLine = u_WaterLevel;
    float snowLine  = u_SnowLevel;

    vec3 color;

    if (h < waterLine * 0.55) {
        // Deep sea
        float t = h / (waterLine * 0.55);
        color = mix(deepSea, shallowSea, t);
    } else if (h < waterLine) {
        // Shallow sea
        float t = (h - waterLine * 0.55) / (waterLine * 0.45);
        color = mix(shallowSea, shallowSea * 1.1, t);
    } else if (h < waterLine + 0.02) {
        // Beach
        float t = (h - waterLine) / 0.02;
        color = mix(shallowSea, beach, t);
    } else if (h < waterLine + 0.12) {
        // Lowland grass
        float t = (h - (waterLine + 0.02)) / 0.10;
        color = mix(beach, grassLow, t);
    } else if (h < waterLine + 0.28) {
        // Midland grass / forest
        float t = (h - (waterLine + 0.12)) / 0.16;
        color = mix(grassLow, forest, t);
    } else if (h < snowLine - 0.04) {
        // Highlands / rock transition
        float t = (h - (waterLine + 0.28)) / (snowLine - 0.04 - waterLine - 0.28);
        color = mix(grassHigh, rock, t);
    } else if (h < snowLine) {
        // Rock to snow
        float t = (h - (snowLine - 0.04)) / 0.04;
        color = mix(rock, snowCol, t);
    } else {
        // Snow cap
        color = snowCol;
    }

    // ── Lighting ─────────────────────────────────────────────────
    vec3  N   = normalize(v_Normal);
    vec3  L   = normalize(u_LightDir);
    float diff = max(dot(N, L), 0.0);
    float amb  = 0.18;

    // Soft ambient glow from space (blue rim)
    vec3 spaceAmb = vec3(0.02, 0.04, 0.10);

    vec3 lit = color * (amb + diff * 0.82) + spaceAmb;

    // Water shimmer
    if (h < waterLine) {
        vec3 V = normalize(-v_WorldPos);        // approximate
        float spec = pow(max(dot(reflect(-L, N), V), 0.0), 32.0);
        lit += vec3(0.5, 0.6, 0.8) * spec * 0.4;
    }

    // Atmosphere haze at edges
    vec3 viewDir = normalize(-v_WorldPos);
    float rim = 1.0 - max(dot(N, viewDir), 0.0);
    rim = pow(rim, 3.5);
    vec3 atmoColor = mix(vec3(0.10, 0.28, 0.75), vec3(0.35, 0.65, 1.0), rim);
    lit = mix(lit, atmoColor, rim * 0.35);

    FragColor = vec4(lit, 1.0);
}
