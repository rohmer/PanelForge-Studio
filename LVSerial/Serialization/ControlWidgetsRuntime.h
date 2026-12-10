/* Portable, C99-compatible native control widgets. Include only the gates used
 * by the project. Programmatic setters are silent; user edits emit the root's
 * VALUE_CHANGED event and a finished countdown also emits READY. */
#ifndef UI_CONTROL_WIDGETS_RUNTIME_H
#define UI_CONTROL_WIDGETS_RUNTIME_H
#include <lvgl/lvgl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifndef UI_CONTROL_USE_WEEKLY_SCHEDULE
#define UI_CONTROL_USE_WEEKLY_SCHEDULE 0
#endif
#ifndef UI_CONTROL_USE_COUNTDOWN_TIMER
#define UI_CONTROL_USE_COUNTDOWN_TIMER 0
#endif
#ifndef UI_CONTROL_USE_COLOR_PICKER
#define UI_CONTROL_USE_COLOR_PICKER 0
#endif
#ifndef UI_CONTROL_USE_RICH_TEXT
#define UI_CONTROL_USE_RICH_TEXT 0
#endif
#ifdef __cplusplus
#define UI_CONTROL_INLINE inline
#else
#define UI_CONTROL_INLINE static inline
#endif

#define UI_CONTROL_MAX_PERIODS 16
#define UI_CONTROL_MAX_SPANS 64
#define UI_CONTROL_MAX_TEXT 16384
#define UI_CONTROL_MAX_SECONDS 604800u
enum {UI_CONTROL_SCHEDULE=1,UI_CONTROL_COUNTDOWN=2,UI_CONTROL_COLOR=3,UI_CONTROL_RICH=4};
typedef struct {uint8_t days;uint16_t start,end;bool enabled;} ui_control_period_t;
typedef struct {const char *text;uint32_t color;unsigned size;bool underline;const lv_font_t *font;} ui_control_span_t;

UI_CONTROL_INLINE bool ui_control_countdown_valid(uint32_t duration,uint32_t remaining)
{return duration>=1 && duration<=UI_CONTROL_MAX_SECONDS && remaining<=duration;}
UI_CONTROL_INLINE bool ui_control_schedule_valid_period(const ui_control_period_t *period)
{return period && period->days>0 && period->days<=127 && period->start<1440 && period->end<1440 && period->start!=period->end;}
UI_CONTROL_INLINE bool ui_control_rich_valid_size(unsigned size)
{return size==0 || size==14 || size==18 || size==24 || size==32;}
UI_CONTROL_INLINE bool ui_control_schedule_parse(const char *text,ui_control_period_t *periods,size_t capacity,size_t *count)
{
    const char *next=text;size_t length=0;
    if(!text || strlen(text)>1024)return false;
    while(*next){
        unsigned values[4]={0,0,0,0},field;
        ui_control_period_t period;
        if(length>=UI_CONTROL_MAX_PERIODS || (periods && length>=capacity))return false;
        for(field=0;field<4;++field){
            unsigned digits=0;const char *begin=next;
            while(*next>='0'&&*next<='9'){
                if(++digits>4)return false;
                values[field]=values[field]*10+(unsigned)(*next++-'0');
            }
            if(!digits || (digits>1&&*begin=='0') || (field<3 && *next++!=','))return false;
        }
        if(values[0]>127 || values[1]>1439 || values[2]>1439 || values[3]>1)return false;
        period.days=(uint8_t)values[0];period.start=(uint16_t)values[1];period.end=(uint16_t)values[2];period.enabled=values[3]!=0;
        if(!ui_control_schedule_valid_period(&period))return false;
        if(periods)periods[length]=period;
        ++length;
        if(*next && *next++!=';')return false;
        if(!*next && next>text && next[-1]==';')return false;
    }
    if(count)*count=length;
    return true;
}
UI_CONTROL_INLINE bool ui_control_schedule_valid_text(const char *text)
{return ui_control_schedule_parse(text,NULL,0,NULL);}

UI_CONTROL_INLINE const lv_font_t *ui_control_font(unsigned size)
{
    switch(size){
#if LV_FONT_MONTSERRAT_14
    case 14:return &lv_font_montserrat_14;
#endif
#if LV_FONT_MONTSERRAT_18
    case 18:return &lv_font_montserrat_18;
#endif
#if LV_FONT_MONTSERRAT_24
    case 24:return &lv_font_montserrat_24;
#endif
#if LV_FONT_MONTSERRAT_32
    case 32:return &lv_font_montserrat_32;
#endif
    default:return NULL;
    }
}

#if UI_CONTROL_USE_WEEKLY_SCHEDULE || UI_CONTROL_USE_COUNTDOWN_TIMER || UI_CONTROL_USE_COLOR_PICKER || UI_CONTROL_USE_RICH_TEXT
typedef struct {lv_obj_t *root;unsigned kind;bool interactive,updating,layouting;} ui_control_base_t;
typedef struct ui_control_schedule_state ui_control_schedule_state_t;
typedef struct {ui_control_schedule_state_t *owner;size_t index;lv_obj_t *row,*days[7],*hours[2],*minutes[2],*enabled,*remove;} ui_control_schedule_row_t;
struct ui_control_schedule_state {
    ui_control_base_t base;lv_obj_t *title,*enabled,*list,*add,*status;
    size_t count,maximum;bool enabled_value;
    ui_control_period_t periods[UI_CONTROL_MAX_PERIODS];ui_control_schedule_row_t rows[UI_CONTROL_MAX_PERIODS];
    char schedule[UI_CONTROL_MAX_PERIODS*18+1];
};
typedef struct {
    ui_control_base_t base;lv_obj_t *title,*display,*rollers[3],*start,*reset,*status;lv_timer_t *timer;
    uint32_t duration,remaining,last_tick;bool running,show_hours,disabled;
} ui_control_countdown_state_t;
typedef struct {
    ui_control_base_t base;lv_obj_t *preview,*hex,*mode,*sliders[4],*names[4],*values[4],*alpha_row,*swatches;
    uint32_t color,presets[16];size_t preset_count;bool show_alpha,hsv,disabled;
} ui_control_color_state_t;
typedef struct {
    ui_control_base_t base;lv_obj_t *text;ui_control_span_t spans[UI_CONTROL_MAX_SPANS];size_t count;
    char *joined;int align;bool wrap;
} ui_control_rich_state_t;

UI_CONTROL_INLINE void ui_control_delete(lv_event_t *event)
{
    ui_control_base_t *base=(ui_control_base_t *)lv_event_get_user_data(event);
#if UI_CONTROL_USE_COUNTDOWN_TIMER
    if(base->kind==UI_CONTROL_COUNTDOWN){ui_control_countdown_state_t *s=(ui_control_countdown_state_t *)base;if(s->timer)lv_timer_delete(s->timer);}
#endif
#if UI_CONTROL_USE_RICH_TEXT
    if(base->kind==UI_CONTROL_RICH){ui_control_rich_state_t *s=(ui_control_rich_state_t *)base;size_t i;for(i=0;i<s->count;++i)lv_free((void *)s->spans[i].text);lv_free(s->joined);}
#endif
    lv_free(base);
}
UI_CONTROL_INLINE ui_control_base_t *ui_control_state(lv_obj_t *root)
{
    uint32_t index;
    if(!root)return NULL;
    for(index=0;index<lv_obj_get_event_count(root);++index){lv_event_dsc_t *d=lv_obj_get_event_dsc(root,index);if(lv_event_dsc_get_cb(d)==ui_control_delete)return (ui_control_base_t *)lv_event_dsc_get_user_data(d);}
    return NULL;
}
UI_CONTROL_INLINE unsigned ui_control_kind(lv_obj_t *root){ui_control_base_t *s=ui_control_state(root);return s?s->kind:0;}
/* The root's child layout belongs to the composite control. A partial authored
 * style snapshot may remove local layout properties, so restore these without
 * replacing its outer geometry, padding, colors, or selected font. */
