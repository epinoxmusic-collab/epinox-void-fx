#include "PluginEditor.h"

#include "BinaryData.h"
#include "EpinoxBrand.h"
#include "void/Eq.h"
#include "void/Modulation.h"

using namespace vfx;
namespace brand = epinox::brand;

namespace vui {

// ------------------------------------------------------------------ paleta (preto profundo, grafite, verde neon EPINOX)
static const juce::Colour kBg{0xff040607}, kPanelA{0xff0b0f10}, kPanelB{0xff070a0b}, kEdge{0xff1a2422}, kEdgeHi{0xff2a3a35};
static const juce::Colour kNeon{0xff39ff6a}, kLime{0xffb8ff3a}, kNeonDim{0xff1d7a3d}, kText{0xffe6ece8}, kDim{0xff7d8a84}, kTrack{0xff19211f};

juce::Font uiFont(float size, bool bold, float kerning) {
    juce::Font f{juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain)};
    if (kerning != 0.0f) f.setExtraKerningFactor(kerning);
    return f;
}

static void spacedText(juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c, float kern,
                       juce::Justification j = juce::Justification::centredLeft, bool bold = false) {
    g.setColour(c);
    g.setFont(uiFont(size, bold, kern));
    g.drawText(s, r, j, false);
}

// descricoes curtas (tooltips) dos parametros principais
static juce::String tipFor(int pid) {
    switch (pid) {
        case P::space: return "SPACE ENGINE: cada modo e uma topologia de reverb diferente";
        case P::size: return "SIZE: tamanho do espaco (comprimento das linhas da rede)";
        case P::decay: return "DECAY: tempo de decaimento (RT60) da cauda";
        case P::predelay: return "PRE-DELAY: tempo antes da reverberacao comecar";
        case P::gravity: return "GRAVITY: concentra, alonga e aprofunda a cauda (nao e so DECAY)";
        case P::density: return "DENSITY: quantidade de reflexoes";
        case P::diffusion: return "DIFFUSION: espalhamento das reflexoes (mais liso)";
        case P::modulation: return "MODULATION: movimento interno das linhas (chorus da cauda)";
        case P::mix: return "MIX: dry / wet";
        case P::freeze: return "FREEZE: congela a cauda (nota MIDI tambem congela)";
        case P::shAmount: return "AMOUNT: quanto do shimmer entra na cauda";
        case P::shTone: return "TONE: brilho do shimmer";
        case P::shMix: return "MIX: nivel da camada shimmer";
        case P::dkAmount: return "AMOUNT: reducao maxima do WET (ate 40 dB)";
        case P::dkAttack: return "ATTACK: rapidez da reducao";
        case P::dkRelease: return "RELEASE: tempo para a cauda voltar";
        case P::mdRate: return "RATE: velocidade do movimento";
        case P::mdDepth: return "DEPTH: profundidade do movimento";
        case P::txAmount: return "AMOUNT: nivel das particulas granulares";
        case P::txGrain: return "GRAIN: tamanho dos graos";
        case P::txSpread: return "SPREAD: abertura estereo das particulas";
        case P::outGain: return "OUTPUT: volume de saida";
        default: return spec(pid).name;
    }
}

VoidLook::VoidLook() {
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff0d1214));
    setColour(juce::PopupMenu::textColourId, kText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kNeonDim.withAlpha(0.55f));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::PopupMenu::headerTextColourId, kNeon);
    setColour(juce::ComboBox::textColourId, kText);
    setColour(juce::ComboBox::arrowColourId, kNeon);
    setColour(juce::Label::textColourId, kText);
    setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0d1214));
    setColour(juce::TextEditor::textColourId, kText);
    setColour(juce::TextEditor::highlightColourId, kNeonDim);
    setColour(juce::TextEditor::outlineColourId, kEdgeHi);
    setColour(juce::TextEditor::focusedOutlineColourId, kNeon);
    setColour(juce::CaretComponent::caretColourId, kNeon);
    setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xf00d1214));
    setColour(juce::TooltipWindow::textColourId, kText);
    setColour(juce::TooltipWindow::outlineColourId, kNeonDim);
    setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff0c1012));
    setColour(juce::AlertWindow::textColourId, kText);
    setColour(juce::AlertWindow::outlineColourId, kNeonDim);
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff11171a));
    setColour(juce::TextButton::textColourOffId, kText);
    setColour(juce::TextButton::textColourOnId, juce::Colours::black);
}

void VoidLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s) {
    const float sz = float(std::min(w, h));
    const auto c = juce::Rectangle<float>(float(x), float(y), float(w), float(h)).getCentre();
    const float r = sz * 0.5f - 4.0f;
    const float th = std::max(2.5f, r * 0.11f);
    const bool dim = s.getProperties().getWithDefault("dim", false);
    const float ang = start + pos * (end - start);
    juce::Path track;
    track.addCentredArc(c.x, c.y, r, r, 0.0f, start, end, true);
    g.setColour(kTrack);
    g.strokePath(track, juce::PathStrokeType(th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const bool bip = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float a0 = bip ? (start + end) * 0.5f : start;
    juce::Path val;
    val.addCentredArc(c.x, c.y, r, r, 0.0f, std::min(a0, ang), std::max(a0, ang), true);
    const auto colA = dim ? kNeonDim.withAlpha(0.6f) : kNeon, colB = dim ? kNeonDim : kLime;
    if (!dim) {
        g.setColour(kNeon.withAlpha(0.18f));
        g.strokePath(val, juce::PathStrokeType(th * 3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setGradientFill(juce::ColourGradient(colA, c.x - r, c.y + r, colB, c.x + r, c.y - r, false));
    g.strokePath(val, juce::PathStrokeType(th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float rd = r - th * 1.6f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222a2d), c.x - rd * 0.4f, c.y - rd * 0.6f, juce::Colour(0xff070a0b), c.x + rd * 0.5f,
                                           c.y + rd * 0.8f, true));
    g.fillEllipse(c.x - rd, c.y - rd, rd * 2.0f, rd * 2.0f);
    g.setColour(juce::Colour(0xff2b3533));
    g.drawEllipse(c.x - rd, c.y - rd, rd * 2.0f, rd * 2.0f, 1.0f);
    const auto p0 = c.getPointOnCircumference(rd * 0.35f, ang), p1 = c.getPointOnCircumference(rd * 0.85f, ang);
    g.setColour(juce::Colour(0xffeef3f0).withAlpha(dim ? 0.4f : 0.95f));
    g.drawLine({p0, p1}, std::max(1.6f, rd * 0.08f));
}

// icones dos botoes rapidos e do SPACE ENGINE (desenhados, sem fonte)
static void drawIcon(juce::Graphics& g, int id, juce::Rectangle<float> r, juce::Colour c, float stroke = 1.4f) {
    const auto ct = r.getCentre();
    const float s = std::min(r.getWidth(), r.getHeight()) * 0.5f;
    juce::Path p;
    switch (id) {
        case 0: {   // DARK SPACE: espiral
            for (int i = 0; i <= 40; ++i) {
                const float a = float(i) / 40.0f * juce::MathConstants<float>::twoPi * 1.6f;
                const float rr = s * (0.15f + 0.85f * float(i) / 40.0f);
                const auto pt = ct + juce::Point<float>(std::cos(a) * rr, std::sin(a) * rr);
                if (i == 0) p.startNewSubPath(pt); else p.lineTo(pt);
            }
            break;
        }
        case 1: {   // INFINITE
            for (int i = 0; i <= 48; ++i) {
                const float a = float(i) / 48.0f * juce::MathConstants<float>::twoPi;
                const float d = 1.0f + std::sin(a) * std::sin(a);
                const auto pt = ct + juce::Point<float>(s * std::cos(a) / d, s * std::sin(a) * std::cos(a) / d * 1.1f);
                if (i == 0) p.startNewSubPath(pt); else p.lineTo(pt);
            }
            break;
        }
        case 2: {   // SHIMMER: brilho
            for (int k = 0; k < 8; ++k) {
                const float a = float(k) * juce::MathConstants<float>::pi / 4.0f;
                const float r0 = s * 0.25f, r1 = (k & 1) ? s * 0.65f : s;
                p.startNewSubPath(ct + juce::Point<float>(std::cos(a) * r0, std::sin(a) * r0));
                p.lineTo(ct + juce::Point<float>(std::cos(a) * r1, std::sin(a) * r1));
            }
            p.addEllipse(ct.x - s * 0.18f, ct.y - s * 0.18f, s * 0.36f, s * 0.36f);
            break;
        }
        case 3:   // BLACK HOLE: aneis
            p.addEllipse(ct.x - s, ct.y - s * 0.55f, s * 2.0f, s * 1.1f);
            p.addEllipse(ct.x - s * 0.55f, ct.y - s * 0.32f, s * 1.1f, s * 0.64f);
            break;
        case 4:   // CINEMATIC: curva de sino
            p.startNewSubPath(ct.x - s, ct.y + s * 0.5f);
            p.lineTo(ct.x - s * 0.55f, ct.y + s * 0.5f);
            p.cubicTo(ct.x - s * 0.25f, ct.y + s * 0.5f, ct.x - s * 0.2f, ct.y - s * 0.6f, ct.x, ct.y - s * 0.6f);
            p.cubicTo(ct.x + s * 0.2f, ct.y - s * 0.6f, ct.x + s * 0.25f, ct.y + s * 0.5f, ct.x + s * 0.55f, ct.y + s * 0.5f);
            p.lineTo(ct.x + s, ct.y + s * 0.5f);
            break;
        case 5:   // REVERSE: rebobinar
            p.addTriangle(ct.x - s, ct.y, ct.x - s * 0.05f, ct.y - s * 0.6f, ct.x - s * 0.05f, ct.y + s * 0.6f);
            p.addTriangle(ct.x - s * 0.05f, ct.y, ct.x + s * 0.9f, ct.y - s * 0.6f, ct.x + s * 0.9f, ct.y + s * 0.6f);
            break;
        case 6:   // ANALOG: duas ondas
            for (int line = 0; line < 2; ++line) {
                const float oy = (line == 0 ? -0.28f : 0.28f) * s;
                for (int i = 0; i <= 24; ++i) {
                    const float u = float(i) / 24.0f;
                    const auto pt = juce::Point<float>(ct.x - s + 2.0f * s * u, ct.y + oy + std::sin(u * juce::MathConstants<float>::twoPi) * s * 0.22f);
                    if (i == 0) p.startNewSubPath(pt); else p.lineTo(pt);
                }
            }
            break;
        case 10:   // GRAVITY: poco gravitacional
            p.startNewSubPath(ct.x - s, ct.y - s * 0.2f);
            p.cubicTo(ct.x - s * 0.4f, ct.y - s * 0.2f, ct.x - s * 0.35f, ct.y + s * 0.6f, ct.x, ct.y + s * 0.6f);
            p.cubicTo(ct.x + s * 0.35f, ct.y + s * 0.6f, ct.x + s * 0.4f, ct.y - s * 0.2f, ct.x + s, ct.y - s * 0.2f);
            p.addEllipse(ct.x - s * 0.22f, ct.y - s * 0.75f, s * 0.44f, s * 0.44f);
            break;
        case 11:   // FREEZE: floco
            for (int k = 0; k < 3; ++k) {
                const float a = float(k) * juce::MathConstants<float>::pi / 3.0f + juce::MathConstants<float>::halfPi;
                const auto d = juce::Point<float>(std::cos(a), std::sin(a)) * s;
                p.startNewSubPath(ct - d);
                p.lineTo(ct + d);
                for (float sg : {-1.0f, 1.0f}) {
                    const auto m = ct + d * 0.6f * sg;
                    const auto q = juce::Point<float>(-d.y, d.x) * 0.25f;
                    p.startNewSubPath(m + q - d * 0.2f * sg);
                    p.lineTo(m);
                    p.lineTo(m - q - d * 0.2f * sg);
                }
            }
            break;
        case 12:   // DUCKING: onda que abaixa
            p.startNewSubPath(ct.x - s, ct.y);
            p.cubicTo(ct.x - s * 0.6f, ct.y - s * 0.7f, ct.x - s * 0.2f, ct.y - s * 0.7f, ct.x, ct.y);
            p.cubicTo(ct.x + s * 0.2f, ct.y + s * 0.4f, ct.x + s * 0.6f, ct.y + s * 0.4f, ct.x + s, ct.y);
            p.startNewSubPath(ct.x - s, ct.y + s * 0.6f);
            p.lineTo(ct.x + s, ct.y + s * 0.6f);
            break;
        case 13:   // SHIMMER (botao): montanha com brilho
            p.startNewSubPath(ct.x - s, ct.y + s * 0.6f);
            p.lineTo(ct.x - s * 0.3f, ct.y - s * 0.4f);
            p.lineTo(ct.x + s * 0.1f, ct.y + s * 0.1f);
            p.lineTo(ct.x + s * 0.45f, ct.y - s * 0.25f);
            p.lineTo(ct.x + s, ct.y + s * 0.6f);
            break;
        case 14:   // TEXTURE: estrela de particulas
            for (int k = 0; k < 6; ++k) {
                const float a = float(k) * juce::MathConstants<float>::pi / 3.0f;
                p.startNewSubPath(ct);
                p.lineTo(ct + juce::Point<float>(std::cos(a), std::sin(a)) * s);
                p.addEllipse(ct.x + std::cos(a + 0.5f) * s * 0.7f - 1.0f, ct.y + std::sin(a + 0.5f) * s * 0.7f - 1.0f, 2.0f, 2.0f);
            }
            break;
        default: break;
    }
    g.setColour(c);
    g.strokePath(p, juce::PathStrokeType(stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void VoidLook::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) {
    auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = b.getToggleState();
    if (b.getProperties().getWithDefault("power", false)) {
        const auto c = r.getCentre();
        const float rr = std::min(r.getWidth(), r.getHeight()) * 0.36f;
        juce::Path p;
        p.addCentredArc(c.x, c.y, rr, rr, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        if (on) { g.setColour(kNeon.withAlpha(0.25f)); g.strokePath(p, juce::PathStrokeType(4.5f)); }
        g.setColour(on ? kNeon : kDim.withAlpha(0.7f));
        g.strokePath(p, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.drawLine(c.x, c.y - rr * 1.15f, c.x, c.y - rr * 0.25f, 1.9f);
        return;
    }
    const bool flat = b.getProperties().getWithDefault("flat", false);
    if (flat && !on) {
        if (over) { g.setColour(kNeon.withAlpha(0.06f)); g.fillRoundedRectangle(r, 4.0f); }
        return;
    }
    g.setColour(on ? kNeon.withAlpha(0.10f) : juce::Colour(0xff0d1315).brighter(over ? 0.06f : 0.0f).darker(down ? 0.2f : 0.0f));
    g.fillRoundedRectangle(r, 5.0f);
    g.setColour(on ? kNeon : (over ? kEdgeHi.brighter(0.25f) : kEdgeHi));
    g.drawRoundedRectangle(r, 5.0f, on ? 1.5f : 1.0f);
    if (on) {
        g.setColour(kNeon.withAlpha(0.12f));
        g.drawRoundedRectangle(r.expanded(1.5f), 6.0f, 2.0f);
    }
}

void VoidLook::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) {
    const int icon = b.getProperties().getWithDefault("icon", -1);
    const auto col = b.getToggleState() ? kNeon : (b.isEnabled() ? kText : kDim);
    auto r = b.getLocalBounds().toFloat();
    if (icon >= 0) {
        const float ih = std::min(18.0f, r.getHeight() * 0.55f);
        const float tw = juce::GlyphArrangement::getStringWidth(uiFont(12.0f, false, 0.06f), b.getButtonText());
        const float total = ih + 8.0f + tw;
        const float x0 = r.getCentreX() - total * 0.5f;
        drawIcon(g, icon, {x0, r.getCentreY() - ih * 0.5f, ih, ih}, col, 1.3f);
        g.setColour(col);
        g.setFont(uiFont(12.0f, false, 0.06f));
        g.drawText(b.getButtonText(), juce::Rectangle<float>(x0 + ih + 8.0f, r.getY(), tw + 4.0f, r.getHeight()), juce::Justification::centredLeft, false);
        return;
    }
    const int glyph = b.getProperties().getWithDefault("glyph", -1);
    if (glyph >= 0) {   // icones do rodape: salvar, duplicar, apagar
        const auto c = r.getCentre();
        const float s = std::min(r.getWidth(), r.getHeight()) * 0.28f;
        juce::Path p;
        if (glyph == 0) {   // disquete
            p.addRoundedRectangle(c.x - s, c.y - s, s * 2, s * 2, 2.0f);
            p.addRectangle(c.x - s * 0.5f, c.y - s, s, s * 0.6f);
            p.addRectangle(c.x - s * 0.6f, c.y + s * 0.15f, s * 1.2f, s * 0.85f);
        } else if (glyph == 1) {   // duplicar
            p.addRoundedRectangle(c.x - s * 0.6f, c.y - s * 0.6f, s * 1.5f, s * 1.5f, 2.0f);
            p.addRoundedRectangle(c.x - s * 1.0f, c.y - s * 1.0f, s * 1.5f, s * 1.5f, 2.0f);
        } else {   // lixeira
            p.startNewSubPath(c.x - s * 1.0f, c.y - s * 0.7f);
            p.lineTo(c.x + s * 1.0f, c.y - s * 0.7f);
            p.startNewSubPath(c.x - s * 0.35f, c.y - s * 0.7f);
            p.lineTo(c.x - s * 0.35f, c.y - s);
            p.lineTo(c.x + s * 0.35f, c.y - s);
            p.lineTo(c.x + s * 0.35f, c.y - s * 0.7f);
            p.startNewSubPath(c.x - s * 0.75f, c.y - s * 0.7f);
            p.lineTo(c.x - s * 0.6f, c.y + s);
            p.lineTo(c.x + s * 0.6f, c.y + s);
            p.lineTo(c.x + s * 0.75f, c.y - s * 0.7f);
            for (float u : {-0.25f, 0.25f}) { p.startNewSubPath(c.x + u * s, c.y - s * 0.4f); p.lineTo(c.x + u * s, c.y + s * 0.7f); }
        }
        g.setColour(b.isEnabled() ? kText : kDim);
        g.strokePath(p, juce::PathStrokeType(1.4f));
        return;
    }
    g.setFont(getTextButtonFont(b, b.getHeight()));
    g.setColour(col);
    g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(2, 0), juce::Justification::centred, 1);
}

juce::Font VoidLook::getTextButtonFont(juce::TextButton& b, int h) {
    const float fs = b.getProperties().getWithDefault("fontSize", 0.0f);
    return uiFont(fs > 0.0f ? fs : std::min(12.5f, float(h) * 0.5f), true, 0.08f);
}
juce::Font VoidLook::getComboBoxFont(juce::ComboBox& b) { return uiFont(std::min(13.0f, float(b.getHeight()) * 0.62f)); }
juce::Font VoidLook::getPopupMenuFont() { return uiFont(14.0f); }
juce::Font VoidLook::getLabelFont(juce::Label& l) { return l.getFont(); }
void VoidLook::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    g.fillAll(juce::Colour(0xff0d1214));
    g.setColour(kNeonDim);
    g.drawRect(0, 0, w, h, 1);
}
void VoidLook::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) {
    const auto r = juce::Rectangle<float>(0, 0, float(w), float(h)).reduced(0.5f);
    g.setColour(juce::Colour(0xff0b1012));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(b.hasKeyboardFocus(false) ? kNeonDim : kEdgeHi);
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
    const float ax = float(w) - 13.0f, ay = float(h) * 0.5f;
    juce::Path p;
    p.startNewSubPath(ax - 4.0f, ay - 2.0f);
    p.lineTo(ax, ay + 2.0f);
    p.lineTo(ax + 4.0f, ay - 2.0f);
    g.setColour(kText);
    g.strokePath(p, juce::PathStrokeType(1.4f));
}
void VoidLook::positionComboBoxText(juce::ComboBox& b, juce::Label& l) {
    l.setBounds(4, 1, b.getWidth() - 22, b.getHeight() - 2);
    l.setFont(getComboBoxFont(b));
    l.setJustificationType(juce::Justification::centred);
}

// ------------------------------------------------------------------ Knob
Knob::Knob(VoidProcessor& p, int paramIndex, const juce::String& label, const juce::String& tip, bool big)
    : proc(p), pid(paramIndex), name(label), large(big) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    slider.setVelocityModeParameters(0.6, 1, 0.0, true, juce::ModifierKeys::ctrlAltCommandModifiers);   // Ctrl/Cmd = ajuste fino
    slider.setTooltip(tip);
    addAndMakeVisible(slider);
    value.setJustificationType(juce::Justification::centred);
    value.setFont(uiFont(large ? 14.0f : 11.5f));
    value.setColour(juce::Label::textColourId, juce::Colour(0xffc9d4ce));
    value.setEditable(false, true, false);
    value.setTooltip(tip + "\n(duplo clique para digitar o valor)");
    value.onTextChange = [this] {
        auto* prm = proc.param(pid);
        prm->beginChangeGesture();
        prm->setValueNotifyingHost(prm->getValueForText(value.getText()));
        prm->endChangeGesture();
        refreshValue();
    };
    addAndMakeVisible(value);
    slider.onValueChange = [this] { refreshValue(); };
    slider.addMouseListener(this, false);
    att = std::make_unique<SliderAtt>(proc.apvts, paramId(pid).s, slider);
    slider.setDoubleClickReturnValue(true, double(spec(pid).def));
    refreshValue();
}
void Knob::mouseDown(const juce::MouseEvent& e) {
    if (!e.mods.isPopupMenu()) return;
    juce::PopupMenu m;
    m.addSectionHeader(name);
    m.addItem(1, "Valor padrao");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [this](int r) {
        if (r == 1) proc.setParamPlain(pid, spec(pid).def);
    });
}
void Knob::refreshValue() { value.setText(proc.param(pid)->getCurrentValueAsText(), juce::dontSendNotification); }
void Knob::resized() {
    auto b = getLocalBounds();
    const int textH = large ? 17 : 13;
    const int d = std::min(b.getWidth(), b.getHeight() - textH * 2 - 4);
    slider.setBounds(b.getCentreX() - d / 2, 0, d, d);
    value.setBounds(0, d + textH + 3, b.getWidth(), textH);
}
void Knob::paint(juce::Graphics& g) {
    slider.getProperties().set("dim", dimmed);
    const int textH = large ? 17 : 13;
    const int d = std::min(getWidth(), getHeight() - textH * 2 - 4);
    g.setColour(dimmed ? kDim : juce::Colour(0xffdfe7e2));
    g.setFont(uiFont(large ? 13.0f : 10.5f, false, 0.08f));
    g.drawFittedText(name, 0, d + 2, getWidth(), textH, juce::Justification::centred, 1);
}

// ------------------------------------------------------------------ Toggle / Choice
Toggle::Toggle(VoidProcessor& p, int paramIndex, const juce::String& label, const juce::String& tip, int icon) : iconId(icon), pid(paramIndex) {
    setButtonText(label);
    setClickingTogglesState(true);
    setTooltip(tip);
    if (label.isEmpty()) getProperties().set("power", true);
    if (icon >= 0) getProperties().set("icon", icon);
    att = std::make_unique<ButtonAtt>(p.apvts, paramId(pid).s, *this);
}
Choice::Choice(VoidProcessor& p, int paramIndex, const juce::String& tip) : pid(paramIndex) {
    setTooltip(tip);
    const auto items = juce::StringArray::fromTokens(spec(pid).choices, "|", "");
    for (int i = 0; i < items.size(); ++i) addItem(items[i], i + 1);
    att = std::make_unique<ComboAtt>(p.apvts, paramId(pid).s, *this);
}

// ------------------------------------------------------------------ SPACE ENGINE
static constexpr float kRowH = 29.0f, kRowTop = 4.0f;
int SpaceList::rowAt(float y) const { return juce::jlimit(-1, kNumSpaces - 1, int((y - kRowTop) / kRowH)); }
void SpaceList::paint(juce::Graphics& g) {
    const int sel = juce::roundToInt(proc.plain(P::space));
    shown = sel;
    static const char* names[kNumSpaces] = {"DARK SPACE", "INFINITE", "SHIMMER", "BLACK HOLE", "CINEMATIC", "REVERSE", "ANALOG"};
    for (int i = 0; i < kNumSpaces; ++i) {
        auto r = juce::Rectangle<float>(0.0f, kRowTop + float(i) * kRowH, float(getWidth()), kRowH - 4.0f);
        const bool on = i == sel, hv = i == hover;
        g.setColour(on ? kNeon.withAlpha(0.08f) : juce::Colour(0xff0a0e0f).brighter(hv ? 0.05f : 0.0f));
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(on ? kNeon : kEdge.brighter(hv ? 0.3f : 0.0f));
        g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, on ? 1.4f : 1.0f);
        if (on) { g.setColour(kNeon.withAlpha(0.10f)); g.drawRoundedRectangle(r.expanded(1.5f), 5.0f, 2.0f); }
        // indicador (liga/desliga do modo ativo)
        const auto ic = juce::Rectangle<float>(r.getX() + 9.0f, r.getCentreY() - 8.0f, 16.0f, 16.0f);
        if (on) {
            juce::Path p;
            const auto c = ic.getCentre();
            p.addCentredArc(c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
            g.setColour(kNeon);
            g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.drawLine(c.x, c.y - 7.5f, c.x, c.y - 1.5f, 1.8f);
        } else {
            g.setColour(kEdgeHi);
            g.drawEllipse(ic.reduced(2.0f), 1.0f);
        }
        drawIcon(g, i, {r.getX() + 50.0f, r.getCentreY() - 7.5f, 22.0f, 15.0f}, on ? kText : kText.withAlpha(0.85f), 1.3f);
        spacedText(g, names[i], {r.getX() + 96.0f, r.getY(), 200.0f, r.getHeight()}, 12.5f, on ? juce::Colours::white : kText, 0.06f);
        // seta: abre os ajustes avancados do espaco
        juce::Path a;
        a.startNewSubPath(r.getRight() - 16.0f, r.getCentreY() - 4.5f);
        a.lineTo(r.getRight() - 11.5f, r.getCentreY());
        a.lineTo(r.getRight() - 16.0f, r.getCentreY() + 4.5f);
        g.setColour(on ? kText : kDim);
        g.strokePath(a, juce::PathStrokeType(1.4f));
    }
}
void SpaceList::mouseMove(const juce::MouseEvent& e) {
    const int h = rowAt(e.position.y);
    if (h != hover) { hover = h; repaint(); }
    setTooltip(e.position.x > float(getWidth()) - 30.0f ? "Ajustes avancados do espaco (reflexoes, distancia, forma da sala...)"
                                                         : "SPACE ENGINE: clique para escolher o modo (cada um e uma topologia diferente)");
}
void SpaceList::mouseDown(const juce::MouseEvent& e) {
    const int i = rowAt(e.position.y);
    if (i < 0) return;
    auto* p = proc.param(P::space);
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(float(i)));
    p->endChangeGesture();
    if (e.position.x > float(getWidth()) - 30.0f && onOpenDetails) onOpenDetails();
    repaint();
}

// ------------------------------------------------------------------ VOID SPACE VISUALIZER
BlackHole::BlackHole(VoidProcessor& p) : proc(p) {
    for (int i = 0; i < 160; ++i) stars.push_back({rng.nextFloat(), rng.nextFloat(), 0.2f + 0.8f * rng.nextFloat()});
    for (int i = 0; i < 900; ++i) {
        Dust d;
        d.ang = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        d.rad = 0.30f + 0.70f * std::pow(rng.nextFloat(), 0.8f);
        d.spd = 0.6f + 0.8f * rng.nextFloat();
        d.size = 0.6f + 1.6f * rng.nextFloat() * rng.nextFloat();
        d.life = rng.nextFloat();
        d.z = rng.nextFloat();
        dust.push_back(d);
    }
    setTooltip("VOID SPACE: o buraco negro reage a cauda (energia, GRAVITY, FREEZE, SHIMMER, TEXTURE e DUCKING). Icone no canto: ajustes avancados");
}
juce::Rectangle<float> BlackHole::expandBox() const { return {float(getWidth()) - 34.0f, 10.0f, 24.0f, 24.0f}; }
void BlackHole::mouseDown(const juce::MouseEvent& e) {
    if (expandBox().expanded(4.0f).contains(e.position) && onExpand) onExpand();
}
void BlackHole::tick(double dt) {
    t += dt;
    const auto& v = proc.vis();
    const float e = juce::jlimit(0.0f, 1.0f, std::sqrt(v.wetRms.load()) * 3.0f);
    energy += (e - energy) * 0.15f;
    frozen += ((v.freeze.load() > 0.5f ? 1.0f : 0.0f) - frozen) * 0.08f;
    shimmer += (juce::jlimit(0.0f, 1.0f, v.shimmer.load() * 2.5f) - shimmer) * 0.1f;
    tex += (v.texture.load() - tex) * 0.1f;
    duck += (juce::jlimit(0.0f, 1.0f, v.duckDb.load() / 20.0f) - duck) * 0.3f;
    lfo += (v.lfo.load() - lfo) * 0.3f;
    const float gravity = proc.plain(P::gravityOn) > 0.5f ? proc.plain(P::gravity) : 0.0f;
    const double rate = (0.18 + 0.55 * double(gravity) + 0.25 * double(energy)) * (1.0 - 0.97 * double(frozen));
    spin += dt * rate;
    for (auto& d : dust) {
        // orbita mais rapida perto do centro (Kepler) e espirala para dentro com GRAVITY
        const float w = d.spd * float(rate) * 1.6f / std::max(0.25f, d.rad);
        d.ang += float(dt) * w;
        d.rad -= float(dt) * (0.01f + 0.06f * gravity) * (1.0f - frozen);
        d.life += float(dt) * 0.15f;
        if (d.rad < 0.29f) { d.rad = 0.95f + 0.1f * rng.nextFloat(); d.life = 0.0f; d.ang = rng.nextFloat() * juce::MathConstants<float>::twoPi; }
    }
    repaint();
}
void BlackHole::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    const float W = b.getWidth(), H = b.getHeight();
    // estrelas
    for (const auto& s : stars) {
        const float tw = 0.5f + 0.5f * std::sin(float(t) * 1.3f + s.x * 40.0f);
        g.setColour(juce::Colour(0xffd8ffe0).withAlpha(0.10f + 0.35f * s.b * tw));
        g.fillRect(s.x * W, s.y * H, 1.2f, 1.2f);
    }
    const float cx = W * 0.5f, cy = H * 0.47f + lfo * 3.0f;
    const float R = std::min(W * 0.46f, H * 0.95f);
    const float tilt = 0.30f;
    const float glow = 0.45f + 0.55f * energy * (1.0f - 0.6f * duck);
    const juce::Colour hot = frozen > 0.5f ? juce::Colour(0xffa8ffe8) : kNeon;
    // nebulosa de fundo
    {
        juce::ColourGradient ng(kNeon.withAlpha(0.10f * glow), cx, cy, juce::Colours::transparentBlack, cx + R * 0.95f, cy, true);
        g.setGradientFill(ng);
        g.fillEllipse(cx - R, cy - R * 0.62f, R * 2.0f, R * 1.24f);
    }
    // reflexo no chao: aneis concentricos e ponto de luz
    for (int k = 0; k < 6; ++k) {
        const float rr = R * (0.12f + 0.11f * float(k)) * (1.0f + 0.03f * std::sin(float(t) * 2.0f - float(k)));
        g.setColour(kNeon.withAlpha((0.22f - 0.03f * float(k)) * glow));
        g.drawEllipse(cx - rr * 1.6f, H * 0.86f - rr * 0.16f, rr * 3.2f, rr * 0.32f, 1.0f);
    }
    {
        juce::ColourGradient lg(juce::Colour(0xffe9ffe9).withAlpha(0.9f * glow), cx, H * 0.86f, juce::Colours::transparentBlack, cx + R * 0.18f, H * 0.86f, true);
        g.setGradientFill(lg);
        g.fillEllipse(cx - R * 0.18f, H * 0.86f - R * 0.05f, R * 0.36f, R * 0.10f);
    }
    // orbitas pontilhadas inclinadas (como no mockup)
    for (int k = 0; k < 2; ++k) {
        const float rr = R * (k == 0 ? 0.78f : 0.97f);
        const int dots = k == 0 ? 140 : 180;
        for (int i = 0; i < dots; ++i) {
            const float a = float(i) / float(dots) * juce::MathConstants<float>::twoPi + float(spin) * (k == 0 ? 0.6f : 0.35f);
            const float x = cx + std::cos(a) * rr, y = cy + std::sin(a) * rr * tilt * 0.9f;
            const float fr = 0.5f + 0.5f * std::sin(a);
            g.setColour(kNeon.withAlpha((0.10f + 0.35f * fr) * glow));
            g.fillRect(x - 0.8f, y - 0.8f, 1.6f, 1.6f);
        }
    }
    // braco de nebulosa em espiral (brilho largo)
    {
        juce::Path arm;
        for (int i = 0; i <= 60; ++i) {
            const float u = float(i) / 60.0f;
            const float a = float(spin) * 0.8f + u * juce::MathConstants<float>::twoPi * 1.15f;
            const float rr = R * (0.30f + 0.62f * u);
            const auto pt = juce::Point<float>(cx + std::cos(a) * rr, cy + std::sin(a) * rr * tilt * 1.6f);
            if (i == 0) arm.startNewSubPath(pt); else arm.lineTo(pt);
        }
        g.setColour(hot.withAlpha(0.06f * glow));
        g.strokePath(arm, juce::PathStrokeType(R * 0.12f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(hot.withAlpha(0.12f * glow));
        g.strokePath(arm, juce::PathStrokeType(R * 0.04f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // disco de acrecao: metade de tras
    auto drawDust = [&](bool front) {
        for (const auto& d : dust) {
            const float sn = std::sin(d.ang + float(spin));
            if ((sn > 0.0f) != front) continue;
            const float x = cx + std::cos(d.ang + float(spin)) * d.rad * R;
            const float y = cy + sn * d.rad * R * tilt - (1.0f - d.rad) * R * 0.05f;
            const float fade = std::min(1.0f, d.life * 4.0f) * (1.0f - std::max(0.0f, d.rad - 0.8f) * 3.0f);
            const float a = juce::jlimit(0.0f, 1.0f, (0.30f + 0.70f * (1.0f - d.rad)) * glow * fade * (0.5f + 0.5f * d.z) * (1.0f + 0.6f * tex));
            g.setColour((d.rad < 0.35f ? juce::Colour(0xffeaffef) : hot).withAlpha(a));
            const float s = d.size * (1.0f + 0.5f * tex);
            g.fillRect(x - s * 0.5f, y - s * 0.5f, s, s);
        }
    };
    drawDust(false);
    // anel de fotons e lente gravitacional (arco por cima do buraco)
    const float rh = R * (0.22f + 0.015f * lfo);
    {
        juce::Path lens;
        lens.addCentredArc(cx, cy, rh * 1.45f, rh * 1.25f, 0.0f, -juce::MathConstants<float>::halfPi * 1.25f, juce::MathConstants<float>::halfPi * 1.25f, true);
        g.setColour(hot.withAlpha(0.12f * glow));
        g.strokePath(lens, juce::PathStrokeType(rh * 0.5f));
        g.setColour(hot.withAlpha(0.45f * glow));
        g.strokePath(lens, juce::PathStrokeType(2.2f));
    }
    for (int k = 0; k < 3; ++k) {
        g.setColour(hot.withAlpha((0.35f - 0.1f * float(k)) * glow));
        g.drawEllipse(cx - rh - float(k) * 3.0f, cy - rh - float(k) * 3.0f, (rh + float(k) * 3.0f) * 2.0f, (rh + float(k) * 3.0f) * 2.0f, 2.5f - 0.6f * float(k));
    }
    // horizonte de eventos
    {
        juce::ColourGradient hg(juce::Colours::black, cx, cy, juce::Colour(0xff020403), cx + rh, cy, true);
        g.setGradientFill(hg);
        g.fillEllipse(cx - rh * 0.94f, cy - rh * 0.94f, rh * 1.88f, rh * 1.88f);
    }
    drawDust(true);
    // jato fino de luz ate o reflexo
    g.setGradientFill(juce::ColourGradient(hot.withAlpha(0.0f), cx, cy + rh, hot.withAlpha(0.35f * glow), cx, H * 0.86f, false));
    g.fillRect(cx - 0.8f, cy + rh, 1.6f, H * 0.86f - cy - rh);
    // SHIMMER: faiscas subindo
    if (shimmer > 0.02f) {
        for (int i = 0; i < 60; ++i) {
            const float ph = float(std::fmod(t * (0.15 + 0.02 * (i % 7)) + i * 0.137, 1.0));
            const float x = cx + std::sin(float(i) * 12.9898f) * R * 0.6f;
            const float y = cy - ph * H * 0.55f;
            g.setColour(juce::Colour(0xffeaffef).withAlpha(shimmer * (1.0f - ph) * 0.8f));
            g.fillEllipse(x - 1.2f, y - 1.2f, 2.4f, 2.4f);
        }
    }
    // FREEZE: cristal
    if (frozen > 0.02f) {
        g.setColour(juce::Colour(0xffbffff0).withAlpha(0.25f * frozen));
        g.drawEllipse(cx - rh * 1.9f, cy - rh * 1.9f, rh * 3.8f, rh * 3.8f, 1.0f);
        spacedText(g, "FROZEN", {cx - 60.0f, cy + rh * 2.2f, 120.0f, 16.0f}, 10.5f, juce::Colour(0xffbffff0).withAlpha(frozen), 0.4f, juce::Justification::centred);
    }
    // icone de expandir (abre os ajustes avancados)
    const auto eb = expandBox();
    juce::Path ex;
    const float a = 7.0f;
    for (int k = 0; k < 4; ++k) {
        const float sx = (k & 1) ? eb.getRight() : eb.getX(), sy = (k & 2) ? eb.getBottom() : eb.getY();
        const float dx = (k & 1) ? -a : a, dy = (k & 2) ? -a : a;
        ex.startNewSubPath(sx + dx, sy);
        ex.lineTo(sx, sy);
        ex.lineTo(sx, sy + dy);
        ex.startNewSubPath(sx, sy);
        ex.lineTo(sx + dx * 0.8f, sy + dy * 0.8f);
    }
    g.setColour(kText.withAlpha(0.85f));
    g.strokePath(ex, juce::PathStrokeType(1.3f));
}

// ------------------------------------------------------------------ DUCKING curva
void DuckCurve::push(float grDb) { hist[size_t(w)] = grDb; w = (w + 1) % int(hist.size()); }
void DuckCurve::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat().reduced(2.0f);
    const bool on = proc.plain(P::dkOn) > 0.5f;
    const float at = proc.plain(P::dkAttack), hold = proc.plain(P::dkHold), rel = proc.plain(P::dkRelease);
    const float amt = proc.plain(P::dkAmount);
    // envelope: ataque sobe, segura, release desce (exponencial) - eixo x = ataque + hold + 3x release
    const float total = at + hold + rel * 2.2f + 1.0f;
    juce::Path p;
    for (int i = 0; i <= 80; ++i) {
        const float tm = total * float(i) / 80.0f;
        float v;
        if (tm < at) v = 1.0f - std::exp(-3.0f * tm / std::max(0.1f, at));
        else if (tm < at + hold) v = 0.95f;
        else v = 0.95f * std::exp(-(tm - at - hold) / std::max(1.0f, rel * 0.45f));
        const float x = b.getX() + b.getWidth() * float(i) / 80.0f;
        const float y = b.getBottom() - v * b.getHeight() * (0.35f + 0.65f * amt);
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(kNeon.withAlpha(on ? 0.22f : 0.08f));
    g.strokePath(p, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(on ? kNeon : kNeonDim);
    g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // reducao ao vivo (dB) em barras discretas no rodape
    if (on) {
        const float gr = hist[size_t((w + int(hist.size()) - 1) % int(hist.size()))];
        spacedText(g, "-" + juce::String(gr, 1) + " dB", {b.getRight() - 56.0f, b.getY() - 2.0f, 56.0f, 12.0f}, 9.5f, kLime, 0.02f, juce::Justification::centredRight);
        const float bw = b.getWidth() / float(hist.size());
        for (int i = 0; i < int(hist.size()); ++i) {
            const float v = juce::jlimit(0.0f, 1.0f, hist[size_t((w + i) % int(hist.size()))] / 24.0f);
            g.setColour(kLime.withAlpha(0.35f));
            g.fillRect(b.getX() + float(i) * bw, b.getBottom() - v * 10.0f, std::max(1.0f, bw - 0.5f), v * 10.0f);
        }
    }
}

// ------------------------------------------------------------------ EQUALIZER
EqGraph::EqGraph(VoidProcessor& p) : proc(p) {
    setTooltip("EQ do WET: arraste os pontos (LOW CUT, LOW, MID, HIGH, HIGH CUT); roda do mouse = Q do MID; duplo clique = zerar");
}
float EqGraph::xForHz(float hz) const { return float(getWidth()) * std::log(hz / 20.0f) / std::log(1000.0f); }
float EqGraph::hzForX(float x) const { return 20.0f * std::pow(1000.0f, juce::jlimit(0.0f, 1.0f, x / float(getWidth()))); }
float EqGraph::yForDb(float db) const { return float(getHeight()) * (0.5f - db / 40.0f); }
float EqGraph::dbForY(float y) const { return (0.5f - y / float(getHeight())) * 40.0f; }
juce::Point<float> EqGraph::nodePos(int i) const {
    switch (i) {
        case 0: return {xForHz(proc.plain(P::eqLowCut)), yForDb(-12.0f)};
        case 1: return {xForHz(proc.plain(P::eqLowFreq)), yForDb(proc.plain(P::eqLow))};
        case 2: return {xForHz(proc.plain(P::eqMidFreq)), yForDb(proc.plain(P::eqMid))};
        case 3: return {xForHz(proc.plain(P::eqHighFreq)), yForDb(proc.plain(P::eqHigh))};
        default: return {xForHz(proc.plain(P::eqHighCut)), yForDb(-12.0f)};
    }
}
int EqGraph::nodeAt(juce::Point<float> p) const {
    int best = -1;
    float bd = 14.0f;
    for (int i = 0; i < 5; ++i) {
        const float d = nodePos(i).getDistanceFrom(p);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
void EqGraph::setParam(int pid, float v) {
    auto* p = proc.param(pid);
    p->setValueNotifyingHost(p->convertTo0to1(clampToSpec(pid, v)));
}
static const int kEqFreqParam[5] = {P::eqLowCut, P::eqLowFreq, P::eqMidFreq, P::eqHighFreq, P::eqHighCut};
static const int kEqGainParam[5] = {-1, P::eqLow, P::eqMid, P::eqHigh, -1};
void EqGraph::mouseMove(const juce::MouseEvent& e) {
    const int h = nodeAt(e.position);
    if (h != hover) { hover = h; repaint(); }
}
void EqGraph::mouseDown(const juce::MouseEvent& e) {
    drag = nodeAt(e.position);
    if (drag < 0) return;
    proc.param(kEqFreqParam[drag])->beginChangeGesture();
    if (kEqGainParam[drag] >= 0) proc.param(kEqGainParam[drag])->beginChangeGesture();
    if (proc.plain(P::eqOn) < 0.5f) setParam(P::eqOn, 1.0f);   // mexer no grafico liga o EQ
}
void EqGraph::mouseDrag(const juce::MouseEvent& e) {
    if (drag < 0) return;
    setParam(kEqFreqParam[drag], hzForX(e.position.x));
    if (kEqGainParam[drag] >= 0) setParam(kEqGainParam[drag], dbForY(e.position.y));
    repaint();
}
void EqGraph::mouseUp(const juce::MouseEvent&) {
    if (drag < 0) return;
    proc.param(kEqFreqParam[drag])->endChangeGesture();
    if (kEqGainParam[drag] >= 0) proc.param(kEqGainParam[drag])->endChangeGesture();
    drag = -1;
}
void EqGraph::mouseDoubleClick(const juce::MouseEvent& e) {
    const int n = nodeAt(e.position);
    if (n < 0) return;
    if (kEqGainParam[n] >= 0) setParam(kEqGainParam[n], 0.0f);
    else setParam(kEqFreqParam[n], spec(kEqFreqParam[n]).def);
    repaint();
}
void EqGraph::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) {
    if (nodeAt(e.position) != 2) return;
    setParam(P::eqMidQ, proc.plain(P::eqMidQ) * std::exp2(w.deltaY * 1.5f));
    repaint();
}
void EqGraph::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    const bool on = proc.plain(P::eqOn) > 0.5f;
    g.setColour(juce::Colour(0xff080c0d));
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(kEdge.withAlpha(0.6f));
    for (float hz : {50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f}) g.drawVerticalLine(int(xForHz(hz)), 1.0f, b.getBottom() - 1.0f);
    for (float db : {-12.0f, 0.0f, 12.0f}) g.drawHorizontalLine(int(yForDb(db)), 1.0f, b.getRight() - 1.0f);
    const float sr = float(proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0);
    const EqDesign d = designEq(eqFromParams(proc.currentValues()), sr);
    juce::Path p, fill;
    for (int x = 0; x <= getWidth(); x += 2) {
        const float db = juce::jlimit(-20.0f, 20.0f, eqMagnitudeDb(d, hzForX(float(x)), sr));
        const float y = yForDb(db);
        if (x == 0) { p.startNewSubPath(0.0f, y); fill.startNewSubPath(0.0f, b.getBottom()); }
        else p.lineTo(float(x), y);
        fill.lineTo(float(x), y);
    }
    fill.lineTo(b.getRight(), b.getBottom());
    fill.closeSubPath();
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(on ? 0.14f : 0.04f), 0, 0, juce::Colours::transparentBlack, 0, b.getBottom(), false));
    g.fillPath(fill);
    g.setColour(kNeon.withAlpha(on ? 0.22f : 0.06f));
    g.strokePath(p, juce::PathStrokeType(5.0f));
    g.setColour(on ? kNeon : kNeonDim);
    g.strokePath(p, juce::PathStrokeType(1.8f));
    for (int i = 0; i < 5; ++i) {
        const auto np = nodePos(i);
        const float r = (i == hover || i == drag) ? 6.5f : 5.0f;
        if (i == 0 || i == 4) {
            juce::Path dm;
            dm.addTriangle(np.x, np.y - r, np.x + r, np.y, np.x, np.y + r);
            dm.addTriangle(np.x, np.y - r, np.x - r, np.y, np.x, np.y + r);
            g.setColour(on ? kLime : kDim);
            g.fillPath(dm);
        } else {
            g.setColour(kNeon.withAlpha(0.25f));
            g.fillEllipse(np.x - r * 1.7f, np.y - r * 1.7f, r * 3.4f, r * 3.4f);
            g.setColour(on ? juce::Colour(0xffe5ffe9) : kDim);
            g.fillEllipse(np.x - r, np.y - r, r * 2.0f, r * 2.0f);
        }
    }
}

// ------------------------------------------------------------------ MODULATION
void LfoShape::mouseDown(const juce::MouseEvent&) {
    const int s = (juce::roundToInt(proc.plain(P::mdShape)) + 1) % 6;
    auto* p = proc.param(P::mdShape);
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(float(s)));
    p->endChangeGesture();
    repaint();
}
void LfoShape::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat().reduced(4.0f, 6.0f);
    const bool on = proc.plain(P::mdOn) > 0.5f;
    const int shape = juce::roundToInt(proc.plain(P::mdShape));
    const float depth = 0.25f + 0.75f * proc.plain(P::mdDepth);
    juce::Path p;
    for (int i = 0; i <= 120; ++i) {
        const double ph = 2.0 * double(i) / 120.0;
        const float v = modShapeValue(shape, ph, 5150u);
        const float x = b.getX() + b.getWidth() * float(i) / 120.0f, y = b.getCentreY() - v * depth * b.getHeight() * 0.45f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setColour(kNeon.withAlpha(on ? 0.2f : 0.06f));
    g.strokePath(p, juce::PathStrokeType(5.0f));
    g.setColour(on ? kNeon : kNeonDim);
    g.strokePath(p, juce::PathStrokeType(1.6f));
    const auto names = juce::StringArray::fromTokens(kModShapes, "|", "");
    spacedText(g, names[shape].toUpperCase(), {b.getX(), b.getBottom() - 8.0f, b.getWidth(), 12.0f}, 9.0f, kDim, 0.15f, juce::Justification::centredRight);
}
void LfoTrace::push(float v) { hist[size_t(w)] = v; w = (w + 1) % int(hist.size()); }
void LfoTrace::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat().reduced(2.0f, 8.0f);
    const bool on = proc.plain(P::mdOn) > 0.5f;
    juce::Path p;
    for (int i = 0; i < int(hist.size()); ++i) {
        const float v = hist[size_t((w + i) % int(hist.size()))];
        const float x = b.getX() + b.getWidth() * float(i) / float(hist.size() - 1), y = b.getCentreY() - v * b.getHeight() * 0.48f;
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.0f), b.getX(), 0, kNeon.withAlpha(on ? 0.3f : 0.08f), b.getRight(), 0, false));
    g.strokePath(p, juce::PathStrokeType(5.0f));
    g.setGradientFill(juce::ColourGradient(kNeonDim.withAlpha(0.0f), b.getX(), 0, on ? kNeon : kNeonDim, b.getRight(), 0, false));
    g.strokePath(p, juce::PathStrokeType(1.7f));
}

