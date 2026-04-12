#include "Interface.h"

template<>
vec2sq<float>::vec2sq(glm::vec2 vec)
{
	this->x = vec.x;
	this->y = vec.y;
}
std::vector<ContextManager*> Contexts;
std::map<unsigned char, Character> Characters;
unsigned int CharacterAtlasTex = 0;
vec2sq<unsigned int> CharacterAtlasSize(0, 0);

void default_cursorposition_callback(GLFWwindow* window, double Xpos, double Ypos)
{
	static double prevXpos = Xpos;
	static double prevYpos = Ypos;
	contextData* contextInfo = (contextData*)glfwGetWindowUserPointer(window);
	contextInfo->mouse_pos_change.x = Xpos - prevXpos;
	contextInfo->mouse_pos_change.y = prevYpos - Ypos;
}

void default_mousebutton_callback(GLFWwindow* window, int button, int action, int mods)
{
	contextData* contextInfo = (contextData*)glfwGetWindowUserPointer(window);
	
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		contextInfo->mouse_pressed = true;
	}
	else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
	{
		contextInfo->mouse_pressed = false;
	}
}

void default_keybutton_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	contextData* winData = (contextData*)glfwGetWindowUserPointer(window);
	if (key != GLFW_KEY_BACKSPACE)
	{
		if (action == GLFW_PRESS || action == GLFW_REPEAT)
		{
			winData->input_symbol.second = true;
		}
		else if (action == GLFW_RELEASE)
		{
			winData->input_symbol.second = false;
		}
	}
	else
	{
		switch (key)
		{
		case GLFW_KEY_BACKSPACE:
		{
			if (action == GLFW_PRESS || action == GLFW_REPEAT)
			{
				winData->special_symbol.first |= TEXT_BACKSPACE;
				winData->special_symbol.second = true;
			}
			else
			{
				winData->special_symbol.first &= ~TEXT_BACKSPACE;
				winData->special_symbol.second = false;
			}
			break;
		}

		}
	}
}

void default_char_callback(GLFWwindow* window, unsigned int codepoint)
{
	contextData* winData = (contextData*)glfwGetWindowUserPointer(window);
	winData->input_symbol.first = (unsigned char)codepoint;
}

void load_cursor_image(std::string filename, unsigned char*& data, int& width, int& height)
{
	int nChannels;
	data = stbi_load(filename.c_str(), &width, &height, &nChannels, 4);
	for (int i = 0; i < 4 * width * height; i += 4)
	{
		if ((data[i] < 50 && data[i + 1] < 50) && data[i + 2] < 50)
		{
			data[i + 3] = 0;
		}
		else
		{
			data[i + 3] = 255;
		}
	}
}

void load_image(std::string filename, unsigned char*& data, int& width, int& height, GLenum& format)
{
	int nChannel;
	stbi_set_flip_vertically_on_load(true);
	data = stbi_load(filename.c_str(), &width, &height, &nChannel, 0);
	if (!data)
	{
		std::cout << "ERROR::WHILE_IMAGE_LOADING" << std::endl;
		return;
	}
	switch (nChannel)
	{
	case 4:
	{
		format = GL_RGBA;
		break;
	}
	case 3:
	{
		format = GL_RGB;
		break;
	}
	}
};

void generateTexture(unsigned int& texture, unsigned char* data, int& width, int& height, GLenum format)
{
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, 0);
}


//For ContextManager Class
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/

FT_Library ContextManager::ft = nullptr;
FT_Face ContextManager::ft_face = nullptr;
unsigned int ContextManager::CharacterSSBO = 0;


Shader* ContextManager::globalButtonShader = nullptr;
Shader* ContextManager::indivButtonShader = nullptr;
Shader* ContextManager::textInputShader = nullptr;
Shader* ContextManager::cursorInputShader = nullptr;
Shader* ContextManager::sliderShader = nullptr;

bool ContextManager::CheckIfFirst(GLFWwindow* window)
{
	for (int i = 0; i < Contexts.size(); i++)
	{
		if (Contexts[i]->win == window)
		{
			return false;
		}
	}
	return true;
}

void ContextManager::CreateUtilities()
{
	glGenTextures(1, &globalTexColor);
	glBindTexture(GL_TEXTURE_2D, globalTexColor);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, contextInfo.WIDTH, contextInfo.HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

	glGenTextures(1, &globalTexMask);
	glBindTexture(GL_TEXTURE_2D, globalTexMask);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R32I, contextInfo.WIDTH, contextInfo.HEIGHT, 0, GL_RED_INTEGER, GL_INT, nullptr);

	glGenRenderbuffers(1, &globalRenderBuffer);
	glBindRenderbuffer(GL_RENDERBUFFER, globalRenderBuffer);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, contextInfo.WIDTH, contextInfo.HEIGHT);

	glGenFramebuffers(1, &globalFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, globalFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, globalTexMask, 0);
	glBindTexture(GL_TEXTURE_2D, globalTexColor);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, globalTexColor, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, globalRenderBuffer);
	glBindRenderbuffer(GL_FRAMEBUFFER, 0);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		std::cout << "ERROR::FRAMEBUFFER_INCOMPLETE_IN_BUTTON" << std::endl;
		return;
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ContextManager::LoadFonts()
{
	if (ft == 0)
	{
		if (FT_Init_FreeType(&ft))
		{
			std::cout << "ERROR::CAN'T_INITIALIZE_FT_LIB" << std::endl;
			return;
		}
		if (FT_New_Face(ft, F "arial.ttf", 0, &ft_face))
		{
			std::cout << "ERROR::FAILED_TO_LOAD_FONT" << std::endl;
			return;
		}
		if (CharacterAtlasTex == 0)
		{
			glGenTextures(1, &CharacterAtlasTex);
			glBindTexture(GL_TEXTURE_2D, CharacterAtlasTex);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		}
		if (CharacterSSBO == 0)
		{
			glGenBuffers(1, &CharacterSSBO);
			glBindBuffer(GL_SHADER_STORAGE_BUFFER, CharacterSSBO);
			glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, CharacterSSBO);
			glBufferData(GL_SHADER_STORAGE_BUFFER, 256 * sizeof(Character_For_SSBO), nullptr, GL_STATIC_DRAW);
		}
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		FT_Set_Pixel_Sizes(ft_face, 0, 48);
		unsigned int lineH = (ft_face->size->metrics.height >> 6);
		unsigned int AtlasWidth = 0;
		unsigned int AtlasHeight = 16 * lineH;
		for (unsigned int i = 0; i < 256; i += 16)
		{
			unsigned int row_width = 0;
			for (unsigned int j = i; j < i + 16; j++)
			{
				if (FT_Load_Char(ft_face, j, FT_LOAD_DEFAULT))
				{
					std::cout << "ERROR::DIDN'T_MANAGE_TO_LOAD_CHARACTER" << std::endl;
					return;
				}
				row_width += ft_face->glyph->metrics.horiAdvance >> 6;
			}
			AtlasWidth = max(row_width, AtlasWidth);
		}
		CharacterAtlasSize.x = AtlasWidth;
		CharacterAtlasSize.y = AtlasHeight;
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, CharacterAtlasSize.x, CharacterAtlasSize.y, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
		int cur_y = 0;
		Character_For_SSBO AtlasData[256];
		for (unsigned int i = 0; i < 256; i += 16)
		{
			int cur_x = 0;
			for (unsigned int j = i; j < i + 16; j++)
			{

				if (FT_Load_Char(ft_face, j, FT_LOAD_RENDER))
				{
					std::cout << "ERROR::DIDN'T_MANAGE_TO_LOAD_CHARACTER" << std::endl;
					return;
				}
				unsigned int ch_w = ft_face->glyph->bitmap.width;
				unsigned int ch_h = ft_face->glyph->bitmap.rows;
				Character ch;
				ch.Bearing = glm::ivec2(ft_face->glyph->bitmap_left, ft_face->glyph->bitmap_top);
				ch.Size = glm::ivec2(ch_w, ch_h);
				ch.Advance = ft_face->glyph->metrics.horiAdvance >> 6;
				Characters.insert(std::pair<char, Character>(j, ch));
				Character_For_SSBO ch_ssbo;
				ch_ssbo.lu_uv = glm::vec2(cur_x * 1.0f / CharacterAtlasSize.x, (cur_y) * 1.0f / CharacterAtlasSize.y);
				ch_ssbo.lu_st = glm::vec2(0.0f, 0.0f);
				ch_ssbo.rl_uv = glm::vec2((cur_x + ch_w) * 1.0f / CharacterAtlasSize.x, (cur_y + ch_h) * 1.0f / CharacterAtlasSize.y);
				ch_ssbo.rl_st = glm::vec2((float)ch_w, -(float)ch_h);
				AtlasData[j] = ch_ssbo;
				glTexSubImage2D(GL_TEXTURE_2D, 0, cur_x, cur_y, ft_face->glyph->bitmap.width, ft_face->glyph->bitmap.rows,
					GL_RED, GL_UNSIGNED_BYTE, ft_face->glyph->bitmap.buffer);
				cur_x += ch.Advance + 2;
			}
			cur_y += lineH;
		}
		glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, 256 * sizeof(Character_For_SSBO), AtlasData);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
		glBindTexture(GL_TEXTURE_2D, 0);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		std::cout << "LOADING FONTS" << std::endl;
	}

}

