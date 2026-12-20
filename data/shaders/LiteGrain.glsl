//!PARAM LEVEL
//!DESC Grain strength (start ~0.3, adjust to taste)
//!TYPE float
//!MINIMUM 0.0
//!MAXIMUM 2.0
0.1

//!PARAM SIZE
//!DESC Grain size in output pixels
//!TYPE float
//!MINIMUM 0.5
//!MAXIMUM 4.0
1.0

//!HOOK OUTPUT
//!BIND HOOKED
//!DESC cheap mono film grain

float hash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z) * 2.0 - 1.0;
}

vec4 hook()
{
    vec4 color = HOOKED_tex(HOOKED_pos);
    // quantise coordinates so grain scales with SIZE
    vec2 cell = floor(gl_FragCoord.xy / SIZE);
    float grain = hash(cell + random);

    float luma = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));
    float weight = smoothstep(0.0, 0.03, luma)          // spare true black
                 * (1.0 - smoothstep(0.9, 1.0, luma));  // spare white

    color.rgb *= exp(0.21 * LEVEL * weight * grain);
    return max(color, vec4(0.0));
}