// ------------------------------------------------------------------ TEXTURE particulas
void GrainView::tick(double dt) {
    t += dt;
    const bool on = proc.plain(P::txOn) > 0.5f;
    const float amt = proc.plain(P::txAmount), spread = proc.plain(P::txSpread);
    const int live = proc.vis().grains.load();
    const int want = on ? juce::jlimit(0, 6, live / 3 + 1) : 0;
    const float W = float(getWidth()), H = float(getHeight());
    for (int k = 0; k < want; ++k) {
        const float x = rng.nextFloat() * W;
        const float yc = H * 0.5f + std::sin(x / W * 6.0f + float(t) * 0.8f) * H * 0.22f;
        g.push_back({x, yc + (rng.nextFloat() - 0.5f) * H * 0.6f * spread, (rng.nextFloat() - 0.5f) * 8.0f, -2.0f - rng.nextFloat() * 6.0f, 1.0f,
                     0.8f + 1.8f * rng.nextFloat() * (0.4f + amt)});
    }
    for (auto& p : g) { p.x += p.vx * float(dt); p.y += p.vy * float(dt); p.life -= float(dt) * 0.7f; }
    g.erase(std::remove_if(g.begin(), g.end(), [](const G& p) { return p.life <= 0.0f; }), g.end());
    if (g.size() > 400) g.erase(g.begin(), g.begin() + long(g.size() - 400));
    repaint();
}
void GrainView::paint(juce::Graphics& g2) {
    for (const auto& p : g) {
        g2.setColour((p.size > 2.0f ? juce::Colour(0xffeaffef) : kNeon).withAlpha(juce::jlimit(0.0f, 1.0f, p.life) * 0.85f));
        g2.fillEllipse(p.x - p.size * 0.5f, p.y - p.size * 0.5f, p.size, p.size);
    }
    if (proc.plain(P::txOn) < 0.5f)
        spacedText(g2, "TEXTURE OFF", getLocalBounds().toFloat(), 9.5f, kDim.withAlpha(0.6f), 0.3f, juce::Justification::centred);
}

