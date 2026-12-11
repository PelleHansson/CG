#version 410

layout(location = 0)

out vec4 frag_color;

uniform sampler3D velocity_tex; // u
uniform sampler3D source_tex;   // x: the quantity being advected
uniform float dt;
uniform float rdx;          // 1 / grid scale
uniform float dissipation;  // e.g. 1.0 for velocity, <1.0 for smoke/dye

uniform int layer;

void main()
{
	ivec3 size = textureSize(source_tex, 0);
	ivec3 coords = ivec3(ivec2(gl_FragCoord.xy), layer);

	vec3 u = texelFetch(velocity_tex, coords, 0).xyz;
	vec3 pos = coords - dt * rdx * u;


	pos = clamp(pos,vec3(0.5),vec3(textureSize(source_tex, 0)) - vec3(0.5));

	vec3 st = floor(pos - 0.5) + 0.5;
	vec3 t  = pos - st;
	 //f4texRECTbilerp deosnt exist in GLSL, so we have to do it manually
	vec4 tex110  = texelFetch(source_tex, ivec3(st), 0);
	vec4 tex210  = texelFetch(source_tex, ivec3(st) + ivec3(1, 0, 0), 0);
	vec4 tex120  = texelFetch(source_tex, ivec3(st) + ivec3(0, 1, 0), 0);
	vec4 tex220  = texelFetch(source_tex, ivec3(st) + ivec3(1, 1, 0), 0);


	vec4 tex111 = texelFetch(source_tex, ivec3(st) + ivec3(0, 0, 1), 0);
	vec4 tex211 = texelFetch(source_tex, ivec3(st) + ivec3(1, 0, 1), 0);
	vec4 tex121 = texelFetch(source_tex, ivec3(st) + ivec3(0, 1, 1), 0);
	vec4 tex221 = texelFetch(source_tex, ivec3(st) + ivec3(1, 1, 1), 0);
	
	vec4 bilerp = mix( mix(mix(tex110, tex210, t.x), mix(tex120, tex220, t.x), t.y), mix(mix(tex111, tex211, t.x), mix(tex121, tex221, t.x), t.y), t.z);

	frag_color = dissipation * bilerp;
}
