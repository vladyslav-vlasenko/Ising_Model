#pragma once


#include "Shader.h"
#include "Calculate_Modul.h"
#include "Interface.h"

class System : public Processor
{
private:
	unsigned int SysSpinsTexture, SysVAO, SysVBO, SysEBO;
	Program* program = nullptr;
	cl_mem cl_SysSpinsTexture;
	cl_mem intermidTex;
	GLFWwindow* win;
	windowData* winData;
	Shader* SysShader;
public:
	System(GLFWwindow* window, std::string program_source, Shader* System_Shader);
	void RenderSystem();
	void ComputeSystem();
};