#version 410

layout(location = 0)

out vec4 frag_color;

uniform sampler3D source_tex;   // w: the quantity being diverged
uniform float halfrdx; // 0.5 / gridscale
uniform int layer;
void main()
{
	ivec3 size = textureSize(source_tex, 0);
	ivec3 coords = ivec3(ivec2(gl_FragCoord.xy), layer);

	vec4 right = texelFetch(source_tex, min(coords + ivec3(1, 0, 0), size - 1), 0);
	vec4 left  = texelFetch(source_tex, max(coords - ivec3(1, 0, 0), ivec3(0,0,0)), 0);
	
	vec4 up    = texelFetch(source_tex, min(coords + ivec3(0, 1, 0), size - 1), 0);
	vec4 down  = texelFetch(source_tex, max(coords - ivec3(0, 1, 0), ivec3(0,0,0)), 0);
	
	vec4 back   = texelFetch(source_tex, min(coords + ivec3(0, 0, 1), size - 1), 0);
	vec4 front  = texelFetch(source_tex, max(coords - ivec3(0, 0, 1), ivec3(0,0,0)), 0);

	float div = halfrdx * ((right.x - left.x) + (up.y - down.y) + (back.z - front.z));

	frag_color =  vec4(div, 0.0, 0.0, 1.0);
}
