#include "url-source-thread.h"
#include "url-source-callbacks.h"
#include "plugin-support.h"
#include "snapshot-payload.h"
#include <chrono>

void curl_loop(url_source_data *usd)
{
    using namespace std::chrono;
    while(auto epoch=usd->worker.wait()){
        auto request=unserialize_request_data(epoch->config.request);
        request.source_name=obs_source_get_name(usd->source);
        auto mappings=deserialize_output_mapping_data(epoch->config.mapping);
        while(epoch->running){
            const auto start=steady_clock::now();
            try {
                auto response=request_data_handler(&request,&epoch->running);
                if(!epoch->running)break;
                if(response.status_code==URL_SOURCE_REQUEST_SUCCESS){
                    if(epoch->config.share)usd->worker.publish(epoch,urlsource::snapshotPayload(request,response));
                    if(response.body_parts_parsed.empty())response.body_parts_parsed.push_back(response.body);
                    output_with_mapping(response,usd,request,mappings,epoch);
                }else if(response.status_code!=URL_SOURCE_REQUEST_BENIGN_ERROR_CODE){
                    usd->worker.publish(epoch,{});
                    obs_log(LOG_INFO,"URL Source request failed (status %d)",response.status_code);
                }
            }catch(const std::exception &){
                usd->worker.publish(epoch,{});
                obs_log(LOG_WARNING,"URL Source request or mapping failed");
            }
            const auto remaining=milliseconds(epoch->config.intervalMs)-
                duration_cast<milliseconds>(steady_clock::now()-start);
            // Avoid a tight loop after a slow failure or very short interval.
            usd->worker.delay(epoch,std::max(milliseconds(10),remaining));
        }
        // Request runtime, including the WebSocket session, is destroyed
        // before the next generation or the idle wait.
    }
}

void stop_and_join_curl_thread(url_source_data *usd)
{
    usd->worker.stop();
    if(usd->curl_thread.joinable())usd->curl_thread.join();
}
