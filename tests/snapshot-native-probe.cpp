#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>
#include <QApplication>
#include <QMainWindow>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QFileInfo>
#include <QByteArray>
#include <QElapsedTimer>
#include <thread>
#include <atomic>
#include "snapshot-api.h"
OBS_DECLARE_MODULE()
static obs_source_t *source=nullptr;
static obs_sceneitem_t *item=nullptr;
static QString root,base;
static QByteArray uuid;
static urlsource_snapshot_v1_fn snapshot=nullptr;
static uint64_t firstSequence=0,firstAge=0;
static void check(const char *name,bool ok){blog(ok?LOG_INFO:LOG_ERROR,"SNAPPROBE %s=%d",name,ok);}
static QByteArray read(uint64_t *seq=nullptr,uint64_t *age=nullptr){
 if(!snapshot)return {};
 QByteArray buf(URLSOURCE_SNAPSHOT_MAX_BYTES+1,'\0');
 auto n=snapshot(uuid.constData(),buf.data(),buf.size(),seq,age);
 if(!n||n>size_t(buf.size()))return {};
 buf.resize(n-1);return buf;
}
static obs_data_t *settings(const QString &path,bool share,bool background=false){
 QJsonObject req{{"url",base+path},{"url_or_file","url"},{"method","GET"},{"body",""},{"inputs",QJsonArray{}},{"headers",QJsonObject{{"Authorization","fixture-secret"}}},{"output_type","JSON"},{"output_json_pointer","/value"},{"output_xpath",""},{"output_xquery",""},{"output_regex",""},{"output_regex_flags",""},{"output_regex_group","0"},{"fail_on_http_error",true}};
 if(path=="/snapshot-kv")req["output_type"]="Key-Value";
 auto *s=obs_data_create();
 obs_data_set_string(s,"request_data",QJsonDocument(req).toJson(QJsonDocument::Compact).constData());
 obs_data_set_string(s,"output_mapping_data","[]");
 obs_data_set_int(s,"update_timer",10000);
 obs_data_set_bool(s,"share_parsed_data",share);
 obs_data_set_bool(s,"run_while_not_visible",background);
 return s;
}
static void change(const QString &path,bool share,bool background=false){
 auto *s=settings(path,share,background);obs_source_update(source,s);obs_data_release(s);
}
static int requests(){
 QFile file(root+"/snapshot-requests");if(!file.open(QIODevice::ReadOnly))return 0;
 return file.readAll().count('\n');
}
static void probe(){
 root=QString::fromUtf8(qgetenv("URLSOURCE_TEST_ROOT"));QFile port(root+"/port");port.open(QIODevice::ReadOnly);
 base="http://127.0.0.1:"+QString::fromUtf8(port.readAll());
 auto *module=obs_get_module("obs-urlsource");
 snapshot=module?reinterpret_cast<urlsource_snapshot_v1_fn>(os_dlsym(obs_get_module_lib(module),"urlsource_snapshot_v1")):nullptr;
 check("symbol",bool(snapshot));
 if(!snapshot){static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();return;}
 auto *s=settings("/snapshot",false);
 source=obs_source_create("url_source","Snapshot provider",s,nullptr);obs_data_release(s);
 if(!source){check("source",false);static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();return;}
 uuid=obs_source_get_uuid(source);
 auto *scene=obs_frontend_get_current_scene();item=obs_scene_add(obs_scene_from_source(scene),source);obs_source_release(scene);
 auto *props=obs_source_properties(source);
 auto *sharing=obs_properties_get(props,"share_parsed_data");
 auto *actual=obs_source_get_settings(source);
 check("property_and_default",sharing&&obs_property_get_type(sharing)==OBS_PROPERTY_BOOL&&!obs_data_get_bool(actual,"share_parsed_data"));
 obs_data_release(actual);
 obs_properties_destroy(props);
 QTimer::singleShot(1200,qApp,[]{
  check("default_private",requests()==1&&read().isEmpty());
  change("/snapshot",true);
 });
 QTimer::singleShot(2600,qApp,[]{
  auto bytes=read(&firstSequence,&firstAge);
  auto v=QJsonDocument::fromJson(bytes).object();
  check("typed_selected_data",v.size()==3&&v.value("level").toDouble()==0.25&&v.value("enabled").isBool()&&v.value("enabled").toBool()&&v.value("label").toString()=="123"&&!bytes.contains("private")&&!bytes.contains("fixture-secret"));
  check("sequence_age",firstSequence==1&&firstAge<2000);
  char tiny[2]={'x','x'};uint64_t seq=0,age=0;
  auto need=snapshot(uuid.constData(),nullptr,0,&seq,&age);
  check("short_buffer",need==size_t(bytes.size()+1)&&snapshot(uuid.constData(),tiny,2,nullptr,nullptr)==need&&tiny[0]=='x'&&tiny[1]=='x'&&seq==firstSequence);
  auto calls=requests();
  std::atomic<bool> okay{true};
  std::thread consumerA([&]{for(int i=0;i<100;++i)if(read()!=bytes)okay=false;});
  std::thread consumerB([&]{for(int i=0;i<100;++i)if(read()!=bytes)okay=false;});
  consumerA.join();consumerB.join();
  check("two_consumers_no_requests",okay&&requests()==calls);
  obs_source_set_name(source,"Renamed provider");
  check("stable_uuid",uuid==obs_source_get_uuid(source)&&read()==bytes);
  uint64_t absentSeq=55,absentAge=55;
  check("unknown_uuid",!snapshot("aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa",nullptr,0,&absentSeq,&absentAge)&&absentSeq==0&&absentAge==0);
 });
 QTimer::singleShot(3100,qApp,[]{
  uint64_t seq=0,age=0;auto b=read(&seq,&age);
  check("freshness_increases",!b.isEmpty()&&seq==firstSequence&&age>=firstAge+200);
  change("/slow",true);
 });
 QTimer::singleShot(4000,qApp,[]{
  check("generation_invalidated",QFileInfo::exists(root+"/slow-started")&&read().isEmpty());
  change("/snapshot-next",true);
 });
 QTimer::singleShot(5400,qApp,[]{
  uint64_t seq=0;check("new_generation",read(&seq)=="42"&&seq==firstSequence+1);
  change("/snapshot-error",true);
 });
 QTimer::singleShot(6600,qApp,[]{
  check("failed_request_unavailable",read().isEmpty());
  change("/snapshot-big",true);
 });
 QTimer::singleShot(7800,qApp,[]{
  check("oversize_unavailable",read().isEmpty());
  change("/snapshot-next",true);
 });
 QTimer::singleShot(9100,qApp,[]{
  check("recovered",read()=="42");
  change("/snapshot-next",false);
 });
 QTimer::singleShot(10100,qApp,[]{
  check("opt_out_invalidates",read().isEmpty());
  change("/snapshot-next",true,true);
 });
 QTimer::singleShot(11400,qApp,[]{
  check("background_snapshot",read()=="42");
  obs_sceneitem_remove(item);item=nullptr;
 });
 QTimer::singleShot(12400,qApp,[]{
  check("background_still_available",read()=="42");
  change("/snapshot-kv",true,true);
 });
 QTimer::singleShot(13600,qApp,[]{
  auto values=QJsonDocument::fromJson(read()).object();
  check("key_value_http",values.size()==2&&values.value("level").toString()=="0.25"&&values.value("enabled").toString()=="true");
  obs_source_remove(source); // retain a ref to test removal, not just destruction
  check("removed_immediately_unavailable",read().isEmpty());
  obs_source_release(source);source=nullptr;
  static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
 });
}
static void frontend(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1600,qApp,probe);}
bool obs_module_load(void){obs_frontend_add_event_callback(frontend,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
