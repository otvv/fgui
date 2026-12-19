#version 450
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec2 inUv;
layout(location = 2) in vec2 inLocal;
layout(location = 3) in vec2 inSize;
layout(location = 4) in vec2 inEffect;
layout(location = 5) in vec4 inColor;

layout(location = 0) out vec2 vUv;
layout(location = 1) out vec2 vLocal;
layout(location = 2) out vec2 vSize;
layout(location = 3) out vec2 vEffect;
layout(location = 4) out vec4 vColor;

layout(push_constant) uniform Push {
    vec2 g_screen;
} pc;

void main() {
    vec2 ndc;
    ndc.x = (inPos.x / pc.g_screen.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (inPos.y / pc.g_screen.y) * 2.0;
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = inUv;
    vLocal = inLocal;
    vSize = inSize;
    vEffect = inEffect;
    vColor = inColor;
}
