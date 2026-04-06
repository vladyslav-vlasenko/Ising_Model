#include "System.h"
int SysWIDTH = 256;
int SysHEIGHT = 256;
float Temprature = 5.0f;
System::System(GLFWwindow* window, std::string program_source, Shader* System_Shader) : Processor(window), win(window), SysShader(System_Shader)
{
	winData = (contextData*)glfwGetWindowUserPointer(window);
	int* SpinsInit = new int[4 * SysWIDTH * SysHEIGHT];
	std::random_device rd;

	std::mt19937 gen(rd());

	std::uniform_int_distribution<int> distrib(1, 2147483647);
	for (int i = 0; i < 4 * SysWIDTH * SysHEIGHT; i+=4)
	{
		int seed = distrib(gen);
		SpinsInit[i] = seed;
		float prob = seed * 1.0f/ 2147483647;
		if (prob < 0.5f)
			SpinsInit[i+1] = -1;
		if (prob >= 0.5f)
			SpinsInit[i+1] = 1;
		if (((i / 4) / SysWIDTH + 1 + (i / 4) % SysWIDTH + 1) % 2 == 0)
		{
			SpinsInit[i + 2] = 1;
		}
		else 
		{
			SpinsInit[i + 2] = 0;
		}
		SpinsInit[i + 3] = 0;
	}
	
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glGenTextures(1, &SysSpinsTexture);
	glBindTexture(GL_TEXTURE_2D, SysSpinsTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32I, SysWIDTH, SysHEIGHT, 0, GL_RGBA_INTEGER, GL_INT, SpinsInit);
	delete[] SpinsInit;
	program = new Program(program_source, cl_gl_context, cl_gl_device);
	program->createKernel("ChangingState");
	program->createKernel("WritingBuffer");
	cl_SysSpinsTexture = clCreateFromGLTexture2D(cl_gl_context, CL_MEM_READ_WRITE, GL_TEXTURE_2D, 0, SysSpinsTexture, NULL);
	glBindTexture(GL_TEXTURE_2D, 0);
	cl_image_format intermidTex_format;
	intermidTex_format.image_channel_order = CL_RGBA;
	intermidTex_format.image_channel_data_type = CL_SIGNED_INT32;
	cl_image_desc intermidTex_desc;
	memset(&intermidTex_desc, 0, sizeof(cl_image_desc));
	intermidTex_desc.image_width = 256;
	intermidTex_desc.image_height = 256;
	intermidTex_desc.image_type = CL_MEM_OBJECT_IMAGE2D;
	intermidTex = clCreateImage(cl_gl_context, CL_MEM_READ_WRITE | CL_MEM_HOST_NO_ACCESS, &intermidTex_format, &intermidTex_desc, nullptr, NULL);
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
	transformMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(-0.3f, 0.0f, 0.0f));
}

void System::RenderSystem()
{
	
	glBindVertexArray(SysVAO);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, SysSpinsTexture);
	SysShader->use();
	SysShader->SetInt("SysTex", 0);
	SysShader->SetMat4("transform", transformMatrix);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
	glFinish();
}

void System::ComputeSystem()
{
	
	cl_event acquire;
	clEnqueueAcquireGLObjects(queue, 1, &cl_SysSpinsTexture, 0, NULL, &acquire);
	size_t global_worksize[] = { 256, 256 };
	size_t local_worksize[] = { 16, 16 };
	clSetKernelArg(program->getKernelID("ChangingState"), 0, sizeof(cl_mem), &cl_SysSpinsTexture);
	clSetKernelArg(program->getKernelID("ChangingState"), 1, sizeof(cl_mem), &intermidTex);
	clSetKernelArg(program->getKernelID("ChangingState"), 2, sizeof(float), &Temprature);
	cl_event ChangingState_fin;
	clEnqueueNDRangeKernel(queue, program->getKernelID("ChangingState"), 2, nullptr, global_worksize, local_worksize, 1, &acquire, &ChangingState_fin);
	clSetKernelArg(program->getKernelID("WritingBuffer"), 0, sizeof(cl_mem), &cl_SysSpinsTexture);
	clSetKernelArg(program->getKernelID("WritingBuffer"), 1, sizeof(cl_mem), &intermidTex);
	cl_event WritingBuffer_fin;
	clEnqueueNDRangeKernel(queue, program->getKernelID("WritingBuffer"), 2, nullptr, global_worksize, local_worksize, 1, &ChangingState_fin, &WritingBuffer_fin);
	clEnqueueReleaseGLObjects(queue, 1, &cl_SysSpinsTexture, 1, &WritingBuffer_fin, NULL);
	clFinish(queue);

}