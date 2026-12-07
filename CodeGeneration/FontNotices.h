#pragma once
#include "../3rdParty/JSON/json.hpp"
#include <stdexcept>
#include <string>
#include <utility>

namespace CGeneration {
// Escape UTF-8 bytes rather than replacing them: distinct project font IDs
// remain distinct filenames even on case-insensitive filesystems, and no ID
// can introduce a directory or suffix.
inline std::string FontNoticeFileId(const std::string& id)
{
    constexpr char hex[]="0123456789ABCDEF";
    std::string result;
    for(unsigned char value:id) {
        if((value>='a'&&value<='z')||(value>='0'&&value<='9')||
           value=='-'||value=='_') result+=char(value);
        else {result+='~';result+=hex[value>>4];result+=hex[value&15];}
    }
    if(result.empty())throw std::invalid_argument("Font license has no project font ID");
    return result;
}

// The caller supplies the materialized device project after unused fonts have
// been pruned. Keep complete upstream notices beside exported sources rather
// than copying the editor's entire desktop font catalog into every project.
template<class Files> inline void AddFontNotices(Files& files,const nlohmann::json& project)
{
    const auto fonts=project.find("fonts");
    if(fonts==project.end())return;
    if(!fonts->is_array())throw std::invalid_argument("Project fonts must be an array");
    for(const auto& record:*fonts) {
        const auto& font=record.at("font");
        const auto licenses=font.find("licenses");
        if(licenses==font.end())continue;
        if(!licenses->is_array())throw std::invalid_argument("Font licenses must be an array");
        if(licenses->empty())continue;
        const auto id=record.at("id").get<std::string>();
        std::string notice="Font license notices for "+record.value("name",id)+"\n\n";
        for(const auto& license:*licenses) {
            if(!license.is_object()||!license.contains("text")||!license.at("text").is_string()||
               license.at("text").get_ref<const std::string&>().empty())
                throw std::invalid_argument("Font license must include its complete text");
            const auto append=[&](const char* field,const char* label) {
                const auto value=license.value(field,std::string{});
                if(!value.empty())notice+=std::string(label)+value+"\n";
            };
            append("family","Family: ");
            append("source","Source: ");
            append("license","License: ");
            notice+='\n';
            notice+=license.at("text").get_ref<const std::string&>();
            if(notice.back()!='\n')notice+='\n';
            notice+='\n';
        }
        files["font-licenses/"+FontNoticeFileId(id)+"-LICENSE.txt"]=std::move(notice);
    }
}
}
