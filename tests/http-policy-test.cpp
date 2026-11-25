#include "http-policy.h"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
int main(int argc,char **argv){
 assert(argc==3);
 curl_global_init(CURL_GLOBAL_DEFAULT);
 std::string text;
 std::vector<unsigned char> binary;
 char bytes[]="test";
 assert(urlsource::appendBounded(text,bytes,1,4,4)==4&&text=="test");
 assert(urlsource::appendBounded(text,bytes,1,1,4)==0&&text=="test");
 assert(urlsource::appendBounded(binary,bytes,SIZE_MAX,2,4)==0&&binary.empty());
 assert(urlsource::appendBounded(binary,bytes,1,4,4)==4&&binary.size()==4);
 std::atomic<bool> running{true};
 auto fetch=[&](const std::string &url,bool cancel){
  auto *curl=curl_easy_init();assert(curl);
  urlsource::applyHttpPolicy(curl,&running,1000L,2000L);
  curl_easy_setopt(curl,CURLOPT_URL,url.c_str());
  std::string data;
  curl_easy_setopt(curl,CURLOPT_WRITEDATA,&data);
  curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,+[](char *p,size_t s,size_t n,void *d)->size_t{
   return urlsource::appendBounded(*static_cast<std::string*>(d),p,s,n,1024);
  });
  running=!cancel;
  auto result=curl_easy_perform(curl);
  curl_easy_cleanup(curl);return result;
 };
 assert(fetch(std::string(argv[1])+"/ok",false)==CURLE_OK);
 assert(fetch(std::string(argv[1])+"/large",false)==CURLE_WRITE_ERROR);
 assert(fetch(std::string(argv[1])+"/slow",false)==CURLE_OPERATION_TIMEDOUT);
 assert(fetch(std::string(argv[1])+"/slow",true)==CURLE_ABORTED_BY_CALLBACK);
 assert(fetch("file:///etc/hostname",false)==CURLE_UNSUPPORTED_PROTOCOL);
 assert(fetch(argv[2],false)==CURLE_PEER_FAILED_VERIFICATION);
 curl_global_cleanup();
 std::cout<<"HTTP_POLICY_PASS\n";
}
