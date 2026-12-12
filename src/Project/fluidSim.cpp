// Do not use intrinsic functions, which allows using `constexpr` on GLM
// functions.
#define GLM_FORCE_PURE 1

#include "fluidSim.hpp"

#include "config.hpp"
#include "core/Bonobo.h"
#include "core/FPSCamera.h"
#include "core/helpers.hpp"
#include "core/node.hpp"
#include "core/opengl.hpp"
#include "core/ShaderProgramManager.hpp"

#include <imgui.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <tinyfiledialogs.h>

#include <array>
#include <clocale>
#include <cstdlib>
#include <stdexcept>
#include <random>
#include <vector>
#include <chrono>

project::FluidSim::FluidSim(WindowManager& windowManager) :
mCamera(0.5f * glm::half_pi<float>(),
	static_cast<float>(config::resolution_x) / static_cast<float>(config::resolution_y),
	0.01f, 1000.0f),
	inputHandler(), mWindowManager(windowManager), window(nullptr)
{
	WindowManager::WindowDatum window_datum{ inputHandler, mCamera, config::resolution_x, config::resolution_y, 0, 0, 0, 0 };

	window = mWindowManager.CreateGLFWWindow("EDAF80: Assignment 2", window_datum, config::msaa_rate);
	if (window == nullptr) {
		throw std::runtime_error("Failed to get a window: aborting!");
	}

	bonobo::init();
}

