#pragma once
#include "FreeRTOS.h"
#include <deque>
#include <vector>
#include <cstring>
#include <mutex>
struct host_queue {unsigned capacity,item_size;std::deque<std::vector<unsigned char>> items;std::mutex mutex;host_queue(unsigned c,unsigned s):capacity(c),item_size(s){}};
using QueueHandle_t=host_queue*;
inline QueueHandle_t xQueueCreate(unsigned capacity,unsigned size){return new host_queue(capacity,size);}
inline BaseType_t xQueueSendFromISR(QueueHandle_t q,const void* item,BaseType_t*){std::lock_guard<std::mutex> guard(q->mutex);if(q->items.size()==q->capacity)return 0;const auto* bytes=static_cast<const unsigned char*>(item);q->items.emplace_back(bytes,bytes+q->item_size);return pdTRUE;}
inline BaseType_t xQueueSend(QueueHandle_t q,const void* item,TickType_t){return xQueueSendFromISR(q,item,nullptr);}
inline BaseType_t xQueueReceive(QueueHandle_t q,void* item,TickType_t){std::lock_guard<std::mutex> guard(q->mutex);if(q->items.empty())return 0;std::memcpy(item,q->items.front().data(),q->item_size);q->items.pop_front();return pdTRUE;}
inline unsigned uxQueueMessagesWaiting(QueueHandle_t q){std::lock_guard<std::mutex> guard(q->mutex);return q->items.size();}
inline BaseType_t xQueueReset(QueueHandle_t q){std::lock_guard<std::mutex> guard(q->mutex);q->items.clear();return pdPASS;}
inline void vQueueDelete(QueueHandle_t q){delete q;}
