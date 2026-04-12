#include "System.h"
int SysWIDTH = 512;
int SysHEIGHT = 512;
float Temprature = 5.0f;
System::System(GLFWwindow* window, std::string program_source, Shader* System_Shader) : Processor(window), win(window), SysShader(System_Shader)
{
	SysFlags = 0;
	counter_between_reports = 0;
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
	intermidTex_desc.image_width = SysWIDTH;
	intermidTex_desc.image_height = SysHEIGHT;
	intermidTex_desc.image_type = CL_MEM_OBJECT_IMAGE2D;
	intermidTex = clCreateImage(cl_gl_context, CL_MEM_READ_WRITE | CL_MEM_HOST_NO_ACCESS, &intermidTex_format, &intermidTex_desc, nullptr, NULL);
	int winWIDTH = winData->WIDTH;
	int winHEIGHT = winData->HEIGHT;
	float vbo[] =
	{
		-SysWIDTH * 1.5f / winWIDTH, -SysHEIGHT * 1.5f / winHEIGHT,     0.0f, 0.0f,
		-SysWIDTH * 1.5f / winWIDTH,  SysHEIGHT * 1.5f / winHEIGHT,     0.0f, 1.0f,
		 SysWIDTH * 1.5f / winWIDTH,  SysHEIGHT * 1.5f / winHEIGHT,     1.0f, 1.0f,
		 SysWIDTH * 1.5f / winWIDTH, -SysHEIGHT * 1.5f / winHEIGHT,     1.0f, 0.0f,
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
	InitializePBO_and_AnalyzingWindow();
	transformMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(-0.3f, 0.0f, 0.0f));
	currentState = new int[4 * SysWIDTH * SysHEIGHT];
	Analyzer = new ResultsAnalyzer(this);
}

void System::RenderSystem()
{
	
	glBindVertexArray(SysVAO);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, SysSpinsTexture);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, SysPBO);
	if (this->fence != nullptr)
	{
		glDeleteSync(this->fence);
		this->fence = nullptr;
	}
	glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA_INTEGER, GL_INT, 0);
	this->fence = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	SysShader->use();
	SysShader->SetInt("SysTex", 0);
	SysShader->SetMat4("transform", transformMatrix);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
	glFinish();
	counter_between_reports++;
}

void System::ComputeSystem()
{
	
	cl_event acquire;
	clEnqueueAcquireGLObjects(queue, 1, &cl_SysSpinsTexture, 0, NULL, &acquire);
	size_t global_worksize[] = { SysWIDTH, SysHEIGHT };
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

void System::InitializePBO_and_AnalyzingWindow()
{
	if (SysPBO == 0)
	{
		glGenBuffers(1, &SysPBO);
		glBindBuffer(GL_PIXEL_PACK_BUFFER, SysPBO);
		glBufferStorage(GL_PIXEL_PACK_BUFFER, 4* SysWIDTH * SysHEIGHT * sizeof(int), nullptr, GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT | GL_MAP_READ_BIT);
		PBOmap_ptr = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, 4* SysWIDTH * SysHEIGHT * sizeof(int), GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT | GL_MAP_READ_BIT);
		glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
		glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
		assistWin = glfwCreateWindow(1, 1, "", NULL, this->win);
	}
}

void System::AsyncWork(TextField* Temp_Display, TextField* Magn_Display, TextField* Energy_Display)
{
	if (!if_AnalyzingThread_active)
	{
		promise = std::promise<bool>();
		future = promise.get_future();
		if_AnalyzingThread_active = true;
		SysFlags |= SYSTEM_READY_FOR_NEW_CYCLE;
		AnalyzingThread = std::thread([this, Temp_Display, Magn_Display, Energy_Display](int Width, int Height, float* temprature)
			{
				
				glfwMakeContextCurrent(this->assistWin);
				if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
				{ 
					std::cout << "ERROR::CAN'T_LOAD_GL_FUNCTIONS_IN ASSISTANT_CONTEXT" << std::endl;
				}
				double startTime = glfwGetTime();
				while (!glfwWindowShouldClose(this->assistWin))
				{
					double currentTime = glfwGetTime();
					if (counter_between_reports >= 20 && this->fence!=nullptr)
					{
						GLenum result = glClientWaitSync(this->fence, GL_SYNC_FLUSH_COMMANDS_BIT, 100000000000);
						if ((result == GL_ALREADY_SIGNALED || result == GL_CONDITION_SATISFIED) && (SysFlags & SYSTEM_READY_FOR_NEW_CYCLE) != 0)
						{
							SysFlags &= ~SYSTEM_READY_FOR_NEW_CYCLE;
							counter_between_reports = 0;
							startTime = currentTime;
							glDeleteSync(this->fence);
							this->fence = nullptr;
							memcpy(this->currentState, this->PBOmap_ptr, 4 * Width * Height * sizeof(int));
							SysFlags |= SYSTEM_STATE_FOR_CORRELETION_READY;
							this->AnalyzeSystem();
							std::string new_temp = "Tempreture: " + std::to_string(*temprature);
							std::string new_magn = "Magnetization: " + std::to_string(this->Magnetization);
							std::string new_energy = "Energy: " + std::to_string(this->Energy);
							Temp_Display->changeInscription(new_temp);
							Magn_Display->changeInscription(new_magn);
							Energy_Display->changeInscription(new_energy);
							this->Analyzer->Check(this);
							if ((SysFlags & SYSTEM_CORRELETION_COUNT) == 0)
							{
								SysFlags |= SYSTEM_READY_FOR_NEW_CYCLE;
							}
						}
						
						
					}
						
				}
				this->promise.set_value(true);
			}, SysWIDTH, SysHEIGHT, &Temprature);
	}
	if (glfwWindowShouldClose(this->win))
	{
		glfwSetWindowShouldClose(this->assistWin, true);
	}
	if (future.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready && AnalyzingThread.joinable() == true)
	{
		AnalyzingThread.join();
		if_AnalyzingThread_active = false;
	}
	if (if_AnalyzingThread_active == false && if_CorreletionThread_active == false)
	{
		SysFlags |= SYSTEM_IS_SAFELY_CLOSED;
	}

}

