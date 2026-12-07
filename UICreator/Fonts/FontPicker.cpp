#include "FontPicker.h"
#include "BuiltinFonts.h"
#include "FontConverter.h"
#include "../Windows/PropertyWindow.h"
#include "../Utils/EditorControls.h"
#include "../Utils/EditorWindow.h"
#include "../Utils/NativeFileDialog.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cctype>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace FontPicker {
namespace {
using json=nlohmann::json;
constexpr size_t PageSize=8,CacheEntries=24;
constexpr size_t CacheBytes=24u*1024u*1024u;
constexpr const char* Specimen="Aa Bb Cc 0123";
constexpr const char* InitialSample="The quick brown fox jumps over the lazy dog.\n0123456789  Aa Bb Cc";
struct Choice {Selection selection;std::string category;const lv_font_t* borrowed=nullptr;json settings=json::object();};
struct Task {std::string key;json settings;bool priority=false;};
struct Prepared {std::vector<uint8_t> bytes;json font;std::string error;};
struct Completed {std::string key;std::shared_ptr<Prepared> prepared;};
struct Worker {
    std::mutex mutex;
    std::condition_variable wake;
    std::deque<Task> pending;
    std::deque<Completed> completed;
    std::set<std::string> requested;
    std::atomic<bool> cancel{false};
    bool stopping=false;
};
struct Slot {lv_obj_t* label=nullptr;lv_font_t* owned=nullptr;std::string key;};
struct Window {
    Options options;
    std::weak_ptr<void> lifetime;
    lv_obj_t *overlay=nullptr,*root=nullptr,*search=nullptr,*category=nullptr,*grid=nullptr,*previous=nullptr,*next=nullptr,*pageStatus=nullptr,
        *name=nullptr,*detail=nullptr,*sample=nullptr,*size=nullptr,*preview=nullptr,*status=nullptr,*use=nullptr;
    lv_timer_t* timer=nullptr;
    std::shared_ptr<Worker> worker;
    std::vector<Choice> choices;
    std::vector<size_t> matches;
    std::vector<std::pair<lv_obj_t*,size_t>> tiles;
    std::vector<Slot> specimens;
    Slot selectedPreview;
    std::map<std::string,std::shared_ptr<Prepared>> cache;
    std::shared_ptr<Prepared> selectedPrepared;
    std::deque<std::string> lru;
    size_t selected=0,page=0;
    int newSize=24;
    bool updating=false,targetRequired=false,ready=false,sizeEdited=false;
    uint64_t filterAt=0,previewAt=0;
    std::string selectedKey;
    json selectedSettings;
    ~Window();
};
Window* active=nullptr;

std::string Lower(std::string text){for(auto& character:text)if(static_cast<unsigned char>(character)<128)character=static_cast<char>(std::tolower(static_cast<unsigned char>(character)));return text;}
// The ASCII repertoire is always present. Include each additional sample or
// screen character once, with a bounded input for an interactive preview.
std::string ExtraSymbols(const std::string& input){
    std::set<std::string> unique;
    for(size_t i=0;i<input.size()&&i<16384&&unique.size()<512-95;){
        const auto byte=static_cast<unsigned char>(input[i]);
        size_t length=byte<0x80?1:byte>=0xc2&&byte<=0xdf?2:byte>=0xe0&&byte<=0xef?3:byte>=0xf0&&byte<=0xf4?4:0;
        if(!length||i+length>input.size()){++i;continue;}
        bool valid=true;for(size_t j=1;j<length;++j)if((static_cast<unsigned char>(input[i+j])&0xc0)!=0x80)valid=false;
        if(!valid){++i;continue;}
        if(length>1)unique.insert(input.substr(i,length));
        i+=length;
    }
    std::string result;for(const auto& symbol:unique)result+=symbol;return result;
}
json SourceSettings(const Selection& selection,int size,const std::string& symbols){
    json source={{"ranges","0x20-0x7E"},{"symbols",symbols},{"hinting",0}};
    if(selection.kind=="builtin")source["builtinId"]=selection.id;else source["path"]=selection.path.u8string();
    return {{"sources",json::array({std::move(source)})},{"size",size},{"bpp",4},{"smoothing",0},
        {"compress",true},{"prefilter",true},{"kerning",true},{"colorInfo",false}};
}
std::string Key(json settings){settings.erase("sample");return settings.dump();}
FontConversion::Options RenderOptions(const json& settings){
    FontConversion::Options options;
    for(const auto& source:settings.at("sources")){
        std::filesystem::path path;
        if(source.contains("builtinId")){
            const auto* builtin=BuiltinFonts::Find(source.at("builtinId").get<std::string>());
            if(!builtin)throw std::invalid_argument("The original built-in font source is unavailable.");
            path=builtin->path;
        }else path=std::filesystem::u8path(source.at("path").get<std::string>());
        options.sources.push_back({path,source.value("ranges",std::string("0x20-0x7E")),source.value("symbols",std::string{}),source.value("hinting",0)});
    }
    options.size=settings.at("size").get<int>();options.bpp=settings.value("bpp",4);options.smoothing=settings.value("smoothing",0);
    options.compress=settings.value("compress",true);options.prefilter=settings.value("prefilter",true);options.kerning=settings.value("kerning",true);
    options.fastKerning=settings.value("fastKerning",false);options.colorInfo=settings.value("colorInfo",false);options.fullInfo=settings.value("fullInfo",false);
    options.stride=settings.value("stride",0);options.align=settings.value("align",1);options.fallback=settings.value("fallback",std::string{});
    return options;
}
void StartWorker(const std::shared_ptr<Worker>& worker){
    std::thread([worker]{
        for(;;){
            Task task;
            {
                std::unique_lock<std::mutex> lock(worker->mutex);
                worker->wake.wait(lock,[&]{return worker->stopping||!worker->pending.empty();});
                if(worker->stopping)return;
                task=std::move(worker->pending.front());worker->pending.pop_front();
            }
            auto result=std::make_shared<Prepared>();
            try{
                const auto options=RenderOptions(task.settings);
                auto prepared=FontConversion::Prepare(options,&worker->cancel);
                if(prepared.success){result->bytes=std::move(prepared.preview);result->font=std::move(prepared.font);}
                else result->error=prepared.message.empty()?"This font could not be previewed.":prepared.message;
            }catch(const std::exception& error){result->error=error.what();}
            {
                std::lock_guard<std::mutex> lock(worker->mutex);worker->requested.erase(task.key);
                if(worker->stopping)return;
                worker->completed.push_back({std::move(task.key),std::move(result)});
            }
        }
    }).detach();
}
void StopWorker(Window* window){
    if(!window->worker)return;
    auto worker=window->worker;worker->cancel=true;
    {std::lock_guard<std::mutex> lock(worker->mutex);worker->stopping=true;worker->pending.clear();}
    worker->wake.notify_one();window->worker.reset();
}
void Free(Slot& slot){
    if(slot.label&&lv_obj_is_valid(slot.label))lv_obj_set_style_text_font(slot.label,LV_FONT_DEFAULT,0);
    if(slot.owned)lv_binfont_destroy(slot.owned);
    slot.owned=nullptr;slot.key.clear();
}
void TargetDeleted(lv_event_t* event){
    if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
    auto* window=static_cast<Window*>(lv_event_get_user_data(event));window->options.target=nullptr;
    lv_obj_set_disabled(window->use,true);lv_label_set_text(window->status,"The selected widget was removed. Cancel and select another widget.");
}
void OwnerDeleted(lv_event_t* event){
    if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
    static_cast<Window*>(lv_event_get_user_data(event))->options.owner=nullptr;Close();
}
Window::~Window(){
    StopWorker(this);if(timer)lv_timer_delete(timer);
    if(options.target)lv_obj_remove_event_cb_with_user_data(options.target,TargetDeleted,this);
    if(options.owner)lv_obj_remove_event_cb_with_user_data(options.owner,OwnerDeleted,this);
    Free(selectedPreview);for(auto& slot:specimens)Free(slot);
}
lv_obj_t* Row(lv_obj_t* parent,int height=LV_SIZE_CONTENT){
    auto* row=lv_obj_create(parent);lv_obj_remove_style_all(row);lv_obj_set_size(row,LV_PCT(100),height);
    lv_obj_set_flex_flow(row,LV_FLEX_FLOW_ROW);lv_obj_set_style_pad_column(row,10,0);lv_obj_set_scrollable(row,false);return row;
}
void Escape(lv_event_t* event){if(lv_event_get_key(event)==LV_KEY_ESC)Close();}
void Bind(Window* window,lv_obj_t* control){BindEditorControl(window->options.properties?window->options.properties->GetKBGroup():EditorKeyboardGroup(),control);lv_obj_add_event_cb(control,Escape,LV_EVENT_KEY,nullptr);}
lv_obj_t* Button(Window* window,lv_obj_t* parent,const char* caption,std::function<void()> action,int width){
    auto* button=lv_button_create(parent);lv_obj_set_size(button,width,36);EditorStyle::Button(button);
    auto* label=lv_label_create(button);lv_label_set_text(label,caption);lv_obj_center(label);
    lv_obj_add_event_cb(button,[](lv_event_t* event){
        if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
        auto* action=static_cast<std::function<void()>*>(lv_event_get_user_data(event));
        if(lv_event_get_code(event)==LV_EVENT_DELETE){delete action;return;}
        if(lv_event_get_code(event)==LV_EVENT_CLICKED){auto invoke=*action;invoke();}
    },LV_EVENT_ALL,new std::function<void()>(std::move(action)));Bind(window,button);return button;
}
std::shared_ptr<Prepared> Cached(Window* window,const std::string& key){
    const auto found=window->cache.find(key);if(found==window->cache.end())return {};
    window->lru.erase(std::remove(window->lru.begin(),window->lru.end(),key),window->lru.end());window->lru.push_back(key);return found->second;
}
void Cache(Window* window,const Completed& result){
    window->cache[result.key]=result.prepared;
    window->lru.erase(std::remove(window->lru.begin(),window->lru.end(),result.key),window->lru.end());window->lru.push_back(result.key);
    auto bytes=[&]{size_t total=0;for(const auto& item:window->cache)total+=item.second->bytes.size();return total;};
    while(window->lru.size()>CacheEntries||bytes()>CacheBytes){
        const auto oldest=window->lru.front();window->lru.pop_front();window->cache.erase(oldest);
    }
}
void Queue(Window* window,const Task& task,bool priority){
    if(Cached(window,task.key))return;
    auto worker=window->worker;if(!worker)return;
    {std::lock_guard<std::mutex> lock(worker->mutex);
        if(worker->stopping)return;
        if(priority)for(auto item=worker->pending.begin();item!=worker->pending.end();){
            if(item->priority){worker->requested.erase(item->key);item=worker->pending.erase(item);}else ++item;
        }
        if(!worker->requested.insert(task.key).second)return;
        auto queued=task;queued.priority=priority;
        if(priority)worker->pending.push_front(std::move(queued));else worker->pending.push_back(std::move(queued));
    }
    worker->wake.notify_one();
}
void ClearPending(Window* window){
    auto worker=window->worker;if(!worker)return;
    std::lock_guard<std::mutex> lock(worker->mutex);
    for(const auto& task:worker->pending)worker->requested.erase(task.key);
    worker->pending.clear();
}
bool Load(Slot& slot,Prepared& prepared){
    if(prepared.bytes.empty())return false;
    auto* font=lv_binfont_create_from_buffer(prepared.bytes.data(),static_cast<uint32_t>(prepared.bytes.size()));if(!font)return false;
    Free(slot);slot.owned=font;lv_obj_set_style_text_font(slot.label,font,0);return true;
}
void Ready(Window* window,bool ready){window->ready=ready;lv_obj_set_disabled(window->use,!ready||(window->targetRequired&&!window->options.target));}
int NewSize(Window* window){
    const std::string text=lv_textarea_get_text(window->size);size_t end=0;
    if(text.empty())throw std::invalid_argument("Enter a whole pixel size from 1 to 256.");
    int size=0;try{size=std::stoi(text,&end);}catch(const std::exception&){throw std::invalid_argument("Enter a whole pixel size from 1 to 256.");}
    if(end!=text.size()||size<1||size>4096)throw std::invalid_argument("Enter a whole pixel size from 1 to 256.");return size;
}
void Preview(Window* window){
    window->previewAt=0;
    if(window->choices.empty()){
        Ready(window,false);lv_obj_set_disabled(window->size,true);
        lv_label_set_text(window->name,"No fonts available");
        lv_label_set_text(window->detail,"Add a font to this project to compare it here.");
        lv_label_set_text(window->preview,"");
        lv_label_set_text(window->status,"This project does not have any fonts yet.");return;
    }
    const auto& choice=window->choices[window->selected];
    Free(window->selectedPreview);window->selectedPreview.label=window->preview;Ready(window,false);
    window->selectedKey.clear();window->selectedPrepared.reset();window->selectedSettings=json();
    lv_label_set_text(window->preview,lv_textarea_get_text(window->sample));
    try{
        window->newSize=NewSize(window);
        if(choice.borrowed&&window->newSize==choice.selection.size){
            lv_obj_set_style_text_font(window->preview,choice.borrowed,0);Ready(window,true);lv_label_set_text(window->status,"Preview ready");return;
        }
        if(choice.borrowed&&choice.settings.empty()){
            lv_obj_set_style_text_font(window->preview,choice.borrowed,0);
            lv_label_set_text(window->status,"Choose a source font to change the pixel size.");return;
        }
        if(window->newSize>256)throw std::invalid_argument("Choose a font size from 1 to 256 pixels.");
        // Existing project fonts keep their original sources, glyph ranges and
        // rendering quality. New source choices include the preview's symbols.
        window->selectedSettings=choice.borrowed?choice.settings:
            SourceSettings(choice.selection,window->newSize,ExtraSymbols(window->options.requiredSymbols+"\n"+lv_textarea_get_text(window->sample)));
        window->selectedSettings["size"]=window->newSize;
        window->selectedKey=Key(window->selectedSettings);
        if(auto cached=Cached(window,window->selectedKey)){
            if(!cached->error.empty())throw std::runtime_error(cached->error);
            if(!Load(window->selectedPreview,*cached))throw std::runtime_error("This font could not be displayed.");
            window->selectedPrepared=cached;Ready(window,!cached->font.empty());lv_label_set_text(window->status,"Preview ready");
        }else{Queue(window,{window->selectedKey,window->selectedSettings},true);lv_label_set_text(window->status,"Preparing preview...");}
    }catch(const std::exception& error){window->selectedKey.clear();lv_label_set_text(window->status,error.what());}
}
void Select(Window* window,size_t index){
    if(index>=window->choices.size())return;
    window->selected=index;const auto& choice=window->choices[index];
    lv_label_set_text(window->name,choice.selection.name.c_str());
    std::string detail=choice.selection.kind=="project"?"Project font | A new size creates a separate font":choice.selection.kind=="default"?"Inherited font | A new size creates a project font":choice.selection.kind=="custom"?"Current widget font":choice.selection.kind=="file"?"Local font file":choice.category+" | Built-in font";
    if(choice.borrowed&&choice.settings.empty())detail+="\nOriginal source unavailable. Choose a source font to use another size.";
    lv_label_set_text(window->detail,detail.c_str());
    window->updating=true;
    lv_obj_set_disabled(window->size,false);
    if(!window->sizeEdited){if(choice.borrowed)window->newSize=choice.selection.size;lv_textarea_set_text(window->size,std::to_string(window->newSize).c_str());}
    window->updating=false;
    for(const auto& tile:window->tiles){const bool chosen=tile.second==index;lv_obj_set_style_border_width(tile.first,chosen?2:1,0);lv_obj_set_style_border_color(tile.first,lv_color_hex(chosen?EditorStyle::Accent:EditorStyle::Border),0);}
    Preview(window);
}
void Fill(Window* window){
    ClearPending(window);for(auto& slot:window->specimens)Free(slot);window->specimens.clear();window->tiles.clear();
    EditorWindow::ReleaseFocus(window->grid);lv_obj_clean(window->grid);lv_obj_scroll_to_y(window->grid,0,LV_ANIM_OFF);
    const size_t pages=(std::max)(size_t(1),(window->matches.size()+PageSize-1)/PageSize);window->page=(std::min)(window->page,pages-1);
    lv_obj_set_disabled(window->previous,window->page==0);lv_obj_set_disabled(window->next,window->page+1==pages);
    const auto summary=std::to_string(window->matches.size())+" fonts  |  Page "+std::to_string(window->page+1)+" of "+std::to_string(pages);lv_label_set_text(window->pageStatus,summary.c_str());
    for(size_t position=window->page*PageSize;position<(std::min)(window->matches.size(),(window->page+1)*PageSize);++position){
        const auto index=window->matches[position];const auto& choice=window->choices[index];
        auto* tile=lv_button_create(window->grid);EditorStyle::Button(tile);lv_obj_set_size(tile,LV_PCT(48),104);lv_obj_set_style_pad_all(tile,8,0);lv_obj_set_scrollable(tile,false);
        const bool chosen=index==window->selected;lv_obj_set_style_border_width(tile,chosen?2:1,0);lv_obj_set_style_border_color(tile,lv_color_hex(chosen?EditorStyle::Accent:EditorStyle::Border),0);
        auto* name=lv_label_create(tile);lv_obj_set_width(name,LV_PCT(100));lv_label_set_long_mode(name,LV_LABEL_LONG_MODE_DOTS);lv_label_set_text(name,choice.selection.name.c_str());lv_obj_align(name,LV_ALIGN_TOP_LEFT,0,0);
        auto* specimen=lv_label_create(tile);lv_obj_set_width(specimen,LV_PCT(100));lv_label_set_long_mode(specimen,LV_LABEL_LONG_MODE_DOTS);lv_label_set_text(specimen,Specimen);lv_obj_align(specimen,LV_ALIGN_LEFT_MID,0,2);
        auto* category=lv_label_create(tile);lv_label_set_text(category,choice.category.c_str());lv_obj_set_style_text_color(category,lv_color_hex(EditorStyle::Muted),0);lv_obj_align(category,LV_ALIGN_BOTTOM_LEFT,0,0);
        window->specimens.push_back({specimen,nullptr,{}});auto& slot=window->specimens.back();
        if(choice.borrowed)lv_obj_set_style_text_font(specimen,choice.borrowed,0);
        else{
            const auto settings=SourceSettings(choice.selection,20,{});slot.key=Key(settings);
            if(auto cached=Cached(window,slot.key)){const auto key=slot.key;Load(slot,*cached);slot.key=key;}
            else Queue(window,{slot.key,settings},false);
        }
        struct Click {Window* window;size_t index;};
        lv_obj_add_event_cb(tile,[](lv_event_t* event){
            if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;
            auto* click=static_cast<Click*>(lv_event_get_user_data(event));
            if(lv_event_get_code(event)==LV_EVENT_DELETE){delete click;return;}
            // Capture the choice on press, before a pending search refresh can
            // replace this card between pointer-down and pointer-up.
            if(lv_event_get_code(event)==LV_EVENT_PRESSED)Select(click->window,click->index);
        },LV_EVENT_ALL,new Click{window,index});Bind(window,tile);window->tiles.emplace_back(tile,index);
    }
    if(window->matches.empty()){auto* label=EditorStyle::Help(window->grid,window->choices.empty()?"No project fonts yet. Add a font to the project to compare it here.":"No fonts match. Try another name or category.");lv_obj_set_width(label,LV_PCT(100));}
    Preview(window);
}
void Filter(Window* window){
    window->filterAt=0;window->matches.clear();
    const auto query=Lower(lv_textarea_get_text(window->search));const auto category=lv_dropdown_get_selected(window->category);
    constexpr const char* categories[]={"","Sans serif","Serif","Monospace","Display","Handwriting"};
    for(size_t i=0;i<window->choices.size();++i){const auto& choice=window->choices[i];
        if(category<6&&category&&choice.category!=categories[category])continue;
        const auto text=Lower(choice.selection.name+" "+choice.category+" "+choice.selection.id);
        bool matches=true;size_t begin=0;
        while(begin<query.size()){const auto end=query.find(' ',begin);const auto word=query.substr(begin,end==std::string::npos?end:end-begin);if(!word.empty()&&text.find(word)==std::string::npos){matches=false;break;}if(end==std::string::npos)break;begin=end+1;}
        if(matches)window->matches.push_back(i);
    }
    window->page=0;Fill(window);
}
void Poll(lv_timer_t* timer){
    auto* window=static_cast<Window*>(lv_timer_get_user_data(timer));
    if(window->options.properties&&window->lifetime.expired()){Close();return;}
    const auto now=SDL_GetTicks();if(window->filterAt&&now>=window->filterAt)Filter(window);
    if(window->previewAt&&now>=window->previewAt)Preview(window);
    std::deque<Completed> done;
    {std::lock_guard<std::mutex> lock(window->worker->mutex);done.swap(window->worker->completed);}
    for(const auto& result:done){
        Cache(window,result);
        for(auto& slot:window->specimens)if(slot.key==result.key){const auto key=slot.key;Load(slot,*result.prepared);slot.key=key;}
        if(window->selectedKey==result.key){
            if(!result.prepared->error.empty()){Ready(window,false);lv_label_set_text(window->status,result.prepared->error.c_str());}
            else if(Load(window->selectedPreview,*result.prepared)){window->selectedPrepared=result.prepared;Ready(window,!result.prepared->font.empty());lv_label_set_text(window->status,"Preview ready");}
            else{Ready(window,false);lv_label_set_text(window->status,"This font could not be displayed.");}
        }
    }
}
void Use(Window* window){
    if(!window->ready||(window->targetRequired&&!window->options.target))return;
    auto selection=window->choices[window->selected].selection;
    const auto& choice=window->choices[window->selected];
    if(!choice.borrowed||window->newSize!=selection.size){
        auto prepared=window->selectedPrepared;if(!prepared||prepared->font.empty()){Preview(window);return;}
        selection.size=window->newSize;selection.font=prepared->font;
        selection.conversion=window->selectedSettings;selection.conversion["sample"]=lv_textarea_get_text(window->sample);
        if(choice.borrowed){
            if(selection.kind!="project"&&selection.conversion.contains("sources")&&!selection.conversion["sources"].empty()){
                const auto& first=selection.conversion["sources"][0];
                if(const auto* builtin=BuiltinFonts::Find(first.value("builtinId",std::string{})))selection.name=builtin->name;
                else if(first.contains("path"))selection.name=std::filesystem::u8path(first.at("path").get<std::string>()).stem().u8string();
            }
            selection.kind="prepared";
        }
        auto lower=Lower(selection.name);
        if(lower.size()>2&&lower.compare(lower.size()-2,2,"px")==0){
            auto end=lower.size()-2;while(end&&lower[end-1]==' ')--end;auto begin=end;while(begin&&lower[begin-1]>='0'&&lower[begin-1]<='9')--begin;
            if(begin<end&&begin&&lower[begin-1]==' '){while(begin&&lower[begin-1]==' ')--begin;selection.name.resize(begin);}
        }
        selection.name+=" "+std::to_string(selection.size)+" px";
    }
    auto apply=window->options.apply;Close();if(apply)apply(selection);
}
void Browse(Window* window){
    NativeFileDialog::Options options;options.title="Choose font file";options.filters={{"Fonts (*.ttf; *.otf; *.woff; *.woff2)",{"*.ttf","*.otf","*.woff","*.woff2"}},{"All files",{"*"}}};options.initial=window->options.currentPath;
    const auto selected=NativeFileDialog::Show(options);if(active!=window)return;
    if(selected.status==NativeFileDialog::Status::Cancelled)return;
    if(selected.status!=NativeFileDialog::Status::Selected||selected.paths.empty()){lv_label_set_text(window->status,selected.error.empty()?"No font file was selected.":selected.error.c_str());return;}
    const auto path=selected.paths.front();size_t index=window->choices.size();
    for(size_t i=0;i<window->choices.size();++i)if(window->choices[i].selection.path==path){index=i;break;}
    if(index==window->choices.size())window->choices.push_back({Selection{"file",{},path.stem().u8string(),path,window->newSize},"Local file",nullptr});
    window->updating=true;lv_textarea_set_text(window->search,"");lv_dropdown_set_selected(window->category,0);window->updating=false;
    Filter(window);window->page=index/PageSize;Fill(window);Select(window,index);
}
}