// ------------------------------------------------------------------ OUTPUT medidor
void Meter::tick() {
    const auto& v = proc.vis();
    l = std::max(v.outPeakL.load(), l * 0.85f);
    r = std::max(v.outPeakR.load(), r * 0.85f);
    const float db = juce::Decibels::gainToDecibels(std::max(l, r), -60.0f);
    if (db > holdDb || --holdFrames <= 0) { holdDb = db; holdFrames = 45; }
    repaint();
}
void Meter::mouseDown(const juce::MouseEvent&) {
    const_cast<VisData&>(proc.vis()).clipped.store(false);
    holdDb = -60.0f;
}
void Meter::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    const int segs = 30;
    const float barW = b.getWidth() - 64.0f;
    const float sw = barW / float(segs);
    for (int ch = 0; ch < 2; ++ch) {
        const float lv = juce::jmap(juce::Decibels::gainToDecibels(ch == 0 ? l : r, -60.0f), -60.0f, 0.0f, 0.0f, 1.0f);
        const float y = b.getY() + 2.0f + float(ch) * (b.getHeight() * 0.5f);
        for (int i = 0; i < segs; ++i) {
            const bool lit = float(i) < lv * float(segs);
            const juce::Colour c = i >= segs - 2 ? juce::Colour(0xffff5a4a) : (i >= segs - 6 ? kLime : kNeon);
            g.setColour(lit ? c : c.withAlpha(0.09f));
            g.fillRect(b.getX() + float(i) * sw, y, sw - 2.0f, b.getHeight() * 0.5f - 4.0f);
        }
    }
    const bool clip = proc.vis().clipped.load();
    spacedText(g, holdDb <= -59.9f ? "-inf dB" : juce::String(holdDb, 1) + " dB", {b.getRight() - 60.0f, b.getY(), 60.0f, b.getHeight()}, 12.0f,
               clip ? juce::Colour(0xffff5a4a) : kText, 0.02f, juce::Justification::centredRight);
}

