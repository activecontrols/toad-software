#include "autoseq_protocol.h"
#include "flight_data.h"
#include "flight_history.h"
#include "imgui.h"
#include "implot.h"
#include "pid_diagram.h"
#include "ui.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

namespace {

struct ValveChoice {
  uint8_t bit;
  std::string label;
};

struct EditorSnapshot {
  std::vector<autoseq_step_t> steps;
  std::vector<autoseq_redline_t> redlines;
};

static std::vector<ValveChoice> g_valve_choices;
static std::vector<autoseq_step_t> g_steps;
static std::vector<autoseq_redline_t> g_redlines;
static std::vector<uint8_t> g_selected_rows;
static int g_sel_anchor = -1;
static std::vector<autoseq_step_t> g_step_clipboard;
static std::vector<EditorSnapshot> g_undo_stack;
static std::vector<EditorSnapshot> g_redo_stack;
static EditorSnapshot g_last_committed;
static uint16_t g_last_flashed_crc = 0;
static bool g_initialized = false;
static char g_seq_filename[128] = "sequences/static_fire.seq";
static char g_io_status[128] = "";

bool snapshot_equals_current(const EditorSnapshot &s) {
  if (s.steps.size() != g_steps.size() || s.redlines.size() != g_redlines.size()) {
    return false;
  }
  if (!g_steps.empty() && memcmp(s.steps.data(), g_steps.data(), g_steps.size() * sizeof(autoseq_step_t)) != 0) {
    return false;
  }
  if (!g_redlines.empty() &&
      memcmp(s.redlines.data(), g_redlines.data(), g_redlines.size() * sizeof(autoseq_redline_t)) != 0) {
    return false;
  }
  return true;
}

void commit_undo_if_changed() {
  if (ImGui::IsAnyItemActive() || snapshot_equals_current(g_last_committed)) {
    return;
  }
  g_undo_stack.push_back(g_last_committed);
  if (g_undo_stack.size() > 64) {
    g_undo_stack.erase(g_undo_stack.begin());
  }
  g_redo_stack.clear();
  g_last_committed = {g_steps, g_redlines};
}

void clear_step_selection() {
  g_selected_rows.clear();
  g_sel_anchor = -1;
}

void sync_step_selection() {
  if (g_selected_rows.size() != g_steps.size()) {
    g_selected_rows.resize(g_steps.size(), 0u);
  }
  if (g_sel_anchor >= (int)g_steps.size()) {
    g_sel_anchor = (int)g_steps.size() - 1;
  }
}

void undo_editor() {
  if (g_undo_stack.empty()) {
    return;
  }
  g_redo_stack.push_back({g_steps, g_redlines});
  EditorSnapshot prev = g_undo_stack.back();
  g_undo_stack.pop_back();
  g_steps = std::move(prev.steps);
  g_redlines = std::move(prev.redlines);
  g_last_committed = {g_steps, g_redlines};
  clear_step_selection();
  sync_step_selection();
}

void redo_editor() {
  if (g_redo_stack.empty()) {
    return;
  }
  g_undo_stack.push_back({g_steps, g_redlines});
  EditorSnapshot next = g_redo_stack.back();
  g_redo_stack.pop_back();
  g_steps = std::move(next.steps);
  g_redlines = std::move(next.redlines);
  g_last_committed = {g_steps, g_redlines};
  clear_step_selection();
  sync_step_selection();
}

int count_selected_steps() {
  int n = 0;
  for (uint8_t sel : g_selected_rows) {
    if (sel) {
      n++;
    }
  }
  return n;
}

void copy_selected_steps() {
  sync_step_selection();
  g_step_clipboard.clear();
  std::string clip_txt;
  char line[96];
  for (size_t i = 0; i < g_steps.size(); i++) {
    if (g_selected_rows[i]) {
      const autoseq_step_t &s = g_steps[i];
      g_step_clipboard.push_back(s);
      snprintf(line, sizeof(line), "S,%u,%u,%u,%u,%.3f\n", s.t_ms, s.opcode, s.target, s.param_u8, s.val1);
      clip_txt += line;
    }
  }
  if (!clip_txt.empty()) {
    ImGui::SetClipboardText(clip_txt.c_str());
  }
}

void insert_steps_after_selection(const std::vector<autoseq_step_t> &src) {
  if (src.empty()) {
    return;
  }
  sync_step_selection();
  int room = AUTOSEQ_MAX_STEPS - (int)g_steps.size();
  if (room <= 0) {
    return;
  }
  int insert_pos = (int)g_steps.size();
  for (int i = (int)g_selected_rows.size() - 1; i >= 0; i--) {
    if (g_selected_rows[i]) {
      insert_pos = i + 1;
      break;
    }
  }
  int n_paste = std::min((int)src.size(), room);
  g_steps.insert(g_steps.begin() + insert_pos, src.begin(), src.begin() + n_paste);
  g_selected_rows.assign(g_steps.size(), 0u);
  for (int k = 0; k < n_paste; k++) {
    g_selected_rows[insert_pos + k] = 1u;
  }
  g_sel_anchor = insert_pos;
}

void paste_copied_steps() { insert_steps_after_selection(g_step_clipboard); }

void duplicate_selected_steps() {
  sync_step_selection();
  std::vector<autoseq_step_t> dup;
  for (size_t i = 0; i < g_steps.size(); i++) {
    if (g_selected_rows[i]) {
      dup.push_back(g_steps[i]);
    }
  }
  insert_steps_after_selection(dup);
}

void delete_selected_steps() {
  sync_step_selection();
  for (int i = (int)g_steps.size() - 1; i >= 0; i--) {
    if (g_selected_rows[i]) {
      g_steps.erase(g_steps.begin() + i);
      g_selected_rows.erase(g_selected_rows.begin() + i);
    }
  }
  g_sel_anchor = -1;
}

const char *throttle_label(int idx) {
  if (idx >= 0 && idx < 2 && pid_diagram.throttle_valves[idx].name != nullptr) {
    return pid_diagram.throttle_valves[idx].name;
  }
  return idx == 0 ? "THROTTLE_0" : "THROTTLE_1";
}

void ensure_valve_choices() {
  if (!g_valve_choices.empty()) {
    return;
  }
  for (int i = 0; i < NUM_SV_BV_VALVES; i++) {
    const char *n = pid_diagram.valves[i].name ? pid_diagram.valves[i].name : "VALVE";
    g_valve_choices.push_back({(uint8_t)i, n});
  }
  for (int i = 0; i < NUM_GSE_VALVES; i++) {
    const char *n = gse_diagram.valves[i].name ? gse_diagram.valves[i].name : "GSE_VALVE";
    std::string lbl = std::string("GSE ") + n;
    g_valve_choices.push_back({(uint8_t)(18 + i), lbl});
  }
}

int find_valve_choice_idx(uint8_t bit) {
  for (int i = 0; i < (int)g_valve_choices.size(); i++) {
    if (g_valve_choices[i].bit == bit) {
      return i;
    }
  }
  return 0;
}

const char *valve_label_by_bit(uint8_t bit) {
  int idx = find_valve_choice_idx(bit);
  return g_valve_choices.empty() ? "VALVE" : g_valve_choices[idx].label.c_str();
}

uint16_t compute_editor_crc() {
  if (g_steps.empty()) {
    return 0;
  }
  std::vector<autoseq_step_t> sorted = g_steps;
  std::stable_sort(sorted.begin(), sorted.end(),
                   [](const autoseq_step_t &a, const autoseq_step_t &b) { return a.t_ms < b.t_ms; });
  std::vector<uint8_t> payload(sorted.size() * sizeof(autoseq_step_t) +
                               g_redlines.size() * sizeof(autoseq_redline_t));
  size_t off = 0;
  memcpy(payload.data() + off, sorted.data(), sorted.size() * sizeof(autoseq_step_t));
  off += sorted.size() * sizeof(autoseq_step_t);
  if (!g_redlines.empty()) {
    memcpy(payload.data() + off, g_redlines.data(), g_redlines.size() * sizeof(autoseq_redline_t));
  }
  return autoseq_crc16(payload.data(), payload.size());
}

autoseq_step_t make_valve_step(float t_s, uint8_t bit, bool open) {
  autoseq_step_t s = {};
  s.t_ms = (uint32_t)(t_s * 1000.0f + 0.5f);
  s.opcode = SEQ_OP_SET_VALVE;
  s.target = bit;
  s.param_u8 = open ? 1u : 0u;
  return s;
}

bool save_seq_file(const char *path) {
  FILE *f = fopen(path, "w");
  if (!f) {
    return false;
  }
  fprintf(f, "# TOAD Autosequence (.seq)\n");
  fprintf(f, "# S,t_ms,opcode,target,param_u8,val1\n");
  for (const auto &s : g_steps) {
    fprintf(f, "S,%u,%u,%u,%u,%.3f\n", s.t_ms, s.opcode, s.target, s.param_u8, s.val1);
  }
  fprintf(f, "# R,channel_idx,op,persist_ms,limit\n");
  for (const auto &r : g_redlines) {
    fprintf(f, "R,%u,%u,%u,%.3f\n", r.channel_idx, r.op, r.persist_ms, r.limit);
  }
  fclose(f);
  return true;
}

bool load_seq_file(const char *path) {
  FILE *f = fopen(path, "r");
  if (!f) {
    return false;
  }
  std::vector<autoseq_step_t> steps;
  std::vector<autoseq_redline_t> redlines;
  char line[256];
  while (fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') {
      continue;
    }
    if (line[0] == 'S' && line[1] == ',') {
      unsigned t_ms, op, tgt, p8;
      float v1;
      if (sscanf(line + 2, "%u,%u,%u,%u,%f", &t_ms, &op, &tgt, &p8, &v1) == 5 &&
          op <= SEQ_OP_CHECK_COND && steps.size() < AUTOSEQ_MAX_STEPS) {
        autoseq_step_t s = {};
        s.t_ms = t_ms;
        s.opcode = (uint8_t)op;
        s.target = (uint8_t)tgt;
        s.param_u8 = (uint8_t)p8;
        s.val1 = v1;
        steps.push_back(s);
      }
    } else if (line[0] == 'R' && line[1] == ',') {
      unsigned ch, op, per;
      float lim;
      if (sscanf(line + 2, "%u,%u,%u,%f", &ch, &op, &per, &lim) == 4 && redlines.size() < AUTOSEQ_MAX_REDLINES) {
        autoseq_redline_t r = {};
        r.channel_idx = (uint8_t)ch;
        r.op = (uint8_t)op;
        r.persist_ms = (uint16_t)per;
        r.limit = lim;
        redlines.push_back(r);
      }
    }
  }
  fclose(f);
  g_steps = steps;
  g_redlines = redlines;
  clear_step_selection();
  return true;
}