UI_CONTROL_INLINE void ui_control_refresh_layout(lv_obj_t *root)
{
#if UI_CONTROL_USE_WEEKLY_SCHEDULE || UI_CONTROL_USE_COUNTDOWN_TIMER || UI_CONTROL_USE_COLOR_PICKER
    ui_control_base_t *s=ui_control_state(root);if(!s)return;
    if(s->kind==UI_CONTROL_SCHEDULE||s->kind==UI_CONTROL_COUNTDOWN||s->kind==UI_CONTROL_COLOR)
        lv_obj_set_flex_flow(root,LV_FLEX_FLOW_COLUMN);
#else
    (void)root;
#endif
}
UI_CONTROL_INLINE void ui_control_apply_font(lv_obj_t *object,const lv_font_t *font)
{
    uint32_t i;lv_obj_set_style_text_font(object,font,LV_PART_MAIN);
#if UI_CONTROL_USE_COUNTDOWN_TIMER
    if(lv_obj_has_class(object,&lv_roller_class)){lv_obj_set_style_text_font(object,font,LV_PART_SELECTED);lv_roller_set_visible_row_count(object,3);}
#endif
    for(i=0;i<lv_obj_get_child_count(object);++i)ui_control_apply_font(lv_obj_get_child(object,i),font);
}
UI_CONTROL_INLINE void ui_control_style(lv_event_t *event)
{
    ui_control_base_t *state=(ui_control_base_t *)lv_event_get_user_data(event);uint32_t i;
    if(state->layouting||lv_event_get_target_obj(event)!=state->root)return;
    state->layouting=true;
    ui_control_refresh_layout(state->root);
    for(i=0;i<lv_obj_get_child_count(state->root);++i)ui_control_apply_font(lv_obj_get_child(state->root,i),lv_obj_get_style_text_font(state->root,LV_PART_MAIN));
    state->layouting=false;
}
UI_CONTROL_INLINE lv_obj_t *ui_control_create(lv_obj_t *parent,unsigned kind,size_t bytes)
{
    ui_control_base_t *state=(ui_control_base_t *)lv_malloc(bytes);lv_obj_t *root;
    if(!state)return NULL;
    memset(state,0,bytes);root=lv_obj_create(parent);if(!root){lv_free(state);return NULL;}
    state->root=root;state->kind=kind;state->interactive=true;
    lv_obj_add_event_cb(root,ui_control_delete,LV_EVENT_DELETE,state);
    lv_obj_add_event_cb(root,ui_control_style,LV_EVENT_STYLE_CHANGED,state);
    lv_obj_set_style_pad_all(root,12,LV_PART_MAIN);lv_obj_set_style_pad_row(root,8,LV_PART_MAIN);lv_obj_set_style_pad_column(root,8,LV_PART_MAIN);
#if UI_CONTROL_USE_WEEKLY_SCHEDULE || UI_CONTROL_USE_COUNTDOWN_TIMER || UI_CONTROL_USE_COLOR_PICKER
    lv_obj_set_flex_flow(root,LV_FLEX_FLOW_COLUMN);
#endif
    return root;
}
#if UI_CONTROL_USE_WEEKLY_SCHEDULE || UI_CONTROL_USE_COUNTDOWN_TIMER || UI_CONTROL_USE_COLOR_PICKER
UI_CONTROL_INLINE lv_obj_t *ui_control_row(lv_obj_t *parent)
{
    lv_obj_t *row=lv_obj_create(parent);lv_obj_remove_style_all(row);lv_obj_set_size(row,LV_PCT(100),LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(row,0,LV_PART_MAIN);lv_obj_set_style_pad_column(row,8,LV_PART_MAIN);
    lv_obj_set_style_border_width(row,0,LV_PART_MAIN);lv_obj_set_style_bg_opa(row,LV_OPA_TRANSP,LV_PART_MAIN);
    lv_obj_set_scrollable(row,false);lv_obj_set_flex_flow(row,LV_FLEX_FLOW_ROW_WRAP);lv_obj_set_flex_align(row,LV_FLEX_ALIGN_START,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);return row;
}
UI_CONTROL_INLINE lv_obj_t *ui_control_label(lv_obj_t *parent,const char *text)
{lv_obj_t *label=lv_label_create(parent);lv_label_set_text(label,text?text:"");return label;}
UI_CONTROL_INLINE lv_obj_t *ui_control_button(lv_obj_t *parent,const char *text)
{
    lv_obj_t *button=lv_button_create(parent);lv_obj_t *label=ui_control_label(button,text);
    lv_obj_set_height(button,34);lv_obj_set_style_shadow_width(button,0,LV_PART_MAIN);lv_obj_set_style_pad_all(button,6,LV_PART_MAIN);lv_obj_center(label);return button;
}
#endif
#if UI_CONTROL_USE_WEEKLY_SCHEDULE || UI_CONTROL_USE_COUNTDOWN_TIMER
UI_CONTROL_INLINE void ui_control_options(char *output,size_t capacity,unsigned maximum)
{
    unsigned i;size_t used=0;output[0]=0;for(i=0;i<=maximum;++i){int n=snprintf(output+used,capacity-used,"%s%02u",i?"\n":"",i);if(n<0||(size_t)n>=capacity-used)break;used+=(size_t)n;}
}
#endif
UI_CONTROL_INLINE void ui_control_clickables(lv_obj_t *object,bool interactive)
{
    uint32_t i;bool control=false;
#if LV_USE_BUTTON
    control=lv_obj_has_class(object,&lv_button_class);
#endif
#if UI_CONTROL_USE_WEEKLY_SCHEDULE
    control=control||lv_obj_has_class(object,&lv_dropdown_class)||lv_obj_has_class(object,&lv_switch_class);
#endif
#if UI_CONTROL_USE_COUNTDOWN_TIMER
    control=control||lv_obj_has_class(object,&lv_roller_class);
#endif
#if UI_CONTROL_USE_COLOR_PICKER
    control=control||lv_obj_has_class(object,&lv_slider_class)||lv_obj_has_class(object,&lv_textarea_class);
#endif
    if(control)lv_obj_set_clickable(object,interactive);
    for(i=0;i<lv_obj_get_child_count(object);++i)ui_control_clickables(lv_obj_get_child(object,i),interactive);
}

#if UI_CONTROL_USE_WEEKLY_SCHEDULE
UI_CONTROL_INLINE ui_control_schedule_state_t *ui_control_schedule_state(lv_obj_t *root)
{ui_control_base_t *s=ui_control_state(root);return s&&s->kind==UI_CONTROL_SCHEDULE?(ui_control_schedule_state_t *)s:NULL;}
UI_CONTROL_INLINE void ui_control_schedule_rebuild(ui_control_schedule_state_t *s);
UI_CONTROL_INLINE void ui_control_schedule_cache(ui_control_schedule_state_t *s)
{
    size_t i,used=0;s->schedule[0]=0;
    for(i=0;i<s->count;++i){ui_control_period_t *p=&s->periods[i];int n=snprintf(s->schedule+used,sizeof(s->schedule)-used,"%s%u,%u,%u,%u",i?";":"",(unsigned)p->days,(unsigned)p->start,(unsigned)p->end,p->enabled?1u:0u);if(n<0||(size_t)n>=sizeof(s->schedule)-used)break;used+=(size_t)n;}
}
UI_CONTROL_INLINE void ui_control_schedule_edit(lv_event_t *event)
{
    ui_control_schedule_row_t *row=(ui_control_schedule_row_t *)lv_event_get_user_data(event);ui_control_schedule_state_t *s=row->owner;
    lv_obj_t *target=lv_event_get_target_obj(event);ui_control_period_t value;unsigned i;
    if(s->base.updating||!s->base.interactive||row->index>=s->count)return;
    value=s->periods[row->index];
    for(i=0;i<7;++i)if(target==row->days[i]){
        value.days^=(uint8_t)(1u<<i);
        if(!value.days){lv_label_set_text(s->status,"Select at least one day.");return;}
        s->periods[row->index]=value;lv_obj_set_state(target,LV_STATE_CHECKED,(value.days&(1u<<i))!=0);
        ui_control_schedule_cache(s);lv_label_set_text(s->status,"");lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL);return;
    }
    if(target==row->remove){
        for(i=(unsigned)row->index+1;i<s->count;++i)s->periods[i-1]=s->periods[i];
        --s->count;
        ui_control_schedule_cache(s);ui_control_schedule_rebuild(s);lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL);return;
    }
    value.start=(uint16_t)(lv_dropdown_get_selected(row->hours[0])*60+lv_dropdown_get_selected(row->minutes[0]));
    value.end=(uint16_t)(lv_dropdown_get_selected(row->hours[1])*60+lv_dropdown_get_selected(row->minutes[1]));
    value.enabled=lv_obj_has_state(row->enabled,LV_STATE_CHECKED);
    if(!ui_control_schedule_valid_period(&value)){
        s->base.updating=true;lv_dropdown_set_selected(row->hours[0],s->periods[row->index].start/60);lv_dropdown_set_selected(row->minutes[0],s->periods[row->index].start%60);
        lv_dropdown_set_selected(row->hours[1],s->periods[row->index].end/60);lv_dropdown_set_selected(row->minutes[1],s->periods[row->index].end%60);s->base.updating=false;
        lv_label_set_text(s->status,"Start and end times must differ.");return;
    }
    s->periods[row->index]=value;ui_control_schedule_cache(s);lv_label_set_text(s->status,"");lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL);
}
UI_CONTROL_INLINE void ui_control_schedule_add(lv_event_t *event)
{
    ui_control_schedule_state_t *s=(ui_control_schedule_state_t *)lv_event_get_user_data(event);
    if(s->base.updating||!s->base.interactive||s->count>=s->maximum)return;
    s->periods[s->count].days=31;s->periods[s->count].start=480;s->periods[s->count].end=1080;s->periods[s->count].enabled=true;++s->count;
    ui_control_schedule_cache(s);ui_control_schedule_rebuild(s);lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL);
}
UI_CONTROL_INLINE void ui_control_schedule_enabled_event(lv_event_t *event)
{
    ui_control_schedule_state_t *s=(ui_control_schedule_state_t *)lv_event_get_user_data(event);
    if(s->base.updating||!s->base.interactive)return;
    s->enabled_value=lv_obj_has_state(s->enabled,LV_STATE_CHECKED);lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL);
}
UI_CONTROL_INLINE void ui_control_schedule_rebuild(ui_control_schedule_state_t *s)
{
    static const char *days[]={"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};char hours[80],minutes[200];size_t i;unsigned j,k;
    s->base.updating=true;lv_obj_clean(s->list);ui_control_options(hours,sizeof hours,23);ui_control_options(minutes,sizeof minutes,59);
    for(i=0;i<s->count;++i){
        ui_control_schedule_row_t *r=&s->rows[i];lv_obj_t *dayline,*line;r->owner=s;r->index=i;
        r->row=lv_obj_create(s->list);lv_obj_set_size(r->row,LV_PCT(100),LV_SIZE_CONTENT);lv_obj_set_flex_flow(r->row,LV_FLEX_FLOW_COLUMN);lv_obj_set_style_pad_all(r->row,8,LV_PART_MAIN);lv_obj_set_style_pad_row(r->row,6,LV_PART_MAIN);lv_obj_set_scrollable(r->row,false);
        dayline=ui_control_row(r->row);lv_obj_set_style_pad_column(dayline,3,LV_PART_MAIN);
        for(j=0;j<7;++j){r->days[j]=ui_control_button(dayline,days[j]);lv_obj_set_width(r->days[j],44);lv_obj_set_style_min_width(r->days[j],0,LV_PART_MAIN);lv_obj_set_state(r->days[j],LV_STATE_CHECKED,(s->periods[i].days&(1u<<j))!=0);lv_obj_add_event_cb(r->days[j],ui_control_schedule_edit,LV_EVENT_CLICKED,r);}
        line=ui_control_row(r->row);lv_obj_set_style_pad_column(line,5,LV_PART_MAIN);
        for(k=0;k<2;++k){
            ui_control_label(line,k?"to":"From");r->hours[k]=lv_dropdown_create(line);r->minutes[k]=lv_dropdown_create(line);
            lv_dropdown_set_options(r->hours[k],hours);lv_dropdown_set_options(r->minutes[k],minutes);lv_obj_set_size(r->hours[k],56,34);lv_obj_set_size(r->minutes[k],56,34);
            lv_dropdown_set_symbol(r->hours[k],"v");lv_dropdown_set_symbol(r->minutes[k],"v");
            lv_dropdown_set_selected(r->hours[k],(k?s->periods[i].end:s->periods[i].start)/60);lv_dropdown_set_selected(r->minutes[k],(k?s->periods[i].end:s->periods[i].start)%60);
            lv_obj_add_event_cb(r->hours[k],ui_control_schedule_edit,LV_EVENT_VALUE_CHANGED,r);lv_obj_add_event_cb(r->minutes[k],ui_control_schedule_edit,LV_EVENT_VALUE_CHANGED,r);
        }
        r->enabled=lv_switch_create(line);lv_obj_set_size(r->enabled,42,24);lv_obj_set_state(r->enabled,LV_STATE_CHECKED,s->periods[i].enabled);lv_obj_add_event_cb(r->enabled,ui_control_schedule_edit,LV_EVENT_VALUE_CHANGED,r);
        r->remove=ui_control_button(line,"Remove");lv_obj_add_event_cb(r->remove,ui_control_schedule_edit,LV_EVENT_CLICKED,r);
    }
    lv_obj_set_state(s->add,LV_STATE_DISABLED,s->count>=s->maximum);ui_control_clickables(s->list,s->base.interactive);ui_control_apply_font(s->list,lv_obj_get_style_text_font(s->base.root,LV_PART_MAIN));s->base.updating=false;
}
UI_CONTROL_INLINE lv_obj_t *ui_control_schedule_create(lv_obj_t *parent)
{
    lv_obj_t *root=ui_control_create(parent,UI_CONTROL_SCHEDULE,sizeof(ui_control_schedule_state_t)),*header;ui_control_schedule_state_t *s;
    if(!root)return NULL;
    s=ui_control_schedule_state(root);lv_obj_set_size(root,580,320);header=ui_control_row(root);lv_obj_set_flex_flow(header,LV_FLEX_FLOW_ROW);
    s->title=ui_control_label(header,"Weekly schedule");lv_obj_set_flex_grow(s->title,1);s->enabled=lv_switch_create(header);lv_obj_set_size(s->enabled,46,26);lv_obj_add_event_cb(s->enabled,ui_control_schedule_enabled_event,LV_EVENT_VALUE_CHANGED,s);
    s->list=lv_obj_create(root);lv_obj_remove_style_all(s->list);lv_obj_set_size(s->list,LV_PCT(100),0);lv_obj_set_flex_grow(s->list,1);lv_obj_set_style_pad_all(s->list,0,LV_PART_MAIN);lv_obj_set_style_border_width(s->list,0,LV_PART_MAIN);lv_obj_set_style_bg_opa(s->list,LV_OPA_TRANSP,LV_PART_MAIN);lv_obj_set_flex_flow(s->list,LV_FLEX_FLOW_COLUMN);lv_obj_set_scroll_dir(s->list,LV_DIR_VER);
    s->add=ui_control_button(root,"Add period");lv_obj_add_event_cb(s->add,ui_control_schedule_add,LV_EVENT_CLICKED,s);s->status=ui_control_label(root,"");lv_obj_set_width(s->status,LV_PCT(100));s->maximum=8;return root;
}
UI_CONTROL_INLINE bool ui_control_schedule_configure(lv_obj_t *root,const char *title,bool enabled,const ui_control_period_t *periods,size_t count,size_t maximum)
{
    ui_control_schedule_state_t *s=ui_control_schedule_state(root);size_t i;
    if(!s||!title||strlen(title)>128||maximum<1||maximum>UI_CONTROL_MAX_PERIODS||count>maximum||(count&&!periods))return false;
    for(i=0;i<count;++i)if(!ui_control_schedule_valid_period(&periods[i]))return false;
    s->enabled_value=enabled;s->maximum=maximum;s->count=count;for(i=0;i<count;++i)s->periods[i]=periods[i];
    s->base.updating=true;lv_label_set_text(s->title,title);lv_obj_set_state(s->enabled,LV_STATE_CHECKED,enabled);s->base.updating=false;ui_control_schedule_cache(s);ui_control_schedule_rebuild(s);return true;
}
UI_CONTROL_INLINE bool ui_control_schedule_set_enabled(lv_obj_t *root,bool enabled)
{ui_control_schedule_state_t *s=ui_control_schedule_state(root);if(!s)return false;s->base.updating=true;s->enabled_value=enabled;lv_obj_set_state(s->enabled,LV_STATE_CHECKED,enabled);s->base.updating=false;return true;}
UI_CONTROL_INLINE bool ui_control_schedule_get_enabled(lv_obj_t *root){ui_control_schedule_state_t *s=ui_control_schedule_state(root);return s&&s->enabled_value;}
UI_CONTROL_INLINE size_t ui_control_schedule_period_count(lv_obj_t *root){ui_control_schedule_state_t *s=ui_control_schedule_state(root);return s?s->count:0;}
UI_CONTROL_INLINE bool ui_control_schedule_get_period(lv_obj_t *root,size_t index,ui_control_period_t *period)
{ui_control_schedule_state_t *s=ui_control_schedule_state(root);if(!s||!period||index>=s->count)return false;*period=s->periods[index];return true;}
UI_CONTROL_INLINE const char *ui_control_schedule_get_schedule(lv_obj_t *root){ui_control_schedule_state_t *s=ui_control_schedule_state(root);return s?s->schedule:"";}
UI_CONTROL_INLINE bool ui_control_schedule_accepts_text(lv_obj_t *root,const char *text)
{ui_control_schedule_state_t *s=ui_control_schedule_state(root);size_t count=0;return s&&ui_control_schedule_parse(text,NULL,0,&count)&&count<=s->maximum;}
UI_CONTROL_INLINE bool ui_control_schedule_set_schedule(lv_obj_t *root,const char *text)
{
    ui_control_schedule_state_t *s=ui_control_schedule_state(root);ui_control_period_t periods[UI_CONTROL_MAX_PERIODS];size_t count=0,i;
    if(!s||!ui_control_schedule_parse(text,periods,UI_CONTROL_MAX_PERIODS,&count)||count>s->maximum)return false;
    s->count=count;for(i=0;i<count;++i)s->periods[i]=periods[i];ui_control_schedule_cache(s);ui_control_schedule_rebuild(s);return true;
}
#endif

#if UI_CONTROL_USE_COUNTDOWN_TIMER
UI_CONTROL_INLINE ui_control_countdown_state_t *ui_control_countdown_state(lv_obj_t *root)
{ui_control_base_t *s=ui_control_state(root);return s&&s->kind==UI_CONTROL_COUNTDOWN?(ui_control_countdown_state_t *)s:NULL;}
UI_CONTROL_INLINE void ui_control_countdown_refresh(ui_control_countdown_state_t *s)
{
    char text[40];uint32_t hours=s->remaining/3600,minutes=s->remaining/60%60,seconds=s->remaining%60;
    if(s->show_hours)snprintf(text,sizeof text,"%02lu:%02lu:%02lu",(unsigned long)hours,(unsigned long)minutes,(unsigned long)seconds);
    else snprintf(text,sizeof text,"%02lu:%02lu",(unsigned long)(s->remaining/60),(unsigned long)seconds);
    lv_label_set_text(s->display,text);lv_label_set_text(lv_obj_get_child(s->start,0),s->running?"Pause":"Start");
    s->base.updating=true;lv_roller_set_selected(s->rollers[0],s->duration/3600,LV_ANIM_OFF);lv_roller_set_selected(s->rollers[1],s->duration/60%60,LV_ANIM_OFF);lv_roller_set_selected(s->rollers[2],s->duration%60,LV_ANIM_OFF);s->base.updating=false;
    {unsigned i;for(i=0;i<3;++i)lv_obj_set_state(s->rollers[i],LV_STATE_DISABLED,s->disabled||s->running);}
    lv_obj_set_state(s->base.root,LV_STATE_DISABLED,s->disabled);lv_obj_set_state(s->start,LV_STATE_DISABLED,s->disabled);lv_obj_set_state(s->reset,LV_STATE_DISABLED,s->disabled);
    if(s->timer){if(s->running&&s->base.interactive)lv_timer_resume(s->timer);else lv_timer_pause(s->timer);}
}
UI_CONTROL_INLINE void ui_control_countdown_tick(lv_timer_t *timer)
{
    ui_control_countdown_state_t *s=(ui_control_countdown_state_t *)lv_timer_get_user_data(timer);uint32_t now=lv_tick_get(),elapsed;lv_obj_t *root=s->base.root;bool finished;
    if(!s->running||!s->base.interactive){s->last_tick=now;return;}
    elapsed=(uint32_t)(now-s->last_tick)/1000;if(!elapsed)return;s->last_tick+=elapsed*1000;
    finished=elapsed>=s->remaining;s->remaining=finished?0:s->remaining-elapsed;if(finished)s->running=false;
    ui_control_countdown_refresh(s);
    if(lv_obj_send_event(root,LV_EVENT_VALUE_CHANGED,NULL)!=LV_RESULT_OK)return;
    if(finished)lv_obj_send_event(root,LV_EVENT_READY,NULL);
}
UI_CONTROL_INLINE bool ui_control_countdown_set_running(lv_obj_t *root,bool running)
{ui_control_countdown_state_t *s=ui_control_countdown_state(root);if(!s||(running&&!s->remaining))return false;s->running=running;s->last_tick=lv_tick_get();ui_control_countdown_refresh(s);return true;}
UI_CONTROL_INLINE bool ui_control_countdown_set_duration(lv_obj_t *root,uint32_t duration)
{ui_control_countdown_state_t *s=ui_control_countdown_state(root);if(!s||!ui_control_countdown_valid(duration,0))return false;if(s->duration==duration)return true;s->duration=duration;s->remaining=duration;s->running=false;s->last_tick=lv_tick_get();ui_control_countdown_refresh(s);return true;}
UI_CONTROL_INLINE bool ui_control_countdown_set_remaining(lv_obj_t *root,uint32_t remaining)
{ui_control_countdown_state_t *s=ui_control_countdown_state(root);if(!s||!ui_control_countdown_valid(s->duration,remaining))return false;s->remaining=remaining;if(!remaining)s->running=false;s->last_tick=lv_tick_get();ui_control_countdown_refresh(s);return true;}
UI_CONTROL_INLINE uint32_t ui_control_countdown_get_duration(lv_obj_t *root){ui_control_countdown_state_t *s=ui_control_countdown_state(root);return s?s->duration:0;}
UI_CONTROL_INLINE uint32_t ui_control_countdown_get_remaining(lv_obj_t *root){ui_control_countdown_state_t *s=ui_control_countdown_state(root);return s?s->remaining:0;}
UI_CONTROL_INLINE bool ui_control_countdown_get_running(lv_obj_t *root){ui_control_countdown_state_t *s=ui_control_countdown_state(root);return s&&s->running;}
UI_CONTROL_INLINE void ui_control_countdown_action(lv_event_t *event)
{
    ui_control_countdown_state_t *s=(ui_control_countdown_state_t *)lv_event_get_user_data(event);lv_obj_t *target=lv_event_get_target_obj(event);uint32_t duration;
    if(s->base.updating||!s->base.interactive||s->disabled)return;
    if(target==s->start){if(!s->remaining)s->remaining=s->duration;s->running=!s->running;s->last_tick=lv_tick_get();}
    else if(target==s->reset){s->remaining=s->duration;s->running=false;}
    else {
        duration=lv_roller_get_selected(s->rollers[0])*3600+lv_roller_get_selected(s->rollers[1])*60+lv_roller_get_selected(s->rollers[2]);
        if(s->running||!ui_control_countdown_valid(duration,duration)){ui_control_countdown_refresh(s);lv_label_set_text(s->status,"Choose a duration from 1 second to 7 days.");return;}
        s->duration=duration;s->remaining=duration;
    }
    lv_label_set_text(s->status,"");ui_control_countdown_refresh(s);
    if(lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL)!=LV_RESULT_OK)return;
    lv_obj_send_event(s->base.root,LV_EVENT_READY,NULL);
}
UI_CONTROL_INLINE lv_obj_t *ui_control_countdown_create(lv_obj_t *parent)
{
    lv_obj_t *root=ui_control_create(parent,UI_CONTROL_COUNTDOWN,sizeof(ui_control_countdown_state_t)),*line;ui_control_countdown_state_t *s;char hours[700],minutes[200];unsigned i;
    if(!root)return NULL;
    s=ui_control_countdown_state(root);lv_obj_set_size(root,320,300);
    s->title=ui_control_label(root,"Countdown");s->display=ui_control_label(root,"00:05:00");lv_obj_set_width(s->display,LV_PCT(100));lv_obj_set_style_text_align(s->display,LV_TEXT_ALIGN_CENTER,LV_PART_MAIN);
    ui_control_label(root,"Duration (hours : minutes : seconds)");line=ui_control_row(root);lv_obj_set_flex_flow(line,LV_FLEX_FLOW_ROW);lv_obj_set_flex_align(line,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
    ui_control_options(hours,sizeof hours,168);ui_control_options(minutes,sizeof minutes,59);
    for(i=0;i<3;++i){s->rollers[i]=lv_roller_create(line);lv_roller_set_options(s->rollers[i],i?minutes:hours,LV_ROLLER_MODE_NORMAL);lv_roller_set_visible_row_count(s->rollers[i],3);lv_obj_set_width(s->rollers[i],66);lv_obj_add_event_cb(s->rollers[i],ui_control_countdown_action,LV_EVENT_VALUE_CHANGED,s);if(i<2)ui_control_label(line,":");}
    line=ui_control_row(root);s->start=ui_control_button(line,"Start");s->reset=ui_control_button(line,"Reset");lv_obj_set_flex_grow(s->start,1);lv_obj_set_flex_grow(s->reset,1);lv_obj_add_event_cb(s->start,ui_control_countdown_action,LV_EVENT_CLICKED,s);lv_obj_add_event_cb(s->reset,ui_control_countdown_action,LV_EVENT_CLICKED,s);
    s->status=ui_control_label(root,"");lv_obj_set_width(s->status,LV_PCT(100));s->timer=lv_timer_create(ui_control_countdown_tick,1000,s);if(!s->timer){lv_obj_delete(root);return NULL;}lv_timer_pause(s->timer);s->duration=300;s->remaining=300;s->show_hours=true;ui_control_countdown_refresh(s);return root;
}
UI_CONTROL_INLINE bool ui_control_countdown_configure(lv_obj_t *root,const char *title,uint32_t duration,uint32_t remaining,bool running,bool show_hours,bool disabled)
{
    ui_control_countdown_state_t *s=ui_control_countdown_state(root);if(!s||!title||strlen(title)>128||!ui_control_countdown_valid(duration,remaining)||(running&&!remaining))return false;
    s->duration=duration;s->remaining=remaining;s->running=running;s->show_hours=show_hours;s->disabled=disabled;s->last_tick=lv_tick_get();lv_label_set_text(s->title,title);ui_control_countdown_refresh(s);return true;
}
#endif

#if UI_CONTROL_USE_COLOR_PICKER
UI_CONTROL_INLINE ui_control_color_state_t *ui_control_color_state(lv_obj_t *root)
{ui_control_base_t *s=ui_control_state(root);return s&&s->kind==UI_CONTROL_COLOR?(ui_control_color_state_t *)s:NULL;}
UI_CONTROL_INLINE bool ui_control_color_parse(const char *text,bool alpha,uint32_t *out)
{
    size_t i,length;uint32_t value=0;if(!text)return false;if(*text=='#')++text;length=strlen(text);if(length!=(alpha?8u:6u))return false;
    for(i=0;i<length;++i){unsigned digit;char c=text[i];if(c>='0'&&c<='9')digit=(unsigned)(c-'0');else if(c>='a'&&c<='f')digit=(unsigned)(c-'a')+10;else if(c>='A'&&c<='F')digit=(unsigned)(c-'A')+10;else return false;value=(value<<4)|digit;}
    if(out)*out=alpha?(value>>8)|((value&255u)<<24):value|0xff000000u;
    return true;
}
UI_CONTROL_INLINE void ui_control_color_refresh(ui_control_color_state_t *s)
{
    char text[24];unsigned channels[4],i;lv_color_t rgb=lv_color_hex(s->color&0xffffffu);lv_color_hsv_t hsv=lv_color_to_hsv(rgb);
    s->base.updating=true;
    channels[0]=s->hsv?hsv.h:(s->color>>16)&255;channels[1]=s->hsv?hsv.s:(s->color>>8)&255;channels[2]=s->hsv?hsv.v:s->color&255;channels[3]=s->color>>24;
    for(i=0;i<4;++i){const char *name=i==3?"A":s->hsv?(i==0?"H":i==1?"S":"V"):(i==0?"R":i==1?"G":"B");lv_label_set_text(s->names[i],name);lv_slider_set_range(s->sliders[i],0,s->hsv&&i<3?(i==0?359:100):255);lv_slider_set_value(s->sliders[i],(int32_t)channels[i],LV_ANIM_OFF);snprintf(text,sizeof text,"%u",channels[i]);lv_label_set_text(s->values[i],text);}
    lv_obj_set_hidden(s->alpha_row,!s->show_alpha);
    lv_obj_set_style_bg_color(s->preview,rgb,LV_PART_MAIN);lv_obj_set_style_bg_opa(s->preview,(lv_opa_t)(s->show_alpha?s->color>>24:255),LV_PART_MAIN);
    if(s->show_alpha)snprintf(text,sizeof text,"#%06lX%02lX",(unsigned long)(s->color&0xffffffu),(unsigned long)(s->color>>24));else snprintf(text,sizeof text,"#%06lX",(unsigned long)(s->color&0xffffffu));
    lv_textarea_set_max_length(s->hex,s->show_alpha?9:7);lv_textarea_set_text(s->hex,text);lv_label_set_text(lv_obj_get_child(s->mode,0),s->hsv?"HSV":"RGB");s->base.updating=false;
}
UI_CONTROL_INLINE bool ui_control_color_set_value(lv_obj_t *root,uint32_t color)
{ui_control_color_state_t *s=ui_control_color_state(root);if(!s)return false;s->color=s->show_alpha?color:color|0xff000000u;ui_control_color_refresh(s);return true;}
UI_CONTROL_INLINE uint32_t ui_control_color_get_value(lv_obj_t *root){ui_control_color_state_t *s=ui_control_color_state(root);return s?s->color:0;}
UI_CONTROL_INLINE bool ui_control_color_get_show_alpha(lv_obj_t *root){ui_control_color_state_t *s=ui_control_color_state(root);return s&&s->show_alpha;}
UI_CONTROL_INLINE void ui_control_color_edit(lv_event_t *event)
{
    ui_control_color_state_t *s=(ui_control_color_state_t *)lv_event_get_user_data(event);lv_obj_t *target=lv_event_get_target_obj(event);unsigned i;uint32_t value=s->color;lv_event_code_t code=lv_event_get_code(event);
    if(s->base.updating||!s->base.interactive||s->disabled)return;
    if(code==LV_EVENT_RELEASED){lv_obj_send_event(s->base.root,LV_EVENT_READY,NULL);return;}
    if(target==s->hex){if(code!=LV_EVENT_READY&&code!=LV_EVENT_DEFOCUSED)return;if(!ui_control_color_parse(lv_textarea_get_text(s->hex),s->show_alpha,&value)){ui_control_color_refresh(s);return;}}
    else if(target==s->mode){s->hsv=!s->hsv;ui_control_color_refresh(s);lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL);return;}
    else {
        if(s->hsv){lv_color_t rgb=lv_color_hsv_to_rgb((uint16_t)lv_slider_get_value(s->sliders[0]),(uint8_t)lv_slider_get_value(s->sliders[1]),(uint8_t)lv_slider_get_value(s->sliders[2]));value=lv_color_to_u32(rgb)&0xffffffu;}
        else value=((uint32_t)lv_slider_get_value(s->sliders[0])<<16)|((uint32_t)lv_slider_get_value(s->sliders[1])<<8)|(uint32_t)lv_slider_get_value(s->sliders[2]);
        value|=(uint32_t)(s->show_alpha?lv_slider_get_value(s->sliders[3]):255)<<24;
        for(i=0;i<s->preset_count;++i)if(target==lv_obj_get_child(s->swatches,(int32_t)i)){value=s->presets[i];break;}
    }
    ui_control_color_set_value(s->base.root,value);
    if(lv_obj_send_event(s->base.root,LV_EVENT_VALUE_CHANGED,NULL)!=LV_RESULT_OK)return;
    if(target==s->hex||code==LV_EVENT_CLICKED)lv_obj_send_event(s->base.root,LV_EVENT_READY,NULL);
}
UI_CONTROL_INLINE lv_obj_t *ui_control_color_create(lv_obj_t *parent)
{
    lv_obj_t *root=ui_control_create(parent,UI_CONTROL_COLOR,sizeof(ui_control_color_state_t)),*line;ui_control_color_state_t *s;unsigned i;
    if(!root)return NULL;
    s=ui_control_color_state(root);lv_obj_set_size(root,340,300);
    line=ui_control_row(root);lv_obj_set_flex_flow(line,LV_FLEX_FLOW_ROW);s->preview=lv_obj_create(line);lv_obj_set_size(s->preview,44,38);lv_obj_set_style_border_width(s->preview,0,LV_PART_MAIN);lv_obj_set_scrollable(s->preview,false);
    s->hex=lv_textarea_create(line);lv_textarea_set_one_line(s->hex,true);lv_textarea_set_accepted_chars(s->hex,"#0123456789abcdefABCDEF");lv_obj_set_size(s->hex,0,38);lv_obj_set_flex_grow(s->hex,1);lv_obj_add_event_cb(s->hex,ui_control_color_edit,LV_EVENT_READY,s);lv_obj_add_event_cb(s->hex,ui_control_color_edit,LV_EVENT_DEFOCUSED,s);
    s->mode=ui_control_button(line,"RGB");lv_obj_add_event_cb(s->mode,ui_control_color_edit,LV_EVENT_CLICKED,s);
    for(i=0;i<4;++i){line=ui_control_row(root);lv_obj_set_flex_flow(line,LV_FLEX_FLOW_ROW);lv_obj_set_height(line,32);s->names[i]=ui_control_label(line,"");lv_obj_set_width(s->names[i],20);s->sliders[i]=lv_slider_create(line);lv_obj_set_size(s->sliders[i],0,8);lv_obj_set_flex_grow(s->sliders[i],1);s->values[i]=ui_control_label(line,"");lv_obj_set_width(s->values[i],34);lv_obj_set_style_text_align(s->values[i],LV_TEXT_ALIGN_RIGHT,LV_PART_MAIN);lv_obj_add_event_cb(s->sliders[i],ui_control_color_edit,LV_EVENT_VALUE_CHANGED,s);lv_obj_add_event_cb(s->sliders[i],ui_control_color_edit,LV_EVENT_RELEASED,s);if(i==3)s->alpha_row=line;}
    line=ui_control_row(root);s->swatches=line;lv_obj_set_style_pad_column(line,6,LV_PART_MAIN);s->color=0xff4caf50u;ui_control_color_refresh(s);return root;
}
UI_CONTROL_INLINE bool ui_control_color_configure(lv_obj_t *root,uint32_t color,bool show_alpha,bool hsv,const uint32_t *presets,size_t count,bool disabled)
{
    ui_control_color_state_t *s=ui_control_color_state(root);lv_obj_t *line;size_t i;char caption[8];
    if(!s||count>16||(count&&!presets))return false;
    s->show_alpha=show_alpha;s->hsv=hsv;s->disabled=disabled;s->color=show_alpha?color:color|0xff000000u;s->preset_count=count;
    line=s->swatches;lv_obj_clean(line);
    for(i=0;i<count;++i){lv_obj_t *button;s->presets[i]=show_alpha?presets[i]:presets[i]|0xff000000u;snprintf(caption,sizeof caption,"%u",(unsigned)i+1);button=ui_control_button(line,caption);lv_obj_set_size(button,30,30);lv_obj_set_style_bg_color(button,lv_color_hex(presets[i]&0xffffffu),LV_PART_MAIN);lv_obj_set_style_text_color(button,((presets[i]>>16&255)*299+(presets[i]>>8&255)*587+(presets[i]&255)*114)>128000?lv_color_black():lv_color_white(),LV_PART_MAIN);lv_obj_add_event_cb(button,ui_control_color_edit,LV_EVENT_CLICKED,s);}
    ui_control_clickables(root,s->base.interactive&&!disabled);lv_obj_set_state(root,LV_STATE_DISABLED,disabled);lv_obj_set_state(s->hex,LV_STATE_DISABLED,disabled);lv_obj_set_state(s->mode,LV_STATE_DISABLED,disabled);for(i=0;i<4;++i)lv_obj_set_state(s->sliders[i],LV_STATE_DISABLED,disabled);ui_control_color_refresh(s);return true;
}
#endif

