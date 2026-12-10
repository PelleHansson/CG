#version 410

layout(location = 0)

out vec4 frag_color;

uniform sampler2D velocity_tex; // u
uniform sampler3D source_tex;   // x: the quantity being advected
uniform float dt;
uniform float rdx;          // 1 / grid scale
uniform float dissipation;  // e.g. 1.0 for velocity, <1.0 for smoke/dye


void main()
{
	ivec3 size = textureSize(source_tex, 0);
	ivec2 coords = ivec2(gl_FragCoord.xy);

	vec2 u = texelFetch(velocity_tex, coords, 0).xy;
	vec2 pos = gl_FragCoord.xy - dt * rdx * u;


	pos = clamp(pos,vec2(0.5),vec2(textureSize(source_tex, 0)) - vec2(0.5));

	vec2 st = floor(pos - 0.5) + 0.5;
	vec2 t  = pos - st;
	 //f4texRECTbilerp deosnt exist in GLSL, so we have to do it manually
	vec4 tex11 = texelFetch(source_tex, ivec3(st,0), 0);
	vec4 tex21 = texelFetch(source_tex, ivec3(st,0) + ivec3(1, 0,0), 0);
	vec4 tex12 = texelFetch(source_tex, ivec3(st,0) + ivec3(0, 1,0), 0);
	vec4 tex22 = texelFetch(source_tex, ivec3(st,0) + ivec3(1, 1,0), 0);
	vec4 bilerp = mix(mix(tex11, tex21, t.x), mix(tex12, tex22, t.x), t.y);

	frag_color = dissipation * bilerp;
}
