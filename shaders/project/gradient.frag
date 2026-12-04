#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler2D source_tex;   // w: the quantity being diverged
uniform sampler2D pressure_tex; // p
uniform float halfrdx; // 0.5 / gridscale

//uniform ivec2 coords;
vec4 gradient(ivec2 coords)
{
	coords = ivec2(gl_FragCoord.xy);

	float right = texelFetch(pressure_tex, coords + ivec2(1, 0), 0).r;
	float left  = texelFetch(pressure_tex, coords - ivec2(1, 0), 0).r;
	float up    = texelFetch(pressure_tex, coords + ivec2(0, 1), 0).r;
	float down  = texelFetch(pressure_tex, coords - ivec2(0, 1), 0).r;

    vec4 uNew = texelFetch(source_tex, coords, 0);
    uNew.xy -= vec2(right - left, up - down) * halfrdx;
	
	return uNew;
}
