/*
URL Source
Copyright (C) 2023 Roy Shilkrot roy.shil@gmail.com

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "ui/RequestBuilder.h"
#include "ui/text-render-helper.h"
#include "ui/outputmapping.h"
#include "request-data.h"
#include "plugin-support.h"
#include "url-source.h"
#include "url-source-data.h"
#include "snapshot-registry.h"
#include "url-source-thread.h"
#include "url-source-callbacks.h"
#include "obs-source-util.h"
#include "mapping-data.h"

#include <stdlib.h>
#include <graphics/graphics.h>
#include <obs-module.h>
#include <obs-frontend-api.h>
#include <inja/inja.hpp>

#include <thread>
#include <mutex>
#include <chrono>
#include <memory>
#include <regex>
#include <algorithm>


const char *url_source_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return "URL Source";
}

static void source_removed(void *data,calldata_t *)
{
    auto *usd=static_cast<url_source_data*>(data);
    urlsource::unregisterSnapshot(usd->uuid,&usd->worker);
    usd->worker.stop();
}

void url_source_destroy(void *data)
{
	struct url_source_data *usd = reinterpret_cast<struct url_source_data *>(data);

	signal_handler_disconnect(obs_source_get_signal_handler(usd->source),"remove",source_removed,usd);
	urlsource::unregisterSnapshot(usd->uuid,&usd->worker);
	stop_and_join_curl_thread(usd);

	if (usd->frame.data[0] != nullptr) {
		bfree(usd->frame.data[0]);
		usd->frame.data[0] = nullptr;
	}

	usd->~url_source_data();
	bfree(usd);
}

void save_request_info_on_settings(obs_data_t *settings,
				   struct url_source_request_data *request_data)
{
	// serialize request data
	std::string serialized_request_data = serialize_request_data(request_data);
	// Save on settings
	obs_data_set_string(settings, "request_data", serialized_request_data.c_str());
	// Update the URL input string
	obs_data_set_string(settings, "url", request_data->url.c_str());
}

static urlsource::WorkerConfig read_worker_config(obs_data_t *settings)
{
    urlsource::WorkerConfig config;
    config.request=obs_data_get_string(settings,"request_data");
    config.mapping=obs_data_get_string(settings,"output_mapping_data");
    config.intervalMs=static_cast<uint32_t>(std::clamp<long long>(obs_data_get_int(settings,"update_timer"),100,1000000));
    config.renderWidth=static_cast<uint32_t>(std::clamp<long long>(obs_data_get_int(settings,"render_width"),100,10000));
    config.background=obs_data_get_bool(settings,"run_while_not_visible");
    config.image=obs_data_get_bool(settings,"is_image_url");
    config.captions=obs_data_get_bool(settings,"send_to_stream");
    config.share=obs_data_get_bool(settings,"share_parsed_data");
    return config;
}

void *url_source_create(obs_data_t *settings, obs_source_t *source)
{
    auto *usd=new (bzalloc(sizeof(url_source_data))) url_source_data();
    usd->source=source;
    if(const auto *uuid=obs_source_get_uuid(source))usd->uuid=uuid;
    usd->frame.format=VIDEO_FORMAT_BGRA;
    usd->worker.configure(read_worker_config(settings));
    usd->worker.setActive(obs_source_active(source));
    try {
        urlsource::registerSnapshot(usd->uuid,&usd->worker);
        usd->curl_thread=std::thread(curl_loop,usd);
        signal_handler_connect(obs_source_get_signal_handler(source),"remove",source_removed,usd);
    }catch(...){
        urlsource::unregisterSnapshot(usd->uuid,&usd->worker);
        usd->~url_source_data();bfree(usd);return nullptr;
    }
    return usd;
}

void url_source_update(void *data, obs_data_t *settings)
{
    if(auto *usd=static_cast<url_source_data*>(data))
        usd->worker.configure(read_worker_config(settings));
}

void url_source_defaults(obs_data_t *s)
{
	// Default request data
	struct url_source_request_data request_data;
	request_data.url = "https://catfact.ninja/fact";
	request_data.url_or_file = "url";
	request_data.method = "GET";
	request_data.output_type = "JSON";
	request_data.output_json_path = "/fact";

	// serialize request data
	std::string serialized_request_data = serialize_request_data(&request_data);
	obs_data_set_default_string(s, "request_data", serialized_request_data.c_str());
	obs_data_set_default_string(s, "url", request_data.url.c_str());

	// serialize mapping data
	struct output_mapping_data mapping_data;
	mapping_data.mappings.push_back(
		{"output", "None / Internal rendering", "{{output}}",
		 "background-color: transparent;\ncolor: #FFFFFF;\nfont-size: 48px;"});
	std::string serialized_mapping_data = serialize_output_mapping_data(mapping_data);
	obs_data_set_default_string(s, "output_mapping_data", serialized_mapping_data.c_str());

	// Default output source
	obs_data_set_default_string(s, "text_sources", "none");
	// obs_data_set_default_bool(s, "unhide_output_source", false);

	obs_data_set_default_bool(s, "send_to_stream", false);
	obs_data_set_default_bool(s,"share_parsed_data",false);

	// Default update timer setting in milliseconds
	obs_data_set_default_int(s, "update_timer", 1000);

	obs_data_set_default_bool(s, "run_while_not_visible", false);

	// Is Image URL default false
	obs_data_set_default_bool(s, "is_image_url", false);

	// Default CSS properties
	obs_data_set_default_string(
		s, "css_props",
		"background-color: transparent;\ncolor: #FFFFFF;\nfont-size: 48px;");

	// Default Template
	obs_data_set_default_string(s, "template", "{{output}}");

	// Default Render Width
	obs_data_set_default_int(s, "render_width", 640);
}

bool setup_request_button_click(obs_properties_t *, obs_property_t *, void *button_data)
{
    auto *usd=static_cast<url_source_data*>(button_data);
    if(!usd)return false;
    std::unique_ptr<obs_source_t,decltype(&obs_source_release)> source(obs_source_get_ref(usd->source),obs_source_release);
    if(!source)return false;
    auto *settings=obs_source_get_settings(source.get());
    if(!settings)return false;
    auto draft=unserialize_request_data(obs_data_get_string(settings,"request_data"));
    obs_data_release(settings);
    draft.source_name=obs_source_get_name(source.get());
    RequestBuilder builder(&draft,[&]{
        if(obs_source_removed(source.get()))return;
        auto *s=obs_source_get_settings(source.get());
        if(!s)return;
        save_request_info_on_settings(s,&draft);
        obs_source_update(source.get(),s);
        obs_data_release(s);
    },static_cast<QWidget*>(obs_frontend_get_main_window()));
    builder.exec();
    return true;
}

bool output_mapping_and_template_button_click(obs_properties_t *, obs_property_t *, void *button_data)
{
    auto *usd=static_cast<url_source_data*>(button_data);
    if(!usd)return false;
    std::unique_ptr<obs_source_t,decltype(&obs_source_release)> source(obs_source_get_ref(usd->source),obs_source_release);
    if(!source)return false;
    auto *settings=obs_source_get_settings(source.get());
    if(!settings)return false;
    auto draft=deserialize_output_mapping_data(obs_data_get_string(settings,"output_mapping_data"));
    obs_data_release(settings);
    OutputMapping mapping(draft,[&](const output_mapping_data &value){
        if(obs_source_removed(source.get()))return;
        auto *s=obs_source_get_settings(source.get());
        if(!s)return;
        obs_data_set_string(s,"output_mapping_data",serialize_output_mapping_data(value).c_str());
        obs_source_update(source.get(),s);
        obs_data_release(s);
    },static_cast<QWidget*>(obs_frontend_get_main_window()));
    mapping.exec();
    return true;
}

obs_properties_t *url_source_properties(void *data)
{
	struct url_source_data *usd = reinterpret_cast<struct url_source_data *>(data);

	obs_properties_t *ppts = obs_properties_create();
	// URL input string
	obs_property_t *urlprop =
		obs_properties_add_text(ppts, "url", MT_("url_file"), OBS_TEXT_DEFAULT);
	// Disable the URL input since it's setup via the Request Builder dialog
	obs_property_set_enabled(urlprop, false);

	// Add button to open the Request Builder dialog
	obs_properties_add_button2(ppts, "setup_request_button", MT_("setup_data_source"),
				   setup_request_button_click, usd);

	obs_properties_add_button2(ppts, "output_mapping_and_template",
				   MT_("setup_outputs_and_templates"),
				   output_mapping_and_template_button_click, usd);

	// Update timer setting in milliseconds
	obs_properties_add_int(ppts, "update_timer", MT_("update_timer_ms"), 100, 1000000, 100);

	// Run timer while not visible
	obs_properties_add_bool(ppts, "run_while_not_visible", MT_("run_while_not_visible"));

	obs_properties_add_bool(ppts, "send_to_stream", MT_("send_output_to_stream"));
    auto *share=obs_properties_add_bool(ppts,"share_parsed_data",MT_("share_parsed_data"));
    obs_property_set_long_description(share,MT_("share_parsed_data_description"));

	// Is Image URL boolean checkbox
	obs_properties_add_bool(ppts, "is_image_url", MT_("output_is_image_url"));

	obs_properties_add_int(ppts, "render_width", MT_("render_width"), 100, 10000, 1);

	// Add a informative text about the plugin
	obs_properties_add_text(
		ppts, "info",
		QString(PLUGIN_INFO_TEMPLATE).arg(PLUGIN_VERSION).toStdString().c_str(),
		OBS_TEXT_INFO);

	return ppts;
}

void url_source_activate(void *data)
{
    if(auto *usd=static_cast<url_source_data*>(data))usd->worker.setActive(true);
}

void url_source_deactivate(void *data)
{
    if(auto *usd=static_cast<url_source_data*>(data))usd->worker.setActive(false);
}
