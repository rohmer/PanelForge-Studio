/* Bounded native data controls. Standalone LVGL 9 C99/C++ header. */
#ifndef UI_DATA_WIDGETS_RUNTIME_H
#define UI_DATA_WIDGETS_RUNTIME_H
#include <lvgl/lvgl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#ifndef UI_DATA_USE_TELEMETRY_CARD
#define UI_DATA_USE_TELEMETRY_CARD 0
#endif
#ifndef UI_DATA_USE_LIVE_TREND
#define UI_DATA_USE_LIVE_TREND 0
#endif
#ifndef UI_DATA_USE_ALARM_LIST
#define UI_DATA_USE_ALARM_LIST 0
#endif
#ifndef UI_DATA_USE_SEARCHABLE_LIST
#define UI_DATA_USE_SEARCHABLE_LIST 0
#endif
#ifdef __cplusplus
#define UI_DATA_INLINE inline
#else
#define UI_DATA_INLINE static inline
#endif

typedef struct {const char *title,*unit;double value;unsigned precision;double warning_low,warning_high,critical_low,critical_high;uint32_t stale_after_ms;bool show_status,has_sample;} ui_data_telemetry_config_t;
typedef struct {uint64_t timestamp;double value;} ui_data_trend_sample_t;
typedef struct {const char *title,*unit;double minimum,maximum;unsigned capacity;uint32_t history_seconds;double threshold_low,threshold_high;bool show_thresholds;const ui_data_trend_sample_t *samples;size_t sample_count;double value;} ui_data_trend_config_t;
typedef struct {uint32_t id;uint64_t timestamp;unsigned severity;const char *text;bool active,acknowledged;} ui_data_alarm_event_t;
typedef struct {const char *title;unsigned capacity;unsigned filter;uint32_t selected;const ui_data_alarm_event_t *events;size_t event_count;} ui_data_alarm_config_t;
typedef struct {uint32_t id;const char *text,*description,*icon;bool disabled;} ui_data_list_option_t;
typedef struct {const char *title,*query;bool multiple;unsigned visible_rows;const ui_data_list_option_t *options;size_t option_count;const uint32_t *selected;size_t selected_count;} ui_data_list_config_t;

UI_DATA_INLINE bool ui_data_query_valid(const char *text)
{size_t i=0;if(!text)return false;while(text[i]){unsigned char lead=(unsigned char)text[i];unsigned count,j;if(i>=128)return false;if(lead<0x80){++i;continue;}count=lead>=0xc2&&lead<=0xdf?2:lead>=0xe0&&lead<=0xef?3:lead>=0xf0&&lead<=0xf4?4:0;if(!count||i+count>128)return false;for(j=1;j<count;++j){unsigned char next=(unsigned char)text[i+j];if(next<0x80||next>0xbf)return false;if(j==1&&((lead==0xe0&&next<0xa0)||(lead==0xed&&next>=0xa0)||(lead==0xf0&&next<0x90)||(lead==0xf4&&next>=0x90)))return false;}i+=count;}return true;}