// ------------------------------------------------------------------ painel avancado
Advanced::Advanced(VoidProcessor& p) : proc(p) {
    tabs = {
        {"SPACE", {P::erLevel, P::lateLevel, P::distance, P::attack, P::damping, P::roomShape, P::quality, P::pdSync, P::pdDiv}},
        {"FREEZE", {P::freeze, P::freezeMode, P::freezeTrig, P::freezeIso, P::freezeMidi, P::freezeFade, P::freezeMod}},
        {"SHIMMER", {P::shOn, P::shMode, P::shPitch, P::shPitch2, P::shBlend, P::shFeedback, P::shGrain, P::shDrift, P::shLowCut, P::shHighCut, P::shSpread}},
        {"DUCKING", {P::dkOn, P::dkMode, P::dkDetect, P::dkRate, P::dkThresh, P::dkRatio, P::dkKnee, P::dkHold, P::dkHpf, P::dkCurve}},
        {"EQ", {P::eqOn, P::eqSlope, P::eqPos, P::eqLowCut, P::eqLowFreq, P::eqLow, P::eqMidFreq, P::eqMid, P::eqMidQ, P::eqHighFreq, P::eqHigh, P::eqHighCut}},
        {"MODULATION", {P::mdOn, P::mdMode, P::mdShape, P::mdTarget, P::mdSync, P::mdDiv, P::mdRate, P::mdDepth}},
        {"TEXTURE", {P::txOn, P::txMode, P::txEnv, P::txFreeze, P::txDensity, P::txPitch, P::txPitchRand, P::txPos, P::txPosRand, P::txReverse, P::txFeedback}},
        {"REVERSE", {P::rvSync, P::rvDiv, P::rvLookahead, P::rvTime, P::rvAmount, P::rvFadeIn, P::rvFadeOut, P::rvCurve, P::rvFeedback, P::rvMix}},
        {"ANALOG", {P::anOn, P::anMode, P::anComp, P::anDrive, P::anWarmth, P::anTone, P::anMix}},
        {"STEREO", {P::stWidth, P::stSpread, P::stMidSide, P::stRotation, P::stCrossfeed, P::stBalance, P::stLowWidth, P::stLowFreq}},
        {"I/O", {P::mixMode, P::mixLaw, P::killDry, P::wetSolo, P::drySolo, P::protect, P::softClip, P::limiter, P::tailBypass, P::inGain}},
    };
    for (int i = 0; i < int(tabs.size()); ++i) {
        auto* b = tabButtons.add(new juce::TextButton(tabs[size_t(i)].name));
        b->setClickingTogglesState(false);
        b->getProperties().set("fontSize", 10.5f);
        b->onClick = [this, i] { showTab(i); };
        addAndMakeVisible(b);
    }
    close.setTooltip("Fechar os ajustes avancados");
    close.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible(close);
    clear.setTooltip("CLEAR TAIL: apaga a cauda (FREEZE, INFINITE...) com uma descida de 30 ms");
    clear.onClick = [this] { proc.clearTail(); };
    addAndMakeVisible(clear);
    showTab(0);
}
void Advanced::showTab(int t) {
    current = juce::jlimit(0, int(tabs.size()) - 1, t);
    for (int i = 0; i < tabButtons.size(); ++i) tabButtons[i]->setToggleState(i == current, juce::dontSendNotification);
    items.clear();
    labels.clear();
    for (int pid : tabs[size_t(current)].params) {
        const auto& s = spec(pid);
        const juce::String nm = juce::String(s.name).toUpperCase();
        juce::Component* c = nullptr;
        if (s.type == PType::Bool) c = new Toggle(proc, pid, nm, tipFor(pid));
        else if (s.type == PType::Choice) {
            c = new Choice(proc, pid, tipFor(pid));
            auto* l = labels.add(new juce::Label({}, nm));
            l->setFont(uiFont(10.0f, false, 0.1f));
            l->setColour(juce::Label::textColourId, kDim);
            l->getProperties().set("for", pid);
            addAndMakeVisible(l);
        } else c = new Knob(proc, pid, nm, tipFor(pid));
        c->getProperties().set("pid", pid);
        items.add(c);
        addAndMakeVisible(c);
    }
    resized();
    refreshDim();
    repaint();
}
void Advanced::refreshDim() {
    // REVERSE so atua no modo REVERSE; mostra apagado nos outros modos
    const bool revMode = juce::roundToInt(proc.plain(P::space)) == spReverse;
    for (auto* c : items)
        if (auto* k = dynamic_cast<Knob*>(c)) {
            const bool d = tabs[size_t(current)].name == "REVERSE" && !revMode;
            if (k->dimmed != d) { k->dimmed = d; k->repaint(); }
        }
}
void Advanced::resized() {
    const int tw = (getWidth() - 60) / std::max(1, tabButtons.size());
    for (int i = 0; i < tabButtons.size(); ++i) tabButtons[i]->setBounds(12 + i * tw, 12, tw - 4, 26);
    close.setBounds(getWidth() - 42, 12, 30, 26);
    clear.setBounds(16, getHeight() - 40, 120, 26);
    // coluna da esquerda: escolhas e botoes; grade da direita: knobs
    int y = 56;
    int kx = 0, ky = 0;
    for (auto* c : items) {
        const int pid = c->getProperties()["pid"];
        const auto& s = spec(pid);
        if (s.type == PType::Choice) {
            for (auto* l : labels) if (int(l->getProperties()["for"]) == pid) l->setBounds(16, y, 200, 14);
            c->setBounds(16, y + 15, 200, 24);
            y += 46;
        } else if (s.type == PType::Bool) {
            c->setBounds(16, y, 200, 26);
            y += 32;
        } else {
            const int cw = 104, ch = 110;
            const int perRow = std::max(1, (getWidth() - 250) / cw);
            c->setBounds(240 + kx * cw, 58 + ky * (ch + 8), cw - 8, ch);
            if (++kx >= perRow) { kx = 0; ++ky; }
        }
    }
}
void Advanced::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff070a0b));
    g.fillRoundedRectangle(b, 8.0f);
    g.setColour(kNeonDim);
    g.drawRoundedRectangle(b.reduced(0.5f), 8.0f, 1.2f);
    g.setColour(kEdge);
    g.drawVerticalLine(228, 52.0f, b.getBottom() - 52.0f);
    const auto& name = tabs[size_t(current)].name;
    juce::String note;
    if (name == "REVERSE") note = juce::roundToInt(proc.plain(P::space)) == spReverse ? "REVERSE ENGINE ativo" : "Atua so com o SPACE ENGINE em REVERSE";
    if (name == "FREEZE") note = "Nota MIDI no canal do plugin congela (MOMENTARY) ou alterna (LATCH)";
    if (name == "DUCKING") note = juce::String("EXTERNAL usa o sidechain do host") + (proc.sidechainConnected() ? " (conectado)" : " (nao conectado)");
    if (name == "I/O") note = "Latencia: " + juce::String(proc.getLatencySamples()) + " amostras";
    if (note.isNotEmpty()) spacedText(g, note, {150.0f, b.getBottom() - 40.0f, b.getWidth() - 170.0f, 26.0f}, 11.0f, kDim, 0.02f, juce::Justification::centredRight);
}

