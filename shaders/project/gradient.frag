#version 410

layout(location = 0) out vec4 frag_color;


uniform sampler3D source_tex;   // w: the quantity being diverged
uniform sampler3D pressure_tex; // p
uniform float halfrdx; // 0.5 / gridscale
uniform int layer;
//uniform ivec2 coords;
void main()
{
	ivec3 size = textureSize(source_tex, 0);
	ivec3 coords = ivec3(ivec2(gl_FragCoord.xy), layer);

	float right = texelFetch(pressure_tex, min(coords + ivec3(1, 0, 0), size - 1), 0).r;
	float left  = texelFetch(pressure_tex, max(coords - ivec3(1, 0, 0), ivec3(0,0,0)), 0).r;
	
	float up    = texelFetch(pressure_tex, min(coords + ivec3(0, 1, 0), size - 1), 0).r;
	float down  = texelFetch(pressure_tex, max(coords - ivec3(0, 1, 0), ivec3(0,0,0)), 0).r;
	
	float back   = texelFetch(pressure_tex, min(coords + ivec3(0, 0, 1), size - 1), 0).r;
	float front  = texelFetch(pressure_tex, max(coords - ivec3(0, 0, 1), ivec3(0,0,0)), 0).r;

    vec3 uNew = texelFetch(source_tex, coords, 0).xyz;
    uNew -= vec3(right - left, up - down, back - front) * halfrdx;
	
	frag_color = vec4(uNew, 1.0);
}