#if UI_DATA_USE_TELEMETRY_CARD || UI_DATA_USE_LIVE_TREND || UI_DATA_USE_ALARM_LIST || UI_DATA_USE_SEARCHABLE_LIST
enum {UI_DATA_TELEMETRY=1,UI_DATA_TREND,UI_DATA_ALARM,UI_DATA_LIST};
typedef struct {unsigned kind;lv_obj_t *root;bool interactive,busy;} ui_data_base_t;
UI_DATA_INLINE bool ui_data_finite(double value){return value==value&&value<=DBL_MAX&&value>=-DBL_MAX;}
UI_DATA_INLINE char *ui_data_copy(const char *text,size_t maximum)
{size_t size;char *result;if(!text)text="";size=strlen(text);if(size>maximum)return NULL;result=(char*)lv_malloc(size+1);if(result)memcpy(result,text,size+1);return result;}
UI_DATA_INLINE bool ui_data_replace(char **target,const char *text,size_t maximum)
{char *next=ui_data_copy(text,maximum);if(!next)return false;lv_free(*target);*target=next;return true;}
UI_DATA_INLINE void ui_data_delete(lv_event_t *event);
UI_DATA_INLINE void ui_data_root_changed(lv_event_t *event);
UI_DATA_INLINE void ui_data_refresh_layout(lv_obj_t *root);
UI_DATA_INLINE void ui_data_apply_font(lv_obj_t *object,const lv_font_t *font);
UI_DATA_INLINE int32_t ui_data_row_height(lv_obj_t *root){int32_t line=lv_obj_get_style_text_font(root,LV_PART_MAIN)->line_height;return line*2+16>56?line*2+16:56;}
UI_DATA_INLINE ui_data_base_t *ui_data_base(lv_obj_t *object)
{uint32_t index;if(!object)return NULL;for(index=0;index<lv_obj_get_event_count(object);++index){lv_event_dsc_t *dsc=lv_obj_get_event_dsc(object,index);if(lv_event_dsc_get_cb(dsc)==ui_data_delete)return (ui_data_base_t*)lv_event_dsc_get_user_data(dsc);}return NULL;}
UI_DATA_INLINE bool ui_data_is(lv_obj_t *object,unsigned kind){ui_data_base_t *base=ui_data_base(object);return base&&base->kind==kind;}
UI_DATA_INLINE bool ui_data_editable(ui_data_base_t *base){return base&&base->interactive&&!base->busy&&!lv_obj_is_disabled(base->root);}
UI_DATA_INLINE void ui_data_passive(lv_obj_t *object){lv_obj_remove_flag(object,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(object,LV_OBJ_FLAG_CLICK_FOCUSABLE);lv_obj_remove_flag(object,LV_OBJ_FLAG_SCROLLABLE);}
UI_DATA_INLINE void ui_data_flat(lv_obj_t *object)
{lv_obj_set_style_shadow_width(object,0,LV_PART_MAIN);lv_obj_set_style_border_width(object,0,LV_PART_MAIN);}
UI_DATA_INLINE lv_obj_t *ui_data_label(lv_obj_t *parent)
{lv_obj_t *label=lv_label_create(parent);lv_obj_set_width(label,LV_PCT(100));lv_label_set_long_mode(label,LV_LABEL_LONG_MODE_DOTS);ui_data_passive(label);return label;}
UI_DATA_INLINE void ui_data_root_style(lv_obj_t *root,int width,int height)
{lv_obj_set_size(root,width,height);lv_obj_set_style_pad_all(root,12,LV_PART_MAIN);lv_obj_set_style_radius(root,12,LV_PART_MAIN);lv_obj_set_style_shadow_width(root,0,LV_PART_MAIN);lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_flex_flow(root,LV_FLEX_FLOW_COLUMN);lv_obj_set_style_pad_row(root,8,LV_PART_MAIN);}
UI_DATA_INLINE void ui_data_control_flags(lv_obj_t *object,bool enabled)
{uint32_t i;const lv_obj_class_t *type=lv_obj_get_class(object);bool control=false;
#if LV_USE_BUTTON
 if(type==&lv_button_class)control=true;
#endif
#if LV_USE_DROPDOWN
 if(type==&lv_dropdown_class)control=true;
#endif
#if LV_USE_TEXTAREA
 if(type==&lv_textarea_class)control=true;
#endif
 if(control){lv_obj_set_flag(object,LV_OBJ_FLAG_CLICKABLE,enabled);lv_obj_set_flag(object,LV_OBJ_FLAG_CLICK_FOCUSABLE,enabled);}for(i=0;i<lv_obj_get_child_count(object);++i)ui_data_control_flags(lv_obj_get_child(object,i),enabled);}
UI_DATA_INLINE void ui_data_set_interactive(lv_obj_t *root,bool enabled)
{ui_data_base_t *base=ui_data_base(root);if(!base)return;base->interactive=enabled;ui_data_control_flags(root,enabled);}
UI_DATA_INLINE void ui_data_number(char *buffer,size_t size,double value,unsigned precision)
{size_t i;if(precision>6)precision=6;if(fabs(value)>1e12||(value!=0&&fabs(value)<1e-6))snprintf(buffer,size,"%.*g",(int)(precision+1),value);else snprintf(buffer,size,"%.*f",(int)precision,value);for(i=0;buffer[i];++i)if(buffer[i]==',')buffer[i]='.';}
UI_DATA_INLINE bool ui_data_window_valid(uint32_t seconds){return seconds==60||seconds==300||seconds==900||seconds==3600;}

#if UI_DATA_USE_TELEMETRY_CARD
typedef struct {ui_data_base_t base;lv_obj_t *title,*value_label,*status;lv_timer_t *timer;char *unit;double value,warning_low,warning_high,critical_low,critical_high;unsigned precision,status_code;uint32_t stale_after_ms,last_tick;bool show_status,has_sample;} ui_data_telemetry_state_t;
UI_DATA_INLINE ui_data_telemetry_state_t *ui_data_telemetry_state(lv_obj_t *root){return ui_data_is(root,UI_DATA_TELEMETRY)?(ui_data_telemetry_state_t*)ui_data_base(root):NULL;}
UI_DATA_INLINE bool ui_data_telemetry_is(lv_obj_t *root){return ui_data_telemetry_state(root)!=NULL;}
UI_DATA_INLINE void ui_data_telemetry_refresh(ui_data_telemetry_state_t *state,bool value_changed)
{unsigned status;uint32_t color=0x89dbad;char number[96],text[160];if(!state->has_sample)status=0;else if(state->stale_after_ms&&lv_tick_elaps(state->last_tick)>=state->stale_after_ms)status=1;else if(state->value<state->critical_low||state->value>state->critical_high)status=2;else if(state->value<state->warning_low||state->value>state->warning_high)status=3;else status=4;
 if(status==1)color=0xa5a9af;else if(status==2)color=0xef7b83;else if(status==3)color=0xe7bc61;
 if(value_changed){if(state->has_sample){ui_data_number(number,sizeof number,state->value,state->precision);snprintf(text,sizeof text,"%s%s%s",number,state->unit&&*state->unit?" ":"",state->unit?state->unit:"");lv_label_set_text(state->value_label,text);}else lv_label_set_text(state->value_label,"--");}
 if(value_changed||state->status_code!=status){lv_obj_set_style_text_color(state->value_label,lv_color_hex(color),LV_PART_MAIN);lv_label_set_text(state->status,status==0?"Waiting for data":status==1?"Stale data":status==2?"Critical threshold":status==3?"Warning threshold":"Current value");state->status_code=status;}
 lv_obj_set_hidden(state->status,!state->show_status);}
UI_DATA_INLINE void ui_data_telemetry_timer(lv_timer_t *timer){ui_data_telemetry_state_t *state=(ui_data_telemetry_state_t*)lv_timer_get_user_data(timer);ui_data_telemetry_refresh(state,false);}
UI_DATA_INLINE lv_obj_t *ui_data_telemetry_create(lv_obj_t *parent)
{lv_obj_t *root=lv_obj_create(parent);ui_data_telemetry_state_t *state=(ui_data_telemetry_state_t*)lv_malloc_zeroed(sizeof *state);if(!state){lv_obj_delete(root);return NULL;}state->base.kind=UI_DATA_TELEMETRY;state->base.root=root;state->base.interactive=true;state->status_code=99;lv_obj_add_event_cb(root,ui_data_delete,LV_EVENT_DELETE,state);ui_data_root_style(root,250,145);state->title=ui_data_label(root);state->value_label=ui_data_label(root);state->status=ui_data_label(root);lv_obj_set_flex_grow(state->value_label,1);state->unit=ui_data_copy("",32);lv_obj_add_event_cb(root,ui_data_root_changed,LV_EVENT_ALL,state);return root;}
UI_DATA_INLINE bool ui_data_telemetry_configure(lv_obj_t *root,const ui_data_telemetry_config_t *config)
{ui_data_telemetry_state_t *state=ui_data_telemetry_state(root);char *unit;if(!state||!config||!ui_data_finite(config->value)||config->precision>6||!ui_data_finite(config->critical_low)||!ui_data_finite(config->warning_low)||!ui_data_finite(config->warning_high)||!ui_data_finite(config->critical_high)||config->critical_low>config->warning_low||config->warning_low>config->warning_high||config->warning_high>config->critical_high||!config->title||strlen(config->title)>256)return false;unit=ui_data_copy(config->unit,32);if(!unit)return false;lv_free(state->unit);state->unit=unit;state->value=config->value;state->precision=config->precision;state->warning_low=config->warning_low;state->warning_high=config->warning_high;state->critical_low=config->critical_low;state->critical_high=config->critical_high;state->stale_after_ms=config->stale_after_ms;state->show_status=config->show_status;state->has_sample=config->has_sample;state->last_tick=lv_tick_get();lv_label_set_text(state->title,config->title);if(state->timer){lv_timer_delete(state->timer);state->timer=NULL;}if(state->stale_after_ms)state->timer=lv_timer_create(ui_data_telemetry_timer,1000,state);ui_data_telemetry_refresh(state,true);return true;}
UI_DATA_INLINE double ui_data_telemetry_get_value(lv_obj_t *root){ui_data_telemetry_state_t *state=ui_data_telemetry_state(root);return state?state->value:0;}
UI_DATA_INLINE bool ui_data_telemetry_set_value(lv_obj_t *root,double value){ui_data_telemetry_state_t *state=ui_data_telemetry_state(root);if(!state||!ui_data_finite(value))return false;state->value=value;state->has_sample=true;state->last_tick=lv_tick_get();ui_data_telemetry_refresh(state,true);return true;}
UI_DATA_INLINE lv_obj_t *ui_data_telemetry_part(lv_obj_t *root,const char *name){ui_data_telemetry_state_t *state=ui_data_telemetry_state(root);if(!state||!name)return NULL;return !strcmp(name,"Title")?state->title:!strcmp(name,"Value")?state->value_label:!strcmp(name,"Status")?state->status:NULL;}
#endif

#if UI_DATA_USE_LIVE_TREND
typedef struct {ui_data_base_t base;lv_obj_t *title,*chart,*window,*range;lv_chart_series_t *series;ui_data_trend_sample_t *samples;size_t count,start;unsigned capacity;char *unit;double minimum,maximum,threshold_low,threshold_high,value;uint32_t history_seconds,last_tick;bool show_thresholds;} ui_data_trend_state_t;
UI_DATA_INLINE ui_data_trend_state_t *ui_data_trend_state(lv_obj_t *root){return ui_data_is(root,UI_DATA_TREND)?(ui_data_trend_state_t*)ui_data_base(root):NULL;}
UI_DATA_INLINE bool ui_data_trend_is(lv_obj_t *root){return ui_data_trend_state(root)!=NULL;}
UI_DATA_INLINE int32_t ui_data_trend_coordinate(ui_data_trend_state_t *state,double value){double ratio=(value-state->minimum)/(state->maximum-state->minimum);if(ratio<0)ratio=0;if(ratio>1)ratio=1;return (int32_t)(ratio*1000+0.5);}
UI_DATA_INLINE ui_data_trend_sample_t ui_data_trend_sample_at(ui_data_trend_state_t *state,size_t index){return state->samples[(state->start+index)%state->capacity];}
UI_DATA_INLINE void ui_data_trend_refresh(ui_data_trend_state_t *state)
{size_t i,visible=0;uint64_t newest=state->count?ui_data_trend_sample_at(state,state->count-1).timestamp:0;uint64_t span=(uint64_t)state->history_seconds*1000;char low[64],high[64],text[224];lv_chart_set_all_values(state->chart,state->series,LV_CHART_POINT_NONE);for(i=0;i<state->count;++i){ui_data_trend_sample_t sample=ui_data_trend_sample_at(state,i);if(newest-sample.timestamp<=span)++visible;}if(visible){size_t destination=state->capacity-visible;for(i=0;i<state->count;++i){ui_data_trend_sample_t sample=ui_data_trend_sample_at(state,i);if(newest-sample.timestamp<=span)lv_chart_set_series_value_by_id2(state->chart,state->series,(uint32_t)destination++,(int32_t)(1000-(double)(newest-sample.timestamp)*1000/span),ui_data_trend_coordinate(state,sample.value));}}ui_data_number(low,sizeof low,state->minimum,1);ui_data_number(high,sizeof high,state->maximum,1);snprintf(text,sizeof text,"%s - %s%s%s  |  %u samples",low,high,state->unit&&*state->unit?" ":"",state->unit?state->unit:"",(unsigned)visible);lv_label_set_text(state->range,text);lv_chart_refresh(state->chart);}
UI_DATA_INLINE void ui_data_trend_band(lv_event_t *event)
{ui_data_trend_state_t *state=(ui_data_trend_state_t*)lv_event_get_user_data(event);lv_area_t area;lv_draw_rect_dsc_t draw;int32_t height;if(lv_event_get_code(event)!=LV_EVENT_DRAW_MAIN_BEGIN||!state->show_thresholds)return;lv_obj_get_content_coords(state->chart,&area);height=lv_area_get_height(&area);area.y1+=height-(height*ui_data_trend_coordinate(state,state->threshold_high))/1000;area.y2=area.y1+(height*(ui_data_trend_coordinate(state,state->threshold_high)-ui_data_trend_coordinate(state,state->threshold_low)))/1000;lv_draw_rect_dsc_init(&draw);draw.bg_color=lv_color_hex(0x71cf9f);draw.bg_opa=LV_OPA_20;draw.border_width=0;lv_draw_rect(lv_event_get_layer(event),&draw,&area);}
UI_DATA_INLINE void ui_data_trend_window_event(lv_event_t *event)
{static const uint32_t windows[]={60,300,900,3600};ui_data_trend_state_t *state=(ui_data_trend_state_t*)lv_event_get_user_data(event);if(lv_event_get_code(event)!=LV_EVENT_VALUE_CHANGED||!ui_data_editable(&state->base))return;state->history_seconds=windows[lv_dropdown_get_selected(state->window)];ui_data_trend_refresh(state);lv_obj_send_event(state->base.root,LV_EVENT_VALUE_CHANGED,NULL);}
UI_DATA_INLINE lv_obj_t *ui_data_trend_create(lv_obj_t *parent)
{lv_obj_t *root=lv_obj_create(parent);ui_data_trend_state_t *state=(ui_data_trend_state_t*)lv_malloc_zeroed(sizeof *state);if(!state){lv_obj_delete(root);return NULL;}state->base.kind=UI_DATA_TREND;state->base.root=root;state->base.interactive=true;lv_obj_add_event_cb(root,ui_data_delete,LV_EVENT_DELETE,state);ui_data_root_style(root,360,260);state->title=ui_data_label(root);state->window=lv_dropdown_create(root);lv_dropdown_set_options(state->window,"1 minute\n5 minutes\n15 minutes\n1 hour");lv_obj_set_size(state->window,LV_PCT(100),36);lv_obj_add_event_cb(state->window,ui_data_trend_window_event,LV_EVENT_VALUE_CHANGED,state);state->chart=lv_chart_create(root);lv_obj_set_width(state->chart,LV_PCT(100));lv_obj_set_flex_grow(state->chart,1);lv_chart_set_type(state->chart,LV_CHART_TYPE_SCATTER);lv_chart_set_axis_range(state->chart,LV_CHART_AXIS_PRIMARY_X,0,1000);lv_chart_set_axis_range(state->chart,LV_CHART_AXIS_PRIMARY_Y,0,1000);lv_obj_set_style_bg_opa(state->chart,LV_OPA_TRANSP,LV_PART_MAIN);lv_chart_set_div_line_count(state->chart,4,5);state->series=lv_chart_add_series(state->chart,lv_color_hex(0x65b9eb),LV_CHART_AXIS_PRIMARY_Y);lv_obj_add_event_cb(state->chart,ui_data_trend_band,LV_EVENT_DRAW_MAIN_BEGIN,state);state->range=ui_data_label(root);lv_obj_add_event_cb(root,ui_data_root_changed,LV_EVENT_ALL,state);return root;}
UI_DATA_INLINE bool ui_data_trend_configure(lv_obj_t *root,const ui_data_trend_config_t *config)
{ui_data_trend_state_t *state=ui_data_trend_state(root);ui_data_trend_sample_t *samples;char *unit;size_t i;unsigned selected;if(!state||!config||!ui_data_finite(config->minimum)||!ui_data_finite(config->maximum)||config->minimum>=config->maximum||!ui_data_finite(config->maximum-config->minimum)||!ui_data_finite(config->value)||config->capacity<16||config->capacity>1024||config->sample_count>config->capacity||(config->sample_count&&!config->samples)||!ui_data_window_valid(config->history_seconds)||!ui_data_finite(config->threshold_low)||!ui_data_finite(config->threshold_high)||config->threshold_low>config->threshold_high||!config->title||strlen(config->title)>256)return false;for(i=0;i<config->sample_count;++i)if(!ui_data_finite(config->samples[i].value)||config->samples[i].timestamp>UINT64_C(9007199254740991)||(i&&config->samples[i].timestamp<config->samples[i-1].timestamp))return false;samples=(ui_data_trend_sample_t*)lv_malloc(sizeof *samples*config->capacity);unit=ui_data_copy(config->unit,32);if(!samples||!unit){lv_free(samples);lv_free(unit);return false;}if(config->sample_count)memcpy(samples,config->samples,sizeof *samples*config->sample_count);lv_free(state->samples);lv_free(state->unit);state->samples=samples;state->unit=unit;state->capacity=config->capacity;state->count=config->sample_count;state->start=0;state->minimum=config->minimum;state->maximum=config->maximum;state->threshold_low=config->threshold_low;state->threshold_high=config->threshold_high;state->show_thresholds=config->show_thresholds;state->value=config->sample_count?samples[config->sample_count-1].value:config->value;state->history_seconds=config->history_seconds;state->last_tick=lv_tick_get();lv_label_set_text(state->title,config->title);selected=config->history_seconds==60?0:config->history_seconds==300?1:config->history_seconds==900?2:3;lv_dropdown_set_selected(state->window,selected);lv_chart_set_point_count(state->chart,(uint32_t)state->capacity);ui_data_trend_refresh(state);return true;}
UI_DATA_INLINE bool ui_data_trend_append(lv_obj_t *root,double value,uint64_t timestamp)
{ui_data_trend_state_t *state=ui_data_trend_state(root);size_t at;if(!state||!state->samples||!ui_data_finite(value)||timestamp>UINT64_C(9007199254740991))return false;if(state->count){ui_data_trend_sample_t latest=ui_data_trend_sample_at(state,state->count-1);if(timestamp<latest.timestamp)return false;if(timestamp==latest.timestamp){state->samples[(state->start+state->count-1)%state->capacity].value=value;state->value=value;state->last_tick=lv_tick_get();ui_data_trend_refresh(state);return true;}}at=(state->start+state->count)%state->capacity;if(state->count==state->capacity)state->start=(state->start+1)%state->capacity;else ++state->count;state->samples[at].timestamp=timestamp;state->samples[at].value=value;state->value=value;state->last_tick=lv_tick_get();ui_data_trend_refresh(state);return true;}
UI_DATA_INLINE double ui_data_trend_get_value(lv_obj_t *root){ui_data_trend_state_t *state=ui_data_trend_state(root);return state?state->value:0;}
UI_DATA_INLINE bool ui_data_trend_set_value(lv_obj_t *root,double value){ui_data_trend_state_t *state=ui_data_trend_state(root);uint64_t timestamp;if(!state)return false;timestamp=state->count?ui_data_trend_sample_at(state,state->count-1).timestamp:0;timestamp+=(uint32_t)lv_tick_elaps(state->last_tick);return ui_data_trend_append(root,value,timestamp);}
UI_DATA_INLINE uint32_t ui_data_trend_get_history_seconds(lv_obj_t *root){ui_data_trend_state_t *state=ui_data_trend_state(root);return state?state->history_seconds:0;}
UI_DATA_INLINE bool ui_data_trend_set_history_seconds(lv_obj_t *root,uint32_t seconds){ui_data_trend_state_t *state=ui_data_trend_state(root);if(!state||!ui_data_window_valid(seconds))return false;state->history_seconds=seconds;lv_dropdown_set_selected(state->window,seconds==60?0:seconds==300?1:seconds==900?2:3);ui_data_trend_refresh(state);return true;}
UI_DATA_INLINE lv_obj_t *ui_data_trend_part(lv_obj_t *root,const char *name){ui_data_trend_state_t *state=ui_data_trend_state(root);if(!state||!name)return NULL;return !strcmp(name,"Title")?state->title:!strcmp(name,"Chart")?state->chart:!strcmp(name,"History")?state->window:!strcmp(name,"Range")?state->range:NULL;}
#endif

#if UI_DATA_USE_ALARM_LIST || UI_DATA_USE_SEARCHABLE_LIST
#define UI_DATA_POOL_ROWS 13
typedef struct {lv_obj_t *button,*text,*description;size_t item;} ui_data_row_t;
UI_DATA_INLINE void ui_data_row_create(lv_obj_t *parent,ui_data_row_t *row)
{row->button=lv_button_create(parent);lv_obj_set_width(row->button,LV_PCT(100));lv_obj_set_height(row->button,56);ui_data_flat(row->button);lv_obj_set_style_pad_all(row->button,6,LV_PART_MAIN);row->text=lv_label_create(row->button);row->description=lv_label_create(row->button);lv_obj_set_width(row->text,LV_PCT(100));lv_obj_set_width(row->description,LV_PCT(100));lv_label_set_long_mode(row->text,LV_LABEL_LONG_MODE_DOTS);lv_label_set_long_mode(row->description,LV_LABEL_LONG_MODE_DOTS);lv_obj_align(row->text,LV_ALIGN_TOP_LEFT,0,0);lv_obj_align(row->description,LV_ALIGN_BOTTOM_LEFT,0,0);ui_data_passive(row->text);ui_data_passive(row->description);row->item=SIZE_MAX;}
UI_DATA_INLINE bool ui_data_contains(const char *text,const char *query)
{size_t i,j;if(!query||!*query)return true;for(i=0;text&&text[i];++i){for(j=0;query[j];++j){unsigned char a=(unsigned char)text[i+j],b=(unsigned char)query[j];if(!a)break;if(a>='A'&&a<='Z')a=(unsigned char)(a+32);if(b>='A'&&b<='Z')b=(unsigned char)(b+32);if(a!=b)break;}if(!query[j])return true;}return false;}
UI_DATA_INLINE void ui_data_view(lv_obj_t *view,lv_obj_t **spacer)
{lv_obj_set_width(view,LV_PCT(100));lv_obj_set_flex_grow(view,1);lv_obj_set_style_pad_all(view,0,LV_PART_MAIN);lv_obj_set_style_bg_opa(view,LV_OPA_TRANSP,LV_PART_MAIN);ui_data_flat(view);lv_obj_set_scroll_dir(view,LV_DIR_VER);lv_obj_set_scrollbar_mode(view,LV_SCROLLBAR_MODE_AUTO);*spacer=lv_obj_create(view);lv_obj_set_size(*spacer,1,1);ui_data_passive(*spacer);lv_obj_set_style_bg_opa(*spacer,LV_OPA_TRANSP,LV_PART_MAIN);ui_data_flat(*spacer);}
#endif

#if UI_DATA_USE_ALARM_LIST
typedef struct {ui_data_base_t base;lv_obj_t *title,*filter,*view,*spacer,*ack,*status;ui_data_row_t rows[8];ui_data_alarm_event_t *events;size_t count;unsigned capacity,filter_value;uint32_t selected;} ui_data_alarm_state_t;
UI_DATA_INLINE ui_data_alarm_state_t *ui_data_alarm_state(lv_obj_t *root){return ui_data_is(root,UI_DATA_ALARM)?(ui_data_alarm_state_t*)ui_data_base(root):NULL;}
UI_DATA_INLINE bool ui_data_alarm_is(lv_obj_t *root){return ui_data_alarm_state(root)!=NULL;}
UI_DATA_INLINE bool ui_data_alarm_match(ui_data_alarm_state_t *state,size_t index){return state->filter_value==0||(state->filter_value==1?state->events[index].active:!state->events[index].acknowledged);}
UI_DATA_INLINE void ui_data_alarm_refresh(ui_data_alarm_state_t *state)
{size_t i,count=0,first=(size_t)(lv_obj_get_scroll_y(state->view)>0?lv_obj_get_scroll_y(state->view)/ui_data_row_height(state->base.root):0),slot=0;char text[640],detail[128];bool ack=false;lv_obj_set_style_max_height(state->view,8*ui_data_row_height(state->base.root),LV_PART_MAIN);for(i=0;i<state->count;++i){if(state->events[i].id==state->selected)ack=!state->events[i].acknowledged;if(ui_data_alarm_match(state,i))++count;}lv_obj_set_height(state->spacer,(int32_t)(count?count*ui_data_row_height(state->base.root):1));for(i=0;i<8;++i){state->rows[i].item=SIZE_MAX;lv_obj_set_hidden(state->rows[i].button,true);}count=0;for(i=state->count;i>0;--i){size_t index=i-1;ui_data_alarm_event_t *item=&state->events[index];ui_data_row_t *row;if(!ui_data_alarm_match(state,index))continue;if(count++<first)continue;if(slot>=8)break;row=&state->rows[slot++];row->item=index;lv_obj_set_height(row->button,ui_data_row_height(state->base.root)-4);lv_obj_set_pos(row->button,0,(int32_t)((count-1)*ui_data_row_height(state->base.root)));lv_obj_set_hidden(row->button,false);snprintf(text,sizeof text,"%s%s",item->acknowledged?"[ack] ":"",item->text);snprintf(detail,sizeof detail,"%s  |  %llu ms  |  %s",item->severity==2?"Critical":item->severity==1?"Warning":"Info",(unsigned long long)item->timestamp,item->active?"Active":"History");lv_label_set_text(row->text,text);lv_label_set_text(row->description,detail);lv_obj_set_style_text_color(row->text,lv_color_hex(item->severity==2?0xef7b83:item->severity==1?0xe7bc61:0xa8cfe7),LV_PART_MAIN);lv_obj_set_style_border_width(row->button,item->id==state->selected?2:0,LV_PART_MAIN);lv_obj_set_style_border_color(row->button,lv_color_hex(0x89dbad),LV_PART_MAIN);lv_obj_set_flag(row->button,LV_OBJ_FLAG_CLICKABLE,state->base.interactive);}
 lv_obj_set_state(state->ack,LV_STATE_DISABLED,!ack);lv_label_set_text(state->status,count?"Select an event to acknowledge":"No events match this filter");}
UI_DATA_INLINE void ui_data_alarm_row_event(lv_event_t *event)
{ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)lv_event_get_user_data(event);size_t i;if(lv_event_get_code(event)!=LV_EVENT_CLICKED||!ui_data_editable(&state->base))return;for(i=0;i<8;++i)if(state->rows[i].button==lv_event_get_current_target_obj(event)&&state->rows[i].item<state->count){state->selected=state->events[state->rows[i].item].id;ui_data_alarm_refresh(state);lv_obj_send_event(state->base.root,LV_EVENT_VALUE_CHANGED,NULL);return;}}
UI_DATA_INLINE void ui_data_alarm_filter_event(lv_event_t *event)
{ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)lv_event_get_user_data(event);if(lv_event_get_code(event)!=LV_EVENT_VALUE_CHANGED||!ui_data_editable(&state->base))return;state->filter_value=lv_dropdown_get_selected(state->filter);lv_obj_scroll_to_y(state->view,0,LV_ANIM_OFF);ui_data_alarm_refresh(state);lv_obj_send_event(state->base.root,LV_EVENT_VALUE_CHANGED,NULL);}
UI_DATA_INLINE void ui_data_alarm_scroll(lv_event_t *event){ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)lv_event_get_user_data(event);if(lv_event_get_code(event)==LV_EVENT_SCROLL&&!state->base.busy){state->base.busy=true;ui_data_alarm_refresh(state);state->base.busy=false;}}
UI_DATA_INLINE bool ui_data_alarm_acknowledge(lv_obj_t *root,uint32_t id,bool acknowledged)
{ui_data_alarm_state_t *state=ui_data_alarm_state(root);size_t i;if(!state)return false;for(i=0;i<state->count;++i)if(state->events[i].id==id){state->events[i].acknowledged=acknowledged;ui_data_alarm_refresh(state);return true;}return false;}
UI_DATA_INLINE void ui_data_alarm_ack_event(lv_event_t *event)
{ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)lv_event_get_user_data(event);lv_obj_t *root;if(lv_event_get_code(event)!=LV_EVENT_CLICKED||!ui_data_editable(&state->base)||!state->selected)return;root=state->base.root;if(ui_data_alarm_acknowledge(root,state->selected,true))lv_obj_send_event(root,LV_EVENT_READY,NULL);}
UI_DATA_INLINE lv_obj_t *ui_data_alarm_create(lv_obj_t *parent)
{lv_obj_t *root=lv_obj_create(parent);ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)lv_malloc_zeroed(sizeof *state);size_t i;if(!state){lv_obj_delete(root);return NULL;}state->base.kind=UI_DATA_ALARM;state->base.root=root;state->base.interactive=true;lv_obj_add_event_cb(root,ui_data_delete,LV_EVENT_DELETE,state);ui_data_root_style(root,380,340);state->title=ui_data_label(root);state->filter=lv_dropdown_create(root);lv_dropdown_set_options(state->filter,"All events\nActive events\nUnacknowledged");lv_obj_set_size(state->filter,LV_PCT(100),36);lv_obj_add_event_cb(state->filter,ui_data_alarm_filter_event,LV_EVENT_VALUE_CHANGED,state);state->view=lv_obj_create(root);ui_data_view(state->view,&state->spacer);lv_obj_add_event_cb(state->view,ui_data_alarm_scroll,LV_EVENT_SCROLL,state);for(i=0;i<8;++i){ui_data_row_create(state->view,&state->rows[i]);lv_obj_add_event_cb(state->rows[i].button,ui_data_alarm_row_event,LV_EVENT_CLICKED,state);}state->status=ui_data_label(root);state->ack=lv_button_create(root);lv_obj_set_size(state->ack,LV_PCT(100),36);{lv_obj_t *caption=ui_data_label(state->ack);lv_label_set_text(caption,"Acknowledge selected");lv_obj_center(caption);}lv_obj_add_event_cb(state->ack,ui_data_alarm_ack_event,LV_EVENT_CLICKED,state);lv_obj_add_event_cb(root,ui_data_root_changed,LV_EVENT_ALL,state);return root;}
UI_DATA_INLINE void ui_data_alarm_free_events(ui_data_alarm_event_t *events,size_t count){size_t i;for(i=0;i<count;++i)lv_free((void*)events[i].text);lv_free(events);}
UI_DATA_INLINE bool ui_data_alarm_configure(lv_obj_t *root,const ui_data_alarm_config_t *config)
{ui_data_alarm_state_t *state=ui_data_alarm_state(root);ui_data_alarm_event_t *events;size_t i,j;bool selected=config&&config->selected==0;if(!state||!config||config->capacity<1||config->capacity>1024||config->filter>2||config->event_count>config->capacity||(config->event_count&&!config->events)||!config->title||strlen(config->title)>256)return false;events=(ui_data_alarm_event_t*)lv_malloc_zeroed(sizeof *events*config->capacity);if(!events)return false;for(i=0;i<config->event_count;++i){const ui_data_alarm_event_t *item=&config->events[i];if(!item->id||item->severity>2||item->timestamp>UINT64_C(9007199254740991)){ui_data_alarm_free_events(events,i);return false;}for(j=0;j<i;++j)if(events[j].id==item->id){ui_data_alarm_free_events(events,i);return false;}events[i]=*item;events[i].text=ui_data_copy(item->text,512);if(!events[i].text){ui_data_alarm_free_events(events,i);return false;}if(item->id==config->selected)selected=true;}if(!selected){ui_data_alarm_free_events(events,config->event_count);return false;}ui_data_alarm_free_events(state->events,state->count);state->events=events;state->count=config->event_count;state->capacity=config->capacity;state->filter_value=config->filter;state->selected=config->selected;lv_label_set_text(state->title,config->title);lv_dropdown_set_selected(state->filter,config->filter);lv_obj_scroll_to_y(state->view,0,LV_ANIM_OFF);ui_data_alarm_refresh(state);return true;}
UI_DATA_INLINE uint32_t ui_data_alarm_get_selected(lv_obj_t *root){ui_data_alarm_state_t *state=ui_data_alarm_state(root);return state?state->selected:0;}
UI_DATA_INLINE bool ui_data_alarm_set_selected(lv_obj_t *root,uint32_t id){ui_data_alarm_state_t *state=ui_data_alarm_state(root);size_t i;if(!state)return false;if(id)for(i=0;i<state->count;++i){if(state->events[i].id==id)break;}else i=0;if(id&&i==state->count)return false;state->selected=id;ui_data_alarm_refresh(state);return true;}
UI_DATA_INLINE bool ui_data_alarm_can_select(lv_obj_t *root,uint32_t id){ui_data_alarm_state_t *state=ui_data_alarm_state(root);size_t i;if(!state)return false;if(!id)return true;for(i=0;i<state->count;++i)if(state->events[i].id==id)return true;return false;}
UI_DATA_INLINE unsigned ui_data_alarm_get_filter(lv_obj_t *root){ui_data_alarm_state_t *state=ui_data_alarm_state(root);return state?state->filter_value:0;}
UI_DATA_INLINE bool ui_data_alarm_set_filter(lv_obj_t *root,unsigned filter){ui_data_alarm_state_t *state=ui_data_alarm_state(root);if(!state||filter>2)return false;state->filter_value=filter;lv_dropdown_set_selected(state->filter,filter);lv_obj_scroll_to_y(state->view,0,LV_ANIM_OFF);ui_data_alarm_refresh(state);return true;}
UI_DATA_INLINE bool ui_data_alarm_append(lv_obj_t *root,const ui_data_alarm_event_t *event)
{ui_data_alarm_state_t *state=ui_data_alarm_state(root);ui_data_alarm_event_t item;size_t i;if(!state||!state->events||!event||!event->id||event->severity>2||event->timestamp>UINT64_C(9007199254740991))return false;item=*event;item.text=ui_data_copy(event->text,512);if(!item.text)return false;for(i=0;i<state->count;++i)if(state->events[i].id==event->id){lv_free((void*)state->events[i].text);state->events[i]=item;ui_data_alarm_refresh(state);return true;}if(state->count==state->capacity){if(state->selected==state->events[0].id)state->selected=0;lv_free((void*)state->events[0].text);memmove(state->events,state->events+1,sizeof *state->events*(state->count-1));--state->count;}state->events[state->count++]=item;ui_data_alarm_refresh(state);return true;}
UI_DATA_INLINE lv_obj_t *ui_data_alarm_part(lv_obj_t *root,const char *name){ui_data_alarm_state_t *state=ui_data_alarm_state(root);if(!state||!name)return NULL;return !strcmp(name,"Title")?state->title:!strcmp(name,"Filter")?state->filter:!strcmp(name,"List")?state->view:!strcmp(name,"Acknowledge")?state->ack:!strcmp(name,"Status")?state->status:NULL;}
#endif

