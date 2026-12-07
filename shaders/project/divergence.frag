#version 410

layout(location = 0)

out vec4 frag_color;


uniform sampler2D source_tex;   // w: the quantity being diverged
uniform float halfrdx; // 0.5 / gridscale

void main()
{
	ivec2 size = textureSize(source_tex, 0);
	ivec2 coords = ivec2(gl_FragCoord.xy);


	

	vec4 right = texelFetch(source_tex, min(coords + ivec2(1, 0), size -1),       0);
	vec4 left  = texelFetch(source_tex, max(coords - ivec2(1, 0), ivec2(0,0)),    0);
	vec4 up    = texelFetch(source_tex, min(coords + ivec2(0, 1), size -1),       0);
	vec4 down  = texelFetch(source_tex, max(coords - ivec2(0, 1), ivec2(0,0)),    0);
	float div = halfrdx * ((right.x - left.x) + (up.y - down.y));


	frag_color =  vec4(div, 0.0, 0.0, 1.0);
}
