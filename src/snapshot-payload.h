#pragma once
#include "snapshot-api.h"
#include "request-data.h"
#include <ostream>
#include <streambuf>
#include <stdexcept>

namespace urlsource {
constexpr size_t snapshotMaxBytes=URLSOURCE_SNAPSHOT_MAX_BYTES;

// nlohmann's ostream serializer writes incrementally. Refuse oversized
// output before allocating an arbitrarily large escaped JSON string.
class SnapshotBuffer final:public std::streambuf {
public:
    std::string data;
protected:
    std::streamsize xsputn(const char *p,std::streamsize n)override{
        if(n<0||static_cast<size_t>(n)>snapshotMaxBytes-data.size())
            throw std::length_error("snapshot too large");
        data.append(p,static_cast<size_t>(n));return n;
    }
    int_type overflow(int_type ch)override{
        if(traits_type::eq_int_type(ch,traits_type::eof()))return traits_type::not_eof(ch);
        if(data.size()==snapshotMaxBytes)throw std::length_error("snapshot too large");
        data.push_back(traits_type::to_char_type(ch));return ch;
    }
};
inline std::string boundedSnapshot(const nlohmann::json &value){
    SnapshotBuffer buffer;
    std::ostream out(&buffer);out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<value;
    return std::move(buffer.data);
}

// Export selected parsed data, not transport metadata or hidden fields.
inline std::string snapshotPayload(const url_source_request_data &req,
                                   const request_data_handler_response &res)
{
    if(res.status_code!=URL_SOURCE_REQUEST_SUCCESS||
       req.output_type=="Image (data)"||req.output_type=="Audio (data)")return {};
    try{
        std::string data;
        if(req.output_type=="JSON"&&req.output_json_path.empty()&&req.post_process_regex.empty()){
            if(!req.output_json_pointer.empty())
                data=boundedSnapshot(res.body_json.at(nlohmann::json::json_pointer(req.output_json_pointer)));
            else data=boundedSnapshot(res.body_json);
        }else if(req.output_type=="Key-Value"&&req.post_process_regex.empty()){
            data=boundedSnapshot(nlohmann::json(res.key_value_pairs));
        }else if(res.body_parts_parsed.size()==1){
            if(res.body_parts_parsed.front().size()>=snapshotMaxBytes)return {};
            data=boundedSnapshot(nlohmann::json(res.body_parts_parsed.front()));
        }else{
            size_t bytes=0;
            for(const auto &part:res.body_parts_parsed){
                if(part.size()>=snapshotMaxBytes-bytes)return {};
                bytes+=part.size()+1;
                if(bytes>=snapshotMaxBytes)return {};
            }
            data=boundedSnapshot(nlohmann::json(res.body_parts_parsed));
        }
        return data.size()<=snapshotMaxBytes?std::move(data):std::string{};
    }catch(const std::exception &){return {};}
}
}