ContextManager::ContextManager(GLFWwindow* window, int WinWIDTH, int WinHEIGHT) : 
	win(window)
{
	
	contextInfo.WIDTH = WinWIDTH;
	contextInfo.HEIGHT = WinHEIGHT;
	contextInfo.mouse_pressed = false;
	contextInfo.mouse_pos_change = vec2sq<double>(0.0f, 0.0f);
	CreateUtilities();
	Contexts.push_back(this);
	if (globalButtonShader == nullptr && indivButtonShader == nullptr && textInputShader == nullptr && cursorInputShader == nullptr && sliderShader == nullptr)
	{
		globalButtonShader = new Shader(S "global_button_vertex_shader.vs", S "global_button_fragment_shader.fs");
		indivButtonShader = new Shader(S "indiv_button_vertex_shader.vs", S "indiv_button_fragment_shader.fs");
		textInputShader = new Shader(S "text_vertex_shader.vs", S "text_fragment_shader.fs");
		cursorInputShader = new Shader(S "text_cursor_vertex_shader.vs", S "text_cursor_fragment_shader.fs");
		sliderShader = new Shader(S "slider_vertex_shader.vs", S "slider_fragment_shader.fs");
	}
}

ContextManager::~ContextManager()
{
	glDeleteFramebuffers(1, &globalFBO);
	glDeleteTextures(1, &globalTexColor);
	glDeleteTextures(1, &globalTexMask);
	glDeleteRenderbuffers(1, &globalRenderBuffer);
	for (int i = 0; i < Contexts.size(); i++)
	{
		if (Contexts[i] == this)
		{
			Contexts.erase(Contexts.begin() + i);
			break;
		}
			
	}
	for (int i = 0; i < TextFields.size(); i++)
	{
		releaseTextField(TextFields[i]);
	}
	for (int i = 0; i < Sliders.size(); i++)
	{
		releaseSlider(Sliders[i]);
	}
	for (int i = 0; i < Buttons.size(); i++)
	{
		releaseButton(Buttons[i]);
	}
	if (Contexts.size() == 0)
	{
		delete globalButtonShader;
		delete indivButtonShader;
		delete textInputShader;
		delete cursorInputShader;
		delete sliderShader;
		globalButtonShader = nullptr;
		indivButtonShader = nullptr;
		textInputShader = nullptr;
		cursorInputShader = nullptr;
		sliderShader = nullptr;
	}

}

ContextManager* ContextManager::InitContext(GLFWwindow* window, int WinWIDTH, int WinHEIGHT)
{
	if (CheckIfFirst(window))
	{

		return new ContextManager(window, WinWIDTH, WinHEIGHT);
	}
	else
	{
		std::cout << "ERROR::INTERFACE CONTEXT WITH EXACTLY THIS WINDOW CONTEXT HAS ALREADY BEEN CREATED" << std::endl;
		return nullptr;
	}
}

void ContextManager::ReleaseContext(ContextManager* context)
{
	if (context)
		delete context;
}

Button* ContextManager::createStaticButton(std::string filename, vec2sq<float> position, float sizeX, float sizeY, int Mask, void (*buttonCallback)(Button* button, void* args), void* args)
{
	return new Button(this, filename, position, sizeX, sizeY, Mask, true, buttonCallback, args);
}

void ContextManager::releaseButton(Button*& button)
{
	if (button)
	{
		delete button;
		button = nullptr;
	}
}

ButtonBlock* ContextManager::createDynamicButtonBlock(std::vector<std::string>& filenames, std::vector<int>& Masks,
	void (*CallFunctionCallback)(ButtonBlock*, void* args), void (*HideFunctionCallback)(ButtonBlock* block, void* args),
	void (*DisplayingFunctionCallback)(ButtonBlock*, void* args), std::vector<void (*)(Button*, void*)> ButtonsFunction, std::vector<void*>& buttons_function_args,
	void* call_args = NULL, void* hide_args = NULL, void* display_args = NULL)
{
	return new ButtonBlock(this, filenames, Masks, CallFunctionCallback, HideFunctionCallback, DisplayingFunctionCallback, ButtonsFunction, buttons_function_args, call_args, hide_args, display_args);
}

void ContextManager::releaseButtonBlock(ButtonBlock*& button_block)
{
	if (button_block)
	{
		delete button_block;
		button_block = nullptr;
	}
}

Slider* ContextManager::createDynamicSlider(std::string sliderFrame_img, std::string sliderPoint_img, vec2sq<float> sliderPos, int Mask, void (*SliderCallback)(Button* slider, void* args), void (*SliderAppear)(Slider* slider, void* args),
	void (*SliderDisplay)(Slider* slider, void* args), void (*SliderHide)(Slider* slider, void* args), void* SliderCallback_args = NULL,
	void* SliderAppear_args = NULL, void* SliderDisplay_args = NULL, void* SliderHide_args = NULL)
{
	return new Slider(this, sliderFrame_img, sliderPoint_img, sliderPos, Mask, false, SliderCallback, SliderAppear, SliderDisplay, SliderHide, SliderCallback_args, SliderAppear_args,
		SliderDisplay_args, SliderHide_args);
}

void ContextManager::releaseSlider(Slider*& slider)
{
	if (slider)
	{
		delete slider;
		slider = nullptr;
	}
}

TextField* ContextManager::createDynamicInputField(std::string line_filename,
	float text_size, vec2sq<float> position, float sizeX, float sizeY, int Mask, void (*InputFieldAppearFunc)(TextField*, void*),
	void (*InputFieldHideFunc)(TextField*, void*), void (*InputFieldDisplayFunc)(TextField*, void*), void* InputFieldAppear_args,
	void* InputFieldHide_args, void* InputFieldDisplay_args)
{
	LoadFonts();
	return new TextField(this, line_filename, text_size, position, GCDenum::GCD_INPUT_FIELD, sizeX, sizeY, Mask, false, InputFieldAppearFunc, InputFieldHideFunc, InputFieldDisplayFunc, InputFieldAppear_args,
		InputFieldHide_args, InputFieldDisplay_args);
}

TextField* ContextManager::createStaticTextField(std::string line_filename,
	float text_size, vec2sq<float> position, float sizeX, float sizeY, int Mask)
{
	LoadFonts();
	return new TextField(this, line_filename, text_size, position, GCDenum::GCD_TEXT_FIELD, sizeX, sizeY, Mask, true);
}

void ContextManager::releaseTextField(TextField*& text_field)
{
	if (text_field)
	{
		delete text_field;
		text_field = nullptr;
	}

}

contextData* ContextManager::getContextDataPointer()
{
	return &contextInfo;
}

void ContextManager::setDefaultWindowCallbacks()
{
	glfwSetWindowUserPointer(win, &contextInfo);
	glfwSetCursorPosCallback(win, default_cursorposition_callback);
	glfwSetMouseButtonCallback(win, default_mousebutton_callback);
	glfwSetKeyCallback(win, default_keybutton_callback);
	glfwSetCharCallback(win, default_char_callback);
}
//For Button Class
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/

void* Button::SSBO_map_ptr = nullptr;


void Button::setButtonUtilities()
{
	
	if (context->globalButtonVAO == 0 && context->globalButtonSSBO == 0)
	{
		glGenVertexArrays(1, &context->globalButtonVAO);
		glGenBuffers(1, &context->globalButtonSSBO);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, context->globalButtonSSBO);
		glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, context->globalButtonSSBO);
		glBufferStorage(GL_SHADER_STORAGE_BUFFER, 50 * sizeof(BUTTON_SSBO), nullptr, GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT | GL_MAP_WRITE_BIT);
		SSBO_map_ptr = glMapBufferRange(GL_SHADER_STORAGE_BUFFER, 0, 50*sizeof(BUTTON_SSBO), GL_MAP_PERSISTENT_BIT|GL_MAP_COHERENT_BIT|GL_MAP_WRITE_BIT);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

		float vert_coord[20] =
		{
			-1.0f, -1.0f, 0.0f,     0.0f, 0.0f,
			-1.0f,  1.0f, 0.0f,     0.0f, 1.0f,
			 1.0f,  1.0f, 0.0f,     1.0f, 1.0f,
			 1.0f, -1.0f, 0.0f,     1.0f, 0.0f
		};

		unsigned int vert_ind[6] =
		{
			0, 1, 2,    0, 2, 3
		};

		glGenVertexArrays(1, &context->indivButtonVAO);
		glGenBuffers(1, &context->indivButtonVBO);
		glGenBuffers(1, &context->indivButtonEBO);
		glBindVertexArray(context->indivButtonVAO);
		glBindBuffer(GL_ARRAY_BUFFER, context->indivButtonVBO);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, context->indivButtonEBO);
		glBufferData(GL_ARRAY_BUFFER, 20 * sizeof(float), vert_coord, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 3, GL_FLOAT, false, 5 * sizeof(float), 0);
		glVertexAttribPointer(1, 2, GL_FLOAT, false, 5 * sizeof(float), (void*)(3*sizeof(float)));
		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), vert_ind, GL_STATIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);
	}
}

