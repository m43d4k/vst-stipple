#include "PluginEditor.h"

#include <BinaryData.h>

namespace stipple
{
namespace
{
const juce::Colour background(0xff16191b);
const juce::Colour panelColor(0xff202427);
const juce::Colour border(0xff393f42);
const juce::Colour textColor(0xffeef1ed);
const juce::Colour secondary(0xffb6c0bb);
const juce::Colour accent(0xffc4e783);
const juce::Colour warning(0xfff2b77f);

enum PanelIndex { midiPanel, soundPanel, pitchPanel, errorPanel, outPanel };
constexpr int knobDiameter = 36;
constexpr int knobCaptionHeight = 17;
constexpr int knobValueHeight = 19;

void configureLabel(juce::Label& label, const juce::String& text, juce::Justification position)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::FontOptions(13.0f));
    label.setJustificationType(position);
    label.setColour(juce::Label::textColourId, secondary);
}

juce::Rectangle<int> panelContents(juce::Rectangle<int> area)
{
    return area.reduced(12, 19);
}
}

void PluginEditor::EditorLookAndFeel::drawRotarySlider(juce::Graphics& graphics, int x, int y, int width, int height,
                                                      float position, float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = Bounds(x, y, width, height).toFloat().reduced(10.0f);
    const auto radius = juce::jmin(static_cast<float>(knobDiameter), bounds.getWidth(), bounds.getHeight()) * 0.5f;
    if (radius <= 0.0f)
        return;

    const auto centre = bounds.getCentre();
    const auto strokeWidth = juce::jmin(5.0f, radius * 0.5f);
    const auto capRadius = strokeWidth * 0.5f;
    const auto arcRadius = radius - capRadius;
    const juce::PathStrokeType stroke(strokeWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path track;
    track.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    graphics.setColour(slider.findColour(juce::Slider::rotarySliderOutlineColourId));
    graphics.strokePath(track, stroke);

    if (slider.isEnabled())
    {
        const auto valueAngle = startAngle + position * (endAngle - startAngle);
        const auto innerRadius = radius - strokeWidth;
        const auto startCap = centre.getPointOnCircumference(arcRadius, startAngle);
        juce::Path indicator;
        // Joining the two arcs at the value angle makes the moving tip flat.
        indicator.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, valueAngle, true);
        indicator.addCentredArc(centre.x, centre.y, innerRadius, innerRadius, 0.0f, valueAngle, startAngle, false);
        indicator.addCentredArc(startCap.x, startCap.y, capRadius, capRadius, 0.0f,
                                startAngle - juce::MathConstants<float>::pi, startAngle, false);
        indicator.closeSubPath();
        graphics.setColour(slider.findColour(juce::Slider::rotarySliderFillColourId));
        graphics.fillPath(indicator);
    }
}

void PluginEditor::EditorLookAndFeel::drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button,
                                                      bool highlighted, bool pressed)
{
    const auto track = button.getLocalBounds().toFloat().reduced(1.0f);
    const auto radius = track.getWidth() * 0.5f;
    const auto on = button.getToggleState();
    const auto fill = on ? accent : background;
    const auto outline = on ? accent : border;

    graphics.setColour(pressed ? fill.darker(0.15f) : fill);
    graphics.fillRoundedRectangle(track, radius);
    graphics.setColour(highlighted || button.hasKeyboardFocus(false) ? textColor : outline);
    graphics.drawRoundedRectangle(track, radius, 1.0f);

    auto thumbBounds = track.reduced(2.0f, 3.0f);
    const auto thumbSize = thumbBounds.getWidth();
    graphics.setColour(on ? background : secondary);
    graphics.fillEllipse(on ? thumbBounds.removeFromTop(thumbSize) : thumbBounds.removeFromBottom(thumbSize));
}

