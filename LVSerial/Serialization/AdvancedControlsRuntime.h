/* Native, theme-aware advanced controls shared by the loader and C exports.
 * Define UI_ADV_USE_* to 1 for the controls required by this application.
 * This header deliberately depends only on the public LVGL 9 C API. */
#ifndef UI_ADVANCED_CONTROLS_RUNTIME_H
#define UI_ADVANCED_CONTROLS_RUNTIME_H
#include <lvgl/lvgl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <float.h>
#ifndef UI_ADV_USE_RADIO_GROUP
#define UI_ADV_USE_RADIO_GROUP 0
#endif
#ifndef UI_ADV_USE_CHECKBOX_BUTTON
#define UI_ADV_USE_CHECKBOX_BUTTON 0
#endif
#ifndef UI_ADV_USE_LABELED_CHECKBOX
#define UI_ADV_USE_LABELED_CHECKBOX 0
#endif
#ifndef UI_ADV_USE_DATE_PICKER
#define UI_ADV_USE_DATE_PICKER 0
#endif
#ifndef UI_ADV_USE_MENU
#define UI_ADV_USE_MENU 0
#endif
#ifndef UI_ADV_USE_CLOCK
#define UI_ADV_USE_CLOCK 0
#endif
#ifndef UI_ADV_USE_TIME_PICKER
#define UI_ADV_USE_TIME_PICKER 0
#endif
#ifndef UI_ADV_USE_ADVANCED_SLIDER
#define UI_ADV_USE_ADVANCED_SLIDER 0
#endif
#ifdef __cplusplus
#define UI_ADV_INLINE inline
#else
#define UI_ADV_INLINE static inline
#endif

/* Decimal sliders use integer LVGL coordinates. These helpers are also used
 * by schema validation when the native composite is disabled. */
UI_ADV_INLINE int32_t ui_adv_slider_scale(unsigned places)
{
    int32_t scale=1;
    if(places>6)return 0;
    while(places--)scale*=10;
    return scale;
}
UI_ADV_INLINE int64_t ui_adv_slider_round_units(double scaled)
{
    int64_t lower=(int64_t)scaled;
    if(scaled<(double)lower)--lower;
    return scaled-(double)lower>=0.5?lower+1:lower;
}
UI_ADV_INLINE bool ui_adv_slider_to_units(double number,unsigned places,int32_t *result)
{
    int32_t scale=ui_adv_slider_scale(places);double scaled,difference,tolerance;int64_t rounded;
    if(!scale || number!=number || number>DBL_MAX || number<-DBL_MAX)return false;
    scaled=number*scale;
    if(scaled<(double)INT32_MIN-0.5 || scaled>(double)INT32_MAX+0.5)return false;
    rounded=ui_adv_slider_round_units(scaled);
    if(rounded<INT32_MIN || rounded>INT32_MAX)return false;
    difference=scaled-(double)rounded;if(difference<0)difference=-difference;
    tolerance=scaled<0?-scaled:scaled;tolerance=tolerance*DBL_EPSILON*8+1e-9;
    if(difference>tolerance && number!=(double)(float)((double)rounded/scale))return false;
    if(result)*result=(int32_t)rounded;
    return true;
}
UI_ADV_INLINE bool ui_adv_slider_number_grid(double minimum,double maximum,double tick,unsigned places,
                                            int32_t *minimum_units,int32_t *maximum_units,int32_t *tick_units)
{
    int32_t low,high,step;
    if(!ui_adv_slider_to_units(minimum,places,&low) || !ui_adv_slider_to_units(maximum,places,&high) ||
       !ui_adv_slider_to_units(tick,places,&step) || high<=low || (int64_t)high-low>INT32_MAX || step<=0)return false;
    if(minimum_units)*minimum_units=low;
    if(maximum_units)*maximum_units=high;
    if(tick_units)*tick_units=step;
    return true;
}
UI_ADV_INLINE double ui_adv_slider_snap_number(double value,double minimum,double maximum,double tick,unsigned places)
{
    int32_t low,high,step,scale=ui_adv_slider_scale(places);int64_t current,lower,upper;
    if(value!=value || value>DBL_MAX || value<-DBL_MAX || !ui_adv_slider_number_grid(minimum,maximum,tick,places,&low,&high,&step))return minimum;
    if(value<=minimum)return (double)low/scale;
    if(value>=maximum)return (double)high/scale;
    current=ui_adv_slider_round_units(value*scale);
    lower=(int64_t)low+((current-low)/step)*step;upper=lower+step;if(upper>high)upper=high;
    return (double)(current-lower<upper-current?lower:upper)/scale;
}
UI_ADV_INLINE bool ui_adv_slider_value_units(double value,double minimum,double maximum,double tick,unsigned places,int32_t *result)
{
    int32_t low,high,step,current;double candidate;
    if(!ui_adv_slider_number_grid(minimum,maximum,tick,places,&low,&high,&step))return false;
    if(ui_adv_slider_to_units(value,places,&current) && current>=low && current<=high &&
       (current==high || ((int64_t)current-low)%step==0)){
        if(result)*result=current;
        return true;
    }
    if(value!=value || value>DBL_MAX || value<-DBL_MAX)return false;
    /* A float application variable may have less precision than the decimal
     * grid. Accept its exact widened representation only when it round-trips
     * to the same valid tick; arbitrary off-grid doubles remain invalid. */
    candidate=ui_adv_slider_snap_number(value,minimum,maximum,tick,places);
    if(value!=(double)(float)candidate || !ui_adv_slider_to_units(candidate,places,&current))return false;
    if(result)*result=current;
    return true;
}
UI_ADV_INLINE bool ui_adv_slider_valid_number(double value,double minimum,double maximum,double tick,unsigned places)
{
    return ui_adv_slider_value_units(value,minimum,maximum,tick,places,NULL);
}

#if UI_ADV_USE_ADVANCED_SLIDER
/* Fixed-size state and four managed children. Tick marks are drawn in one bounded
 * pass; a large numeric range never creates a widget for each tick. */
