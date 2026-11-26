#include "PluginEditor.h"

using namespace juce;
using namespace luxx;

//==============================================================================
PitchView::PitchView (LuxxetuneAudioProcessor& p) : proc (p)
{
    detHist.assign (N, -1.f);
    outHist.assign (N, -1.f);
    startTimerHz (60);
}

String PitchView::noteString (float midi)
{
    const int n = jmax (0, (int) std::lround (midi));
    return String (noteName (n % 12)) + String (n / 12 - 1);
}

void PitchView::timerCallback()
{
    const float d = proc.visDet.load(), t = proc.visTgt.load(), o = proc.visOut.load();
    detHist.erase (detHist.begin()); detHist.push_back (d);
    outHist.erase (outHist.begin()); outHist.push_back (o);
    if (d >= 0.f) { heldDet = d; heldTgt = t; unvoicedTicks = 0; }
    else ++unvoicedTicks;
    const float want = d >= 0.f ? d : centre;
    centre += (want - centre) * 0.05f;
    pulse += 0.05f;
    repaint();
}

void PitchView::paint (Graphics& g)
{
    auto full = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (Colour (0xFF171322), 0.f, 0.f, Colour (0xFF0D0B14), 0.f, full.getBottom(), false));
    g.fillRoundedRectangle (full, 14.f);
    g.setColour (col::violet.withAlpha (0.28f));
    g.drawRoundedRectangle (full.reduced (0.5f), 14.f, 1.f);

    const bool voiced = unvoicedTicks < 20 && heldDet >= 0.f;
    auto area = full;
    auto top = area.removeFromTop (96.f).reduced (22.f, 12.f);

    auto drawLabel = [&g] (const String& s, Rectangle<float> r, Justification j = Justification::centredLeft)
    {
        Font f ("Segoe UI", 11.f, Font::bold); f.setExtraKerningFactor (0.18f);
        g.setFont (f); g.setColour (col::dim); g.drawText (s, r.toNearestInt(), j, false);
    };
    auto drawBig = [&g] (const String& s, Rectangle<float> r, Colour c)
    {
        Font f ("Segoe UI", 44.f, Font::bold); g.setFont (f);
        for (int i = 3; i >= 1; --i) { g.setColour (c.withAlpha (0.05f * (float) (4 - i))); g.drawText (s, r.expanded ((float) i * 1.5f).toNearestInt(), Justification::centredLeft, false); }
        g.setColour (c); g.drawText (s, r.toNearestInt(), Justification::centredLeft, false);
    };

    // --- detected block
    auto b1 = top.removeFromLeft (210.f);
    drawLabel ("DETECTED NOTE", b1.removeFromTop (14.f));
    String detSub = "--";
    if (voiced)
    {
        const float cents = (heldDet - std::round (heldDet)) * 100.f;
        const float hz = proc.apvts.getRawParameterValue ("refA")->load() * std::pow (2.f, (heldDet - 69.f) / 12.f);
        detSub = String (cents >= 0 ? "+" : "") + String (cents, 0) + " ct   " + String (hz, 1) + " Hz";
    }
    drawBig (voiced ? noteString (heldDet) : "--", b1.removeFromTop (46.f), voiced ? col::text : col::dim);
    g.setFont (Font ("Segoe UI", 12.f, Font::plain)); g.setColour (col::dim);
    g.drawText (detSub, b1.toNearestInt(), Justification::centredLeft, false);

    // --- target block
    auto b2 = top.removeFromLeft (210.f);
    drawLabel ("TARGET NOTE", b2.removeFromTop (14.f));
    drawBig (voiced && heldTgt >= 0.f ? noteString (heldTgt) : "--", b2.removeFromTop (46.f), voiced ? col::bright : col::dim);
    if (voiced && heldTgt >= 0.f)
    {
        const float hz = proc.apvts.getRawParameterValue ("refA")->load() * std::pow (2.f, (heldTgt - 69.f) / 12.f);
        g.setFont (Font ("Segoe UI", 12.f, Font::plain)); g.setColour (col::dim);
        g.drawText (String (hz, 1) + " Hz", b2.toNearestInt(), Justification::centredLeft, false);
    }

    // --- deviation meter
    top.removeFromLeft (20.f);
    drawLabel ("PITCH DEVIATION", top.removeFromTop (14.f), Justification::centred);
    {
        auto m = top.removeFromTop (46.f).reduced (6.f, 0.f);
        const float cy = m.getCentreY();
        Rectangle<float> track (m.getX(), cy - 5.f, m.getWidth(), 10.f);
        g.setColour (Colour (0xFF1B1727)); g.fillRoundedRectangle (track, 5.f);
        g.setColour (col::violet.withAlpha (0.3f)); g.drawRoundedRectangle (track, 5.f, 1.f);
        for (int i = -4; i <= 4; ++i)
        {
            const float tx = track.getCentreX() + (float) i * track.getWidth() / 8.f;
            g.setColour (col::dim.withAlpha (i == 0 ? 0.9f : 0.4f));
            g.drawLine (tx, cy - (i == 0 ? 14.f : 9.f), tx, cy - 7.f, 1.f);
        }
        float dev = 0.f;
        if (voiced && heldTgt >= 0.f) dev = jlimit (-50.f, 50.f, (heldDet - heldTgt) * 100.f);
        const float nx = track.getCentreX() + dev / 50.f * (track.getWidth() * 0.5f);
        const float inTune = 1.f - std::abs (dev) / 50.f;
        const Colour nc = col::magenta.interpolatedWith (col::bright, inTune);
        if (voiced)
        {
            for (int i = 4; i >= 1; --i) { g.setColour (nc.withAlpha (0.06f * (float) (5 - i))); g.fillEllipse (nx - 6.f - (float) i * 3.f, cy - 6.f - (float) i * 3.f, 12.f + (float) i * 6.f, 12.f + (float) i * 6.f); }
            g.setColour (nc); g.fillEllipse (nx - 6.f, cy - 6.f, 12.f, 12.f);
            g.setColour (Colours::white); g.fillEllipse (nx - 2.5f, cy - 2.5f, 5.f, 5.f);
        }
        g.setFont (Font ("Segoe UI", 12.f, Font::plain)); g.setColour (col::dim);
        g.drawText (voiced ? String (dev >= 0 ? "+" : "") + String (dev, 0) + " ct" : "--", top.toNearestInt(), Justification::centred, false);
    }

    // --- pitch graph
    auto gArea = area.reduced (14.f, 0.f).withTrimmedBottom (14.f);
    auto labelCol = gArea.removeFromLeft (44.f);
    auto plot = gArea;
    g.setColour (Colour (0xFF0B0910)); g.fillRoundedRectangle (plot, 8.f);

    const auto mask = proc.getCurrentMask();
    const float viewLo = centre - 9.f, span = 18.f;
    auto mapY = [&] (float m) { return plot.getBottom() - (m - viewLo) / span * plot.getHeight(); };

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (plot.toNearestInt());
        for (int k = (int) std::floor (viewLo) - 1; k <= (int) std::ceil (viewLo + span) + 1; ++k)
        {
            const int pc = ((k % 12) + 12) % 12;
            const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            if (black) { g.setColour (Colours::white.withAlpha (0.025f)); g.fillRect (plot.getX(), mapY ((float) k + 0.5f), plot.getWidth(), mapY ((float) k - 0.5f) - mapY ((float) k + 0.5f)); }
            const float y = mapY ((float) k);
            g.setColour (mask[(size_t) pc] ? col::violet.withAlpha (0.24f) : Colours::white.withAlpha (0.04f));
            g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        }
        if (voiced && heldTgt >= 0.f)
        {
            const float y = mapY (heldTgt), hh = plot.getHeight() / span;
            g.setGradientFill (ColourGradient (col::violet.withAlpha (0.0f), 0.f, y - hh * 0.5f, col::violet.withAlpha (0.22f), 0.f, y, false));
            g.fillRect (plot.getX(), y - hh * 0.5f, plot.getWidth(), hh * 0.5f);
            g.setGradientFill (ColourGradient (col::violet.withAlpha (0.22f), 0.f, y, col::violet.withAlpha (0.0f), 0.f, y + hh * 0.5f, false));
            g.fillRect (plot.getX(), y, plot.getWidth(), hh * 0.5f);
            g.setColour (col::bright.withAlpha (0.6f)); g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        }

        auto buildPath = [&] (const std::vector<float>& h)
        {
            Path p; bool open = false;
            for (int i = 0; i < N; ++i)
            {
                if (h[(size_t) i] < 0.f) { open = false; continue; }
                const float x = plot.getX() + plot.getWidth() * (float) i / (float) (N - 1), y = mapY (h[(size_t) i]);
                if (! open) { p.startNewSubPath (x, y); open = true; } else p.lineTo (x, y);
            }
            return p;
        };
        const auto dp = buildPath (detHist), op = buildPath (outHist);
        g.setGradientFill (ColourGradient (Colour (0x009A93B8), plot.getX(), 0.f, Colour (0xAA9A93B8), plot.getRight(), 0.f, false));
        g.strokePath (dp, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
        const float widths[3] = { 9.f, 5.f, 2.2f }, alphas[3] = { 0.10f, 0.22f, 1.f };
        for (int i = 0; i < 3; ++i)
        {
            g.setGradientFill (ColourGradient (col::magenta.withAlpha (0.f), plot.getX(), 0.f, col::bright.withAlpha (alphas[i]), plot.getRight(), 0.f, false));
            g.strokePath (op, PathStrokeType (widths[i], PathStrokeType::curved, PathStrokeType::rounded));
        }
        if (outHist.back() >= 0.f)
        {
            const float hx = plot.getRight() - 2.f, hy = mapY (outHist.back()), r = 5.f + 1.5f * std::sin (pulse * 6.f);
            for (int i = 3; i >= 1; --i) { g.setColour (col::bright.withAlpha (0.08f * (float) (4 - i))); g.fillEllipse (hx - r - (float) i * 4.f, hy - r - (float) i * 4.f, (r + (float) i * 4.f) * 2.f, (r + (float) i * 4.f) * 2.f); }
            g.setColour (Colours::white); g.fillEllipse (hx - 3.f, hy - 3.f, 6.f, 6.f);
        }
    }

    // note labels
    g.setFont (Font ("Segoe UI", 11.f, Font::plain));
    for (int k = (int) std::floor (viewLo); k <= (int) std::ceil (viewLo + span); ++k)
    {
        const int pc = ((k % 12) + 12) % 12;
        const float y = mapY ((float) k);
        if (y < plot.getY() + 6.f || y > plot.getBottom() - 6.f || k < 0) continue;
        g.setColour (mask[(size_t) pc] ? col::bright.withAlpha (0.9f) : col::dim.withAlpha (0.35f));
        g.drawText (String (noteName (pc)) + String (k / 12 - 1), Rectangle<float> (labelCol.getX(), y - 8.f, labelCol.getWidth() - 6.f, 16.f).toNearestInt(), Justification::centredRight, false);
    }
}