const char *state_name(uint8_t s) {
  switch (s) {
  case SEQ_IDLE:
    return "IDLE";
  case SEQ_LOADED:
    return "LOADED";
  case SEQ_ARMED:
    return "ARMED";
  case SEQ_RUNNING:
    return "RUNNING";
  case SEQ_COMPLETE:
    return "COMPLETE";
  case SEQ_ABORTING:
    return "ABORTING";
  case SEQ_ABORTED:
    return "ABORTED";
  default:
    return "UNKNOWN";
  }
}

const char *abort_reason_name(uint8_t r) {
  switch (r) {
  case ABORT_OPERATOR:
    return "OPERATOR";
  case ABORT_CHECK_FAIL:
    return "CHECK FAIL";
  case ABORT_REDLINE:
    return "REDLINE";
  default:
    return "";
  }
}

// --- Live Sequence Channel Timeline Plot (Right Half of Autoseq Tab) ---
struct TimelineChannel {
  int kind; // 0 = valve (key=bit), 1 = spark, 2 = throttle (key=0/1)
  uint8_t key;
  std::string label;
};

void draw_sequence_timeline(const autoseq_status_t &st) {
  std::vector<autoseq_step_t> sorted = g_steps;
  std::stable_sort(sorted.begin(), sorted.end(),
                   [](const autoseq_step_t &a, const autoseq_step_t &b) { return a.t_ms < b.t_ms; });

  // Discover unique active channels in order of first appearance
  std::vector<TimelineChannel> chans;
  auto add_chan = [&](int kind, uint8_t key, const char *lbl) {
    for (const auto &c : chans) {
      if (c.kind == kind && c.key == key) {
        return;
      }
    }
    chans.push_back({kind, key, lbl});
  };

  double t_max = 1.0;
  for (const auto &s : sorted) {
    double t_end = (double)s.t_ms * 1e-3;
    if (t_end > t_max) {
      t_max = t_end;
    }
    if (s.opcode == SEQ_OP_SET_VALVE) {
      add_chan(0, s.target, valve_label_by_bit(s.target));
    } else if (s.opcode == SEQ_OP_SET_SPARK) {
      add_chan(1, 0, "SPARK (IGN)");
    } else if (s.opcode == SEQ_OP_SET_THROTTLE && s.target < 2) {
      add_chan(2, s.target, throttle_label(s.target));
    }
  }
  double plot_t_end = t_max + std::max(0.5, t_max * 0.10);

  if (chans.empty()) {
    ImGui::TextDisabled("Add valve, throttle, or spark steps on the left to preview the sequence timeline.");
    return;
  }

  // Top-to-bottom lane order (channel 0 at top)
  const int n_lanes = (int)chans.size();
  const double lane_pitch = 1.45;
  std::vector<double> tick_pos(n_lanes);
  std::vector<const char *> tick_lbl(n_lanes);
  for (int i = 0; i < n_lanes; i++) {
    int lane = (n_lanes - 1) - i;
    tick_pos[i] = lane * lane_pitch + 0.5;
    tick_lbl[i] = chans[i].label.c_str();
  }

  const double y_lo = -0.35;
  const double y_hi = (n_lanes - 1) * lane_pitch + 1.35;

  if (ImPlot::BeginPlot("##AutoseqTimeline", ImVec2(-1, -1), ImPlotFlags_NoLegend)) {
    ImPlot::SetupAxis(ImAxis_X1, "Sequence Time T+ (s)");
    ImPlot::SetupAxis(ImAxis_Y1, nullptr, ImPlotAxisFlags_NoGridLines);
    ImPlot::SetupAxisLimits(ImAxis_X1, -0.05 * plot_t_end, plot_t_end, ImPlotCond_Always);
    ImPlot::SetupAxisLimits(ImAxis_Y1, y_lo, y_hi, ImPlotCond_Always);
    ImPlot::SetupAxisTicks(ImAxis_Y1, tick_pos.data(), n_lanes, tick_lbl.data(), false);

    // Draw each channel's 0..1 step waveform in its own lane
    for (int i = 0; i < n_lanes; i++) {
      const TimelineChannel &c = chans[i];
      double base_y = ((n_lanes - 1) - i) * lane_pitch;

      std::vector<double> xs;
      std::vector<double> ys;
      std::vector<double> y0;
      double cur_val = 0.0;
      xs.push_back(0.0);
      ys.push_back(base_y);
      y0.push_back(base_y);

      for (const auto &s : sorted) {
        double t = (double)s.t_ms * 1e-3;
        bool matched = false;
        double next_val = cur_val;
        if (c.kind == 0 && s.opcode == SEQ_OP_SET_VALVE && s.target == c.key) {
          next_val = (s.param_u8 > 0) ? 1.0 : 0.0;
          matched = true;
        } else if (c.kind == 1 && s.opcode == SEQ_OP_SET_SPARK) {
          next_val = (s.param_u8 > 0) ? 1.0 : 0.0;
          matched = true;
        } else if (c.kind == 2 && s.opcode == SEQ_OP_SET_THROTTLE && s.target == c.key) {
          next_val = std::clamp((double)s.val1 / 100.0, 0.0, 1.0);
          matched = true;
        }
        if (matched) {
          xs.push_back(t);
          ys.push_back(base_y + cur_val);
          y0.push_back(base_y);
          xs.push_back(t);
          ys.push_back(base_y + next_val);
          y0.push_back(base_y);
          cur_val = next_val;
        }
      }

      xs.push_back(plot_t_end);
      ys.push_back(base_y + cur_val);
      y0.push_back(base_y);

      ImVec4 chan_col = ImPlot::GetColormapColor(i);
      ImPlotSpec fill_spec;
      fill_spec.FillColor = chan_col;
      fill_spec.FillAlpha = 0.28f;
      ImPlot::PlotShaded(c.label.c_str(), xs.data(), ys.data(), y0.data(), (int)xs.size(), fill_spec);

      ImPlotSpec line_spec;
      line_spec.LineColor = chan_col;
      line_spec.LineWeight = 2.0f;
      ImPlot::PlotLine(c.label.c_str(), xs.data(), ys.data(), (int)xs.size(), line_spec);
    }

    // Draw subtle vertical markers for CHECK_COND gates
    ImPlot::PushPlotClipRect();
    ImDrawList *pdl = ImPlot::GetPlotDrawList();
    for (const auto &s : sorted) {
      if (s.opcode == SEQ_OP_CHECK_COND) {
        double t = (double)s.t_ms * 1e-3;
        ImVec2 p_top = ImPlot::PlotToPixels(t, y_hi);
        ImVec2 p_bot = ImPlot::PlotToPixels(t, y_lo);
        ImU32 col = IM_COL32(255, 200, 60, 140);
        pdl->AddLine(p_top, p_bot, col, 1.2f);
        pdl->AddText(ImVec2(p_top.x + 3.0f, p_top.y + 4.0f), col, "CHK");
      }
    }

    // Live red vertical dashed sweep line when RUNNING (or frozen at abort/complete T+)
    if (st.state == SEQ_RUNNING || st.state == SEQ_ABORTING || st.state == SEQ_ABORTED || st.state == SEQ_COMPLETE) {
      double t_cur = (double)st.seq_elapsed_s;
      ImVec2 p_top = ImPlot::PlotToPixels(t_cur, y_hi);
      ImVec2 p_bot = ImPlot::PlotToPixels(t_cur, y_lo);
      const float dash = 8.0f;
      const float gap = 5.0f;
      ImU32 red_col = IM_COL32(255, 45, 45, 255);
      for (float y = p_top.y; y < p_bot.y; y += dash + gap) {
        float y2 = std::min(y + dash, p_bot.y);
        pdl->AddLine(ImVec2(p_top.x, y), ImVec2(p_top.x, y2), red_col, 2.5f);
      }
      char t_lbl[32];
      snprintf(t_lbl, sizeof(t_lbl), "T+%.2fs", t_cur);
      pdl->AddText(ImVec2(p_top.x + 5.0f, p_top.y + 18.0f), red_col, t_lbl);
    }
    // Thin vertical hover cursor across all lanes for quick timestamp inspection
    if (ImPlot::IsPlotHovered()) {
      ImPlotPoint mouse = ImPlot::GetPlotMousePos();
      ImVec2 p_top = ImPlot::PlotToPixels(mouse.x, y_hi);
      ImVec2 p_bot = ImPlot::PlotToPixels(mouse.x, y_lo);
      pdl->AddLine(p_top, p_bot, IM_COL32(225, 225, 225, 175), 1.0f);
      char m_lbl[32];
      snprintf(m_lbl, sizeof(m_lbl), "T+%.2fs", mouse.x);
      pdl->AddText(ImVec2(p_top.x + 5.0f, p_top.y + 4.0f), IM_COL32(240, 240, 240, 235), m_lbl);
    }
    ImPlot::PopPlotClipRect();

    ImPlot::EndPlot();
  }
}

} // namespace