void System::AnalyzeSystem()
{
	int sum_magn = 0;
	int sum_energy = 0;
	for (int i = 0; i < 4 * SysWIDTH * SysHEIGHT; i += 4)
	{
		sum_magn += currentState[i + 1];
		sum_energy += currentState[i + 3];
	}
	Magnetization = sum_magn * 1.0f / (SysWIDTH * SysHEIGHT);
	Energy = sum_energy;
}

void System::CorreletionAsyncCompute()
{
	if ((SysFlags & SYSTEM_CORRELETION_COUNT_FIRST_CYCLE) != 0 && if_CorreletionThread_active == false)
	{
		SysFlags &= ~SYSTEM_CORRELETION_COUNT_FIRST_CYCLE;
		SysFlags |= SYSTEM_CORRELETION_COUNT;
		if_CorreletionThread_active = true;
		promiseCorel = std::promise<bool>();
		futureCorel = promiseCorel.get_future();
		std::cout << "CORRELETION THREAD LAUNCHED" << std::endl;
		CorreletionThread = std::thread([this](int WIDTH, int HEIGHT, float* tempreture)
			{
				int* mainCorelBuf = new int[WIDTH * HEIGHT]();
				float* results = new float[WIDTH];
				while (!glfwWindowShouldClose(this->assistWin) && (this->SysFlags & SYSTEM_CORRELETION_COUNT) != 0)
				{
					if ((this->SysFlags & SYSTEM_STATE_FOR_CORRELETION_READY) != 0 && (this->SysFlags & SYSTEM_CORRELETION_COUNT) != 0)
					{
						this->SysFlags &= ~SYSTEM_STATE_FOR_CORRELETION_READY;
						for (int i = 0; i < WIDTH * HEIGHT; i++)
						{
							int idY = i / WIDTH;
							int id_etalon = idY * WIDTH + 256;
							int etalon_spin = currentState[4 * id_etalon + 1];
							mainCorelBuf[i] += currentState[4 * i + 1] * etalon_spin;
						}
						this->SysFlags |= SYSTEM_READY_FOR_NEW_CYCLE;
					}
				}
				float act_temp = *tempreture;
				do { 
				std::this_thread::sleep_for(std::chrono::milliseconds(1)); 
				} while ((this->SysFlags & SYSTEM_DATA_UPDATED) == 0 && !glfwWindowShouldClose(this->assistWin));
				this->SysFlags &= ~SYSTEM_DATA_UPDATED;
				for (int i = 0; i < WIDTH; i++)
				{
					float avg = 0;
					for (int k = 0; k < HEIGHT; k++)
					{
						avg += mainCorelBuf[k * WIDTH + i];
					}
					results[i] = (avg / 1000) / HEIGHT;
					results[i] -= this->Analyzer->last_avg_magn * this->Analyzer->last_avg_magn;
				}
				this->CorreletionData.push_back(std::make_pair(act_temp, results));
				delete[] mainCorelBuf;
				this->promiseCorel.set_value(true);
			}, SysWIDTH, SysHEIGHT, &Temprature);
	}
	if (if_CorreletionThread_active == true)
	{
		if (futureCorel.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready && CorreletionThread.joinable() == true)
		{
			CorreletionThread.join();
			if_CorreletionThread_active = false;
			std::cout << "CORRELETION THREAD STOPPED" << std::endl;
		}
	}
}

