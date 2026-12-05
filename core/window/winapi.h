#pragma once
#include <RmlUi/Core.h>

#include <map>
#include <string>

class WinAPI{
    public:
        int createWin(const char* winTl, int winX, int winY, bool winCPos);
        int run();
        Rml::Context* getContext() { return context; }

    private:
        Rml::Context* context = nullptr;};
