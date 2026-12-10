#include "CCodeGenerator.h"
#include "MicroPythonCodeGenerator.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
int main(int argc,char** argv)
{
    try {
        if(argc!=3)return 2;
        nlohmann::json document;std::ifstream(argv[1])>>document;
        CCodeGenerator generator;
        if(!generator.LoadProject(document)||!generator.ExportProject(argv[2]))throw std::runtime_error(generator.GetLastError());
        for(const auto& widget:document.at("obj")) {
            auto single=document;single["obj"]=nlohmann::json::array({widget});single["variables"]=nlohmann::json::array();
            for(const auto* version:{"9.5","9.3","9.2","9.1","8.3"}) {
                generator.SetTargetVersion(version);nlohmann::json summary;
                if(!generator.LoadProject(single)||generator.Preflight(summary))throw std::runtime_error("Unsupported older target accepted a native suite widget");
            }
            MicroPythonCodeGenerator python;nlohmann::json summary;
            if(!python.LoadProject(single)||python.Preflight(summary)||python.GetLastError().find("native") == std::string::npos)
                throw std::runtime_error("MicroPython must explain the required native extension");
        }
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
