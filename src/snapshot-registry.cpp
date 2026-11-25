#include "snapshot-registry.h"
#include "worker-state.h"
#include <obs-module.h>
#include <unordered_map>
#include <mutex>

namespace {
std::mutex registryMutex;
std::unordered_map<std::string,urlsource::WorkerState*> registry;
}

void urlsource::registerSnapshot(const std::string &uuid,WorkerState *state)
{
    if(uuid.empty())return;
    std::lock_guard<std::mutex> lock(registryMutex);
    // Never replace another live source if a malformed scene duplicates a UUID.
    registry.emplace(uuid,state);
}
void urlsource::unregisterSnapshot(const std::string &uuid,WorkerState *state)
{
    std::lock_guard<std::mutex> lock(registryMutex);
    auto it=registry.find(uuid);
    if(it!=registry.end()&&it->second==state)registry.erase(it);
}
MODULE_EXPORT size_t urlsource_snapshot_v1(const char *uuid,char *buffer,size_t capacity,
                                           uint64_t *sequence,uint64_t *age_ms)
{
    if(sequence)*sequence=0;
    if(age_ms)*age_ms=0;
    if(!uuid)return 0;
    // UUIDs are 36 chars. Bound lookup key length for arbitrary callers.
    size_t len=0;
    while(len<37&&uuid[len])++len;
    if(len!=36)return 0;
    try{
        // Hold the registry lock until the copy completes so removal and
        // destruction cannot invalidate the WorkerState pointer.
        std::lock_guard<std::mutex> lock(registryMutex);
        const auto it=registry.find(std::string(uuid,len));
        return it==registry.end()?0:it->second->snapshot(buffer,capacity,sequence,age_ms);
    }catch(...){return 0;}
}
