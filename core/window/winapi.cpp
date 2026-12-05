#include "winapi.h"
#include "../log/log.h"

#include <RmlUi/Core.h>
#include <RmlUi/Debugger.h>
#include <RmlUi_Backend.h>
#include <GLFW/glfw3.h>

#include <chrono>
#include <thread>
#include <windows.h>
#include <timeapi.h>

#include <string>
#include <iostream>

int WinAPI::createWin(const char* winTl, int winX, int winY, bool winCPos) {
    if (!Backend::Initialize(winTl, winX, winY, true))
		return 1;

	log("WIN -> Disabling vsync");
	glfwSwapInterval(0);
	timeBeginPeriod(1);

	log("WIN -> Initializing RMLUI");
	Rml::SetSystemInterface(Backend::GetSystemInterface());
	Rml::SetRenderInterface(Backend::GetRenderInterface());
	Rml::Initialise();

	log("WIN -> Creating context");
	WinAPI::context = Rml::CreateContext("main", Rml::Vector2i(winX, winY));
	if (!WinAPI::context)
	{
	    log("WIN -> Failed to create context");
		Rml::Shutdown();
		Backend::Shutdown();
		return -1;
	}

	Rml::Debugger::Initialise(WinAPI::context);

	GLFWmonitor* monitor = glfwGetPrimaryMonitor();
	const GLFWvidmode* mode = glfwGetVideoMode(monitor);
	GLFWwindow* window = glfwGetCurrentContext();

	if (monitor && mode && winCPos) {
        int monitorX, monitorY;
        glfwGetMonitorPos(monitor, &monitorX, &monitorY);

        int windowWidth, windowHeight;
        glfwGetWindowSize(window, &windowWidth, &windowHeight);
        glfwSetWindowPos(window,
                monitorX + (mode->width - winX) / 2,
                monitorY + (mode->height - winY) / 2);
	}

	Rml::LoadFontFace("assets/Inter-Regular.ttf");
	Rml::LoadFontFace("assets/Inter-Bold.ttf", false, Rml::Style::FontWeight::Bold);
	return 0;
}

int WinAPI::run() {
    auto frame_end = std::chrono::steady_clock::now();
	log("WIN -> Starting window loop");
	while (Backend::ProcessEvents(WinAPI::context, [](Rml::Context*, Rml::Input::KeyIdentifier key, int, float, bool) {
		if (key == Rml::Input::KI_F8)
			Rml::Debugger::SetVisible(!Rml::Debugger::IsVisible());
		return true;
	}, true))
	{
		std::this_thread::sleep_until(frame_end);
		frame_end = std::chrono::steady_clock::now() + std::chrono::microseconds(16667);

		WinAPI::context->Update();
		Backend::BeginFrame();
		WinAPI::context->Render();
		Backend::PresentFrame();
	}

	Rml::Shutdown();
	Backend::Shutdown();
	return 0;
}
