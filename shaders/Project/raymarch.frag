
#version 410

in VS_OUT {
    vec2 texcoord;
} fs_in;

out vec4 frag_color;


uniform mat4 inverseViewProjection;
uniform vec3 cameraPosition;

//uniform vec3 planePosition;
//uniform vec3 planeRight;
//uniform vec3 planeUp;
//uniform vec3 planeNormal;

uniform ivec3 cubeDim;
uniform vec3 cubePos = vec3(0,0,0);


//uniform sampler2D velocityTexture;
//uniform sampler2D divergenceTexture;
//uniform sampler2D pressureTexture;

uniform sampler3D densityTexture;

uniform bool showVelocity;
uniform bool showDivergence;
uniform bool showPressure;
uniform bool showSmoke;

uniform int stepCount = 250;


vec3 computeRay(vec2 ndc)
{
	vec4 near = inverseViewProjection * vec4(ndc, -1.0, 1.0);
	vec4 far  = inverseViewProjection * vec4(ndc,  1.0, 1.0);
	near /= near.w;
	far  /= far.w;
	return normalize(far.xyz - near.xyz);
}

bool intersectCube(vec3 rayDir, vec3 cubeMin,vec3 cubeMax, vec3 rayOrigin, out float hitIn, out float hitOut) {
	vec3 invDir = 1.0 / rayDir;
	vec3 t0 = (cubeMin - rayOrigin) * invDir;
    vec3 t1 = (cubeMax - rayOrigin) * invDir;

    vec3 tMin = min(t0, t1);
    vec3 tMax = max(t0, t1);

	hitIn = max(max(tMin.x, tMin.y), tMin.z);
    hitOut  = min(min(tMax.x, tMax.y), tMax.z);
	return hitOut >= max(hitIn, 0.0);
}
bool border(vec3 uvw){
	float thickness = 0.2/max(max(cubeDim.x , cubeDim.y), cubeDim.z);
	vec3 c = min(uvw, 1 - uvw);
	
	return c.x + c.y < thickness||c.x + c.z < thickness||c.z + c.y < thickness;
}

vec3 worldToUVW(vec3 position, vec3 cubeMin, vec3 cubeMax)
{
    return (position - cubeMin) / (cubeMax - cubeMin);
}
vec4 rayMarch(vec3 rayDir, vec3 cubeMin,vec3 cubeMax, vec3 rayOrigin,float hitIn, float hitOut){
	
	float t = max(hitIn, 0.0);
	float stepSize = max(max(cubeDim.x , cubeDim.y), cubeDim.z) * 1.7/stepCount; //1.7 = sqrt 3 diangonalen 
	vec3 accumulatedColor = vec3(0.0);
    float accumulatedAlpha = 0.0;
	 for (int i = 0; i < stepCount; i++)
    {
        if (t > hitOut ) break;

        vec3 position = rayOrigin + rayDir * t;

        vec3 uvw = worldToUVW(position, cubeMin, cubeMax);

		if(border(uvw))return vec4(1,1,1,1); //checks if at border


        float density = texture(densityTexture, uvw).r;

   
        float alpha = 1.0 - exp(-density * stepSize);

        vec3 sampleColor = vec3(0.8, 0.8, 0.8);

    
        accumulatedColor += (1.0 - accumulatedAlpha) * alpha * sampleColor;

        accumulatedAlpha += (1.0 - accumulatedAlpha) * alpha;

        t += stepSize;
    }
	return vec4(accumulatedColor, accumulatedAlpha);
}




void main()
{
    vec2 ndc = fs_in.texcoord * 2.0 - 1.0;

    vec4 farPoint = inverseViewProjection * vec4(ndc, 1.0, 1.0);
    farPoint /= farPoint.w;

    vec3 rayOrigin = cameraPosition;
    vec3 rayDir = computeRay(ndc);


    //vec3 q = vec3(0,0,0); //positionen
    //float t; // distansen
	vec3 cubeMin = cubePos- cubeDim * 0.5f;
	vec3 cubeMax = cubePos + cubeDim * 0.5f;


	float hitIn;
    float hitOut;
	 if (!intersectCube(rayDir, cubeMin, cubeMax,rayOrigin, hitIn, hitOut)) discard;
   // if(!intersect(rayDir ,q, t))discard;
   
    

	
	//vec3 entryPosition = rayOrigin + rayDir * max(hitIn, 0.0);
	//vec3 uvw = worldToUVW(entryPosition, cubeMin, cubeMax);
	
	vec4 color = rayMarch(rayDir,cubeMin,cubeMax,rayOrigin,hitIn, hitOut);
	//if(border(uvw)){
	//	color = vec4(1,1,1,1);
	//}


	if(!showSmoke){
		color = vec4(0,0,0.4,1);

	}


	
    frag_color =  color;
}


