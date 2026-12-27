/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
/* The player's own sounds: one small file each, in Documents/swtdr34mz/WINDBEUTEL/Presets (they stay through every update). VOLUME and MPE are not part of a sound. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdFolder.h"

namespace userpresets {
inline juce::File folder()
{
    const juce::File now = swtd::folder::of("WINDBEUTEL").getChildFile("Presets");
    return now;
}
inline juce::File file(const juce::String &name) { return folder().getChildFile(name + ".windbeutel"); }
inline juce::StringArray names()
{
    juce::StringArray n; for (auto &f : folder().findChildFiles(juce::File::findFiles, false, "*.windbeutel")) n.add(f.getFileNameWithoutExtension());
    n.sortNatural(); return n;
}
/* returns the name it was kept under, empty if it could not be written; over = this one may be replaced */
inline juce::String save(WindbeutelProcessor &p, juce::String name, const juce::String &over)
{
    name = juce::File::createLegalFileName(name.trim()).trim().substring(0, 24).trimCharactersAtEnd(". ").toUpperCase(); if (name.isEmpty()) return {};
    juce::String n = name; for (int i = 2; n != over && file(n).exists(); i++) n = name + " " + juce::String(i);
    juce::XmlElement x("WINDBEUTEL"); x.setAttribute("format", 1);
    for (int i = 0; i < wbp::NPARAM; i++) if (wbp::ofTheSound(i)) x.setAttribute(wbp::DEF[i].id, (double)p.value(i));
    if (!folder().createDirectory() || !x.writeTo(file(n))) return {};
    p.setUserName(n); return n;
}
inline bool load(WindbeutelProcessor &p, const juce::String &name)
{
    const auto x = juce::parseXML(file(name)); if (x == nullptr || !x->hasTagName("WINDBEUTEL")) return false;
    float w[wbp::NPARAM]{}; for (int i = 0; i < wbp::NPARAM; i++) if (wbp::ofTheSound(i)) { double v = x->getDoubleAttribute(wbp::DEF[i].id, wbp::DEF[i].def); if (!std::isfinite(v)) v = wbp::DEF[i].def; w[i] = juce::jlimit(wbp::DEF[i].lo, wbp::DEF[i].hi, (float)v); }
    p.sound(w);
    p.setUserName(name); return true;
}
}
