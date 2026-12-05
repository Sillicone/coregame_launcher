#include "ui.h"
#include "../log/log.h"

#include <windows.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <unordered_map>

namespace {
struct Tr { const char* ru; const char* en; };

const std::unordered_map<std::string, Tr> kText = {
    {"nav_home",       {"Главная", "Home"}},
    {"nav_servers",    {"Серверы", "Servers"}},
    {"nav_forum",      {"Форум", "Forum"}},
    {"nav_support",    {"Поддержка", "Support"}},
    {"nav_settings",   {"Настройки", "Settings"}},
    {"selected_server",{"Выбранный сервер", "Selected server"}},
    {"play",           {"Играть", "Play"}},
    {"change_server",  {"Сменить сервер", "Change server"}},
    {"players",        {"игроков", "players"}},
    {"players_online", {"Игроков онлайн", "Players online"}},
    {"version",        {"Версия", "Version"}},
    {"status",         {"Статус", "Status"}},
    {"st_online",      {"Онлайн", "Online"}},
    {"selected_badge", {"Выбран", "Selected"}},
    {"quick",          {"Быстрый выбор сервера", "Quick server switch"}},
    {"servers_sub",    {"Выберите сервер, на котором хотите играть", "Pick the server you want to play on"}},
    {"soon",           {"Скоро здесь появится", "Coming soon"}},
    {"forum_text",     {"Раздел форума появится в одном из ближайших обновлений.", "The forum will arrive in an upcoming update."}},
    {"support_text",   {"Раздел поддержки появится в одном из ближайших обновлений.", "The support section will arrive in an upcoming update."}},
    {"theme",          {"Тема оформления", "Theme"}},
    {"theme_hint",     {"Применяется сразу и запоминается", "Applied instantly and remembered"}},
    {"theme_dark",     {"Тёмная", "Dark"}},
    {"theme_light",    {"Светлая", "Light"}},
    {"language",       {"Язык", "Language"}},
    {"language_hint",  {"Язык интерфейса лаунчера", "Launcher interface language"}},
    {"play_stub",      {"Запуск игры ещё не подключён.", "Game launch is not connected yet."}},
};

// settings live in %APPDATA% because the exe folder may be read-only (Program Files)
std::filesystem::path settingsPath() {
    char buf[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("APPDATA", buf, MAX_PATH);
    std::filesystem::path dir = (n > 0 && n < MAX_PATH) ? buf : ".";
    return dir / "GameRPLauncher" / "settings.ini";
}

// RCSS text-transform only handles ASCII, so Cyrillic caps are done here
std::string upper(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    if (n <= 1) return s;
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
    CharUpperW(w.data());
    std::string o(WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, o.data(), (int)o.size(), nullptr, nullptr);
    o.resize(o.size() - 1); // drop the terminating NUL
    return o;
}

bool oneOf(const std::string& v, std::initializer_list<const char*> allowed) {
    for (auto a : allowed) if (v == a) return true;
    return false;
}
} // namespace

void Ui::load() {
    std::ifstream in(settingsPath());
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        // the file is user-editable: ignore anything that is not a known value
        if (k == "theme" && oneOf(v, {"dark", "light"})) theme = v;
        else if (k == "lang" && oneOf(v, {"ru", "en"})) lang = v;
        else if (k == "server") {
            char* end = nullptr;
            long i = strtol(v.c_str(), &end, 10);
            if (end != v.c_str() && i >= 0 && i < (long)servers.size()) selected = (int)i;
        }
    }
}

void Ui::save() const {
    auto p = settingsPath();
    std::error_code ec;
    std::filesystem::create_directories(p.parent_path(), ec);
    std::ofstream out(p, std::ios::trunc);
    out << "theme=" << theme << "\nlang=" << lang << "\nserver=" << selected << "\n";
    if (!out) log("UI -> Cannot save settings to " + p.string());
}

