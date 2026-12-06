#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler2D source_tex;   // x
uniform vec2 offset;
uniform float scale;

//uniform ivec2 coords;
vec4 gradient(ivec2 coords)
{
	coords = ivec2(gl_FragCoord.xy);
	
	return scale * texelFetch(source_tex, coords + offset, 0);
}
