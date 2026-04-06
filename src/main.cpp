
#include "Calculate_Modul.h"
#include "System.h"
#include "Functions.h"
int WIDTH = 1200;
int HEIGHT = 800;
float scr_vert[] =
{
	-1.0f, -1.0f, 0.0f,    0.0f, 0.0f,
	-1.0f, 1.0f, 0.0f,     0.0f, 1.0f,
	1.0f, 1.0f, 0.0f,      1.0f, 1.0f,
	1.0f, -1.0f, 0.0f,     1.0f, 0.0f,
};
unsigned int scr_vert_ind[] =
{
	0, 1, 2,    0, 2, 3
};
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
	ContextManager* context = ContextManager::InitContext(window, WIDTH, HEIGHT);
	context->setDefaultWindowCallbacks();
	glfwShowWindow(window);

	Shader SysShader(S "system_vertex_shader.vs", S "system_fragment_shader.fs");
	Shader interface_shader(S "screen_vertex_shader.vs", S "interface_fragment_shader.fs");
	System system(window, S "SysProgram.cl", &SysShader);

	float startTime = (float)glfwGetTime();
	float prevTime = startTime;
	float delta_time;
	
	Button* tempratureButton = context->createStaticButton(A "temp_button.png", vec2sq<float>(0.5f, 0.9f), 0, 0, 10, NULL, NULL);
	standardCallBacksForSlider::Condition_struct sliderAppearConditions(slider_appear_func, (void*)tempratureButton);
	standardCallBacksForSlider::Condition_struct sliderHideConditions(slider_hide_func, (void*)window);
	Slider* tempratureSlider = context->createDynamicSlider(A "slider_frame_img.png", A "slider_point_img.png", vec2sq<float>(0.0f, 0.0f), 80, slider_callback, standardCallBacksForSlider::SliderAppear,
		standardCallBacksForSlider::SliderVerticalDisplay, standardCallBacksForSlider::SliderHide, NULL, (void*)(&sliderAppearConditions),
		NULL, (void*)(&sliderHideConditions));
	tempratureSlider->button_callback_args = (void*)(&tempratureSlider->slider_value);
	unsigned int scrVAO, scrVBO, scrEBO;
	glGenVertexArrays(1, &scrVAO);
	glGenBuffers(1, &scrVBO);
	glGenBuffers(1, &scrEBO);
	glBindVertexArray(scrVAO);
	glBindBuffer(GL_ARRAY_BUFFER, scrVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, scrEBO);
	glBufferData(GL_ARRAY_BUFFER, 20 * sizeof(float), scr_vert, GL_STATIC_DRAW);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), scr_vert_ind, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, false, 5 * sizeof(float), 0);
	glVertexAttribPointer(1, 2, GL_FLOAT, false, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	while (!glfwWindowShouldClose(window))
	{

		startTime = (float)glfwGetTime();
		delta_time = startTime - prevTime;
		prevTime = startTime;
		checkFPS(delta_time);
		glClearColor(0.3f, 0.6f, 0.9f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		system.RenderSystem();
		system.ComputeSystem();
		glBindVertexArray(scrVAO);
		tempratureSlider->sliderCall();
		displayButtons(context, interface_shader, scrVAO);
		glfwPollEvents();
		glfwSwapBuffers(window);
	}
}