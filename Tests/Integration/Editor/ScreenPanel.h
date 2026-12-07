#pragma once
#include <filesystem>
class UI;
class SdlSimulator;
void CheckScreenPanel(UI& editor, SdlSimulator& simulator, const std::filesystem::path& outputDirectory);
