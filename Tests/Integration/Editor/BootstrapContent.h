#pragma once
#include <filesystem>
class UI;
class SdlSimulator;
void CheckBootstrapContent(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory);
