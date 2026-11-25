#ifndef URL_SOURCE_DATA_H
#define URL_SOURCE_DATA_H

#include "request-data.h"
#include "mapping-data.h"

#include <obs-module.h>
#include <string>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <atomic>

#include "worker-state.h"

struct url_source_data {
    obs_source_t *source = nullptr;
    obs_source_frame frame{};
    std::string uuid;
    urlsource::WorkerState worker;
    std::thread curl_thread;
};

#endif
