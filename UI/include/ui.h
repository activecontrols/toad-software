#pragma once

void render_loop();

// top level panels
#define FSW_AVI_PANEL "FSW / AVI"
#define FLUIDS_PANEL "Fluids"
#define FLUIDS_PLOTS_PANEL "Fluids Plots"
#define GSE_PANEL "GSE"
#define GNC_PANEL "GNC"

void gnc_panel();
void fluids_panel();
void fluids_plots_panel();
void gse_panel();
