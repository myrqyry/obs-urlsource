#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
OBS_DECLARE_MODULE()
static obs_source_t *source=nullptr;
static obs_sceneitem_t *item=nullptr;
static QString root;
static QString base;
static obs_source_t *make(const QString &name,const QString &path,const QString &out){
 QJsonObject request{{"url",base+path},{"method","GET"},{"url_or_file","url"},{"body",""},{"inputs",QJsonArray{}},{"headers",QJsonObject{}},{"output_type","JSON"},{"output_json_pointer","/value"},{"output_xpath",""},{"output_xquery",""},{"output_regex",""},{"output_regex_flags",""},{"output_regex_group","0"},{"fail_on_http_error",true}};
 QJsonArray mapping{QJsonObject{{"name","value"},{"output_source","File output"},{"file_path",root+"/"+out},{"template_string",""}}};
 auto *s=obs_data_create();
 obs_data_set_string(s,"request_data",QJsonDocument(request).toJson(QJsonDocument::Compact).constData());
 obs_data_set_string(s,"output_mapping_data",QJsonDocument(mapping).toJson(QJsonDocument::Compact).constData());
 obs_data_set_int(s,"update_timer",10000);
 auto *result=obs_source_create("url_source",name.toUtf8().constData(),s,nullptr);
 obs_data_release(s);return result;
}
static bool add(obs_source_t *src){
 auto *scene=obs_frontend_get_current_scene();
 if(!scene||!src){if(scene)obs_source_release(scene);return false;}
 item=obs_scene_add(obs_scene_from_source(scene),src);
 obs_source_release(scene);return item;
}
static void remove(){
 if(item){obs_sceneitem_remove(item);item=nullptr;}
 if(source){obs_source_remove(source);obs_source_release(source);source=nullptr;}
}
static void probe(){
 root=QString::fromUtf8(qgetenv("URLSOURCE_TEST_ROOT"));QFile port(root+"/port");port.open(QIODevice::ReadOnly);base="http://127.0.0.1:"+QString::fromUtf8(port.readAll());
 source=make("URL source loopback","/ok","mapped.txt");
 blog(LOG_INFO,"URLPROBE source created=%d added=%d",bool(source),add(source));
 QTimer::singleShot(1800,qApp,[]{
  QFile out(root+"/mapped.txt");bool ok=out.open(QIODevice::ReadOnly)&&out.readAll()=="verified data";
  blog(LOG_INFO,"URLPROBE mapped JSON=%d",ok);
  remove();source=make("URL source slow","/slow","slow.txt");
  blog(LOG_INFO,"URLPROBE slow added=%d",add(source));
 });
 QTimer::singleShot(3600,qApp,[]{
  blog(LOG_INFO,"URLPROBE slow request started=%d",QFileInfo::exists(root+"/slow-started"));
  QElapsedTimer time;time.start();remove();
  blog(LOG_INFO,"URLPROBE removal ms=%lld",(long long)time.elapsed());
 });
 QTimer::singleShot(5300,qApp,[]{
  blog(LOG_INFO,"URLPROBE cancelled output absent=%d",!QFileInfo::exists(root+"/slow.txt"));
  static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
 });
}
static void frontend(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1600,qApp,probe);}
bool obs_module_load(void){obs_frontend_add_event_callback(frontend,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
