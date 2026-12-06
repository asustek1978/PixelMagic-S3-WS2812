#pragma once
#include <deque>
#include <vector>
#include <cstring>
struct Q {size_t size,cap;std::deque<std::vector<char>> items;};using QueueHandle_t=Q*;
inline Q* xQueueCreate(size_t n,size_t s){return new Q{s,n,{}};}
inline int xQueueSend(Q*q,const void*p,int){if(q->items.size()>=q->cap)return 0;const char*c=(const char*)p;q->items.emplace_back(c,c+q->size);return 1;}
inline int xQueueReceive(Q*q,void*p,int){if(q->items.empty())return 0;memcpy(p,q->items.front().data(),q->size);q->items.pop_front();return 1;}
inline void xQueueReset(Q*q){q->items.clear();}
