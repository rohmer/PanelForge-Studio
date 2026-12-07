#pragma once
#include <filesystem>
class UI;
class SdlSimulator;
void CheckFontPickerEditor(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory);
