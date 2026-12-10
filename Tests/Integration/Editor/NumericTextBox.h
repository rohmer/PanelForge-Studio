#pragma once
#include <filesystem>
class UI;
class SdlSimulator;
void CheckNumericTextBoxEditor(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory);
