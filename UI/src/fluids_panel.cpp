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

static constexpr double kValveDoubleClickSec = 0.45;
std::optional<valve_id> last_clicked_valve = std::nullopt;
int last_clicked_throttle = -1;
double last_clicked_valve_time = -10.0;

void fluids_panel() {
  begin_dockable_panel(FLUIDS_PANEL);

  ImGui::PushFont(NULL, 24);
  ImGui::SeparatorText("TOAD Valve Control");
  ImGui::PopFont();

  ImVec2 canvasOrigin = ImGui::GetCursorScreenPos();
  ImVec2 avail = ImGui::GetContentRegionAvail();
  ImVec2 canvasSize(std::max(1.0f, avail.x), std::max(1.0f, avail.y - 26.0f));

  const ImVec2 diag_min(-370.0f, -300.0f);
  const ImVec2 diag_max(965.0f, 790.0f);
  const ImVec2 diag_size = diag_max - diag_min;
  float scale = std::clamp(std::min(canvasSize.x / diag_size.x, canvasSize.y / diag_size.y), 0.25f, 1.0f);
  ImVec2 draw_origin = canvasOrigin + (canvasSize - diag_size * scale) * 0.5f;
  ImVec2 diagram_offset = draw_origin - diag_min;

  ImDrawList *dl = ImGui::GetWindowDrawList();
  dl->PushClipRect(canvasOrigin, canvasOrigin + canvasSize, true);

  // Invisible button to capture input for the whole canvas
  ImGui::InvisibleButton("canvas", canvasSize);
  bool canvas_hovered = ImGui::IsItemHovered();
  ImGui::PushFont(NULL, 12); // reduce font size for diagram
  BeginPIDTransform(dl, draw_origin, scale);

  // draw pipes first so other items end up on top
  for (int i = 0; i < NUMBER_OF_PIPES; i++) {
    if (i == 8) { // handle overlaps
      ImColor bk_color = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];

      ImVec2 skip_center = ImVec2(525, 375) + diagram_offset;
      dl->AddRectFilled(skip_center - ImVec2(10, 10), skip_center + ImVec2(10, 10), bk_color);

      skip_center = ImVec2(0, 375) + diagram_offset;
      dl->AddRectFilled(skip_center - ImVec2(10, 10), skip_center + ImVec2(10, 10), bk_color);
    }

    PID_Pipe ppipe = pid_diagram.pipes[i];
    ImColor color = ppipe.color;

    bool can_fill = true;
    bool can_purge = false;
    bool should_purge = true;

    for (int i = 0; i < 3; i++) {
      if (ppipe.fill_valves[i] != std::nullopt &&
          pid_diagram.valves[ppipe.fill_valves[i].value()].state == VALVE_CLOSE) {
        can_fill = false;
      }
      if (ppipe.purge_valves[i] != std::nullopt &&
          pid_diagram.valves[ppipe.purge_valves[i].value()].state == VALVE_OPEN) {
        can_purge = true;
      }
      if (ppipe.purge_valves[i] != std::nullopt &&
          pid_diagram.valves[ppipe.purge_valves[i].value()].state == VALVE_CLOSE) {
        should_purge = false;
      }
    }

    if (!can_fill) {
      if (can_purge && should_purge) {
        color = PID_COLOR_N2;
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
  if (locked || (ImGui::GetTime() - last_clicked_valve_time) > kValveDoubleClickSec) {
    last_clicked_valve = std::nullopt;
    last_clicked_throttle = -1;
  }

  for (int i = 0; i < NUM_SV_BV_VALVES; i++) {
    PID_Valve &valve = pid_diagram.valves[i];
    ImVec2 center = valve.location + diagram_offset;

    bool hovered = !locked && canvas_hovered && MouseInValveHitbox(center, valve.orientation);
    if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left)) {
        if (last_clicked_valve == i) {
          command_toggle_ec_valve(i);
          last_clicked_valve = std::nullopt;
        } else {
          last_clicked_valve = (valve_id)i;
          last_clicked_throttle = -1;
          last_clicked_valve_time = ImGui::GetTime();
        }
      }
    }

    if (last_clicked_valve == i) {
      hovered = true;
    }

    if (valve.valve_type == Valve_Type::Solenoid) {
      DrawValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset, valve.state, hovered);
    } else if (valve.valve_type == Valve_Type::Ball) {
      DrawBallValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset, valve.state, hovered);
    }
  }

  for (int i = 0; i < 2; i++) {
    PID_ThrottleValve &valve = pid_diagram.throttle_valves[i];
    ImVec2 center = valve.location + diagram_offset;
    bool hovered = !locked && canvas_hovered && MouseInValveHitbox(center, valve.orientation);
    if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
      if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left)) {
        if (last_clicked_throttle == i) {
          command_toggle_throttle(i);
          last_clicked_throttle = -1;
        } else {
          last_clicked_throttle = i;
          last_clicked_valve = std::nullopt;
          last_clicked_valve_time = ImGui::GetTime();
        }
      }
    }
    if (last_clicked_throttle == i) {
      hovered = true;
    }
    float valve_angle = fh_now(*valve.angle);
    DrawThrottleValve(center, valve.orientation, valve.name, valve.label_location + diagram_offset,
                      valve.commanded_open || valve_angle > 5, hovered, valve_angle);
  }

  for (int i = 0; i < NUMBER_OF_PID_ITEMS; i++) {
    PID_Item pitem = pid_diagram.pid_items[i];

    ImVec2 center = pitem.location + diagram_offset;
    if (pitem.pid_type == PID_Type::Tank) {
      ImColor col;
      float fill_level;
      if (pitem.orientation == 'O') {
        col = PID_COLOR_O2;
        fill_level = fh_now(FlightHistory.ec.ox_fill_level);
      }
      if (pitem.orientation == 'F') {
        col = PID_COLOR_FU;
        fill_level = fh_now(FlightHistory.ec.fu_fill_level);
      }
      if (pitem.orientation == 'N') {
        col = PID_COLOR_N2;
        fill_level = fh_now(FlightHistory.ec.n2_fill_level);
      }

      // temporary for now to make tanks look nice when UI boots up
      if (fill_level == 0) {
        fill_level = 0.5;
      }

      DrawTank(center, pitem.name, col, fill_level);
    } else if (pitem.pid_type == PID_Type::Large_Nozzle) {
      DrawLargeNozzle(center);
    } else if (pitem.pid_type == PID_Type::Small_Nozzle) {
      DrawSmallNozzle(center, pitem.orientation);
    } else if (pitem.pid_type == PID_Type::Igniter) {
      DrawIgniter(center);
    } else if (pitem.pid_type == PID_Type::Reg) {
      DrawReg(center, pitem.name);
    } else if (pitem.pid_type == PID_Type::CheckValve) {
      DrawCheckValve(center, pitem.orientation);
    } else if (pitem.pid_type == PID_Type::ManualValve) {
      DrawManualValve(center, pitem.name);
    } else if (pitem.pid_type == PID_Type::QD) {
      bool qd_connected = (gse_diagram.valves[GSE_SV_N2_01].state == VALVE_CLOSE);
      DrawQDValve(center, pitem.orientation, pitem.name, center + ImVec2(0, 32), qd_connected, false);
    }
  }

  for (int i = 0; i < NUMBER_OF_INSTRUMENTS; i++) {
    PID_Instrument psensor = pid_diagram.instruments[i];

    char *unit;
    ImU32 text_col = PID_COLOR_READOUT_BOX_TEXT; // Green
    ImU32 unit_col = PID_COLOR_OUTLINE;          // Grey
    if (psensor.instrument_type == Instrument_Type::PT) {
      unit = "psia";
      text_col = PID_COLOR_READOUT_BOX_TEXT;
      unit_col = PID_COLOR_OUTLINE;
    } else if (psensor.instrument_type == Instrument_Type::TC) {
      unit = "K";
      text_col = IM_COL32(255, 185, 50, 255);  // Amber/Orange for Thermocouples
      unit_col = IM_COL32(255, 200, 100, 255); // Light Amber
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
                fh_now(*psensor.reading), psensor.attach_direction);
  }

  EndPIDTransform(dl);
  dl->PopClipRect();
  ImGui::PopFont();

  if (locked) {
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.15f, 1.0f),
                       "AUTOSEQ ACTIVE - Manual valve actuation locked (use ABORT in top bar)");
  } else if (last_clicked_valve != std::nullopt || last_clicked_throttle >= 0) {
    const char *new_state;
    const char *target_name;
    if (last_clicked_valve != std::nullopt) {
      new_state = pid_diagram.valves[last_clicked_valve.value()].state == VALVE_OPEN ? "CLOSE" : "OPEN";
      target_name = pid_diagram.valves[last_clicked_valve.value()].name;
    } else {
      new_state = pid_diagram.throttle_valves[last_clicked_throttle].commanded_open ? "CLOSE" : "OPEN";
      target_name = pid_diagram.throttle_valves[last_clicked_throttle].name;
    }
    ImGui::Dummy(ImVec2(100, 0));
    ImGui::SameLine();
    ImGui::Text("Click again to %s %s", new_state, target_name);
  }

  ImGui::End();
}