Button::Button(ContextManager* currentContext, std::string filename, vec2sq<float> position, float sizeX, float sizeY, int Mask, bool if_static, void (*buttonCallback)(Button* button, void* args),
	void* args) : button_callback(buttonCallback), button_callback_args(args), context(currentContext)
{
	flags.clear();
	setButtonUtilities();
	unsigned char* img_data;
	int width, height;
	GLenum format;
	load_image(filename, img_data, width, height, format);
	generateTexture(texture, img_data, width, height, format);
	stbi_image_free(img_data);
	buttonData.TexHandler = glGetTextureHandleARB(texture);
	glMakeTextureHandleResidentARB(buttonData.TexHandler);

	
	float dimX, dimY;
	if (sizeX == 0 && sizeY == 0)
	{
		dimX = 2 * width * 1.0 / context->contextInfo.WIDTH;
		dimY = 2 * height * 1.0 / context->contextInfo.HEIGHT;
	}
	else
	{
		dimX = 2 * sizeX * 1.0 / context->contextInfo.WIDTH;
		dimY = 2 * sizeY * 1.0 / context->contextInfo.HEIGHT;
	}
	size = vec2sq<float>(dimX, dimY);
	ScalingMatrix = glm::mat4(size.x / 2,    0.0f,      0.0f, 0.0f,
								0.0f,     size.y / 2,   0.0f, 0.0f,
								0.0f,        0.0f,      1.0f, 0.0f,
								0.0f,        0.0f,      0.0f, 1.0f);
	
	if (if_static)
	{
		flags.if_static = true;
		flags.if_display = true;
		flags.if_called = true;
		buttonData.callPos = vec2sq<float>(-2.0f, 0.0f);
		setButtonPos(position);
		buttonData.if_draw = 1;
	}
	buttonData.mask = Mask;
	buttonData.if_global = 1;
	buttonData.if_draw = 1;
	border_scale_vec = glm::vec2(1.0f + border_size / size.x, 1.0f + border_size / size.y);

	index_in_array = context->Buttons.size();
	context->Buttons.push_back(this);
	context->Buttons_SSBO_storage.push_back(buttonData);
	if (SSBO_map_ptr != nullptr)
	{
		memcpy(SSBO_map_ptr, context->Buttons_SSBO_storage.data(), context->Buttons_SSBO_storage.size() * sizeof(BUTTON_SSBO));
		
	}
	
	
}

Button::~Button()
{
	
	context->Buttons.erase(context->Buttons.begin() + index_in_array);
	for (int i = index_in_array; i < context->Buttons.size(); i++)
		context->Buttons[i]->index_in_array = i;
	glDeleteTextures(1, &texture);
	if (context->Buttons.size() == 0)
	{
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, context->globalButtonSSBO);
		glUnmapBuffer(GL_SHADER_STORAGE_BUFFER);
		glDeleteBuffers(1, &context->globalButtonSSBO);
		glDeleteBuffers(1, &context->indivButtonVBO);
		glDeleteBuffers(1, &context->indivButtonEBO);
		glDeleteVertexArrays(1, &context->indivButtonVAO);
	}
	
}

bool Button::updateDataInSSBO()
{
	
	checkIfButtonClicked();
	execCommand();
	bool if_needs_to_edit = flags.if_was_changed;
	if (flags.if_hovered == 1 && buttonData.if_global != 0)
	{
		buttonData.if_global = 0;
		if_needs_to_edit = true;
	}
	if (flags.if_hovered == 0 && buttonData.if_global != 1)
	{
		buttonData.if_global = 1;
		if_needs_to_edit = true;
	}
	if ((flags.if_display == 1 && buttonData.if_draw == 0) || (flags.if_display == 0 && buttonData.if_draw == 1))
	{
		buttonData.if_draw = flags.if_display;
		if_needs_to_edit = true;
	}
	flags.if_was_changed = 0;
	if (if_needs_to_edit)
		context->Buttons_SSBO_storage[index_in_array] = buttonData;
	return if_needs_to_edit;
}
void Button::drawButtonIndiv()
{
	glStencilFunc(GL_ALWAYS, 1, 0xFF);
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
	glStencilMask(0xFF);
	glBindVertexArray(context->indivButtonVAO);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture);
	ContextManager::indivButtonShader->use();
	ContextManager::indivButtonShader->SetMat4("transform", buttonData.transform);
	ContextManager::indivButtonShader->SetInt("type", 0);
	ContextManager::indivButtonShader->SetInt("Tex", 0);
	ContextManager::indivButtonShader->SetVec2("callPos", glm::vec2(buttonData.callPos));
	ContextManager::indivButtonShader->SetInt("Mask", buttonData.mask);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
	glStencilMask(0x00);
	ContextManager::indivButtonShader->use();
	ContextManager::indivButtonShader->SetMat4("transform", buttonData.transform);
	ContextManager::indivButtonShader->SetInt("type", 1);
	ContextManager::indivButtonShader->SetVec2("scale_vec", border_scale_vec);
	ContextManager::indivButtonShader->SetInt("Tex", 0);
	ContextManager::indivButtonShader->SetVec2("callPos", glm::vec2(buttonData.callPos));
	ContextManager::indivButtonShader->SetInt("Mask", buttonData.mask);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glStencilFunc(GL_ALWAYS, 1, 0xFF);
	glStencilMask(0xFF);
	
}

void Button::drawAllButtons(ContextManager* context)
{
	bool if_needs_to_be_updated = false;
	
	for (int i = 0; i < context->Buttons.size(); i++)
	{
		if (context->Buttons[i]->updateDataInSSBO())
		{
			if_needs_to_be_updated = true;
		}
		
	}
	
	if (if_needs_to_be_updated)
	{
		memcpy(SSBO_map_ptr, context->Buttons_SSBO_storage.data(), context->Buttons_SSBO_storage.size() * sizeof(BUTTON_SSBO));
		glMemoryBarrier(GL_CLIENT_MAPPED_BUFFER_BARRIER_BIT);

	}
	glBindVertexArray(context->globalButtonVAO);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, context->globalButtonSSBO);
	ContextManager::globalButtonShader->use();
	glDrawArraysInstanced(GL_TRIANGLES, 0, 6, context->Buttons.size());
	
	for (int i = 0; i < context->Buttons.size(); i++)
	{
		if (context->Buttons[i]->buttonData.if_global == 0)
		{
			context->Buttons[i]->drawButtonIndiv();
		}
	}
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

}

void Button::checkIfButtonClicked()
{
	if (flags.if_checked == 1)
	{
		flags.if_checked == 0;
	}
	if (flags.if_called == 1)
	{
		if (context->contextInfo.mouse_pressed == true)
		{
			flags.if_checked = 1;
		}
		if ((flags.if_hovered == 1 && context->contextInfo.mouse_pressed == true) && flags.if_waits_to_be_pressed == 0)
		{
			flags.if_waits_to_be_pressed = 1;
			flags.if_just_pressed = 1;
		}

		else if (flags.if_just_pressed == 1)
		{
			flags.if_just_pressed = 0;
		}

		else if ((context->contextInfo.mouse_pressed == false && flags.if_hovered == 1) && flags.if_waits_to_be_pressed == 1)
		{
			flags.if_waits_to_be_pressed = 0;
			flags.if_pressed = 1;
			
		}
		else if (flags.if_waits_to_be_pressed == 0 && flags.if_pressed != 0)
		{
			flags.if_pressed = 0;
		}
		else if (flags.if_hovered == 0 && flags.if_waits_to_be_pressed == 1)
		{
			flags.if_waits_to_be_pressed = 0;
		}
		
		
	}
	else if (flags.if_called == 0)
	{
		flags.if_hovered = 0;
		flags.if_pressed = 0;
		flags.if_checked = 0;
		flags.if_waits_to_be_pressed = 0;
	}
}


void Button::CallButton(bool if_call)
{
	if (flags.if_static == 0)
	{
		if (if_call == true)
		{
			flags.if_called = 1;
		}
		else if (if_call == false)
		{
			flags.if_called = 0;
			
		}
	}
}

bool Button::state()
{
	if (flags.if_exec == 1)
		return true;
	else if (flags.if_exec == 0)
		return false;
}

