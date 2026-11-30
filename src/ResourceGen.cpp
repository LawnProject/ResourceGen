#include "CommandLine.h"
#include "GUI/ResourceApp.h"

int realMain(int argc, char** argv)
{
    if (argc > 1)
        return RunCommandLine(argc, argv);

    wxDISABLE_DEBUG_SUPPORT();
    new ResourceApp;
    return wxEntry(argc, argv);
}

#ifdef WIN32
int WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	if (AttachConsole(ATTACH_PARENT_PROCESS))
	{
		FILE* dummy;
		freopen_s(&dummy, "CONOUT$", "w", stdout);
		freopen_s(&dummy, "CONOUT$", "w", stderr);
		SetConsoleCP(CP_UTF8);
		SetConsoleOutputCP(CP_UTF8);
	}
	return realMain(__argc, __argv);
}
#endif

int main(int argc, char** argv)
{
	return realMain(argc, argv);
};
