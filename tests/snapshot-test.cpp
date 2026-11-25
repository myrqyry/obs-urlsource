#include "snapshot-payload.h"
#include "worker-state.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace urlsource;
int main(){
 WorkerState state;
 WorkerConfig config;config.request="a";
 state.configure(config);state.setActive(true);
 auto off=state.wait();
 assert(!state.publish(off,"123"));
 config.share=true;state.configure(config);
 auto epoch=state.wait();
 uint64_t sequence=42,age=42;
 assert(!state.snapshot(nullptr,0,&sequence,&age)&&sequence==0&&age==0);
 assert(state.publish(epoch,"123"));
 char small[2]={'x','x'};
 assert(state.snapshot(small,sizeof small,&sequence,&age)==4&&small[0]=='x'&&sequence==1);
 char buffer[32]={};
 assert(state.snapshot(buffer,sizeof buffer,&sequence,&age)==4&&std::string(buffer)=="123");
 assert(!state.publish(epoch,std::string(snapshotMaxBytes+1,'x')));
 assert(!state.snapshot(nullptr,0,nullptr,nullptr));
 assert(state.publish(epoch,"true"));
 assert(state.snapshot(buffer,sizeof buffer,&sequence,&age)==5&&sequence==2);
 state.configure(config);assert(state.snapshot(nullptr,0,nullptr,nullptr)==5);
 config.request="b";state.configure(config);assert(!state.snapshot(nullptr,0,nullptr,nullptr));
 assert(!state.publish(epoch,"false"));
 auto next=state.wait();assert(state.publish(next,"false"));
 state.setActive(false);assert(!state.snapshot(nullptr,0,nullptr,nullptr));
 config.background=true;state.configure(config);
 auto bg=state.wait();assert(state.publish(bg,"null"));
 state.setActive(true);state.setActive(false);assert(state.snapshot(nullptr,0,nullptr,nullptr)==5);
 state.stop();assert(!state.publish(bg,"123")&&!state.snapshot(nullptr,0,nullptr,nullptr));

 url_source_request_data req;request_data_handler_response res;
 req.output_type="JSON";req.output_json_pointer="/value";
 res.body_json=nlohmann::json::parse(R"({"value":0.25,"private":"not selected"})");
 res.body_parts_parsed={"0.25"};res.request_body="secret";res.headers={{"authorization","secret"}};
 assert(snapshotPayload(req,res)=="0.25");
 res.body_json["value"]=true;assert(snapshotPayload(req,res)=="true");
 res.body_json["value"]=nullptr;assert(snapshotPayload(req,res)=="null");
 res.body_json["value"]="123";assert(snapshotPayload(req,res)=="\"123\"");
 req.post_process_regex="x";res.body_parts_parsed={"changed"};assert(snapshotPayload(req,res)=="\"changed\"");
 req.post_process_regex="";req.output_json_path="$.value";assert(snapshotPayload(req,res)=="\"changed\"");
 res.body_parts_parsed={"a","b"};assert(snapshotPayload(req,res)==R"(["a","b"])");
 req.output_type="Key-Value";res.key_value_pairs={{"count","2"}};assert(snapshotPayload(req,res)==R"({"count":"2"})");
 req.output_type="Image (data)";assert(snapshotPayload(req,res).empty());
 req.output_type="Text";res.body_parts_parsed={std::string(snapshotMaxBytes+1,'x')};assert(snapshotPayload(req,res).empty());
 req.output_type="JSON";req.output_json_path="";req.output_json_pointer="/value";
 res.body_json["value"]=std::string(50000,'\n');assert(snapshotPayload(req,res).size()==100002);
 res.body_json["value"]=std::string(150000,'\n');assert(snapshotPayload(req,res).empty());
 std::cout<<"SNAPSHOT_TEST_PASS\n";
}
