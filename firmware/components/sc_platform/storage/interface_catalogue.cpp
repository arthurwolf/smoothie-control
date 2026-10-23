#include "sc_platform/storage.hpp"
#include <smoothie_control/core.hpp>
#include <smoothie_control/interface_settings.hpp>
#include <dirent.h>
#include <set>
#include <sys/stat.h>
namespace smoothie_control::platform {
namespace {
int catalogue_stat(const char* path,struct stat* result) {
#ifdef ESP_PLATFORM
    return stat(path,result);
#else
    return lstat(path,result);
#endif
}
}
Status RevisionStore::interfaces(std::vector<InterfaceInfo>& out) {
    out.clear();
    std::vector<std::string> names;
    std::set<std::string> folders;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if(state_!=StorageState::ready && state_!=StorageState::read_only)return {"storage_unavailable","SD not ready"};
        const auto path=mount_path_+"/interfaces";
        struct stat st{};
        if(catalogue_stat(path.c_str(),&st)!=0)return {"interface_directory_unavailable","Cannot read interfaces directory"};
        if(!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode))return {"interface_directory_invalid","Interfaces root must be a directory"};
        DIR* directory=opendir(path.c_str());
        if(!directory)return {"interface_directory_unavailable","Cannot read interfaces directory"};
        while(auto* entry=readdir(directory)) {
            std::string name=entry->d_name;
            if(name=="."||name=="..")continue;
            names.push_back(name);
            if(names.size()>256){closedir(directory);return {"interface_limit","At most 256 interface directory entries are supported"};}
            struct stat member{};
            if(catalogue_stat((path+"/"+name).c_str(),&member)==0 && S_ISDIR(member.st_mode) && !S_ISLNK(member.st_mode))folders.insert(name);
        }
        closedir(directory);
    }
    std::sort(names.begin(),names.end());
    std::map<std::string,size_t> folded_counts;
    for(auto name:names){for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');++folded_counts[name];}

    size_t candidates=0;
    for(const auto& name:names) {
        if(!folders.count(name))continue;
        if(folded_counts[name]!=1)continue;
        if(name.empty()||name.size()>48||name[0]<'a'||name[0]>'z'||
           !std::all_of(name.begin(),name.end(),[](char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-';}))continue;
        if(++candidates>64){out.clear();return {"interface_limit","At most 64 interface folders are supported"};}
        const auto revision="interface-"+name;
        std::vector<uint8_t> manifest_bytes;
        if(!read(revision,"package.yaml",manifest_read_ceiling_bytes,manifest_bytes).ok())continue;
        const auto manifest=decode_manifest(manifest_bytes,Limits{});
        if(!manifest.ok)continue;
        const auto member=std::find_if(manifest.value.files.begin(),manifest.value.files.end(),[](const auto& file){return file.path=="interface.yaml";});
        if(member==manifest.value.files.end())continue;
        FileInfo info;
        if(!inspect(revision,"interface.yaml",4096,true,info).ok()||info.bytes!=member->byte_length||info.sha256!=member->sha256)continue;
        const auto parsed=read_restricted_yaml(info.document,Limits{},"interface.yaml");
        if(!parsed.ok)continue;
        const auto* object=std::get_if<JsonValue::Object>(&parsed.value.data);
        if(!object||object->size()!=4)continue;
        auto text=[&](const char* key)->std::string {auto found=object->find(key);if(found==object->end())return {};const auto* value=std::get_if<std::string>(&found->second.data);return value?*value:std::string();};
        const auto title=text("title"),description=text("description");
        auto valid=[](const std::string& value,size_t maximum){return !value.empty()&&value.find_first_not_of(" \t\r\n")!=std::string::npos&&value.size()<=maximum&&std::none_of(value.begin(),value.end(),[](unsigned char c){return c<32||c==127;});};
        if(text("schema_version")!="0.1"||text("id")!=name||!valid(title,80)||!valid(description,240))continue;
        bool settings_valid=true;
        // Every per-size file of a logical screen must satisfy that screen's rule: each geometry needs its own Settings button and route home (per-size-screens-v0.1).
        for(const auto& logical:std::vector<std::string>{"settings.yaml",interface_selector_path,manifest.value.entry_screen}) {
            std::vector<std::string> files{logical};
            for(const auto& set:manifest.value.screens)if(set.logical==logical){files.clear();for(const auto& candidate:set.files)files.push_back(candidate.path);}
            for(const auto& path:files) {
                const auto record=std::find_if(manifest.value.files.begin(),manifest.value.files.end(),[&](const auto& file){return file.path==path;});
                FileInfo document;
                if(record==manifest.value.files.end()||!inspect(revision,path,262144,true,document).ok()||document.bytes!=record->byte_length||document.sha256!=record->sha256){settings_valid=false;break;}
                const auto screen=decode_screen(document.document,Limits{},path,&generated_component_registry());
                if(!screen.ok||(logical=="settings.yaml"&&!valid_interface_settings(screen.value))||(logical==manifest.value.entry_screen&&!valid_interface_route(screen.value,"settings.yaml"))){settings_valid=false;break;}
            }
            if(!settings_valid)break;
        }
        if(!settings_valid)continue;
        out.push_back({name,title,description,sha256_hex(manifest_bytes.data(),manifest_bytes.size())});
    }
    return {};
}

}
