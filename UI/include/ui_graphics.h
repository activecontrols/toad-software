#pragma once
#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "pid_diagram.h"

// P&ID Graphics
void DrawValve(ImVec2 center, char orientation, const char *label, ImVec2 label_center, bool open, bool hovered);
void DrawBallValve(ImVec2 center, char orientation, const char *label, ImVec2 label_center, bool open, bool hovered);
void DrawThrottleValve(ImVec2 center, char orientation, const char *label, ImVec2 label_center, bool open, bool hovered,
                       float angle);
void DrawInteractiveManualValve(ImVec2 center, char orientation, const char *label, ImVec2 label_center, bool open,
                                bool hovered);
void DrawNeedleValve(ImVec2 center, char orientation, const char *label, ImVec2 label_center, bool open, bool hovered);
void DrawQDValve(ImVec2 center, char orientation, const char *label, ImVec2 label_center, bool connected, bool hovered);
void DrawReg(ImVec2 center, const char *label);
void DrawCheckValve(ImVec2 center, char orientation);
void DrawManualValve(ImVec2 center, const char *label);
void DrawQD(ImVec2 center, char orientation, const char *label);
void DrawManifold(ImVec2 center, const char *label);
void DrawBoostPump(ImVec2 center, const char *label, bool active);
void DrawOrifice(ImVec2 center, char orientation, const char *label);
void DrawTank(ImVec2 center, const char *label, ImColor col, float fillLevel);
void DrawLargeNozzle(ImVec2 center);
void DrawSmallNozzle(ImVec2 center, char orientation);
void DrawIgniter(ImVec2 center);
void DrawReadout(ImVec2 center, ImVec2 attach_point, const char *name, const char *unit, float reading,
                 char attach_direction, ImU32 text_col = IM_COL32(0, 255, 0, 255),
                 ImU32 unit_col = IM_COL32(200, 200, 200, 255));

bool MouseInValveHitbox(ImVec2 center, char orientation);
bool MouseInReadoutHitbox(ImVec2 center);

void BeginPIDTransform(ImDrawList *dl, ImVec2 origin, float scale);
void EndPIDTransform(ImDrawList *dl);
