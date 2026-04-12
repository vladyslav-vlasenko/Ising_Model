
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
	Button* autonomousButton = context->createStaticButton(A "auto_button.png", vec2sq<float>(0.8f, 0.9f), 0, 0, 20, auto_button_callback, (void*)(&system));
	standardCallBacksForSlider::Condition_struct sliderAppearConditions(slider_appear_func, (void*)tempratureButton);
	standardCallBacksForSlider::Condition_struct sliderHideConditions(slider_hide_func, (void*)window);
	Slider* tempratureSlider = context->createDynamicSlider(A "slider_frame_img.png", A "slider_point_img.png", vec2sq<float>(0.0f, 0.0f), 80, slider_callback, standardCallBacksForSlider::SliderAppear,
		standardCallBacksForSlider::SliderVerticalDisplay, standardCallBacksForSlider::SliderHide, NULL, (void*)(&sliderAppearConditions),
		NULL, (void*)(&sliderHideConditions));
	SLIDER_CALLBACK_ARGS slider_callback_args = { &tempratureSlider->slider_value, &system };
	tempratureSlider->button_callback_args = (void*)(&slider_callback_args);
	
	TextField* temprature_text_field = context->createStaticTextField(A "text_field_template.png", 0, vec2sq<float>(0.67f, 0.5f), 0, 0, 110);
	TextField* magnetization_text_field = context->createStaticTextField(A "text_field_template.png", 0, vec2sq<float>(0.67f, 0.3f), 0, 0, 120);
	TextField* energy_text_field = context->createStaticTextField(A "text_field_template.png", 0, vec2sq<float>(0.67f, 0.1f), 0, 0, 130);
	TextField* fps_text_field = context->createStaticTextField(A "text_field_template.png", 0, vec2sq<float>(0.67f, -0.1f), 0, 0, 140);
	fps_text_field->changeInscription("FPS: ");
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
	int FPS = 0;
	while (!glfwWindowShouldClose(window) || (system.SysFlags & SYSTEM_IS_SAFELY_CLOSED) == 0)
	{

		startTime = (float)glfwGetTime();
		delta_time = startTime - prevTime;
		prevTime = startTime;
		int new_FPS = checkFPS(delta_time);
		if (new_FPS != -1)
		{
			FPS = new_FPS;
			std::string new_fps_text = "FPS: " + std::to_string(FPS);
			fps_text_field->changeInscription(new_fps_text);
		}
		glClearColor(0.3f, 0.6f, 0.9f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		system.RenderSystem();
		system.AsyncWork(temprature_text_field, magnetization_text_field, energy_text_field);
		system.ComputeSystem();
		glBindVertexArray(scrVAO);
		tempratureSlider->sliderCall();
		displayButtons(context, interface_shader, scrVAO);
		glfwPollEvents();
		glfwSwapBuffers(window);
	}
	system.PrintCorreletionResults();
}