void Button::setButtonPos(vec2sq<float> Position_NDC)
{
	buttonPos = Position_NDC;
	buttonData.transform = glm::translate(glm::mat4(1.0f), glm::vec3(glm::vec2(buttonPos), 0.0f)) * ScalingMatrix;
	flags.if_was_changed = 1;
}

void Button::setButtonCallPos(vec2sq<float> Call_Position, GCDenum coordFormat)
{
	switch (coordFormat)
	{
		case GCDenum::GCD_NDC:
		{
			buttonData.callPos.x = context->contextInfo.WIDTH * (Call_Position.x + 1) / 2;
			buttonData.callPos.y = context->contextInfo.HEIGHT * (1 + Call_Position.y) / 2;
			flags.if_was_changed = 1;
			break;
		}
		case GCDenum::GCD_SC:
		{
			buttonData.callPos = Call_Position;
			flags.if_was_changed = 1;
			break;
		}

	}
	
}

void Button::execCommand()
{
	
		if (flags.if_pressed == 1 && flags.if_exec == 0)
		{
			if (button_callback != NULL)
				button_callback(this, button_callback_args);
			flags.if_exec = 1;
		}
		else if (flags.if_pressed == 0)
			flags.if_exec = 0;

}

void displayButtons(ContextManager* context, Shader& interfaceShader, unsigned int scrVAO)
{
	drawAllElementsInFBO(context);
	glBindVertexArray(scrVAO);
	interfaceShader.use();
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, context->globalTexColor);
	interfaceShader.SetInt("texColor", 0);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, context->globalTexMask);
	interfaceShader.SetInt("texMask", 1);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
	
}

