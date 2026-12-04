#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler2D source_tex;   // w: the quantity being diverged
uniform float halfrdx; // 0.5 / gridscale

//uniform ivec2 coords;
vec4 divergence(ivec2 coords)
{
	coords = ivec2(gl_FragCoord.xy);

	vec4 right = texelFetch(source_tex, coords + ivec2(1, 0), 0);
	vec4 left  = texelFetch(source_tex, coords - ivec2(1, 0), 0);
	vec4 up    = texelFetch(source_tex, coords + ivec2(0, 1), 0);
	vec4 down  = texelFetch(source_tex, coords - ivec2(0, 1), 0);
	
	return halfrdx * ((right.x - left.x) + (up.y - down.y));
}
