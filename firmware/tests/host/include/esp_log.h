#pragma once
#include <cstdio>
#define ESP_LOGI(tag, format, ...) do {std::printf("%s: " format "\n",tag,##__VA_ARGS__);} while(false)

#define ESP_LOGW(tag, format, ...) do {std::fprintf(stderr,"%s: " format "\n",tag,##__VA_ARGS__);} while(false)
#define ESP_LOGE(tag, format, ...) do {std::fprintf(stderr,"%s: " format "\n",tag,##__VA_ARGS__);} while(false)
#define ESP_LOGD(tag, format, ...) do {(void)(tag);} while(false)
