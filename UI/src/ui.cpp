#include "ui.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "ui_components.h"
#include "ui_graphics.h"
#include "ui_graphs.h"
#include <algorithm>
#include <string>
#include <vector>

static ImGuiID g_main_dockspace_id = 0;
static ImGuiID g_left_dock_id = 0;
static ImGuiID g_right_dock_id = 0;
static std::vector<std::string> g_pending_redock;

bool begin_dockable_panel(const char *name, bool right_pane) {
  auto it = std::find(g_pending_redock.begin(), g_pending_redock.end(), name);
  if (it != g_pending_redock.end()) {
    ImGuiID target_dock = right_pane ? g_right_dock_id : g_left_dock_id;
    if (target_dock == 0 || ImGui::DockBuilderGetNode(target_dock) == nullptr) {
      target_dock = g_main_dockspace_id;
    }
    if (target_dock != 0) {
      ImGui::SetNextWindowDockID(target_dock, ImGuiCond_Always);
    }
    g_pending_redock.erase(it);
  }

  ImGuiWindow *win = ImGui::FindWindowByName(name);
  bool is_undocked = (win != nullptr && !win->DockIsActive);
  if (is_undocked) {
    bool open = true;
    bool visible = ImGui::Begin(name, &open);
    if (!open) {
      g_pending_redock.push_back(name);
    }
    return visible;
  }
  return ImGui::Begin(name);
}

void fsw_avi_panel() {
  begin_dockable_panel(FSW_AVI_PANEL);

  ImGui::End();
}

void build_dock_layout(ImGuiID dockspace_id) {
  ImGui::DockBuilderRemoveNode(dockspace_id);
  ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
  ImGui::DockBuilderSetNodeSize(dockspace_id, ImGui::GetMainViewport()->Size);

  ImGuiID left_dock = dockspace_id;
  ImGuiID right_dock = ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Right, 1.0f / 3.0f, nullptr, &left_dock);

  g_main_dockspace_id = dockspace_id;
  g_left_dock_id = left_dock;
  g_right_dock_id = right_dock;

  ImGui::DockBuilderDockWindow(FSW_AVI_PANEL, left_dock);
  ImGui::DockBuilderDockWindow(FLUIDS_PANEL, left_dock);
  ImGui::DockBuilderDockWindow(GSE_PANEL, left_dock);
  ImGui::DockBuilderDockWindow(AUTOSEQ_PANEL, left_dock);
  ImGui::DockBuilderDockWindow(GNC_PANEL, left_dock);
  ImGui::DockBuilderDockWindow(FLUIDS_PLOTS_PANEL, right_dock);

  ImGui::DockBuilderFinish(dockspace_id);
}

void render_loop() {
  ImGuiWindowFlags flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                           ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

  const ImGuiViewport *vp = ImGui::GetMainViewport();

  ImGui::SetNextWindowPos(vp->Pos);
  ImGui::SetNextWindowSize(vp->Size);
  ImGui::SetNextWindowViewport(vp->ID);

  ImGui::Begin("MainWindow", nullptr, flags);

  draw_global_autoseq_bar();

  ImGuiID dockspace_id = ImGui::GetID("MyDockspace");
  ImGui::DockSpace(dockspace_id, ImVec2(0, 0), ImGuiDockNodeFlags_AutoHideTabBar);

  static bool first_time = true;
  if (first_time || (ImGui::IsKeyPressed(ImGuiKey_R))) {
    build_dock_layout(dockspace_id);
    first_time = false;
  }

  fsw_avi_panel();
  fluids_panel();
  fluids_plots_panel();
  gse_panel();
  autoseq_panel();
  gnc_panel();

  ImGui::End();
}

// TODO - pressure history viewer (with redlines)