#if UI_DATA_USE_SEARCHABLE_LIST
typedef struct {ui_data_base_t base;lv_obj_t *title,*query,*view,*spacer,*status;ui_data_row_t rows[UI_DATA_POOL_ROWS];ui_data_list_option_t *options;bool *selected;size_t count;unsigned visible_rows;bool multiple;char accepted_query[129];int32_t accepted_cursor;} ui_data_list_state_t;
UI_DATA_INLINE ui_data_list_state_t *ui_data_list_state(lv_obj_t *root){return ui_data_is(root,UI_DATA_LIST)?(ui_data_list_state_t*)ui_data_base(root):NULL;}
UI_DATA_INLINE bool ui_data_list_is(lv_obj_t *root){return ui_data_list_state(root)!=NULL;}
UI_DATA_INLINE bool ui_data_list_match(ui_data_list_state_t *state,size_t index){const char *query=state->accepted_query;return ui_data_contains(state->options[index].text,query)||ui_data_contains(state->options[index].description,query);}
UI_DATA_INLINE void ui_data_list_refresh(ui_data_list_state_t *state)
{size_t i,matches=0,selected=0,first=(size_t)(lv_obj_get_scroll_y(state->view)>0?lv_obj_get_scroll_y(state->view)/ui_data_row_height(state->base.root):0),at=0,slot=0;char text[640],status[96];lv_obj_set_style_max_height(state->view,(int32_t)state->visible_rows*ui_data_row_height(state->base.root),LV_PART_MAIN);for(i=0;i<state->count;++i){if(ui_data_list_match(state,i))++matches;if(state->selected[i])++selected;}lv_obj_set_height(state->spacer,(int32_t)(matches?matches*ui_data_row_height(state->base.root):1));for(i=0;i<UI_DATA_POOL_ROWS;++i){state->rows[i].item=SIZE_MAX;lv_obj_set_hidden(state->rows[i].button,true);}for(i=0;i<state->count&&slot<state->visible_rows+1;++i){ui_data_row_t *row;ui_data_list_option_t *item;if(!ui_data_list_match(state,i))continue;if(at++<first)continue;row=&state->rows[slot++];item=&state->options[i];row->item=i;lv_obj_set_height(row->button,ui_data_row_height(state->base.root)-4);lv_obj_set_pos(row->button,0,(int32_t)((at-1)*ui_data_row_height(state->base.root)));lv_obj_set_hidden(row->button,false);snprintf(text,sizeof text,"%s%s%s%s",state->selected[i]?"[x] ":state->multiple?"[ ] ":"",item->icon&&*item->icon?item->icon:"",item->icon&&*item->icon?" ":"",item->text);lv_label_set_text(row->text,text);lv_label_set_text(row->description,item->description);lv_obj_set_style_border_width(row->button,state->selected[i]?2:0,LV_PART_MAIN);lv_obj_set_style_border_color(row->button,lv_color_hex(0x89dbad),LV_PART_MAIN);lv_obj_set_state(row->button,LV_STATE_DISABLED,item->disabled);lv_obj_set_flag(row->button,LV_OBJ_FLAG_CLICKABLE,state->base.interactive&&!item->disabled);}snprintf(status,sizeof status,"%u of %u items | %u selected",(unsigned)matches,(unsigned)state->count,(unsigned)selected);lv_label_set_text(state->status,status);}
UI_DATA_INLINE void ui_data_list_row_event(lv_event_t *event)
{ui_data_list_state_t *state=(ui_data_list_state_t*)lv_event_get_user_data(event);size_t row,i;if(lv_event_get_code(event)!=LV_EVENT_CLICKED||!ui_data_editable(&state->base))return;for(row=0;row<UI_DATA_POOL_ROWS;++row)if(state->rows[row].button==lv_event_get_current_target_obj(event)){size_t index=state->rows[row].item;if(index>=state->count||state->options[index].disabled)return;if(state->multiple)state->selected[index]=!state->selected[index];else{for(i=0;i<state->count;++i)state->selected[i]=i==index;}ui_data_list_refresh(state);lv_obj_send_event(state->base.root,LV_EVENT_VALUE_CHANGED,NULL);return;}}
UI_DATA_INLINE void ui_data_list_query_event(lv_event_t *event)
{ui_data_list_state_t *state=(ui_data_list_state_t*)lv_event_get_user_data(event);const lv_event_code_t code=lv_event_get_code(event);const char *text;if(code!=LV_EVENT_INSERT&&code!=LV_EVENT_VALUE_CHANGED&&code!=LV_EVENT_READY&&code!=LV_EVENT_DEFOCUSED)return;if(!ui_data_editable(&state->base))return;if(code==LV_EVENT_INSERT){const char *insert=(const char*)lv_event_get_param(event);state->accepted_cursor=lv_textarea_get_cursor_pos(state->query);if(insert&&(unsigned char)insert[0]==LV_KEY_DEL&&!insert[1])return;if(!ui_data_query_valid(insert)||strlen(lv_textarea_get_text(state->query))+strlen(insert)>128)lv_textarea_set_insert_replace(state->query,"");return;}if(code==LV_EVENT_READY||code==LV_EVENT_DEFOCUSED){lv_obj_send_event(state->base.root,LV_EVENT_READY,NULL);return;}text=lv_textarea_get_text(state->query);if(!ui_data_query_valid(text)){state->base.busy=true;lv_textarea_set_text(state->query,state->accepted_query);lv_textarea_set_cursor_pos(state->query,state->accepted_cursor);state->base.busy=false;return;}memcpy(state->accepted_query,text,strlen(text)+1);state->accepted_cursor=lv_textarea_get_cursor_pos(state->query);lv_obj_scroll_to_y(state->view,0,LV_ANIM_OFF);ui_data_list_refresh(state);lv_obj_send_event(state->base.root,LV_EVENT_VALUE_CHANGED,NULL);}
UI_DATA_INLINE void ui_data_list_scroll(lv_event_t *event){ui_data_list_state_t *state=(ui_data_list_state_t*)lv_event_get_user_data(event);if(lv_event_get_code(event)==LV_EVENT_SCROLL&&!state->base.busy){state->base.busy=true;ui_data_list_refresh(state);state->base.busy=false;}}
UI_DATA_INLINE lv_obj_t *ui_data_list_create(lv_obj_t *parent)
{lv_obj_t *root=lv_obj_create(parent);ui_data_list_state_t *state=(ui_data_list_state_t*)lv_malloc_zeroed(sizeof *state);size_t i;if(!state){lv_obj_delete(root);return NULL;}state->base.kind=UI_DATA_LIST;state->base.root=root;state->base.interactive=true;state->visible_rows=5;lv_obj_add_event_cb(root,ui_data_delete,LV_EVENT_DELETE,state);ui_data_root_style(root,340,320);state->title=ui_data_label(root);state->query=lv_textarea_create(root);lv_textarea_set_one_line(state->query,true);lv_textarea_set_max_length(state->query,128);lv_textarea_set_placeholder_text(state->query,"Search items");lv_obj_set_size(state->query,LV_PCT(100),36);lv_obj_add_event_cb(state->query,ui_data_list_query_event,LV_EVENT_ALL,state);state->view=lv_obj_create(root);ui_data_view(state->view,&state->spacer);lv_obj_add_event_cb(state->view,ui_data_list_scroll,LV_EVENT_SCROLL,state);for(i=0;i<UI_DATA_POOL_ROWS;++i){ui_data_row_create(state->view,&state->rows[i]);lv_obj_add_event_cb(state->rows[i].button,ui_data_list_row_event,LV_EVENT_CLICKED,state);}state->status=ui_data_label(root);lv_obj_add_event_cb(root,ui_data_root_changed,LV_EVENT_ALL,state);return root;}
UI_DATA_INLINE void ui_data_list_free_options(ui_data_list_option_t *items,size_t count){size_t i;for(i=0;i<count;++i){lv_free((void*)items[i].text);lv_free((void*)items[i].description);lv_free((void*)items[i].icon);}lv_free(items);}
UI_DATA_INLINE bool ui_data_list_configure(lv_obj_t *root,const ui_data_list_config_t *config)
{ui_data_list_state_t *state=ui_data_list_state(root);ui_data_list_option_t *options;bool *selected;size_t i,j;if(!state||!config||config->visible_rows<3||config->visible_rows>12||config->option_count>4096||(config->option_count&&!config->options)||(config->selected_count&&!config->selected)||(!config->multiple&&config->selected_count>1)||!config->title||strlen(config->title)>256||!ui_data_query_valid(config->query))return false;options=(ui_data_list_option_t*)lv_malloc_zeroed(sizeof *options*(config->option_count?config->option_count:1));selected=(bool*)lv_malloc_zeroed(sizeof *selected*(config->option_count?config->option_count:1));if(!options||!selected){lv_free(options);lv_free(selected);return false;}for(i=0;i<config->option_count;++i){if(!config->options[i].id){ui_data_list_free_options(options,i);lv_free(selected);return false;}for(j=0;j<i;++j)if(options[j].id==config->options[i].id){ui_data_list_free_options(options,i);lv_free(selected);return false;}options[i]=config->options[i];options[i].text=ui_data_copy(config->options[i].text,256);options[i].description=ui_data_copy(config->options[i].description,256);options[i].icon=ui_data_copy(config->options[i].icon,32);if(!options[i].text||!options[i].description||!options[i].icon){ui_data_list_free_options(options,i+1);lv_free(selected);return false;}}
 for(i=0;i<config->selected_count;++i){for(j=0;j<config->option_count;++j)if(options[j].id==config->selected[i]&&!options[j].disabled)break;if(j==config->option_count||selected[j]){ui_data_list_free_options(options,config->option_count);lv_free(selected);return false;}selected[j]=true;}ui_data_list_free_options(state->options,state->count);lv_free(state->selected);state->options=options;state->selected=selected;state->count=config->option_count;state->multiple=config->multiple;state->visible_rows=config->visible_rows;lv_label_set_text(state->title,config->title);state->base.busy=true;memcpy(state->accepted_query,config->query,strlen(config->query)+1);lv_textarea_set_text(state->query,config->query);state->accepted_cursor=lv_textarea_get_cursor_pos(state->query);state->base.busy=false;lv_obj_scroll_to_y(state->view,0,LV_ANIM_OFF);ui_data_list_refresh(state);return true;}
