#pragma once
#include <filesystem>
class UI;
class SdlSimulator;
void CheckThemePersistence(UI& editor,SdlSimulator& simulator,const std::filesystem::path& outputDirectory,const std::filesystem::path& project={});
