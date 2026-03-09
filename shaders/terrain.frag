#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
in float vHeight;
in float vDistFromCamera;

out vec4 FragColor;

uniform vec3 u_ViewPos;
uniform vec3 u_LightDir;
uniform float u_Time;

// Terrain parameters
uniform float u_WaterLevel;
uniform float u_SnowLevel;
uniform float u_MaxHeight;

// Fog
uniform vec3 u_FogColor;
uniform float u_FogDensity;

// ============================================================
// NOISE - procedural detail
// ============================================================

float hash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p, int octaves) {
    float value = 0.0;
    float amp = 0.5;
    float freq = 1.0;
    float maxVal = 0.0;
    for (int i = 0; i < octaves; i++) {
        value += amp * noise(p * freq);
        maxVal += amp;
        amp *= 0.5;
        freq *= 2.17;
    }
    return value / maxVal;
}

// ============================================================
// BIOME COLORS
// ============================================================

const vec3 WATER_COLOR  = vec3(0.15, 0.35, 0.55);
const vec3 SAND_COLOR   = vec3(0.76, 0.70, 0.50);
const vec3 GRASS_COLOR  = vec3(0.28, 0.45, 0.22);
const vec3 DIRT_COLOR   = vec3(0.45, 0.35, 0.25);
const vec3 ROCK_COLOR   = vec3(0.50, 0.46, 0.42);
const vec3 SNOW_COLOR   = vec3(0.93, 0.93, 0.96);

vec3 getTerrainColor(float height, float slope, vec3 worldPos) {
    vec2 uv = worldPos.xz * 0.1;
    float detail = fbm(uv * 2.0, 3) * 0.15;

    // WATER
    if (height < u_WaterLevel) {
        float depth = u_WaterLevel - height;
        vec3 shallow = vec3(0.18, 0.40, 0.55);
        vec3 deep = WATER_COLOR * 0.5;
        float df = clamp(depth * 0.2, 0.0, 1.0);
        vec3 wc = mix(shallow, deep, df);
        // Animated ripple highlight
        float ripple = sin(worldPos.x * 0.8 + u_Time * 1.2) * cos(worldPos.z * 0.6 - u_Time * 0.9);
        wc += vec3(0.02) * ripple;
        return wc;
    }
    // BEACH / SAND
    if (height < u_WaterLevel + 2.0) {
        float blend = (height - u_WaterLevel) / 2.0;
        vec3 sand = SAND_COLOR * (0.92 + detail);
        float wetness = 1.0 - smoothstep(0.0, 1.0, height - u_WaterLevel);
        sand = mix(sand, sand * 0.7, wetness);
        vec3 grass = GRASS_COLOR * (0.92 + detail);
        return mix(sand, grass, smoothstep(0.3, 0.7, blend));
    }
    // SNOW
    if (height > u_SnowLevel) {
        float snowBlend = clamp((height - u_SnowLevel) / 8.0, 0.0, 1.0);
        float slopeSnowFade = smoothstep(0.5, 0.8, slope);
        snowBlend *= (1.0 - slopeSnowFade);
        vec3 rock = ROCK_COLOR * (0.90 + detail);
        vec3 snow = SNOW_COLOR * (0.95 + fbm(uv * 3.0, 3) * 0.1);
        return mix(rock, snow, snowBlend);
    }
    // MAIN TERRAIN
    vec3 grass = GRASS_COLOR;
    // Grass variation
    float grassVar = fbm(uv * 5.0, 3);
    grass = mix(grass * 0.8, grass * 1.2, grassVar);
    grass *= (0.92 + detail);

    vec3 rock = ROCK_COLOR * (0.90 + detail);
    vec3 dirt = DIRT_COLOR * (0.90 + detail);

    float rockBlend = smoothstep(0.45, 0.75, slope);
    float heightRock = smoothstep(0.65, 0.85, height / u_MaxHeight);
    rockBlend = max(rockBlend, heightRock * 0.6);

    float dirtBlend = smoothstep(0.15, 0.35, slope) * (1.0 - smoothstep(0.4, 0.7, slope));

    vec3 color = mix(grass, dirt, dirtBlend * 0.5);
    color = mix(color, rock, rockBlend);

    // Wetness near water
    float wetness = smoothstep(4.0, 0.0, height - u_WaterLevel);
    color = mix(color, color * 0.7, wetness * 0.3);

    return color;
}

// ============================================================
// LIGHTING
// ============================================================

vec3 calculateLighting(vec3 albedo, vec3 normal, vec3 viewDir, vec3 lightDir) {
    // Hemisphere ambient
    vec3 skyColor = vec3(0.55, 0.68, 0.85);
    vec3 groundAmbient = vec3(0.25, 0.22, 0.18);
    float hemisphere = normal.y * 0.5 + 0.5;
    vec3 ambient = mix(groundAmbient, skyColor, hemisphere) * 0.28;

    // Diffuse
    float NdotL = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = albedo * NdotL * 0.75;

    // Specular (subtle for terrain)
    vec3 halfDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfDir), 0.0), 32.0);
    vec3 specular = vec3(0.04) * spec;

    // Rim light (soft sky bounce)
    float rim = 1.0 - max(dot(viewDir, normal), 0.0);
    rim = smoothstep(0.6, 1.0, rim);
    vec3 rimLight = rim * skyColor * 0.1;

    return ambient * albedo + diffuse + specular + rimLight;
}

// ============================================================
// MAIN
// ============================================================

void main() {
    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(u_LightDir);
    vec3 viewDir = normalize(u_ViewPos - vWorldPos);

    float slope = 1.0 - norm.y;

    // Get biome color
    vec3 terrainColor = getTerrainColor(vHeight, slope, vWorldPos);

    // Lighting
    vec3 lit = calculateLighting(terrainColor, norm, viewDir, lightDir);

    // FOG (exponential)
    if (u_FogDensity > 0.0) {
        float fogFactor = 1.0 - exp(-u_FogDensity * vDistFromCamera * 0.008);
        // Height-based fog (thicker in valleys)
        float heightFog = exp(-max(vHeight - u_WaterLevel, 0.0) * 0.02);
        fogFactor = max(fogFactor, heightFog * 0.2);
        fogFactor = clamp(fogFactor, 0.0, 0.90);
        lit = mix(lit, u_FogColor, fogFactor);
    }

    // Simple tone mapping
    lit = lit / (lit + vec3(1.0));

    // Slight saturation boost
    float gray = dot(lit, vec3(0.299, 0.587, 0.114));
    lit = mix(vec3(gray), lit, 1.05);

    FragColor = vec4(lit, 1.0);
}
