#version 330 core

out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D screenTex;
uniform sampler2D normalTex;
uniform sampler2D depthTex;

uniform bool enabled;

uniform sampler2D paletteTex;
uniform int paletteIndex;
uniform int paletteSize;

uniform float near;
uniform float far;

vec3 rgb_to_xyz(vec3 c) {
    c = pow(c, vec3(2.2));

    return vec3(
    c.r * 0.4124 + c.g * 0.3576 + c.b * 0.1805,
    c.r * 0.2126 + c.g * 0.7152 + c.b * 0.0722,
    c.r * 0.0193 + c.g * 0.1192 + c.b * 0.9505
    );
}

vec3 xyz_to_lab(vec3 xyz) {
    vec3 n = xyz / vec3(0.95047, 1.0, 1.08883);

    vec3 v;
    for (int i = 0; i < 3; i++) {
        if (n[i] > 0.008856)
        v[i] = pow(n[i], 1.0 / 3.0);
        else
        v[i] = (7.787 * n[i]) + (16.0 / 116.0);
    }

    return vec3(
    (116.0 * v.y) - 16.0,
    500.0 * (v.x - v.y),
    200.0 * (v.y - v.z)
    );
}

vec3 rgb_to_lab(vec3 c) {
    return xyz_to_lab(rgb_to_xyz(c));
}

float lab_distance(vec3 a, vec3 b) {
    return length(a - b);
}

float get_depth(vec2 uv) {
    return texture(depthTex, uv).r;
}

vec3 get_normal(vec2 uv) {
    return texture(normalTex, uv).rgb * 2.0 - 1.0;
}

float linearizeDepth(float z) {
    return (2.0 * near) / (far + near - z * (far - near));
}

vec3 quantize(vec3 color) {
    vec3 lab = rgb_to_lab(color);

    float best_dist = 1e9;
    vec3 best_col = vec3(0.0);
    float paletteCount = float(textureSize(paletteTex, 0).y);
    float texWidth = float(textureSize(paletteTex, 0).x);

    for (int i = 0; i < paletteSize; i++) {
        vec3 p = texture(
            paletteTex,
            vec2(
            (float(i) + 0.5) / texWidth,
            (float(paletteIndex) + 0.5) / paletteCount
            )
        ).rgb;

        float d = length(lab - rgb_to_lab(p));

        if (d < best_dist) {
            best_dist = d;
            best_col = p;
        }
    }

    return best_col;
}

float bayer4x4(vec2 p) {
    int x = int(mod(p.x, 4.0));
    int y = int(mod(p.y, 4.0));

    int index = x + y * 4;

    float dither[16] = float[](
    0.0, 8.0, 2.0, 10.0,
    12.0, 4.0, 14.0, 6.0,
    3.0, 11.0, 1.0, 9.0,
    15.0, 7.0, 13.0, 5.0
    );

    return dither[index] / 16.0;
}

void main() {
    vec3 col = texture(screenTex, TexCoord).rgb;

    vec3 final_col = col;

    if (enabled) {
        float ditherStrength = 0.0; // 0 = off

        float d = bayer4x4(gl_FragCoord.xy);
        vec3 dithered = col + (d - 0.5) * ditherStrength;

        final_col = quantize(dithered);

        vec2 texel = 1.0 / vec2(textureSize(screenTex, 0));

        vec2 offsets[4] = vec2[](
        vec2(texel.x, 0),
        vec2(-texel.x, 0),
        vec2(0, texel.y),
        vec2(0, -texel.y)
        );

        float depthEdge = 0.0;
        float normalEdge = 0.0;

        float centerDepth = linearizeDepth(get_depth(TexCoord));
        vec3 centerNormal = get_normal(TexCoord);

        for (int i = 0; i < 4; i++) {
            vec2 uv = TexCoord + offsets[i];

            float d = linearizeDepth(get_depth(uv));
            depthEdge = max(depthEdge, abs(centerDepth - d));

            vec3 n = get_normal(uv);
            normalEdge = max(normalEdge, length(centerNormal - n));
        }

        float depth = centerDepth;

        float depthScale = mix(0.5, 2.0, depth);

        float depthThreshold = 0.1 * depthScale;
        float normalThreshold = 0.4 * depthScale;

        float edge = 0.0;

        if (depthEdge > depthThreshold) edge = 1.0;
        if (normalEdge > normalThreshold) edge = 1.0;

        if (edge > 0.0) {
            final_col = quantize(vec3(0.0));
        }
    }

    FragColor = vec4(final_col, 1.0);
}