typedef struct {
    lv_obj_t *root, *slider, *value_label, *minimum_label, *maximum_label;
    int32_t minimum, maximum, tick, value;
    int32_t scale;
    unsigned decimal_places;
    char value_text[32];
    bool floating, disabled, show_ticks, interactive, updating, layouting;
} ui_adv_slider_state_t;
UI_ADV_INLINE int32_t ui_adv_slider_snap(int64_t value,int32_t minimum,int32_t maximum,int32_t tick)
{
    int64_t offset,lower,upper;
    if(maximum<=minimum || tick<=0)return minimum;
    if(value<=minimum)return minimum;
    if(value>=maximum)return maximum;
    offset=value-(int64_t)minimum;
    lower=(int64_t)minimum+(offset/tick)*tick;upper=lower+tick;
    if(upper>maximum)upper=maximum;
    return (int32_t)(value-lower<upper-value?lower:upper);
}
UI_ADV_INLINE bool ui_adv_slider_valid_value(int64_t value,int32_t minimum,int32_t maximum,int32_t tick)
{
    return maximum>minimum && (int64_t)maximum-minimum<=INT32_MAX && tick>0 && value>=minimum && value<=maximum &&
        (value==maximum || (value-(int64_t)minimum)%tick==0);
}
UI_ADV_INLINE void ui_adv_slider_delete(lv_event_t *event);
UI_ADV_INLINE ui_adv_slider_state_t *ui_adv_slider_state(lv_obj_t *root)
{
    uint32_t index;
    if(!root)return NULL;
    for(index=0;index<lv_obj_get_event_count(root);++index){
        lv_event_dsc_t *descriptor=lv_obj_get_event_dsc(root,index);
        if(lv_event_dsc_get_cb(descriptor)==ui_adv_slider_delete)
            return (ui_adv_slider_state_t *)lv_event_dsc_get_user_data(descriptor);
    }
    return NULL;
}
UI_ADV_INLINE void ui_adv_slider_layout(ui_adv_slider_state_t *state)
{
    int32_t width,height,line,track_y,track_width;
    if(!state->root || state->layouting)return;
    state->layouting=true;
    width=lv_obj_get_content_width(state->root);height=lv_obj_get_content_height(state->root);
    line=lv_obj_get_style_text_font(state->value_label?state->value_label:state->root,LV_PART_MAIN)->line_height;
    if(width<1)width=1;
    if(height<1)height=1;
    track_width=width>24?width-24:1;
    track_y=(height-8)/2;
    if(track_y<line+6)track_y=line+6;
    if(track_y>height-8)track_y=height>8?height-8:0;
    if(state->value_label){
        lv_obj_set_width(state->value_label,width);lv_obj_set_pos(state->value_label,0,0);
    }
    if(state->slider){
        lv_obj_set_size(state->slider,track_width,8);lv_obj_set_pos(state->slider,(width-track_width)/2,track_y);
    }
    if(state->minimum_label){
        int32_t caption_line=lv_obj_get_style_text_font(state->minimum_label,LV_PART_MAIN)->line_height;
        lv_obj_set_width(state->minimum_label,width/2);lv_obj_set_pos(state->minimum_label,0,height>caption_line?height-caption_line:0);
        lv_obj_set_hidden(state->minimum_label,height<line+caption_line+30);
    }
    if(state->maximum_label){
        int32_t caption_line=lv_obj_get_style_text_font(state->maximum_label,LV_PART_MAIN)->line_height;
        lv_obj_set_width(state->maximum_label,width-width/2);lv_obj_set_pos(state->maximum_label,width/2,height>caption_line?height-caption_line:0);
        lv_obj_set_hidden(state->maximum_label,height<line+caption_line+30);
    }
    state->layouting=false;
}
UI_ADV_INLINE void ui_adv_slider_refresh(ui_adv_slider_state_t *state)
{
    char text[32];
    unsigned long magnitude=(unsigned long)(state->value<0?-(int64_t)state->value:state->value);
    if(state->floating && state->decimal_places)snprintf(state->value_text,sizeof state->value_text,"%s%lu.%0*lu",state->value<0?"-":"",magnitude/(unsigned long)state->scale,(int)state->decimal_places,magnitude%(unsigned long)state->scale);
    else snprintf(state->value_text,sizeof state->value_text,"%ld",(long)state->value);
    if(state->value_label)lv_label_set_text(state->value_label,state->value_text);
    magnitude=(unsigned long)(state->minimum<0?-(int64_t)state->minimum:state->minimum);
    if(state->floating && state->decimal_places)snprintf(text,sizeof text,"%s%lu.%0*lu",state->minimum<0?"-":"",magnitude/(unsigned long)state->scale,(int)state->decimal_places,magnitude%(unsigned long)state->scale);
    else snprintf(text,sizeof text,"%ld",(long)state->minimum);
    if(state->minimum_label)lv_label_set_text(state->minimum_label,text);
    magnitude=(unsigned long)(state->maximum<0?-(int64_t)state->maximum:state->maximum);
    if(state->floating && state->decimal_places)snprintf(text,sizeof text,"%s%lu.%0*lu",state->maximum<0?"-":"",magnitude/(unsigned long)state->scale,(int)state->decimal_places,magnitude%(unsigned long)state->scale);
    else snprintf(text,sizeof text,"%ld",(long)state->maximum);
    if(state->maximum_label)lv_label_set_text(state->maximum_label,text);
    if(state->root)lv_obj_invalidate(state->root);
}
UI_ADV_INLINE bool ui_adv_slider_accepts_value(lv_obj_t *root,double value)
{
    ui_adv_slider_state_t *state=ui_adv_slider_state(root);int32_t units;
    return state && state->slider && state->value_label && ui_adv_slider_value_units(value,(double)state->minimum/state->scale,
        (double)state->maximum/state->scale,(double)state->tick/state->scale,state->decimal_places,&units);
}
UI_ADV_INLINE bool ui_adv_slider_set_units(lv_obj_t *root,int32_t value)
{
    ui_adv_slider_state_t *state=ui_adv_slider_state(root);
    if(!state || !state->slider || !state->value_label || !ui_adv_slider_valid_value(value,state->minimum,state->maximum,state->tick))return false;
    if(state->value==(int32_t)value){lv_slider_set_value(state->slider,(int32_t)value,LV_ANIM_OFF);return true;}
    state->updating=true;state->value=(int32_t)value;lv_slider_set_value(state->slider,state->value,LV_ANIM_OFF);
    ui_adv_slider_refresh(state);state->updating=false;return true;
}
UI_ADV_INLINE bool ui_adv_slider_set_value(lv_obj_t *root,double value)
{
    ui_adv_slider_state_t *state=ui_adv_slider_state(root);int32_t units;
    return state && ui_adv_slider_value_units(value,(double)state->minimum/state->scale,(double)state->maximum/state->scale,
        (double)state->tick/state->scale,state->decimal_places,&units) && ui_adv_slider_set_units(root,units);
}
UI_ADV_INLINE double ui_adv_slider_get_value(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s?(double)s->value/s->scale:0;}
UI_ADV_INLINE double ui_adv_slider_get_minimum(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s?(double)s->minimum/s->scale:0;}
UI_ADV_INLINE double ui_adv_slider_get_maximum(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s?(double)s->maximum/s->scale:0;}
UI_ADV_INLINE double ui_adv_slider_get_tick(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s?(double)s->tick/s->scale:1;}
UI_ADV_INLINE bool ui_adv_slider_is_float(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s && s->floating;}
UI_ADV_INLINE unsigned ui_adv_slider_get_decimal_places(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s?s->decimal_places:0;}
UI_ADV_INLINE const char *ui_adv_slider_get_display_text(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s?s->value_text:"";}
UI_ADV_INLINE bool ui_adv_slider_get_disabled(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s && s->disabled;}
UI_ADV_INLINE bool ui_adv_slider_get_show_ticks(lv_obj_t *root){ui_adv_slider_state_t *s=ui_adv_slider_state(root);return s && s->show_ticks;}
UI_ADV_INLINE bool ui_adv_slider_configure_units(lv_obj_t *root,int32_t minimum,int32_t maximum,int32_t tick,int32_t value,unsigned places,bool floating,bool disabled,bool show_ticks)
{
    ui_adv_slider_state_t *state=ui_adv_slider_state(root);
    if(!state || !state->slider || !state->value_label || !ui_adv_slider_scale(places) || !ui_adv_slider_valid_value(value,minimum,maximum,tick))return false;
    state->updating=true;state->minimum=minimum;state->maximum=maximum;state->tick=tick;state->value=value;
    state->scale=ui_adv_slider_scale(places);state->decimal_places=places;state->floating=floating;
    state->disabled=disabled;state->show_ticks=show_ticks;
    lv_slider_set_range(state->slider,minimum,maximum);lv_slider_set_value(state->slider,value,LV_ANIM_OFF);
    lv_obj_set_state(root,LV_STATE_DISABLED,disabled);lv_obj_set_state(state->slider,LV_STATE_DISABLED,disabled);
    lv_obj_set_clickable(state->slider,state->interactive && !disabled);
    ui_adv_slider_refresh(state);ui_adv_slider_layout(state);state->updating=false;return true;
}
UI_ADV_INLINE bool ui_adv_slider_configure(lv_obj_t *root,int32_t minimum,int32_t maximum,int32_t tick,int32_t value,bool disabled,bool show_ticks)
{
    return ui_adv_slider_configure_units(root,minimum,maximum,tick,value,0,false,disabled,show_ticks);
}
UI_ADV_INLINE bool ui_adv_slider_configure_number(lv_obj_t *root,double minimum,double maximum,double tick,double value,unsigned places,bool disabled,bool show_ticks)
{
    int32_t low,high,step,current;
    if(!ui_adv_slider_number_grid(minimum,maximum,tick,places,&low,&high,&step) ||
       !ui_adv_slider_value_units(value,minimum,maximum,tick,places,&current))return false;
    return ui_adv_slider_configure_units(root,low,high,step,current,places,true,disabled,show_ticks);
}
UI_ADV_INLINE lv_obj_t *ui_adv_slider_part(lv_obj_t *root,const char *name)
{
    ui_adv_slider_state_t *state=ui_adv_slider_state(root);if(!state || !name)return NULL;
    if(!strcmp(name,"Value"))return state->value_label;
    if(!strcmp(name,"Slider"))return state->slider;
    if(!strcmp(name,"Minimum"))return state->minimum_label;
    if(!strcmp(name,"Maximum"))return state->maximum_label;
    return NULL;
}
UI_ADV_INLINE void ui_adv_slider_child_deleted(lv_event_t *event)
{
    ui_adv_slider_state_t *state=(ui_adv_slider_state_t *)lv_event_get_user_data(event);
    lv_obj_t *child=lv_event_get_current_target_obj(event);
    if(lv_event_get_target_obj(event)!=child)return;
    if(state->slider==child)state->slider=NULL;
    if(state->value_label==child)state->value_label=NULL;
    if(state->minimum_label==child)state->minimum_label=NULL;
    if(state->maximum_label==child)state->maximum_label=NULL;
}
UI_ADV_INLINE void ui_adv_slider_delete(lv_event_t *event)
{
    ui_adv_slider_state_t *state=(ui_adv_slider_state_t *)lv_event_get_user_data(event);
    lv_obj_t *children[4];unsigned index;
    if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
    children[0]=state->slider;children[1]=state->value_label;children[2]=state->minimum_label;children[3]=state->maximum_label;
    state->root=NULL;
    lv_obj_remove_event_cb_with_user_data(lv_event_get_current_target_obj(event),NULL,state);
    /* No callback on a surviving managed child may retain freed state. */
    for(index=0;index<4;++index)if(children[index])lv_obj_remove_event_cb_with_user_data(children[index],NULL,state);
    lv_free(state);
}
UI_ADV_INLINE bool ui_adv_slider_key(ui_adv_slider_state_t *state,uint32_t key)
{
    int64_t value=state->value,offset=value-(int64_t)state->minimum;
    if(key!=LV_KEY_RIGHT && key!=LV_KEY_UP && key!=LV_KEY_LEFT && key!=LV_KEY_DOWN)return false;
    if(state->disabled || !state->interactive || !state->root || !state->slider || lv_obj_has_state(state->root,LV_STATE_DISABLED))return true;
    if(key==LV_KEY_RIGHT || key==LV_KEY_UP){
        value=(int64_t)state->minimum+(offset/state->tick+1)*state->tick;
        if(value>state->maximum)value=state->maximum;
    }else{
        value=(int64_t)state->minimum+((offset+state->tick-1)/state->tick-1)*state->tick;
        if(value<state->minimum)value=state->minimum;
    }
    if(value!=state->value){
        lv_obj_t *root=state->root;
        (void)ui_adv_slider_set_units(root,(int32_t)value);
        lv_obj_send_event(root,LV_EVENT_VALUE_CHANGED,NULL);
    }
    return true;
}
UI_ADV_INLINE void ui_adv_slider_input(lv_event_t *event)
{
    ui_adv_slider_state_t *state=(ui_adv_slider_state_t *)lv_event_get_user_data(event);
    lv_event_code_t code=lv_event_get_code(event);
    if(code==LV_EVENT_KEY){
        uint32_t key=lv_event_get_key(event);
        if(key==LV_KEY_RIGHT || key==LV_KEY_UP || key==LV_KEY_LEFT || key==LV_KEY_DOWN){
            lv_event_stop_processing(event);(void)ui_adv_slider_key(state,key);
        }
        return;
    }
    if(code==LV_EVENT_VALUE_CHANGED && !state->updating && state->root && state->slider){
        int32_t value=ui_adv_slider_snap(lv_slider_get_value(state->slider),state->minimum,state->maximum,state->tick);
        bool changed=value!=state->value;lv_obj_t *root=state->root;
        if(state->disabled || !state->interactive || lv_obj_has_state(root,LV_STATE_DISABLED)){(void)ui_adv_slider_set_units(root,state->value);return;}
        (void)ui_adv_slider_set_units(root,value);
        if(changed)lv_obj_send_event(root,LV_EVENT_VALUE_CHANGED,NULL);
    }
}
UI_ADV_INLINE void ui_adv_slider_root_event(lv_event_t *event)
{
    ui_adv_slider_state_t *state=(ui_adv_slider_state_t *)lv_event_get_user_data(event);
    lv_event_code_t code=lv_event_get_code(event);
    if(lv_event_get_target_obj(event)!=state->root)return;
    if(code==LV_EVENT_KEY){(void)ui_adv_slider_key(state,lv_event_get_key(event));return;}
    if(code==LV_EVENT_DRAW_MAIN && state->show_ticks && state->slider){
        lv_area_t track,area;lv_draw_rect_dsc_t descriptor;int64_t steps,stride,index,last=-1;unsigned count=0;
        lv_obj_get_coords(state->slider,&track);lv_draw_rect_dsc_init(&descriptor);
        descriptor.bg_color=lv_obj_get_style_text_color(state->root,LV_PART_MAIN);descriptor.bg_opa=LV_OPA_40;
        steps=((int64_t)state->maximum-state->minimum)/state->tick;stride=(steps+19)/20;if(stride<1)stride=1;
        for(index=0;index<=steps && count<20;index+=stride,++count){
            last=(int64_t)state->minimum+index*state->tick;
            area.x1=track.x1+(int32_t)(((last-state->minimum)*(track.x2-track.x1))/((int64_t)state->maximum-state->minimum));area.x2=area.x1;
            area.y1=track.y2+7;area.y2=area.y1+4;lv_draw_rect(lv_event_get_layer(event),&descriptor,&area);
        }
        if(last!=state->maximum){area.x1=track.x2;area.x2=area.x1;area.y1=track.y2+7;area.y2=area.y1+4;lv_draw_rect(lv_event_get_layer(event),&descriptor,&area);}
    }else if(code==LV_EVENT_SIZE_CHANGED || code==LV_EVENT_STYLE_CHANGED){
        if(code==LV_EVENT_STYLE_CHANGED && state->slider){
            bool disabled=state->disabled || lv_obj_has_state(state->root,LV_STATE_DISABLED);
            if(lv_obj_has_state(state->slider,LV_STATE_DISABLED)!=disabled)lv_obj_set_state(state->slider,LV_STATE_DISABLED,disabled);
        }
        ui_adv_slider_layout(state);
    }
}
UI_ADV_INLINE void ui_adv_slider_part_changed(lv_event_t *event)
{
    ui_adv_slider_state_t *state=(ui_adv_slider_state_t *)lv_event_get_user_data(event);
    if(lv_event_get_target_obj(event)==lv_event_get_current_target_obj(event))ui_adv_slider_layout(state);
}
UI_ADV_INLINE lv_obj_t *ui_adv_slider_create(lv_obj_t *parent)
{
    ui_adv_slider_state_t *state=(ui_adv_slider_state_t *)lv_malloc(sizeof(*state));lv_obj_t *root;
    if(!state)return NULL;
    memset(state,0,sizeof(*state));state->interactive=true;state->scale=1;
    root=lv_obj_create(parent);if(!root){lv_free(state);return NULL;}state->root=root;
    if(!lv_obj_add_event_cb(root,ui_adv_slider_delete,LV_EVENT_DELETE,state)){lv_obj_delete(root);lv_free(state);return NULL;}
    lv_obj_set_scrollable(root,false);lv_obj_set_size(root,240,90);lv_obj_set_style_pad_all(root,8,LV_PART_MAIN);
    lv_obj_set_style_bg_opa(root,LV_OPA_TRANSP,LV_PART_MAIN);lv_obj_set_style_border_width(root,0,LV_PART_MAIN);
    state->value_label=lv_label_create(root);state->slider=lv_slider_create(root);state->minimum_label=lv_label_create(root);state->maximum_label=lv_label_create(root);
    if(!state->value_label || !state->slider || !state->minimum_label || !state->maximum_label){lv_obj_delete(root);return NULL;}
    lv_obj_remove_style_all(state->value_label);lv_obj_remove_style_all(state->minimum_label);lv_obj_remove_style_all(state->maximum_label);
    lv_obj_set_style_text_align(state->value_label,LV_TEXT_ALIGN_CENTER,LV_PART_MAIN);lv_obj_set_style_text_align(state->maximum_label,LV_TEXT_ALIGN_RIGHT,LV_PART_MAIN);
    lv_label_set_long_mode(state->value_label,LV_LABEL_LONG_MODE_DOTS);lv_label_set_long_mode(state->minimum_label,LV_LABEL_LONG_MODE_DOTS);lv_label_set_long_mode(state->maximum_label,LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_clickable(state->value_label,false);lv_obj_set_clickable(state->minimum_label,false);lv_obj_set_clickable(state->maximum_label,false);
    lv_obj_add_event_cb(state->slider,ui_adv_slider_input,LV_EVENT_VALUE_CHANGED,state);
    lv_obj_add_event_cb(state->slider,ui_adv_slider_input,(lv_event_code_t)(LV_EVENT_KEY|LV_EVENT_PREPROCESS),state);
    lv_obj_add_event_cb(state->slider,ui_adv_slider_child_deleted,LV_EVENT_DELETE,state);lv_obj_add_event_cb(state->value_label,ui_adv_slider_child_deleted,LV_EVENT_DELETE,state);
    lv_obj_add_event_cb(state->minimum_label,ui_adv_slider_child_deleted,LV_EVENT_DELETE,state);lv_obj_add_event_cb(state->maximum_label,ui_adv_slider_child_deleted,LV_EVENT_DELETE,state);
    lv_obj_add_event_cb(state->value_label,ui_adv_slider_part_changed,LV_EVENT_STYLE_CHANGED,state);
    lv_obj_add_event_cb(state->minimum_label,ui_adv_slider_part_changed,LV_EVENT_STYLE_CHANGED,state);lv_obj_add_event_cb(state->maximum_label,ui_adv_slider_part_changed,LV_EVENT_STYLE_CHANGED,state);
    lv_obj_add_event_cb(root,ui_adv_slider_root_event,LV_EVENT_SIZE_CHANGED,state);lv_obj_add_event_cb(root,ui_adv_slider_root_event,LV_EVENT_STYLE_CHANGED,state);
    lv_obj_add_event_cb(root,ui_adv_slider_root_event,LV_EVENT_DRAW_MAIN,state);lv_obj_add_event_cb(root,ui_adv_slider_root_event,LV_EVENT_KEY,state);
    if(!ui_adv_slider_configure(root,0,100,1,50,false,true)){lv_obj_delete(root);return NULL;}
    return root;
}
#endif

#if UI_ADV_USE_TIME_PICKER
/* A compact field owns the committed wall-clock time. The transient wheel
 * popup edits a separate draft, and only Done emits VALUE_CHANGED. */
typedef struct ui_adv_time_input_t {
    struct ui_adv_time_input_t *next;
    lv_indev_t *device;
    lv_group_t *previous;
    lv_obj_t *focus;
} ui_adv_time_input_t;
typedef struct {
    lv_obj_t *root, *label, *popup, *picker, *hours, *minutes, *period, *highlight, *done, *cancel, *owner_screen;
    lv_group_t *popup_group, *owner_group;
    ui_adv_time_input_t *inputs;
    unsigned hour, minute, draft_hour, draft_minute, minute_step;
    bool use_24_hour, disabled, updating, layouting, closing, interactive;
    char text[6], display_text[16];
} ui_adv_time_state_t;
UI_ADV_INLINE bool ui_adv_time_valid_step(unsigned step)
{
    return step==1 || step==5 || step==10 || step==15 || step==20 || step==30;
}
UI_ADV_INLINE bool ui_adv_time_parse(const char *text,unsigned *hour,unsigned *minute)
{
    unsigned h,m;
    if(!text || strlen(text)!=5 || text[2]!=':' || text[0]<'0' || text[0]>'9' ||
       text[1]<'0' || text[1]>'9' || text[3]<'0' || text[3]>'9' || text[4]<'0' || text[4]>'9')return false;
    h=(unsigned)(text[0]-'0')*10+(unsigned)(text[1]-'0');
    m=(unsigned)(text[3]-'0')*10+(unsigned)(text[4]-'0');
    if(h>23 || m>59)return false;
    if(hour)*hour=h;
    if(minute)*minute=m;
    return true;
}
UI_ADV_INLINE bool ui_adv_time_valid(const char *text,unsigned step)
{
    unsigned minute;
    return ui_adv_time_valid_step(step) && ui_adv_time_parse(text,NULL,&minute) && minute%step==0;
}
UI_ADV_INLINE void ui_adv_time_clear_popup_parts(ui_adv_time_state_t *state)
{
    state->popup=NULL;state->picker=NULL;state->hours=NULL;state->minutes=NULL;state->period=NULL;
    state->highlight=NULL;state->done=NULL;state->cancel=NULL;
}
UI_ADV_INLINE void ui_adv_time_input_deleted(lv_event_t *event)
{
    ((ui_adv_time_input_t *)lv_event_get_user_data(event))->device=NULL;
}
UI_ADV_INLINE void ui_adv_time_focus_deleted(lv_event_t *event)
{
    ((ui_adv_time_input_t *)lv_event_get_user_data(event))->focus=NULL;
}
UI_ADV_INLINE void ui_adv_time_release_focus(ui_adv_time_state_t *state)
{
    ui_adv_time_input_t *input=state->inputs;
    while(input){
        ui_adv_time_input_t *next=input->next;
        lv_indev_t *device;lv_group_t *previous=NULL;
        if(input->focus){
            if(lv_obj_get_group(input->focus)==input->previous)previous=input->previous;
            lv_obj_remove_event_cb_with_user_data(input->focus,ui_adv_time_focus_deleted,input);
        }
        /* Input devices may be destroyed before their screen objects. Verify
         * the saved pointer against the live list before dereferencing it. */
        for(device=lv_indev_get_next(NULL);device && device!=input->device;device=lv_indev_get_next(device)){}
        if(device){
            lv_indev_remove_event_cb_with_user_data(device,ui_adv_time_input_deleted,input);
            if(lv_indev_get_group(device)==state->popup_group)lv_indev_set_group(device,previous);
        }
        lv_free(input);input=next;
    }
    state->inputs=NULL;
    if(state->popup_group){lv_group_delete(state->popup_group);state->popup_group=NULL;}
    state->owner_group=NULL;
}
UI_ADV_INLINE void ui_adv_time_owner_event(lv_event_t *event);
UI_ADV_INLINE void ui_adv_time_detach_owner(ui_adv_time_state_t *state)
{
    if(state->owner_screen)lv_obj_remove_event_cb_with_user_data(state->owner_screen,ui_adv_time_owner_event,state);
    state->owner_screen=NULL;
}
UI_ADV_INLINE bool ui_adv_time_close_state(ui_adv_time_state_t *state,bool restore)
{
    lv_obj_t *popup;
    if(!state->popup || state->closing)return false;
    state->closing=true;popup=state->popup;
    ui_adv_time_detach_owner(state);ui_adv_time_release_focus(state);
    ui_adv_time_clear_popup_parts(state);lv_obj_delete(popup);state->closing=false;
    /* Restored input groups retain their original focused object. Do not
     * refocus root here: focus callbacks can delete it during confirmation. */
    (void)restore;
    return true;
}
UI_ADV_INLINE void ui_adv_time_child_deleted(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    lv_obj_t *child=lv_event_get_current_target_obj(event);
    if(lv_event_get_target_obj(event)!=child)return;
    if(state->label==child)state->label=NULL;
    if(state->picker==child)state->picker=NULL;
    if(state->hours==child)state->hours=NULL;
    if(state->minutes==child)state->minutes=NULL;
    if(state->period==child)state->period=NULL;
    if(state->highlight==child)state->highlight=NULL;
    if(state->done==child)state->done=NULL;
    if(state->cancel==child)state->cancel=NULL;
}
UI_ADV_INLINE void ui_adv_time_popup_deleted(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event) || state->closing)return;
    state->closing=true;ui_adv_time_detach_owner(state);ui_adv_time_release_focus(state);
    ui_adv_time_clear_popup_parts(state);state->closing=false;
}
UI_ADV_INLINE void ui_adv_time_root_event(lv_event_t *event);
UI_ADV_INLINE void ui_adv_time_delete(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    lv_obj_t *root=lv_event_get_current_target_obj(event);
    if(lv_event_get_target_obj(event)!=root)return;
    state->root=NULL;ui_adv_time_close_state(state,false);
    if(state->label)lv_obj_remove_event_cb_with_user_data(state->label,ui_adv_time_child_deleted,state);
    /* One call removes every matching descriptor; cleanup is deferred while
     * DELETE is being dispatched, so retrying removal in a loop is unsafe. */
    lv_obj_remove_event_cb_with_user_data(root,ui_adv_time_root_event,state);
    lv_free(state);
}
UI_ADV_INLINE ui_adv_time_state_t *ui_adv_time_state(lv_obj_t *root)
{
    uint32_t index;
    if(!root)return NULL;
    for(index=0;index<lv_obj_get_event_count(root);++index){
        lv_event_dsc_t *descriptor=lv_obj_get_event_dsc(root,index);
        if(lv_event_dsc_get_cb(descriptor)==ui_adv_time_delete)
            return (ui_adv_time_state_t *)lv_event_dsc_get_user_data(descriptor);
    }
    return NULL;
}
UI_ADV_INLINE void ui_adv_time_refresh_display(ui_adv_time_state_t *state)
{
    unsigned hour=state->hour%12;
    snprintf(state->text,sizeof state->text,"%02u:%02u",state->hour,state->minute);
    if(state->use_24_hour)snprintf(state->display_text,sizeof state->display_text,"%02u:%02u",state->hour,state->minute);
    else snprintf(state->display_text,sizeof state->display_text,"%u:%02u %s",hour?hour:12,state->minute,state->hour<12?"AM":"PM");
    if(state->label)lv_label_set_text(state->label,state->display_text);
}
UI_ADV_INLINE void ui_adv_time_layout(ui_adv_time_state_t *state)
{
    int32_t width,height,gap,column,band,line_space,toolbar,wheel_height;
    unsigned columns;
    const lv_font_t *font;
    if(state->layouting || state->closing || !state->picker || !state->hours || !state->minutes || !state->period)return;
    width=lv_obj_get_content_width(state->picker);height=lv_obj_get_content_height(state->picker);
    if(width<1 || height<1)return;
    state->layouting=true;
    toolbar=height>90?36:28;gap=width>=180?8:2;
    if(state->cancel){lv_obj_set_size(state->cancel,(width-gap)/2,toolbar);lv_obj_set_pos(state->cancel,0,0);}
    if(state->done){lv_obj_set_size(state->done,(width-gap)/2,toolbar);lv_obj_set_pos(state->done,(width+gap)/2,0);}
    toolbar+=8;wheel_height=height-toolbar;if(wheel_height<1)wheel_height=1;
    columns=state->use_24_hour?2u:3u;
    column=(width-gap*(int32_t)(columns-1))/(int32_t)columns;if(column<1)column=1;
    lv_obj_set_size(state->hours,column,wheel_height);lv_obj_set_pos(state->hours,0,toolbar);
    lv_obj_set_size(state->minutes,column,wheel_height);lv_obj_set_pos(state->minutes,column+gap,toolbar);
    lv_obj_set_size(state->period,column,wheel_height);lv_obj_set_pos(state->period,2*(column+gap),toolbar);
    font=lv_obj_get_style_text_font(state->picker,LV_PART_MAIN);band=font?(int32_t)font->line_height:20;
    line_space=wheel_height/5-band;if(line_space<2)line_space=2;
    /* These setters dirty LVGL layout even when values are unchanged. */
    if(lv_obj_get_style_text_line_space(state->hours,LV_PART_MAIN)!=line_space)lv_obj_set_style_text_line_space(state->hours,line_space,LV_PART_MAIN);
    if(lv_obj_get_style_text_line_space(state->hours,LV_PART_SELECTED)!=line_space)lv_obj_set_style_text_line_space(state->hours,line_space,LV_PART_SELECTED);
    if(lv_obj_get_style_text_line_space(state->minutes,LV_PART_MAIN)!=line_space)lv_obj_set_style_text_line_space(state->minutes,line_space,LV_PART_MAIN);
    if(lv_obj_get_style_text_line_space(state->minutes,LV_PART_SELECTED)!=line_space)lv_obj_set_style_text_line_space(state->minutes,line_space,LV_PART_SELECTED);
    if(lv_obj_get_style_text_line_space(state->period,LV_PART_MAIN)!=line_space)lv_obj_set_style_text_line_space(state->period,line_space,LV_PART_MAIN);
    if(lv_obj_get_style_text_line_space(state->period,LV_PART_SELECTED)!=line_space)lv_obj_set_style_text_line_space(state->period,line_space,LV_PART_SELECTED);
    band+=line_space;if(band>wheel_height)band=wheel_height;
    if(state->highlight){lv_obj_set_size(state->highlight,width,band);lv_obj_set_pos(state->highlight,0,toolbar+(wheel_height-band)/2);}
    state->layouting=false;
}
UI_ADV_INLINE void ui_adv_time_popup_layout(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    if(lv_event_get_target_obj(event)==state->picker && !state->updating)ui_adv_time_layout(state);
}
UI_ADV_INLINE void ui_adv_time_select(ui_adv_time_state_t *state)
{
    unsigned hour=state->draft_hour%12;
    if(!state->hours || !state->minutes || !state->period)return;
    state->updating=true;
    lv_roller_set_selected(state->hours,(uint16_t)(state->use_24_hour?state->draft_hour:(hour?hour:12)-1),LV_ANIM_OFF);
    lv_roller_set_selected(state->minutes,(uint16_t)(state->draft_minute/state->minute_step),LV_ANIM_OFF);
    lv_roller_set_selected(state->period,(uint16_t)(state->draft_hour>=12),LV_ANIM_OFF);
    state->updating=false;
}
UI_ADV_INLINE bool ui_adv_time_read_draft(ui_adv_time_state_t *state)
{
    unsigned hour,minute;
    if(!state->hours || !state->minutes || !state->period)return false;
    hour=(unsigned)lv_roller_get_selected(state->hours);
    if(!state->use_24_hour)hour=((hour+1)%12)+(lv_roller_get_selected(state->period)?12:0);
    minute=(unsigned)lv_roller_get_selected(state->minutes)*state->minute_step;
    if(hour>23 || minute>59)return false;
    state->draft_hour=hour;state->draft_minute=minute;return true;
}
UI_ADV_INLINE void ui_adv_time_changed(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    if(state->updating || state->closing || !state->root || !state->popup)return;
    if(state->disabled || lv_obj_has_state(state->root,LV_STATE_DISABLED)){ui_adv_time_select(state);return;}
    (void)ui_adv_time_read_draft(state);
}
UI_ADV_INLINE bool ui_adv_time_close(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);return state && ui_adv_time_close_state(state,true);
}
UI_ADV_INLINE bool ui_adv_time_confirm(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);bool changed;
    if(!state || !state->popup || state->closing || !state->label)return false;
    if(state->disabled || lv_obj_has_state(root,LV_STATE_DISABLED)){ui_adv_time_close_state(state,true);return false;}
    if(!ui_adv_time_read_draft(state))return false;
    changed=state->hour!=state->draft_hour || state->minute!=state->draft_minute;
    state->hour=state->draft_hour;state->minute=state->draft_minute;ui_adv_time_refresh_display(state);
    ui_adv_time_close_state(state,true);
    /* A consumer may delete root from this event. Access nothing afterwards. */
    if(changed)lv_obj_send_event(root,LV_EVENT_VALUE_CHANGED,NULL);
    return true;
}
UI_ADV_INLINE void ui_adv_time_popup_action(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    lv_obj_t *target=lv_event_get_current_target_obj(event);
    if(state->closing || !state->root || lv_event_get_target_obj(event)!=target)return;
    if(lv_event_get_code(event)==LV_EVENT_KEY){
        uint32_t key=lv_event_get_key(event);
        if(key==LV_KEY_ESC){ui_adv_time_close(state->root);return;}
        if(key!=LV_KEY_ENTER)return;
        if(target!=state->done && target!=state->cancel)return;
    }
    if(target==state->done)(void)ui_adv_time_confirm(state->root);
    else if(target==state->cancel || target==state->popup)(void)ui_adv_time_close(state->root);
}
UI_ADV_INLINE void ui_adv_time_owner_event(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    if(lv_event_get_target_obj(event)==state->owner_screen)(void)ui_adv_time_close_state(state,false);
}
UI_ADV_INLINE void ui_adv_time_watch(lv_obj_t *object,ui_adv_time_state_t *state)
{
    lv_obj_add_event_cb(object,ui_adv_time_child_deleted,LV_EVENT_DELETE,state);
    lv_obj_add_event_cb(object,ui_adv_time_popup_action,LV_EVENT_KEY,state);
}
UI_ADV_INLINE lv_obj_t *ui_adv_time_wheel(ui_adv_time_state_t *state)
{
    lv_obj_t *wheel=lv_roller_create(state->picker);
    if(!wheel)return NULL;
    lv_obj_remove_style_all(wheel);lv_obj_set_style_bg_opa(wheel,LV_OPA_TRANSP,LV_PART_MAIN);
    lv_obj_set_style_border_width(wheel,0,LV_PART_MAIN);lv_obj_set_style_text_align(wheel,LV_TEXT_ALIGN_CENTER,LV_PART_MAIN);
    lv_obj_set_style_text_opa(wheel,LV_OPA_50,LV_PART_MAIN);lv_obj_set_style_bg_opa(wheel,LV_OPA_TRANSP,LV_PART_SELECTED);
    lv_obj_set_style_text_opa(wheel,LV_OPA_COVER,LV_PART_SELECTED);lv_obj_set_scrollbar_mode(wheel,LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_event_bubble(wheel,false);ui_adv_time_watch(wheel,state);
    lv_obj_add_event_cb(wheel,ui_adv_time_changed,LV_EVENT_VALUE_CHANGED,state);return wheel;
}
UI_ADV_INLINE lv_obj_t *ui_adv_time_action(ui_adv_time_state_t *state,const char *caption,bool primary)
{
    lv_obj_t *button=lv_obj_create(state->picker),*label;
    if(!button)return NULL;
    lv_obj_remove_style_all(button);lv_obj_set_clickable(button,true);lv_obj_set_click_focusable(button,true);lv_obj_set_scrollable(button,false);
    lv_obj_set_style_radius(button,8,LV_PART_MAIN);lv_obj_set_style_pad_all(button,4,LV_PART_MAIN);
    lv_obj_set_style_bg_color(button,lv_color_hex(0x0a84ff),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(button,primary?LV_OPA_COVER:LV_OPA_TRANSP,LV_PART_MAIN);
    if(primary)lv_obj_set_style_text_color(button,lv_color_white(),LV_PART_MAIN);
    label=lv_label_create(button);if(!label){lv_obj_delete(button);return NULL;}
    lv_obj_remove_style_all(label);lv_label_set_text(label,caption);lv_obj_set_width(label,LV_PCT(100));
    lv_label_set_long_mode(label,LV_LABEL_LONG_MODE_DOTS);lv_obj_set_style_text_align(label,LV_TEXT_ALIGN_CENTER,LV_PART_MAIN);lv_obj_center(label);
    lv_obj_set_clickable(label,false);ui_adv_time_watch(button,state);
    lv_obj_add_event_cb(button,ui_adv_time_popup_action,LV_EVENT_CLICKED,state);return button;
}
UI_ADV_INLINE void ui_adv_time_sync_font(ui_adv_time_state_t *state)
{
    if(state->root && state->picker){
        const lv_font_t *font=lv_obj_get_style_text_font(state->root,LV_PART_MAIN);
        lv_color_t color=lv_obj_get_style_text_color(state->root,LV_PART_MAIN);
        if(state->popup && lv_obj_get_style_text_font(state->popup,LV_PART_MAIN)!=font)
            lv_obj_set_style_text_font(state->popup,font,LV_PART_MAIN);
        if(lv_obj_get_style_text_font(state->picker,LV_PART_MAIN)!=font)lv_obj_set_style_text_font(state->picker,font,LV_PART_MAIN);
        if(!lv_color_eq(lv_obj_get_style_text_color(state->picker,LV_PART_MAIN),color))lv_obj_set_style_text_color(state->picker,color,LV_PART_MAIN);
    }
}
UI_ADV_INLINE void ui_adv_time_overlay_size(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    lv_display_t *display;int32_t width,height;
    if(state->closing || !state->root || !state->picker || lv_event_get_target_obj(event)!=state->popup)return;
    display=lv_obj_get_display(state->root);width=lv_display_get_horizontal_resolution(display);height=lv_display_get_vertical_resolution(display);
    lv_obj_set_size(state->picker,width>344?320:(width>24?width-24:width),height>324?300:(height>24?height-24:height));
}
UI_ADV_INLINE bool ui_adv_time_open(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);
    lv_display_t *display;lv_indev_t *input;lv_group_t *previous_default;unsigned value;size_t length;char options[180];int32_t width,height;
    if(!state || !state->label || state->disabled || state->closing || lv_obj_has_state(root,LV_STATE_DISABLED))return false;
    if(state->popup){lv_obj_move_foreground(state->popup);return true;}
    display=lv_obj_get_display(root);width=lv_display_get_horizontal_resolution(display);height=lv_display_get_vertical_resolution(display);
    state->popup=lv_obj_create(lv_display_get_layer_top(display));if(!state->popup)return false;
    lv_obj_remove_style_all(state->popup);lv_obj_set_size(state->popup,LV_PCT(100),LV_PCT(100));lv_obj_set_scrollable(state->popup,false);
    lv_obj_set_style_bg_color(state->popup,lv_color_black(),LV_PART_MAIN);lv_obj_set_style_bg_opa(state->popup,LV_OPA_40,LV_PART_MAIN);
    lv_obj_add_event_cb(state->popup,ui_adv_time_popup_deleted,LV_EVENT_DELETE,state);
    lv_obj_add_event_cb(state->popup,ui_adv_time_popup_action,LV_EVENT_CLICKED,state);
    lv_obj_add_event_cb(state->popup,ui_adv_time_popup_action,LV_EVENT_KEY,state);
    lv_obj_add_event_cb(state->popup,ui_adv_time_overlay_size,LV_EVENT_SIZE_CHANGED,state);
    state->picker=lv_obj_create(state->popup);if(!state->picker){ui_adv_time_close_state(state,true);return false;}
    lv_obj_remove_style_all(state->picker);lv_obj_set_scrollable(state->picker,false);
    lv_obj_set_size(state->picker,width>344?320:(width>24?width-24:width),height>324?300:(height>24?height-24:height));
    lv_obj_set_style_pad_all(state->picker,12,LV_PART_MAIN);lv_obj_set_style_radius(state->picker,14,LV_PART_MAIN);
    lv_obj_set_style_bg_color(state->picker,lv_obj_get_style_bg_color(root,LV_PART_MAIN),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(state->picker,LV_OPA_COVER,LV_PART_MAIN);ui_adv_time_sync_font(state);lv_obj_center(state->picker);
    lv_obj_add_event_cb(state->picker,ui_adv_time_popup_layout,LV_EVENT_SIZE_CHANGED,state);
    lv_obj_add_event_cb(state->picker,ui_adv_time_popup_layout,LV_EVENT_STYLE_CHANGED,state);
    lv_obj_add_event_cb(state->picker,ui_adv_time_popup_action,LV_EVENT_KEY,state);
    lv_obj_add_event_cb(state->picker,ui_adv_time_child_deleted,LV_EVENT_DELETE,state);
    state->highlight=lv_obj_create(state->picker);
    if(!state->highlight){ui_adv_time_close_state(state,true);return false;}
    lv_obj_remove_style_all(state->highlight);lv_obj_set_clickable(state->highlight,false);lv_obj_set_scrollable(state->highlight,false);
    lv_obj_set_style_radius(state->highlight,8,LV_PART_MAIN);lv_obj_set_style_bg_color(state->highlight,lv_color_hex(0x8e8e93),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(state->highlight,LV_OPA_20,LV_PART_MAIN);ui_adv_time_watch(state->highlight,state);
    state->popup_group=lv_group_create();if(!state->popup_group){ui_adv_time_close_state(state,true);return false;}
    previous_default=lv_group_get_default();lv_group_set_default(state->popup_group);
    state->hours=ui_adv_time_wheel(state);state->minutes=ui_adv_time_wheel(state);state->period=ui_adv_time_wheel(state);
    state->cancel=ui_adv_time_action(state,"Cancel",false);state->done=ui_adv_time_action(state,"Done",true);
    lv_group_set_default(previous_default);
    if(!state->hours || !state->minutes || !state->period || !state->cancel || !state->done){ui_adv_time_close_state(state,true);return false;}
    length=0;
    for(value=state->use_24_hour?0:1;value<(state->use_24_hour?24u:13u);++value)
        length+=(size_t)snprintf(options+length,sizeof options-length,state->use_24_hour?"%s%02u":"%s%u",length?"\n":"",value);
    lv_roller_set_options(state->hours,options,LV_ROLLER_MODE_INFINITE);length=0;
    for(value=0;value<60;value+=state->minute_step)
        length+=(size_t)snprintf(options+length,sizeof options-length,"%s%02u",length?"\n":"",value);
    lv_roller_set_options(state->minutes,options,LV_ROLLER_MODE_INFINITE);lv_roller_set_options(state->period,"AM\nPM",LV_ROLLER_MODE_NORMAL);
    lv_obj_set_hidden(state->period,state->use_24_hour);state->draft_hour=state->hour;state->draft_minute=state->minute;ui_adv_time_select(state);
    state->owner_screen=lv_obj_get_screen(root);
    lv_obj_add_event_cb(state->owner_screen,ui_adv_time_owner_event,LV_EVENT_SCREEN_UNLOAD_START,state);
    lv_obj_add_event_cb(state->owner_screen,ui_adv_time_owner_event,LV_EVENT_SCREEN_UNLOADED,state);
    lv_obj_add_event_cb(state->owner_screen,ui_adv_time_owner_event,LV_EVENT_DELETE,state);
    state->owner_group=lv_obj_get_group(root);
    if(state->popup_group){
        lv_group_add_obj(state->popup_group,state->hours);lv_group_add_obj(state->popup_group,state->minutes);
        if(!state->use_24_hour)lv_group_add_obj(state->popup_group,state->period);
        lv_group_add_obj(state->popup_group,state->cancel);lv_group_add_obj(state->popup_group,state->done);
        for(input=lv_indev_get_next(NULL);input;input=lv_indev_get_next(input)){
            if(lv_indev_get_display(input)==display && (lv_indev_get_type(input)==LV_INDEV_TYPE_KEYPAD || lv_indev_get_type(input)==LV_INDEV_TYPE_ENCODER)){
                ui_adv_time_input_t *saved=(ui_adv_time_input_t *)lv_malloc(sizeof(*saved));
                if(!saved)continue;
                saved->device=input;saved->previous=lv_indev_get_group(input);saved->focus=saved->previous?lv_group_get_focused(saved->previous):NULL;
                if(saved->focus && !lv_obj_add_event_cb(saved->focus,ui_adv_time_focus_deleted,LV_EVENT_DELETE,saved))saved->focus=NULL;
                saved->next=state->inputs;state->inputs=saved;
                lv_indev_add_event_cb(input,ui_adv_time_input_deleted,LV_EVENT_DELETE,saved);lv_indev_set_group(input,state->popup_group);
            }
        }
        lv_group_focus_obj(state->hours);
    }
    lv_obj_update_layout(state->popup);ui_adv_time_layout(state);return true;
}
UI_ADV_INLINE bool ui_adv_time_configure(lv_obj_t *root,const char *time,bool use_24_hour,unsigned minute_step,bool disabled)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);unsigned hour,minute;
    if(!state || !state->label || state->updating || !ui_adv_time_valid_step(minute_step) ||
       !ui_adv_time_parse(time,&hour,&minute) || minute%minute_step)return false;
    ui_adv_time_close_state(state,true);state->updating=true;
    state->hour=hour;state->minute=minute;state->minute_step=minute_step;state->use_24_hour=use_24_hour;state->disabled=disabled;
    lv_obj_set_state(root,LV_STATE_DISABLED,disabled);ui_adv_time_refresh_display(state);state->updating=false;return true;
}
UI_ADV_INLINE bool ui_adv_time_set_time(lv_obj_t *root,const char *time)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);
    return state && ui_adv_time_configure(root,time,state->use_24_hour,state->minute_step,state->disabled);
}
UI_ADV_INLINE bool ui_adv_time_set_options(lv_obj_t *root,bool use_24_hour,unsigned minute_step,bool disabled)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);
    return state && ui_adv_time_configure(root,state->text,use_24_hour,minute_step,disabled);
}
UI_ADV_INLINE const char *ui_adv_time_get_time(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);return state?state->text:"";
}
UI_ADV_INLINE const char *ui_adv_time_get_display_text(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);return state?state->display_text:"";
}
UI_ADV_INLINE bool ui_adv_time_get_use_24_hour(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);return state && state->use_24_hour;
}
UI_ADV_INLINE unsigned ui_adv_time_get_minute_step(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);return state?state->minute_step:1;
}
UI_ADV_INLINE bool ui_adv_time_get_disabled(lv_obj_t *root)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);return state && state->disabled;
}
UI_ADV_INLINE lv_obj_t *ui_adv_time_part(lv_obj_t *root,const char *name)
{
    ui_adv_time_state_t *state=ui_adv_time_state(root);
    if(!state || !name)return NULL;
    if(!strcmp(name,"Display") || !strcmp(name,"Label"))return state->label;
    if(!strcmp(name,"Popup"))return state->popup;
    if(!strcmp(name,"Picker"))return state->picker;
    if(!strcmp(name,"Hours") || !strcmp(name,"Hour"))return state->hours;
    if(!strcmp(name,"Minutes") || !strcmp(name,"Minute"))return state->minutes;
    if(!strcmp(name,"Period"))return state->period;
    if(!strcmp(name,"Highlight"))return state->highlight;
    if(!strcmp(name,"Done"))return state->done;
    if(!strcmp(name,"Cancel"))return state->cancel;
    return NULL;
}
UI_ADV_INLINE void ui_adv_time_root_event(lv_event_t *event)
{
    ui_adv_time_state_t *state=(ui_adv_time_state_t *)lv_event_get_user_data(event);
    lv_event_code_t code=lv_event_get_code(event);
    if(!state->root || state->closing || lv_event_get_target_obj(event)!=state->root)return;
    if(code==LV_EVENT_CLICKED){if(state->interactive)(void)ui_adv_time_open(state->root);}
    else if(code==LV_EVENT_KEY){
        uint32_t key=lv_event_get_key(event);
        if(key==LV_KEY_ESC)(void)ui_adv_time_close(state->root);
        else if(state->interactive && (key==LV_KEY_ENTER || key==' '))(void)ui_adv_time_open(state->root);
    }else{
        if(state->popup){ui_adv_time_sync_font(state);ui_adv_time_layout(state);}
    }
}
UI_ADV_INLINE lv_obj_t *ui_adv_time_create(lv_obj_t *parent,const char *time,bool use_24_hour,unsigned minute_step,bool disabled)
{
    ui_adv_time_state_t *state;lv_obj_t *root;
    if(!ui_adv_time_valid(time,minute_step))return NULL;
    state=(ui_adv_time_state_t *)lv_malloc(sizeof(*state));if(!state)return NULL;
    memset(state,0,sizeof(*state));state->interactive=true;
    root=lv_obj_create(parent);if(!root){lv_free(state);return NULL;}state->root=root;
    if(!lv_obj_add_event_cb(root,ui_adv_time_delete,LV_EVENT_DELETE,state)){lv_obj_delete(root);lv_free(state);return NULL;}
    lv_obj_set_scrollable(root,false);lv_obj_set_clickable(root,true);lv_obj_set_click_focusable(root,true);lv_obj_set_size(root,180,48);
    lv_obj_set_style_pad_all(root,8,LV_PART_MAIN);lv_obj_set_style_radius(root,8,LV_PART_MAIN);
    state->label=lv_label_create(root);if(!state->label){lv_obj_delete(root);return NULL;}
    lv_obj_remove_style_all(state->label);lv_obj_set_width(state->label,LV_PCT(100));lv_label_set_long_mode(state->label,LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(state->label,LV_TEXT_ALIGN_CENTER,LV_PART_MAIN);lv_obj_set_clickable(state->label,false);
    lv_obj_center(state->label);
    lv_obj_add_event_cb(state->label,ui_adv_time_child_deleted,LV_EVENT_DELETE,state);
    if(!ui_adv_time_configure(root,time,use_24_hour,minute_step,disabled)){lv_obj_delete(root);return NULL;}
    lv_obj_add_event_cb(root,ui_adv_time_root_event,LV_EVENT_CLICKED,state);lv_obj_add_event_cb(root,ui_adv_time_root_event,LV_EVENT_KEY,state);
    lv_obj_add_event_cb(root,ui_adv_time_root_event,LV_EVENT_SIZE_CHANGED,state);lv_obj_add_event_cb(root,ui_adv_time_root_event,LV_EVENT_STYLE_CHANGED,state);
    if(lv_group_get_default())lv_group_add_obj(lv_group_get_default(),root);
    return root;
}
#endif


#if UI_ADV_USE_CLOCK
#include <time.h>
#ifndef UI_ADV_CLOCK_COMPACT_FONT
#define UI_ADV_CLOCK_COMPACT_FONT 1
#endif
#if UI_ADV_CLOCK_COMPACT_FONT
#include "ClockFont.h"
#endif

/* A source supplies local calendar time on the LVGL thread. NULL selects the
 * platform clock (RTC/SNTP and timezone are configured by the application).
 * The source/context must outlive their registration. Reentrant mutation is
 * rejected; deleting the clock from a source callback is safely deferred. */
typedef bool (*ui_adv_clock_time_source_t)(void *context, struct tm *output);
typedef struct {
    lv_obj_t *root, *label;
    lv_timer_t *timer;
    ui_adv_clock_time_source_t source;
    void *context;
    bool use_24_hour : 1;
    bool show_date : 1;
    bool refreshing : 1;
    bool deleting : 1;
    bool use_compact_font : 1;
    char text[32];
} ui_adv_clock_state_t;

UI_ADV_INLINE void ui_adv_clock_delete(lv_event_t *event)
{
    ui_adv_clock_state_t *state=(ui_adv_clock_state_t *)lv_event_get_user_data(event);
    if(state->timer) {lv_timer_delete(state->timer);state->timer=NULL;}
    state->root=NULL;state->label=NULL;state->deleting=true;
    if(!state->refreshing) lv_free(state);
}
UI_ADV_INLINE ui_adv_clock_state_t *ui_adv_clock_state(lv_obj_t *root)
{
    uint32_t index;
    if(!root) return NULL;
    for(index=0;index<lv_obj_get_event_count(root);++index) {
        lv_event_dsc_t *descriptor=lv_obj_get_event_dsc(root,index);
        if(lv_event_dsc_get_cb(descriptor)==ui_adv_clock_delete)
            return (ui_adv_clock_state_t *)lv_event_dsc_get_user_data(descriptor);
    }
    return NULL;
}
UI_ADV_INLINE bool ui_adv_clock_system_time(void *context,struct tm *output)
{
    time_t current=time(NULL);
    (void)context;
    if(current==(time_t)-1) return false;
#if defined(_WIN32)
    return localtime_s(output,&current)==0;
#elif defined(__APPLE__) || defined(ESP_PLATFORM) || defined(ARDUINO) || defined(__USE_POSIX) || defined(_POSIX_THREAD_SAFE_FUNCTIONS)
    return localtime_r(&current,output)!=NULL;
#else
    /* ISO C fallback for platforms without a reentrant localtime API. Calls
     * remain serialized on the LVGL thread; a board can provide its own source. */
    struct tm *converted=localtime(&current);
    if(!converted) return false;
    *output=*converted;
    return true;
#endif
}
UI_ADV_INLINE bool ui_adv_clock_valid_time(const struct tm *value)
{
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    int year;
    unsigned maximum;
    if(value->tm_year< -1899 || value->tm_year>8099 || value->tm_mon<0 || value->tm_mon>11 ||
       value->tm_mday<1 || value->tm_hour<0 || value->tm_hour>23 || value->tm_min<0 || value->tm_min>59)
        return false;
    year=value->tm_year+1900;
    maximum=days[value->tm_mon]+(value->tm_mon==1 && (!(year%400) || (!(year%4) && year%100)));
    return (unsigned)value->tm_mday<=maximum;
}
UI_ADV_INLINE bool ui_adv_clock_refresh_live(lv_obj_t *root,bool *alive)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    struct tm value={0};
    char text[32];
    bool valid;
    int hour, length;
    *alive=false;
    if(!state || state->refreshing) return false;
    *alive=true;
    state->refreshing=true;
    valid=(state->source ? state->source : ui_adv_clock_system_time)(state->context,&value);
    if(state->deleting) {*alive=false;lv_free(state);return false;}
    valid=valid && ui_adv_clock_valid_time(&value);
    if(valid) {
        hour=state->use_24_hour ? value.tm_hour : value.tm_hour%12;
        if(!state->use_24_hour && !hour) hour=12;
        length=state->use_24_hour ? snprintf(text,sizeof text,"%02d:%02d",hour,value.tm_min) :
            snprintf(text,sizeof text,"%d:%02d %s",hour,value.tm_min,value.tm_hour<12?"AM":"PM");
        if(state->show_date && length>0 && (size_t)length<sizeof text)
            snprintf(text+length,sizeof text-(size_t)length,"\n%04d-%02d-%02d",value.tm_year+1900,value.tm_mon+1,value.tm_mday);
    } else {
        strcpy(text,state->show_date ? "--:--\n---- -- --" : "--:--");
    }
    if(strcmp(state->text,text)!=0) {
        strcpy(state->text,text);
        lv_label_set_text(state->label,state->text);
    }
    if(state->deleting) {*alive=false;lv_free(state);return false;}
    state->refreshing=false;
    return valid;
}
UI_ADV_INLINE bool ui_adv_clock_refresh(lv_obj_t *root)
{
    bool alive;
    return ui_adv_clock_refresh_live(root,&alive);
}
UI_ADV_INLINE void ui_adv_clock_tick(lv_timer_t *timer)
{
    ui_adv_clock_state_t *state=(ui_adv_clock_state_t *)lv_timer_get_user_data(timer);
    (void)ui_adv_clock_refresh(state->root);
}
UI_ADV_INLINE lv_obj_t *ui_adv_clock_create(lv_obj_t *parent)
{
    ui_adv_clock_state_t *state=(ui_adv_clock_state_t *)lv_malloc(sizeof(ui_adv_clock_state_t));
    lv_obj_t *root;
    if(!state) return NULL;
    memset(state,0,sizeof(*state));
    root=lv_obj_create(parent);
    if(!root) {lv_free(state);return NULL;}
    state->root=root;
    state->label=lv_label_create(root);
    if(!state->label) {lv_obj_delete(root);lv_free(state);return NULL;}
    lv_obj_set_size(root,220,84);
    lv_obj_set_scrollable(root,false);
    lv_obj_set_style_pad_all(root,8,LV_PART_MAIN);
    lv_obj_set_width(state->label,LV_PCT(100));
    lv_obj_set_height(state->label,LV_SIZE_CONTENT);
    lv_obj_set_style_text_align(root,LV_TEXT_ALIGN_CENTER,LV_PART_MAIN);
    lv_obj_set_clickable(state->label,false);
    lv_obj_align(state->label,LV_ALIGN_CENTER,0,0);
    if(!lv_obj_add_event_cb(root,ui_adv_clock_delete,LV_EVENT_DELETE,state)) {
        lv_obj_delete(root);lv_free(state);return NULL;
    }
    state->timer=lv_timer_create(ui_adv_clock_tick,30000,state);
    if(!state->timer) {lv_obj_delete(root);return NULL;}
    (void)ui_adv_clock_refresh(root);
    return root;
}
UI_ADV_INLINE bool ui_adv_clock_set_format(lv_obj_t *root,bool use_24_hour,bool show_date)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    bool alive;
    if(!state || state->refreshing) return false;
    state->use_24_hour=use_24_hour;state->show_date=show_date;
    (void)ui_adv_clock_refresh_live(root,&alive);
    return alive;
}
UI_ADV_INLINE bool ui_adv_clock_set_time_source(lv_obj_t *root,ui_adv_clock_time_source_t source,void *context)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    bool alive;
    if(!state || state->refreshing) return false;
    state->source=source;state->context=context;
    (void)ui_adv_clock_refresh_live(root,&alive);
    return alive;
}
/* Compact typography is an explicit opt-in. Otherwise the label inherits the
 * normal root/project font, including immediate changes to that font. */
