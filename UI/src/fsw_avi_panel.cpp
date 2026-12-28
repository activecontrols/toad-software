#include "flight_data.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "stdio.h"
#include "ui.h"
#include "ui_components.h"

char concat_msg_buf[1024];

void fsw_avi_panel() {
  ImGui::Begin(FSW_AVI_PANEL);

  ImGui::PushFont(NULL, 24);
  ImGui::SeparatorText("Serial Monitor");
  ImGui::PopFont();

  // // render port selections
  // FlightDataState.fv_serial.render();

  // ImGui::SameLine();
  // // render port refresh button
  // render_port_refresh_button();

  // FlightDataState.rtk_serial.render();

  ImGui::Dummy(ImVec2(0, 25));

  ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue;
  static char inputBuffer[128] = ""; // buffer for text input
  bool should_send = false;

  if (ImGui::InputTextWithHint("##serial_input", "enter serial command", inputBuffer, IM_ARRAYSIZE(inputBuffer),
                               flags)) {
    should_send = true;
  }

  bool text_box_active = ImGui::IsItemActive(); // TODO - this was global
  ImGui::SameLine();
  if (rounded_button("Send", ImVec2(175, 0), IM_COL32(33, 112, 69, 255))) {
    should_send = true;
  }

  if (should_send) {
    ImGui::ActivateItemByID(ImGui::GetID("##serial_input"));
  }

  if (should_send) {
    write_serial_to_fv(inputBuffer);
    printf("You entered: %s\n", inputBuffer);

    inputBuffer[0] = '\0';
  }

  if (!text_box_active && ImGui::IsKeyPressed(ImGuiKey_K)) {
    write_serial_to_fv("k");
    printf("You entered: %s\n", "k");
  }

  ImGui::InputTextMultiline("##serial_output", concat_msg_buf, IM_ARRAYSIZE(concat_msg_buf), ImVec2(800, 100),
                            ImGuiInputTextFlags_ReadOnly);

  // autoscroll code - // TODO - only enable if autoscroll enabled
  ImGuiContext &g = *GImGui;
  const char *child_window_name = NULL;
  ImFormatStringToTempBuffer(&child_window_name, NULL, "%s/%s_%08X", g.CurrentWindow->Name, "##serial_output",
                             ImGui::GetID("##serial_output"));
  ImGuiWindow *child_window = ImGui::FindWindowByName(child_window_name);
  ImGui::SetScrollY(child_window, child_window->ScrollMax.y);

  ImGui::End();
}