UI_DATA_INLINE uint32_t ui_data_list_get_value(lv_obj_t *root){ui_data_list_state_t *state=ui_data_list_state(root);size_t i;if(!state)return 0;for(i=0;i<state->count;++i)if(state->selected[i])return state->options[i].id;return 0;}
UI_DATA_INLINE size_t ui_data_list_get_selected(lv_obj_t *root,uint32_t *ids,size_t capacity){ui_data_list_state_t *state=ui_data_list_state(root);size_t i,count=0;if(!state)return 0;for(i=0;i<state->count;++i)if(state->selected[i]){if(ids&&count<capacity)ids[count]=state->options[i].id;++count;}return count;}
UI_DATA_INLINE bool ui_data_list_set_selected(lv_obj_t *root,const uint32_t *ids,size_t count)
{ui_data_list_state_t *state=ui_data_list_state(root);size_t i,j;if(!state||(count&&!ids)||count>state->count||(!state->multiple&&count>1))return false;for(i=0;i<count;++i){for(j=0;j<state->count;++j)if(state->options[j].id==ids[i]&&!state->options[j].disabled)break;if(j==state->count)return false;for(j=0;j<i;++j)if(ids[j]==ids[i])return false;}for(i=0;i<state->count;++i){state->selected[i]=false;for(j=0;j<count;++j)if(state->options[i].id==ids[j])state->selected[i]=true;}ui_data_list_refresh(state);return true;}
UI_DATA_INLINE bool ui_data_list_set_value(lv_obj_t *root,uint32_t id){return ui_data_list_set_selected(root,id?&id:NULL,id?1:0);}
UI_DATA_INLINE bool ui_data_list_can_select(lv_obj_t *root,uint32_t id){ui_data_list_state_t *state=ui_data_list_state(root);size_t i;if(!state)return false;if(!id)return true;for(i=0;i<state->count;++i)if(state->options[i].id==id&&!state->options[i].disabled)return true;return false;}
UI_DATA_INLINE const char *ui_data_list_get_query(lv_obj_t *root){ui_data_list_state_t *state=ui_data_list_state(root);return state?state->accepted_query:"";}
UI_DATA_INLINE bool ui_data_list_set_query(lv_obj_t *root,const char *query){ui_data_list_state_t *state=ui_data_list_state(root);if(!state||!ui_data_query_valid(query))return false;if(!strcmp(state->accepted_query,query))return true;state->base.busy=true;memcpy(state->accepted_query,query,strlen(query)+1);lv_textarea_set_text(state->query,query);state->accepted_cursor=lv_textarea_get_cursor_pos(state->query);state->base.busy=false;lv_obj_scroll_to_y(state->view,0,LV_ANIM_OFF);ui_data_list_refresh(state);return true;}
UI_DATA_INLINE size_t ui_data_list_get_selection(lv_obj_t *root,char *output,size_t capacity)
{ui_data_list_state_t *state=ui_data_list_state(root);size_t i,used=0,count=0;char number[24];if(!state)return 0;
#define UI_DATA_SELECTION_PUT(ch) do {if(output&&used+1<capacity)output[used]=(ch);++used;}while(0)
 UI_DATA_SELECTION_PUT('[');for(i=0;i<state->count;++i)if(state->selected[i]){size_t j;if(count++)UI_DATA_SELECTION_PUT(',');snprintf(number,sizeof number,"%u",state->options[i].id);for(j=0;number[j];++j)UI_DATA_SELECTION_PUT(number[j]);}UI_DATA_SELECTION_PUT(']');if(output&&capacity)output[used<capacity?used:capacity-1]='\0';
#undef UI_DATA_SELECTION_PUT
 return used+1;}