#if UI_CONTROL_USE_RICH_TEXT
UI_CONTROL_INLINE ui_control_rich_state_t *ui_control_rich_state(lv_obj_t *root)
{ui_control_base_t *s=ui_control_state(root);return s&&s->kind==UI_CONTROL_RICH?(ui_control_rich_state_t *)s:NULL;}
UI_CONTROL_INLINE void ui_control_rich_layout(lv_event_t *event)
{
    ui_control_rich_state_t *s=(ui_control_rich_state_t *)lv_event_get_user_data(event);size_t i;
    if(s->base.layouting||lv_event_get_target_obj(event)!=s->base.root)return;
    s->base.layouting=true;
    lv_obj_set_size(s->text,s->wrap?LV_PCT(100):LV_SIZE_CONTENT,LV_SIZE_CONTENT);
    for(i=0;i<s->count;++i)if(!s->spans[i].font&&!s->spans[i].size){lv_span_t *span=lv_spangroup_get_child(s->text,(int32_t)i);if(span)lv_style_set_text_font(lv_span_get_style(span),lv_obj_get_style_text_font(s->base.root,LV_PART_MAIN));}
    lv_spangroup_refresh(s->text);s->base.layouting=false;
}
UI_CONTROL_INLINE lv_obj_t *ui_control_rich_create(lv_obj_t *parent)
{
    lv_obj_t *root=ui_control_create(parent,UI_CONTROL_RICH,sizeof(ui_control_rich_state_t));ui_control_rich_state_t *s;
    if(!root)return NULL;
    s=ui_control_rich_state(root);lv_obj_set_size(root,320,140);s->text=lv_spangroup_create(root);lv_obj_set_size(s->text,LV_PCT(100),LV_SIZE_CONTENT);lv_obj_set_scrollable(s->text,false);s->wrap=true;
    lv_obj_add_event_cb(root,ui_control_rich_layout,LV_EVENT_SIZE_CHANGED,s);lv_obj_add_event_cb(root,ui_control_rich_layout,LV_EVENT_STYLE_CHANGED,s);return root;
}
UI_CONTROL_INLINE bool ui_control_rich_configure(lv_obj_t *root,const ui_control_span_t *spans,size_t count,int align,bool wrap)
{
    ui_control_rich_state_t *s=ui_control_rich_state(root);ui_control_span_t copied[UI_CONTROL_MAX_SPANS];char *joined;size_t i,total=0,used=0;lv_obj_t *replacement;
    if(!s||count>UI_CONTROL_MAX_SPANS||(count&&!spans)||align<0||align>2)return false;
    memset(copied,0,sizeof copied);
    for(i=0;i<count;++i){size_t size;if(!spans[i].text||!ui_control_rich_valid_size(spans[i].size)||(!spans[i].font&&spans[i].size&&!ui_control_font(spans[i].size)))return false;size=strlen(spans[i].text);if(size>UI_CONTROL_MAX_TEXT-total)return false;total+=size;}
    joined=(char *)lv_malloc(total+1);if(!joined)return false;
    for(i=0;i<count;++i){size_t size=strlen(spans[i].text);copied[i]=spans[i];copied[i].text=(char *)lv_malloc(size+1);if(!copied[i].text){size_t j;for(j=0;j<i;++j)lv_free((void *)copied[j].text);lv_free(joined);return false;}memcpy((char *)copied[i].text,spans[i].text,size+1);memcpy(joined+used,spans[i].text,size);used+=size;}
    joined[used]=0;
    replacement=lv_spangroup_create(root);
    if(!replacement){for(i=0;i<count;++i)lv_free((void *)copied[i].text);lv_free(joined);return false;}
    s->base.layouting=true;lv_obj_set_hidden(replacement,true);lv_obj_set_scrollable(replacement,false);lv_obj_set_style_text_font(replacement,lv_obj_get_style_text_font(root,LV_PART_MAIN),LV_PART_MAIN);
    for(i=0;i<count;++i){
        lv_span_t *span=lv_spangroup_add_span(replacement);lv_style_t *style;const lv_font_t *font;
        if(!span){size_t j;lv_obj_delete(replacement);for(j=0;j<count;++j)lv_free((void *)copied[j].text);lv_free(joined);s->base.layouting=false;return false;}
        lv_span_set_text_static(span,copied[i].text);style=lv_span_get_style(span);lv_style_set_text_color(style,lv_color_hex(copied[i].color&0xffffffu));lv_style_set_text_opa(style,(lv_opa_t)(copied[i].color>>24));lv_style_set_text_decor(style,copied[i].underline?LV_TEXT_DECOR_UNDERLINE:LV_TEXT_DECOR_NONE);font=copied[i].font?copied[i].font:copied[i].size?ui_control_font(copied[i].size):lv_obj_get_style_text_font(root,LV_PART_MAIN);lv_style_set_text_font(style,font);
    }
    lv_obj_delete(s->text);for(i=0;i<s->count;++i)lv_free((void *)s->spans[i].text);lv_free(s->joined);
    s->text=replacement;s->joined=joined;s->count=count;s->align=align;s->wrap=wrap;for(i=0;i<count;++i)s->spans[i]=copied[i];
    lv_obj_set_style_text_align(s->text,(lv_text_align_t)align,LV_PART_MAIN);lv_obj_set_size(s->text,wrap?LV_PCT(100):LV_SIZE_CONTENT,LV_SIZE_CONTENT);lv_obj_set_hidden(s->text,false);lv_spangroup_refresh(s->text);s->base.layouting=false;return true;
}
UI_CONTROL_INLINE bool ui_control_rich_set_text(lv_obj_t *root,const char *text)
{
    ui_control_rich_state_t *s=ui_control_rich_state(root);ui_control_span_t span={"",0xffffffffu,0,false,NULL};
    if(!s||!text||strlen(text)>UI_CONTROL_MAX_TEXT)return false;
    if(s->joined&&strcmp(s->joined,text)==0)return true;
    if(s->count)span=s->spans[0];
    span.text=text;return ui_control_rich_configure(root,&span,1,s->align,s->wrap);
}
UI_CONTROL_INLINE const char *ui_control_rich_get_text(lv_obj_t *root){ui_control_rich_state_t *s=ui_control_rich_state(root);return s&&s->joined?s->joined:"";}
UI_CONTROL_INLINE size_t ui_control_rich_count(lv_obj_t *root){ui_control_rich_state_t *s=ui_control_rich_state(root);return s?s->count:0;}
UI_CONTROL_INLINE bool ui_control_rich_get_span(lv_obj_t *root,size_t index,ui_control_span_t *span)
{ui_control_rich_state_t *s=ui_control_rich_state(root);if(!s||!span||index>=s->count)return false;*span=s->spans[index];if(!span->font)span->font=span->size?ui_control_font(span->size):lv_obj_get_style_text_font(root,LV_PART_MAIN);return true;}
#endif

