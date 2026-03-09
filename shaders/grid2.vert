#version 330 core

layout(location = 0) in vec3 aPosition;

out vec3 vWorldPos;

uniform mat4 u_ViewProjection;

void main() {
    vWorldPos = aPosition * 500.0;
    gl_Position = u_ViewProjection * vec4(vWorldPos, 1.0);
}