void Root::paint(juce::Graphics& g) { if (ed) ed->paintRoot(g); }

}  // namespace vui

// ================================================================== EDITOR
using namespace vui;

static void panel(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, bool powerSpace = false) {
    g.setGradientFill(juce::ColourGradient(kPanelA, r.getX(), r.getY(), kPanelB, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 8.0f);
    g.setColour(kEdge);
    g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);
    if (title.isNotEmpty()) spacedText(g, title, {r.getX() + (powerSpace ? 54.0f : 20.0f), r.getY() + 9.0f, 300.0f, 20.0f}, 13.0f, kText, 0.28f);
}

VoidEditor::VoidEditor(VoidProcessor& p)
    : AudioProcessorEditor(p), proc(p), spaces(p), hole(p), duck(p), eq(p), lfoShape(p), lfoTrace(p), grains(p), meter(p), adv(p) {
    setLookAndFeel(&look);
    logo = juce::ImageCache::getFromMemory(BinaryData::epinoxlogo_png, BinaryData::epinoxlogo_pngSize);
    root.ed = this;
    addAndMakeVisible(root);
    auto add = [this](juce::Component& c) { root.addAndMakeVisible(c); };
    auto knob = [&](int pid, const juce::String& label, bool big = false) {
        auto k = std::make_unique<Knob>(proc, pid, label, tipFor(pid), big);
        add(*k);
        return k;
    };
    add(spaces);
    spaces.onOpenDetails = [this] { openAdvanced(0); };
    kSize = knob(P::size, "SIZE");
    kDecay = knob(P::decay, "DECAY", true);
    kPre = knob(P::predelay, "PRE-DELAY");
    add(hole);
    hole.onExpand = [this] { if (adv.isVisible()) closeAdvanced(); else openAdvanced(proc.advancedOpen ? adv.tab() : 0); };
    const std::pair<int, const char*> qs[5] = {{P::gravityOn, "GRAVITY"}, {P::freeze, "FREEZE"}, {P::dkOn, "DUCKING"}, {P::shOn, "SHIMMER"}, {P::txOn, "TEXTURE"}};
    const char* qtips[5] = {"GRAVITY ENGINE liga/desliga", "FREEZE: congela a cauda", "DUCKING: abaixa o WET enquanto o sinal toca",
                            "SHIMMER: pitch shifting dentro da cauda", "TEXTURE: particulas granulares da cauda"};
    for (int i = 0; i < 5; ++i) {
        auto* t = quick.add(new Toggle(proc, qs[i].first, qs[i].second, qtips[i], 10 + i));
        add(*t);
    }
    kGravity = knob(P::gravity, "GRAVITY");
    kDensity = knob(P::density, "DENSITY");
    kDiffusion = knob(P::diffusion, "DIFFUSION");
    kMod = knob(P::modulation, "MODULATION");
    kMix = knob(P::mix, "MIX");
    auto power = [&](int pid, const juce::String& tip) {
        auto t = std::make_unique<Toggle>(proc, pid, "", tip);
        add(*t);
        return t;
    };
    shOn = power(P::shOn, "SHIMMER liga/desliga");
    dkOn = power(P::dkOn, "DUCKING liga/desliga");
    eqOn = power(P::eqOn, "EQUALIZER liga/desliga");
    mdOn = power(P::mdOn, "MODULATION liga/desliga");
    txOn = power(P::txOn, "TEXTURE liga/desliga");
    shPitch = std::make_unique<juce::ComboBox>();   // o parametro e inteiro (-24..+24); a lista mostra os semitons
    shPitch->setTooltip("SHIMMER PITCH: intervalo do pitch shifting (semitons)");
    add(*shPitch);
    mdMode = std::make_unique<Choice>(proc, P::mdMode, "Modo de movimento do espaco");
    add(*mdMode);
    txMode = std::make_unique<Choice>(proc, P::txMode, "Modo da textura granular");
    add(*txMode);
    kShAmt = knob(P::shAmount, "AMOUNT");
    kShTone = knob(P::shTone, "TONE");
    kShMix = knob(P::shMix, "MIX");
    kDkAmt = knob(P::dkAmount, "AMOUNT");
    kDkAtt = knob(P::dkAttack, "ATTACK");
    kDkRel = knob(P::dkRelease, "RELEASE");
    kRate = knob(P::mdRate, "RATE");
    kDepth = knob(P::mdDepth, "DEPTH");
    kTxAmt = knob(P::txAmount, "AMOUNT");
    kTxGrain = knob(P::txGrain, "GRAIN");
    kTxSpread = knob(P::txSpread, "SPREAD");
    kOut = knob(P::outGain, "OUTPUT");
    add(duck);
    duck.setTooltip("Curva do DUCKING (ATTACK / HOLD / RELEASE) e reducao ao vivo");
    add(eq);
    add(lfoShape);
    lfoShape.setTooltip("Forma do LFO (clique para trocar)");
    add(lfoTrace);
    add(grains);
    add(meter);
    meter.setTooltip("Saida L/R (pico). Clique para zerar o aviso de clip");
    // SHIMMER PITCH: menu proprio (o parametro e inteiro)
    {
        for (int st = 24; st >= -24; --st) {
            if (st == 0) continue;
            shPitch->addItem((st > 0 ? "+" : "") + juce::String(st) + " semitones", 1 + (st + 24));
        }
        shPitch->onChange = [this] {
            const int st = shPitch->getSelectedId() - 1 - 24;
            if (shPitch->getSelectedId() <= 0) return;
            proc.setParamPlain(P::shPitch, float(st));
        };
    }
    // rodape
    for (auto* b : {&abA, &abB}) { b->setClickingTogglesState(false); add(*b); }
    abA.onClick = [this] { proc.switchAB(0); };
    abB.onClick = [this] { proc.switchAB(1); };
    abA.setTooltip("Configuracao A (troca suave)");
    abB.setTooltip("Configuracao B (troca suave)");
    abCopy.setTooltip("Copia o slot ativo para o outro");
    abCopy.getProperties().set("fontSize", 10.0f);
    abCopy.onClick = [this] { proc.copyAB(proc.abSlot(), 1 - proc.abSlot()); };
    add(abCopy);
    for (auto* b : {&prev, &next}) { b->getProperties().set("flat", true); add(*b); }
    prev.onClick = [this] { proc.stepPreset(-1); };
    next.onClick = [this] { proc.stepPreset(1); };
    presetName.getProperties().set("flat", true);
    presetName.getProperties().set("fontSize", 15.0f);
    presetName.setTooltip("Presets: familias, favoritos, busca, salvar, renomear, importar, exportar");
    presetName.onClick = [this] { showPresetMenu(); };
    add(presetName);
    save.getProperties().set("glyph", 0);
    dup.getProperties().set("glyph", 1);
    del.getProperties().set("glyph", 2);
    for (auto* b : {&save, &dup, &del}) { b->getProperties().set("flat", true); add(*b); }
    save.setTooltip("SAVE: grava (preset do usuario) ou SAVE AS (preset de fabrica)");
    dup.setTooltip("DUPLICATE: copia o preset atual com outro nome");
    del.setTooltip("DELETE: apaga o preset do usuario");
    save.onClick = [this] {
        if (proc.currentUserPresetPath().isNotEmpty()) {
            juce::String err;
            if (!proc.saveUserPreset(proc.getPresetName(), err)) showMessage("EPINOX VOID FX", err);
        } else {
            textPrompt("Salvar preset", proc.getPresetName() + " (user)", [this](const juce::String& n) {
                juce::String err;
                if (!proc.saveUserPreset(n, err)) showMessage("EPINOX VOID FX", err);
            });
        }
    };
    dup.onClick = [this] {
        juce::String err;
        if (!proc.duplicatePreset(err)) showMessage("EPINOX VOID FX", err);
    };
    del.onClick = [this] {
        if (proc.currentUserPresetPath().isEmpty()) { showMessage("EPINOX VOID FX", "Presets de fabrica nao podem ser apagados."); return; }
        juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, "EPINOX VOID FX", "Apagar o preset \"" + proc.getPresetName() + "\"?", "Apagar",
                                           "Cancelar", this, juce::ModalCallbackFunction::create([this](int r) {
                                               if (r != 1) return;
                                               juce::String err;
                                               if (!proc.deleteCurrentUserPreset(err)) showMessage("EPINOX VOID FX", err);
                                               else proc.resetToDefault();
                                           }));
    };
    clearTail.setTooltip("CLEAR TAIL: apaga a cauda (FREEZE, INFINITE...) com uma descida de 30 ms");
    clearTail.getProperties().set("fontSize", 10.5f);
    clearTail.onClick = [this] { proc.clearTail(); };
    add(clearTail);
    sizeBtn.setTooltip("Tamanho da janela");
    sizeBtn.getProperties().set("fontSize", 10.5f);
    sizeBtn.onClick = [this] {
        juce::PopupMenu m;
        for (int i = 0; i < 5; ++i) m.addItem(1 + i, juce::String(juce::roundToInt(sizes[i] * 100.0f)) + "%", true, std::abs(sizes[i] - proc.uiScale()) < 0.01f);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(sizeBtn), [this](int r) { if (r > 0) setSize(sizes[r - 1]); });
    };
    add(sizeBtn);
    cpuLabel.setFont(uiFont(10.5f, false, 0.05f));
    cpuLabel.setColour(juce::Label::textColourId, kDim);
    cpuLabel.setJustificationType(juce::Justification::centredRight);
    add(cpuLabel);
    adv.onClose = [this] { closeAdvanced(); };
    root.addChildComponent(adv);
    layout();
    setResizable(false, false);
    setSize(proc.uiScale());
    if (proc.advancedOpen) openAdvanced(0);
    refreshPresetLabel();
    lastTick = juce::Time::getMillisecondCounterHiRes();
    startTimerHz(30);
}