bool Ui::init(Rml::Context* ctx, const std::string& docPath) {
    // placeholder data until the real server list exists
    servers = {
        {"RP Main",     "Основной сервер с живым сообществом", "Main server with an active community", "1.0.0", "", 128, 200},
        {"RP Hardcore", "Строгие правила и жёсткая экономика", "Strict rules and a harsh economy",      "1.0.0", "", 64, 100},
        {"RP Test",     "Тестовый сервер для новых функций",   "Test server for upcoming features",     "1.1.0-beta", "", 12, 50},
    };
    for (auto& s : servers) s.fill = std::to_string(s.online * 100 / s.max) + "%";

    load(); // after servers exist, so the saved server index can be range-checked

    Rml::DataModelConstructor m = ctx->CreateDataModel("launcher");
    if (!m) return false;

    // {{ lang | tr('key') }}: depends on `lang`, so every label re-renders when the language changes
    m.RegisterTransformFunc("tr", [](const Rml::VariantList& a) -> Rml::Variant {
        if (a.size() < 2) return Rml::Variant();
        auto it = kText.find(a[1].Get<Rml::String>());
        if (it == kText.end()) return a[1]; // missing key shows up as its own name
        return Rml::Variant(Rml::String(a[0].Get<Rml::String>() == "en" ? it->second.en : it->second.ru));
    });

    // same as tr, but UPPERCASE (nav, buttons, headings)
    m.RegisterTransformFunc("tru", [](const Rml::VariantList& a) -> Rml::Variant {
        if (a.size() < 2) return Rml::Variant();
        auto it = kText.find(a[1].Get<Rml::String>());
        if (it == kText.end()) return a[1];
        return Rml::Variant(Rml::String(upper(a[0].Get<Rml::String>() == "en" ? it->second.en : it->second.ru)));
    });

    if (auto s = m.RegisterStruct<Server>()) {
        s.RegisterMember("name", &Server::name);
        s.RegisterMember("desc_ru", &Server::desc_ru);
        s.RegisterMember("desc_en", &Server::desc_en);
        s.RegisterMember("version", &Server::version);
        s.RegisterMember("fill", &Server::fill);
        s.RegisterMember("online", &Server::online);
        s.RegisterMember("max", &Server::max);
    }
    m.RegisterArray<std::vector<Server>>();

    m.Bind("servers", &servers);
    m.Bind("page", &page);
    m.Bind("theme", &theme);
    m.Bind("lang", &lang);
    m.Bind("selected", &selected);
    m.Bind("played", &played);

    // currently selected server, for the home page
    m.BindFunc("sel_name",    [this](Rml::Variant& v) { v = servers[selected].name; });
    m.BindFunc("sel_desc",    [this](Rml::Variant& v) { v = lang == "en" ? servers[selected].desc_en : servers[selected].desc_ru; });
    m.BindFunc("sel_version", [this](Rml::Variant& v) { v = servers[selected].version; });
    m.BindFunc("sel_fill",    [this](Rml::Variant& v) { v = servers[selected].fill; });
    m.BindFunc("sel_online",  [this](Rml::Variant& v) { v = servers[selected].online; });
    m.BindFunc("sel_max",     [this](Rml::Variant& v) { v = servers[selected].max; });

    using H = Rml::DataModelHandle;
    using E = Rml::Event;
    using A = Rml::VariantList;

    m.BindEventCallback("setPage", [this](H h, E&, const A& a) {
        if (a.empty()) return;
        auto v = a[0].Get<Rml::String>();
        if (!oneOf(v, {"home", "servers", "forum", "support", "settings"})) return;
        page = v;
        h.DirtyVariable("page");
    });
    m.BindEventCallback("setTheme", [this](H h, E&, const A& a) {
        if (a.empty()) return;
        auto v = a[0].Get<Rml::String>();
        if (!oneOf(v, {"dark", "light"})) return;
        theme = v;
        h.DirtyVariable("theme");
        save();
    });
    m.BindEventCallback("setLang", [this](H h, E&, const A& a) {
        if (a.empty()) return;
        auto v = a[0].Get<Rml::String>();
        if (!oneOf(v, {"ru", "en"})) return;
        lang = v;
        h.DirtyVariable("lang");
        h.DirtyVariable("sel_desc"); // reads `lang` inside a function, RmlUi can't see that dependency
        save();
    });
    m.BindEventCallback("selectServer", [this](H h, E&, const A& a) {
        if (a.empty()) return;
        int i = a[0].Get<int>(-1);
        if (i < 0 || i >= (int)servers.size()) return;
        selected = i;
        played = false;
        for (auto n : {"selected", "played", "sel_name", "sel_desc", "sel_version", "sel_fill", "sel_online", "sel_max"})
            h.DirtyVariable(n);
        save();
    });
    m.BindEventCallback("play", [this](H h, E&, const A&) {
        log("UI -> Startup game client with connection to server " + servers[selected].name);
        played = true; // game launch is not implemented yet, the page shows a notice
        h.DirtyVariable("played");
    });

    Rml::ElementDocument* doc = ctx->LoadDocument(docPath);
    if (!doc) {
        log("UI -> Failed to load " + docPath);
        return false;
    }
    doc->Show();
    return true;
}