//==============================================================================
LuxxetuneAudioProcessorEditor::LuxxetuneAudioProcessorEditor (LuxxetuneAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), view (p)
{
    setLookAndFeel (&laf);
    setSize (960, 640);
    addAndMakeVisible (view);

    auto& pt = luxx::presetTable();
    for (size_t i = 0; i < pt.size(); ++i) presetBox.addItem (pt[i].name, (int) i + 1);
    presetBox.setSelectedItemIndex (jlimit (0, (int) pt.size() - 1, proc.getPresetIndex()), dontSendNotification);
    presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    auto step = [this] (int d)
    {
        const int n = presetBox.getNumItems();
        presetBox.setSelectedItemIndex ((presetBox.getSelectedItemIndex() + d + n) % n, sendNotificationSync);
    };
    prevBtn.onClick = [step] { step (-1); };
    nextBtn.onClick = [step] { step (1); };
    settingsBtn.onClick = [this] { showSettings(); };
    addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn); addAndMakeVisible (settingsBtn);

    keyBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleBox.addItemList ({ "Chromatic", "Major", "Minor", "Custom" }, 1);
    modeBox.addItemList ({ "Natural", "Robotic" }, 1);
    for (auto* c : { &keyBox, &scaleBox, &modeBox }) addAndMakeVisible (c);
    comboAtt.push_back (std::make_unique<CA> (proc.apvts, "key", keyBox));
    comboAtt.push_back (std::make_unique<CA> (proc.apvts, "scale", scaleBox));
    comboAtt.push_back (std::make_unique<CA> (proc.apvts, "mode", modeBox));

    midiBtn.setClickingTogglesState (true);
    addAndMakeVisible (midiBtn);
    buttonAtt.push_back (std::make_unique<BA> (proc.apvts, "midi", midiBtn));

    struct K { Slider* s; const char* id; bool bi; };
    for (auto k : { K { &speed, "speed", false }, K { &humanize, "humanize", false }, K { &strength, "strength", false },
                    K { &formant, "formant", true }, K { &mix, "mix", false }, K { &inGain, "inGain", true }, K { &outGain, "outGain", true } })
    {
        setupKnob (*k.s, k.bi);
        addAndMakeVisible (*k.s);
        sliderAtt.push_back (std::make_unique<SA> (proc.apvts, k.id, *k.s));
    }

    for (size_t i = 0; i < 12; ++i)
    {
        noteBtn[i].setButtonText (noteName ((int) i));
        noteBtn[i].setClickingTogglesState (true);
        addChildComponent (noteBtn[i]);
        buttonAtt.push_back (std::make_unique<BA> (proc.apvts, "note" + String ((int) i), noteBtn[i]));
    }
    startTimerHz (20);
    timerCallback();
}