UI_ADV_INLINE bool ui_adv_clock_set_compact_font(lv_obj_t *root,bool enabled)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    if(!state || state->refreshing) return false;
#if !UI_ADV_CLOCK_COMPACT_FONT
    if(enabled) return false;
    state->use_compact_font=false;
    return true;
#else
    {
        lv_style_value_t local;
        bool own_override=lv_obj_get_local_style_prop(state->label,LV_STYLE_TEXT_FONT,&local,LV_PART_MAIN)==LV_STYLE_RES_FOUND &&
            local.ptr==ui_adv_clock_font();
        state->use_compact_font=enabled;
        state->refreshing=true;
        if(enabled) {
            if(!own_override)lv_obj_set_style_text_font(state->label,ui_adv_clock_font(),LV_PART_MAIN);
        } else if(own_override)lv_obj_remove_local_style_prop(state->label,LV_STYLE_TEXT_FONT,LV_PART_MAIN);
        if(state->deleting) {lv_free(state);return false;}
        state->refreshing=false;
        return true;
    }
#endif
}
UI_ADV_INLINE bool ui_adv_clock_get_use_compact_font(lv_obj_t *root)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    return state && state->use_compact_font;
}
UI_ADV_INLINE lv_obj_t *ui_adv_clock_part(lv_obj_t *root,const char *name)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    if(!state || !name) return NULL;
    return !strcmp(name,"Label") || !strcmp(name,"Display") || !strcmp(name,"Text") ? state->label : NULL;
}
UI_ADV_INLINE const char *ui_adv_clock_get_text(lv_obj_t *root)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    return state ? state->text : "";
}
UI_ADV_INLINE bool ui_adv_clock_get_use_24_hour(lv_obj_t *root)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    return state && state->use_24_hour;
}
UI_ADV_INLINE bool ui_adv_clock_get_show_date(lv_obj_t *root)
{
    ui_adv_clock_state_t *state=ui_adv_clock_state(root);
    return state && state->show_date;
}
#endif

