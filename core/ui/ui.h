#pragma once
#include <RmlUi/Core.h>

#include <string>
#include <vector>

struct Server {
    std::string name, desc_ru, desc_en, version, fill; // fill = online/max as "62%" for the bar width
    int online, max;
};

// Launcher UI state bound to assets/main.rml (data model "launcher") and persisted in %APPDATA%\GameRPLauncher\settings.ini.
// Must be created before Rml::Shutdown() and outlive the context (RmlUi keeps pointers into it).
class Ui {
public:
    bool init(Rml::Context* ctx, const std::string& docPath);

private:
    std::string page = "home", theme = "dark", lang = "ru";
    int selected = 0;
    bool played = false;
    std::vector<Server> servers;

    void load();
    void save() const;
};