VoidEditor::~VoidEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void VoidEditor::setSize(float scale) {
    proc.setUiScale(scale);
    sizeBtn.setButtonText(juce::String(juce::roundToInt(proc.uiScale() * 100.0f)) + "%");
    AudioProcessorEditor::setSize(juce::roundToInt(float(kBaseW) * proc.uiScale()), juce::roundToInt(float(kBaseH) * proc.uiScale()));
}

void VoidEditor::resized() {
    root.setBounds(0, 0, kBaseW, kBaseH);
    root.setTransform(juce::AffineTransform::scale(float(getWidth()) / float(kBaseW), float(getHeight()) / float(kBaseH)));
}

void VoidEditor::layout() {
    spaces.setBounds(42, 172, 308, 210);
    kSize->setBounds(47, 448, 82, 110);
    kDecay->setBounds(140, 432, 120, 150);
    kPre->setBounds(272, 448, 86, 110);
    hole.setBounds(381, 152, 636, 272);
    const int qx[5] = {402, 523, 644, 765, 886};
    for (int i = 0; i < 5; ++i) quick[i]->setBounds(qx[i], 428, 113, 31);
    const int kx[5] = {456, 577, 700, 821, 947};
    const std::unique_ptr<Knob>* row[5] = {&kGravity, &kDensity, &kDiffusion, &kMod, &kMix};
    for (int i = 0; i < 5; ++i) (*row[i])->setBounds(kx[i] - 44, 476, 88, 112);
    // direita
    shOn->setBounds(1046, 148, 26, 26);
    shPitch->setBounds(1066, 178, 166, 22);
    kShAmt->setBounds(1113 - 38, 206, 76, 86);
    kShTone->setBounds(1229 - 38, 206, 76, 86);
    kShMix->setBounds(1347 - 38, 206, 76, 86);
    dkOn->setBounds(1046, 311, 26, 26);
    kDkAmt->setBounds(1082 - 36, 340, 72, 74);
    kDkAtt->setBounds(1162 - 36, 340, 72, 74);
    kDkRel->setBounds(1242 - 36, 340, 72, 74);
    duck.setBounds(1284, 340, 122, 64);
    eqOn->setBounds(1046, 432, 26, 26);
    eq.setBounds(1050, 458, 356, 76);
    // baixo
    mdOn->setBounds(44, 613, 26, 26);
    mdMode->setBounds(56, 640, 172, 22);
    lfoShape.setBounds(56, 664, 172, 58);
    kRate->setBounds(276 - 34, 640, 68, 82);
    kDepth->setBounds(346 - 34, 640, 68, 82);
    lfoTrace.setBounds(388, 636, 130, 84);
    txOn->setBounds(556, 613, 26, 26);
    txMode->setBounds(567, 640, 178, 22);
    kTxAmt->setBounds(622 - 36, 664, 72, 62);
    kTxGrain->setBounds(711 - 36, 664, 72, 62);
    kTxSpread->setBounds(793 - 36, 664, 72, 62);
    grains.setBounds(838, 634, 202, 88);
    meter.setBounds(1096, 657, 200, 30);
    kOut->setBounds(1330, 626, 76, 98);
    // rodape
    abCopy.setBounds(176, 752, 46, 28);
    abA.setBounds(226, 752, 54, 28);
    abB.setBounds(284, 752, 54, 28);
    prev.setBounds(540, 752, 32, 30);
    presetName.setBounds(574, 750, 270, 34);
    next.setBounds(846, 752, 32, 30);
    save.setBounds(892, 752, 32, 30);
    dup.setBounds(932, 752, 32, 30);
    del.setBounds(972, 752, 32, 30);
    clearTail.setBounds(1066, 752, 104, 28);
    sizeBtn.setBounds(1178, 752, 58, 28);
    cpuLabel.setBounds(1244, 752, 172, 28);
    adv.setBounds(379, 140, 1037, 453);
}

void VoidEditor::openAdvanced(int tab) {
    adv.showTab(tab);
    adv.setVisible(true);
    adv.toFront(false);
    proc.advancedOpen = true;
}
void VoidEditor::closeAdvanced() {
    adv.setVisible(false);
    proc.advancedOpen = false;
}

