#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler2D source_tex;   // w: the quantity being diverged
uniform sampler2D pressure_tex; // p
uniform float halfrdx; // 0.5 / gridscale

//uniform ivec2 coords;
void main()
{
	ivec2 size = textureSize(source_tex, 0);
	ivec2 coords = ivec2(gl_FragCoord.xy);

	float right = texelFetch(pressure_tex, min(coords + ivec2(1, 0), size -1)   , 0).r;
	float left  = texelFetch(pressure_tex, max(coords - ivec2(1, 0), ivec2(0,0)), 0).r;
	float up    = texelFetch(pressure_tex, min(coords + ivec2(0, 1), size -1)   , 0).r;
	float down  = texelFetch(pressure_tex, max(coords - ivec2(0, 1), ivec2(0,0)), 0).r;

    vec2 uNew = texelFetch(source_tex, coords, 0).xy;
    uNew -= vec2(right - left, up - down) * halfrdx;
	
	frag_color = vec4(uNew, 0.0, 1.0);
}
