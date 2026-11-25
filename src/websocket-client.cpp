#define ASIO_STANDALONE
#define _WEBSOCKETPP_CPP11_TYPE_TRAITS_
#define _WEBSOCKETPP_CPP11_RANDOM_DEVICE_

#include <websocketpp/config/asio_no_tls_client.hpp>
#include <websocketpp/client.hpp>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <stdexcept>
#include <inja/inja.hpp>
#include "websocket-client.h"
#include "http-policy.h"

using ws_client=websocketpp::client<websocketpp::config::asio_client>;
using namespace std::chrono_literals;
static bool running(const std::atomic<bool> *token){return !token||token->load();}

struct WebSocketClientWrapper {
    ws_client client;
    websocketpp::connection_hdl connection;
    std::thread io;
    std::mutex mutex;
    std::condition_variable cv;
    bool connected=false, ended=false, received=false;
    std::string message;

    WebSocketClientWrapper(){
        client.clear_access_channels(websocketpp::log::alevel::all);
        client.clear_error_channels(websocketpp::log::elevel::all);
        client.set_max_message_size(urlsource::maxResponseBytes);
        client.init_asio();
        client.start_perpetual();
        client.set_open_handler([this](auto hdl){
            std::lock_guard<std::mutex> lock(mutex);
            connection=hdl;connected=true;cv.notify_all();
        });
        auto finish=[this](auto){
            std::lock_guard<std::mutex> lock(mutex);
            connected=false;ended=true;cv.notify_all();
        };
        client.set_close_handler(finish);
        client.set_fail_handler(finish);
        client.set_message_handler([this](auto,auto msg){
            std::lock_guard<std::mutex> lock(mutex);
            message=msg->get_payload();received=true;cv.notify_all();
        });
        io=std::thread([this]{
            try{client.run();}catch(...){}
            std::lock_guard<std::mutex> lock(mutex);
            ended=true;connected=false;cv.notify_all();
        });
    }
    ~WebSocketClientWrapper(){
        // Stop the Asio loop even if a peer never completes the close handshake.
        // No callbacks can outlive the wrapper after joining.
        client.stop_perpetual();
        client.stop();
        if(io.joinable())io.join();
    }
    template<class Predicate>
    bool wait(std::unique_lock<std::mutex> &lock,const std::atomic<bool> *token,Predicate pred){
        const auto deadline=std::chrono::steady_clock::now()+5s;
        while(running(token)&&!ended&&!pred()){
            const auto now=std::chrono::steady_clock::now();
            if(now>=deadline)break;
            cv.wait_until(lock,std::min(deadline,now+50ms));
        }
        return running(token)&&pred();
    }
    bool connect(const std::string &uri,const std::atomic<bool> *token){
        if(uri.rfind("ws://",0)!=0||!running(token))return false;
        websocketpp::lib::error_code ec;
        auto con=client.get_connection(uri,ec);
        if(ec)return false;
        client.connect(con);
        std::unique_lock<std::mutex> lock(mutex);
        return wait(lock,token,[&]{return connected;});
    }
    bool alive(){
        std::lock_guard<std::mutex> lock(mutex);
        return connected&&!ended;
    }
    bool exchange(const std::string &out,std::string &in,const std::atomic<bool> *token){
        websocketpp::connection_hdl hdl;
        {
            std::lock_guard<std::mutex> lock(mutex);
            if(!connected||ended||!running(token))return false;
            hdl=connection;
            received=false;message.clear();
        }
        websocketpp::lib::error_code ec;
        client.send(hdl,out,websocketpp::frame::opcode::text,ec);
        if(ec)return false;
        std::unique_lock<std::mutex> lock(mutex);
        if(!wait(lock,token,[&]{return received;}))return false;
        in=std::move(message);received=false;return true;
    }
};

request_data_handler_response websocket_request_handler(url_source_request_data *request,const std::atomic<bool> *token)
{
    request_data_handler_response response;
    try{
        if(!running(token))throw std::runtime_error("WebSocket request cancelled");
        nlohmann::json json;
        inja::Environment env;
        prepare_inja_env(&env,request,response,json);
        if(response.status_code!=URL_SOURCE_REQUEST_SUCCESS)return response;
        auto message=env.render(request->body,json);
        if(!request->ws_client_wrapper||!request->ws_client_wrapper->alive()){
            request->ws_client_wrapper.reset();
            request->ws_client_wrapper=std::make_shared<WebSocketClientWrapper>();
            if(!request->ws_client_wrapper->connect(request->url,token))
                throw std::runtime_error("WebSocket connection failed or cancelled (ws:// only)");
        }
        if(!request->ws_client_wrapper->exchange(message,response.body,token))
            throw std::runtime_error("WebSocket response failed, timed out or cancelled");
    }catch(...){
        request->ws_client_wrapper.reset();
        response.status_code=URL_SOURCE_REQUEST_STANDARD_ERROR_CODE;
        response.error_message="WebSocket request failed or cancelled";
    }
    return response;
}
