#pragma once

#include "glad/glad.h"
#include "GLFW//glfw3.h"
#include <CL/cl.h>
#include <CL/cl_gl.h>
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <fstream>
#include <sstream>
#include <Windows.h>
#include <chrono>
#include <random>

typedef CL_API_ENTRY cl_int (CL_API_CALL *clGetGLContextInfoKHRptr)(
	const cl_context_properties* properties,
	cl_gl_context_info param_name,
	size_t param_value_size,
	void* param_value,
	size_t* param_value_size_ret) CL_API_SUFFIX__VERSION_1_0;
class Program
{
private:
	cl_program program;
	std::map<std::string, cl_kernel> kernels;
public:
	Program(std::string source_file, cl_context context, cl_device_id& device);
	~Program();
	void createKernel(std::string name);
	cl_program getProgramID();
	cl_kernel getKernelID(std::string name);
};
class Processor
{
public:
	clGetGLContextInfoKHRptr clGetGLContextInfoKHR_func;
	cl_platform_id cl_gl_platform;
	cl_device_id cl_gl_device;
	cl_context cl_gl_context;

	cl_command_queue queue;
	Processor(GLFWwindow* window);
	virtual ~Processor();
};
