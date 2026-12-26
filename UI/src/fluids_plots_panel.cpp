#include "fluids_plots.h"
#include "ec_sensors.h"
#include "gse_sensors.h"
#include "imgui_internal.h"
#include "implot.h"
#include "ui.h"
#include <algorithm>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>

namespace {

enum class ChannelGroup { VehiclePT, VehicleTC, GSE, ValvesAndFill };
enum class FluidFamily { FU, O2, N2 };

struct FluidsChannel {
  const char *label;
  const char *unit;
  ChannelGroup group;
  FluidFamily fluid;
  float (*data)[FLIGHT_HISTORY_LENGTH * 2];
};

static const FluidsChannel kChannels[] = {
    // Vehicle PTs
    {"PT-N2-01 (COPV)", "psia", ChannelGroup::VehiclePT, FluidFamily::N2, &FlightHistory.ec.pts.PT_N2_01_tank},
    {"PT-N2-02 (Reg Out)", "psia", ChannelGroup::VehiclePT, FluidFamily::N2, &FlightHistory.ec.pts.PT_N2_02_reg},
    {"PT-O2-01 (LOX Tank)", "psia", ChannelGroup::VehiclePT, FluidFamily::O2, &FlightHistory.ec.pts.PT_O2_01_tank},
    {"PT-FU-01 (IPA Tank)", "psia", ChannelGroup::VehiclePT, FluidFamily::FU, &FlightHistory.ec.pts.PT_FU_01_tank},
    {"PT-O2-02 (LOX Inj)", "psia", ChannelGroup::VehiclePT, FluidFamily::O2, &FlightHistory.ec.pts.PT_O2_02_inj},
    {"PT-FU-02 (IPA Inj)", "psia", ChannelGroup::VehiclePT, FluidFamily::FU, &FlightHistory.ec.pts.PT_FU_02_inj},
    {"PT-FU-03 (Chamber Pc)", "psia", ChannelGroup::VehiclePT, FluidFamily::FU, &FlightHistory.ec.pts.PT_FU_03_chamber},
    {"PT-FU-04 (Igniter)", "psia", ChannelGroup::VehiclePT, FluidFamily::FU, &FlightHistory.ec.pts.PT_FU_04_igniter},
    // Vehicle TCs
    {"TC-N2-01 (COPV)", "K", ChannelGroup::VehicleTC, FluidFamily::N2, &FlightHistory.ec.tcs.TC_N2_01_tank},
    {"TC-O2-01 (LOX Tank)", "K", ChannelGroup::VehicleTC, FluidFamily::O2, &FlightHistory.ec.tcs.TC_O2_01_tank},
    {"TC-O2-02 (LOX Inj)", "K", ChannelGroup::VehicleTC, FluidFamily::O2, &FlightHistory.ec.tcs.TC_O2_02_inj},
    {"TC-FU-01 (IPA Inj)", "K", ChannelGroup::VehicleTC, FluidFamily::FU, &FlightHistory.ec.tcs.TC_FU_01_inj},
    // GSE PTs & TCs
    {"GSE PG-N2-01 (K-Bottles)", "psia", ChannelGroup::GSE, FluidFamily::N2, &FlightHistory.gse.pts.GSE_PT_N2_KBottles},
    {"GSE PT-N2-01 (Reg Line)", "psia", ChannelGroup::GSE, FluidFamily::N2, &FlightHistory.gse.pts.GSE_PT_N2_01},
    {"GSE PG-N2-03 (Service)", "psia", ChannelGroup::GSE, FluidFamily::N2, &FlightHistory.gse.pts.GSE_PT_N2_Service},
    {"GSE PT-O2-01 (LOX Supply)", "psia", ChannelGroup::GSE, FluidFamily::O2, &FlightHistory.gse.pts.GSE_PT_O2_01},
    {"GSE TC-O2-01 (LOX Supply)", "K", ChannelGroup::GSE, FluidFamily::O2, &FlightHistory.gse.tcs.GSE_TC_O2_01},
    {"GSE PT-DEWAR (LOX Dewar)", "psia", ChannelGroup::GSE, FluidFamily::O2, &FlightHistory.gse.pts.GSE_PT_O2_Dewar},
    {"GSE N2 Fill Line", "psia", ChannelGroup::GSE, FluidFamily::N2, &FlightHistory.gse.pts.GSE_PT_N2_FillLine},
    {"GSE LOX Fill Line", "psia", ChannelGroup::GSE, FluidFamily::O2, &FlightHistory.gse.pts.GSE_PT_O2_FillLine},
    // Valves & Fill Levels
    {"BV-O2-04 (LOX Throttle)", "deg", ChannelGroup::ValvesAndFill, FluidFamily::O2, &FlightHistory.ec.ox_valve_angle},
    {"BV-FU-04 (IPA Throttle)", "deg", ChannelGroup::ValvesAndFill, FluidFamily::FU, &FlightHistory.ec.fu_valve_angle},
    {"LOX Tank Fill", "frac", ChannelGroup::ValvesAndFill, FluidFamily::O2, &FlightHistory.ec.ox_fill_level},
    {"IPA Tank Fill", "frac", ChannelGroup::ValvesAndFill, FluidFamily::FU, &FlightHistory.ec.fu_fill_level},
    {"N2 COPV Fill", "frac", ChannelGroup::ValvesAndFill, FluidFamily::N2, &FlightHistory.ec.n2_fill_level},
    {"GSE K-Bottle Fill", "frac", ChannelGroup::ValvesAndFill, FluidFamily::N2, &FlightHistory.gse.n2_kbottle_fill},
    {"GSE LOX Dewar Fill", "frac", ChannelGroup::ValvesAndFill, FluidFamily::O2, &FlightHistory.gse.lox_dewar_fill},
    {"GSE RG-N2-01 Setpoint", "psia", ChannelGroup::ValvesAndFill, FluidFamily::N2, &FlightHistory.gse.rg_n2_01_set_psi},
};

static constexpr int kNumChannels = (int)(sizeof(kChannels) / sizeof(kChannels[0]));
static constexpr int kMaxTracesPerPlot = 3;
static constexpr double kSampleDtSec = 0.05; // 20 Hz telemetry -> 50 s across 1000 samples

// 3 maximally separated shades per fluid family (index 0 matches P&ID color)
static const ImVec4 kFluidPalettes[3][3] = {
    // FU: P&ID Red (#FF3654), Orange (#FF8C00), Magenta-Pink (#FF46BE)
    {{1.00f, 0.21f, 0.33f, 1.0f}, {1.00f, 0.55f, 0.00f, 1.0f}, {1.00f, 0.27f, 0.75f, 1.0f}},
    // O2: P&ID Cyan (#19FFFF), Royal Blue (#2B65FF), Blue-Violet (#825AFF)
    {{0.10f, 1.00f, 1.00f, 1.0f}, {0.17f, 0.40f, 1.00f, 1.0f}, {0.51f, 0.35f, 1.00f, 1.0f}},
    // N2: P&ID Green (#32FF7D), Lime-Yellow (#D4FF00), Forest Green (#148F4B)
    {{0.20f, 1.00f, 0.49f, 1.0f}, {0.83f, 1.00f, 0.00f, 1.0f}, {0.08f, 0.56f, 0.29f, 1.0f}},
};

struct FluidsPlot {
  int id;
  std::vector<int> channels;
  bool auto_y;
  bool open;
};

static std::vector<FluidsPlot> g_plots;
static int g_next_plot_id = 1;
static int g_last_active_plot_id = -1;
static bool g_needs_retile = false;

int find_channel_by_ptr(float (*data)[FLIGHT_HISTORY_LENGTH * 2]) {
  for (int i = 0; i < kNumChannels; i++) {
    if (kChannels[i].data == data) {
      return i;
    }
  }
  return -1;
}

int find_channel_by_label(const char *label) {
  for (int i = 0; i < kNumChannels; i++) {
    if (strcmp(kChannels[i].label, label) == 0) {
      return i;
    }
  }
  return -1;
}

ImVec4 get_trace_color(const FluidsPlot &plot, int trace_idx) {
  FluidFamily fam = kChannels[plot.channels[trace_idx]].fluid;
  int same_fam_count = 0;
  for (int i = 0; i < trace_idx; i++) {
    if (kChannels[plot.channels[i]].fluid == fam) {
      same_fam_count++;
    }
  }
  return kFluidPalettes[(int)fam][same_fam_count % kMaxTracesPerPlot];
}

void format_plot_window_name(const FluidsPlot &plot, char *buf, size_t buf_sz) {
  if (plot.channels.empty()) {
    snprintf(buf, buf_sz, "Empty Plot###FluidsPlot_%d", plot.id);
  } else if (plot.channels.size() == 1) {
    snprintf(buf, buf_sz, "%s###FluidsPlot_%d", kChannels[plot.channels[0]].label, plot.id);
  } else {
    snprintf(buf, buf_sz, "%s +%d###FluidsPlot_%d", kChannels[plot.channels[0]].label,
             (int)plot.channels.size() - 1, plot.id);
  }
}

void add_plot_with_channels(std::initializer_list<const char *> labels) {
  FluidsPlot p;
  p.id = g_next_plot_id++;
  p.auto_y = true;
  p.open = true;
  for (const char *lbl : labels) {
    int ch = find_channel_by_label(lbl);
    if (ch >= 0) {
      p.channels.push_back(ch);
    }
  }
  if (!p.channels.empty()) {
    g_plots.push_back(p);
    g_last_active_plot_id = p.id;
    g_needs_retile = true;
  }
}

void add_plot_for_channel(int ch_idx) {
  if (ch_idx < 0 || ch_idx >= kNumChannels) {
    return;
  }
  FluidsPlot p;
  p.id = g_next_plot_id++;
  p.channels.push_back(ch_idx);
  p.auto_y = true;
  p.open = true;
  g_plots.push_back(p);
  g_last_active_plot_id = p.id;
  g_needs_retile = true;
}

void clear_all_plots() {
  g_plots.clear();
  g_last_active_plot_id = -1;
  g_needs_retile = false;
}

void build_fluids_plots_dock_layout(ImGuiID dockspace_id, ImVec2 size) {
  ImGui::DockBuilderRemoveNode(dockspace_id);
  ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
  ImGui::DockBuilderSetNodeSize(dockspace_id, size);

  int n = (int)g_plots.size();
  if (n <= 0) {
    ImGui::DockBuilderFinish(dockspace_id);
    return;
  }

  int cols = (n >= 4) ? 2 : 1;
  int rows = (n + cols - 1) / cols;

  std::vector<ImGuiID> row_ids(rows);
  ImGuiID remaining = dockspace_id;
  for (int r = 0; r < rows - 1; r++) {
    float split_ratio = (float)(rows - 1 - r) / (float)(rows - r);
    ImGuiID top_id = remaining;
    remaining = ImGui::DockBuilderSplitNode(remaining, ImGuiDir_Down, split_ratio, nullptr, &top_id);
    row_ids[r] = top_id;
  }
  row_ids[rows - 1] = remaining;

  char win_name[128];
  int idx = 0;
  for (int r = 0; r < rows && idx < n; r++) {
    if (cols == 2 && idx + 1 < n) {
      ImGuiID left_id = row_ids[r];
      ImGuiID right_id = ImGui::DockBuilderSplitNode(row_ids[r], ImGuiDir_Right, 0.5f, nullptr, &left_id);

      format_plot_window_name(g_plots[idx], win_name, sizeof(win_name));
      ImGui::DockBuilderDockWindow(win_name, left_id);
      idx++;

      format_plot_window_name(g_plots[idx], win_name, sizeof(win_name));
      ImGui::DockBuilderDockWindow(win_name, right_id);
      idx++;
    } else {
      format_plot_window_name(g_plots[idx], win_name, sizeof(win_name));
      ImGui::DockBuilderDockWindow(win_name, row_ids[r]);
      idx++;
    }
  }

  ImGui::DockBuilderFinish(dockspace_id);
}

bool draw_channel_menu_items(int *selected_ch, const std::vector<int> *active_list = nullptr) {
  static const struct {
    ChannelGroup group;
    const char *title;
  } kGroups[] = {
      {ChannelGroup::VehiclePT, "Vehicle PTs"},
      {ChannelGroup::VehicleTC, "Vehicle TCs"},
      {ChannelGroup::GSE, "GSE Sensors"},
      {ChannelGroup::ValvesAndFill, "Valves & Fill Levels"},
  };

  bool picked = false;
  for (int g = 0; g < 4; g++) {
    if (ImGui::BeginMenu(kGroups[g].title)) {
      for (int i = 0; i < kNumChannels; i++) {
        if (kChannels[i].group != kGroups[g].group) {
          continue;
        }
        bool is_present = false;
        if (active_list != nullptr) {
          is_present = std::find(active_list->begin(), active_list->end(), i) != active_list->end();
        }
        if (ImGui::MenuItem(kChannels[i].label, kChannels[i].unit, is_present)) {
          *selected_ch = i;
          picked = true;
        }
      }
      ImGui::EndMenu();
    }
  }
  return picked;
}

} // namespace

