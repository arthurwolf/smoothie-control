#pragma once
#include <esp_err.h>
#include <string>
#include <map>
#include <vector>
namespace network_double {
inline std::vector<std::string> calls;
inline std::map<std::string,esp_err_t> failures;
inline bool fail_interface=false;
inline std::string hostname;
inline esp_err_t call(const char* name){calls.push_back(name);auto f=failures.find(name);return f==failures.end()?ESP_OK:f->second;}
inline unsigned count(const std::string& name){unsigned n=0;for(const auto& c:calls)if(c==name)++n;return n;}
inline void reset(){calls.clear();failures.clear();fail_interface=false;hostname.clear();}
}
