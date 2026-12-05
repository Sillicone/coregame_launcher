#include <RmlUi/Core.h>

#include "core/log/log.h"
#include "core/ui/ui.h"
#include "core/window/winapi.h"

int main()
{
    const int winX = 1000;
    const int winY = 700;

    WinAPI winAPI;
    if (winAPI.createWin("GameRP Launcher", winX, winY, true) != 0)
        return 1;

    Ui ui; // must outlive run(): the data model points into it
    if (!ui.init(winAPI.getContext(), "assets/main.rml"))
        return 1;

    winAPI.run();
}
