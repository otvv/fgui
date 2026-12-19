#version 450
layout(location = 0) in vec2 vUv;
layout(location = 1) in vec2 vLocal;
layout(location = 2) in vec2 vSize;
layout(location = 3) in vec2 vEffect;
layout(location = 4) in vec4 vColor;

layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D g_texture;

void main() {
    float packed = vEffect.y;
    float corners = floor(packed / 10.0 + 0.5);
    float mode = packed - corners * 10.0;
    float clipMask = 1.0;
    float radius = vEffect.x;

    if (radius > 0.5 && vSize.x > 1.0 && vSize.y > 1.0) {
        vec2 halfSize = vSize * 0.5;
        vec2 p = (vLocal - 0.5) * vSize;
        float r = min(radius, min(halfSize.x, halfSize.y));
        if (corners > 0.5 && corners < 1.5 && p.y > 0.0) r = 0.0;
        else if (corners > 1.5 && corners < 2.5 && p.y < 0.0) r = 0.0;
        else if (corners > 3.5 && corners < 4.5 && (p.y > 0.0 || p.x > 0.0)) r = 0.0;
        else if (corners > 4.5 && corners < 5.5 && (p.y < 0.0 || p.x > 0.0)) r = 0.0;
        else if (corners > 5.5 && corners < 6.5 && p.x > 0.0) r = 0.0;
        else if (corners > 6.5 && corners < 7.5 && p.x < 0.0) r = 0.0;
        else if (corners > 7.5 && corners < 8.5 && (p.y < 0.0 || p.x < 0.0)) r = 0.0;
        vec2 q = abs(p) - (halfSize - r);
        float dist = length(max(q, vec2(0.0))) + min(max(q.x, q.y), 0.0) - r;
        clipMask = clamp(0.8 - dist, 0.0, 1.0);
    }

    float coverage = texture(g_texture, vUv).a;
    float alpha = vColor.a * coverage * clipMask;
    vec3 rgb = vColor.rgb;
    bool glass = mode > 1.5;
    if (glass) {
        float y = vLocal.y;
        float lip = smoothstep(0.18, 0.0, y);
        float wash = pow(clamp(1.0 - y * 1.25, 0.0, 1.0), 1.8);
        float belly = smoothstep(0.48, 1.0, y);
        rgb = mix(rgb * 1.18, rgb * 0.72, clamp(y, 0.0, 1.0));
        rgb += lip * 0.34 + wash * 0.12;
        rgb *= mix(1.0, 0.82, belly);
    }
    outColor = vec4(rgb, alpha);
}
