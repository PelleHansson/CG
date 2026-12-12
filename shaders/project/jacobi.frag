#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler3D source_tex;   // x: the quantity being advected
uniform sampler3D b;
uniform sampler3D boundary_tex;
uniform float alpha;
uniform float rBeta;
uniform float boundaryScale = 1;
uniform int layer;
//uniform float dt;
//uniform float rdx;          // 1 / grid scale
//uniform float dissipation;  // e.g. 1.0 for velocity, <1.0 for smoke/dye

//uniform ivec2 coords;
void main()
{
	ivec3 size = textureSize(source_tex, 0);
	ivec3 coords = ivec3(ivec2(gl_FragCoord.xy), layer);

	  ivec3 offset = ivec3(texelFetch(boundary_tex, coords, 0).xyz);

    if (offset != ivec3(0, 0, 0)) {
        frag_color = boundaryScale * texelFetch(source_tex, coords + offset, 0);
        return;
    }

	vec4 right = texelFetch(source_tex, min(coords + ivec3(1, 0, 0), size - 1), 0);
	vec4 left  = texelFetch(source_tex, max(coords - ivec3(1, 0, 0), ivec3(0,0,0)), 0);
	
	vec4 up    = texelFetch(source_tex, min(coords + ivec3(0, 1, 0), size - 1), 0);
	vec4 down  = texelFetch(source_tex, max(coords - ivec3(0, 1, 0), ivec3(0,0,0)), 0);
	
	vec4 back   = texelFetch(source_tex, min(coords + ivec3(0, 0, 1), size - 1), 0);
	vec4 front  = texelFetch(source_tex, max(coords - ivec3(0, 0, 1), ivec3(0,0,0)), 0);

	vec4 bC = texelFetch(b, coords, 0);
	
	frag_color =  (right + left + up + down + + back + front + alpha * bC) * rBeta;
}