UI_DATA_INLINE bool ui_data_list_parse_selection(ui_data_list_state_t *state,const char *text,uint32_t *ids,size_t *size)
{size_t count=0,i,j;const char *next=text;if(!state||!text)return false;for(i=0;i<65536&&text[i];++i){}if(i==65536)return false;while(*next==' ')++next;if(*next++!='[')return false;while(*next==' ')++next;if(*next!=']')for(;;){uint64_t id=0;if(*next<'0'||*next>'9'||count>=state->count)return false;while(*next>='0'&&*next<='9'){id=id*10+(unsigned)(*next++-'0');if(id>UINT32_MAX)return false;}if(!id)return false;for(i=0;i<state->count;++i)if(state->options[i].id==id&&!state->options[i].disabled)break;if(i==state->count)return false;for(j=0;j<count;++j)if(ids[j]==id)return false;ids[count++]=(uint32_t)id;while(*next==' ')++next;if(*next!=',')break;++next;while(*next==' ')++next;}if(*next++!=']')return false;while(*next==' ')++next;if(*next||(!state->multiple&&count>1))return false;*size=count;return true;}
UI_DATA_INLINE bool ui_data_list_accepts_selection(lv_obj_t *root,const char *text)
{ui_data_list_state_t *state=ui_data_list_state(root);uint32_t *ids;size_t count=0;bool result;if(!state)return false;ids=(uint32_t*)lv_malloc(sizeof *ids*(state->count?state->count:1));if(!ids)return false;result=ui_data_list_parse_selection(state,text,ids,&count);lv_free(ids);return result;}
UI_DATA_INLINE bool ui_data_list_accepts_canonical_selection(lv_obj_t *root,const char *text)
{ui_data_list_state_t *state=ui_data_list_state(root);uint32_t *ids;size_t count=0,i,j,previous=0;const char *next=text;bool result;if(!state||!text)return false;ids=(uint32_t*)lv_malloc(sizeof *ids*(state->count?state->count:1));if(!ids)return false;result=ui_data_list_parse_selection(state,text,ids,&count);if(result){if(*next++!='[')result=false;for(i=0;result&&i<count;++i){char number[24];size_t length;snprintf(number,sizeof number,"%u",ids[i]);length=strlen(number);if(strncmp(next,number,length)){result=false;break;}next+=length;if(i+1<count&&*next++!=','){result=false;break;}for(j=0;j<state->count;++j)if(state->options[j].id==ids[i])break;if(i&&j<=previous){result=false;break;}previous=j;}if(result&&(*next++!=']'||*next))result=false;}lv_free(ids);return result;}
UI_DATA_INLINE bool ui_data_list_set_selection(lv_obj_t *root,const char *text)
{ui_data_list_state_t *state=ui_data_list_state(root);uint32_t *ids;size_t count=0;bool result;if(!state)return false;ids=(uint32_t*)lv_malloc(sizeof *ids*(state->count?state->count:1));if(!ids)return false;result=ui_data_list_parse_selection(state,text,ids,&count)&&ui_data_list_set_selected(root,ids,count);lv_free(ids);return result;}
UI_DATA_INLINE lv_obj_t *ui_data_list_part(lv_obj_t *root,const char *name){ui_data_list_state_t *state=ui_data_list_state(root);if(!state||!name)return NULL;return !strcmp(name,"Title")?state->title:!strcmp(name,"Search")?state->query:!strcmp(name,"List")?state->view:!strcmp(name,"Status")?state->status:NULL;}
#endif