int Button::GetMouseMask(ContextManager* context)
{
	if (context->contextInfo.mouse_pos_change.x != 0 && context->contextInfo.mouse_pos_change.y != 0)
	{
		double mouseX, mouseY;
		glfwGetCursorPos(context->win, &mouseX, &mouseY);
		glReadBuffer(GL_COLOR_ATTACHMENT1);
		int mask;
		glReadPixels(mouseX, context->contextInfo.HEIGHT - mouseY, 1, 1, GL_RED_INTEGER, GL_INT, &mask);
		return mask;
	}
	return -1;
}
void drawAllElementsInFBO(ContextManager* currentContext)
{

	glBindFramebuffer(GL_FRAMEBUFFER, currentContext->globalFBO);
	glEnable(GL_STENCIL_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glClear(GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glStencilMask(0x00);
	unsigned int attachments[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };
	glDrawBuffers(2, attachments);
	float colorClear[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	glClearBufferfv(GL_COLOR, 0, colorClear);
	int maskClear = 0;
	glClearBufferiv(GL_COLOR, 1, &maskClear);

	Slider::drawAllSliderFrames(currentContext);
	Button::drawAllButtons(currentContext);
	TextField::drawAllTexts(currentContext);
	int mask = Button::GetMouseMask(currentContext);
	if (mask != -1)
	{
		for (int i = 0; i < currentContext->Buttons.size(); i++)
		{
			if (currentContext->Buttons[i]->flags.if_called == 1)
			{
				if (mask == currentContext->Buttons[i]->buttonData.mask && currentContext->Buttons[i]->flags.if_hovered == 0)
				{
					currentContext->Buttons[i]->flags.if_hovered = 1;
				}
				else if (mask != currentContext->Buttons[i]->buttonData.mask && currentContext->Buttons[i]->flags.if_hovered == 1)
				{
					currentContext->Buttons[i]->flags.if_hovered = 0;
				}
			}
			
		}
	}

	glStencilMask(0xFF);
	glDisable(GL_STENCIL_TEST);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}


//For ButtonBlock Class
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/


ButtonBlock::ButtonBlock(ContextManager* currentContext, std::vector<std::string>& filenames, std::vector<int>& Masks,
	void (*CallFunctionCallback)(ButtonBlock*, void* args), void (*HideFunctionCallback)(ButtonBlock* block, void* args),
	void (*DisplayingFunctionCallback)(ButtonBlock*, void* args), std::vector<void (*)(Button*, void*)> ButtonsFunction, std::vector<void*>& buttons_function_args,
	void* call_args, void* hide_args, void* display_args)
	: call_func(CallFunctionCallback), call_func_args(call_args), hide_func(HideFunctionCallback), hide_func_args(hide_args),
	display_func(DisplayingFunctionCallback), display_func_args(display_args), context(currentContext)
{
	blockSize.x = 0;
	blockSize.y = 0;
	active_button_num = -1;
	callPos = vec2sq<float>(0.0f, 0.0f);
	targetPos = vec2sq<float>(0.0f, 0.0f);
	flags = 0;
	for (int i = 0; i < filenames.size(); i++)
	{
		Button* but = new Button(context, filenames[i], vec2sq<float>(0.0f, 0.0f), 0, 0, Masks[i], false, ButtonsFunction[i], buttons_function_args[i]);
		buttons.push_back(but);
		but->flags.if_in_block = true;
	}
}

ButtonBlock::~ButtonBlock()
{

	for (int i = 0; i < buttons.size(); i++)
	{
		delete buttons[i];
	}
}

void ButtonBlock::blockCall()
{
	call_func(this, call_func_args);
	hide_func(this, hide_func_args);
	display_func(this, display_func_args);
}


//For Slider Class
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/


void Slider::slider_func()
{
	
	framePosition.y = buttonPos.y;
	refVector = buttonPos - framePosition;
	
	frameTransform = glm::translate(glm::mat4(1.0f), glm::vec3(framePosition.x, framePosition.y, 0.0f));
	
	if (flags.if_waits_to_be_pressed == 1)
	{
		double mouseX, mouseY;
		glfwGetCursorPos(context->win, &mouseX, &mouseY);
		float mouseX_norm = (2 * mouseX - context->contextInfo.WIDTH) * 1.0f / context->contextInfo.WIDTH;
		check_slider_pos(mouseX_norm);
		count_result();
	}

}

void Slider::check_slider_pos(float mouseX_norm)
{
	if (mouseX_norm > (framePosition + 0.5 * (frameSize - size)).x && context->contextInfo.mouse_pos_change != vec2sq<double>(0.0, 0.0))
		setButtonPos(vec2sq<float>((framePosition + 0.5 * (frameSize - size)).x, buttonPos.y));
	else if (mouseX_norm < (framePosition + (-0.5) * (frameSize - size)).x)
		setButtonPos(vec2sq<float>((framePosition - 0.5 * (frameSize - size)).x, buttonPos.y));
	else
		setButtonPos(vec2sq<float>(mouseX_norm, buttonPos.y));
}

Slider::Slider(ContextManager* currentContext, std::string sliderFrame_img, std::string sliderPoint_img, vec2sq<float> sliderPos, int Mask, bool if_static, void (*SliderCallback)(Button* slider, void* args), void (*SliderAppear)(Slider* slider, void* args), 
	void (*SliderDisplay)(Slider* slider, void* args), void (*SliderHide)(Slider* slider, void* args), void* SliderCallback_args, void* SliderAppear_args, 
	void* SliderDisplay_args, void* SliderHide_args) :
	Button(currentContext, sliderPoint_img, vec2sq<float>(0.0f, 0.0f), 0.0f, 0.0f, Mask, if_static, SliderCallback, NULL), 
	appear_func(SliderAppear), display_func(SliderDisplay), hide_func(SliderHide), 
	appear_args(SliderAppear_args), display_args(SliderDisplay_args), hide_args(SliderHide_args)
{
	sliderFlags = 0;
	slider_value = 0.5f;
	flags.if_in_slider = 1;
	unsigned char* frameImgData;
	int frameImgWidth, frameImgHeight;
	GLenum frameImgFormat;
	load_image(sliderFrame_img, frameImgData, frameImgWidth, frameImgHeight, frameImgFormat);
	generateTexture(frameTex, frameImgData, frameImgWidth, frameImgHeight, frameImgFormat);
	stbi_image_free(frameImgData);
	float sizeX_norm = 2 * frameImgWidth * 1.0f / context->contextInfo.WIDTH;
	float sizeY_norm = 2 * frameImgHeight * 1.0f / context->contextInfo.HEIGHT;
	frameSize.x = sizeX_norm;
	frameSize.y = sizeY_norm;
	frame_border_scale_vec = glm::vec2(1.0f + frame_border_size / frameSize.x, 1.0f + frame_border_size / frameSize.y);
	if (if_static)
	{
		framePosition = sliderPos;
	}
	float vertices[] =
	{
		-sizeX_norm / 2, -sizeY_norm / 2, 0.0f,      0.0f, 0.0f,
		-sizeX_norm / 2, sizeY_norm / 2, 0.0f,       0.0f, 1.0f,
		sizeX_norm / 2, sizeY_norm / 2, 0.0f,        1.0f, 1.0f,
		sizeX_norm / 2, -sizeY_norm / 2, 0.0f,       1.0f, 0.0f
	};
	unsigned int vert_indices[] =
	{ 0, 1, 2,     0, 2, 3 };
	glGenVertexArrays(1, &frameVAO);
	glGenBuffers(1, &frameVBO);
	glGenBuffers(1, &frameEBO);

	glBindVertexArray(frameVAO);
	glBindBuffer(GL_ARRAY_BUFFER, frameVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, frameEBO);

	glBufferData(GL_ARRAY_BUFFER, 20 * sizeof(float), vertices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, false, 5 * sizeof(float), 0);
	glVertexAttribPointer(1, 2, GL_FLOAT, false, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);

	glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), vert_indices, GL_STATIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	
	context->Sliders.push_back(this);
	refVector = vec2sq<float>(0.5f* frameSize.x, 0.0f);
	
}
Slider::~Slider()
{
	glDeleteVertexArrays(1, &frameVAO);
	glDeleteBuffers(1, &frameVBO);
	glDeleteBuffers(1, &frameEBO);
	glDeleteTextures(1, &frameTex);
	for (int i = 0; i < context->Sliders.size(); i++)
	{
		if (context->Sliders[i] == this)
		{
			context->Sliders.erase(context->Sliders.begin() + i);
		}
	}
}

void Slider::setCallPos(vec2sq<float> CallPos)
{
	callPos = CallPos;
	setButtonCallPos(callPos, GCDenum::GCD_NDC);
}
	
void Slider::drawSliderFrameInFBO()
{
	glStencilFunc(GL_ALWAYS, 2, 0xFF);
	glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
	glStencilMask(0xFF);
	glBindVertexArray(frameVAO);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, frameTex);
	ContextManager::sliderShader->use();
	ContextManager::sliderShader->SetMat4("transform", frameTransform);
	ContextManager::sliderShader->SetInt("type", 0);
	ContextManager::sliderShader->SetInt("Tex", 0);
	ContextManager::sliderShader->SetInt("Mask", 18);
	float callPos_y = (context->contextInfo.HEIGHT * 1.0f / 2) * (1 + callPos.y);
	ContextManager::sliderShader->SetFloat("callPos_y", callPos_y);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glStencilFunc(GL_NOTEQUAL, 2, 0xFF);
	glStencilMask(0x00);
	ContextManager::sliderShader->use();
	ContextManager::sliderShader->SetMat4("transform", frameTransform);
	ContextManager::sliderShader->SetInt("type", 1);
	ContextManager::sliderShader->SetVec2("scale_vec", frame_border_scale_vec);
	ContextManager::sliderShader->SetInt("Tex", 0);
	ContextManager::sliderShader->SetInt("Mask", 18);
	ContextManager::sliderShader->SetFloat("callPos_y", callPos_y);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glStencilFunc(GL_ALWAYS, 1, 0xFF);
	glStencilMask(0xFF);
	
}

void Slider::drawAllSliderFrames(ContextManager* currentContext)
{
	
	for (int i = 0; i < currentContext->Sliders.size(); i++)
	{
		if (currentContext->Sliders[i]->flags.if_display == 1)
		{
			currentContext->Sliders[i]->drawSliderFrameInFBO();
		}
		
		
	}
}

void Slider::sliderCall()
{
	
	slider_func();
	
	if (appear_func != NULL && display_func != NULL && hide_func != NULL)
	{
		appear_func(this, appear_args);
		display_func(this, display_args);
		hide_func(this, hide_args);
	}
	
}

void Slider::execCommand()
{
	
	if (button_callback != NULL)
	{
		if (flags.if_waits_to_be_pressed == 1 && flags.if_exec == 0)
		{
			flags.if_exec = 1;
		}
		else if (flags.if_waits_to_be_pressed == 0)
			flags.if_exec = 0;
		if (flags.if_exec == 1)
		{
			button_callback(this, button_callback_args);
		}
	}

}

//For namespace
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/


void standardCallBacksForBlocks::RightMouseButtonCall(ButtonBlock* block, void*)
{
	ContextManager* context = block->context;
	int right_mouse_button_state = glfwGetMouseButton(context->win, GLFW_MOUSE_BUTTON_RIGHT);
	if (block->blockSize == vec2sq<float>(0, 0))
	{
		for (int i = 0; i < block->buttons.size(); i++)
		{
			block->blockSize.x = block->buttons[i]->size.x;
			block->blockSize.y += block->buttons[i]->size.y;
		}
	}
	if (right_mouse_button_state == GLFW_PRESS && ((block->flags & BUTTONBLOCK_CALLED) == 0 || (block->flags & BUTTONBLOCK_EMERGENCE_CLOSE) != 0))
	{
		if ((block->flags & BUTTONBLOCK_EMERGENCE_CLOSE) != 0)
			block->flags &= ~BUTTONBLOCK_EMERGENCE_CLOSE;
		block->flags |= BUTTONBLOCK_CALLED;
		block->flags |= BUTTONBLOCK_CALLED_FIRST;
		block->flags |= BUTTONBLOCK_RIGHT_M_BUT_FROM_THE_BEGIN;
		double posX, posY;
		glfwGetCursorPos(context->win, &posX, &posY);
		block->callPos.x = (2 * posX - context->contextInfo.WIDTH) * 1.0f / context->contextInfo.WIDTH;
		block->callPos.y = (-2 * posY + context->contextInfo.HEIGHT) * 1.0f / context->contextInfo.HEIGHT;
		block->targetPos = block->callPos;
		if (block->callPos.x < -0.99f) block->callPos.x = -0.99f;
		else if (block->callPos.x + block->blockSize.x > 0.99f) block->callPos.x = 0.99f - block->blockSize.x;
		if (block->callPos.y > 0.99f) block->callPos.y = 0.99f;
		else if (block->callPos.y - block->blockSize.y - 0.01f * block->buttons.size() < -0.99f) block->callPos.y = -0.99f + 0.01f * block->buttons.size() + block->blockSize.y;
		for (int i = 0; i < block->buttons.size(); i++)
		{
			block->buttons[i]->CallButton(true);
			double callPosX_SC = posX;
			double callPosY_SC = context->contextInfo.HEIGHT - posY;
			block->buttons[i]->setButtonCallPos(vec2sq<float>(callPosX_SC, callPosY_SC), GCDenum::GCD_SC);
		}
		
	}
	else if (right_mouse_button_state == GLFW_PRESS && (block->flags & BUTTONBLOCK_CALLED) != 0)
	{
		block->flags &= ~BUTTONBLOCK_CALLED_FIRST;
	}
	else if ((right_mouse_button_state == GLFW_RELEASE && (block->flags & BUTTONBLOCK_RIGHT_M_BUT_FROM_THE_BEGIN) != 0))
	{
		block->flags &= ~BUTTONBLOCK_RIGHT_M_BUT_FROM_THE_BEGIN;
	}
}

void standardCallBacksForBlocks::OnePressHide(ButtonBlock* block, void*)
{
	ContextManager* context = block->context;
	int left_mouse_button_state = glfwGetMouseButton(context->win, GLFW_MOUSE_BUTTON_LEFT);
	int right_mouse_button_state = glfwGetMouseButton(context->win, GLFW_MOUSE_BUTTON_RIGHT);
	if ((block->flags & BUTTONBLOCK_WAIT_TO_CLOSE) != 0)
	{
		for (int i = 0; i < block->buttons.size(); i++)
		{
			if (block->buttons[i]->flags.if_exec == 1) block->flags |= BUTTONBLOCK_CLOSE;
		}
	}
	
	if ((left_mouse_button_state == GLFW_PRESS && (block->flags & BUTTONBLOCK_WAIT_TO_CLOSE) == 0) && (block->flags & BUTTONBLOCK_CALLED) != 0)
	{
		for (int i = 0; i < block->buttons.size(); i++)
		{
			if (block->buttons[i]->flags.if_waits_to_be_pressed == 1)
			{
				block->flags |= BUTTONBLOCK_WAIT_TO_CLOSE;
				block->active_button_num = i;
				break;
			}
		}
		if (block->active_button_num == -1 && (block->buttons[0]->flags.if_checked == 1))
		{
			block->flags |= BUTTONBLOCK_CLOSE;
		}
		
		
	}
	else if ((block->flags & BUTTONBLOCK_CLOSE) != 0)
	{
		for (int i = 0; i < block->buttons.size(); i++)
		{
			block->buttons[i]->CallButton(false);
		}
		block->flags &= ~BUTTONBLOCK_WAIT_TO_CLOSE;
		block->flags &= ~BUTTONBLOCK_CLOSE;
		block->flags &= ~BUTTONBLOCK_CALLED;
		block->active_button_num = -1;
	}
	else if ((right_mouse_button_state == GLFW_PRESS && (block->flags & BUTTONBLOCK_WAIT_TO_CLOSE) == 0) && (block->flags & BUTTONBLOCK_CALLED) != 0 && (block->flags & BUTTONBLOCK_RIGHT_M_BUT_FROM_THE_BEGIN) == 0)
	{
		for (int i = 0; i < block->buttons.size(); i++)
		{
			block->buttons[i]->CallButton(false);
		}
		block->flags &= ~BUTTONBLOCK_CALLED;
		block->active_button_num = -1;
		block->flags |= BUTTONBLOCK_EMERGENCE_CLOSE;
	}
}

void standardCallBacksForBlocks::VerticalDisplay(ButtonBlock * block, void* args) //args = (std::vector<vec2sq<float>> targetButtonPoses)
{
	VerticalDisplay_args* casted_args = (VerticalDisplay_args*)args;
	if (casted_args->targetButtonPoses.size() == 0)
	{
		casted_args->targetButtonPoses.push_back(vec2sq<float>(block->buttons[0]->size.x / 2, -block->buttons[0]->size.y / 2));
		for (int i = 1; i < block->buttons.size(); i++)
		{
			casted_args->targetButtonPoses.push_back(casted_args->targetButtonPoses[i - 1] + vec2sq<float>(0.0f, -(block->buttons[i - 1]->size.y + block->buttons[i]->size.y + 0.01f) / 2));
		}
	}
	if ((block->flags & BUTTONBLOCK_CALLED_FIRST) != 0)
	{
		for (int i = 0; i < block->buttons.size(); i++)
		{
			block->buttons[i]->flags.if_display = true;
			block->buttons[i]->setButtonPos(block->callPos + vec2sq<float>(block->buttons[i]->size.x / 2, block->buttons[i]->size.y / 2));
		}
	}
	if ((block->flags & BUTTONBLOCK_CALLED) != 0)
	{

		for (int i = 0; i < block->buttons.size(); i++)
		{
			if (block->buttons[i]->buttonPos.y > block->callPos.y + casted_args->targetButtonPoses[i].y)
			{
				block->buttons[i]->setButtonPos(block->buttons[i]->buttonPos - vec2sq<float>(0.0f, 0.004f));
			}
		}
	}
	else if ((block->flags & BUTTONBLOCK_CALLED) == 0)
	{
		if ((block->flags & BUTTONBLOCK_EMERGENCE_CLOSE) != 0)
		{
			for (int i = 0; i < block->buttons.size(); i++)
			{
				block->buttons[i]->flags.if_display = false;
			}
		}
		else
		{
			for (int i = 0; i < block->buttons.size(); i++)
			{
				if (block->buttons[i]->buttonPos.y > block->callPos.y + block->buttons[i]->size.y / 2) block->buttons[i]->flags.if_display = false;
				else if (block->buttons[i]->buttonPos.y <= block->callPos.y + block->buttons[i]->size.y / 2)
				{
					block->buttons[i]->setButtonPos(block->buttons[i]->buttonPos + vec2sq<float>(0.0f, 0.004f));
				}
			}
		}

	}

}




//For class InputField
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/


unsigned int TextField::amount = 0;
glm::vec2 TextField::scale = glm::vec2(0.0f);

void TextField::renderText()
{
	glBindVertexArray(textVAO);
	glBindBuffer(GL_UNIFORM_BUFFER, UBO);
	glBindBufferBase(GL_UNIFORM_BUFFER, 0, UBO);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, CharacterAtlasTex);
	ContextManager::textInputShader->use();
	ContextManager::textInputShader->SetVec2("scale", scale);
	ContextManager::textInputShader->SetInt("Mask", buttonData.mask);
	ContextManager::textInputShader->SetInt("Atlas", 0);
	ContextManager::textInputShader->SetVec2("callPos", buttonData.callPos);
	glDrawArraysInstanced(GL_TRIANGLES, 0, 6, 128);
	glBindVertexArray(0);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void TextField::drawCursor()
{
	if ((textFlags & TEXTFIELD_INPUT_ACTIVE) != 0)
	{
		cursor_intensity = (sin(6.0f * glfwGetTime()) > 0) ? 255.0f * sin(6.0f * glfwGetTime()) : 0;
		glBindVertexArray(cursorVAO);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
		ContextManager::cursorInputShader->use();
		ContextManager::cursorInputShader->SetMat4("transform", cursorTransform);
		ContextManager::cursorInputShader->SetInt("type", 0);
		ContextManager::cursorInputShader->SetFloat("intensity", cursor_intensity);
		ContextManager::cursorInputShader->SetInt("Mask", buttonData.mask);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
	}
	
}

void TextField::updateUBO()
{
	scale = glm::vec2(2.0f / context->contextInfo.WIDTH, 2.0f / context->contextInfo.HEIGHT);
	if (printed_text != intended_text || (textFlags & TEXTFIELD_TEXT_SHIFT) != 0)
	{
		textFlags &= ~TEXTFIELD_TEXT_SHIFT;
		letter_list.assign(128, -1);
		float virt_cursorPos = strBegin;
		std::string::const_iterator c;
		int winWIDTH = context->contextInfo.WIDTH;
		int winHEIGHT = context->contextInfo.HEIGHT;
		unsigned int i = 0;
		for (c = intended_text.begin(); c != intended_text.end(); c++, i++)
		{
			char symbol = (char)*c;
			vec2sq<float> letter_pos = vec2sq<float>(virt_cursorPos + 2.0f * res_text_size * Characters[(int)symbol].Bearing.x / winWIDTH, baseline + 2.0f * res_text_size * Characters[(int)symbol].Bearing.y / winHEIGHT);
			glm::mat4 transform = glm::translate(glm::mat4(1.0f), glm::vec3(letter_pos.x, letter_pos.y, 0.0f));
			letter_transforms[i] = transform;
			letter_list[i] = (int)symbol;
			letterPos_list[i] = letter_pos;
			virt_cursorPos += text_stride_scale_param * 2.0f * (Characters[(int)symbol].Advance) / winWIDTH;
		}
		if ((textFlags & TEXTFIELD_FIRST_LAUNCH) != 0)
		{
			cursorPos = virt_cursorPos;
			cursorTransform = glm::translate(glm::mat4(1.0f), glm::vec3(cursorPos, buttonPos.y, 0.0f));
			textFlags &= ~TEXTFIELD_FIRST_LAUNCH;
		}
		
		glBindBuffer(GL_UNIFORM_BUFFER, UBO);
		glBufferSubData(GL_UNIFORM_BUFFER, 2 * sizeof(float) + sizeof(glm::vec2), 128 * sizeof(glm::mat4), letter_transforms.data());
		glBufferSubData(GL_UNIFORM_BUFFER, 2 * sizeof(float) + sizeof(glm::vec2) + 128 * sizeof(glm::mat4), 128 * sizeof(int), letter_list.data());
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
		printed_text = intended_text;
	}
	
}

void TextField::inputOperations()
{
	
	if ((textFlags & TEXTFIELD_INPUT_ACTIVE) != 0 && context->contextInfo.input_symbol.second == true)
	{
		
		char symbol = context->contextInfo.input_symbol.first;
		const char inserted[2] = {symbol, '\0'};
		intended_text.insert(cursorPos_in_text, inserted);
		context->contextInfo.input_symbol.second = false;
		cursorPos_in_text += 1;
		cursorPos += text_stride_scale_param * 2.0f * (Characters[symbol].Advance) / context->contextInfo.WIDTH;
		cursorTransform = glm::translate(glm::mat4(1.0f), glm::vec3(cursorPos, buttonPos.y, 0.0f));
	}
		
	else if ((textFlags & TEXTFIELD_INPUT_ACTIVE) != 0 && context->contextInfo.special_symbol.second == true)
	{
		if (context->contextInfo.special_symbol.first == TEXT_BACKSPACE)
		{
			std::string symbol = intended_text.substr(cursorPos_in_text - 1, 1);
			intended_text.erase(intended_text.begin() + cursorPos_in_text - 1);
			cursorPos_in_text -= 1;
			cursorPos -= text_stride_scale_param * 2.0f * (Characters[(int)(*symbol.begin())].Advance) / context->contextInfo.WIDTH;
			context->contextInfo.special_symbol.second = false;
		}

		else if (context->contextInfo.special_symbol.first == TEXT_LEFT)
		{
			std::string symbol = intended_text.substr(cursorPos_in_text - 1, 1);
			cursorPos_in_text -= 1;
			cursorPos -= text_stride_scale_param * 2.0f * (Characters[(int)(*symbol.begin())].Advance) / context->contextInfo.WIDTH;
			context->contextInfo.special_symbol.second = false;
		}

		else if (context->contextInfo.special_symbol.first == TEXT_RIGHT)
		{
			std::string symbol = intended_text.substr(cursorPos_in_text, 1);
			cursorPos_in_text += 1;
			cursorPos += text_stride_scale_param * 2.0f * (Characters[(int)(*symbol.begin())].Advance) / context->contextInfo.WIDTH;
			context->contextInfo.special_symbol.second = false;
		}
		cursorTransform = glm::translate(glm::mat4(1.0f), glm::vec3(cursorPos, buttonPos.y, 0.0f));
		
	}
}

void TextField::manualCursorDesignation()
{
	if (flags.if_hovered == 1 && flags.if_just_pressed == 1)
	{
		double mouseX_SC, mouseY_SC;
		glfwGetCursorPos(context->win, &mouseX_SC, &mouseY_SC);
		float mouseX_NDC = 2 * mouseX_SC / context->contextInfo.WIDTH - 1;
		if (mouseX_NDC >= letterPos_list[printed_text.size() - 1].x + text_stride_scale_param * 2.0f * (Characters[letter_list[printed_text.size() - 1]].Advance) / context->contextInfo.WIDTH)
		{
			cursorPos = letterPos_list[printed_text.size() - 1].x - 2.0f * res_text_size * Characters[letter_list[printed_text.size() - 1]].Bearing.x / context->contextInfo.WIDTH + text_stride_scale_param * 2.0f * (Characters[letter_list[printed_text.size() - 1]].Advance) / context->contextInfo.WIDTH;
			cursorTransform = glm::translate(glm::mat4(1.0f), glm::vec3(cursorPos, buttonPos.y, 0.0f));
			cursorPos_in_text = printed_text.size();
		}
		else if (mouseX_NDC >= letterPos_list[printed_text.size() - 1].x)
		{
			cursorPos = letterPos_list[printed_text.size() - 1].x - 2.0f * res_text_size * Characters[letter_list[printed_text.size() - 1]].Bearing.x / context->contextInfo.WIDTH;
			cursorTransform = glm::translate(glm::mat4(1.0f), glm::vec3(cursorPos, buttonPos.y, 0.0f));
			cursorPos_in_text = printed_text.size() - 1;
		}
		else if (mouseX_NDC <= letterPos_list[0].x)
		{
			cursorPos = letterPos_list[0].x - 2.0f * res_text_size * Characters[letter_list[printed_text.size() - 1]].Bearing.x / context->contextInfo.WIDTH;
			cursorTransform = glm::translate(glm::mat4(1.0f), glm::vec3(cursorPos, buttonPos.y, 0.0f));
			cursorPos_in_text = 0;
		}
		else
		{
			for (int i = 1; i < printed_text.size(); i++)
			{

				if (mouseX_NDC >= letterPos_list[i-1].x && mouseX_NDC <= letterPos_list[i].x)
				{
					cursorPos = letterPos_list[i-1].x - 2.0f * res_text_size * Characters[letter_list[i-1]].Bearing.x / context->contextInfo.WIDTH;
					cursorTransform = glm::translate(glm::mat4(1.0f), glm::vec3(cursorPos, buttonPos.y, 0.0f));
					cursorPos_in_text = i - 1;
					break;
				}
			}
		}
		
	}
	
}

void TextField::textSelection()
{
	
	if (flags.if_just_pressed == 1)
	{
		virt_cursorPos = cursorPos;
		virt_cursorPos_in_text = cursorPos_in_text;
	}
	if (flags.if_waits_to_be_pressed == 1 && flags.if_hovered == 1)
	{
		double mouseX_SC, mouseY_SC;
		glfwGetCursorPos(context->win, &mouseX_SC, &mouseY_SC);
		float mouseX_NDC = 2 * mouseX_SC / context->contextInfo.WIDTH - 1;
		int init_virt_cursorPos_in_text = virt_cursorPos_in_text;
		if (mouseX_NDC >= letterPos_list[printed_text.size() - 1].x + text_stride_scale_param * 2.0f * (Characters[letter_list[printed_text.size() - 1]].Advance) / context->contextInfo.WIDTH)
		{
			virt_cursorPos = letterPos_list[printed_text.size() - 1].x - 2.0f * res_text_size * Characters[letter_list[printed_text.size() - 1]].Bearing.x / context->contextInfo.WIDTH + text_stride_scale_param * 2.0f * (Characters[letter_list[printed_text.size() - 1]].Advance) / context->contextInfo.WIDTH;
			virt_cursorPos_in_text = printed_text.size();
		}
		else if (mouseX_NDC >= letterPos_list[printed_text.size() - 1].x)
		{
			virt_cursorPos = letterPos_list[printed_text.size() - 1].x - 2.0f * res_text_size * Characters[letter_list[printed_text.size() - 1]].Bearing.x / context->contextInfo.WIDTH;
			virt_cursorPos_in_text = printed_text.size() - 1;
		}
		else if (mouseX_NDC <= letterPos_list[0].x)
		{
			virt_cursorPos = letterPos_list[0].x - 2.0f * res_text_size * Characters[letter_list[printed_text.size() - 1]].Bearing.x / context->contextInfo.WIDTH;
			virt_cursorPos_in_text = 0;
		}
		else
		{
			for (int i = 1; i < printed_text.size(); i++)
			{

				if (mouseX_NDC >= letterPos_list[i - 1].x && mouseX_NDC <= letterPos_list[i].x)
				{
					virt_cursorPos = letterPos_list[i - 1].x - 2.0f * res_text_size * Characters[letter_list[i - 1]].Bearing.x / context->contextInfo.WIDTH;
					virt_cursorPos_in_text = i - 1;
					break;
				}
			}
		}
		if (init_virt_cursorPos_in_text != virt_cursorPos_in_text)
		{
			float selection_rect_vertices[8] =
			{
				cursorPos, buttonPos.y - effectiveFieldHeight / 2,
				cursorPos, buttonPos.y + effectiveFieldHeight / 2,
				virt_cursorPos, buttonPos.y + effectiveFieldHeight / 2,
				virt_cursorPos, buttonPos.y - effectiveFieldHeight / 2,
			};
			glBindBuffer(GL_ARRAY_BUFFER, selectionVBO);
			glBufferSubData(GL_ARRAY_BUFFER, 0, 8 * sizeof(float), selection_rect_vertices);
			glBindBuffer(GL_ARRAY_BUFFER, 0);
		}
	}
}

void TextField::drawSelectionRect()
{
	glBindVertexArray(selectionVAO);
	ContextManager::cursorInputShader->use();
	ContextManager::cursorInputShader->SetInt("type", 1);
	ContextManager::cursorInputShader->SetInt("Mask", buttonData.mask);

	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
}

void TextField::activateInputField()
{
	if ((textFlags & TEXTFIELD_INPUT) != 0 && ((textFlags & TEXTFIELD_INPUT_ACTIVE) == 0 && flags.if_pressed == 1))
	{
		textFlags |= TEXTFIELD_INPUT_ACTIVE;
		std::cout << "ACTIVATED" << std::endl;
	}
		
	else if(((textFlags & TEXTFIELD_INPUT_ACTIVE) != 0 && context->contextInfo.mouse_pressed == true) && flags.if_hovered == 0)
		textFlags &= ~TEXTFIELD_INPUT_ACTIVE;
}

void TextField::transferAllSymbols(vec2sq<float> pos)
{
	strBegin = pos.x - size.x / 2 + 0.01f * size.x;
	strEnd = pos.x + size.x / 2 - 0.01f * size.x;
	baseline = pos.y - 32 * res_text_size / (context->contextInfo.HEIGHT);
	vec2sq<float> prevPos = letterPos_list[0];
	letterPos_list[0].x = strBegin;
	textFlags |= TEXTFIELD_TEXT_SHIFT;
	
}


TextField::TextField(ContextManager* currentContext, std::string line_filename,
	float text_size, vec2sq<float> position, GCDenum textField_type,  float sizeX, float sizeY, int Mask, bool if_static, void (*TextFieldAppearFunc)(TextField*, void*),
	void (*TextFieldHideFunc)(TextField*, void*), void (*TextFieldDisplayFunc)(TextField*, void*), void* TextFieldAppear_args,
	void* TextFieldHide_args, void* TextFieldDisplay_args)
	: Button(currentContext, line_filename, position, sizeX, sizeY, Mask, if_static, NULL, NULL), appear_func(TextFieldAppearFunc), hide_func(TextFieldHideFunc), display_func(TextFieldDisplayFunc),
	appear_args(TextFieldAppear_args), hide_args(TextFieldHide_args), display_args(TextFieldDisplay_args)
{
	int winHEIGHT = context->contextInfo.HEIGHT;
	textFlags = 0;
	if (if_static)
	{
		textFlags |= (TEXTFIELD_FIRST_LAUNCH | TEXTFIELD_CALLED);
	}
	if (textField_type == GCDenum::GCD_INPUT_FIELD)
	{
		textFlags |= TEXTFIELD_INPUT;
	}
	intended_text = "BCDfjfldhg";
	printed_text = "";
	cursorPos_in_text = intended_text.length();
	cursor_intensity = 0;
	if (text_size == 0)
		res_text_size = 0.8f*size.y * context->contextInfo.HEIGHT / 96; //initial text size 48
	else
		res_text_size = text_size;
	text_stride_scale_param = STANDARD_TEXT_STRIDE_SCALE_PARAM * res_text_size;
	float button_height_SC = size.y * context->contextInfo.HEIGHT / 2;
	baseline = buttonPos.y -32 * res_text_size / (winHEIGHT);
	flags.if_in_inputfield = 1;
	glGenBuffers(1, &UBO);
	glBindBuffer(GL_UNIFORM_BUFFER, UBO);
	
	glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(float) + sizeof(glm::vec2) + 128 * sizeof(glm::mat4) + 32 * sizeof(glm::ivec4), nullptr, GL_DYNAMIC_DRAW);
	strBegin = position.x - size.x / 2 + 0.01f * size.x;
	strEnd = position.x + size.x / 2 - 0.01f * size.x;
	effectiveFieldHeight = 0.98f * size.y;
	if (text_size == 0)
		res_text_size = 0.9f * effectiveFieldHeight * context->contextInfo.HEIGHT / 96; //initial text size 48
	else
		res_text_size = text_size;
	cursorPos = strBegin;
	cursorWidth = 2.0f / context->contextInfo.WIDTH;
	letter_list.resize(128);
	letterPos_list.resize(128);
	letter_transforms.resize(128);
	letter_list.assign(128, -1);
	glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(float), &res_text_size);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
	glGenVertexArrays(1, &textVAO);
	float cursorHeight = 0.9f * effectiveFieldHeight;
	float cursor_vertices[8] =
	{
		-cursorWidth / 2, -cursorHeight / 2,
		-cursorWidth / 2, cursorHeight / 2,
		cursorWidth / 2, cursorHeight / 2,
		cursorWidth / 2, -cursorHeight / 2
	};

	unsigned int cursor_indices[6] = { 0, 1, 2,   0, 2, 3 };

	glGenVertexArrays(1, &cursorVAO);
	glGenBuffers(1, &cursorVBO);
	glGenBuffers(1, &EBO);
	glBindVertexArray(cursorVAO);
	glBindBuffer(GL_ARRAY_BUFFER, cursorVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ARRAY_BUFFER, 8 * sizeof(float), cursor_vertices, GL_STATIC_DRAW);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), cursor_indices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, false, 2 * sizeof(float), 0);
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	glGenVertexArrays(1, &selectionVAO);
	glGenBuffers(1, &selectionVBO);
	glBindVertexArray(selectionVAO);
	glBindBuffer(GL_ARRAY_BUFFER, selectionVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ARRAY_BUFFER, 8 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, false, 2 * sizeof(float), 0);
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	context->TextFields.push_back(this);

}

