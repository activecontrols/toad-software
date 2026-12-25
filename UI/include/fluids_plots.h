#pragma once

#include "flight_history.h"

void fluids_plots_panel();

// Called when a P&ID sensor readout box is double-clicked on Fluids or GSE tabs.
// If overlay_mode is true (e.g. Shift+double-click), appends the channel to the last active plot.
void fluids_plots_on_readout_double_click(float (*data)[FLIGHT_HISTORY_LENGTH * 2], bool overlay_mode);