UI_DATA_INLINE lv_obj_t *ui_data_part(lv_obj_t *root,const char *name)
{
#if UI_DATA_USE_TELEMETRY_CARD
 if(ui_data_telemetry_is(root))return ui_data_telemetry_part(root,name);
#endif
#if UI_DATA_USE_LIVE_TREND
 if(ui_data_trend_is(root))return ui_data_trend_part(root,name);
#endif
#if UI_DATA_USE_ALARM_LIST
 if(ui_data_alarm_is(root))return ui_data_alarm_part(root,name);
#endif
#if UI_DATA_USE_SEARCHABLE_LIST
 if(ui_data_list_is(root))return ui_data_list_part(root,name);
#endif
 (void)root;(void)name;return NULL;}
UI_DATA_INLINE size_t ui_data_owned_bytes(lv_obj_t *root)
{ui_data_base_t *base=ui_data_base(root);if(!base)return 0;
#if UI_DATA_USE_TELEMETRY_CARD
 if(base->kind==UI_DATA_TELEMETRY){ui_data_telemetry_state_t *state=(ui_data_telemetry_state_t*)base;return sizeof *state+(state->unit?strlen(state->unit)+1:0);}
#endif
#if UI_DATA_USE_LIVE_TREND
 if(base->kind==UI_DATA_TREND){ui_data_trend_state_t *state=(ui_data_trend_state_t*)base;return sizeof *state+sizeof *state->samples*state->capacity+(state->unit?strlen(state->unit)+1:0);}
#endif
#if UI_DATA_USE_ALARM_LIST
 if(base->kind==UI_DATA_ALARM){ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)base;size_t i,total=sizeof *state+sizeof *state->events*state->capacity;for(i=0;i<state->count;++i)total+=strlen(state->events[i].text)+1;return total;}
