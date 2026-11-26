#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace luxx
{
namespace col
{
    const juce::Colour violet  { 0xFF8B5CF6 };
    const juce::Colour bright  { 0xFFB794F6 };
    const juce::Colour magenta { 0xFFD946EF };
    const juce::Colour panel   { 0xFF110E19 };
    const juce::Colour dim     { 0xFF8A82A3 };
    const juce::Colour text    { 0xFFEDE9FB };
}

class LuxxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LuxxLookAndFeel()
    {
        using namespace juce;
        setColour (ComboBox::textColourId, col::text);
        setColour (ComboBox::arrowColourId, col::bright);
        setColour (PopupMenu::backgroundColourId, Colour (0xFF15111F));
        setColour (PopupMenu::textColourId, col::text);
        setColour (PopupMenu::highlightedBackgroundColourId, col::violet.withAlpha (0.55f));
        setColour (PopupMenu::highlightedTextColourId, Colours::white);
        setColour (PopupMenu::headerTextColourId, col::dim);
        setColour (Slider::textBoxTextColourId, col::text);
        setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
        setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour (Slider::textBoxHighlightColourId, col::violet.withAlpha (0.5f));
        setColour (TextButton::textColourOffId, col::text);
        setColour (TextButton::textColourOnId, Colours::white);
        setColour (Label::textColourId, col::text);
    }

    juce::Font getLabelFont (juce::Label&) override { return juce::Font ("Segoe UI", 14.0f, juce::Font::bold); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font ("Segoe UI", 14.0f, juce::Font::plain); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::Font ("Segoe UI", 12.5f, juce::Font::bold); }
    juce::Font getPopupMenuFont() override { return juce::Font ("Segoe UI", 14.5f, juce::Font::plain); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider& s) override
    {
        using namespace juce;
        auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
        const float d = std::min (b.getWidth(), b.getHeight());
        const auto c = b.getCentre();
        const float rad = d * 0.5f, arcR = rad - 3.f;
        const float ang = start + pos * (end - start);
        const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
        const float from = bipolar ? start + 0.5f * (end - start) : start;

        Path track; track.addCentredArc (c.x, c.y, arcR, arcR, 0.f, start, end, true);
        g.setColour (Colour (0xFF241F33));
        g.strokePath (track, PathStrokeType (4.5f, PathStrokeType::curved, PathStrokeType::rounded));

        Path val; val.addCentredArc (c.x, c.y, arcR, arcR, 0.f, std::min (from, ang), std::max (from, ang), true);
        for (int i = 4; i >= 1; --i)   // glow
        {
            g.setColour (col::violet.withAlpha (0.05f * (float) (5 - i)));
            g.strokePath (val, PathStrokeType (4.5f + 3.f * (float) i, PathStrokeType::curved, PathStrokeType::rounded));
        }
        g.setGradientFill (ColourGradient (col::bright, c.x - arcR, c.y, col::magenta, c.x + arcR, c.y, false));
        g.strokePath (val, PathStrokeType (4.5f, PathStrokeType::curved, PathStrokeType::rounded));

        const float bodyR = rad * 0.68f;
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillEllipse (c.x - bodyR - 1.f, c.y - bodyR + 3.f, bodyR * 2.f + 2.f, bodyR * 2.f + 2.f);
        g.setGradientFill (ColourGradient (Colour (0xFF332D47), c.x, c.y - bodyR, Colour (0xFF121018), c.x, c.y + bodyR, false));
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.f, bodyR * 2.f);
        g.setColour (col::violet.withAlpha (0.35f));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.f, bodyR * 2.f, 1.2f);

        const Point<float> dir (std::sin (ang), -std::cos (ang));
        const auto p1 = c + dir * (bodyR * 0.40f), p2 = c + dir * (bodyR * 0.92f);
        g.setColour (col::violet.withAlpha (0.35f));
        g.drawLine ({ p1, p2 }, 6.f);
        g.setColour (Colours::white);
        g.drawLine ({ p1, p2 }, 2.4f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool down, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace juce;
        auto b = Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (0.5f);
        g.setColour (Colour (0xFF171421));
        g.fillRoundedRectangle (b, 7.f);
        g.setColour (col::violet.withAlpha (down || box.hasKeyboardFocus (false) ? 0.9f : 0.35f));
        g.drawRoundedRectangle (b, 7.f, 1.f);
        Path arrow; const float ax = (float) w - 16.f, ay = (float) h * 0.5f;
        arrow.addTriangle (ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
        g.setColour (col::bright);
        g.fillPath (arrow);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& btn, const juce::Colour&, bool over, bool down) override
    {
        using namespace juce;
        auto b = btn.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = btn.getToggleState();
        if (on)
        {
            g.setColour (col::violet.withAlpha (0.18f));
            g.fillRoundedRectangle (b.expanded (1.5f), 8.f);
        }
        Colour base = on ? col::violet.withAlpha (0.85f) : Colour (0xFF1A1725);
        if (over) base = base.brighter (0.12f);
        if (down) base = base.brighter (0.2f);
        g.setColour (base);
        g.fillRoundedRectangle (b, 6.f);
        g.setColour (col::violet.withAlpha (on ? 0.9f : 0.35f));
        g.drawRoundedRectangle (b, 6.f, 1.f);
    }
};
}