UI_CONTROL_INLINE void ui_control_set_interactive(lv_obj_t *root,bool interactive)
{
    ui_control_base_t *s=ui_control_state(root);if(!s)return;s->interactive=interactive;ui_control_clickables(root,interactive);
#if UI_CONTROL_USE_COUNTDOWN_TIMER
    if(s->kind==UI_CONTROL_COUNTDOWN){ui_control_countdown_state_t *c=(ui_control_countdown_state_t *)s;c->last_tick=lv_tick_get();ui_control_countdown_refresh(c);}
#endif
}
UI_CONTROL_INLINE lv_obj_t *ui_control_part(lv_obj_t *root,const char *name)
{
    ui_control_base_t *s=ui_control_state(root);if(!s||!name)return NULL;
#if UI_CONTROL_USE_WEEKLY_SCHEDULE
    if(s->kind==UI_CONTROL_SCHEDULE){ui_control_schedule_state_t *c=(ui_control_schedule_state_t *)s;if(!strcmp(name,"Title"))return c->title;if(!strcmp(name,"Enabled"))return c->enabled;if(!strcmp(name,"Add"))return c->add;if(!strcmp(name,"Periods"))return c->list;if(!strcmp(name,"Status"))return c->status;}
#endif
#if UI_CONTROL_USE_COUNTDOWN_TIMER
    if(s->kind==UI_CONTROL_COUNTDOWN){ui_control_countdown_state_t *c=(ui_control_countdown_state_t *)s;if(!strcmp(name,"Title"))return c->title;if(!strcmp(name,"Value"))return c->display;if(!strcmp(name,"Start"))return c->start;if(!strcmp(name,"Reset"))return c->reset;if(!strcmp(name,"Hours"))return c->rollers[0];if(!strcmp(name,"Minutes"))return c->rollers[1];if(!strcmp(name,"Seconds"))return c->rollers[2];}
#endif
#if UI_CONTROL_USE_COLOR_PICKER
    if(s->kind==UI_CONTROL_COLOR){ui_control_color_state_t *c=(ui_control_color_state_t *)s;if(!strcmp(name,"Preview"))return c->preview;if(!strcmp(name,"Hex"))return c->hex;if(!strcmp(name,"Mode"))return c->mode;if(!strcmp(name,"Red")||!strcmp(name,"Hue"))return c->sliders[0];if(!strcmp(name,"Green")||!strcmp(name,"Saturation"))return c->sliders[1];if(!strcmp(name,"Blue")||!strcmp(name,"Brightness"))return c->sliders[2];if(!strcmp(name,"Alpha"))return c->sliders[3];}
#endif
#if UI_CONTROL_USE_RICH_TEXT
    if(s->kind==UI_CONTROL_RICH){ui_control_rich_state_t *c=(ui_control_rich_state_t *)s;if(!strcmp(name,"Text"))return c->text;}
#endif
    return NULL;
}
/* Includes helper-owned state/source buffers, excluding LVGL objects, their
 * internal text/style allocations, span descriptors and shared font resources. */