#if UI_ADV_USE_RADIO_GROUP || UI_ADV_USE_CHECKBOX_BUTTON || UI_ADV_USE_LABELED_CHECKBOX || UI_ADV_USE_DATE_PICKER || UI_ADV_USE_MENU
typedef struct ui_adv_state_t ui_adv_state_t;
typedef struct ui_adv_node_t {
    struct ui_adv_node_t *next;
    ui_adv_state_t *owner;
    lv_obj_t *object;
    uint32_t id, parent;
    bool disabled;
} ui_adv_node_t;
struct ui_adv_state_t {
    lv_obj_t *root, *title, *label, *description, *content, *back, *popup, *calendar;
    ui_adv_node_t *nodes, *tail;
    int32_t selected;
    uint32_t page;
    uint8_t kind, first_day;
    bool checked, updating, interactive;
    char date[11], minimum[11], maximum[11], format[11];
    char *caption, *placeholder;
    void *date_grid;
};
enum { UI_ADV_RADIO=1, UI_ADV_CHECKBOX=2, UI_ADV_LABELED=3, UI_ADV_DATE=4, UI_ADV_MENU=5 };

UI_ADV_INLINE char *ui_adv_copy(const char *text)
{
    size_t size = strlen(text ? text : "") + 1;
    char *result = (char *)lv_malloc(size);
    if (result) memcpy(result, text ? text : "", size);
    return result;
}
UI_ADV_INLINE void ui_adv_delete(lv_event_t *event)
{
    ui_adv_state_t *state = (ui_adv_state_t *)lv_event_get_user_data(event);
    ui_adv_node_t *node = state->nodes;
    if (state->popup) { lv_obj_delete(state->popup); state->popup = NULL; }
    while (node) { ui_adv_node_t *next = node->next; lv_free(node); node = next; }
    lv_free(state->caption);
    lv_free(state->placeholder);
    lv_free(state->date_grid);
    lv_free(state);
}
UI_ADV_INLINE ui_adv_state_t *ui_adv_state(lv_obj_t *root)
{
    uint32_t index;
    if (!root) return NULL;
    for (index=0; index<lv_obj_get_event_count(root); ++index) {
        lv_event_dsc_t *descriptor = lv_obj_get_event_dsc(root, index);
        if (lv_event_dsc_get_cb(descriptor) == ui_adv_delete)
            return (ui_adv_state_t *)lv_event_dsc_get_user_data(descriptor);
    }
    return NULL;
}
UI_ADV_INLINE lv_obj_t *ui_adv_button(lv_obj_t *parent, const char *text)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_t *label = lv_label_create(button);
    lv_obj_set_scrollable(button, false);
    lv_obj_set_style_shadow_width(button, 0, LV_PART_MAIN);
    lv_obj_set_height(button, 38);
    lv_label_set_text(label, text ? text : "");
    lv_obj_center(label);
    return button;
}
UI_ADV_INLINE lv_obj_t *ui_adv_create(lv_obj_t *parent, uint8_t kind)
{
    ui_adv_state_t *state = (ui_adv_state_t *)lv_malloc(sizeof(ui_adv_state_t));
    lv_obj_t *root;
    if (!state) return NULL;
    memset(state, 0, sizeof(*state));
    root = lv_obj_create(parent);
    if (!root) { lv_free(state); return NULL; }
    state->root=root; state->kind=kind; state->selected=-1; state->interactive=true;
    lv_obj_add_event_cb(root, ui_adv_delete, LV_EVENT_DELETE, state);
    lv_obj_set_style_pad_all(root, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_row(root, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_column(root, 6, LV_PART_MAIN);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    return root;
}
UI_ADV_INLINE ui_adv_node_t *ui_adv_node(ui_adv_state_t *state, uint32_t id)
{
    ui_adv_node_t *node;
    for (node=state->nodes; node; node=node->next) if (node->id==id) return node;
    return NULL;
}
UI_ADV_INLINE void ui_adv_set_interactive_legacy(lv_obj_t *root, bool interactive)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node;
    if (!state) return;
    state->interactive=interactive;
    if (state->kind==UI_ADV_RADIO)
        for (node=state->nodes;node;node=node->next) lv_obj_set_checkable(node->object,interactive);
    if ((state->kind==UI_ADV_CHECKBOX || state->kind==UI_ADV_LABELED) && state->label)
        lv_obj_set_checkable(state->label,interactive);
    if (!interactive && state->popup) lv_obj_set_hidden(state->popup,true);
}
UI_ADV_INLINE ui_adv_node_t *ui_adv_append(ui_adv_state_t *state, uint32_t id, uint32_t parent, bool disabled)
{
    ui_adv_node_t *node = (ui_adv_node_t *)lv_malloc(sizeof(ui_adv_node_t));
    if (!node) return NULL;
    memset(node, 0, sizeof(*node));
    node->id=id; node->parent=parent; node->disabled=disabled; node->owner=state;
    if (state->tail) state->tail->next=node;
    else state->nodes=node;
    state->tail=node;
    return node;
}
UI_ADV_INLINE void ui_adv_clear(lv_obj_t *root)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node;
    if (!state) return;
    node=state->nodes;
    state->nodes=NULL; state->tail=NULL;
    while (node) {
        ui_adv_node_t *next=node->next;
        if (node->object) lv_obj_delete(node->object);
        lv_free(node); node=next;
    }
    state->selected=-1; state->page=0;
}
UI_ADV_INLINE lv_obj_t *ui_adv_part(lv_obj_t *root, const char *name)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node;
    unsigned id;
    if (!state || !name) return NULL;
    if (!strcmp(name,"Title")) return state->title;
    if (!strcmp(name,"Label") || !strcmp(name,"Checkbox") || !strcmp(name,"Display")) return state->label;
    if (!strcmp(name,"Description")) return state->description;
    if (!strcmp(name,"Content") || !strcmp(name,"Menu")) return state->content;
    if (!strcmp(name,"Back")) return state->back;
    if (!strcmp(name,"Popup")) return state->popup;
    if (!strcmp(name,"Calendar")) return state->calendar;
    if (sscanf(name,"Option%u",&id)==1 || sscanf(name,"Item%u",&id)==1) {
        node=ui_adv_node(state,(uint32_t)id);
        return node ? node->object : NULL;
    }
    return NULL;
}
#endif