LuxxetuneAudioProcessorEditor::~LuxxetuneAudioProcessorEditor() { setLookAndFeel (nullptr); }

void LuxxetuneAudioProcessorEditor::setupKnob (Slider& s, bool bipolar)
{
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setRotaryParameters (degreesToRadians (225.f), degreesToRadians (495.f), true);
    s.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 22);
    s.setVelocityBasedMode (false);
    s.getProperties().set ("bipolar", bipolar);
    s.setPopupDisplayEnabled (false, false, nullptr);
}

void LuxxetuneAudioProcessorEditor::timerCallback()
{
    const bool custom = (int) proc.apvts.getRawParameterValue ("scale")->load() == luxx::Custom;
    if (custom != notesVisible)
    {
        notesVisible = custom;
        for (auto& b : noteBtn) b.setVisible (custom);
    }
}

void LuxxetuneAudioProcessorEditor::showSettings()
{
    PopupMenu menu, ref;
    const float cur = proc.apvts.getRawParameterValue ("refA")->load();
    const float vals[] = { 430.f, 432.f, 435.f, 438.f, 440.f, 442.f, 444.f, 446.f };
    for (int i = 0; i < 8; ++i) ref.addItem (100 + i, String (vals[i], 0) + " Hz", true, std::abs (cur - vals[i]) < 0.05f);
    menu.addSectionHeader ("SETTINGS");
    menu.addSubMenu ("Reference pitch (A4)", ref);
    menu.addSeparator();
    menu.addItem (1, "About LUXXETUNE");

    Component::SafePointer<LuxxetuneAudioProcessorEditor> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (settingsBtn), [safe, vals] (int r)
    {
        if (safe == nullptr || r == 0) return;
        if (r >= 100 && r < 108)
        {
            if (auto* prm = safe->proc.apvts.getParameter ("refA")) prm->setValueNotifyingHost (prm->convertTo0to1 (vals[r - 100]));
        }
        else if (r == 1)
            AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "LUXXETUNE v1.0.0",
                "Real-time vocal pitch correction.\nPlugin latency: about 22 ms (reported to the host for automatic compensation).\n\n"
                "Retune Speed: 100 = instant, 0 = very slow.\nHumanize keeps natural vibrato and micro-movement.\n"
                "MIDI TARGET: send held MIDI notes to the plugin to sing exactly those notes.");
    });
}

