#pragma once


#include "Shader.h"
#include "Calculate_Modul.h"
#include "Interface.h"
#include <thread>
#include <future>
#include <chrono>

#define SYSTEM_IS_SAFELY_CLOSED 1
#define SYSTEM_AUTONOMOUS_FIRST_CYCLE (1<<1)
#define SYSTEM_AUTONOMOUS (1<<2)
#define SYSTEM_CORRELETION_COUNT_FIRST_CYCLE (1<<3)
#define SYSTEM_CORRELETION_COUNT (1<<4)
#define SYSTEM_STATE_FOR_CORRELETION_READY (1<<5)
#define SYSTEM_READY_FOR_NEW_CYCLE (1<<6)
#define SYSTEM_DATA_UPDATED (1<<7)
class ResultsAnalyzer;

class System : public Processor
{
private:
	unsigned int SysSpinsTexture, SysVAO, SysVBO, SysEBO, SysPBO = 0;
	void* PBOmap_ptr = nullptr;
	Program* program = nullptr;
	GLsync fence = nullptr;
	cl_mem cl_SysSpinsTexture;
	cl_mem intermidTex;
	GLFWwindow* win;
	contextData* winData;
	Shader* SysShader;
	glm::mat4 transformMatrix;
	std::thread AnalyzingThread;
	std::thread CorreletionThread;
	GLFWwindow* assistWin;
	std::promise<bool> promise;
	std::promise<bool> promiseCorel;
	std::future<bool> future;
	std::future<bool> futureCorel;
	bool if_AnalyzingThread_active = false;
	bool if_CorreletionThread_active = false;
	int* currentState;
	int counter_between_reports;
	ResultsAnalyzer* Analyzer;
	std::vector<std::pair<float, float*>> CorreletionData;
	
public:
	float Magnetization;
	int Energy;
	unsigned char SysFlags;
	System(GLFWwindow* window, std::string program_source, Shader* System_Shader);
	~System();
	void RenderSystem();
	void ComputeSystem();
	void InitializePBO_and_AnalyzingWindow();
	void AsyncWork(TextField* Temp_Display, TextField* Magn_Display, TextField* Energy_Display); 
	void CorreletionAsyncCompute();
	void PrintCorreletionResults();
	void AnalyzeSystem();
};


struct FINAL_RESULTS
{
	float temprature;
	float avg_magn;
	float disp_magn;
	double avg_energy;
	double disp_energy;

};

class ResultsAnalyzer
{
public:
	std::vector<std::pair<float, int>> intermid_results; //first - magnetization, second - energy;
	std::vector<FINAL_RESULTS> final_results;
	int intermid_counter;
	float last_avg_magn;
	int last_amount_cycles;
	ResultsAnalyzer(System* system);
	void Analyze();
	
	void Check(System* system);
};