#endif
#if UI_DATA_USE_SEARCHABLE_LIST
 if(base->kind==UI_DATA_LIST){ui_data_list_state_t *state=(ui_data_list_state_t*)base;size_t i,total=sizeof *state+(sizeof *state->options+sizeof *state->selected)*(state->count?state->count:1);for(i=0;i<state->count;++i)total+=strlen(state->options[i].text)+strlen(state->options[i].description)+strlen(state->options[i].icon)+3;return total;}
#endif
 return 0;}
UI_DATA_INLINE void ui_data_root_changed(lv_event_t *event)
{ui_data_base_t *base;int32_t line,height;uint32_t i;const lv_event_code_t code=lv_event_get_code(event);if((code!=LV_EVENT_STYLE_CHANGED&&code!=LV_EVENT_SIZE_CHANGED)||lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;base=(ui_data_base_t*)lv_event_get_user_data(event);if(base->busy)return;base->busy=true;for(i=0;i<lv_obj_get_child_count(base->root);++i)ui_data_apply_font(lv_obj_get_child(base->root,i),lv_obj_get_style_text_font(base->root,LV_PART_MAIN));line=lv_obj_get_style_text_font(base->root,LV_PART_MAIN)->line_height;height=line+20;if(height<36)height=36;
#if UI_DATA_USE_LIVE_TREND
 if(base->kind==UI_DATA_TREND){ui_data_trend_state_t *state=(ui_data_trend_state_t*)base;if(state->window)lv_obj_set_height(state->window,height);if(state->samples)ui_data_trend_refresh(state);}
#endif
#if UI_DATA_USE_ALARM_LIST
 if(base->kind==UI_DATA_ALARM){ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)base;if(state->filter)lv_obj_set_height(state->filter,height);if(state->ack)lv_obj_set_height(state->ack,height);if(state->events)ui_data_alarm_refresh(state);}
#endif
#if UI_DATA_USE_SEARCHABLE_LIST
 if(base->kind==UI_DATA_LIST){ui_data_list_state_t *state=(ui_data_list_state_t*)base;if(state->query)lv_obj_set_height(state->query,height);if(state->options)ui_data_list_refresh(state);}
#endif
 base->busy=false;}