void TextField::setCallPos(vec2sq<float> Call_Position)
{
	callPos = Call_Position;
	setButtonCallPos(Call_Position, GCDenum::GCD_NDC);
}

void TextField::drawTextInFBO()
{
	if (appear_func != NULL && display_func != NULL && hide_func != NULL)
	{
		appear_func(this, appear_args);
		display_func(this, display_args);
		hide_func(this, hide_args);
	}
	
	if (flags.if_display == 1)
	{
		activateInputField();
		inputOperations();
		updateUBO();
		manualCursorDesignation();
		textSelection();
		renderText();
		drawSelectionRect();
		drawCursor();

	}
	
}

void TextField::drawAllTexts(ContextManager* currentContext)
{
	for (int i = 0; i < currentContext->TextFields.size(); i++)
	{
		currentContext->TextFields[i]->drawTextInFBO();
	}
}

void TextField::changeInscription(std::string new_text)
{
	intended_text = new_text;
}

//For namespace standardCallBacksForSlider
/***********************************************************************/
/***********************************************************************/
/***********************************************************************/


void standardCallBacksForSlider::SliderAppear(Slider* slider, void* args)
{
	Condition_struct* casted_args = (Condition_struct*)args;

	if (casted_args->condition_func(slider, casted_args->condition_args) == true && (slider->sliderFlags & SLIDER_CALLED) == 0)
	{
		slider->CallButton(true);
		slider->sliderFlags |= SLIDER_CALLED;
		slider->sliderFlags |= SLIDER_CALLED_FIRST;

		slider->flags.if_display = 1;

	}
	else if ((slider->sliderFlags & SLIDER_CALLED_FIRST) != 0)
	{
		slider->sliderFlags &= ~SLIDER_CALLED_FIRST;
	}
}