void System::PrintCorreletionResults()
{
	if ((SysFlags & SYSTEM_IS_SAFELY_CLOSED) != 0)
	{
		for (auto i : CorreletionData)
		{
			std::cout << "Temprature = " << i.first << "\n";
			std::cout << "Data : ";
			for (int k = 0; k < SysWIDTH; k++)
			{
				std::cout << i.second[k] << "  ";
			}
			delete[] i.second;
		}
	}
}

System::~System()
{
	delete Analyzer;
	delete[] currentState;
	clReleaseMemObject(cl_SysSpinsTexture);
	clReleaseMemObject(intermidTex);
	glDeleteTextures(1, &SysSpinsTexture);
	glDeleteVertexArrays(1, &SysVAO);
	glDeleteBuffers(1, &SysVBO);
	glDeleteBuffers(1, &SysEBO);
	glDeleteBuffers(1, &SysPBO);
}


ResultsAnalyzer::ResultsAnalyzer(System* system)
{
	intermid_results.resize(1000);
	intermid_counter = 0;
}

void ResultsAnalyzer::Analyze()
{
	FINAL_RESULTS result;
	float avg_magn = 0;
	float disp_magn = 0;
	double avg_energy = 0;
	double disp_energy = 0;
	for (int i = 0; i < intermid_results.size(); i++)
	{
		avg_magn += intermid_results[i].first;
		avg_energy += intermid_results[i].second;
	} 
	avg_magn = avg_magn / intermid_results.size();
	avg_energy = avg_energy / intermid_results.size();
	for (int i = 0; i < intermid_results.size(); i++)
	{
		disp_magn += (intermid_results[i].first - avg_magn) * (intermid_results[i].first - avg_magn);
		disp_energy += (intermid_results[i].second - avg_energy) * (intermid_results[i].second - avg_energy);
	}
	disp_magn = disp_magn / intermid_results.size();
	disp_energy = disp_energy / intermid_results.size();
	result.temprature = Temprature;
	result.avg_energy = avg_energy;
	result.avg_magn = avg_magn;
	result.disp_magn = disp_magn;
	result.disp_energy = disp_energy;
	last_avg_magn = avg_magn;
	std::cout << result.temprature << "    " << result.avg_magn << "    " << result.disp_magn << "    " << result.avg_energy << "    " << result.disp_energy << std::endl;
	final_results.push_back(result);
}

void ResultsAnalyzer::Check(System* system)
{
	
	if ((system->SysFlags & SYSTEM_AUTONOMOUS_FIRST_CYCLE) != 0)
	{
		if (intermid_counter == 0)
		{
			Temprature = 4.5f;
			intermid_counter++;
		}

		else if (intermid_counter < 1000)
		{
			intermid_counter++;
		}
		else
		{
			intermid_counter = 0;
			system->SysFlags &= ~SYSTEM_AUTONOMOUS_FIRST_CYCLE;
			system->SysFlags |= SYSTEM_AUTONOMOUS;
		}
	}
	else if ((system->SysFlags & SYSTEM_AUTONOMOUS) != 0 && Temprature > 0.0f)
	{
		if ((abs(Temprature - 3.0f) < 0.01f || abs(Temprature - 2.25f) < 0.01f || abs(Temprature - 1.5f) < 0.01f) && (system->SysFlags & SYSTEM_CORRELETION_COUNT) == 0)
		{
			system->SysFlags |= SYSTEM_CORRELETION_COUNT_FIRST_CYCLE;

		}
		system->CorreletionAsyncCompute();
		if (intermid_counter < 1000)
		{
			intermid_results[intermid_counter] = std::make_pair(system->Magnetization, system->Energy);
			intermid_counter++;
		}
		else if ((system->SysFlags & SYSTEM_DATA_UPDATED) != 0 && (system->SysFlags & SYSTEM_CORRELETION_COUNT) == 0)
		{
			system->SysFlags &= ~SYSTEM_DATA_UPDATED;
		}
		else
		{
			
			Analyze();
			if ((system->SysFlags & SYSTEM_CORRELETION_COUNT) != 0)
			{
				system->SysFlags &= ~SYSTEM_CORRELETION_COUNT;
			}
			system->SysFlags |= SYSTEM_DATA_UPDATED;
			intermid_counter = 0;
			if (Temprature <= 2.36f && Temprature >= 2.16f)
			{
				Temprature -= 0.01f;
			}
			else {
				Temprature -= 0.05f;
			}
			
		}
	}
	else if ((system->SysFlags & SYSTEM_AUTONOMOUS) != 0 && Temprature <= 0.0f)
	{
		system->SysFlags &= ~SYSTEM_AUTONOMOUS;
	}
}