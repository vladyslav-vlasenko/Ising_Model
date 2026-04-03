#include "Calculate_Modul.h"

std::string read_file(std::string filename)
{
	std::ifstream read(filename);
	std::stringstream ss;
	ss << read.rdbuf();
	return ss.str();
}

Program::Program(std::string source_file, cl_context context, cl_device_id& device)
{
	std::string source = read_file(source_file);
	std::vector<std::string> sources;
	sources.push_back(source);
	const char** strs = new const char* [sources.size()];
	size_t* strs_lens = new size_t[sources.size()];
	for (int i = 0; i < sources.size(); i++)
	{
		strs[i] = sources[i].c_str();
		strs_lens[i] = sources[i].length();
	}
	program = clCreateProgramWithSource(context, sources.size(), strs, strs_lens, NULL);
	const char* options = "-cl-std=CL2.0";
	cl_int build_err = clBuildProgram(program, 1, &device, options, NULL, NULL);
	delete[] strs;
	delete[] strs_lens;
	if (build_err != CL_SUCCESS)
	{
		size_t infoLog_size;
		clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 0, NULL, &infoLog_size);
		char* infoLog = new char[infoLog_size];
		clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, infoLog_size, infoLog, NULL);
		std::cout << "ERROR::IN_CL_PROGRAM_BUILDING : " << infoLog << std::endl;
		delete[] infoLog;
		return;
	}
}

Program::~Program()
{
	for (auto i = kernels.begin(); i != kernels.end(); i++)
	{
		clReleaseKernel(i->second);
	}
	clReleaseProgram(program);
}

void Program::createKernel(std::string name)
{
	bool if_present = false;
	if (kernels.find(name) != kernels.end())
	{
		if_present = true;
	}
	if (!if_present)
	{
		cl_kernel kernel = clCreateKernel(program, name.c_str(), NULL);
		kernels.insert(std::pair<std::string, cl_kernel>(name, kernel));
	}
}

cl_program Program::getProgramID() 
{
	return program;
}

cl_kernel Program::getKernelID(std::string name)
{
	return kernels[name];
}

Processor::Processor(GLFWwindow* window)
{
	clGetGLContextInfoKHR_func = nullptr;
	cl_gl_context = 0;
	cl_gl_platform = 0;
	cl_gl_device = 0;
	cl_uint num_of_platforms;
	clGetPlatformIDs(0, NULL, &num_of_platforms);
	std::vector<cl_platform_id> platforms(num_of_platforms);
	clGetPlatformIDs(num_of_platforms, platforms.data(), NULL);
	std::cout << num_of_platforms << std::endl;
	for (int i = 0; i < num_of_platforms; i++)
	{
		size_t info_size;
		clGetPlatformInfo(platforms[i], CL_PLATFORM_EXTENSIONS, 0, NULL, &info_size);
		char* info = new char[info_size];
		clGetPlatformInfo(platforms[i], CL_PLATFORM_EXTENSIONS, info_size, info, NULL);
		size_t name_size;
		clGetPlatformInfo(platforms[i], CL_PLATFORM_NAME, 0, NULL, &name_size);
		char* name = new char[name_size];
		clGetPlatformInfo(platforms[i], CL_PLATFORM_NAME, name_size, name, NULL);
		if (strstr(info, "cl_khr_gl_sharing") != 0)
		{
			std::cout << "PLATFORM NAME : " << name << std::endl;
			std::cout << "PLATFORM EXTENSIONS : " << info << std::endl;
			cl_gl_platform = platforms[i];
		}

		delete[] info;
		delete[] name;
	}
	if (cl_gl_platform != 0)
	{
		clGetGLContextInfoKHR_func = (clGetGLContextInfoKHRptr)clGetExtensionFunctionAddressForPlatform(cl_gl_platform, "clGetGLContextInfoKHR");
		if (clGetGLContextInfoKHR_func)
		{
			std::cout << "FUNCTION FOUND!!!" << std::endl;
		}
	}
	HDC currentDeviceContext = wglGetCurrentDC();
	HGLRC currentRenderContext = wglGetCurrentContext();
	cl_context_properties cl_gl_props[] =
	{
		CL_WGL_HDC_KHR, (cl_context_properties)currentDeviceContext,
		CL_GL_CONTEXT_KHR, (cl_context_properties)currentRenderContext,
		CL_CONTEXT_PLATFORM, (cl_context_properties)cl_gl_platform,
		0
	};
	cl_device_id gl_device;
	if (clGetGLContextInfoKHR_func)
	{
		clGetGLContextInfoKHR_func(cl_gl_props, CL_CURRENT_DEVICE_FOR_GL_CONTEXT_KHR, sizeof(cl_device_id), &gl_device, NULL);
		cl_gl_device = gl_device;
	}
	cl_int cl_gl_shared_context_err;
	cl_gl_context = clCreateContext(cl_gl_props, 1, &gl_device, NULL, NULL, &cl_gl_shared_context_err);
	if (cl_gl_shared_context_err != CL_SUCCESS)
	{
		std::cout << "ERROR::OCCURED_WHILE_CREATION_OF_SHARED_CONTEXT" << std::endl;
		return;
	}
	cl_queue_properties queue_props = NULL;
	queue = clCreateCommandQueueWithProperties(cl_gl_context, cl_gl_device, &queue_props, NULL);
}

/*void Processor::Process()
{
	int buffer[60];
	std::random_device rd;

	// 2. Инициализируем генератор Вихрь Мерсенна
	// Используем либо rd(), либо время через chrono
	std::mt19937 gen(rd());

	// 3. Определяем диапазон (например, любые целые числа для сидов)
	std::uniform_int_distribution<int> distrib(1, 2147483645);
	for (int i = 0; i < 60; i++)
	{
		buffer[i] = distrib(gen);
	}
	cl_mem bufferA = clCreateBuffer(cl_gl_context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, 60 * sizeof(float), buffer, NULL);
	cl_mem bufferB = clCreateBuffer(cl_gl_context, CL_MEM_HOST_READ_ONLY | CL_MEM_WRITE_ONLY, 60 * sizeof(float), nullptr, NULL);
	
	Program prog("kernel.cl", cl_gl_context, cl_gl_device);
	prog.createKernel("Kernel");
	clSetKernelArg(prog.getKernelID("Kernel"), 0, sizeof(cl_mem), &bufferA);
	clSetKernelArg(prog.getKernelID("Kernel"), 1, sizeof(cl_mem), &bufferB);
	size_t global_work_size = 64;
	size_t local_work_size = 16;
	cl_event finish_event;
	clEnqueueNDRangeKernel(queue, prog.getKernelID("Kernel"), 1, NULL, &global_work_size, &local_work_size, 0, NULL, &finish_event);
	void* ptr = clEnqueueMapBuffer(queue, bufferB, true, CL_MAP_READ, 0, 60 * sizeof(float), 1, &finish_event, NULL, NULL);
	float buffer_res[60];
	memcpy(buffer_res, ptr, 60 * sizeof(float));
	clEnqueueUnmapMemObject(queue, bufferB, ptr, 0, NULL, NULL);
	for (int i = 0; i < 60; i++)
	{
		std::cout << buffer_res[i] << " ";
	}
}*/