void LuxxetuneAudioProcessorEditor::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (Colour (0xFF0C0A12), 0.f, 0.f, Colour (0xFF07060B), 0.f, b.getBottom(), false));
    g.fillAll();
    g.setGradientFill (ColourGradient (col::violet.withAlpha (0.20f), b.getCentreX(), 0.f, col::violet.withAlpha (0.f), b.getCentreX(), 340.f, true));
    g.fillRect (0, 0, getWidth(), 360);

    // logo
    Font lf ("Segoe UI", 32.f, Font::bold); lf.setExtraKerningFactor (0.16f);
    g.setFont (lf);
    const float wLux = lf.getStringWidthFloat ("LUXXE");
    const Rectangle<int> r1 (28, 14, (int) wLux + 8, 44);
    for (int i = 4; i >= 1; --i) { g.setColour (col::violet.withAlpha (0.05f)); g.drawText ("LUXXE", r1.expanded (i, i), Justification::centredLeft, false); }
    g.setGradientFill (ColourGradient (Colours::white, 28.f, 20.f, col::bright, 28.f + wLux, 50.f, false));
    g.drawText ("LUXXE", r1, Justification::centredLeft, false);
    Font lf2 ("Segoe UI", 32.f, Font::plain); lf2.setExtraKerningFactor (0.16f);
    g.setFont (lf2); g.setColour (col::violet);
    g.drawText ("TUNE", Rectangle<int> (r1.getRight() - 4, 14, 140, 44), Justification::centredLeft, false);
    Font sub ("Segoe UI", 10.f, Font::bold); sub.setExtraKerningFactor (0.35f);
    g.setFont (sub); g.setColour (col::dim);
    g.drawText ("VOCAL PITCH CORRECTION", Rectangle<int> (31, 56, 260, 14), Justification::centredLeft, false);

    g.setGradientFill (ColourGradient (col::violet.withAlpha (0.f), 0.f, 74.f, col::violet.withAlpha (0.55f), b.getCentreX(), 74.f, false));
    g.fillRect (0, 73, getWidth() / 2, 1);
    g.setGradientFill (ColourGradient (col::violet.withAlpha (0.55f), b.getCentreX(), 74.f, col::violet.withAlpha (0.f), b.getRight(), 74.f, false));
    g.fillRect (getWidth() / 2, 73, getWidth() / 2, 1);

    // bottom panel
    auto panel = Rectangle<float> (24.f, 424.f, 912.f, 192.f);
    g.setColour (col::panel); g.fillRoundedRectangle (panel, 14.f);
    g.setColour (col::violet.withAlpha (0.22f)); g.drawRoundedRectangle (panel.reduced (0.5f), 14.f, 1.f);
    g.setColour (col::violet.withAlpha (0.15f));
    g.fillRect (246, 440, 1, 160); g.fillRect (782, 440, 1, 160);

    Font lab ("Segoe UI", 11.f, Font::bold); lab.setExtraKerningFactor (0.18f);
    g.setFont (lab); g.setColour (col::dim);
    for (auto& l : labels) g.drawText (l.first, l.second, Justification::centred, false);
}

