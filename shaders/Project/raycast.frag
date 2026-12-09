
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
uniform vec3 planeNormal;

uniform float sheetWidth;
uniform float sheetHeight;

uniform sampler2D velocityTexture;
uniform sampler2D divergenceTexture;
uniform sampler2D pressureTexture;
uniform sampler2D dyeTexture;
uniform sampler2D boundaryTexture;

uniform bool showVelocity;
uniform bool showDivergence;
uniform bool showPressure;
uniform bool showDye;
uniform bool showBoundaries;


vec3 computeRay(vec2 ndc)
{
	vec4 near = inverseViewProjection * vec4(ndc, -1.0, 1.0);
	vec4 far  = inverseViewProjection * vec4(ndc,  1.0, 1.0);
	near /= near.w;
	far  /= far.w;
	return normalize(far.xyz - near.xyz);
}


//float map(vec3 point){
//	return point.length()- 1;
//}
//gav weird error och används inte



bool intersect(vec3 ray, out vec3 hitPosition, out float t) {
	

	float denom = dot(ray, planeNormal);

	 if (abs(denom) < 0.0001)
        return false;

	t = dot(planePosition - cameraPosition, planeNormal) / denom;

	if(t < 0)
		return false;

	 hitPosition = cameraPosition + t * ray;

	 return true;
}


vec3 velocityToColor(vec2 v) //snodde denna f�r att kunna representera alla riktningar
{
    float magnitude = length(v);

    if (magnitude < 0.0001)
        return vec3(0.0);

 
    float angle = atan(v.y, v.x);
	float hue = fract(angle / 6.2831853);

	vec3 color = 0.5 + 0.5 * cos( 6.2831853 * (hue + vec3(0.0, -0.333333, 0.333333)));

	return color * clamp(magnitude * 2.0, 0.0, 1.0);
}

void main()
{
    vec2 ndc = fs_in.texcoord * 2.0 - 1.0;

    vec4 farPoint = inverseViewProjection * vec4(ndc, 1.0, 1.0);
    farPoint /= farPoint.w;

    vec3 rayOrigin = cameraPosition;
    vec3 ray = computeRay(ndc);


    vec3 q; //positionen
    float t; // distansen

   
    if(!intersect(ray ,q, t))discard;
   
    vec2 uv = vec2(
        dot(q, planeRight) / sheetWidth + 0.5,
        dot(q, planeUp) / sheetHeight + 0.5
    );

    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) discard;


	vec3 color = vec3(0,0,0);

	if (showVelocity){
		color.rgb += velocityToColor(texture(velocityTexture, uv).xy);
	}
		//color.xy += texture(velocityTexture, uv).xy * 0.5 + vec2(0.5,0.5);
	if (showDye)
		color.rgb += texture(dyeTexture, uv).r ;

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
	if(showBoundaries){
		color = texture(boundaryTexture, uv).rgb * 1/2 + 1/2;
	}
	if(color == vec3(0,0,0))discard;
	
    frag_color =  vec4(color, 1.0);
}

