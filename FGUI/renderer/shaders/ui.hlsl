cbuffer Screen : register(b0)
{
    float2 g_screen;
};

Texture2D g_texture : register(t0);
SamplerState g_sampler : register(s0);

struct VSIn
{
    float2 pos : POSITION;
    float2 uv : TEXCOORD0;
    float2 local : TEXCOORD1;
    float2 size : TEXCOORD2;
    float2 effect : TEXCOORD3;
    float4 color : COLOR;
};

struct VSOut
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
    float2 local : TEXCOORD1;
    float2 size : TEXCOORD2;
    float2 effect : TEXCOORD3;
    float4 color : COLOR;
};

VSOut VSMain(VSIn input)
{
    VSOut output;
    float2 ndc;
    ndc.x = (input.pos.x / g_screen.x) * 2.0 - 1.0;
    ndc.y = 1.0 - (input.pos.y / g_screen.y) * 2.0;
    output.pos = float4(ndc, 0.0, 1.0);
    output.uv = input.uv;
    output.local = input.local;
    output.size = input.size;
    output.effect = input.effect;
    output.color = input.color;
    return output;
}

float4 PSMain(VSOut input) : SV_TARGET
{
    float packed = input.effect.y;
    float corners = floor(packed / 10.0 + 0.5);
    float mode = packed - corners * 10.0;

    float clipMask = 1.0;
    float radius = input.effect.x;
    if (radius > 0.5 && input.size.x > 1.0 && input.size.y > 1.0)
    {
        float2 halfSize = input.size * 0.5;
        float2 p = (input.local - 0.5) * input.size;
        float r = min(radius, min(halfSize.x, halfSize.y));
        if (corners > 0.5 && corners < 1.5 && p.y > 0.0)
        {
            r = 0.0;
        }
        else if (corners > 1.5 && corners < 2.5 && p.y < 0.0)
        {
            r = 0.0;
        }
        else if (corners > 3.5 && corners < 4.5 && (p.y > 0.0 || p.x > 0.0))
        {
            r = 0.0;
        }
        else if (corners > 4.5 && corners < 5.5 && (p.y < 0.0 || p.x > 0.0))
        {
            r = 0.0;
        }
        else if (corners > 5.5 && corners < 6.5 && p.x > 0.0)
        {
            r = 0.0;
        }
        else if (corners > 6.5 && corners < 7.5 && p.x < 0.0)
        {
            r = 0.0;
        }
        else if (corners > 7.5 && corners < 8.5 && (p.y < 0.0 || p.x < 0.0))
        {
            r = 0.0;
        }
        float2 q = abs(p) - (halfSize - r);
        float dist = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
        clipMask = saturate(0.8 - dist);
    }

    float coverage = g_texture.Sample(g_sampler, input.uv).a;
    float alpha = input.color.a * coverage * clipMask;
    float3 rgb = input.color.rgb;
    bool glass = mode > 1.5;
    if (glass)
    {
        float y = input.local.y;
        float lip = smoothstep(0.18, 0.0, y);
        float wash = pow(saturate(1.0 - y * 1.25), 1.8);
        float belly = smoothstep(0.48, 1.0, y);
        rgb = lerp(rgb * 1.18, rgb * 0.72, saturate(y));
        rgb += lip * 0.34 + wash * 0.12;
        rgb *= lerp(1.0, 0.82, belly);
    }

    return float4(rgb * alpha, alpha);
}