void LuxxetuneAudioProcessorEditor::resized()
{
    prevBtn.setBounds (380, 24, 30, 28);
    presetBox.setBounds (414, 24, 220, 28);
    nextBtn.setBounds (638, 24, 30, 28);
    settingsBtn.setBounds (826, 24, 110, 28);
    view.setBounds (24, 80, 912, 330);

    // custom-scale note buttons overlay the bottom of the graph
    const int plotX = 24 + 14 + 44 + 8, plotW = 912 - 28 - 44 - 16;
    const int bw = (plotW - 11 * 4) / 12;
    for (int i = 0; i < 12; ++i) noteBtn[(size_t) i].setBounds (plotX + i * (bw + 4), 410 - 14 - 28, bw, 24);

    labels.clear();
    keyBox.setBounds (44, 454, 88, 28);   labels.push_back ({ "KEY", { 44, 436, 88, 14 } });
    scaleBox.setBounds (142, 454, 92, 28); labels.push_back ({ "SCALE", { 142, 436, 92, 14 } });
    modeBox.setBounds (44, 512, 190, 28);  labels.push_back ({ "MODE", { 44, 494, 190, 14 } });
    midiBtn.setBounds (44, 558, 190, 30);

    const char* names[] = { "RETUNE SPEED", "HUMANIZE", "STRENGTH", "FORMANT", "DRY / WET" };
    Slider* knobs[] = { &speed, &humanize, &strength, &formant, &mix };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 256 + i * 104;
        labels.push_back ({ names[i], { x, 436, 104, 14 } });
        knobs[i]->setBounds (x, 454, 104, 148);
    }
    labels.push_back ({ "INPUT", { 796, 436, 70, 14 } });
    labels.push_back ({ "OUTPUT", { 866, 436, 70, 14 } });
    inGain.setBounds (796, 462, 70, 120);
    outGain.setBounds (866, 462, 70, 120);
}
