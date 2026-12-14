#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
namespace band {
using namespace juce;
inline const Colour bg{0xff0e1118}, panel{0xff181e29}, line{0xff303949},
    ink{0xfff0f3f9}, dim{0xffa8b7cc}, mint{0xff7ce7c7}, violet{0xffb5a2ff},
    amber{0xfff9c781}, red{0xffff8490};
inline Font font(float size, bool bold = false) {
  return Font(FontOptions(size, bold ? Font::bold : Font::plain));
}
struct StyleSheet : LookAndFeel_V4 {
  StyleSheet() {
    setColour(Label::textColourId, ink);
    setColour(TextButton::buttonColourId, line);
    setColour(TextButton::buttonOnColourId, mint);
    setColour(TextButton::textColourOffId, ink);
    setColour(TextButton::textColourOnId, bg);
    setColour(ComboBox::backgroundColourId, line);
    setColour(ComboBox::outlineColourId, line);
    setColour(ComboBox::textColourId, ink);
    setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour(Slider::trackColourId, mint);
    setColour(Slider::thumbColourId, ink);
    setColour(Slider::backgroundColourId, line);
    setColour(Slider::textBoxTextColourId, ink);
    setColour(TextEditor::backgroundColourId, line);
    setColour(TextEditor::textColourId, ink);
    setColour(TextEditor::outlineColourId, line);
    setColour(PopupMenu::backgroundColourId, panel);
    setColour(PopupMenu::textColourId, ink);
    setColour(PopupMenu::highlightedBackgroundColourId, line);
  }
  Font getTextButtonFont(TextButton &, int h) override {
    return font(h < 31 ? 13 : 15, true);
  }
  void drawButtonBackground(Graphics &g, Button &b, const Colour &c, bool over,
                            bool down) override {
    g.setColour(c.withMultipliedBrightness(down ? .8f : over ? 1.2f : 1));
    g.fillRoundedRectangle(b.getLocalBounds().toFloat(), 7);
    if (b.hasKeyboardFocus(false)) {
      g.setColour(amber);
      g.drawRoundedRectangle(b.getLocalBounds().toFloat().reduced(1), 7, 1.5);
    }
  }
  void drawRotarySlider(Graphics &g, int x, int y, int w, int h, float pos,
                        float lo, float hi, Slider &s) override {
    auto b =
        Rectangle<float>(float(x), float(y), float(w), float(h)).reduced(10);
    auto c = b.getCentre();
    float r = std::min(b.getWidth(), b.getHeight()) * .5f;
    auto arc = [&](float a, Colour col) {
      Path p;
      p.addCentredArc(c.x, c.y, r, r, 0, lo, a, true);
      g.setColour(col);
      g.strokePath(p, PathStrokeType(8, PathStrokeType::curved,
                                     PathStrokeType::rounded));
    };
    float phase = lo + (hi - lo) * pos;
    arc(hi, line);
    arc(phase, s.findColour(Slider::trackColourId));
    g.setColour(ink);
    g.fillEllipse(c.getPointOnCircumference(r, phase).x - 5,
                  c.getPointOnCircumference(r, phase).y - 5, 10, 10);
    g.setFont(font(32, true));
    g.drawText(String(roundToInt(s.getValue())) + "%", b,
               Justification::centred);
  }
};
struct Surface : Component {
  struct Tile {
    Rectangle<int> r;
    Colour colour;
  };
  std::vector<Tile> tiles;
  void paint(Graphics &g) override {
    for (auto &t : tiles) {
      g.setColour(t.colour);
      g.fillRoundedRectangle(t.r.toFloat(), 14);
    }
  }
};
} // namespace band