void VoidEditor::paintRoot(juce::Graphics& g) {
    const auto full = juce::Rectangle<float>(0, 0, float(kBaseW), float(kBaseH));
    g.fillAll(kBg);
    // brilho verde no alto (atras do logo) e textura rochosa nos cantos
    g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.10f), 720, 0, juce::Colours::transparentBlack, 720, 260, true));
    g.fillEllipse(420, -200, 600, 380);
    juce::Random r(42);
    for (int corner = 0; corner < 4; ++corner) {
        const bool right = corner & 1, bottom = corner & 2;
        for (int i = 0; i < 380; ++i) {
            const float u = r.nextFloat(), v = r.nextFloat();
            const float d = u * u + v * v;
            if (d > 1.0f || r.nextFloat() > (1.0f - d) * 0.9f) continue;
            const float x = right ? full.getRight() - u * 260.0f : u * 260.0f;
            const float y = bottom ? full.getBottom() - v * 120.0f : v * 120.0f;
            g.setColour(juce::Colour(0xff9aa7a2).withAlpha(0.05f + 0.18f * (1.0f - d) * r.nextFloat()));
            g.fillRect(x, y, 1.0f + 2.0f * r.nextFloat(), 1.0f);
        }
    }
    // cabecalho: textos laterais com cantoneiras
    g.setColour(kText.withAlpha(0.85f));
    g.drawLine(52, 80, 82, 80, 1.3f);
    g.drawLine(52, 80, 52, 102, 1.3f);
    spacedText(g, "ATMOSPHERIC REVERB ENGINE", {94, 78, 360, 16}, 12.0f, kText, 0.62f);
    g.drawLine(1358, 80, 1388, 80, 1.3f);
    g.drawLine(1388, 80, 1388, 102, 1.3f);
    spacedText(g, "BEYOND THE SPACE", {990, 78, 356, 16}, 12.0f, kText, 0.62f, juce::Justification::centredRight);
    // logo EPINOX (original, sem redesenhar) + VOID FX com as letras finas da marca
    {
        const float lw = 340.0f, lh = lw / brand::kLogoAspect;
        const juce::Rectangle<float> la(720.0f - lw * 0.5f, 6.0f, lw, lh);
        if (logo.isValid()) {
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(logo, la, juce::RectanglePlacement::stretchToFit);
        }
        const float ty = la.getBottom() + 6.0f, th = 20.0f;
        brand::drawThinTitle(g, "VOID", "FX", 620.0f, ty, 200.0f, th, juce::Colour(0xfff1f4f2), kNeon);
        g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.0f), 470, 0, kNeon.withAlpha(0.8f), 600, 0, false));
        g.fillRect(470.0f, ty + th * 0.5f, 132.0f, 1.2f);
        g.setGradientFill(juce::ColourGradient(kNeon.withAlpha(0.8f), 838, 0, kNeon.withAlpha(0.0f), 970, 0, false));
        g.fillRect(838.0f, ty + th * 0.5f, 132.0f, 1.2f);
    }
    // paineis
    panel(g, {28, 140, 336, 255}, "SPACE ENGINE");
    panel(g, {28, 405, 336, 188}, "DECAY & SIZE");
    panel(g, {379, 140, 640, 327}, "");
    panel(g, {379, 467, 640, 126}, "");
    panel(g, {1035, 140, 381, 155}, "SHIMMER", true);
    panel(g, {1035, 305, 381, 109}, "DUCKING", true);
    panel(g, {1035, 424, 381, 168}, "EQUALIZER", true);
    panel(g, {31, 605, 495, 123}, "MODULATION", true);
    panel(g, {543, 605, 507, 123}, "TEXTURE", true);
    panel(g, {1066, 605, 350, 123}, "OUTPUT");
    panel(g, {417, 744, 607, 44}, "");
    spacedText(g, "PRESETS", {436, 752, 100, 28}, 12.5f, kText, 0.3f);
    // EQ: nomes e valores
    {
        const std::pair<const char*, int> eqLab[5] = {{"LOW CUT", P::eqLowCut}, {"LOW", P::eqLow}, {"MID", P::eqMid}, {"HIGH", P::eqHigh}, {"HIGH CUT", P::eqHighCut}};
        const float cx[5] = {1086, 1160, 1228, 1294, 1373};
        for (int i = 0; i < 5; ++i) {
            spacedText(g, eqLab[i].first, {cx[i] - 40, 543, 80, 14}, 10.5f, kText, 0.06f, juce::Justification::centred);
            spacedText(g, proc.param(eqLab[i].second)->getCurrentValueAsText(), {cx[i] - 40, 562, 80, 14}, 11.0f, juce::Colour(0xffc9d4ce), 0.0f, juce::Justification::centred);
        }
    }
    // modo ativo em destaque no topo do visualizador
    {
        static const char* names[kNumSpaces] = {"DARK SPACE", "INFINITE", "SHIMMER", "BLACK HOLE", "CINEMATIC", "REVERSE", "ANALOG"};
        spacedText(g, names[juce::jlimit(0, kNumSpaces - 1, juce::roundToInt(proc.plain(P::space)))], {396, 156, 260, 16}, 10.5f, kNeon.withAlpha(0.8f), 0.35f);
    }
}

void VoidEditor::refreshPresetLabel() {
    const auto n = proc.getPresetName() + (proc.isFavourite(proc.getPresetName()) ? "  *" : "");
    if (n != lastPreset) { lastPreset = n; presetName.setButtonText(n); }
    abA.setToggleState(proc.abSlot() == 0, juce::dontSendNotification);
    abB.setToggleState(proc.abSlot() == 1, juce::dontSendNotification);
    del.setEnabled(proc.currentUserPresetPath().isNotEmpty());
    // SHIMMER PITCH: mostra o valor atual
    const int st = juce::roundToInt(proc.plain(P::shPitch));
    const int id = st == 0 ? 0 : st + 24 + 1;
    if (shPitch->getSelectedId() != id) {
        if (id == 0) shPitch->setText("0 semitones", juce::dontSendNotification);
        else shPitch->setSelectedId(id, juce::dontSendNotification);
    }
}

void VoidEditor::timerCallback() {
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double dt = juce::jlimit(0.0, 0.1, (now - lastTick) * 0.001);
    lastTick = now;
    tickAll(dt);
}

void VoidEditor::tickAll(double dt) {
    ++frame;
    if (!adv.isVisible()) hole.tick(dt);
    grains.tick(dt);
    meter.tick();
    duck.push(proc.vis().duckDb.load());
    duck.repaint();
    lfoTrace.push(proc.plain(P::mdOn) > 0.5f ? proc.vis().lfo.load() : 0.0f);
    lfoTrace.repaint();
    refreshPresetLabel();
    // modulos desligados aparecem apagados
    auto dimIf = [](Knob& k, bool d) { if (k.dimmed != d) { k.dimmed = d; k.repaint(); } };
    const bool sh = proc.plain(P::shOn) > 0.5f, dk = proc.plain(P::dkOn) > 0.5f, md = proc.plain(P::mdOn) > 0.5f, tx = proc.plain(P::txOn) > 0.5f;
    for (auto* k : {kShAmt.get(), kShTone.get(), kShMix.get()}) dimIf(*k, !sh);
    for (auto* k : {kDkAmt.get(), kDkAtt.get(), kDkRel.get()}) dimIf(*k, !dk);
    for (auto* k : {kRate.get(), kDepth.get()}) dimIf(*k, !md);
    for (auto* k : {kTxAmt.get(), kTxGrain.get(), kTxSpread.get()}) dimIf(*k, !tx);
    dimIf(*kGravity, proc.plain(P::gravityOn) < 0.5f);
    if (frame % 3 == 0) { spaces.repaint(); lfoShape.repaint(); eq.repaint(); root.repaint(1035, 540, 381, 40); root.repaint(381, 150, 300, 24); }
    if (adv.isVisible()) adv.refreshDim();
    if (frame % 15 == 0)
        cpuLabel.setText("CPU " + juce::String(proc.cpuLoad() * 100.0f, 1) + "%  |  v" + JucePlugin_VersionString, juce::dontSendNotification);
}

void VoidEditor::textPrompt(const juce::String& title, const juce::String& initial, std::function<void(const juce::String&)> done) {
    auto* w = new juce::AlertWindow("EPINOX VOID FX", title, juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("t", initial);
    w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([w, done](int r) {
        if (r == 1) done(w->getTextEditorContents("t"));
    }), true);
}

void VoidEditor::showMessage(const juce::String& title, const juce::String& msg) {
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, title, msg);
}

void VoidEditor::showPresetMenu() {
    juce::PopupMenu m;
    const int cur = proc.currentFactoryIndex();
    // familias
    for (int f = 0; f < kNumFamilies; ++f) {
        juce::PopupMenu sub;
        for (int i = 0; i < kNumFactoryPresets; ++i)
            if (kFactoryPresets[i].family == f) sub.addItem(1 + i, kFactoryPresets[i].name, true, i == cur);
        m.addSubMenu(kFamilyNames[f], sub);
    }
    const auto users = proc.userPresetFiles();
    juce::PopupMenu um;
    for (int i = 0; i < users.size(); ++i) um.addItem(1000 + i, users[i].getFileNameWithoutExtension(), true, users[i].getFullPathName() == proc.currentUserPresetPath());
    if (users.isEmpty()) um.addItem(-1, "(nenhum)", false);
    m.addSubMenu("USER PRESETS", um);
    juce::PopupMenu fm;
    for (int i = 0; i < kNumFactoryPresets; ++i)
        if (proc.isFavourite(kFactoryPresets[i].name)) fm.addItem(1 + i, kFactoryPresets[i].name);
    for (int i = 0; i < users.size(); ++i)
        if (proc.isFavourite(users[i].getFileNameWithoutExtension())) fm.addItem(1000 + i, users[i].getFileNameWithoutExtension());
    if (fm.getNumItems() == 0) fm.addItem(-1, "(marque com 'Favorito')", false);
    m.addSubMenu("FAVORITOS", fm);
    m.addSeparator();
    m.addItem(2001, "Buscar...");
    m.addItem(2002, proc.isFavourite(proc.getPresetName()) ? "Tirar dos favoritos" : "Favorito");
    m.addItem(2003, "Save As...");
    m.addItem(2004, "Rename...", proc.currentUserPresetPath().isNotEmpty());
    m.addItem(2005, "Duplicate");
    m.addItem(2006, "Reset (Epinox Default)");
    m.addItem(2007, "Import...");
    m.addItem(2008, "Export...");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetName), [this, users](int r) {
        if (r <= 0) return;
        if (r < 1000) { proc.loadFactoryPreset(r - 1); return; }
        if (r < 2000) { if (r - 1000 < users.size()) proc.loadUserPreset(users[r - 1000]); return; }
        juce::String err;
        switch (r) {
            case 2001:
                textPrompt("Buscar preset (nome, familia ou categoria):", "", [this, users](const juce::String& q) {
                    juce::PopupMenu res;
                    const auto ql = q.trim().toLowerCase();
                    for (int i = 0; i < kNumFactoryPresets; ++i) {
                        const juce::String hay = (juce::String(kFactoryPresets[i].name) + " " + kFamilyNames[kFactoryPresets[i].family] + " " + kFactoryPresets[i].tags).toLowerCase();
                        if (ql.isEmpty() || hay.contains(ql)) res.addItem(1 + i, kFactoryPresets[i].name);
                    }
                    for (int i = 0; i < users.size(); ++i)
                        if (ql.isEmpty() || users[i].getFileNameWithoutExtension().toLowerCase().contains(ql)) res.addItem(1000 + i, users[i].getFileNameWithoutExtension());
                    if (res.getNumItems() == 0) res.addItem(-1, "(nada encontrado)", false);
                    res.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetName), [this, users](int k) {
                        if (k > 0 && k < 1000) proc.loadFactoryPreset(k - 1);
                        else if (k >= 1000 && k - 1000 < users.size()) proc.loadUserPreset(users[k - 1000]);
                    });
                });
                break;
            case 2002: proc.toggleFavourite(proc.getPresetName()); break;
            case 2003:
                textPrompt("Nome do preset:", proc.getPresetName(), [this](const juce::String& n) {
                    juce::String e;
                    if (!proc.saveUserPreset(n, e)) showMessage("EPINOX VOID FX", e);
                });
                break;
            case 2004:
                textPrompt("Novo nome:", proc.getPresetName(), [this](const juce::String& n) {
                    juce::String e;
                    if (!proc.renameUserPreset(n, e)) showMessage("EPINOX VOID FX", e);
                });
                break;
            case 2005: if (!proc.duplicatePreset(err)) showMessage("EPINOX VOID FX", err); break;
            case 2006: proc.resetToDefault(); break;
            case 2007:
            case 2008: {
                chooser = std::make_shared<juce::FileChooser>(r == 2007 ? "Importar preset" : "Exportar preset", VoidProcessor::userPresetDirectory(), "*.epxvoid");
                const int fcFlags = r == 2007 ? juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                            : juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting;
                chooser->launchAsync(fcFlags, [this, r](const juce::FileChooser& fc) {
                    auto f = fc.getResult();
                    if (f == juce::File()) return;
                    juce::String e;
                    if (r == 2007) { if (!proc.importPreset(f, e)) showMessage("EPINOX VOID FX", e); }
                    else {
                        if (!f.hasFileExtension("epxvoid")) f = f.withFileExtension("epxvoid");
                        if (!proc.exportPreset(f)) showMessage("EPINOX VOID FX", "Nao foi possivel gravar " + f.getFullPathName());
                    }
                });
                break;
            }
            default: break;
        }
    });
}