void draw_global_autoseq_bar() {
  const autoseq_status_t &st = get_autoseq_status();

  ImVec4 badge_col(0.55f, 0.55f, 0.55f, 1.0f);
  if (st.state == SEQ_LOADED) badge_col = ImVec4(0.30f, 0.75f, 1.0f, 1.0f);
  else if (st.state == SEQ_ARMED) badge_col = ImVec4(1.00f, 0.75f, 0.15f, 1.0f);
  else if (st.state == SEQ_RUNNING) badge_col = ImVec4(0.20f, 1.00f, 0.45f, 1.0f);
  else if (st.state == SEQ_COMPLETE) badge_col = ImVec4(0.30f, 0.85f, 0.60f, 1.0f);
  else if (st.state == SEQ_ABORTING || st.state == SEQ_ABORTED) badge_col = ImVec4(1.00f, 0.25f, 0.25f, 1.0f);

  ImGui::AlignTextToFramePadding();
  ImGui::TextDisabled("AUTOSEQ:");
  ImGui::SameLine();
  ImGui::TextColored(badge_col, "%s", state_name(st.state));

  if (st.state == SEQ_RUNNING) {
    ImGui::SameLine();
    ImGui::Text("| T+%.2fs  (Step %u/%u)  [MANUAL LOCKED]", st.seq_elapsed_s,
                (unsigned)st.current_step + 1u, (unsigned)st.num_steps);
  } else if (st.state == SEQ_ABORTING) {
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "| ABORTING (%s) +%.2fs  [PURGING -> DEPRESS]",
                       abort_reason_name(st.abort_reason), st.abort_elapsed_s);
  } else if (st.state == SEQ_ABORTED) {
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "| ABORTED (%s #%u) - SAFE STATE",
                       abort_reason_name(st.abort_reason), (unsigned)st.abort_trigger_idx + 1u);
  } else if (st.state == SEQ_ARMED) {
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "| CRC 0x%04X READY", (unsigned)st.loaded_seq_crc);
  }

  // Always-armed 1-click ABORT button pinned to right edge of top bar
  float btn_w = 130.0f;
  float right_x = ImGui::GetWindowWidth() - btn_w - 14.0f;
  if (right_x > ImGui::GetCursorPosX() + 10.0f) {
    ImGui::SameLine(right_x);
  } else {
    ImGui::SameLine();
  }
  ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.78f, 0.10f, 0.10f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.18f, 0.18f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.60f, 0.05f, 0.05f, 1.0f));
  if (ImGui::Button("ABORT", ImVec2(btn_w, 0.0f))) {
    send_autoseq_ctrl(SEQ_CMD_ABORT, 0);
  }
  ImGui::PopStyleColor(3);
  ImGui::Separator();
}

