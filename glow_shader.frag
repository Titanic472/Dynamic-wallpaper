#version 330 compatibility

uniform sampler2D u_texture;
uniform float u_intensity;

void main() {
    vec2 uv = gl_TexCoord[0].xy;
    vec2 texel = 1.0 / vec2(textureSize(u_texture, 0));

    vec4 sum = vec4(0.0);
    float total = 0.0;

    const int R = 5;
    const float sigma = 2.5;

    for (int x = -R; x <= R; x++) {
        for (int y = -R; y <= R; y++) {
            float w = exp(-float(x * x + y * y) / (2.0 * sigma * sigma));
            sum += texture(u_texture, uv + vec2(x, y) * texel) * w;
            total += w;
        }
    }

    gl_FragColor = (sum / total) * u_intensity * gl_Color;
}