project::FluidSim::~FluidSim()
{

	bonobo::deinit();
}
void draw3d(GLuint texture, glm::ivec3 texDim , GLint layerID) {
	for (int z = 0; z < texDim.z; ++z)
	{
		glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,texture,0,z);
		glUniform1i(layerID, z);
		bonobo::drawFullscreen();
	}
}
void addSmoke(glm::vec3 pos, float radius, glm::vec3 texDim, float density, GLuint  & smokeTex  , GLuint & tempTex,float temp,  GLuint& pressTex, float press) {
	
	for (int x = std::max(pos.x - radius, 0.0f); x < std::min(pos.x + radius, texDim.x); x++) {
		for (int y = std::max(pos.y - radius, 0.0f); y < std::min(pos.y + radius, texDim.y); y++) {
			for (int z = std::max(pos.z - radius, 0.0f); z < std::min(pos.z + radius, texDim.z); z++) {

				float dx = float(x - pos.x);
				float dy = float(y - pos.y);
				float dz = float(z - pos.z);
				float c2 = dx * dx + dy * dy + dz*dz ;

				if (c2 <= radius * radius) {
					//int index = y * texDim.x + x;
					//float fadeoff = 1 - c2/(radius*radius); the non colored borders overwrote the movment
					glm::vec4 smoke = glm::vec4(density, 0, 0, 1);
					glBindTexture(GL_TEXTURE_3D, smokeTex);

					glTexSubImage3D(GL_TEXTURE_3D, 0, x, y, z, 1, 1, 1, GL_RGBA, GL_FLOAT, glm::value_ptr(smoke));

					glBindTexture(GL_TEXTURE_3D, tempTex);

					glTexSubImage3D(GL_TEXTURE_3D, 0,x, y, z, 1, 1, 1,GL_RED, GL_FLOAT, &temp);
					glBindTexture(GL_TEXTURE_3D, pressTex);

					glTexSubImage3D(GL_TEXTURE_3D, 0, x, y, z, 1, 1, 1, GL_RED, GL_FLOAT, &press);
				}
			}
		}
	}
	glBindTexture(GL_TEXTURE_3D, 0);
}
void project::FluidSim::run() {
	// Set up the camera
	mCamera.mWorld.SetTranslate(glm::vec3(0.0f, 0.0f, 25.0f));
	mCamera.mWorld.LookAt(glm::vec3(0.0f));
	mCamera.mMouseSensitivity = glm::vec2(0.003f);
	mCamera.mMovementSpeed = glm::vec3(3.0f); // 3 m/s => 10.8 km/h
	auto camera_position = mCamera.mWorld.GetTranslation();

	// Create the shader programs
	ShaderProgramManager program_manager;
	GLuint fallback_shader = 0u;
	program_manager.CreateAndRegisterProgram("Fallback",
		{ { ShaderType::vertex, "common/fallback.vert" },
		  { ShaderType::fragment, "common/fallback.frag" } },
		fallback_shader);
	if (fallback_shader == 0u) {
		LogError("Failed to load fallback shader");
		return;
	}
	GLuint raycast_shader = 0u;

	program_manager.CreateAndRegisterProgram(
		"raycast",
		{
			{ ShaderType::vertex, "project/fullscreen.vert" },
			{ ShaderType::fragment, "project/raymarch.frag" }
		},
		raycast_shader
	);


	if (raycast_shader == 0u) {
		LogError("Failed to load fullscreen shaders");
		return;
	}
	GLuint advect_shader = 0u;

	program_manager.CreateAndRegisterProgram(
		"advect",
		{
			{ ShaderType::vertex, "project/fullscreen.vert" },
			{ ShaderType::fragment, "project/advect.frag" }
		},
		advect_shader
	);

	if (advect_shader == 0u) {
		LogError("Failed to load advection shader");
		return;
	}
	
	GLuint divergence_shader = 0u;

	program_manager.CreateAndRegisterProgram(
		"divergence",
		{
			{ ShaderType::vertex, "project/fullscreen.vert" },
			{ ShaderType::fragment, "project/divergence.frag" }
		},
		divergence_shader	
	);
	if (divergence_shader == 0u) {
		LogError("Failed to load divergence shader");
		return;
	}
	GLuint jacobi_shader = 0u;

	program_manager.CreateAndRegisterProgram(
		"jacobi",
		{
			{ ShaderType::vertex, "project/fullscreen.vert" },
			{ ShaderType::fragment, "project/jacobi.frag" }
		},
		jacobi_shader	
	);
	if (jacobi_shader == 0u) {
		LogError("Failed to load jacobi shader");
		return;
	}
	GLuint gradient_shader = 0u;

	program_manager.CreateAndRegisterProgram(
		"gradient",
		{
			{ ShaderType::vertex, "project/fullscreen.vert" },
			{ ShaderType::fragment, "project/gradient.frag" }
		},
		gradient_shader
	);
	if (gradient_shader == 0u) {
		LogError("Failed to load gradient shader");
		return;
	}

	GLuint boundary_shader = 0u;

	program_manager.CreateAndRegisterProgram(
		"boundary",
		{
			{ ShaderType::vertex, "project/fullscreen.vert" },
			{ ShaderType::fragment, "project/boundary.frag" }
		},
		boundary_shader
	);
	if (boundary_shader == 0u) {
		LogError("Failed to load boundary shader");
		return;
	}

	GLuint buoyancy_shader = 0u;

	program_manager.CreateAndRegisterProgram(
		"buoyancy",
		{
			{ ShaderType::vertex, "project/fullscreen.vert" },
			{ ShaderType::fragment, "project/buoyancy.frag" }
		},
		buoyancy_shader
	);
	if (buoyancy_shader == 0u) {
		LogError("Failed to load buoyancy shader");
		return;
	}

	/*setting up shader uniforms*/

	glm::vec3 planePosition = glm::vec3(0.0f, 0.0f, 0.0f);
	glm::vec3 planeNormal = glm::vec3(0, 0, 1);

	glm::vec3 planeRight = glm::vec3(1, 0, 0);
	glm::vec3 planeUp = glm::vec3(0, 1, 0);

	

	
	
	const glm::ivec3 textureDim = glm::vec3(128, 128,128);
	const glm::ivec3 cubeDim = glm::vec3(10, 10, 10);

	glUseProgram(raycast_shader); // set the uniforms for the raycasting shader

	glUniform3iv(glGetUniformLocation(raycast_shader, "cubeDim"), 1, glm::value_ptr(cubeDim));
	//glUniform3fv(glGetUniformLocation(raycast_shader, "planeNormal"), 1, glm::value_ptr(planeNormal));
	//glUniform3fv(glGetUniformLocation(raycast_shader, "planeRight"), 1, glm::value_ptr(planeRight));
	//glUniform3fv(glGetUniformLocation(raycast_shader, "planeUp"), 1, glm::value_ptr(planeUp));

	//glUniform1f(glGetUniformLocation(raycast_shader, "sheetWidth"), sheetWidth);
	//glUniform1f(glGetUniformLocation(raycast_shader, "sheetHeight"), sheetHeight);




	//�ndv�nds senare
	float dt = 0.26f; //delta time, time step for the advection
	float rdx = 1.0f; //
	float dissipation = 1.0f; //








	/*
			Advection setup texture and buffer

			(velocity texture)
		*/ 


	GLuint velocityTextures[2] = { 0, 0 };
	glGenTextures(2, velocityTextures);

	std::vector<glm::vec4> initialVelocity(textureDim.x * textureDim.y * textureDim.z);
	// for (int y = 0; y < textureDim.y; ++y) {
	// 	for (int x = 0; x < textureDim.x; ++x) {

	// 		float px = (x + 0.5f) / textureDim.x * 2.0f - 1.0f; //set postion in the range [-1, 1]
	// 		float py = (y + 0.5f) / textureDim.y * 2.0f - 1.0f;


	// 		float vx = py; //start velocity is just dependent on where it starts
	// 		float vy = -px;

	// 		int index = y * textureDim.x + x;
	// 		//initialVelocity[index] = glm::vec4(vx, vy, 0.0f, 0.0f);
	// 	}
	// }

	for (int i = 0; i < 2; ++i) {

		glBindTexture(GL_TEXTURE_3D, velocityTextures[i]);
		glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA32F,textureDim.x,textureDim.y,textureDim.z,0,GL_RGBA,GL_FLOAT,initialVelocity.data());

		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}

	
	glBindTexture(GL_TEXTURE_3D, 0);

	GLuint velocityFBOs[2] = { 0, 0 };
	glGenFramebuffers(2, velocityFBOs);

	for (int i = 0; i < 2; ++i) {
		glBindFramebuffer(GL_FRAMEBUFFER, velocityFBOs[i]);

		glFramebufferTexture(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,velocityTextures[i],0);

		GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &drawBuffer);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			throw std::runtime_error("Velocity framebuffer is incomplete!");
		}
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	/*
		Divergence texture and framebuffer

	*/


	GLuint divergenceTexture = 0;
	glGenTextures(1, &divergenceTexture);

	glBindTexture(GL_TEXTURE_3D, divergenceTexture);

	glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, textureDim.x, textureDim.y, textureDim.z, 0, GL_RED, GL_FLOAT, nullptr);//init without data and only R as we only use the red channel for divergence

	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindTexture(GL_TEXTURE_3D, 0);

	GLuint divergenceFBO = 0;
	glGenFramebuffers(1, &divergenceFBO);

	glBindFramebuffer(GL_FRAMEBUFFER, divergenceFBO);

	glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, divergenceTexture, 0);//attach the divergence texture to the framebuffer

	GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
	glDrawBuffers(1, &drawBuffer);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		throw std::runtime_error("Divergence framebuffer is incomplete!");
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	/*
	 Jacobi texture and framebuffer
	*/

	float density = 0.8f;
	float r = 0.3f; // % 


	GLuint pressureTextures[2] = { 0, 0 };
	
	glGenTextures(2, pressureTextures);

	for (int i = 0; i < 2; ++i) {

		glBindTexture(GL_TEXTURE_3D, pressureTextures[i]);

		glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F, textureDim.x, textureDim.y, textureDim.z, 0, GL_RED, GL_FLOAT, nullptr);//init without data and only R as we only use the red channel for divergence

		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	}
	glBindTexture(GL_TEXTURE_3D, 0);
	std::vector<float> initialPressure(	textureDim.x * textureDim.y * textureDim.z, 0.0f); //sets them all to 0 
	for (int z = 0; z < textureDim.z; ++z) {
		for (int y = 0; y < textureDim.y; ++y) {
			for (int x = 0; x < textureDim.x; ++x) {

				float px = (x + 0.5f) / textureDim.x * 2.0f - 1.0f;
				float py = (y + 0.5f) / textureDim.y * 2.0f - 1.0f;
				float pz = (z + 0.5f) / textureDim.z * 2.0f - 1.0f;
				float c2 = px * px + py * py + pz * pz; //a^2 + b^2 = c^2 with center at 0 so creates a circle

				if (c2 < r * r) {
					int index = z * textureDim.y * textureDim.x + y * textureDim.x + x;
					//xxxxxxxxx      xyxyxyyxyx  xyzxyzxyzxyz xxyzxxyzxxyz xxyyzxxyyz xxyyzz
					//initialPressure[index] = density;
				}
			}
		}
	}
	for (int i = 0; i < 2; ++i) {
		glBindTexture(GL_TEXTURE_3D, pressureTextures[i]);

		glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, textureDim.x, textureDim.y, textureDim.z, GL_RED,GL_FLOAT,initialPressure.data());
	}
	glBindTexture(GL_TEXTURE_3D, 0);

	GLuint pressureFBOs[2] = { 0, 0 };
	glGenFramebuffers(2, pressureFBOs);

	for (int i = 0; i < 2; ++i) {


		glBindFramebuffer(GL_FRAMEBUFFER, pressureFBOs[i]);

		glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, pressureTextures[i], 0);//attach the pressure texture to the framebuffer

		GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &drawBuffer);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			throw std::runtime_error("Jacobi framebuffer is incomplete!");
		}
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);



	//dyes

	GLuint densityTextures[2] = { 0, 0 };
	GLuint densityFBOs[2] = { 0, 0 };
	int currentDensity = 0;

	glGenTextures(2, densityTextures);

	
	std::vector<float> initialDye(textureDim.x * textureDim.y * textureDim.z,0.0f);
	for (int z = 0; z < textureDim.z; ++z) {
		for (int y = 0; y < textureDim.y; ++y) {
			for (int x = 0; x < textureDim.x; ++x) {

				float px = (x + 0.5f) / textureDim.x * 2.0f - 1.0f;
				float py = (y + 0.5f) / textureDim.y * 2.0f - 1.0f;
				float pz = (z + 0.5f) / textureDim.z * 2.0f - 1.0f;
				float c2 = px * px + py * py + pz*pz; //a^2 + b^2 = c^2 with center at 0 so creates a circle

				if (c2 < r*r ) {
					int index =z * textureDim.y * textureDim.x +y * textureDim.x +x;
					//xxxxxxxxx      xyxyxyyxyx  xyzxyzxyzxyz xxyzxxyzxxyz xxyyzxxyyz xxyyzz
					//initialDye[index] = density;
				}
			}
		}
	}

	for (int i = 0; i < 2; ++i) {
		glBindTexture(GL_TEXTURE_3D, densityTextures[i]);

		glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F,textureDim.x, textureDim.y, textureDim.z, 0,GL_RED, GL_FLOAT, initialDye.data());

		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	}

	glBindTexture(GL_TEXTURE_3D, 0);

	glGenFramebuffers(2, densityFBOs);

	for (int i = 0; i < 2; ++i) {
		glBindFramebuffer(GL_FRAMEBUFFER, densityFBOs[i]);

		glFramebufferTexture(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,densityTextures[i],0);
	
		GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &drawBuffer);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
			throw std::runtime_error("Density framebuffer is incomplete!");
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	//Temperatures

	GLuint temperatureTexture = 0u;
	float ambientTemperature =0.0f; // 5 grader celsius för varför inte antar [0, 255] till [0, 1]
	float localTemperature = 1.0; // idunno man 

	glGenTextures(1, &temperatureTexture);

	std::vector<float> initialTemperature(textureDim.x * textureDim.y * textureDim.z,ambientTemperature);
	for (int z = 0; z < textureDim.z; ++z) {
		for (int y = 0; y < textureDim.y; ++y) {
			for (int x = 0; x < textureDim.x; ++x) {

				float px = (x + 0.5f) / textureDim.x * 2.0f - 1.0f;
				float py = (y + 0.5f) / textureDim.y * 2.0f - 1.0f;
				float pz = (z + 0.5f) / textureDim.z * 2.0f - 1.0f;
				float c2 = px * px + py * py + pz * pz; //a^2 + b^2 = c^2 with center at 0 so creates a circle

				if (c2 < r * r) {
					int index = z * textureDim.y * textureDim.x + y * textureDim.x + x;
					//xxxxxxxxx      xyxyxyyxyx  xyzxyzxyzxyz xxyzxxyzxxyz xxyyzxxyyz xxyyzz
					//initialTemperature[index] =localTemperature;
				}
			}
		}
	}
	glBindTexture(GL_TEXTURE_3D, temperatureTexture);

	glTexImage3D(GL_TEXTURE_3D, 0, GL_R32F,textureDim.x, textureDim.y, textureDim.z, 0,GL_RED, GL_FLOAT, initialTemperature.data());

	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	glBindTexture(GL_TEXTURE_3D, 0);

	/*
		Border texture
	*/

	GLuint boundaryTexture = 0u;

	glGenTextures(1, &boundaryTexture);

	std::vector<glm::vec4> initialOffsets(textureDim.x * textureDim.y * textureDim.z ,glm::vec4(0.0f));
	float bound_right = (textureDim.x - 0.5f) / textureDim.x * 2.0f - 1.0f;
	float bound_left = 0.5f / textureDim.x * 2.0f - 1.0f;

	float bound_top = (textureDim.y - 0.5f) / textureDim.y * 2.0f - 1.0f;
	float bound_bottom = 0.5f / textureDim.y * 2.0f - 1.0f;
	
	float bound_back = (textureDim.z - 0.5f) / textureDim.z * 2.0f - 1.0f;
	float bound_front = 0.5f / textureDim.z * 2.0f - 1.0f;
	for (int z = 0; z < textureDim.z; ++z) {
		float pz = (z + 0.5f) / textureDim.z * 2.0f - 1.0f;
		//bool not_top_or_bottom = py != bound_bottom || py != bound_top;

		for (int y = 0; y < textureDim.y; ++y) {
			float py = (y + 0.5f) / textureDim.y * 2.0f - 1.0f;
			//bool not_left_or_right = px != bound_left || px != bound_right;

			for (int x = 0; x < textureDim.x; ++x){
				float px = (x + 0.5f) / textureDim.x * 2.0f - 1.0f;
				int index = z * textureDim.y * textureDim.x + y * textureDim.x + x;
				glm::vec3 offset = glm::vec3(0.0f);

				if(py == bound_bottom) offset += glm::vec3(0.0f, 1.0f, 0.0f);

				if(px == bound_left) offset += glm::vec3(1.0f, 0.0f, 0.0f);

				if(py == bound_top) offset += glm::vec3(0.0f, -1.0f, 0.0f);

				if(px == bound_right) offset += glm::vec3(-1.0f, 0.0f, 0.0f);

				if(pz == bound_front) offset += glm::vec3(0.0f, 0.0f, 1.0f);

				if(pz == bound_back) offset += glm::vec3(0.0f, 0.0f, -1.0f);

				initialOffsets[index] = glm::vec4(offset, 1.0f);
			}
		}
	}

	glBindTexture(GL_TEXTURE_3D, boundaryTexture);

	glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA32F,textureDim.x, textureDim.y, textureDim.z, 0,GL_RGBA, GL_FLOAT, initialOffsets.data());

	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	glBindTexture(GL_TEXTURE_3D, 0);

	/*
	Set up for rendering
	*/




	glClearDepthf(1.0f);
	glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
	
	glEnable(GL_DEPTH_TEST);


	auto lastTime = std::chrono::high_resolution_clock::now();

	bool pause_animation = true;
	bool use_orbit_camera = true;
	bool showVelocity = false;
	bool showDivergence = false;
	bool showPressure = false;
	bool showBox = true;
	bool addDye = false;
	bool showBoundaries = false;

	auto cull_mode = bonobo::cull_mode_t::disabled;
	auto polygon_mode = bonobo::polygon_mode_t::fill;
	bool show_logs = true;
	bool show_gui = true;
	bool shader_reload_failed = false;
	bool show_basis = false;
	float basis_thickness_scale = 1.0f;
	float basis_length_scale = 1.0f;

	changeCullMode(cull_mode);

	const int jacobiIterations = 30; //testar fram

	int currentVelocity = 0;
	int currentPressure = 0;

	float orbitYaw = 0.0f;
	float orbitPitch = 0.0f;
	float orbitRadius = 30.0f;
	GLint layerID;
	glm::vec2 mousePos = inputHandler.GetMousePosition();

	float radius = 10;
	glm::ivec3 smokePos = textureDim / 2;
	float dens = 0.8;
	float tempature = localTemperature;

	while (!glfwWindowShouldClose(window)) {
		auto const nowTime = std::chrono::high_resolution_clock::now();
		auto const deltaTimeUs = std::chrono::duration_cast<std::chrono::microseconds>(nowTime - lastTime);
		lastTime = nowTime;
		

		auto& io = ImGui::GetIO();
		inputHandler.SetUICapture(io.WantCaptureMouse, io.WantCaptureKeyboard);

		glfwPollEvents();
		inputHandler.Advance();
		mCamera.Update(deltaTimeUs, inputHandler);
		camera_position = mCamera.mWorld.GetTranslation();

		if (inputHandler.GetKeycodeState(GLFW_KEY_R) & JUST_PRESSED) {
			shader_reload_failed = !program_manager.ReloadAllPrograms();
			if (shader_reload_failed)
				tinyfd_notifyPopup("Shader Program Reload Error",
					"An error occurred while reloading shader programs; see the logs for details.\n"
					"Rendering is suspended until the issue is solved. Once fixed, just reload the shaders again.",
					"error");
		}
		if (inputHandler.GetKeycodeState(GLFW_KEY_F3) & JUST_RELEASED)
			show_logs = !show_logs;
		if (inputHandler.GetKeycodeState(GLFW_KEY_F2) & JUST_RELEASED)
			show_gui = !show_gui;

		glm::vec2 newMousePos = inputHandler.GetMousePosition();
		
		if (inputHandler.GetKeycodeState(GLFW_KEY_F11) & JUST_RELEASED)
			mWindowManager.ToggleFullscreenStatusForWindow(window);


		if (!inputHandler.IsMouseCapturedByUI() && (inputHandler.GetMouseState(GLFW_MOUSE_BUTTON_LEFT) & PRESSED)) {
			glm::vec2 mouseDelta = mousePos - newMousePos;
			orbitYaw += mouseDelta.x * mCamera.mMouseSensitivity.x;
			orbitPitch += mouseDelta.y * mCamera.mMouseSensitivity.y;
			//orbitPitch = glm::clamp(orbitPitch, 0.05f, glm::half_pi<float>() - 0.05f);
		}
		mousePos = newMousePos;
		if (use_orbit_camera) {
			glm::vec3 cameraOffset;
			cameraOffset.x = orbitRadius * std::cos(orbitPitch) * std::sin(orbitYaw);
			cameraOffset.y = orbitRadius * std::sin(orbitPitch);
			cameraOffset.z = orbitRadius * std::cos(orbitPitch) * std::cos(orbitYaw);
			mCamera.mWorld.SetTranslate(cameraOffset);
			mCamera.mWorld.LookAt(glm::vec3(0.0f));
		}
		//mCamera.mWorld.LookAt(boatPos);


		int framebuffer_width, framebuffer_height;
		glfwGetFramebufferSize(window, &framebuffer_width, &framebuffer_height);
		glViewport(0, 0, framebuffer_width, framebuffer_height);

	


		mWindowManager.NewImGuiFrame();

		glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
		bonobo::changePolygonMode(polygon_mode);

		
		if (!shader_reload_failed)
		{


			if (!pause_animation) {
				glDisable(GL_BLEND);
				//	elapsed_time_s += std::chrono::duration<float>(deltaTimeUs).count();

				int nextVelocity = 1 - currentVelocity; //swtich between 0 and 1 for saving the current and next velocity textures

				//Boundary

				glBindFramebuffer(GL_FRAMEBUFFER, velocityFBOs[nextVelocity]);
				glViewport(0, 0, textureDim.x, textureDim.y);
				glUseProgram(boundary_shader);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
				glUniform1i(glGetUniformLocation(boundary_shader, "source_tex"), 0);

				glActiveTexture(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_3D, boundaryTexture);
				glUniform1i(glGetUniformLocation(boundary_shader, "boundary_tex"), 1);

				glUniform1f(glGetUniformLocation(boundary_shader, "scale"), -1);

				layerID =glGetUniformLocation(boundary_shader, "layer");
				draw3d(velocityTextures[nextVelocity], textureDim, layerID);

				currentVelocity = nextVelocity;

				nextVelocity = 1 - currentVelocity;

				// Advect the velocity field

				glBindFramebuffer(GL_FRAMEBUFFER, velocityFBOs[nextVelocity]);
				glViewport(0, 0, textureDim.x, textureDim.y);
				glUseProgram(advect_shader);
				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
				glUniform1i(glGetUniformLocation(advect_shader, "velocity_tex"), 0);

				glActiveTexture(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
				glUniform1i(glGetUniformLocation(advect_shader, "source_tex"), 1);

				glUniform1f(glGetUniformLocation(advect_shader, "dt"), dt);

				glUniform1f(glGetUniformLocation(advect_shader, "rdx"), rdx);

				glUniform1f(glGetUniformLocation(advect_shader, "dissipation"), dissipation);
				layerID = glGetUniformLocation(advect_shader, "layer");
				draw3d(velocityTextures[nextVelocity], textureDim, layerID);

				currentVelocity = nextVelocity;
				nextVelocity = 1 - currentVelocity;
				
				//dye pass
				int nextDensity = 1 - currentDensity;

				glBindFramebuffer(GL_FRAMEBUFFER, densityFBOs[nextDensity]);
				glViewport(0, 0, textureDim.x, textureDim.y);
				
				glUseProgram(boundary_shader);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, densityTextures[currentDensity]);
				glUniform1i(glGetUniformLocation(boundary_shader, "source_tex"), 0);

				glActiveTexture(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_3D, boundaryTexture);
				glUniform1i(glGetUniformLocation(boundary_shader, "boundary_tex"), 1);

				glUniform1f(glGetUniformLocation(boundary_shader, "scale"), 0);

				layerID = glGetUniformLocation(boundary_shader, "layer");
				draw3d(densityTextures[nextDensity], textureDim, layerID);

				currentDensity = nextDensity;
				nextDensity = 1 - currentDensity;

				glBindFramebuffer(GL_FRAMEBUFFER, densityFBOs[nextDensity]);
				glViewport(0, 0, textureDim.x, textureDim.y);

				glUseProgram(advect_shader);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
				glUniform1i(glGetUniformLocation(advect_shader, "velocity_tex"), 0);

				glActiveTexture(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_3D, densityTextures[currentDensity]);
				glUniform1i(glGetUniformLocation(advect_shader, "source_tex"), 1);

				glUniform1f(glGetUniformLocation(advect_shader, "dt"), dt);
				glUniform1f(glGetUniformLocation(advect_shader, "rdx"), rdx);
				glUniform1f(glGetUniformLocation(advect_shader, "dissipation"), 0.999f);

				
				layerID = glGetUniformLocation(advect_shader, "layer");
				draw3d(densityTextures[nextDensity], textureDim, layerID);

				currentDensity = nextDensity;

				//Dye/Velocity buoyancy

				glBindFramebuffer(GL_FRAMEBUFFER, velocityFBOs[nextVelocity]);
				glViewport(0, 0, textureDim.x, textureDim.y);

				glUseProgram(buoyancy_shader);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, densityTextures[currentDensity]);
				glUniform1i(glGetUniformLocation(buoyancy_shader, "source_tex"), 0);

				glActiveTexture(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_3D, temperatureTexture);
				glUniform1i(glGetUniformLocation(buoyancy_shader, "temp_tex"), 1);

				glActiveTexture(GL_TEXTURE2);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
				glUniform1i(glGetUniformLocation(buoyancy_shader, "velocity_tex"), 2);

				glUniform1f(glGetUniformLocation(buoyancy_shader, "mass_scale"), 0.05f);
				glUniform1f(glGetUniformLocation(buoyancy_shader, "scale"), 0.3f);
				glUniform1f(glGetUniformLocation(buoyancy_shader, "ambient_T"), ambientTemperature);
				glUniform3fv(glGetUniformLocation(buoyancy_shader, "planeUp"), 1, glm::value_ptr(planeUp));
				glUniform1f(glGetUniformLocation(buoyancy_shader, "dt"), dt);

				layerID = glGetUniformLocation(buoyancy_shader, "layer");
				draw3d(velocityTextures[nextVelocity], textureDim, layerID);

				currentVelocity = nextVelocity;

				//divergence

				glBindFramebuffer(GL_FRAMEBUFFER, divergenceFBO);
				glViewport(0, 0, textureDim.x, textureDim.y);
				glUseProgram(divergence_shader);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);

				glUniform1i(glGetUniformLocation(divergence_shader, "source_tex"), 0); //send in the velocity texture to the divergence shader as source_tex
				float halfrdx = 0.5f * rdx;

				glUniform1f(glGetUniformLocation(divergence_shader, "halfrdx"),	halfrdx);


				layerID = glGetUniformLocation(divergence_shader, "layer");
				draw3d(divergenceTexture, textureDim, layerID);

				//jacobi solver
				float alpha = -1.0f / (rdx * rdx);
				float rBeta = 1.0f / 6.0f;
				//loop over the jacobi iterations and solve for pressure
				for (int i = 0; i < jacobiIterations; i++) {
					int nextPressure = 1 - currentPressure; //swtich between 0 and 1 for saving the current and next pressure textures
					////Boundary conditions
					//glBindFramebuffer(GL_FRAMEBUFFER, pressureFBOs[nextPressure]);
					//glViewport(0, 0, textureDim.x, textureDim.y);
					//glUseProgram(boundary_shader);

					//glActiveTexture(GL_TEXTURE0);
					//glBindTexture(GL_TEXTURE_3D, pressureTextures[currentPressure]);
					//glUniform1i(glGetUniformLocation(boundary_shader, "source_tex"), 0);

					//glActiveTexture(GL_TEXTURE1);
					//glBindTexture(GL_TEXTURE_3D, boundaryTexture);
					//glUniform1i(glGetUniformLocation(boundary_shader, "boundary_tex"), 1);

					//glUniform1f(glGetUniformLocation(boundary_shader, "scale"), 1);

					//layerID = glGetUniformLocation(boundary_shader, "layer");
					//draw3d(pressureTextures[nextPressure], textureDim, layerID);
					//currentPressure = nextPressure;


					//nextPressure = 1 - currentPressure;
					//Poisson
					glBindFramebuffer(GL_FRAMEBUFFER, pressureFBOs[nextPressure]);
					glViewport(0, 0, textureDim.x, textureDim.y);
					glUseProgram(jacobi_shader);

					glActiveTexture(GL_TEXTURE0);
					glBindTexture(GL_TEXTURE_3D, pressureTextures[currentPressure]);
					glUniform1i(glGetUniformLocation(jacobi_shader, "source_tex"), 0);

					glActiveTexture(GL_TEXTURE1);
					glBindTexture(GL_TEXTURE_3D, divergenceTexture);
					glUniform1i(glGetUniformLocation(jacobi_shader, "b"), 1);
					glActiveTexture(GL_TEXTURE3);
					glBindTexture(GL_TEXTURE_3D, boundaryTexture);
					glUniform1i(glGetUniformLocation(jacobi_shader, "boundary_tex"), 1);
					
					glUniform1f(glGetUniformLocation(jacobi_shader, "alpha"), alpha);
					glUniform1f(glGetUniformLocation(jacobi_shader, "rBeta"), rBeta);
					layerID = glGetUniformLocation(jacobi_shader, "layer");
					draw3d(pressureTextures[nextPressure], textureDim, layerID);
					currentPressure = nextPressure;
				}

				glUseProgram(0);

				//Boundary
				nextVelocity = 1 - currentVelocity;

				glBindFramebuffer(GL_FRAMEBUFFER, velocityFBOs[nextVelocity]);
				glViewport(0, 0, textureDim.x, textureDim.y);
				glUseProgram(boundary_shader);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
				glUniform1i(glGetUniformLocation(boundary_shader, "source_tex"), 0);

				glActiveTexture(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_3D, boundaryTexture);
				glUniform1i(glGetUniformLocation(boundary_shader, "boundary_tex"), 1);

				glUniform1f(glGetUniformLocation(boundary_shader, "scale"), -1);

				layerID = glGetUniformLocation(boundary_shader, "layer");
				draw3d(velocityTextures[nextVelocity], textureDim, layerID);

				currentVelocity = nextVelocity;

				nextVelocity = 1 - currentVelocity;

				glBindFramebuffer(GL_FRAMEBUFFER, velocityFBOs[nextVelocity]);
				glViewport(0, 0, textureDim.x, textureDim.y);

				glUseProgram(gradient_shader);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
				glUniform1i(glGetUniformLocation(gradient_shader, "source_tex"), 0);

				glActiveTexture(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_3D, pressureTextures[currentPressure]);
				glUniform1i(glGetUniformLocation(gradient_shader, "pressure_tex"), 1);

				glUniform1f(glGetUniformLocation(gradient_shader, "halfrdx"),0.5f * rdx);

				layerID = glGetUniformLocation(gradient_shader, "layer");
				draw3d(velocityTextures[nextVelocity], textureDim, layerID);

				currentVelocity = nextVelocity;

			}//inte pausad 


			
			glBindFramebuffer(GL_FRAMEBUFFER, 0);

			// raycast everything to the screen
			glViewport(0, 0, framebuffer_width, framebuffer_height);

			glDisable(GL_DEPTH_TEST);
			glDisable(GL_CULL_FACE);

			glUseProgram(raycast_shader);
		
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_3D, velocityTextures[currentVelocity]);
			glUniform1i(glGetUniformLocation(raycast_shader, "velocityTexture"),0);

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_3D, divergenceTexture);
			glUniform1i(glGetUniformLocation(raycast_shader, "divergenceTexture"), 1);

			glActiveTexture(GL_TEXTURE2);
			glBindTexture(GL_TEXTURE_3D, pressureTextures[currentPressure]);
			glUniform1i(glGetUniformLocation(raycast_shader, "pressureTexture"), 2);
			glActiveTexture(GL_TEXTURE3);
			glBindTexture(GL_TEXTURE_3D, densityTextures[currentDensity]);
			glUniform1i(glGetUniformLocation(raycast_shader, "densityTexture"), 3);
			glActiveTexture(GL_TEXTURE4);
			glBindTexture(GL_TEXTURE_3D, boundaryTexture);
			glUniform1i(glGetUniformLocation(raycast_shader, "BoundaryTexture"), 4);

			glUniform1i(glGetUniformLocation(raycast_shader, "showBox"), showBox);
	

			glEnable(GL_BLEND);
			glBlendEquation(GL_FUNC_ADD);
			glBlendFunc(GL_ONE, GL_ONE);




			glm::mat4 viewProjection = mCamera.GetWorldToClipMatrix();
			glm::mat4 inverseViewProjection = glm::inverse(viewProjection);
			glm::vec3 cameraPosition =	mCamera.mWorld.GetTranslation();

			GLint invVP_location = glGetUniformLocation(raycast_shader,"inverseViewProjection");

			glUniformMatrix4fv(invVP_location,1,GL_FALSE,glm::value_ptr(inverseViewProjection));


			GLint camera_location = glGetUniformLocation(raycast_shader,"cameraPosition");
			glUniform3fv(camera_location,1,glm::value_ptr(cameraPosition));
	

			bonobo::drawFullscreen();

			glUseProgram(0u);

			glEnable(GL_DEPTH_TEST);

			glEnable(GL_CULL_FACE);
			glDisable(GL_BLEND);
		}


		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);



		bool opened = ImGui::Begin("Scene Control", nullptr, ImGuiWindowFlags_None);
		if (opened) {
			ImGui::Checkbox("Pause animation", &pause_animation);
			if (ImGui::Button("reset scene")) {
				for (int i = 0; i < 2; ++i) {
					glBindTexture(GL_TEXTURE_3D, velocityTextures[i]);
					glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, textureDim.x, textureDim.y, textureDim.z, GL_RGBA, GL_FLOAT, initialVelocity.data());
				}
				currentVelocity = 0;

				for (int i = 0; i < 2; ++i) {
					glBindTexture(GL_TEXTURE_3D, pressureTextures[i]);

					glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, textureDim.x, textureDim.y, textureDim.z, GL_RED, GL_FLOAT,initialPressure.data());
				}
				currentPressure = 0;

				for (int i = 0; i < 2; ++i) {
					glBindTexture(GL_TEXTURE_3D, densityTextures[i]);
					glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, textureDim.x, textureDim.y, textureDim.z, GL_RED, GL_FLOAT,initialDye.data());
				}
				currentDensity = 0;
				glBindTexture(GL_TEXTURE_3D, 0);
			}

			
			
			
			
			
			ImGui::Separator();
			ImGui::Checkbox("Use orbit camera", &use_orbit_camera);
			ImGui::Separator();

			ImGui::SliderFloat("Timestep", &dt, 0.0f, 1.0f);
			ImGui::Separator();

			if (ImGui::Button("add smoke")) {

				addSmoke(smokePos, radius, textureDim, dens, densityTextures[currentDensity], temperatureTexture, tempature, pressureTextures[currentPressure], density);

			}
			ImGui::Checkbox("Constant smoke", &addDye);
			if (addDye) {
			
				addSmoke(smokePos, radius, textureDim, dens, densityTextures[currentDensity], temperatureTexture, tempature, pressureTextures[currentPressure], density);
			}
			ImGui::SliderFloat("Radius",&radius ,1.0f, 20.0f);
			ImGui::SliderFloat("Density", &dens, 0.0f, 1.0f);
			ImGui::SliderFloat("Temp", &tempature, 0.0f, 1.0f);
			ImGui::Separator();
			ImGui::Text("Smoke position");
			ImGui::SliderInt("X", &smokePos.x, 0, textureDim.x);
			ImGui::SliderInt("Y", &smokePos.y, 0, textureDim.y);
			ImGui::SliderInt("Z", &smokePos.z, 0, textureDim.z);
			ImGui::Separator();

			ImGui::Text("Texture Display");
			ImGui::Checkbox("Show frame", &showBox);
			

			
			
		}
		
		ImGui::End();

		/*if (show_basis)
			bonobo::renderBasis(basis_thickness_scale, basis_length_scale, mCamera.GetWorldToClipMatrix());
		if (show_logs)
			Log::View::Render();*/
		mWindowManager.RenderImGuiFrame(show_gui);

		glfwSwapBuffers(window);
	}






	// Cleanup

	glDeleteTextures(2, velocityTextures);
	glDeleteFramebuffers(2, velocityFBOs);
	glDeleteTextures(1, &divergenceTexture);
	glDeleteFramebuffers(1, &divergenceFBO);
	glDeleteTextures(2, pressureTextures);
	glDeleteFramebuffers(2, pressureFBOs);
	glDeleteTextures(1, &boundaryTexture);


}
int main()
{
	std::setlocale(LC_ALL, "");

	Bonobo framework;

	try {
		project::FluidSim fluidSim(framework.GetWindowManager());
		fluidSim.run();
	} catch (std::runtime_error const& e) {
		LogError(e.what());
	}
}