#if UI_ADV_USE_RADIO_GROUP
UI_ADV_INLINE bool ui_adv_radio_set_selected(lv_obj_t *root, int32_t selected)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node;
    if (!state || selected< -1) return false;
    node=selected>=0 ? ui_adv_node(state,(uint32_t)selected) : NULL;
    if (selected>=0 && (!node || node->disabled)) return false;
    state->selected=selected;
    for (node=state->nodes; node; node=node->next)
        lv_obj_set_state(node->object, LV_STATE_CHECKED, selected==(int32_t)node->id);
    return true;
}
UI_ADV_INLINE int32_t ui_adv_radio_get_selected(lv_obj_t *root)
{ ui_adv_state_t *state=ui_adv_state(root); return state ? state->selected : -1; }
UI_ADV_INLINE void ui_adv_radio_event(lv_event_t *event)
{
    ui_adv_node_t *node=(ui_adv_node_t *)lv_event_get_user_data(event);
    if (node->disabled || !node->owner->interactive) return;
    if (ui_adv_radio_set_selected(node->owner->root,(int32_t)node->id))
        lv_obj_send_event(node->owner->root, LV_EVENT_VALUE_CHANGED, NULL);
}
UI_ADV_INLINE lv_obj_t *ui_adv_radio_create(lv_obj_t *parent, const char *title, bool horizontal)
{
    lv_obj_t *root=ui_adv_create(parent,UI_ADV_RADIO);
    ui_adv_state_t *state=ui_adv_state(root);
    if (!root) return NULL;
    lv_obj_set_size(root,300,150);
    state->title=lv_label_create(root);
    lv_label_set_text(state->title,title ? title : "");
    state->content=lv_obj_create(root);
    lv_obj_remove_style_all(state->content);
    lv_obj_set_size(state->content,LV_PCT(100),LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(state->content,horizontal ? LV_FLEX_FLOW_ROW_WRAP : LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(state->content,6,LV_PART_MAIN);
    lv_obj_set_style_pad_column(state->content,6,LV_PART_MAIN);
    return root;
}
UI_ADV_INLINE bool ui_adv_radio_add(lv_obj_t *root, const char *text, bool disabled)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node;
    uint32_t id;
    if (!state) return false;
    id=state->tail ? state->tail->id+1 : 0;
    node=ui_adv_append(state,id,0,disabled);
    if (!node) return false;
    node->object=ui_adv_button(state->content,text);
    lv_obj_set_width(node->object,LV_SIZE_CONTENT);
    lv_obj_set_checkable(node->object,state->interactive);
    lv_obj_set_style_radius(node->object,LV_RADIUS_CIRCLE,LV_PART_MAIN);
    lv_obj_set_state(node->object,LV_STATE_DISABLED,disabled);
    lv_obj_add_event_cb(node->object,ui_adv_radio_event,LV_EVENT_CLICKED,node);
    return true;
}
#endif

#if UI_ADV_USE_CHECKBOX_BUTTON || UI_ADV_USE_LABELED_CHECKBOX
UI_ADV_INLINE void ui_adv_checkbox_set_checked(lv_obj_t *root, bool checked)
{
    ui_adv_state_t *state=ui_adv_state(root);
    if (!state) return;
    state->checked=checked;
    lv_obj_set_state(root,LV_STATE_CHECKED,checked);
    lv_obj_set_state(state->label,LV_STATE_CHECKED,checked);
}
UI_ADV_INLINE bool ui_adv_checkbox_get_checked(lv_obj_t *root)
{ ui_adv_state_t *state=ui_adv_state(root); return state ? state->checked : false; }
UI_ADV_INLINE void ui_adv_checkbox_event(lv_event_t *event)
{
    ui_adv_state_t *state=(ui_adv_state_t *)lv_event_get_user_data(event);
    lv_obj_t *target=lv_event_get_target_obj(event);
    if (!state->interactive || lv_obj_has_state(state->root,LV_STATE_DISABLED)) return;
    if (target==state->label) ui_adv_checkbox_set_checked(state->root,lv_obj_has_state(state->label,LV_STATE_CHECKED));
    else ui_adv_checkbox_set_checked(state->root,!state->checked);
    lv_obj_send_event(state->root,LV_EVENT_VALUE_CHANGED,NULL);
}
UI_ADV_INLINE lv_obj_t *ui_adv_checkbox_create(lv_obj_t *parent, const char *text, const char *description, bool nested)
{
    lv_obj_t *root=ui_adv_create(parent,nested ? UI_ADV_LABELED : UI_ADV_CHECKBOX);
    ui_adv_state_t *state=ui_adv_state(root);
    if (!root) return NULL;
    lv_obj_set_size(root,nested ? 260 : 170,nested ? 96 : 44);
    lv_obj_set_scrollable(root,false);
    lv_obj_set_clickable(root,true);
    lv_obj_set_style_border_color(root,lv_theme_get_color_primary(root),(lv_style_selector_t)LV_PART_MAIN | LV_STATE_CHECKED);
    if (!nested) {
        lv_obj_set_style_bg_color(root,lv_theme_get_color_primary(root),(lv_style_selector_t)LV_PART_MAIN | LV_STATE_CHECKED);
        lv_obj_set_style_bg_opa(root,LV_OPA_20,(lv_style_selector_t)LV_PART_MAIN | LV_STATE_CHECKED);
    }
    state->label=lv_checkbox_create(root);
    lv_checkbox_set_text(state->label,text ? text : "");
    lv_obj_set_width(state->label,LV_PCT(100));
    lv_obj_add_event_cb(state->label,ui_adv_checkbox_event,LV_EVENT_VALUE_CHANGED,state);
    if (nested) {
        state->description=lv_label_create(root);
        lv_obj_set_width(state->description,LV_PCT(100));
        lv_label_set_long_mode(state->description,LV_LABEL_LONG_MODE_WRAP);
        lv_label_set_text(state->description,description ? description : "");
        lv_obj_set_clickable(state->description,false);
        lv_obj_set_style_text_opa(state->description,LV_OPA_70,LV_PART_MAIN);
    }
    lv_obj_add_event_cb(root,ui_adv_checkbox_event,LV_EVENT_CLICKED,state);
    return root;
}
#endif

#if UI_ADV_USE_DATE_PICKER
typedef struct {
    const char *map[56];
    char numbers[42][3];
} ui_adv_date_grid_t;
UI_ADV_INLINE bool ui_adv_date_parse(const char *text, lv_calendar_date_t *date)
{
    unsigned year,month,day;
    unsigned days;
    size_t index;
    static const uint8_t month_days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    if (!text || strlen(text)!=10 || text[4]!='-' || text[7]!='-') return false;
    for (index=0; index<10; ++index) if (index!=4 && index!=7 && (text[index]<'0' || text[index]>'9')) return false;
    if (sscanf(text,"%4u-%2u-%2u",&year,&month,&day)!=3 || year<1 || year>9999 || month<1 || month>12) return false;
    days=month_days[month-1];
    if (month==2 && year%4==0 && (year%100!=0 || year%400==0)) ++days;
    if (day<1 || day>days) return false;
    if (date) { date->year=(uint16_t)year; date->month=(uint8_t)month; date->day=(uint8_t)day; }
    return true;
}
UI_ADV_INLINE bool ui_adv_date_set_date(lv_obj_t *root, const char *iso)
{
    ui_adv_state_t *state=ui_adv_state(root);
    lv_calendar_date_t date;
    char display[16];
    if (!state || !iso) return false;
    if (*iso && (!ui_adv_date_parse(iso,&date) || (*state->minimum && strcmp(iso,state->minimum)<0) || (*state->maximum && strcmp(iso,state->maximum)>0))) return false;
    memcpy(state->date,iso,strlen(iso)+1);
    if (!*iso) lv_label_set_text(lv_obj_get_child(state->label,0),state->placeholder ? state->placeholder : "Select date");
    else {
        if (!strcmp(state->format,"dd/mm/yyyy")) (void)snprintf(display,sizeof(display),"%02u/%02u/%04u",(unsigned)date.day,(unsigned)date.month,(unsigned)date.year);
        else if (!strcmp(state->format,"mm/dd/yyyy")) (void)snprintf(display,sizeof(display),"%02u/%02u/%04u",(unsigned)date.month,(unsigned)date.day,(unsigned)date.year);
        else memcpy(display,iso,11);
        lv_label_set_text(lv_obj_get_child(state->label,0),display);
    }
    return true;
}
UI_ADV_INLINE const char *ui_adv_date_get_date(lv_obj_t *root)
{ ui_adv_state_t *state=ui_adv_state(root); return state ? state->date : ""; }
UI_ADV_INLINE void ui_adv_date_close(lv_obj_t *root)
{
    ui_adv_state_t *state=ui_adv_state(root);
    if (state && state->popup) {
        lv_group_t *group=lv_obj_get_group(state->label);
        lv_obj_t *focused=group ? lv_group_get_focused(group) : NULL;
        bool restore=false;
        while (focused) {
            if (focused==state->popup) { restore=true; break; }
            focused=lv_obj_get_parent(focused);
        }
        lv_obj_set_hidden(state->popup,true);
        if (restore) lv_group_focus_obj(state->label);
    }
}
/* The overlay belongs to the screen for clipping/stacking, rather than to the
 * picker. Bridge only its inherited main font; explicit calendar/header/item
 * state styles remain free to override this normal inheritance. */
UI_ADV_INLINE void ui_adv_date_popup_font(ui_adv_state_t *state)
{
    const lv_font_t *font;
    if(!state->popup) return;
    font=lv_obj_get_style_text_font(state->root,LV_PART_MAIN);
    if(lv_obj_get_style_text_font(state->popup,LV_PART_MAIN)!=font)
        lv_obj_set_style_text_font(state->popup,font,LV_PART_MAIN);
}
UI_ADV_INLINE void ui_adv_date_font_event(lv_event_t *event)
{
    ui_adv_state_t *state=(ui_adv_state_t *)lv_event_get_user_data(event);
    if(lv_event_get_target_obj(event)==state->root && state->popup && !lv_obj_is_hidden(state->popup))
        ui_adv_date_popup_font(state);
}
/* LVGL's built-in week start is a build option. Replace only its public button
 * map, retaining its public calendar/navigation/pressed-date APIs. Each popup
 * owns this small map, so different pickers can use different first weekdays. */
UI_ADV_INLINE void ui_adv_date_refresh(ui_adv_state_t *state)
{
    const lv_calendar_date_t *shown;
    ui_adv_date_grid_t *grid=(ui_adv_date_grid_t *)state->date_grid;
    lv_obj_t *matrix;
    uint32_t year,month,weekday,offset,day,index,column,row,count;
    static const char *days[7]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    static const uint8_t lengths[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    char iso[16];
    if (!state->calendar || !grid) return;
    shown=lv_calendar_get_showed_date(state->calendar);
    year=shown->year; month=shown->month;
    if (year<1 || year>9999 || month<1 || month>12) return;
    {
        uint32_t adjustment=month<3 ? 1u : 0u;
        uint32_t previous=year-adjustment;
        weekday=(1u+31u*(month-2u+12u*adjustment)/12u+previous+previous/4u-previous/100u+previous/400u)%7u;
    }
    offset=(weekday+7u-state->first_day)%7u;
    count=lengths[month-1];
    if (month==2 && year%4==0 && (year%100!=0 || year%400==0)) ++count;
    index=0;
    for (column=0;column<7;++column) grid->map[index++]=days[(column+state->first_day)%7];
    grid->map[index++]="\n";
    for (row=0;row<6;++row) {
        for (column=0;column<7;++column) {
            uint32_t cell=row*7+column;
            day=cell>=offset ? cell-offset+1 : 0;
            if (day && day<=count) (void)snprintf(grid->numbers[cell],3,"%u",(unsigned)day);
            else { grid->numbers[cell][0]=' '; grid->numbers[cell][1]='\0'; }
            grid->map[index++]=grid->numbers[cell];
        }
        grid->map[index++]=row<5 ? "\n" : "";
    }
    matrix=lv_calendar_get_btnmatrix(state->calendar);
    lv_buttonmatrix_set_map(matrix,grid->map);
    lv_buttonmatrix_clear_button_ctrl_all(matrix,(lv_buttonmatrix_ctrl_t)(LV_BUTTONMATRIX_CTRL_DISABLED | LV_BUTTONMATRIX_CTRL_CHECKED | LV_BUTTONMATRIX_CTRL_CUSTOM_1 | LV_BUTTONMATRIX_CTRL_CUSTOM_2));
    for (index=0;index<49;++index) {
        bool disabled=index<7;
        if (index>=7) {
            uint32_t cell=index-7;
            day=cell>=offset ? cell-offset+1 : 0;
            if (!day || day>count) disabled=true;
            else {
                (void)snprintf(iso,sizeof(iso),"%04u-%02u-%02u",(unsigned)year,(unsigned)month,(unsigned)day);
                if ((*state->minimum && strcmp(iso,state->minimum)<0) || (*state->maximum && strcmp(iso,state->maximum)>0)) disabled=true;
                if (!strcmp(iso,state->date)) lv_buttonmatrix_set_button_ctrl(matrix,index,LV_BUTTONMATRIX_CTRL_CHECKED);
            }
        }
        if (disabled) lv_buttonmatrix_set_button_ctrl(matrix,index,LV_BUTTONMATRIX_CTRL_DISABLED);
    }
}
UI_ADV_INLINE void ui_adv_date_month(lv_event_t *event)
{ ui_adv_date_refresh((ui_adv_state_t *)lv_event_get_user_data(event)); }
UI_ADV_INLINE void ui_adv_date_event(lv_event_t *event)
{
    ui_adv_state_t *state=(ui_adv_state_t *)lv_event_get_user_data(event);
    lv_event_code_t code=lv_event_get_code(event);
    if (code==LV_EVENT_DELETE) { state->popup=NULL; state->calendar=NULL; return; }
    if (!state->interactive) return;
    if (code==LV_EVENT_KEY && lv_event_get_key(event)==LV_KEY_ESC) { ui_adv_date_close(state->root); return; }
    if (code==LV_EVENT_CLICKED) {
        if (lv_event_get_target_obj(event)==state->popup) ui_adv_date_close(state->root);
        return;
    }
    if (code==LV_EVENT_VALUE_CHANGED) {
        lv_calendar_date_t date;
        char iso[16];
        if (lv_calendar_get_pressed_date(state->calendar,&date)!=LV_RESULT_OK) return;
        (void)snprintf(iso,sizeof(iso),"%04u-%02u-%02u",(unsigned)date.year,(unsigned)date.month,(unsigned)date.day);
        if (ui_adv_date_set_date(state->root,iso)) {
            ui_adv_date_close(state->root);
            lv_obj_send_event(state->root,LV_EVENT_VALUE_CHANGED,NULL);
        }
    }
}
UI_ADV_INLINE void ui_adv_date_open(lv_obj_t *root)
{
    ui_adv_state_t *state=ui_adv_state(root);
    lv_calendar_date_t date;
    lv_obj_t *screen;
    int32_t width,height;
    if (!state || !state->interactive || lv_obj_has_state(root,LV_STATE_DISABLED)) return;
    screen=lv_obj_get_screen(root);
    if (!state->popup) {
        if (!state->date_grid) state->date_grid=lv_malloc(sizeof(ui_adv_date_grid_t));
        if (!state->date_grid) return;
        state->popup=lv_obj_create(screen);
        lv_obj_remove_style_all(state->popup);
        lv_obj_set_size(state->popup,LV_PCT(100),LV_PCT(100));
        lv_obj_set_clickable(state->popup,true);
        lv_obj_set_floating(state->popup,true);
        lv_obj_set_scrollable(state->popup,false);
        lv_obj_set_style_bg_color(state->popup,lv_color_black(),LV_PART_MAIN);
        lv_obj_set_style_bg_opa(state->popup,LV_OPA_30,LV_PART_MAIN);
        lv_obj_add_event_cb(state->popup,ui_adv_date_event,LV_EVENT_CLICKED,state);
        lv_obj_add_event_cb(state->popup,ui_adv_date_event,LV_EVENT_KEY,state);
        lv_obj_add_event_cb(state->popup,ui_adv_date_event,LV_EVENT_DELETE,state);
        state->calendar=lv_calendar_create(state->popup);
#if LV_USE_CALENDAR_HEADER_ARROW
        lv_obj_add_event_cb(lv_calendar_add_header_arrow(state->calendar),ui_adv_date_month,LV_EVENT_VALUE_CHANGED,state);
#endif
        lv_obj_add_event_cb(state->calendar,ui_adv_date_event,LV_EVENT_VALUE_CHANGED,state);
        lv_obj_add_event_cb(state->calendar,ui_adv_date_event,LV_EVENT_KEY,state);
    }
    ui_adv_date_popup_font(state);
    lv_obj_update_layout(screen);
    width=lv_obj_get_width(screen)-16; height=lv_obj_get_height(screen)-16;
    if (width>300) width=300;
    if (height>300) height=300;
    if (width<1) width=1;
    if (height<1) height=1;
    lv_obj_set_size(state->calendar,width,height);
    lv_obj_center(state->calendar);
    if (!ui_adv_date_parse(state->date,&date) && !ui_adv_date_parse(state->minimum,&date)) {
        date.year=2026; date.month=1; date.day=1;
    }
    lv_calendar_set_today_date(state->calendar,date.year,date.month,date.day);
    lv_calendar_set_month_shown(state->calendar,date.year,date.month);
    ui_adv_date_refresh(state);
    lv_obj_set_hidden(state->popup,false);
    lv_obj_move_foreground(state->popup);
    {
        lv_group_t *group=lv_obj_get_group(state->label);
        if (group) {
            lv_obj_t *matrix=lv_calendar_get_btnmatrix(state->calendar);
            lv_group_add_obj(group,matrix);
            lv_group_focus_obj(matrix);
        }
    }
}
UI_ADV_INLINE void ui_adv_date_trigger(lv_event_t *event)
{ ui_adv_date_open((lv_obj_t *)lv_event_get_user_data(event)); }
UI_ADV_INLINE lv_obj_t *ui_adv_date_create(lv_obj_t *parent, const char *date, const char *format,
    const char *minimum, const char *maximum, const char *placeholder, uint8_t first_day, bool disabled)
{
    lv_obj_t *root=ui_adv_create(parent,UI_ADV_DATE);
    ui_adv_state_t *state=ui_adv_state(root);
    if (!root) return NULL;
    lv_obj_set_size(root,200,44);
    lv_obj_set_style_pad_all(root,0,LV_PART_MAIN);
    lv_obj_set_style_border_width(root,0,LV_PART_MAIN);
    lv_obj_set_scrollable(root,false);
    state->placeholder=ui_adv_copy(placeholder ? placeholder : "Select date");
    if (!state->placeholder) { lv_obj_delete(root); return NULL; }
    state->first_day=first_day;
    (void)snprintf(state->format,sizeof(state->format),"%s",format ? format : "yyyy-mm-dd");
    (void)snprintf(state->minimum,sizeof(state->minimum),"%s",minimum ? minimum : "");
    (void)snprintf(state->maximum,sizeof(state->maximum),"%s",maximum ? maximum : "");
    state->label=ui_adv_button(root,"");
    lv_obj_set_size(state->label,LV_PCT(100),LV_PCT(100));
    lv_obj_set_state(root,LV_STATE_DISABLED,disabled);
    lv_obj_set_state(state->label,LV_STATE_DISABLED,disabled);
    lv_obj_add_event_cb(state->label,ui_adv_date_trigger,LV_EVENT_CLICKED,root);
    lv_obj_add_event_cb(state->label,ui_adv_date_event,LV_EVENT_KEY,state);
    lv_obj_add_event_cb(root,ui_adv_date_event,LV_EVENT_KEY,state);
    lv_obj_add_event_cb(root,ui_adv_date_font_event,LV_EVENT_STYLE_CHANGED,state);
    if (!ui_adv_date_set_date(root,date ? date : "")) { lv_obj_delete(root); return NULL; }
    return root;
}
#endif

#if UI_ADV_USE_MENU
UI_ADV_INLINE bool ui_adv_menu_children(ui_adv_state_t *state, uint32_t id)
{ ui_adv_node_t *node; for (node=state->nodes; node; node=node->next) if (node->parent==id) return true; return false; }
UI_ADV_INLINE void ui_adv_menu_show(lv_obj_t *root, uint32_t page)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node;
    if (!state) return;
    state->page=page;
    lv_obj_set_hidden(state->back,page==0);
    node=page ? ui_adv_node(state,page) : NULL;
    lv_label_set_text(state->title,node ? lv_label_get_text(lv_obj_get_child(node->object,0)) : state->caption);
    for (node=state->nodes; node; node=node->next) {
        lv_obj_set_hidden(node->object,node->parent!=page);
        lv_obj_set_state(node->object,LV_STATE_CHECKED,(int32_t)node->id==state->selected);
        if (lv_obj_get_child_count(node->object)>1)
            lv_obj_set_hidden(lv_obj_get_child(node->object,1),!ui_adv_menu_children(state,node->id));
    }
}
UI_ADV_INLINE bool ui_adv_menu_set_selected(lv_obj_t *root, uint32_t selected)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node, *ancestor;
    uint32_t hops=0;
    if (!state) return false;
    if (!selected) { state->selected=0; ui_adv_menu_show(root,state->page); return true; }
    node=ui_adv_node(state,selected);
    if (!node || node->disabled || ui_adv_menu_children(state,selected)) return false;
    ancestor=node;
    while (ancestor->parent) {
        ancestor=ui_adv_node(state,ancestor->parent);
        if (!ancestor || ancestor->disabled || ++hops>256) return false;
    }
    state->selected=(int32_t)selected;
    ui_adv_menu_show(root,node->parent);
    return true;
}
UI_ADV_INLINE uint32_t ui_adv_menu_get_selected(lv_obj_t *root)
{ ui_adv_state_t *state=ui_adv_state(root); return state && state->selected>0 ? (uint32_t)state->selected : 0; }
UI_ADV_INLINE void ui_adv_menu_focus(lv_obj_t *source, lv_obj_t *target)
{
    lv_group_t *group=lv_obj_get_group(source);
    if (!target) return;
    if (group) lv_group_add_obj(group,target);
    if (lv_obj_get_group(target)) lv_group_focus_obj(target);
}
UI_ADV_INLINE void ui_adv_menu_event(lv_event_t *event)
{
    ui_adv_node_t *node=(ui_adv_node_t *)lv_event_get_user_data(event);
    ui_adv_state_t *state=node->owner;
    ui_adv_node_t *candidate,*first=NULL,*last=NULL,*previous=NULL,*next=NULL;
    if (node->disabled || !node->owner->interactive) return;
    if (lv_event_get_code(event)==LV_EVENT_KEY) {
        uint32_t key=lv_event_get_key(event);
        if (key==LV_KEY_LEFT) {
            candidate=ui_adv_node(state,state->page);
            ui_adv_menu_show(state->root,candidate ? candidate->parent : 0);
            if (candidate) ui_adv_menu_focus(node->object,candidate->object);
            return;
        }
        if (key==LV_KEY_UP || key==LV_KEY_DOWN) {
            bool passed=false;
            for (candidate=state->nodes;candidate;candidate=candidate->next) {
                if (candidate->parent!=state->page || candidate->disabled) continue;
                if (!first) first=candidate;
                if (candidate==node) { previous=last; passed=true; }
                else if (passed && !next) next=candidate;
                last=candidate;
            }
            candidate=key==LV_KEY_UP ? (previous ? previous : last) : (next ? next : first);
            if (candidate) ui_adv_menu_focus(node->object,candidate->object);
            return;
        }
        if (key!=LV_KEY_RIGHT) return;
    }
    if (ui_adv_menu_children(state,node->id)) {
        ui_adv_menu_show(state->root,node->id);
        for (candidate=state->nodes;candidate;candidate=candidate->next)
            if (candidate->parent==node->id && !candidate->disabled) { ui_adv_menu_focus(node->object,candidate->object);break; }
    }
    else if (lv_event_get_code(event)==LV_EVENT_CLICKED && ui_adv_menu_set_selected(state->root,node->id))
        lv_obj_send_event(state->root,LV_EVENT_VALUE_CHANGED,NULL);
}
UI_ADV_INLINE void ui_adv_menu_back(lv_event_t *event)
{
    ui_adv_state_t *state=(ui_adv_state_t *)lv_event_get_user_data(event);
    if (!state->interactive) return;
    ui_adv_node_t *node=ui_adv_node(state,state->page);
    ui_adv_menu_show(state->root,node ? node->parent : 0);
    if (node) ui_adv_menu_focus(state->back,node->object);
}
UI_ADV_INLINE lv_obj_t *ui_adv_menu_create(lv_obj_t *parent, const char *title)
{
    lv_obj_t *root=ui_adv_create(parent,UI_ADV_MENU);
    ui_adv_state_t *state=ui_adv_state(root);
    lv_obj_t *header;
    if (!root) return NULL;
    lv_obj_set_size(root,220,220);
    state->caption=ui_adv_copy(title ? title : "Menu");
    if (!state->caption) { lv_obj_delete(root); return NULL; }
    header=lv_obj_create(root);
    lv_obj_remove_style_all(header);
    lv_obj_set_size(header,LV_PCT(100),36);
    lv_obj_set_flex_flow(header,LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header,LV_FLEX_ALIGN_START,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
    state->back=ui_adv_button(header,LV_SYMBOL_LEFT);
    lv_obj_set_size(state->back,32,32);
    lv_obj_set_hidden(state->back,true);
    lv_obj_add_event_cb(state->back,ui_adv_menu_back,LV_EVENT_CLICKED,state);
    state->title=lv_label_create(header);
    lv_label_set_text(state->title,state->caption);
    lv_obj_set_flex_grow(state->title,1);
    state->content=lv_obj_create(root);
    lv_obj_remove_style_all(state->content);
    lv_obj_set_width(state->content,LV_PCT(100));
    lv_obj_set_flex_grow(state->content,1);
    lv_obj_set_flex_flow(state->content,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(state->content,4,LV_PART_MAIN);
    return root;
}
UI_ADV_INLINE bool ui_adv_menu_add(lv_obj_t *root, uint32_t id, uint32_t parent, const char *text, bool disabled)
{
    ui_adv_state_t *state=ui_adv_state(root);
    ui_adv_node_t *node;
    lv_obj_t *arrow;
    if (!state || !id || id>INT32_MAX || ui_adv_node(state,id)) return false;
    node=ui_adv_append(state,id,parent,disabled);
    if (!node) return false;
    node->object=ui_adv_button(state->content,text);
    lv_obj_set_width(node->object,LV_PCT(100));
    lv_obj_set_flex_flow(node->object,LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(node->object,LV_FLEX_ALIGN_START,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
    lv_obj_set_flex_grow(lv_obj_get_child(node->object,0),1);
    arrow=lv_label_create(node->object);
    lv_label_set_text(arrow,LV_SYMBOL_RIGHT);
    lv_obj_set_state(node->object,LV_STATE_DISABLED,disabled);
    lv_obj_add_event_cb(node->object,ui_adv_menu_event,LV_EVENT_CLICKED,node);
    lv_obj_add_event_cb(node->object,ui_adv_menu_event,LV_EVENT_KEY,node);
    ui_adv_menu_show(root,state->page);
    return true;
}
#endif
#if UI_ADV_USE_RADIO_GROUP || UI_ADV_USE_CHECKBOX_BUTTON || UI_ADV_USE_LABELED_CHECKBOX || UI_ADV_USE_DATE_PICKER || UI_ADV_USE_MENU || UI_ADV_USE_TIME_PICKER || UI_ADV_USE_ADVANCED_SLIDER
UI_ADV_INLINE void ui_adv_set_interactive(lv_obj_t *root,bool interactive)
{
#if UI_ADV_USE_ADVANCED_SLIDER
    ui_adv_slider_state_t *slider=ui_adv_slider_state(root);
    if(slider){slider->interactive=interactive;if(slider->slider)lv_obj_set_clickable(slider->slider,interactive && !slider->disabled);return;}
#endif
#if UI_ADV_USE_TIME_PICKER
    ui_adv_time_state_t *time=ui_adv_time_state(root);
    if(time){
        time->interactive=interactive;
        if(!interactive)(void)ui_adv_time_close(root);
        return;
    }
#endif
#if UI_ADV_USE_RADIO_GROUP || UI_ADV_USE_CHECKBOX_BUTTON || UI_ADV_USE_LABELED_CHECKBOX || UI_ADV_USE_DATE_PICKER || UI_ADV_USE_MENU
    ui_adv_set_interactive_legacy(root,interactive);
#else
    (void)root;(void)interactive;
#endif
}
#endif
#undef UI_ADV_INLINE
#endif
