#ifdef GL_ES
precision mediump float;
#endif

uniform sampler2D spriteTexture;
uniform float u_time;

const float HALF_PI = 1.5707963;

vec3 colorA = vec3(0.149,0.141,0.912);
vec3 colorB = vec3(1.000,0.833,0.224);

void main() {
    vec4 texColor = texture2D(spriteTexture, gl_TexCoord[0].xy);

    float t = u_time * HALF_PI;

    float pct = abs(sin(t) * cos(t) * 2.5);
    vec3 color = mix(colorA, colorB, pct);

    gl_FragColor = vec4(texColor.rgb * color, texColor.a) * gl_Color;
}