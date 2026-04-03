#include "System.h"
int SysWIDTH = 256;
int SysHEIGHT = 256;

System::System(GLFWwindow* window, std::string program_source, Shader* System_Shader) : Processor(window), win(window), SysShader(System_Shader)
{
	winData = (windowData*)glfwGetWindowUserPointer(window);
	int* SpinsInit = new int[2 * SysWIDTH * SysHEIGHT];
	std::random_device rd;

	std::mt19937 gen(rd());

	std::uniform_int_distribution<int> distrib(1, 2147483647);
	for (int i = 0; i < 2 * SysWIDTH * SysHEIGHT; i+=2)
	{
		int seed = distrib(gen);
		SpinsInit[i] = seed;
		float prob = seed * 1.0f/ 2147483647;
		if (prob < 0.5f)
			SpinsInit[i+1] = -1;
		if (prob >= 0.5f)
			SpinsInit[i+1] = 1;
	}
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glGenTextures(1, &SysSpinsTexture);
	glBindTexture(GL_TEXTURE_2D, SysSpinsTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RG32I, SysWIDTH, SysHEIGHT, 0, GL_RG_INTEGER, GL_INT, SpinsInit);
	delete[] SpinsInit;
	program = new Program(program_source, cl_gl_context, cl_gl_device);
	program->createKernel("Kernel");
	cl_SysSpinsTexture = clCreateFromGLTexture2D(cl_gl_context, CL_MEM_HOST_READ_ONLY | CL_MEM_WRITE_ONLY, GL_TEXTURE_2D, 0, SysSpinsTexture, NULL);
	glBindTexture(GL_TEXTURE_2D, 0);
	int winWIDTH = winData->WIDTH;
	int winHEIGHT = winData->HEIGHT;
	float vbo[] =
	{
		-SysWIDTH * 3.0f / winWIDTH, -SysHEIGHT * 3.0f / winHEIGHT,     0.0f, 0.0f,
		-SysWIDTH * 3.0f / winWIDTH,  SysHEIGHT * 3.0f / winHEIGHT,     0.0f, 1.0f,
		 SysWIDTH * 3.0f / winWIDTH,  SysHEIGHT * 3.0f / winHEIGHT,     1.0f, 1.0f,
		 SysWIDTH * 3.0f / winWIDTH, -SysHEIGHT * 3.0f / winHEIGHT,     1.0f, 0.0f,
	};

	unsigned int ebo[] = { 0, 1, 2,   0, 2, 3 };
	glGenVertexArrays(1, &SysVAO);
	glGenBuffers(1, &SysVBO);
	glGenBuffers(1, &SysEBO);
	glBindVertexArray(SysVAO);
	glBindBuffer(GL_ARRAY_BUFFER, SysVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, SysEBO);
	glBufferData(GL_ARRAY_BUFFER, 16 * sizeof(float), vbo, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, false, 4 * sizeof(float), 0);
	glVertexAttribPointer(1, 2, GL_FLOAT, false, 4 * sizeof(float), (void*)(2*sizeof(float)));
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), ebo, GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void System::RenderSystem()
{
	glBindVertexArray(SysVAO);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, SysSpinsTexture);
	SysShader->use();
	SysShader->SetInt("SysTex", 0);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
}

void System::ComputeSystem()
{
	cl_event acquire;
	clEnqueueAcquireGLObjects(queue, 1, &cl_SysSpinsTexture, 0, NULL, &acquire);
	size_t global_worksize[] = { 256, 256 };
	size_t local_worksize[] = { 16, 16 };
	clSetKernelArg(program->getKernelID("Kernel"), 0, sizeof(cl_mem), &cl_SysSpinsTexture);
	cl_event kernel_work;
	clEnqueueNDRangeKernel(queue, program->getKernelID("Kernel"), 2, nullptr, global_worksize, local_worksize, 1, &acquire, &kernel_work);
	clEnqueueReleaseGLObjects(queue, 1, &cl_SysSpinsTexture, 1, &kernel_work, NULL);
	clFinish(queue);
}