#version 330 core

in vec3 vWorldPos;

out vec4 FragColor;

uniform vec3 u_CameraPos;

void main() {
    vec2 coord = vWorldPos.xz;

    // Anti-aliased grid lines
    vec2 grid = abs(fract(coord - 0.5) - 0.5) / fwidth(coord);
    float line = min(grid.x, grid.y);
    float gridAlpha = 1.0 - min(line, 1.0);

    // Fade with distance from camera
    float dist = length(vWorldPos - u_CameraPos);
    float fade = 1.0 - clamp(dist / 300.0, 0.0, 1.0);

    // Axis coloring
    vec3 color = vec3(0.35, 0.35, 0.35);
    float axisWidth = 0.08;
    if (abs(vWorldPos.x) < axisWidth) {
        color = vec3(0.2, 0.2, 0.8); // Blue Z axis
        gridAlpha = max(gridAlpha, 0.8 * fade);
    }
    if (abs(vWorldPos.z) < axisWidth) {
        color = vec3(0.8, 0.2, 0.2); // Red X axis
        gridAlpha = max(gridAlpha, 0.8 * fade);
    }

    FragColor = vec4(color, gridAlpha * fade * 0.6);

    if (FragColor.a < 0.01) discard;
}
