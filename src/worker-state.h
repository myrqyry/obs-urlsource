#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <cstring>
#include "snapshot-api.h"

namespace urlsource {
struct WorkerConfig {
    std::string request, mapping;
    uint32_t intervalMs=1000, renderWidth=640;
    bool background=false, image=false, captions=false, share=false;
    bool operator==(const WorkerConfig &o)const{
        return request==o.request&&mapping==o.mapping&&intervalMs==o.intervalMs&&
            renderWidth==o.renderWidth&&background==o.background&&image==o.image&&captions==o.captions&&share==o.share;
    }
};
struct WorkerEpoch {
    explicit WorkerEpoch(WorkerConfig value):config(std::move(value)){}
    const WorkerConfig config;
    std::atomic<bool> running{true};
};
// Configuration is immutable during requests; only the worker owns its
// mutable request/connection state. No OBS calls while holding this lock.
class WorkerState {
public:
    using Epoch=std::shared_ptr<WorkerEpoch>;
    void configure(WorkerConfig config){
        std::lock_guard<std::mutex> lock(mutex_);
        if(stopped_||config==config_)return;
        invalidate();config_=std::move(config);reconcile();cv_.notify_all();
    }
    void setActive(bool active){
        std::lock_guard<std::mutex> lock(mutex_);
        if(stopped_)return;
        active_=active;reconcile();cv_.notify_all();
    }
    Epoch wait(){
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock,[&]{return stopped_||epoch_;});
        return epoch_;
    }
    void delay(const Epoch &epoch,std::chrono::milliseconds time){
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait_for(lock,time,[&]{return stopped_||epoch_!=epoch;});
    }
    bool publish(const Epoch &epoch,std::string data){
        std::lock_guard<std::mutex> lock(mutex_);
        if(!epoch||epoch_!=epoch||!epoch->config.share||stopped_)return false;
        if(data.empty()||data.size()>URLSOURCE_SNAPSHOT_MAX_BYTES){
            snapshot_.clear();return false;
        }
        snapshot_=std::move(data);
        ++sequence_;
        published_=std::chrono::steady_clock::now();
        return true;
    }
    size_t snapshot(char *buffer,size_t capacity,uint64_t *sequence,uint64_t *ageMs){
        std::lock_guard<std::mutex> lock(mutex_);
        if(sequence)*sequence=0;
        if(ageMs)*ageMs=0;
        if(snapshot_.empty())return 0;
        const size_t required=snapshot_.size()+1;
        if(sequence)*sequence=sequence_;
        if(ageMs)*ageMs=static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-published_).count());
        if(buffer&&capacity>=required)std::memcpy(buffer,snapshot_.c_str(),required);
        return required;
    }
    void stop(){
        std::lock_guard<std::mutex> lock(mutex_);
        stopped_=true;invalidate();cv_.notify_all();
    }
private:
    void invalidate(){if(epoch_)epoch_->running=false;epoch_.reset();snapshot_.clear();}
    void reconcile(){
        if(active_||config_.background){
            if(!epoch_)epoch_=std::make_shared<WorkerEpoch>(config_);
        }else invalidate();
    }
    std::mutex mutex_;
    std::condition_variable cv_;
    WorkerConfig config_;
    Epoch epoch_;
    std::string snapshot_;
    uint64_t sequence_=0;
    std::chrono::steady_clock::time_point published_;
    bool active_=false,stopped_=false;
};
}
