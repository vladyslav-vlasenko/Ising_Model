#pragma once
#include "Interface.h"
bool if_slider_displayed = false;
extern float Temprature;
bool slider_appear_func(Slider* slider, void* args)
{
	Button* casted_args = (Button*)args;
	if (casted_args->state() == true)
	{
		slider->setCallPos(vec2sq<float>(0.37f, 0.8f));
		std::cout << "TRUE" << std::endl;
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
struct SLIDER_CALLBACK_ARGS
{
	float* slider_value_ptr;
	System* system;
};
void slider_callback(Button* slider, void* args)
{
	SLIDER_CALLBACK_ARGS* casted_args = (SLIDER_CALLBACK_ARGS*)args;
	System* sys = casted_args->system;
	if ((sys->SysFlags & SYSTEM_AUTONOMOUS_FIRST_CYCLE) == 0 && (sys->SysFlags & SYSTEM_AUTONOMOUS) == 0)
	{
		float* slider_value_ptr = casted_args->slider_value_ptr;
		Temprature = (*slider_value_ptr) * 10.0f;
	}
	
}

void auto_button_callback(Button* button, void* args)
{
	System* casted_args = (System*)args;
	if ((casted_args->SysFlags & SYSTEM_AUTONOMOUS_FIRST_CYCLE) == 0 && (casted_args->SysFlags & SYSTEM_AUTONOMOUS) == 0)
	{
		casted_args->SysFlags |= SYSTEM_AUTONOMOUS_FIRST_CYCLE;
		std::cout << "AUTONOMOUS REGIME LAUNCHED" << std::endl;
	}
}