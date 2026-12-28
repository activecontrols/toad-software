#define IMGUI_DEFINE_MATH_OPERATORS
#include "flight_data.h"
#include "flight_history.h"
#include "fluids_plots.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "time.h"
#include "ui.h"
#include "ui_components.h"
#include "ui_graphics.h"
#include <algorithm>
#include <string.h>

static constexpr double kGseValveDoubleClickSec = 0.45;
static std::optional<gse_valve_id> last_clicked_gse_valve = std::nullopt;
static double last_clicked_gse_time = -10.0;

void gse_panel() {
  begin_dockable_panel(GSE_PANEL);

  ImGui::PushFont(NULL, 24);
  ImGui::SeparatorText("LILYPAD GSE Control");
  ImGui::PopFont();

  ImVec2 canvasOrigin = ImGui::GetCursorScreenPos();
  ImVec2 avail = ImGui::GetContentRegionAvail();
  ImVec2 canvasSize(std::max(1.0f, avail.x), std::max(1.0f, avail.y - 26.0f));

  const ImVec2 diag_min(-300.0f, -320.0f);
  const ImVec2 diag_max(845.0f, 545.0f);
  const ImVec2 diag_size = diag_max - diag_min;
  float scale = std::clamp(std::min(canvasSize.x / diag_size.x, canvasSize.y / diag_size.y), 0.25f, 1.0f);
  ImVec2 draw_origin = canvasOrigin + (canvasSize - diag_size * scale) * 0.5f;
  ImVec2 diagram_offset = draw_origin - diag_min;

  ImDrawList *dl = ImGui::GetWindowDrawList();
  dl->PushClipRect(canvasOrigin, canvasOrigin + canvasSize, true);

  // Invisible button to capture input for the canvas (allow overlapping widgets like RG-N2-02 input)
  ImGui::SetNextItemAllowOverlap();
  ImGui::InvisibleButton("gse_canvas", canvasSize);
  bool canvas_hovered = ImGui::IsItemHovered();
  ImGui::PushFont(NULL, 12);
  BeginPIDTransform(dl, draw_origin, scale);

  // 1. Draw pipes first
  for (int i = 0; i < NUMBER_OF_GSE_PIPES; i++) {
    GSE_Pipe ppipe = gse_diagram.pipes[i];
    ImColor color = ppipe.color;

    bool can_fill = true;
    bool can_purge = false;
    bool should_purge = true;

    for (int j = 0; j < 3; j++) {
      if (ppipe.fill_valves[j] != std::nullopt &&
          gse_diagram.valves[ppipe.fill_valves[j].value()].state == VALVE_CLOSE) {
        can_fill = false;
      }
      if (ppipe.purge_valves[j] != std::nullopt &&
          gse_diagram.valves[ppipe.purge_valves[j].value()].state == VALVE_OPEN) {
        can_purge = true;
      }
      if (ppipe.purge_valves[j] != std::nullopt &&
          gse_diagram.valves[ppipe.purge_valves[j].value()].state == VALVE_CLOSE) {
        should_purge = false;
      }
    }

    if (!can_fill) {
      if (can_purge && should_purge) {
        color = PID_COLOR_N2_SVC; // Orange N2 Service purge
      } else {
        color = AdjustBrightness(color, 0.5);
      }
    }

    if (ppipe.start.x != ppipe.end.x && ppipe.start.y != ppipe.end.y) {
      dl->AddLine(ppipe.start + diagram_offset, ppipe.control_point + diagram_offset, color, 4);
      dl->AddLine(ppipe.control_point + diagram_offset, ppipe.end + diagram_offset, color, 4);
    } else {
      dl->AddLine(ppipe.start + diagram_offset, ppipe.end + diagram_offset, color, 4);
    }
  }

  bool locked = is_autoseq_locked();
  if (locked || (ImGui::GetTime() - last_clicked_gse_time) > kGseValveDoubleClickSec) {
    last_clicked_gse_valve = std::nullopt;
  }

  // 2. Interactive GSE valves + QDs (2-click confirm; QDs synced with Vehicle panel)
  for (int i = 0; i < NUM_GSE_VALVES; i++) {
    PID_Valve &valve = gse_diagram.valves[i];
    ImVec2 center = valve.location + diagram_offset;

    bool hovered = !locked && canvas_hovered && MouseInValveHitbox(center, valve.orientation);
    if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left)) {
        if (last_clicked_gse_valve == (gse_valve_id)i) {
          command_toggle_gse_valve(i);
          last_clicked_gse_valve = std::nullopt;
        } else {
          last_clicked_gse_valve = (gse_valve_id)i;
          last_clicked_gse_time = ImGui::GetTime();
        }
      }
    }

    if (last_clicked_gse_valve == (gse_valve_id)i) {
      hovered = true;
    }

    bool is_open = (valve.state == VALVE_OPEN);
    if (valve.valve_type == Valve_Type::Ball) {
      DrawBallValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset, is_open, hovered);
    } else if (valve.valve_type == Valve_Type::Manual) {
      DrawInteractiveManualValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset, is_open,
                                 hovered);
    } else if (valve.valve_type == Valve_Type::Needle) {
      DrawNeedleValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset, is_open, hovered);
    } else if (valve.valve_type == Valve_Type::QD) {
      DrawQDValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset, is_open, hovered);
    } else {
      DrawValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset, is_open, hovered);
    }
  }

  // 3. Static P&ID items (Tanks, Boost Pump, Regs, Check Valve, Manifolds, QDs)
  ImVec2 rg_n2_02_pos = ImVec2(185.0f, -140.0f) + diagram_offset;
  for (int i = 0; i < NUMBER_OF_GSE_PID_ITEMS; i++) {
    PID_Item pitem = gse_diagram.pid_items[i];
    ImVec2 center = pitem.location + diagram_offset;

    if (pitem.pid_type == PID_Type::Tank) {
      ImColor col = (pitem.orientation == 'O') ? PID_COLOR_O2 :
                    (pitem.orientation == 'S') ? PID_COLOR_N2_SVC : PID_COLOR_N2;
      float fill_level = 0.0f;
      if (pitem.orientation == 'O') {
        fill_level = fh_now(FlightHistory.gse.lox_dewar_fill);
      } else if (pitem.orientation == 'S') {
        fill_level = fh_now(FlightHistory.gse.n2_service_bottle_fill);
      } else {
        fill_level = fh_now(FlightHistory.gse.n2_kbottle_fill);
      }
      if (fill_level == 0.0f) {
        fill_level = 0.85f;
      }
      DrawTank(center, pitem.name, col, fill_level);
    } else if (pitem.pid_type == PID_Type::BoostPump) {
      bool pump_active = (gse_diagram.valves[GSE_SV_N2_01].state == VALVE_OPEN);
      DrawBoostPump(center, pitem.name, pump_active);
    } else if (pitem.pid_type == PID_Type::Orifice) {
      DrawOrifice(center, pitem.orientation, pitem.name);
    } else if (pitem.pid_type == PID_Type::Reg) {
      DrawReg(center, pitem.name);
      if (strcmp(pitem.name, "RG-N2-02") == 0) {
        rg_n2_02_pos = center;
      }
    } else if (pitem.pid_type == PID_Type::CheckValve) {
      DrawCheckValve(center, pitem.orientation);
    } else if (pitem.pid_type == PID_Type::Manifold) {
      DrawManifold(center, pitem.name);
    } else if (pitem.pid_type == PID_Type::QD) {
      bool qd_connected = (gse_diagram.valves[GSE_SV_N2_02].state == VALVE_CLOSE);
      DrawQDValve(center, pitem.orientation, pitem.name, center + ImVec2(0, 30), qd_connected, false);
    }
  }

  // 4. Live Pressure & Temperature Instruments
  for (int i = 0; i < NUMBER_OF_GSE_INSTRUMENTS; i++) {
    PID_Instrument psensor = gse_diagram.instruments[i];
    const char *unit = "psia";
    ImU32 text_col = PID_COLOR_READOUT_BOX_TEXT;
    ImU32 unit_col = PID_COLOR_OUTLINE;
    if (psensor.instrument_type == Instrument_Type::TC) {
      unit = "K";
      text_col = IM_COL32(255, 185, 50, 255);
      unit_col = IM_COL32(255, 200, 100, 255);
    }
    ImVec2 readout_pos = psensor.location + diagram_offset;
    if (canvas_hovered && MouseInReadoutHitbox(readout_pos)) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      ImGui::SetTooltip("%s: 2x plot | Shift+2x overlay | Ctrl+2x pop-out | Ctrl+Shift+2x overlay & pop-out",
                        psensor.name);
      if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        fluids_plots_on_readout_double_click(psensor.reading, ImGui::GetIO().KeyShift, ImGui::GetIO().KeyCtrl);
      }
    }

    DrawReadout(readout_pos, psensor.attach_location + diagram_offset, psensor.name, unit,
                fh_now(*psensor.reading), psensor.attach_direction, text_col, unit_col);
  }

  EndPIDTransform(dl);
  dl->PopClipRect();
  ImGui::PopFont();

  // 5. Tunable RG-N2-02 Set Pressure Widget positioned right above RG-N2-02
  ImVec2 rg_screen = draw_origin + (rg_n2_02_pos - draw_origin) * scale;
  float reg_w = std::max(95.0f, 130.0f * scale);
  ImGui::SetCursorScreenPos(rg_screen + ImVec2(-reg_w * 0.5f, -68.0f * scale));
  ImGui::PushItemWidth(reg_w);
  ImGui::BeginDisabled(locked);
  if (ImGui::InputFloat("##RG_N2_02_Set", &gse_diagram.rg_n2_02_set_psi, 100.0f, 500.0f, "%.0f psi")) {
    gse_diagram.rg_n2_02_set_psi = std::clamp(gse_diagram.rg_n2_02_set_psi, 50.0f, 6000.0f);
    send_valve_command();
  }
  ImGui::EndDisabled();
  if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
    ImGui::SetTooltip("RG-N2-02 Set Pressure [psia] (click +/- or type value)");
  }
  ImGui::PopItemWidth();

  // 6. Pending 2-click confirmation or lockout banner
  if (locked) {
    ImGui::SetCursorScreenPos(canvasOrigin + ImVec2(16.0f, canvasSize.y + 4.0f));
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.15f, 1.0f),
                       "AUTOSEQ ACTIVE - Manual GSE valve actuation locked (use ABORT in top bar)");
  } else if (last_clicked_gse_valve != std::nullopt) {
    gse_valve_id gid = last_clicked_gse_valve.value();
    const char *action_str;
    if (gid == GSE_SV_N2_02) {
      action_str = gse_diagram.valves[gid].state == VALVE_OPEN ? "CONNECT QDs via" : "DISCONNECT QDs via";
    } else if (gid == GSE_SV_N2_01) {
      action_str = gse_diagram.valves[gid].state == VALVE_OPEN ? "STOP BOOST PUMP via" : "START BOOST PUMP via";
    } else {
      action_str = gse_diagram.valves[gid].state == VALVE_OPEN ? "CLOSE" : "OPEN";
    }
    ImGui::SetCursorScreenPos(canvasOrigin + ImVec2(16.0f, canvasSize.y + 4.0f));
    ImGui::Text("Click again to %s %s", action_str, gse_diagram.valves[gid].name);
  }

  ImGui::End();
}