PluginEditor::PluginEditor(PluginProcessor& processorToEdit)
    : AudioProcessorEditor(processorToEdit), owner(processorToEdit),
      footerLogo(juce::Drawable::createFromImageData(BinaryData::footerlogo_svg, BinaryData::footerlogo_svgSize))
{
    if (footerLogo != nullptr)
        footerLogo->replaceColour(juce::Colours::black, secondary);

    theme.setColour(juce::Slider::rotarySliderFillColourId, accent);
    theme.setColour(juce::Slider::rotarySliderOutlineColourId, border);
    theme.setColour(juce::Slider::textBoxTextColourId, textColor);
    theme.setColour(juce::Slider::textBoxBackgroundColourId, background);
    theme.setColour(juce::Label::outlineWhenEditingColourId, juce::Colours::transparentBlack);
    theme.setColour(juce::ComboBox::backgroundColourId, background);
    theme.setColour(juce::ComboBox::outlineColourId, border);
    theme.setColour(juce::ComboBox::textColourId, textColor);
    setLookAndFeel(&theme);

    addChoice(Parameter::mode, mode, modeCaption, { "Trigger", "Gate" });
    modeAttachment = std::make_unique<Attachment::ComboBoxAttachment>(owner.state, describe(Parameter::mode).id, mode);

    const auto& envelope = describe(Parameter::pitchEnvelope);
    pitchEnvelope.setButtonText(envelope.name);
    configureLabel(envelopeCaption, envelope.name, juce::Justification::centred);
    addAndMakeVisible(envelopeCaption);
    addAndMakeVisible(pitchEnvelope);
    envelopeAttachment = std::make_unique<Attachment::ButtonAttachment>(owner.state, envelope.id, pitchEnvelope);

    addKnob(Parameter::sineMix, "Mix");
    addKnob(Parameter::sineAttack, "Attack");
    addKnob(Parameter::sineDecay, "Decay");
    addKnob(Parameter::pulseMix, "Mix");
    addKnob(Parameter::pulseAttack, "Attack");
    addKnob(Parameter::pulseDecay, "Decay");
    addKnob(Parameter::pulseWidth, "Width");
    addKnob(Parameter::noiseMix, "Mix");
    addKnob(Parameter::noiseAttack, "Attack");
    addKnob(Parameter::noiseDecay, "Decay");
    addKnob(Parameter::noiseColor, "Color");
    addKnob(Parameter::pitch, "Pitch");
    addKnob(Parameter::detune, "Detune");
    addKnob(Parameter::pitchAmount, "Amount");
    addKnob(Parameter::pitchDecay, "Decay");
    addKnob(Parameter::probability, "Probability");
    addKnob(Parameter::jitter, "Jitter");
    addKnob(Parameter::output, "Output");

    configureLabel(overflowNotice, {}, juce::Justification::centredLeft);
    overflowNotice.setFont(juce::FontOptions(11.0f));
    overflowNotice.setColour(juce::Label::textColourId, warning);
    addAndMakeVisible(overflowNotice);
    setSize(820, 520);
    timerCallback();
    startTimerHz(20);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PluginEditor::addChoice(Parameter parameter, juce::ComboBox& choice, juce::Label& caption,
                             std::initializer_list<const char*> items)
{
    choice.setName(describe(parameter).name);
    int id = 1;
    for (const auto* item : items)
        choice.addItem(item, id++);
    configureLabel(caption, describe(parameter).name, juce::Justification::centredLeft);
    addAndMakeVisible(caption);
    addAndMakeVisible(choice);
}

void PluginEditor::addKnob(Parameter parameter, const char* caption)
{
    auto knob = std::make_unique<Knob>();
    const auto& info = describe(parameter);
    knob->slider.setName(info.name);
    knob->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob->slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    knob->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, knobValueHeight);
    knob->slider.setTextValueSuffix(*info.unit == '\0' ? juce::String() : juce::String(" ") + info.unit);
    configureLabel(knob->caption, caption, juce::Justification::centred);
    knob->attachment = std::make_unique<Attachment::SliderAttachment>(owner.state, info.id, knob->slider);
    addAndMakeVisible(knob->caption);
    addAndMakeVisible(knob->slider);
    knobs[indexOf(parameter)] = std::move(knob);
}

void PluginEditor::placeKnob(Parameter parameter, Bounds bounds)
{
    auto& knob = *knobs[indexOf(parameter)];
    knob.caption.setBounds(bounds.removeFromTop(knobCaptionHeight));
    knob.slider.setBounds(bounds.withSizeKeepingCentre(76, bounds.getHeight()));
}

void PluginEditor::placeRow(Bounds bounds, std::initializer_list<Parameter> parameters)
{
    const auto width = bounds.getWidth() / static_cast<int>(parameters.size());
    for (auto parameter : parameters)
        placeKnob(parameter, bounds.removeFromLeft(width));
}

