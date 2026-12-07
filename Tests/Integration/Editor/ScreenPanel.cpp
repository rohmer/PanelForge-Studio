#include "ScreenPanel.h"
#include "EditorInputTest.h"
#include "NativeProjectDialogTest.h"
#include "../../../UICreator/Windows/UI.h"
#include "../../../UICreator/Utils/EditorWindow.h"
#include "../../../UICreator/Utils/SdlSimulator.h"
#include <Serialization/ProjectScreens.h>
#include <Serialization/Protobuf.h>
#include <Serialization/Xml.h>
#include <fstream>
#include <iostream>

namespace {
namespace Input = EditorInputTest;
namespace Screens = Serialization::ProjectScreens;
namespace fs = std::filesystem;
struct Point { float x, y; };

json Widget(int id, const char* name, int y)
{
    return {{"oid", id}, {"par", -1}, {"base", {{"name", name}, {"drag", true},
        {"coords", {{"x", 16}, {"y", y}, {"width", 200}, {"height", 40}}}}}};
}
json Fixture()
{
    auto heading = Widget(0, "Readout", 16); heading["text"] = "Keep the home screen";
    auto navigation = Widget(1, "Settings button", 72); navigation["button"] = {{"text", "Open settings"}};
    navigation["base"]["events"] = json::array({{{"event", "clicked"}, {"action", "navigate"}, {"screen", 1}}});
    auto slider = Widget(0, "Level", 32); slider["slider"] = {{"min", 0}, {"max", 100}, {"value", 25}};
    auto document = json{{"screens", json::array({
        {{"id", "home"}, {"name", "Home"}, {"canvas", {{"width", 480}, {"height", 320}}}, {"obj", json::array({heading, navigation})}},
        {{"id", "settings"}, {"name", "Settings"}, {"canvas", {{"width", 480}, {"height", 320}}}, {"obj", json::array({slider})}}})},
        {"variables", json::array({{{"var", {{"name", "level"}, {"dataType", 1}, {"default", 25}, {"oid", 0}, {"screen", 1}, {"property", "/slider/value"}}}}})},
        {"activeScreen", 0}, {"editorScreen", 0}};
    Screens::Select(document, 0); return document;
}
lv_obj_t* Panel()
{
    auto* panel = Input::WindowFromTitle("Screens"); Input::Require(panel, "Screens panel is missing"); return panel;
}
lv_obj_t* Row(const std::string& name)
{
    auto* label = Input::FindLabel(EditorWindow::Content(Panel()), name.c_str());
    auto* row = label ? Input::ParentButton(label) : nullptr;
    Input::Require(row, "Screen row is missing: " + name); return row;
}
lv_area_t Bounds(lv_obj_t* object)
{
    lv_obj_update_layout(lv_screen_active()); lv_obj_update_layout(lv_layer_top());
    lv_area_t area{}; lv_obj_get_coords(object, &area);
    lv_obj_get_transformed_area(object, &area, LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE); return area;
}
Point Center(lv_obj_t* object)
{
    lv_obj_scroll_to_view_recursive(object, LV_ANIM_OFF);
    const auto area = Bounds(object); return {float((area.x1 + area.x2) / 2), float((area.y1 + area.y2) / 2)};
}
Point Blank()
{
    const auto area = Bounds(EditorWindow::Content(Panel()));
    return {float((area.x1 + area.x2) / 2), float(area.y2 - 8)};
}
void Pointer(SdlSimulator& simulator, Uint32 type, Point point, Uint8 button, Uint8 clicks = 1)
{
    SDL_Event event{}; event.type = type;
    const auto window = SDL_GetWindowID(lv_sdl_window_get_window(lv_display_get_default()));
    if (type == SDL_EVENT_MOUSE_MOTION) {
        event.motion.windowID = window; event.motion.x = point.x; event.motion.y = point.y;
    } else {
        event.button.windowID = window; event.button.button = button;
        event.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN; event.button.clicks = clicks;
        event.button.x = point.x; event.button.y = point.y;
    }
    Input::Require(SDL_PushEvent(&event), "Cannot queue Screens panel pointer input"); Input::Drain(simulator);
}
void Click(SdlSimulator& simulator, Point point, Uint8 button, Uint8 clicks = 1)
{
    Pointer(simulator, SDL_EVENT_MOUSE_MOTION, point, button, clicks);
    Pointer(simulator, SDL_EVENT_MOUSE_BUTTON_DOWN, point, button, clicks);
    Pointer(simulator, SDL_EVENT_MOUSE_BUTTON_UP, point, button, clicks);
}
void DoubleClick(SdlSimulator& simulator, const std::string& name)
{
    Click(simulator, Center(Row(name)), SDL_BUTTON_LEFT, 1);
    // Selecting another screen rebuilds its row. Resolve it again before the
    // second physical click so this also exercises that lifetime boundary.
    Click(simulator, Center(Row(name)), SDL_BUTTON_LEFT, 2);
}
lv_obj_t* Command(const char* name)
{
    auto* label = Input::FindLabel(lv_layer_top(), name);
    return label ? Input::ParentButton(label) : nullptr;
}
void Choose(SdlSimulator& simulator, const char* name)
{
    auto* command = Command(name);
    Input::Require(command && !lv_obj_is_disabled(command), std::string("Screen context action is missing: ") + name);
    Input::Click(command, simulator); Input::Drain(simulator);
}
lv_obj_t* Rename()
{
    auto* dialog = Input::WindowFromTitle("Rename screen");
    Input::Require(dialog, "Double-click did not open Rename screen"); return dialog;
}
lv_obj_t* NameField()
{
    auto fields = Input::Fields(Rename());
    Input::Require(fields.size() == 1, "Rename screen should have one editable name field"); return fields.front();
}
json Canonical(UI& editor) { return Screens::Canonical(editor.ProjectDocument()); }
void History(UI& editor, const json& before, const json& after)
{
    Input::Require(before != after, "Screen edit did not change the document");
    Input::Require(editor.Undo() && Canonical(editor) == before, "Screen edit did not Undo exactly");
    Input::Require(editor.Redo() && Canonical(editor) == after, "Screen edit did not Redo exactly");
}
void Preserved(const json& before, const json& after)
{
    auto expected = before, actual = after;
    Input::Require(expected.at("screens").size() == actual.at("screens").size(), "Renaming changed the screen count");
    for(size_t i = 0; i < expected["screens"].size(); ++i) actual["screens"][i]["name"] = expected["screens"][i]["name"];
    Input::Require(actual == expected, "Renaming changed screen IDs, widgets, variables, navigation or startup settings: " + json::diff(expected, actual).dump());
}
void Save(UI& editor, NativeProjectDialogTest::Picker& picker, const fs::path& path)
{
    picker.Select(path); editor.MenuAction("save-as"); picker.Check();
    Input::Require(!editor.Dirty(), "Screen panel edits were not saved cleanly");
}
void Capture(SdlSimulator& simulator, const fs::path& path)
{
    Input::Drain(simulator); auto* renderer = static_cast<SDL_Renderer*>(lv_sdl_window_get_renderer(lv_display_get_default()));
    auto* image = SDL_RenderReadPixels(renderer, nullptr); Input::Require(image, "Cannot capture screen controls");
    const bool written = SDL_SaveBMP(image, path.u8string().c_str()); SDL_DestroySurface(image);
    Input::Require(written, "Cannot save screen controls capture");
}
}

