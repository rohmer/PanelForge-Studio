#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH 480
#define HEIGHT 320
#define CHECK(value) do { if (!(value)) { fprintf(stderr,"Symbol C export line %d: %s\n",__LINE__,#value); return 1; } } while (0)

static uint32_t framebuffer[WIDTH * HEIGHT];
static unsigned flushes;
static int invalid_flush;

static void flush(lv_display_t *display,const lv_area_t *area,uint8_t *pixels)
{
    int y;
    const size_t row_bytes=(size_t)lv_area_get_width(area)*sizeof(uint32_t);
    ++flushes;
    if(area->x1<0 || area->y1<0 || area->x2>=WIDTH || area->y2>=HEIGHT) invalid_flush=1;
    else for(y=area->y1;y<=area->y2;++y) {
        memcpy(&framebuffer[(size_t)y*WIDTH+(size_t)area->x1],pixels,row_bytes);
        pixels+=row_bytes;
    }
    lv_display_flush_ready(display);
}

static int image(lv_obj_t *object)
{
    const lv_image_dsc_t *source;
    size_t i;
    unsigned visible=0,transparent=0;
    CHECK(object && lv_obj_has_class(object,&lv_image_class));
    CHECK(lv_image_src_get_type(lv_image_get_src(object))==LV_IMAGE_SRC_VARIABLE);
    source=(const lv_image_dsc_t *)lv_image_get_src(object);
    CHECK(source && source->header.magic==LV_IMAGE_HEADER_MAGIC);
    CHECK(source->header.cf==LV_COLOR_FORMAT_A8);
    CHECK(source->header.w>0 && source->header.h>0 && source->data);
    CHECK(source->header.stride>=source->header.w);
    CHECK(source->data_size>=(uint32_t)source->header.stride*source->header.h);
    for(i=0;i<(size_t)source->header.stride*source->header.h;++i) {
        if(source->data[i]>127)++visible;
        if(source->data[i]==0)++transparent;
    }
    CHECK(visible && transparent);
    CHECK(lv_image_get_inner_align(object)==LV_IMAGE_ALIGN_CONTAIN);
    CHECK(lv_obj_get_style_image_recolor_opa(object,LV_PART_MAIN)==LV_OPA_COVER);
    CHECK(lv_obj_get_width(object)>0 && lv_obj_get_height(object)>0);
    return 0;
}

int main(void)
{
    lv_display_t *display;
    void *draw;
    unsigned lifetime;
    lv_init();
    display=lv_display_create(WIDTH,HEIGHT);CHECK(display);
    draw=malloc(WIDTH*32*sizeof(uint32_t));CHECK(draw);
    lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);
    lv_display_set_buffers(display,draw,NULL,WIDTH*32*sizeof(uint32_t),LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display,flush);
    for(lifetime=0;lifetime<3;++lifetime) {
        lv_obj_t *standalone,*button,*symbol;
        size_t i;
        unsigned varied=0;
        CHECK(ui_init());CHECK(ui_init());CHECK(ui_screen_count()==1);
        standalone=ui_get_object(0,0);button=ui_get_object(0,1);symbol=ui_get_object(0,2);
        CHECK(image(standalone)==0 && image(symbol)==0);
        CHECK(button && lv_obj_has_class(button,&lv_button_class));
        CHECK(lv_obj_get_parent(symbol)==button);
        CHECK(lv_obj_get_parent(standalone)==ui_get_screen(0));
        CHECK(lv_obj_is_clickable(button) && !lv_obj_is_clickable(symbol));
        CHECK(lv_obj_is_visible(standalone) && lv_obj_is_visible(symbol));
        memset(framebuffer,0,sizeof framebuffer);flushes=0;
        lv_obj_update_layout(ui_get_screen(0));lv_obj_invalidate(ui_get_screen(0));lv_refr_now(display);
        CHECK(flushes>0 && !invalid_flush);
        for(i=1;i<(size_t)WIDTH*HEIGHT;++i)if(framebuffer[i]!=framebuffer[0])++varied;
        CHECK(varied>100);
        ui_deinit();ui_deinit();
        CHECK(ui_get_screen(0)==NULL && ui_get_object(0,0)==NULL);
        lv_tick_inc(100);lv_timer_handler();
    }
    lv_display_delete(display);lv_deinit();free(draw);
    puts("Symbol generated C: native A8 image assets, independent image/button hierarchy, button hit target, rendering and repeated lifetime passed");
    return 0;
}