void PluginEditor::resized()
{
    auto area = getLocalBounds().reduced(14);
    auto left = area.removeFromLeft(186);
    area.removeFromLeft(12);

    panels[soundPanel] = area.removeFromTop(350);
    area.removeFromTop(12);
    panels[outPanel] = area.removeFromRight(112);
    area.removeFromRight(12);
    panels[pitchPanel] = area;

    panels[errorPanel] = left.removeFromBottom(panels[pitchPanel].getHeight());
    left.removeFromBottom(12);
    panels[midiPanel] = left.removeFromBottom(118);
    footerLogoBounds = left.withSizeKeepingCentre(136, 120).translated(0, -24);

    auto midiArea = panelContents(panels[midiPanel]);
    modeCaption.setBounds(midiArea.removeFromTop(18));
    mode.setBounds(midiArea.removeFromTop(26));
    midiArea.removeFromTop(4);
    overflowNotice.setBounds(midiArea.removeFromTop(18));
    placeRow(panelContents(panels[errorPanel]), { Parameter::probability, Parameter::jitter });
    placeRow(panelContents(panels[outPanel]), { Parameter::output });

    auto sound = panelContents(panels[soundPanel]);
    constexpr int soundColumnCount = 5;
    const auto soundColumnWidth = sound.getWidth() / soundColumnCount;
    sound = sound.withSizeKeepingCentre(soundColumnWidth * soundColumnCount, sound.getHeight());
    soundLabelBounds = sound.removeFromLeft(soundColumnWidth);
    const auto rowHeight = sound.getHeight() / 3;
    const auto sineRow = sound.removeFromTop(rowHeight).reduced(0, 2);
    placeRow(sineRow.withTrimmedRight(soundColumnWidth), { Parameter::sineMix, Parameter::sineAttack, Parameter::sineDecay });
    placeRow(sound.removeFromTop(rowHeight).reduced(0, 2), { Parameter::pulseMix, Parameter::pulseAttack, Parameter::pulseDecay, Parameter::pulseWidth });
    placeRow(sound.reduced(0, 2), { Parameter::noiseMix, Parameter::noiseAttack, Parameter::noiseDecay, Parameter::noiseColor });

    auto pitch = panelContents(panels[pitchPanel]);
    const auto column = pitch.getWidth() / 5;
    placeKnob(Parameter::pitch, pitch.removeFromLeft(column));
    placeKnob(Parameter::detune, pitch.removeFromLeft(column));
    auto envelope = pitch.removeFromLeft(column);
    envelopeCaption.setBounds(envelope.removeFromTop(knobCaptionHeight));
    const auto controlCentre = envelope.withTrimmedBottom(knobValueHeight).getCentre();
    pitchEnvelope.setBounds(Bounds(16, 37).withCentre(controlCentre));
    placeRow(pitch, { Parameter::pitchAmount, Parameter::pitchDecay });
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(background);
    if (footerLogo != nullptr)
        footerLogo->drawWithin(graphics, footerLogoBounds.toFloat(), juce::RectanglePlacement::centred, 1.0f);

    for (const auto& panel : panels)
    {
        graphics.setColour(panelColor);
        graphics.fillRoundedRectangle(panel.toFloat(), 6.0f);
        graphics.setColour(border);
        graphics.drawRoundedRectangle(panel.toFloat().reduced(0.5f), 6.0f, 1.0f);
    }

    auto rows = soundLabelBounds;
    const auto rowHeight = rows.getHeight() / 3;
    graphics.setColour(textColor);
    graphics.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    for (const auto* source : { "Sine", "Pulse", "Noise" })
        graphics.drawText(source, rows.removeFromTop(rowHeight), juce::Justification::centred);
}

void PluginEditor::timerCallback()
{
    const bool gate = owner.isGateMode();
    if (gate != displayingGate)
    {
        displayingGate = gate;
        for (const auto parameter : { Parameter::sineDecay, Parameter::pulseDecay, Parameter::noiseDecay })
        {
            auto& knob = *knobs[indexOf(parameter)];
            knob.caption.setText(gate ? "Release" : "Decay", juce::dontSendNotification);
            knob.slider.setName(gate ? juce::String(describe(parameter).name).replace("Decay", "Release") : describe(parameter).name);
        }
    }
    const auto count = owner.getGateOverflowCount();
    overflowNotice.setText(count > 0 ? "Gate capacity exceeded" : "", juce::dontSendNotification);
}
}