/* A compound widget owns its arrangement. Restore it after applying authored
 * root styles, which may legitimately contain no layout properties. Geometry,
 * colors, padding and the selected root font remain authored values. */
UI_DATA_INLINE void ui_data_apply_font(lv_obj_t *object,const lv_font_t *font)
{uint32_t i;lv_obj_set_style_text_font(object,font,LV_PART_MAIN);for(i=0;i<lv_obj_get_child_count(object);++i)ui_data_apply_font(lv_obj_get_child(object,i),font);}
UI_DATA_INLINE void ui_data_refresh_layout(lv_obj_t *root)
{ui_data_base_t *base=ui_data_base(root);uint32_t i;bool busy;if(!base)return;busy=base->busy;base->busy=true;lv_obj_set_flex_flow(root,LV_FLEX_FLOW_COLUMN);for(i=0;i<lv_obj_get_child_count(root);++i)ui_data_apply_font(lv_obj_get_child(root,i),lv_obj_get_style_text_font(root,LV_PART_MAIN));base->busy=busy;lv_obj_update_layout(root);}
UI_DATA_INLINE void ui_data_delete(lv_event_t *event)
{ui_data_base_t *base=(ui_data_base_t*)lv_event_get_user_data(event);if(lv_event_get_code(event)!=LV_EVENT_DELETE)return;
#if UI_DATA_USE_TELEMETRY_CARD
 if(base->kind==UI_DATA_TELEMETRY){ui_data_telemetry_state_t *state=(ui_data_telemetry_state_t*)base;if(state->timer)lv_timer_delete(state->timer);lv_free(state->unit);}
#endif
#if UI_DATA_USE_LIVE_TREND
 if(base->kind==UI_DATA_TREND){ui_data_trend_state_t *state=(ui_data_trend_state_t*)base;lv_free(state->samples);lv_free(state->unit);}
#endif
#if UI_DATA_USE_ALARM_LIST
 if(base->kind==UI_DATA_ALARM){ui_data_alarm_state_t *state=(ui_data_alarm_state_t*)base;ui_data_alarm_free_events(state->events,state->count);}
#endif
#if UI_DATA_USE_SEARCHABLE_LIST
 if(base->kind==UI_DATA_LIST){ui_data_list_state_t *state=(ui_data_list_state_t*)base;ui_data_list_free_options(state->options,state->count);lv_free(state->selected);}
#endif
 lv_free(base);}
#else
UI_DATA_INLINE void ui_data_refresh_layout(lv_obj_t *root){(void)root;}
#endif
#endif



