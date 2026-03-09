#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in float aSize;
layout(location = 2) in float aBrightness;

out float vBrightness;

uniform mat4 u_Projection;
uniform mat4 u_View;   // View WITHOUT translation (rotation only)

void main() {
    gl_Position = u_Projection * u_View * vec4(aPosition, 1.0);
    gl_PointSize = aSize;
    vBrightness = aBrightness;
}
