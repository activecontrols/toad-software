#pragma once

void render_loop();

// top level panels
#define FSW_AVI_PANEL "FSW / AVI"
#define FLUIDS_PANEL "Fluids"
#define FLUIDS_PLOTS_PANEL "Fluids Plots"
#define GSE_PANEL "GSE"
#define AUTOSEQ_PANEL "Autoseq"
#define GNC_PANEL "GNC"

void gnc_panel();
void fluids_panel();
void fluids_plots_panel();
void gse_panel();
void autoseq_panel();
void draw_global_autoseq_bar();
bool begin_dockable_panel(const char *name, bool right_pane = false);
