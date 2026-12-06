#pragma once
#include <string>
#include <vector>
#include <cstdio>
using esp_event_base_t=const char*;
#define ESP_OK 0
#define MQTT_TRANSPORT_OVER_TCP 1
#define MQTT_EVENT_ANY -1
#define MQTT_EVENT_CONNECTED 1
#define MQTT_EVENT_DISCONNECTED 2
#define MQTT_EVENT_ERROR 3
#define MQTT_EVENT_DATA 4
struct Client{};using esp_mqtt_client_handle_t=Client*;
struct esp_mqtt_event_t {Client* client=nullptr;int current_data_offset=0,data_len=0,total_data_len=0,topic_len=0;bool retain=false;const char* topic=nullptr;const char* data=nullptr;};using esp_mqtt_event_handle_t=esp_mqtt_event_t*;
struct esp_mqtt_client_config_t {const char*host=nullptr,*client_id=nullptr,*username=nullptr,*password=nullptr,*lwt_topic=nullptr,*lwt_msg=nullptr;int port=0,transport=0,lwt_msg_len=0,lwt_qos=0,lwt_retain=0,keepalive=0,network_timeout_ms=0,reconnect_timeout_ms=0,buffer_size=0,task_stack=0;};
struct Published {std::string topic,payload;int qos,retain;};inline std::vector<Published> messages;inline std::vector<std::string> subscriptions;
inline Client*esp_mqtt_client_init(const esp_mqtt_client_config_t*){return new Client;}
inline int esp_mqtt_client_register_event(Client*,int,void(*)(void*,esp_event_base_t,int32_t,void*),void*){return ESP_OK;}
inline int esp_mqtt_client_start(Client*){return ESP_OK;}inline int esp_mqtt_client_stop(Client*){return ESP_OK;}inline int esp_mqtt_client_destroy(Client*c){delete c;return ESP_OK;}
inline int esp_mqtt_client_subscribe(Client*,const char*t,int){subscriptions.emplace_back(t);return 1;}
inline int esp_mqtt_client_enqueue(Client*,const char*t,const char*v,int n,int qos,int r,bool){messages.push_back({t,std::string(v,n),qos,r});return 1;}
inline int esp_mqtt_client_publish(Client*c,const char*t,const char*v,int n,int q,int r){return esp_mqtt_client_enqueue(c,t,v,n,q,r,true);}
