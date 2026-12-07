#ifdef GL_ES
precision mediump float;
#endif

uniform vec2 u_resolution;
uniform float u_time;

vec3 colorA = vec3(0.912,0.089,0.054);
vec3 colorB = vec3(1.000,0.795,0.313);
vec3 colorC = vec3(0.199,0.800,0.229);
vec3 colorD = vec3(0.379,1.000,0.962);
vec3 colorE = vec3(1.121,0.557,1.945);

void main() {
    vec3 color = vec3(0.0);

    float pct = abs(sin(u_time));

    // Mix uses pct (a value from 0-1) to
    // mix the two colors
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

    gl_FragColor = vec4(color,1.0);
}
