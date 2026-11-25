#include <obs-module.h>
#include <obs-frontend-api.h>
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QPushButton>
#include <QLabel>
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
static QString base,wsBase;
static obs_data_t *settings(const QString &url,const QString &method,const QString &body,const QString &out){
 QJsonObject request{{"url",url},{"method",method},{"url_or_file","url"},{"body",body},{"inputs",QJsonArray{}},{"headers",QJsonObject{}},{"output_type","JSON"},{"output_json_pointer","/value"},{"output_xpath",""},{"output_xquery",""},{"output_regex",""},{"output_regex_flags",""},{"output_regex_group","0"},{"fail_on_http_error",true}};
 QJsonArray mapping{QJsonObject{{"name","value"},{"output_source","File output"},{"file_path",root+"/"+out},{"template_string",""}}};
 auto *s=obs_data_create();
 obs_data_set_string(s,"request_data",QJsonDocument(request).toJson(QJsonDocument::Compact).constData());
 obs_data_set_string(s,"output_mapping_data",QJsonDocument(mapping).toJson(QJsonDocument::Compact).constData());
 obs_data_set_int(s,"update_timer",10000);
 return s;
}
static obs_source_t *make(const QString &name,const QString &url,const QString &method,const QString &body,const QString &out){
 auto *s=settings(url,method,body,out);
 auto *result=obs_source_create("url_source",name.toUtf8().constData(),s,nullptr);
 obs_data_release(s);return result;
}
static void update(const QString &url,const QString &method,const QString &body,const QString &out){
 auto *s=settings(url,method,body,out);obs_source_update(source,s);obs_data_release(s);
}
static bool matches(const QString &file,const QByteArray &value){
 QFile f(root+"/"+file);return f.open(QIODevice::ReadOnly)&&f.readAll()==value;
}
static void check(const char *label,bool ok){
 blog(ok?LOG_INFO:LOG_ERROR,"WORKERPROBE %s=%d",label,ok);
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
static QDialog *findDialog(const QString &title){
 for(auto *widget:QApplication::topLevelWidgets())
  if(auto *dialog=qobject_cast<QDialog*>(widget))
   if(dialog->isVisible()&&dialog->windowTitle()==title)return dialog;
 return nullptr;
}
static void builderTest(bool stalled){
 source=make(stalled?"Cancelled builder test":"Successful builder test",base+(stalled?"/test-slow":"/ok"),"GET","","unused.txt");
 auto *props=obs_source_properties(source);
 auto *button=obs_properties_get(props,"setup_request_button");
 QTimer::singleShot(200,qApp,[]{
  auto *dialog=findDialog("HTTP Request Builder");
  auto *send=dialog?dialog->findChild<QPushButton*>("sendButton"):nullptr;
  if(send)send->click();
 });
 QTimer::singleShot(1400,qApp,[stalled]{
  auto *response=findDialog("Response");
  if(stalled)check("builder_stall_started",QFileInfo::exists(root+"/test-slow-started"));
  else{
   bool parsed=false;
   if(response)for(auto *label:response->findChildren<QLabel*>())if(label->text()=="verified data")parsed=true;
   check("builder_result",parsed);
  }
  if(response)response->close();
  if(auto *dialog=findDialog("HTTP Request Builder"))dialog->reject();
 });
 QElapsedTimer elapsed;elapsed.start();
 obs_property_button_clicked(button,source);
 obs_properties_destroy(props);
 check(stalled?"builder_cancelled_quickly":"builder_closed",elapsed.elapsed()<4000&&!findDialog("HTTP Request Builder"));
 remove();
}
static void probe(){
 root=QString::fromUtf8(qgetenv("URLSOURCE_TEST_ROOT"));QFile port(root+"/port");port.open(QIODevice::ReadOnly);base="http://127.0.0.1:"+QString::fromUtf8(port.readAll());
 QFile wsPort(root+"/ws-port");wsPort.open(QIODevice::ReadOnly);wsBase="ws://127.0.0.1:"+QString::fromUtf8(wsPort.readAll());
 source=make("Worker generation test",base+"/slow","GET","","old.txt");
 check("added",add(source));
 QTimer::singleShot(1400,qApp,[]{
  check("http_slow_started",QFileInfo::exists(root+"/slow-started"));
  update(base+"/ok","GET","","new.txt");
 });
 QTimer::singleShot(3300,qApp,[]{
  check("new_http_mapping",matches("new.txt","verified data"));
  check("old_http_absent",!QFileInfo::exists(root+"/old.txt"));
  update(wsBase,"WebSocket","hello","ws-first.txt");
 });
 QTimer::singleShot(4700,qApp,[]{
  check("ws_first",matches("ws-first.txt","websocket hello"));
  update(wsBase,"WebSocket","stall","ws-stale.txt");
 });
 QTimer::singleShot(6100,qApp,[]{
  check("ws_stall_started",QFileInfo::exists(root+"/ws-stall-started"));
  update(wsBase,"WebSocket","second","ws-second.txt");
 });
 QTimer::singleShot(7600,qApp,[]{
  check("ws_second",matches("ws-second.txt","websocket second"));
  check("ws_stale_absent",!QFileInfo::exists(root+"/ws-stale.txt"));
  remove();
 });
 QTimer::singleShot(9000,qApp,[]{
  QFile f(root+"/ws-connections");f.open(QIODevice::ReadOnly);auto log=f.readAll();
  check("ws_connections_closed",log.count("open")==3&&log.count("closed")==3);
  builderTest(false);
  builderTest(true);
  QTimer::singleShot(400,qApp,[]{
   check("builder_no_late_dialog",!findDialog("Response"));
   static_cast<QMainWindow*>(obs_frontend_get_main_window())->close();
  });
 });
}
static void frontend(enum obs_frontend_event e,void*){if(e==OBS_FRONTEND_EVENT_FINISHED_LOADING)QTimer::singleShot(1600,qApp,probe);}
bool obs_module_load(void){obs_frontend_add_event_callback(frontend,nullptr);return true;}
void obs_module_unload(void){obs_frontend_remove_event_callback(frontend,nullptr);}