UI_CONTROL_INLINE size_t ui_control_owned_bytes(lv_obj_t *root)
{
    ui_control_base_t *state=ui_control_state(root);if(!state)return 0;
#if UI_CONTROL_USE_WEEKLY_SCHEDULE
    if(state->kind==UI_CONTROL_SCHEDULE)return sizeof(ui_control_schedule_state_t);
#endif
#if UI_CONTROL_USE_COUNTDOWN_TIMER
    if(state->kind==UI_CONTROL_COUNTDOWN)return sizeof(ui_control_countdown_state_t);
#endif
#if UI_CONTROL_USE_COLOR_PICKER
    if(state->kind==UI_CONTROL_COLOR)return sizeof(ui_control_color_state_t);
#endif
#if UI_CONTROL_USE_RICH_TEXT
    if(state->kind==UI_CONTROL_RICH){ui_control_rich_state_t *s=(ui_control_rich_state_t *)state;size_t bytes=sizeof(*s),i;if(s->joined)bytes+=strlen(s->joined)+1;for(i=0;i<s->count;++i)bytes+=strlen(s->spans[i].text)+1;return bytes;}
#endif
    return 0;
}
#else
UI_CONTROL_INLINE unsigned ui_control_kind(lv_obj_t *root){(void)root;return 0;}
UI_CONTROL_INLINE void ui_control_refresh_layout(lv_obj_t *root){(void)root;}
UI_CONTROL_INLINE void ui_control_set_interactive(lv_obj_t *root,bool interactive){(void)root;(void)interactive;}
UI_CONTROL_INLINE lv_obj_t *ui_control_part(lv_obj_t *root,const char *name){(void)root;(void)name;return NULL;}
UI_CONTROL_INLINE size_t ui_control_owned_bytes(lv_obj_t *root){(void)root;return 0;}
#endif
#endif
