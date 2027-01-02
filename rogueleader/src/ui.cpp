// The port's own menu and messages (ui.h). Dear ImGui runs on the game's thread; what it wants
// drawn is copied and drawn by the GL thread on the next picture.
#include "ui.h"

#include <SDL3/SDL.h>
#include <aurora/aurora.h>
#include <aurora/imgui.h>
#include <backends/imgui_impl_opengl3.h>
#include <backends/imgui_impl_sdl3.h>
#include <imgui.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

#include "../red_two/src/runtime/gfx/gx_bridge.h"
#include "../red_two/src/runtime/runtime.h"
#include "screen.h"

namespace rt::ui {
namespace {

struct Forget { void operator()(ImDrawList* list) const { IM_DELETE(list); } };
struct Drawing {
    ImDrawData data;
    std::vector<std::unique_ptr<ImDrawList, Forget>> lists;
};
std::mutex mutex;
std::unique_ptr<Drawing> ready;       // the newest, not yet taken
std::unique_ptr<Drawing> shown;       // GL thread
std::vector<std::unique_ptr<Drawing>> used;   // drawn, for the game's thread to delete: Dear ImGui keeps count of its memory
std::atomic<bool> gl_ready{false};

}  // namespace

void init() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    const AuroraWindowSize size = aurora_get_window_size();
    gfx::menuImGuiInit(&size);
    ImGui_ImplSDL3_InitForOther(aurora_get_window());
    io.Fonts->Build();
}

void gl_init() {
    ImGui_ImplOpenGL3_Init("#version 300 es");
    ImGui_ImplOpenGL3_CreateDeviceObjects();
    gl_ready = true;
}

void frame() {
    if (!gl_ready.load(std::memory_order_acquire)) return;
    ImGui_ImplSDL3_NewFrame();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = {float(screen::width()), float(screen::height())};
    io.DisplayFramebufferScale = {1, 1};
    ImGui::NewFrame();
    gfx::menuDraw();
    ImGui::Render();
    const ImDrawData* data = ImGui::GetDrawData();
    auto next = std::make_unique<Drawing>();
    next->data = *data;
    next->data.CmdLists.resize(0);
    for (ImDrawList* list : data->CmdLists) {
        next->lists.emplace_back(list->CloneOutput());
        next->data.CmdLists.push_back(next->lists.back().get());
    }
    std::vector<std::unique_ptr<Drawing>> old;
    std::lock_guard lock(mutex);
    old.swap(used);
    if (ready) old.push_back(std::move(ready));
    ready = std::move(next);
}

void gl_draw() {
    {
        std::lock_guard lock(mutex);
        if (ready) {
            if (shown) used.push_back(std::move(shown));
            shown = std::move(ready);
        }
    }
    if (shown && shown->data.CmdListsCount) ImGui_ImplOpenGL3_RenderDrawData(&shown->data);
}

}  // namespace rt::ui

// (the achievements' pictures: not drawn)
extern "C" ImTextureID aurora_imgui_add_texture(uint32_t, uint32_t, const void*) { return ImTextureID{}; }
