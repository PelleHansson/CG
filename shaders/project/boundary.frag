#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler3D source_tex;   // x
uniform sampler3D boundary_tex;
uniform float scale;

uniform int layer;

in VS_OUT {
	vec2 texcoord;
} vs_in;
void main()
{
	ivec3 coords = ivec3(ivec2(gl_FragCoord.xy), layer);
	ivec3 offset = ivec3(texelFetch(boundary_tex, coords, 0));
	float nScale = scale;

	if(offset.xyz == ivec3(0, 0, 0)) nScale = 1.0f;
	
	frag_color = nScale * texelFetch(source_tex, coords + offset, 0);
}

void old_method(){
	ivec2 coords = ivec2(gl_FragCoord.xy);
	vec2 tex_coord = vs_in.texcoord;
	ivec2 offset = ivec2(0, 0);
	bool not_left_or_right = tex_coord.x != 0.0f || tex_coord.x != 1.0f;
	bool not_top_or_bottom = tex_coord.y != 0.0f || tex_coord.y != 1.0f;
	float nScale = scale;

	if(tex_coord.y == 0.0f && not_left_or_right){
		offset = ivec2(0, 1); //Bottom boundary
	}
	else if(tex_coord.x == 0.0f && not_top_or_bottom){
		offset = ivec2(1, 0); //Left Boundary
	}
	else if(tex_coord.y == 1.0f && not_left_or_right){
		offset = ivec2(0, -1);
	}
	else if(tex_coord.x == 1.0f && not_top_or_bottom){
		offset = ivec2(-1, 0);
	}
	else nScale = 1.0f;
}
