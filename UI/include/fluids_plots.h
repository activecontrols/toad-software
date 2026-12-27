#pragma once

#include "flight_history.h"

void fluids_plots_panel();

// Called when a P&ID sensor readout box is double-clicked on Fluids or GSE tabs.
// overlay_mode (Shift+2x): appends channel to last active docked plot.
// pop_out (Ctrl+2x): appends channel to last active docked plot, undocks it into a floating window,
// and promotes the most recent remaining docked plot to last active.
void fluids_plots_on_readout_double_click(float (*data)[FLIGHT_HISTORY_LENGTH * 2], bool overlay_mode,
                                          bool pop_out = false);
