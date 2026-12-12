#version 410

layout(location = 0)
out vec4 frag_color;

uniform sampler3D velocity_tex;
uniform sampler3D source_tex;
uniform float dt;
uniform float rdx;
uniform float dissipation;

uniform int layer;

void main()
{
    ivec3 size = textureSize(source_tex, 0);
    ivec3 coords = ivec3(ivec2(gl_FragCoord.xy), layer);

    vec3 u = texelFetch(velocity_tex, coords, 0).xyz;
    vec3 pos = vec3(coords) - dt * rdx * u;

    pos = clamp(pos, vec3(0.0), vec3(size) - vec3(1.0));

    vec3 posf = floor(pos);
    vec3 t = pos - posf;       

    ivec3 i0 = ivec3(posf);
    ivec3 i1 = min(i0 + ivec3(1), size - 1);

    vec4 tex110 = texelFetch(source_tex, ivec3(i0.x, i0.y, i0.z), 0);
    vec4 tex210 = texelFetch(source_tex, ivec3(i1.x, i0.y, i0.z), 0);
    vec4 tex120 = texelFetch(source_tex, ivec3(i0.x, i1.y, i0.z), 0);
    vec4 tex220 = texelFetch(source_tex, ivec3(i1.x, i1.y, i0.z), 0);

    vec4 tex111 = texelFetch(source_tex, ivec3(i0.x, i0.y, i1.z), 0);
    vec4 tex211 = texelFetch(source_tex, ivec3(i1.x, i0.y, i1.z), 0);
    vec4 tex121 = texelFetch(source_tex, ivec3(i0.x, i1.y, i1.z), 0);
    vec4 tex221 = texelFetch(source_tex, ivec3(i1.x, i1.y, i1.z), 0);

    vec4 bilerp = mix( mix(mix(tex110, tex210, t.x), mix(tex120, tex220, t.x), t.y),
                        mix(mix(tex111, tex211, t.x), mix(tex121, tex221, t.x), t.y), t.z);

    frag_color = dissipation * bilerp;
}
