#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler2D source_tex;   // x
uniform ivec2 offset;
uniform float scale;

//uniform ivec2 coords;
void main()
{
	ivec2 coords = ivec2(gl_FragCoord.xy);
	
	frag_color =  scale * texelFetch(source_tex, coords + offset, 0);
}