void standardCallBacksForSlider::SliderHide(Slider* slider, void* args)
{
	Condition_struct* casted_args = (Condition_struct*)args;

	if (casted_args->condition_func(slider, casted_args->condition_args) == true && (slider->sliderFlags & SLIDER_CALLED) != 0)
	{
		slider->sliderFlags &= ~SLIDER_CALLED;
		slider->CallButton(false);
	}
}

void standardCallBacksForSlider::SliderVerticalDisplay(Slider* slider, void*)
{
	if ((slider->sliderFlags & SLIDER_CALLED_FIRST) != 0)
	{
		slider->framePosition = slider->callPos + 0.5 * slider->frameSize;
		slider->setButtonPos(slider->framePosition + slider->refVector);
	}
	if ((slider->sliderFlags & SLIDER_CALLED) != 0)
	{
		if (slider->framePosition.y > slider->callPos.y - 0.5 * slider->frameSize.y)
		{
			slider->setButtonPos(slider->buttonPos + vec2sq<float>(0.0f, -0.002f));
		}
	}
	else if ((slider->sliderFlags & SLIDER_CALLED) == 0)
	{
		if (slider->framePosition.y >= slider->callPos.y + 0.5 * slider->frameSize.y) slider->flags.if_display = 0;
		else if (slider->framePosition.y < slider->callPos.y + 0.5 * slider->frameSize.y) slider->setButtonPos(slider->buttonPos + vec2sq<float>(0.0f, 0.002f));
	}
}



