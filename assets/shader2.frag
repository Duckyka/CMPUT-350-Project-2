#ifdef GL_ES
precision mediump float;
#endif

uniform sampler2D spriteTexture;
uniform float u_time;

const float HALF_PI = 1.5707963;

vec3 colorA = vec3(0.912,0.089,0.054);
vec3 colorB = vec3(1.000,0.795,0.313);
vec3 colorC = vec3(0.199,0.800,0.229);
vec3 colorD = vec3(0.379,1.000,0.962);
vec3 colorE = vec3(1.121,0.557,1.945);

void main() {
    vec4 texColor = texture2D(spriteTexture, gl_TexCoord[0].xy);

    float t = u_time * HALF_PI;

    float pct = abs(sin(t) * 2.5);

    vec3 color;

    if (pct < 0.25)
    {
    	color = mix(colorA, colorB, pct);
    }
    else if (pct < 0.50)
    {
     	color = mix(colorB, colorC, pct);   
    }
    else if (pct < 0.75)
    {
        color = mix(colorC, colorD, pct);
    }
    else
    {
        color = mix(colorD, colorE, pct);
    }

    gl_FragColor = vec4(texColor.rgb * color, texColor.a) * gl_Color;
}