bool IsOpen(){return active!=nullptr;}
bool IsDraftControl(const void* control){return active&&(control==active->search||control==active->sample||control==active->size);}
void Close(){if(!active)return;auto* window=active;active=nullptr;EditorWindow::ReleaseFocus(window->overlay);lv_obj_delete(window->overlay);}
void Open(Options options){
    Close();auto pending=std::make_unique<Window>();auto* window=pending.get();window->options=std::move(options);window->newSize=std::clamp(window->options.size,1,256);window->targetRequired=window->options.target!=nullptr;
    if(window->options.properties)window->lifetime=window->options.properties->InspectorLifetime();
    const auto* inherited=window->options.defaultFont?window->options.defaultFont:LV_FONT_DEFAULT;
    if(window->options.includeDefault)window->choices.push_back({Selection{"default",{},"Default / theme font",{},static_cast<int>(inherited->line_height)},"Default",inherited});
    const bool hasCurrent=window->options.currentFont&&window->options.currentFont!=inherited&&window->options.currentProjectId.empty();
    if(hasCurrent){
        window->selected=window->choices.size();
        window->choices.push_back({Selection{"custom",{},"Current style font",{},static_cast<int>(window->options.currentFont->line_height)},"Current",window->options.currentFont});
    }
    if(window->options.includeProject&&window->options.properties)for(const auto& font:window->options.properties->Fonts().ToJSON()){
        const auto id=font.at("id").get<std::string>();const auto* face=window->options.properties->Fonts().Get(id);
        const auto conversion=font.value("conversion",json::object());
        const int size=conversion.is_object()?conversion.value("size",static_cast<int>(face->line_height)):static_cast<int>(face->line_height);
        window->choices.push_back({Selection{"project",id,font.at("name").get<std::string>(),{},size},"Project",face});
    }
    if(window->options.resolveSource)for(auto& choice:window->choices)if(choice.borrowed){
        try{
            auto settings=window->options.resolveSource(choice.selection,choice.borrowed);
            if(settings.is_object()&&settings.contains("sources")&&settings["sources"].is_array()&&!settings["sources"].empty()){
                const int size=settings.value("size",choice.selection.size);
                if(size>0&&size<=4096){choice.selection.size=size;choice.settings=std::move(settings);}
            }
        }catch(const std::exception&){
            // A saved raster remains usable when its original source is missing.
            // Only resizing needs the source, so preserve its original choice.
        }
    }
    if(window->options.includeBuiltin)for(const auto& font:BuiltinFonts::Catalog())window->choices.push_back({Selection{"builtin",font.id,font.name,font.path,window->newSize},font.category,nullptr});
    if(!window->options.currentPath.empty()){
        bool exists=false;for(const auto& choice:window->choices)if(choice.selection.path==window->options.currentPath)exists=true;
        if(!exists)window->choices.push_back({Selection{"file",{},window->options.currentPath.stem().u8string(),window->options.currentPath,window->newSize},"Local file",nullptr});
    }
    if(!hasCurrent)for(size_t i=0;i<window->choices.size();++i){const auto& selection=window->choices[i].selection;
        if((selection.kind=="project"&&!window->options.currentProjectId.empty()&&selection.id==window->options.currentProjectId)||
           (selection.kind=="builtin"&&!window->options.currentBuiltinId.empty()&&selection.id==window->options.currentBuiltinId)||
           ((selection.kind=="file"||selection.kind=="builtin")&&!window->options.currentPath.empty()&&selection.path==window->options.currentPath)){window->selected=i;break;}
    }
    window->worker=std::make_shared<Worker>();StartWorker(window->worker);
    window->overlay=lv_obj_create(lv_layer_top());lv_obj_remove_style_all(window->overlay);lv_obj_set_size(window->overlay,LV_PCT(100),LV_PCT(100));lv_obj_set_style_bg_color(window->overlay,lv_color_black(),0);lv_obj_set_style_bg_opa(window->overlay,LV_OPA_40,0);lv_obj_set_scrollable(window->overlay,false);
    window->root=EditorWindow::Create(window->overlay);EditorWindow::SetTitle(window->root,"Choose font");lv_obj_set_size(window->root,(std::min)(1140,lv_display_get_horizontal_resolution(nullptr)-24),(std::min)(830,lv_display_get_vertical_resolution(nullptr)-24));lv_obj_center(window->root);
    active=window;lv_obj_add_event_cb(window->overlay,[](lv_event_t* event){if(lv_event_get_target_obj(event)!=lv_event_get_current_target_obj(event))return;auto* window=static_cast<Window*>(lv_event_get_user_data(event));if(active==window)active=nullptr;delete window;},LV_EVENT_DELETE,window);pending.release();EditorWindow::SetCloseHandler(window->root,[]{Close();});
    auto* content=EditorWindow::Content(window->root);lv_obj_set_flex_flow(content,LV_FLEX_FLOW_COLUMN);lv_obj_set_style_pad_all(content,16,0);lv_obj_set_style_pad_row(content,10,0);lv_obj_set_scrollable(content,false);
    auto* intro=EditorStyle::Help(content,"Choose a font and pixel size, preview your text, then choose Use font to apply your selection.");lv_obj_set_width(intro,LV_PCT(100));
    auto* filters=Row(content,38);window->search=lv_textarea_create(filters);lv_textarea_set_one_line(window->search,true);lv_textarea_set_placeholder_text(window->search,"Search fonts...");lv_textarea_set_max_length(window->search,100);lv_obj_set_height(window->search,38);lv_obj_set_flex_grow(window->search,1);EditorStyle::Control(window->search);Bind(window,window->search);
    window->category=lv_dropdown_create(filters);lv_obj_set_width(window->category,230);lv_dropdown_set_options(window->category,"All categories\nSans serif\nSerif\nMonospace\nDisplay\nHandwriting");EditorStyle::Control(window->category);Bind(window,window->category);
    auto* body=Row(content,0);lv_obj_set_flex_grow(body,1);window->grid=lv_obj_create(body);lv_obj_set_size(window->grid,LV_PCT(58),LV_PCT(100));lv_obj_set_flex_flow(window->grid,LV_FLEX_FLOW_ROW_WRAP);lv_obj_set_style_pad_all(window->grid,8,0);lv_obj_set_style_pad_row(window->grid,10,0);lv_obj_set_style_pad_column(window->grid,10,0);lv_obj_set_scroll_dir(window->grid,LV_DIR_VER);lv_obj_set_style_bg_color(window->grid,lv_color_hex(EditorStyle::Input),0);
    auto* details=lv_obj_create(body);lv_obj_set_height(details,LV_PCT(100));lv_obj_set_flex_grow(details,1);lv_obj_set_flex_flow(details,LV_FLEX_FLOW_COLUMN);lv_obj_set_style_pad_all(details,12,0);lv_obj_set_style_pad_row(details,10,0);lv_obj_set_scrollable(details,false);
    window->name=lv_label_create(details);lv_obj_set_width(window->name,LV_PCT(100));lv_label_set_long_mode(window->name,LV_LABEL_LONG_MODE_WRAP);
    window->detail=EditorStyle::Help(details,"");lv_obj_set_width(window->detail,LV_PCT(100));
    auto* sizeRow=Row(details,38);auto* caption=lv_label_create(sizeRow);lv_label_set_text(caption,"Size (px)");lv_obj_set_width(caption,125);window->size=lv_textarea_create(sizeRow);lv_textarea_set_one_line(window->size,true);lv_textarea_set_accepted_chars(window->size,"0123456789");lv_textarea_set_max_length(window->size,4);lv_obj_set_height(window->size,38);lv_obj_set_flex_grow(window->size,1);EditorStyle::Control(window->size);Bind(window,window->size);
    caption=lv_label_create(details);lv_label_set_text(caption,"Preview text");window->sample=lv_textarea_create(details);
    lv_textarea_set_placeholder_text(window->sample,"Preview text");lv_textarea_set_max_length(window->sample,160);lv_obj_set_size(window->sample,LV_PCT(100),78);lv_textarea_set_text(window->sample,InitialSample);EditorStyle::Control(window->sample);Bind(window,window->sample);
    auto* sample=lv_obj_create(details);lv_obj_set_width(sample,LV_PCT(100));lv_obj_set_flex_grow(sample,1);lv_obj_set_style_bg_color(sample,lv_color_hex(0xf8fafc),0);lv_obj_set_style_border_width(sample,0,0);lv_obj_set_style_pad_all(sample,14,0);lv_obj_set_scroll_dir(sample,LV_DIR_ALL);
    window->preview=lv_label_create(sample);lv_obj_set_width(window->preview,LV_PCT(100));lv_label_set_long_mode(window->preview,LV_LABEL_LONG_MODE_WRAP);lv_obj_set_style_text_color(window->preview,lv_color_hex(0x172a3a),0);window->selectedPreview.label=window->preview;
    auto* navigation=Row(content,36);window->previous=Button(window,navigation,"Previous",[window]{if(window->page){--window->page;Fill(window);}},105);window->pageStatus=lv_label_create(navigation);lv_obj_set_flex_grow(window->pageStatus,1);lv_obj_set_style_text_align(window->pageStatus,LV_TEXT_ALIGN_CENTER,0);window->next=Button(window,navigation,"Next",[window]{++window->page;Fill(window);},105);
    window->status=EditorStyle::Help(content,"Choose a font to preview it.");lv_obj_set_width(window->status,LV_PCT(100));
    auto* actions=Row(content,36);window->use=Button(window,actions,"Use font",[window]{Use(window);},140);Button(window,actions,"Cancel",[]{Close();},105);if(window->options.includeFiles)Button(window,actions,"Browse font...",[window]{Browse(window);},155);
    lv_obj_add_event_cb(window->search,[](lv_event_t* event){auto* window=static_cast<Window*>(lv_event_get_user_data(event));if(!window->updating)window->filterAt=SDL_GetTicks()+140;},LV_EVENT_VALUE_CHANGED,window);
    lv_obj_add_event_cb(window->category,[](lv_event_t* event){auto* window=static_cast<Window*>(lv_event_get_user_data(event));if(!window->updating)Filter(window);},LV_EVENT_VALUE_CHANGED,window);
    for(auto* control:{window->sample,window->size})lv_obj_add_event_cb(control,[](lv_event_t* event){
        auto* window=static_cast<Window*>(lv_event_get_user_data(event));if(window->updating)return;
        if(lv_event_get_current_target_obj(event)==window->size)window->sizeEdited=true;
        window->selectedKey.clear();window->selectedPrepared.reset();window->selectedSettings=json();Ready(window,false);
        lv_label_set_text(window->status,"Preparing preview...");window->previewAt=SDL_GetTicks()+180;
    },LV_EVENT_VALUE_CHANGED,window);
    if(window->options.target)lv_obj_add_event_cb(window->options.target,TargetDeleted,LV_EVENT_DELETE,window);
    if(window->options.owner)lv_obj_add_event_cb(window->options.owner,OwnerDeleted,LV_EVENT_DELETE,window);
    window->timer=lv_timer_create(Poll,50,window);Filter(window);Select(window,window->selected);FocusEditorControl(window->options.properties?window->options.properties->GetKBGroup():EditorKeyboardGroup(),window->search);
}
}
