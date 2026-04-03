
#include "Calculate_Modul.h"
#include "System.h"
int WIDTH = 1200;
int HEIGHT = 800;

int main()
{
	if (!glfwInit())
	{
		std::cout << "ERROR::CAN'T_INITIALIZE_GLFW" << std::endl;
		return -1;
	}
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Ising Model", NULL, NULL);
	glfwMakeContextCurrent(window);
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "ERROR::CAN'T_GET_GL_FUNCTION_POINTERS" << std::endl;
		glfwDestroyWindow(window);
		glfwTerminate();
		return -1;
	}
	windowData winData;
	winData.WIDTH = WIDTH;
	winData.HEIGHT = HEIGHT;
	winData.mouse_pressed = 0;
	winData.mouse_pos_change = vec2sq<double>(0.0f, 0.0f);
	glfwSetWindowUserPointer(window, (void*)&winData);
	glfwShowWindow(window);

	Shader SysShader(S "system_vertex_shader.vs", S "system_fragment_shader.fs");

	System system(window, S "SysProgram.cl", &SysShader);
	float startTime = (float)glfwGetTime();
	float prevTime = startTime;
	float delta_time;
	while (!glfwWindowShouldClose(window))
	{
		startTime = (float)glfwGetTime();
		delta_time = startTime - prevTime;
		prevTime = startTime;
		checkFPS(delta_time);
		glClearColor(0.3f, 0.6f, 0.9f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		system.RenderSystem();
		glFinish();
		system.ComputeSystem();
		glfwPollEvents();
		glfwSwapBuffers(window);
	}
}