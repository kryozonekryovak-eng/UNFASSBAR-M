/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (UNFASSBAR M) */
/* The panel as a picture (for the README, the website, checking the look without a DAW):
 *   um_render out.png [sound] [scale] [view: panel, faders] [a section to zoom, or a mode key's page: osc, wave, env, ...] */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "panel.png";
    int preset = argc > 2 ? juce::String(argv[2]).getIntValue() : 1;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    bool faders = argc > 4 && juce::String(argv[4]) == "faders";
    juce::String extra = argc > 5 ? juce::String(argv[5]) : juce::String();
    {
        UmProcessor proc;
        proc.setCurrentProgram(preset);
        proc.uiPalette.store(faders ? 1 : 0);
        UmEditor ed(proc);
        auto &shell = ed.getShell();
        shell.setTransform({});
        shell.panel.renderFaceNow(juce::jlimit(1.0f, 2.5f, std::ceil(scale * 2.0f) / 2.0f));
        const char *keys[] = { "", "arp", "lfo", "env", "osc", "wave", "mix", "vcf", "vca" };
        bool page = false;
        for (int k = 1; k < um_ui::NSECT; k++) if (extra == keys[k]) { shell.openSect((um_ui::Sect)k); page = true; }
        if (extra.isNotEmpty() && !page) {
            auto secs = shell.panel.zoomSections();
            auto area = shell.panel.sectionArea(extra);
            for (int i = 0; i < (int)secs.size(); i++)
                if (secs[(size_t)i].area == area) shell.zoom.zoomTo(i);   /* (not on screen: at once) */
        }
        shell.panel.tick();
        shell.palette.tick();
        auto img = shell.createComponentSnapshot(shell.getLocalBounds(), true, scale);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
        f.deleteFile();
        juce::FileOutputStream os(f);
        juce::PNGImageFormat png;
        if (!png.writeImageToStream(img, os)) { std::cerr << "could not write " << out << "\n"; return 1; }
        std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
    }
    return 0;
}
