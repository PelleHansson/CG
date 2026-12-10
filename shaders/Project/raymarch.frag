
#version 410

in VS_OUT {
    vec2 texcoord;
} fs_in;

out vec4 frag_color;


uniform mat4 inverseViewProjection;
uniform vec3 cameraPosition;

uniform vec3 planePosition;
uniform vec3 planeRight;
uniform vec3 planeUp;
//uniform vec3 planeNormal;

uniform vec3 cubeDim;


uniform sampler2D velocityTexture;
uniform sampler2D divergenceTexture;
uniform sampler2D pressureTexture;
uniform sampler2D dyeTexture;

uniform bool showVelocity;
uniform bool showDivergence;
uniform bool showPressure;
uniform bool showDye;


vec3 computeRay(vec2 ndc)
{
	vec4 near = inverseViewProjection * vec4(ndc, -1.0, 1.0);
	vec4 far  = inverseViewProjection * vec4(ndc,  1.0, 1.0);
	near /= near.w;
	far  /= far.w;
	return normalize(far.xyz - near.xyz);
}
bool intersectPlane(vec3 rayDir, vec3 planeNormal, out vec3 hitPosition, out float t) {
	

	float denom = dot(rayDir, planeNormal);

	 if (abs(denom) < 0.0001)
        return false;

	t = dot(planePosition - cameraPosition, planeNormal) / denom;

	if(t < 0)
		return false;

	 hitPosition = cameraPosition + t * rayDir;

	 return true;
}
void intersectCube(vec3 rayDir, vec3 cubeDim, vec3 cubePos, vec3 cameraPosition, out vec3 hitIn, out vec3 hitOut) {
	
	vec3 top = vec3(0,1,0);
	vec3 bot = vec3(0, -1 , 0);
	vec3 right = vec3 (1, 0 ,0);
	vec3 left = vec3(-1, 0 ,0);
	vec3 front = vec3(0, 0 ,-1);
	vec3 back = vec3(0, 0 ,1);




	vec3 q = cubePos - cubeDim;

}



void main()
{
    vec2 ndc = fs_in.texcoord * 2.0 - 1.0;

    vec4 farPoint = inverseViewProjection * vec4(ndc, 1.0, 1.0);
    farPoint /= farPoint.w;

    vec3 rayOrigin = cameraPosition;
    vec3 rayDir = computeRay(ndc);


    vec3 q; //positionen
    float t; // distansen

   
    if(!intersect(rayDir ,q, t))discard;
   
    vec2 uv = vec2(
        dot(q, planeRight) / sheetWidth + 0.5,
        dot(q, planeUp) / sheetHeight + 0.5
    );

    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) discard;


	vec3 color = vec3(0,0,0);

	if (showVelocity){
		color.rgb += (texture(velocityTexture, uv).xy);
	}
		//color.xy += texture(velocityTexture, uv).xy * 0.5 + vec2(0.5,0.5);
	if (showDye)
		color.rgb += texture(dyeTexture, uv).rgb;

	if (showDivergence){
		float div = texture(divergenceTexture, uv).r;
		float strength =clamp(abs(div) * 5.0, 0.0, 1.0);
		vec3 divColor = (div >= 0.0)   ? vec3(0.871, 0.165, 0.847) :vec3(0.294, 0.871, 0.165);
		color.rgb += divColor * strength;
		if (showVelocity)
			color = mix(color, divColor, strength );
    	else
        	color = mix(vec3(0.5), divColor, strength);
	}

	if (showPressure){
		float pressure = texture(pressureTexture, uv).r;
		float strength =clamp(abs(pressure) * 2.0, 0.0, 1.0);
		vec3 pressureColor = (pressure >= 0.0)   ? vec3(0.165, 0.871, 0.824) : vec3(0.843, 0.090, 0.176);
		if (showVelocity || showDivergence)
			color = mix(color, pressureColor, strength * 0.5);
		else
			color = mix(vec3(0.5), pressureColor, strength);
	}
	if(color == vec3(0,0,0))discard;
	
    frag_color =  vec4(color, 1.0);
}


