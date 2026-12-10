#pragma once
#include <filesystem>
class UI;
class SdlSimulator;
void CheckWidgetSuiteEditor(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory);
