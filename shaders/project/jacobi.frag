#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler2D source_tex;   // x: the quantity being advected
uniform sampler2D b;
uniform float alpha;
uniform float rBeta;
//uniform float dt;
//uniform float rdx;          // 1 / grid scale
//uniform float dissipation;  // e.g. 1.0 for velocity, <1.0 for smoke/dye

//uniform ivec2 coords;
void main()
{
	ivec2 size = textureSize(source_tex, 0);
	ivec2 coords = ivec2(gl_FragCoord.xy);


	
	 //f4texRECTbilerp deosnt exist in GLSL, so we have to do it manually

	vec4 right = texelFetch(source_tex, min(coords + ivec2(1, 0), size -1),       0);
	vec4 left  = texelFetch(source_tex, max(coords - ivec2(1, 0), ivec2(0,0)),    0);
	vec4 up    = texelFetch(source_tex, min(coords + ivec2(0, 1), size -1),       0);
	vec4 down  = texelFetch(source_tex, max(coords - ivec2(0, 1), ivec2(0,0)),    0);

	vec4 bC = texelFetch(b, coords,0);
	
	frag_color =  (right + left + up + down + alpha * bC) * rBeta;
}
