#include "CCodeGenerator.h"
#include "MicroPythonCodeGenerator.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>

using json=nlohmann::json;
int main(int argc,char** argv)
{
    try {
        if(argc!=2)return 2;
        auto widget=[](int id,const char* type,json settings) {
            return json{{"oid",id},{"par",-1},{"base",json::object()},{type,std::move(settings)}};
        };
        const json decimal={{"numberType","float"},{"min",-2.5},{"max",10000000000.0},{"value",0.25}};
        json document={{"runtimeTarget","9.6"},{"canvas",{{"width",480},{"height",320}}},
            {"advancedKeyboard",{{"enabled",false},{"language","zh-CN"},{"trieId","missing-unused-model"}}},
            {"obj",json::array({widget(1,"numericTextBox",{{"min",-10},{"max",10},{"value",-2}}),
                widget(2,"numericTextBox",decimal),widget(3,"textarea",{{"text","Ordinary text"}}),widget(4,"numericTextBox",decimal)})},
            {"variables",json::array({
                {{"var",{{"name","count"},{"dataType",1},{"default",-2},{"history",2},
                    {"bindings",json::array({{{"oid",1},{"property","/numericTextBox/value"},{"direction","two-way"}}})}}}},
                {{"var",{{"name","fraction"},{"dataType",3},{"default",0.25},{"history",2},
                    {"bindings",json::array({{{"oid",2},{"property","/numericTextBox/value"},{"direction","two-way"}},
                        {{"oid",4},{"property","/numericTextBox/value"},{"direction","two-way"}}})}}}}})}};
        document["variables"][1]["var"]["persistentSetting"]={{"provider","esp-os"},{"store","default"},{"key","fraction"},{"type","double"},{"save","on-edit"}};
        CCodeGenerator generator;
        if(!generator.LoadProject(document) || !generator.ExportProject(argv[1]))throw std::runtime_error(generator.GetLastError());
        auto legacy=document;legacy.erase("advancedKeyboard");
        legacy["obj"].push_back(widget(0,"advancedKeyboard",{{"targetOid",3},{"autoFocus",false},{"trieId",""}}));
        if(!generator.LoadProject(legacy) || !generator.ExportProject((std::filesystem::path(argv[1])/"legacy").u8string()))throw std::runtime_error(generator.GetLastError());
        if(!generator.LoadProject(document))throw std::runtime_error(generator.GetLastError());
        for(const auto* target:{"9.5","9.3","9.2","9.1","8.3"}) {
            generator.SetTargetVersion(target);json summary;
            if(generator.Preflight(summary))throw std::runtime_error("Legacy target accepted Numeric Text Box");
        }
        // The native widget rejection remains visible without an unrelated
        // persistent-settings rejection taking precedence in MicroPython.
        document["variables"][1]["var"].erase("persistentSetting");
        MicroPythonCodeGenerator python;json summary;
        if(!python.LoadProject(document) || python.Preflight(summary) || python.GetLastError().find("Numeric Text Box")==std::string::npos)
            throw std::runtime_error("MicroPython must explain the required native extension");
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