void standardCallBacksForInputField::TextFieldAppear(TextField* text_field, void* args)
{
	Condition_struct* casted_args = (Condition_struct*)args;

	if (casted_args->condition_func(text_field, casted_args->condition_args) == true && (text_field->textFlags & TEXTFIELD_CALLED) == 0)
	{
		text_field->CallButton(true);
		text_field->textFlags |= TEXTFIELD_CALLED;
		text_field->textFlags |= TEXTFIELD_FIRST_LAUNCH;
		text_field->setButtonPos(text_field->callPos + 0.5 * text_field->size);
		text_field->transferAllSymbols(text_field->buttonPos + 0.5f * vec2sq<float>(-text_field->size.x, text_field->size.y));
		text_field->flags.if_display = 1;
	}
}

void standardCallBacksForInputField::TextFieldHide(TextField* text_field, void* args)
{
	Condition_struct* casted_args = (Condition_struct*)args;
	if (casted_args->condition_func(text_field, casted_args->condition_args) == true && (text_field->textFlags & TEXTFIELD_CALLED) != 0)
	{
		text_field->textFlags &= ~TEXTFIELD_CALLED;
		text_field->textFlags &= ~TEXTFIELD_INPUT_ACTIVE;
		text_field->CallButton(false);
	}

}

void standardCallBacksForInputField::TextFieldDisplay(TextField* text_field, void* args)
{
	if ((text_field->textFlags & TEXTFIELD_FIRST_LAUNCH) != 0)
	{
		text_field->setButtonPos(text_field->callPos + 0.5 * text_field->size);
		text_field->transferAllSymbols(text_field->callPos + 0.5 * text_field->size);
		text_field->textFlags &= ~TEXTFIELD_FIRST_LAUNCH;
	}
	if ((text_field->textFlags & TEXTFIELD_CALLED) != 0)
	{
		if (text_field->buttonPos.y > text_field->callPos.y - 0.5 * text_field->size.y)
		{
			text_field->setButtonPos(text_field->buttonPos + vec2sq<float>(0.0f, -0.002f));
			text_field->transferAllSymbols(text_field->buttonPos);
		}
	}
	else if ((text_field->textFlags & TEXTFIELD_CALLED) == 0 && text_field->flags.if_display != 0)
	{
		if (text_field->buttonPos.y >= text_field->callPos.y + 0.5 * text_field->size.y) text_field->flags.if_display = 0;
		else if (text_field->buttonPos.y < text_field->callPos.y + 0.5 * text_field->size.y)
		{
			text_field->setButtonPos(text_field->buttonPos + vec2sq<float>(0.0f, 0.002f));
			text_field->transferAllSymbols(text_field->buttonPos);
		}
	}
}

int checkFPS(float deltaTime)
{
	static float overallTime = 0;
	static int number_of_frames = 0;
	if (overallTime < 1.0f)
	{
		overallTime += deltaTime;
		number_of_frames += 1;
		return -1;
	}
		
	else
	{
		int FPS = number_of_frames;
		overallTime = 0;
		number_of_frames = 0;
		return FPS;
	}
}