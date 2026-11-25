#pragma once
#include <curl/curl.h>
#include <atomic>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
namespace urlsource {
constexpr size_t maxResponseBytes=32u*1024u*1024u;
template<class Container>
size_t appendBounded(Container &out,const void *data,size_t size,size_t count,size_t limit=maxResponseBytes){
    if(out.size()>limit || (size && count>(limit-out.size())/size))return 0;
    const size_t bytes=size*count;
    if(!bytes)return 0;
    const auto *p=static_cast<const typename Container::value_type*>(data);
    try{out.insert(out.end(),p,p+bytes);}catch(...){return 0;}
    return bytes;
}
inline int cancelTransfer(void *state,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
    return state&&!static_cast<const std::atomic<bool>*>(state)->load()?1:0;
}
inline void applyHttpPolicy(CURL *curl,const std::atomic<bool> *running=nullptr,long connectMs=5000,long timeoutMs=30000){
    curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT_MS,connectMs);
    curl_easy_setopt(curl,CURLOPT_TIMEOUT_MS,timeoutMs);
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
#if LIBCURL_VERSION_NUM >= 0x075500
    curl_easy_setopt(curl,CURLOPT_PROTOCOLS_STR,"http,https");
#else
    curl_easy_setopt(curl,CURLOPT_PROTOCOLS,long(CURLPROTO_HTTP|CURLPROTO_HTTPS));
#endif
    curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,0L);
    if(running){
        curl_easy_setopt(curl,CURLOPT_NOPROGRESS,0L);
        curl_easy_setopt(curl,CURLOPT_XFERINFOFUNCTION,cancelTransfer);
        curl_easy_setopt(curl,CURLOPT_XFERINFODATA,running);
    }
}
}
