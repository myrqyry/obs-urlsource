#include "worker-state.h"
#include <cassert>
#include <future>
#include <iostream>
using namespace std::chrono_literals;
using namespace urlsource;
int main(){
 WorkerState state;
 WorkerConfig a;a.request="a";a.mapping="mapping-a";
 state.configure(a);
 auto idle=std::async(std::launch::async,[&]{return state.wait();});
 assert(idle.wait_for(30ms)==std::future_status::timeout);
 state.setActive(true);
 auto first=idle.get();assert(first&&first->running&&first->config.request=="a");
 state.configure(a);
 assert(first->running&&state.wait()==first);
 WorkerConfig b=a;b.request="b";b.mapping="mapping-b";
 auto wake=std::async(std::launch::async,[&]{state.delay(first,10s);});
 state.configure(b);assert(!first->running);
 assert(wake.wait_for(100ms)==std::future_status::ready);
 auto second=state.wait();assert(second!=first&&second->config.mapping=="mapping-b"&&second->running);
 state.setActive(false);assert(!second->running);
 auto waiting=std::async(std::launch::async,[&]{return state.wait();});
 assert(waiting.wait_for(30ms)==std::future_status::timeout);
 b.background=true;state.configure(b);
 auto background=waiting.get();assert(background&&background->running);
 state.setActive(true);state.setActive(false);assert(background->running);
 state.stop();assert(!background->running&&!state.wait());
 std::cout<<"WORKER_STATE_PASS\n";
}
