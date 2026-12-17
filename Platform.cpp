#include "Platform.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#pragma comment(lib, "shell32.lib")
#else
#include <cstdlib>
#endif

void openUrl(const std::string& url)
{
#ifdef _WIN32
	ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
	std::system(("open \"" + url + "\"").c_str());
#else
	std::system(("xdg-open \"" + url + "\" &").c_str());
#endif
}