void fluids_plots_on_readout_double_click(float (*data)[FLIGHT_HISTORY_LENGTH * 2], bool overlay_mode) {
  int ch_idx = find_channel_by_ptr(data);
  if (ch_idx < 0) {
    return;
  }

  if (overlay_mode && !g_plots.empty()) {
    // Append (or toggle off) on the last active plot
    FluidsPlot *target = &g_plots.back();
    for (auto &p : g_plots) {
      if (p.id == g_last_active_plot_id) {
        target = &p;
        break;
      }
    }
    auto it = std::find(target->channels.begin(), target->channels.end(), ch_idx);
    if (it == target->channels.end()) {
      if ((int)target->channels.size() < kMaxTracesPerPlot) {
        target->channels.push_back(ch_idx);
      }
    } else if (target->channels.size() > 1) {
      target->channels.erase(it);
    }
    return;
  }

  // Normal double-click: if already plotted, toggle it off; otherwise open a new plot
  for (auto p_it = g_plots.begin(); p_it != g_plots.end(); ++p_it) {
    auto c_it = std::find(p_it->channels.begin(), p_it->channels.end(), ch_idx);
    if (c_it != p_it->channels.end()) {
      p_it->channels.erase(c_it);
      if (p_it->channels.empty()) {
        g_plots.erase(p_it);
        g_needs_retile = !g_plots.empty();
      }
      return;
    }
  }

  add_plot_for_channel(ch_idx);
}