void CheckScreenPanel(UI& editor, SdlSimulator& simulator, const fs::path& outputDirectory)
{
    fs::create_directories(outputDirectory); NativeProjectDialogTest::Picker picker;
    auto singleWidget = Widget(0, "First readout", 20); singleWidget["text"] = "Original single screen";
    editor.ApplyDocument({{"canvas", {{"width", 480}, {"height", 320}}}, {"obj", json::array({singleWidget})}, {"variables", json::array()}});
    Input::Drain(simulator); const auto singleBefore = Canonical(editor);
    DoubleClick(simulator, "Screen");
    Input::Require(std::string(lv_textarea_get_text(NameField())) == "Screen", "Single-screen Rename did not use the visible screen name");
    Input::Text("Landing", simulator); Input::Key(SDLK_RETURN, SDL_SCANCODE_RETURN, simulator);
    Input::Require(!Input::WindowFromTitle("Rename screen"), "Typing and Enter did not confirm the original single-screen name");
    const auto singleAfter = Canonical(editor);
    Input::Require(Screens::Multiple(singleAfter), "Renaming a legacy single-screen project did not create named-screen metadata");
    Input::Require(editor.ScreenCount() == 1 && singleAfter.at("screens").at(0).at("name") == "Landing" &&
        singleAfter["screens"][0]["obj"] == singleBefore["obj"] && singleAfter["screens"][0]["canvas"] == singleBefore["canvas"],
        "Renaming an original single screen lost its canvas or widgets");
    History(editor, singleBefore, singleAfter);

    editor.ApplyDocument(Fixture()); Save(editor, picker, outputDirectory / "initial.json"); Input::Drain(simulator);
    const auto initial = Canonical(editor); const auto initialHistory = editor.HistoryLogicalBytes();

    Input::Click(Row("Settings"), simulator);
    Input::Require(editor.ActiveScreenIndex() == 1 && !Input::WindowFromTitle("Rename screen"), "A single screen click did not select without renaming");
    Input::Require(Canonical(editor) == initial && !editor.Dirty() && editor.HistoryLogicalBytes() == initialHistory,
        "Selecting a screen dirtied the project or created undo history");

    Click(simulator, Blank(), SDL_BUTTON_RIGHT);
    Input::Require(Command("Add screen"), "Right-clicking empty Screens panel space did not offer Add screen");
    Input::Require(Canonical(editor) == initial && !editor.Dirty(), "Opening the screen menu changed the project");
    Capture(simulator, outputDirectory / "context-menu.bmp");
    Input::Key(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, simulator);
    Input::Require(!Command("Add screen"), "Escape did not dismiss the screen context menu");

    Click(simulator, Center(Row("Home")), SDL_BUTTON_RIGHT); Choose(simulator, "Add screen");
    const auto added = Canonical(editor);
    Input::Require(editor.ScreenCount() == 3 && editor.ActiveScreenIndex() == 2 && editor.ProjectDocument()["obj"].empty(),
        "Context Add screen did not select a fresh canvas");
    Input::Require(added["screens"][0] == initial["screens"][0] && added["screens"][1] == initial["screens"][1] &&
        added["variables"] == initial["variables"] && added["activeScreen"] == initial["activeScreen"], "Adding a screen changed existing screen content or bindings");
    Input::Require(added["screens"][2]["id"] != added["screens"][0]["id"] && added["screens"][2]["id"] != added["screens"][1]["id"],
        "Add screen reused an existing stable screen ID");
    History(editor, initial, added); Input::Require(editor.Undo() && Canonical(editor) == initial, "Could not restore original screens");
    Click(simulator, Blank(), SDL_BUTTON_RIGHT); Choose(simulator, "Add screen");
    Input::Require(editor.ScreenCount() == 3, "Add screen from blank panel space did not add a screen");
    Input::Require(editor.Undo() && Canonical(editor) == initial, "Blank-panel Add screen did not Undo");

    DoubleClick(simulator, "Settings");
    Input::Require(std::string(lv_textarea_get_text(NameField())) == "Settings", "Rename did not prefill the clicked screen name");
    Input::Require(Canonical(editor) == initial,
        "Opening Rename changed the authored screen before typing: " + json::diff(initial, Canonical(editor)).dump());
    const auto beforeCancel = Canonical(editor); const auto cancelHistory = editor.HistoryLogicalBytes();
    Input::Require(beforeCancel==initial,"Opening the rename dialog changed screen data: "+json::diff(initial,beforeCancel).dump());
    Input::Replace(NameField(), "Discarded", simulator); Input::Key(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, simulator);
    Input::Require(!Input::WindowFromTitle("Rename screen") && Canonical(editor) == beforeCancel && editor.HistoryLogicalBytes() == cancelHistory,
        "Escape committed the pending screen name or added history");

    DoubleClick(simulator, "Home");
    Input::Require(std::string(lv_textarea_get_text(NameField())) == "Home", "Renaming another screen retained the previous name");
    Input::Require(Canonical(editor)==initial,"Switching rename target changed screen data: "+json::diff(initial,Canonical(editor)).dump());
    Input::Replace(NameField(), u8"Accueil – 状态", simulator); Capture(simulator, outputDirectory / "rename.bmp");
    Input::Key(SDLK_RETURN, SDL_SCANCODE_RETURN, simulator);
    Input::Require(!Input::WindowFromTitle("Rename screen"), "Enter did not apply the screen name");
    const auto renamed = Canonical(editor);
    Input::Require(renamed["screens"][0]["name"] == u8"Accueil – 状态" && renamed["screens"][1]["name"] == "Settings",
        "Physical rename changed a different screen or lost Unicode text");
    Preserved(initial, renamed); History(editor, initial, renamed); Row(u8"Accueil – 状态");

    const auto editingBeforeContext = editor.ActiveScreenIndex();
    Click(simulator, Center(Row("Settings")), SDL_BUTTON_RIGHT);
    Input::Require(editor.ActiveScreenIndex() == editingBeforeContext, "Right-clicking a screen switched the edited screen");
    Choose(simulator, "Rename screen...");
    Input::Require(std::string(lv_textarea_get_text(NameField())) == "Settings", "Context Rename did not target the clicked screen");
    Input::Replace(NameField(), "Preferences", simulator); Choose(simulator, "Rename");
    const auto secondRename = Canonical(editor);
    Input::Require(secondRename["screens"][1]["name"] == "Preferences", "Rename button did not apply the screen name");
    Preserved(renamed, secondRename); History(editor, renamed, secondRename);

    DoubleClick(simulator, "Preferences"); const auto noOpHistory = editor.HistoryLogicalBytes(); Choose(simulator, "Rename");
    Input::Require(Canonical(editor) == secondRename && editor.HistoryLogicalBytes() == noOpHistory,
        "Applying an unchanged screen name created an edit");
    DoubleClick(simulator, "Preferences"); Input::Replace(NameField(), "", simulator); Choose(simulator, "Rename");
    Input::Require(Input::WindowFromTitle("Rename screen") && Canonical(editor) == secondRename, "An empty screen name was applied");
    Input::Replace(NameField(), "   ", simulator); Choose(simulator, "Rename");
    Input::Require(Input::WindowFromTitle("Rename screen") && Canonical(editor) == secondRename, "A whitespace-only screen name was applied");
    Choose(simulator, "Cancel"); Input::Require(!Input::WindowFromTitle("Rename screen"), "Cancel did not close Rename screen");

    const auto saved = outputDirectory / "renamed.json"; Save(editor, picker, saved);
    { std::ifstream file(saved); Input::Require(bool(file) && Screens::Canonical(json::parse(file)) == secondRename, "Saving did not preserve renamed screen data"); }
    picker.Select(saved); editor.MenuAction("open"); picker.Check(); Input::Drain(simulator);
    Input::Require(Canonical(editor) == secondRename && !editor.Dirty(), "Opening the saved project lost renamed screen data");
    Row(u8"Accueil – 状态"); Row("Preferences");

    const auto binary = Serialization::Protobuf::Encode(Serialization::EntityKind::Project, "project", secondRename, false);
    const auto protobuf = Serialization::Protobuf::Decode(binary).data;
    const auto xml = Serialization::Xml::Decode(Serialization::Xml::Encode(Serialization::EntityKind::Project, "project", secondRename)).data;
    for(const auto* roundtrip : {&protobuf, &xml}) {
        Input::Require(roundtrip->at("screens")[0]["name"] == u8"Accueil – 状态" && roundtrip->at("screens")[1]["name"] == "Preferences" &&
            roundtrip->at("screens")[0]["id"] == "home" && roundtrip->at("screens")[1]["id"] == "settings",
            "Protobuf/XML roundtrip lost renamed screen names or stable IDs");
    }
    std::cout << "Screens panel: physical right-click Add, double-click/context Rename, Unicode typing, Enter/Escape/Cancel, validation, Undo/Redo and JSON/Protobuf/XML persistence passed\n";
}
