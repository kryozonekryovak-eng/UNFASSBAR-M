void Shell::choosePatch(juce::Component *near)
{
    juce::PopupMenu m;

    const int cur = proc.getCurrentProgram();

    m.addItem(1, "INIT SOUND", true, cur == 0);

    auto addBank = [&](juce::PopupMenu &root,
                       int bank,
                       const juce::String &bankName)
    {
        juce::PopupMenu bankMenu;
        juce::StringArray cats;

        for (int i = 1; i < UM_NPRESETS; ++i)
        {
            if (UM_PRESETS[i].bank == bank)
                cats.addIfNotAlreadyThere(UM_PRESETS[i].category);
        }

        for (auto &category : cats)
        {
            juce::PopupMenu categoryMenu;

            for (int i = 1; i < UM_NPRESETS; ++i)
            {
                if (UM_PRESETS[i].bank == bank &&
                    category == UM_PRESETS[i].category)
                {
                    categoryMenu.addItem(
                        i + 1,
                        programNumber(i) + "  " + UM_PRESETS[i].name,
                        true,
                        i == cur
                    );
                }
            }

            bankMenu.addSubMenu(category, categoryMenu);
        }

        root.addSubMenu(bankName, bankMenu);
    };

    addBank(m, UM_BANK_KRYOZONE, "BANK 1 — KRYOZONE");
    addBank(m, UM_BANK_GUTTER_TO_GLORY, "BANK 2 — GUTTER TO GLORY");

    if (!proc.userPresets.empty())
    {
        juce::PopupMenu userMenu;

        for (int i = 0; i < (int)proc.userPresets.size(); ++i)
        {
            userMenu.addItem(
                UM_NPRESETS + i + 1,
                programNumber(UM_NPRESETS + i) + "  " +
                    proc.userPresets[(size_t)i].name,
                true,
                UM_NPRESETS + i == cur
            );
        }

        m.addSubMenu("USER PRESETS", userMenu);
    }

    juce::Component::SafePointer<Shell> self(this);

    m.showMenuAsync(
        juce::PopupMenu::Options().withTargetComponent(near),
        [self](int result)
        {
            if (self == nullptr || result <= 0)
                return;

            self->proc.setCurrentProgram(result - 1);
            self->lastTouched = -1;
        }
    );
}
