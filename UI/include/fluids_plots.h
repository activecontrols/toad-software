#pragma once

#include "flight_history.h"

void fluids_plots_panel();

// Called when a P&ID sensor readout box is double-clicked on Fluids or GSE tabs.
// 2x: new docked plot | Shift+2x: overlay on last docked plot | Ctrl+2x: pop out single sensor |
// Ctrl+Shift+2x: overlay on last docked plot & pop out into a standalone window.
void fluids_plots_on_readout_double_click(float (*data)[FLIGHT_HISTORY_LENGTH * 2], bool overlay_mode,
                                          bool pop_out = false);
