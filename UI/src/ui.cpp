#include "ui.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "ui_components.h"
#include "ui_graphics.h"
#include "ui_graphs.h"

void fsw_avi_panel() {
  ImGui::Begin(FSW_AVI_PANEL);

  ImGui::End();
}

void build_dock_layout(ImGuiID dockspace_id) {
  ImGui::DockBuilderRemoveNode(dockspace_id);
  ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
  ImGui::DockBuilderSetNodeSize(dockspace_id, ImGui::GetMainViewport()->Size);

  ImGuiID left_dock = dockspace_id;
  ImGuiID right_dock = ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Right, 1.0f / 3.0f, nullptr, &left_dock);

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