void autoseq_panel() {
  ensure_valve_choices();
  if (!g_initialized) {
    load_seq_file(g_seq_filename);
    g_last_committed = {g_steps, g_redlines};
    g_initialized = true;
  }

  begin_dockable_panel(AUTOSEQ_PANEL);

  const autoseq_status_t &st = get_autoseq_status();
  bool locked = is_autoseq_locked();
  uint16_t editor_crc = compute_editor_crc();
  bool verified = (editor_crc != 0 && st.loaded_seq_crc == editor_crc && st.state != SEQ_IDLE);

  // --- Top Control Bar: .seq File I/O | Flash -> ARM -> RUN -> Reset ---
  ImGui::SetNextItemWidth(200.0f);
  ImGui::InputText("##SeqFile", g_seq_filename, sizeof(g_seq_filename));
  ImGui::SameLine();
  if (ImGui::Button("Save")) {
    snprintf(g_io_status, sizeof(g_io_status), save_seq_file(g_seq_filename) ? "Saved" : "Save failed");
  }
  ImGui::SameLine();
  ImGui::BeginDisabled(locked);
  if (ImGui::Button("Load")) {
    snprintf(g_io_status, sizeof(g_io_status), load_seq_file(g_seq_filename) ? "Loaded" : "Load failed");
  }
  ImGui::SameLine();
  if (ImGui::Button("Clear")) {
    g_steps.clear();
    g_redlines.clear();
    clear_step_selection();
    g_io_status[0] = '\0';
  }
  ImGui::EndDisabled();

  ImGui::SameLine();
  ImGui::TextDisabled("|");
  ImGui::SameLine();

  // Flash / Upload button
  ImGui::BeginDisabled(locked || g_steps.empty());
  if (ImGui::Button("Flash to Vehicle")) {
    std::stable_sort(g_steps.begin(), g_steps.end(),
                     [](const autoseq_step_t &a, const autoseq_step_t &b) { return a.t_ms < b.t_ms; });
    clear_step_selection();
    send_autoseq_upload(g_steps.data(), (int)g_steps.size(), g_redlines.data(), (int)g_redlines.size(),
                        &g_last_flashed_crc);
  }
  ImGui::EndDisabled();

  ImGui::SameLine();
  if (verified) {
    ImGui::TextColored(ImVec4(0.25f, 1.0f, 0.5f, 1.0f), "Verified (0x%04X)", (unsigned)editor_crc);
  } else if (g_last_flashed_crc != 0) {
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "Unflashed Edits");
  } else {
    ImGui::TextDisabled("Not Flashed");
  }

  ImGui::SameLine();
  ImGui::TextDisabled("|");
  ImGui::SameLine();

  // ARM / Disarm
  if (st.state == SEQ_ARMED) {
    if (ImGui::Button("Disarm")) {
      send_autoseq_ctrl(SEQ_CMD_DISARM, editor_crc);
    }
  } else {
    ImGui::BeginDisabled(!verified || locked);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.45f, 0.05f, 1.0f));
    if (ImGui::Button("ARM")) {
      send_autoseq_ctrl(SEQ_CMD_ARM, editor_crc);
    }
    ImGui::PopStyleColor();
    ImGui::EndDisabled();
  }

  // RUN
  ImGui::SameLine();
  ImGui::BeginDisabled(st.state != SEQ_ARMED || !verified);
  ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.58f, 0.22f, 1.0f));
  if (ImGui::Button("RUN")) {
    send_autoseq_ctrl(SEQ_CMD_START, editor_crc);
  }
  ImGui::PopStyleColor();
  ImGui::EndDisabled();

  // Reset
  ImGui::SameLine();
  ImGui::BeginDisabled(locked || st.state == SEQ_IDLE || st.state == SEQ_LOADED);
  if (ImGui::Button("Reset")) {
    send_autoseq_ctrl(SEQ_CMD_RESET, 0);
  }
  ImGui::EndDisabled();

  if (g_io_status[0] != '\0') {
    ImGui::SameLine();
    ImGui::TextDisabled("%s", g_io_status);
  }

  ImGui::Separator();

  // --- Split View: Left Half = Table Editor | Right Half = Live Channel Timeline ---
  ImVec2 avail = ImGui::GetContentRegionAvail();
  float left_w = std::max(440.0f, avail.x * 0.52f);

  ImGui::BeginChild("AutoseqLeftEditor", ImVec2(left_w, 0.0f), ImGuiChildFlags_Borders);
  {
    ImGui::BeginDisabled(locked);

    // Steps Header
    sync_step_selection();
    int n_sel = count_selected_steps();
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsAnyItemActive() &&
        !ImGui::GetIO().WantTextInput) {
      bool ctrl = ImGui::IsKeyDown(ImGuiMod_Ctrl);
      bool shift = ImGui::IsKeyDown(ImGuiMod_Shift);
      if (ctrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) {
        snprintf(g_io_status, sizeof(g_io_status), save_seq_file(g_seq_filename) ? "Saved" : "Save failed");
      } else if (!locked) {
        if (ctrl && ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
          if (shift) {
            redo_editor();
          } else {
            undo_editor();
          }
          n_sel = count_selected_steps();
        } else if (ctrl && ImGui::IsKeyPressed(ImGuiKey_Y, false)) {
          redo_editor();
          n_sel = count_selected_steps();
        } else if (ctrl && ImGui::IsKeyPressed(ImGuiKey_C, false) && n_sel > 0) {
          copy_selected_steps();
        } else if (ctrl && ImGui::IsKeyPressed(ImGuiKey_X, false) && n_sel > 0) {
          copy_selected_steps();
          delete_selected_steps();
          n_sel = 0;
        } else if (ctrl && ImGui::IsKeyPressed(ImGuiKey_V, false) && !g_step_clipboard.empty()) {
          paste_copied_steps();
          n_sel = count_selected_steps();
        } else if (ctrl && ImGui::IsKeyPressed(ImGuiKey_D, false) && n_sel > 0) {
          duplicate_selected_steps();
          n_sel = count_selected_steps();
        } else if (ctrl && ImGui::IsKeyPressed(ImGuiKey_A, false) && !g_steps.empty()) {
          g_selected_rows.assign(g_steps.size(), 1u);
          g_sel_anchor = 0;
          n_sel = (int)g_steps.size();
        } else if ((ImGui::IsKeyPressed(ImGuiKey_Delete, false) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false)) &&
                   n_sel > 0) {
          delete_selected_steps();
          n_sel = 0;
        } else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && n_sel > 0) {
          clear_step_selection();
          sync_step_selection();
          n_sel = 0;
        }
      }
    }

    ImGui::Text("T+ Sequence Steps (%d/%d)", (int)g_steps.size(), AUTOSEQ_MAX_STEPS);
    ImGui::SameLine();
    if (ImGui::SmallButton("+ Add Step") && (int)g_steps.size() < AUTOSEQ_MAX_STEPS) {
      float next_t = g_steps.empty() ? 0.0f : (float)g_steps.back().t_ms * 1e-3f + 0.5f;
      uint8_t default_bit = g_valve_choices.empty() ? 0u : g_valve_choices[0].bit;
      g_steps.push_back(make_valve_step(next_t, default_bit, true));
      g_selected_rows.push_back(0u);
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Sort by T+")) {
      std::stable_sort(g_steps.begin(), g_steps.end(),
                       [](const autoseq_step_t &a, const autoseq_step_t &b) { return a.t_ms < b.t_ms; });
      clear_step_selection();
      sync_step_selection();
      n_sel = 0;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(n_sel == 0);
    if (ImGui::SmallButton("Copy")) {
      copy_selected_steps();
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
      ImGui::SetTooltip("Copy selected rows (Ctrl+C)\nClick / Shift+Click / Ctrl+Click # to select");
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(g_step_clipboard.empty() || (int)g_steps.size() >= AUTOSEQ_MAX_STEPS);
    if (ImGui::SmallButton("Paste")) {
      paste_copied_steps();
      n_sel = count_selected_steps();
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
      ImGui::SetTooltip("Paste %d copied row(s) after selection (Ctrl+V)", (int)g_step_clipboard.size());
    }

    static const char *kOpNames[] = {"VALVE", "THROTTLE", "SPARK", "CHECK"};
    static const char *kCmpNames[] = {">=", "<="};

    float steps_h = std::max(180.0f, avail.y * 0.62f);
    ImGuiTableFlags tflags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                             ImGuiTableFlags_SizingStretchProp;
    if (ImGui::BeginTable("SeqStepsTable", 6, tflags, ImVec2(0.0f, steps_h))) {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 32.0f);
      ImGui::TableSetupColumn("T+ (s)", ImGuiTableColumnFlags_WidthFixed, 64.0f);
      ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 108.0f);
      ImGui::TableSetupColumn("Target / Sensor", ImGuiTableColumnFlags_WidthStretch, 0.95f);
      ImGui::TableSetupColumn("Value / Op", ImGuiTableColumnFlags_WidthStretch, 1.15f);
      ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 22.0f);
      ImGui::TableHeadersRow();

      int remove_idx = -1;
      for (int i = 0; i < (int)g_steps.size(); i++) {
        autoseq_step_t &s = g_steps[i];
        bool is_sel = (g_selected_rows[i] != 0u);
        ImGui::PushID(i);
        ImGui::TableNextRow();

        if (st.state == SEQ_RUNNING && i == (int)st.current_step) {
          ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, IM_COL32(30, 120, 50, 130));
        } else if ((st.state == SEQ_ABORTING || st.state == SEQ_ABORTED) &&
                   st.abort_reason == ABORT_CHECK_FAIL && i == (int)st.abort_trigger_idx) {
          ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, IM_COL32(160, 30, 30, 150));
        } else if (is_sel) {
          ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, IM_COL32(45, 95, 165, 95));
        }

        // Col 0: # (Click / Shift+Click / Ctrl+Click to select rows for Copy/Paste)
        ImGui::TableSetColumnIndex(0);
        char row_lbl[16];
        snprintf(row_lbl, sizeof(row_lbl), "%d##sel", i + 1);
        if (ImGui::Selectable(row_lbl, is_sel, ImGuiSelectableFlags_None)) {
          const ImGuiIO &io = ImGui::GetIO();
          if (io.KeyShift && g_sel_anchor >= 0 && g_sel_anchor < (int)g_steps.size()) {
            if (!io.KeyCtrl) {
              std::fill(g_selected_rows.begin(), g_selected_rows.end(), 0u);
            }
            int lo = std::min(g_sel_anchor, i);
            int hi = std::max(g_sel_anchor, i);
            for (int r = lo; r <= hi; r++) {
              g_selected_rows[r] = 1u;
            }
          } else if (io.KeyCtrl) {
            g_selected_rows[i] = is_sel ? 0u : 1u;
            g_sel_anchor = i;
          } else {
            bool was_sole = is_sel && (n_sel == 1);
            std::fill(g_selected_rows.begin(), g_selected_rows.end(), 0u);
            if (!was_sole) {
              g_selected_rows[i] = 1u;
              g_sel_anchor = i;
            } else {
              g_sel_anchor = -1;
            }
          }
          n_sel = count_selected_steps();
        }
        if (ImGui::IsItemHovered()) {
          ImGui::SetTooltip("Click / Shift+Click / Ctrl+Click to select rows");
        }

        // Col 1: T+ (s)
        ImGui::TableSetColumnIndex(1);
        float t_s = (float)s.t_ms * 1e-3f;
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::DragFloat("##t", &t_s, 0.05f, 0.0f, 3600.0f, "%.2f")) {
          s.t_ms = (uint32_t)(std::max(0.0f, t_s) * 1000.0f + 0.5f);
        }

        // Col 2: Opcode
        ImGui::TableSetColumnIndex(2);
        int op = std::clamp((int)s.opcode, 0, 3);
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::Combo("##op", &op, kOpNames, 4)) {
          s.opcode = (uint8_t)op;
          if (op == SEQ_OP_SET_THROTTLE) {
            s.target = 0u;
            s.param_u8 = 0u;
            s.val1 = 100.0f;
          } else if (op == SEQ_OP_SET_VALVE) {
            s.target = g_valve_choices.empty() ? 0u : g_valve_choices[0].bit;
            s.param_u8 = 1u;
            s.val1 = 0.0f;
          } else if (op == SEQ_OP_SET_SPARK) {
            s.target = 0u;
            s.param_u8 = 1u;
            s.val1 = 0.0f;
          } else {
            s.target = 0u;
            s.param_u8 = 0u;
            s.val1 = 100.0f;
          }
        }

        // Col 3: Target / Sensor
        ImGui::TableSetColumnIndex(3);
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (s.opcode == SEQ_OP_SET_VALVE) {
          int v_idx = find_valve_choice_idx(s.target);
          if (ImGui::BeginCombo("##v", g_valve_choices[v_idx].label.c_str())) {
            for (int v = 0; v < (int)g_valve_choices.size(); v++) {
              if (ImGui::Selectable(g_valve_choices[v].label.c_str(), v == v_idx)) {
                s.target = g_valve_choices[v].bit;
              }
            }
            ImGui::EndCombo();
          }
        } else if (s.opcode == SEQ_OP_SET_THROTTLE) {
          int th = std::clamp((int)s.target, 0, 1);
          const char *th_names[2] = {throttle_label(0), throttle_label(1)};
          if (ImGui::Combo("##th", &th, th_names, 2)) {
            s.target = (uint8_t)th;
          }
        } else if (s.opcode == SEQ_OP_SET_SPARK) {
          ImGui::TextDisabled("DART Spark");
        } else {
          int ch = std::clamp((int)s.target, 0, std::max(0, NUM_FH_CHANNELS - 1));
          const char *cur_lbl = (NUM_FH_CHANNELS > 0) ? FlightHistoryChannels[ch].name : "-";
          if (ImGui::BeginCombo("##ch", cur_lbl)) {
            for (int c = 0; c < NUM_FH_CHANNELS; c++) {
              if (ImGui::Selectable(FlightHistoryChannels[c].name, c == ch)) {
                s.target = (uint8_t)c;
              }
            }
            ImGui::EndCombo();
          }
        }

        // Col 4: Value / Op
        ImGui::TableSetColumnIndex(4);
        if (s.opcode == SEQ_OP_SET_VALVE) {
          bool is_open = (s.param_u8 > 0);
          ImGui::PushStyleColor(ImGuiCol_Button,
                                is_open ? ImVec4(0.14f, 0.56f, 0.24f, 1.0f) : ImVec4(0.68f, 0.16f, 0.16f, 1.0f));
          ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                                is_open ? ImVec4(0.20f, 0.70f, 0.30f, 1.0f) : ImVec4(0.84f, 0.22f, 0.22f, 1.0f));
          ImGui::PushStyleColor(ImGuiCol_ButtonActive,
                                is_open ? ImVec4(0.10f, 0.44f, 0.18f, 1.0f) : ImVec4(0.52f, 0.11f, 0.11f, 1.0f));
          if (ImGui::Button(is_open ? "OPEN" : "CLOSE", ImVec2(-FLT_MIN, 0.0f))) {
            s.param_u8 = is_open ? 0u : 1u;
          }
          ImGui::PopStyleColor(3);
        } else if (s.opcode == SEQ_OP_SET_SPARK) {
          bool is_on = (s.param_u8 > 0);
          if (ImGui::Button(is_on ? "ON" : "OFF", ImVec2(-FLT_MIN, 0.0f))) {
            s.param_u8 = is_on ? 0u : 1u;
          }
        } else if (s.opcode == SEQ_OP_SET_THROTTLE) {
          ImGui::SetNextItemWidth(-FLT_MIN);
          ImGui::DragFloat("##tpct", &s.val1, 1.0f, 0.0f, 100.0f, "%.0f%%");
        } else {
          int cmp = std::clamp((int)s.param_u8, 0, 1);
          ImGui::SetNextItemWidth(56.0f);
          if (ImGui::Combo("##cmp", &cmp, kCmpNames, 2)) {
            s.param_u8 = (uint8_t)cmp;
          }
          ImGui::SameLine();
          ImGui::SetNextItemWidth(-FLT_MIN);
          ImGui::DragFloat("##thr", &s.val1, 1.0f, -1000.0f, 10000.0f, "%.1f");
        }

        // Col 5: Delete
        ImGui::TableSetColumnIndex(5);
        if (ImGui::SmallButton("x")) {
          remove_idx = i;
        }

        ImGui::PopID();
      }
      if (remove_idx >= 0) {
        g_steps.erase(g_steps.begin() + remove_idx);
        if (remove_idx < (int)g_selected_rows.size()) {
          g_selected_rows.erase(g_selected_rows.begin() + remove_idx);
        }
        if (g_sel_anchor == remove_idx) {
          g_sel_anchor = -1;
        } else if (g_sel_anchor > remove_idx) {
          g_sel_anchor--;
        }
      }
      ImGui::EndTable();
    }

    ImGui::Spacing();

    // Global Redlines Section
    ImGui::Text("Global Redlines (%d/%d) -> Auto-Abort", (int)g_redlines.size(), AUTOSEQ_MAX_REDLINES);
    ImGui::SameLine();
    if (ImGui::SmallButton("+ Add Redline") && (int)g_redlines.size() < AUTOSEQ_MAX_REDLINES) {
      autoseq_redline_t r = {};
      r.channel_idx = 0u;
      r.op = 0u;
      r.persist_ms = 50u;
      r.limit = 500.0f;
      g_redlines.push_back(r);
    }

    if (ImGui::BeginTable("SeqRedlinesTable", 5, tflags, ImVec2(0.0f, 0.0f))) {
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableSetupColumn("Sensor", ImGuiTableColumnFlags_WidthStretch, 1.4f);
      ImGui::TableSetupColumn("Op", ImGuiTableColumnFlags_WidthFixed, 56.0f);
      ImGui::TableSetupColumn("Limit", ImGuiTableColumnFlags_WidthFixed, 76.0f);
      ImGui::TableSetupColumn("Persist", ImGuiTableColumnFlags_WidthFixed, 68.0f);
      ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 22.0f);
      ImGui::TableHeadersRow();

      int rm_rl = -1;
      for (int i = 0; i < (int)g_redlines.size(); i++) {
        autoseq_redline_t &r = g_redlines[i];
        ImGui::PushID(1000 + i);
        ImGui::TableNextRow();

        if ((st.state == SEQ_ABORTING || st.state == SEQ_ABORTED) && st.abort_reason == ABORT_REDLINE &&
            i == (int)st.abort_trigger_idx) {
          ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, IM_COL32(160, 30, 30, 150));
        }

        ImGui::TableSetColumnIndex(0);
        int ch = std::clamp((int)r.channel_idx, 0, std::max(0, NUM_FH_CHANNELS - 1));
        const char *cur_lbl = (NUM_FH_CHANNELS > 0) ? FlightHistoryChannels[ch].name : "-";
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::BeginCombo("##rch", cur_lbl)) {
          for (int c = 0; c < NUM_FH_CHANNELS; c++) {
            if (ImGui::Selectable(FlightHistoryChannels[c].name, c == ch)) {
              r.channel_idx = (uint8_t)c;
            }
          }
          ImGui::EndCombo();
        }

        ImGui::TableSetColumnIndex(1);
        int op = std::clamp((int)r.op, 0, 1);
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::Combo("##rop", &op, kCmpNames, 2)) {
          r.op = (uint8_t)op;
        }

        ImGui::TableSetColumnIndex(2);
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::DragFloat("##rlim", &r.limit, 1.0f, -1000.0f, 10000.0f, "%.1f");

        ImGui::TableSetColumnIndex(3);
        int per = (int)r.persist_ms;
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::DragInt("##rper", &per, 10, 0, 10000, "%dms")) {
          r.persist_ms = (uint16_t)std::clamp(per, 0, 10000);
        }

        ImGui::TableSetColumnIndex(4);
        if (ImGui::SmallButton("x")) {
          rm_rl = i;
        }

        ImGui::PopID();
      }
      if (rm_rl >= 0) {
        g_redlines.erase(g_redlines.begin() + rm_rl);
      }
      ImGui::EndTable();
    }

    ImGui::EndDisabled();
  }
  ImGui::EndChild();
  commit_undo_if_changed();

  ImGui::SameLine();

  ImGui::BeginChild("AutoseqRightTimeline", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
  {
    ImGui::Text("Sequence Channel Timeline (0 = Inactive, 1 = Active)");
    ImGui::Separator();
    draw_sequence_timeline(st);
  }
  ImGui::EndChild();

  ImGui::End();
}
