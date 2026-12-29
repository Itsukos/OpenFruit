#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <windows.h>
// Opens the layout editor, until its window closes. what and png are for tests: see editor.cpp.
int edit_layout(HINSTANCE self, const std::filesystem::path &layout, const std::string &name, int show, const std::vector<std::wstring> &what, const std::wstring &png);