void fluids_plots_panel() {
  ImGui::Begin(FLUIDS_PLOTS_PANEL);

  // Toolbar: + Add Plot | Presets | Tile | Clear All
  if (ImGui::Button("+ Add Plot")) {
    ImGui::OpenPopup("AddPlotMenu");
  }
  if (ImGui::BeginPopup("AddPlotMenu")) {
    int ch = -1;
    if (draw_channel_menu_items(&ch)) {
      add_plot_for_channel(ch);
    }
    ImGui::EndPopup();
  }

  ImGui::SameLine();
  ImGui::TextDisabled("|");
  ImGui::SameLine();
  ImGui::TextDisabled("Presets:");

  ImGui::SameLine();
  if (ImGui::Button("N2 Fill")) {
    clear_all_plots();
    add_plot_with_channels({"PT-N2-01 (COPV)", "GSE PT-N2-01 (Reg Line)"});
    add_plot_with_channels({"TC-N2-01 (COPV)"});
  }

  ImGui::SameLine();
  if (ImGui::Button("LOX Fill")) {
    clear_all_plots();
    add_plot_with_channels({"PT-O2-01 (LOX Tank)", "GSE PT-O2-01 (LOX Supply)"});
    add_plot_with_channels({"TC-O2-01 (LOX Tank)", "GSE TC-O2-01 (LOX Supply)"});
    add_plot_with_channels({"LOX Tank Fill"});
  }

  ImGui::SameLine();
  if (ImGui::Button("Hot-Fire")) {
    clear_all_plots();
    add_plot_with_channels({"PT-O2-01 (LOX Tank)", "PT-FU-01 (IPA Tank)", "PT-N2-02 (Reg Out)"});
    add_plot_with_channels({"PT-O2-02 (LOX Inj)", "PT-FU-02 (IPA Inj)", "PT-FU-03 (Chamber Pc)"});
    add_plot_with_channels({"BV-O2-04 (LOX Throttle)", "BV-FU-04 (IPA Throttle)"});
  }

  ImGui::SameLine();
  ImGui::TextDisabled("|");
  ImGui::SameLine();
  if (ImGui::Button("Tile")) {
    g_needs_retile = true;
  }

  ImGui::SameLine();
  if (ImGui::Button("Clear All")) {
    clear_all_plots();
  }

  ImGui::Separator();

  ImVec2 dock_avail = ImGui::GetContentRegionAvail();
  ImGuiID dockspace_id = ImGui::GetID("FluidsPlots_Dockspace");
  ImGui::DockSpace(dockspace_id, ImVec2(0, 0), ImGuiDockNodeFlags_None);

  if (g_needs_retile && dock_avail.x > 10.0f && dock_avail.y > 10.0f) {
    build_fluids_plots_dock_layout(dockspace_id, dock_avail);
    g_needs_retile = false;
  }

  // Render each dockable plot window
  char win_name[128];
  char plot_id_str[64];
  char popup_id_str[64];
  const double x_min = -(double)FLIGHT_HISTORY_LENGTH * kSampleDtSec;

  for (int p = 0; p < (int)g_plots.size(); p++) {
    FluidsPlot &plot = g_plots[p];
    format_plot_window_name(plot, win_name, sizeof(win_name));

    ImGui::SetNextWindowDockID(dockspace_id, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(win_name, &plot.open)) {
      if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows)) {
        g_last_active_plot_id = plot.id;
      }

      snprintf(popup_id_str, sizeof(popup_id_str), "TraceMenu_%d", plot.id);
      if (ImGui::SmallButton("+ Trace")) {
        ImGui::OpenPopup(popup_id_str);
      }
      if (ImGui::BeginPopup(popup_id_str)) {
        int ch = -1;
        if (draw_channel_menu_items(&ch, &plot.channels)) {
          auto it = std::find(plot.channels.begin(), plot.channels.end(), ch);
          if (it == plot.channels.end()) {
            if ((int)plot.channels.size() < kMaxTracesPerPlot) {
              plot.channels.push_back(ch);
            }
          } else if (plot.channels.size() > 1) {
            plot.channels.erase(it);
          }
        }
        ImGui::EndPopup();
      }

      ImGui::SameLine();
      ImGui::Checkbox("Auto Y", &plot.auto_y);

      const char *y_label = plot.channels.empty() ? "" : kChannels[plot.channels[0]].unit;
      snprintf(plot_id_str, sizeof(plot_id_str), "##FluidsImPlot_%d", plot.id);

      if (ImPlot::BeginPlot(plot_id_str, ImVec2(-1, -1))) {
        ImPlot::SetupAxis(ImAxis_X1, "Time (s)");
        ImPlot::SetupAxis(ImAxis_Y1, y_label);
        ImPlot::SetupAxisLimits(ImAxis_X1, x_min, 0.0, ImPlotCond_Always);
        if (plot.auto_y && !plot.channels.empty()) {
          float y_min = FLT_MAX;
          float y_max = -FLT_MAX;
          for (int ch_idx : plot.channels) {
            const float *y_ptr = fh_all(*kChannels[ch_idx].data);
            for (int k = 0; k < FLIGHT_HISTORY_LENGTH; k++) {
              float v = y_ptr[k];
              if (isfinite(v)) {
                if (v < y_min) {
                  y_min = v;
                }
                if (v > y_max) {
                  y_max = v;
                }
              }
            }
          }
          if (y_min <= y_max) {
            double span = (double)y_max - (double)y_min;
            double pad;
            if (span < 1e-4) {
              pad = (fabs((double)y_max) > 1.5) ? std::max(1.0, fabs((double)y_max) * 0.05) : 0.1;
            } else {
              pad = span * 0.12;
            }
            ImPlot::SetupAxisLimits(ImAxis_Y1, (double)y_min - pad, (double)y_max + pad, ImPlotCond_Always);
          }
        }
        ImPlot::SetupLegend(ImPlotLocation_NorthWest);

        for (int t = 0; t < (int)plot.channels.size(); t++) {
          int ch_idx = plot.channels[t];
          const float *y_ptr = fh_all(*kChannels[ch_idx].data);
          ImPlotSpec spec;
          spec.LineColor = get_trace_color(plot, t);
          spec.LineWeight = 2.0f;
          ImPlot::PlotLine(kChannels[ch_idx].label, y_ptr, FLIGHT_HISTORY_LENGTH, kSampleDtSec, x_min, spec);
        }
        ImPlot::EndPlot();
      }
    }
    ImGui::End();
  }

  // Prune any plot windows closed by the user
  auto new_end = std::remove_if(g_plots.begin(), g_plots.end(),
                                [](const FluidsPlot &p) { return !p.open || p.channels.empty(); });
  if (new_end != g_plots.end()) {
    g_plots.erase(new_end, g_plots.end());
  }

  ImGui::End();
}
