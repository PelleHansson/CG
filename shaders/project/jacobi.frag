#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler2D source_tex;   // x: the quantity being advected
uniform sampler2D b;
uniform float alpha;
uniform float rBeta;
uniform float dt;
uniform float rdx;          // 1 / grid scale
uniform float dissipation;  // e.g. 1.0 for velocity, <1.0 for smoke/dye

//uniform ivec2 coords;
vec4 jacobi(ivec2 coords)
{
	coords = ivec2(gl_FragCoord.xy);


	

	
	 //f4texRECTbilerp deosnt exist in GLSL, so we have to do it manually

	vec4 right = texelFetch(source_tex, coords + ivec2(1, 0), 0);
	vec4 left  = texelFetch(source_tex, coords - ivec2(1, 0), 0);
	vec4 up    = texelFetch(source_tex, coords + ivec2(0, 1), 0);
	vec4 down  = texelFetch(source_tex, coords - ivec2(0, 1), 0);

	vec4 bC = texelFetch(b, coords,0);
	
	return (right + left + up + down + alpha * bC) * rBeta;
}
