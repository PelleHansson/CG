#version 410

layout(location = 0) out vec4 frag_color;

uniform sampler3D velocity_tex; // u
uniform sampler3D source_tex;   // x: dye/smoke density
uniform sampler3D temp_tex; // T: Temperature texture
uniform float mass_scale; // k: mass scale factor
uniform float scale; // sigma: scale factor
uniform float ambient_T; //Ambient Temperature
uniform vec3 planeUp; // j: Vertical direction ???
uniform float dt; //time step

uniform int layer;
void main()
{
	ivec3 coords = ivec3(ivec2(gl_FragCoord.xy), layer);

	vec3 u = texelFetch(velocity_tex, coords, 0).xyz;

    vec4 color = texelFetch(source_tex, coords, 0);
	float T = texelFetch(temp_tex, coords, 0).r;
	float d = color.r;
    vec3 F = ((-mass_scale * d + scale * (T - ambient_T)) * -planeUp) * dt; 
    

	frag_color = vec4(F + u, 1.0f);
}

