#pragma once
#include <filesystem>
class UI;
class SdlSimulator;
void CheckSymbolWidgets(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory);
