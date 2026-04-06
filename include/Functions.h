#pragma once
#include "Interface.h"
bool if_slider_displayed = false;
extern float Temprature;
bool slider_appear_func(Slider* slider, void* args)
{
	Button* casted_args = (Button*)args;
	if (casted_args->state() == true)
	{
		std::cout << "True" << std::endl;
		slider->setCallPos(vec2sq<float>(0.5f, 0.7f));
		
		return true;
	}
	return false;
}

bool slider_hide_func(Slider* slider, void* args)
{
	GLFWwindow* casted_args = (GLFWwindow*)args;
	if (glfwGetKey(casted_args, GLFW_KEY_Q) == GLFW_PRESS)
	{
		return true;
	}
	return false;
}

void slider_callback(Button* slider, void* args)
{
	float* slider_value_ptr = (float*)args;
	Temprature = (*slider_value_ptr) * 10.0f;
}