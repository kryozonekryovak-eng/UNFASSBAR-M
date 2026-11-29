/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
/* The panel's workings without a DAW: the window's size kept (closed and opened again, with the project); the
 * section zoom; FADERS and back; the mode keys' pages and the encoders; SELECT for the envelope knobs; COMPARE; a new
 * sound keeps the instrument's settings.        um_ui_test                                                          */
#include "../../src/PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = (int)um_ui::PanelView::W, H = (int)um_ui::PanelView::H;
    (void)H;
    juce::MemoryBlock state;
    {
        UmProcessor proc;
        proc.uiPalette.store(0);
        { UmEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        { UmEditor ed(proc); check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "opened again: the size it was left at (60 %)"); }
        { UmEditor ed(proc); ed.setSize(W / 2, H / 2); }
        proc.getStateInformation(state);
    }
    {
        UmProcessor proc;
        { UmEditor ed(proc); check(std::abs(ed.getWidth() - W / 2) <= 2, "a new instance: the size the last one closed at (50 %)"); }
        proc.setStateInformation(state.getData(), (int)state.getSize());
        UmEditor ed(proc);
        check(std::abs(ed.getWidth() - W / 2) <= 2, "a project loaded: its size (50 %)");
        auto &sh = ed.getShell();
        auto secs = sh.panel.zoomSections();
        check(secs.size() >= 10, "the sections can be zoomed");
        sh.zoom.zoomTo(3);
        check(sh.zoom.zoomedSection() == 3, "a section zoomed");
        sh.zoom.zoomTo(3);
        check(sh.zoom.zoomedSection() == -1, "its name again: back");
        int w0 = ed.getWidth();
        sh.setPalette(true);
        check(ed.getWidth() == w0 && sh.palette.isVisible() && !sh.panel.isVisible(), "FADERS: the fader page in the panel's place, the same size");
        proc.setValue(P_CUTOFF, 33);
        check((int)proc.value(P_CUTOFF) == 33, "the fader page and the panel: one value");
        sh.setPalette(false);
        check(sh.panel.isVisible() && !sh.palette.isVisible(), "PANEL: the panel again");
    }
    {
        UmProcessor proc;
        UmEditor ed(proc);
        auto &sh = ed.getShell();
        sh.openSect(um_ui::S_WAVE);
        check(sh.currentPage() != nullptr && sh.encoderParam(0) == P_OSC(0, OP_WT), "WAVE: the first page, the first encoder the wavetable");
        int before = (int)proc.value(P_OSC(0, OP_WT));
        sh.encoderStep(0, 1, false);
        check((int)proc.value(P_OSC(0, OP_WT)) == before + 1, "the encoder steps the wavetable");
        sh.openSect(um_ui::S_WAVE);
        check(sh.page == 1 && sh.encoderParam(0) == P_OSC(0, OP_ENVAMT), "WAVE again: the next page (the wave envelope)");
        sh.stepPage(1); sh.stepPage(1);
        check(sh.encoderParam(0) == P_OSC(1, OP_WT), "PAGE: on to WAVE 2");
        sh.openSect(um_ui::S_ENV);
        check(sh.pages(um_ui::S_ENV).size() >= 9, "ENV: its pages (VCF, VCA, the wave envelope's, the free envelope's)");
        sh.envSel = 0;
        check(sh.envKnob(0, 0) == P_FE_A && sh.envKnob(1, 3) == P_AE_R, "SELECT vcf/vca: the knobs the ADSRs");
        sh.envSel = 2;
        check(sh.envKnob(0, 0) == P_WE_T1 + 4 && sh.envKnob(1, 3) == P_WE_L1 + 7, "SELECT wave 5-8: times and levels 5..8");
        sh.envSel = 3;
        check(sh.envKnob(1, 1) == P_FR_L1 + 1, "SELECT free: the free envelope's levels");
        float lv = proc.value(P_MIX_O1);
        proc.setValue(P_MIX_O1, 10);
        check(proc.edited(), "an edit: the sound is marked");
        proc.toggleCompare();
        check(std::abs(proc.value(P_MIX_O1) - lv) < 0.5f, "COMPARE: the sound as stored");
        proc.toggleCompare();
        check((int)proc.value(P_MIX_O1) == 10, "COMPARE again: the edit back");
        proc.setValue(P_VOICES, V_16);
        int p0 = proc.getCurrentProgram();
        sh.stepPatch(1);
        check(proc.getCurrentProgram() == p0 + 1, "the next sound");
        check((int)proc.value(P_VOICES) == V_16, "a new sound keeps the 16 voices");
        check(proc.getName() == "UNFASSBAR M", "the plugin's name");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
