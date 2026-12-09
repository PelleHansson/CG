#version 410

layout(location = 0) out vec4 frag_color;

uniform sampler2D velocity_tex; // u
uniform sampler2D source_tex;   // x: dye/smoke density
uniform sampler2D temp_tex; // T: Temperature texture
uniform float mass_scale; // k: mass scale factor
uniform float scale; // sigma: scale factor
uniform float ambient_T; //Ambient Temperature
uniform vec3 planeUp; // j: Vertical direction ???
uniform float dt; //time step

void main()
{
	ivec2 coords = ivec2(gl_FragCoord.xy);

	vec2 u = texelFetch(velocity_tex, coords, 0).xy;

    vec4 color = texelFetch(source_tex, coords, 0);
	float T = texelFetch(temp_tex, coords, 0).r;
	float d = (color.r + color.g + color.b)/3.0;
    vec3 F = ((-mass_scale * d + scale * (T - ambient_T)) * planeUp) * dt;
    vec3 uNew = vec3(F.xy + u, F.z);

	frag_color = vec4(uNew, 1.0f);
}
