#include "PluginProcessor.h"
#include "PluginEditor.h"

// Layout (window 640x360, padding 16 -> inner 608x328, y 16..344):
//   title            y 16..46   (30)
//   gap 6
//   preset row       y 52..80   (28): Preset label 56 + gap 6 + combo
//                        200, gap 8, A button 26 + gap 4 + copy button
//                        28 + gap 4 + B button 26, ON toggle 76 on the
//                        right
//                        = 56+6+200+8+26+4+28+4+26+76 = 434 <= 608
//                        (slack 174 between the B button and ON; the
//                        copy button fits into the old slack, so no
//                        other element had to shrink)
//   gap 10
//   row A            y 90..240  (150): Decay column 200 wide on the left,
//                        then Mix / Output / Width, 3 x 132 wide
//                        (each: label 20 + slider 130)
//   gap 6
//   row B            y 246..344 (98): Pre-Delay / Damping / Bass Decay /
//                        Low Cut / High Cut, 5 x 121 wide (5*121 = 605 <= 608;
//                        each: label 18 + slider 80)
//   version label    y 345..359, right-aligned, below the content area,
//                        so it can never overlap a knob.

// Preset menu item IDs (v1.1): factory presets keep the menu IDs
// they had as an attached control (1..10; IDs 1..5 are the original
// v1.0 presets, 6..10 appended 2026-12-04), user presets are
// 100 + index into userPresetNames, and the menu actions are:
namespace
{
constexpr int userPresetIdBase = 100;
constexpr int saveUserPresetId = 9001;
constexpr int deleteUserPresetId = 9002;
const juce::StringArray factoryPresetNames { "Init", "Vocal Plate", "Snare Plate", "Long Plate", "Dark Vintage",
                                             "Short Plate", "Bright Air", "Warm Vocal", "Huge Plate", "Lo-Fi Plate" };
} // namespace

SimplePlateAudioProcessorEditor::SimplePlateAudioProcessorEditor (SimplePlateAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();

    titleLabel.setText ("ReviVerb 140", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);

    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    // Plain button trigger (see PresetMenuButton in the header):
    // onClick -> openPresetMenu(), no latched popup state anywhere,
    // so the menu opens on every click and re-selecting the shown
    // preset re-applies it.
    presetBox.onClick = [this] { openPresetMenu(); };

    // A/B comparison buttons: the active slot is lit. Switching
    // auto-keeps the edits of the slot being left (processor side).
    for (auto* button : { &abButtonA, &abButtonB })
    {
        button->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        button->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        button->setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        button->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (*button);
    }
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };

    // Copy A -> B sits between the slot buttons. It only copies the
    // stored snapshot; the active slot and the sound do not change.
    // ">" ASCII at 28 px wide - do NOT use the U+2192 arrow glyph:
    // it rendered as "..." in Studio One (standing rule).
    abCopyButton.setButtonText (">");
    abCopyButton.setTitle ("Copy A to B");
    abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
    abCopyButton.setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);

    updateABButtons();

    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    const bool effectOn = apvts.getRawParameterValue (SimplePlateAudioProcessor::bypassParameterID)->load() < 0.5f;
    powerToggle.setToggleState (effectOn, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (SimplePlateAudioProcessor::bypassParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f));
            param->endChangeGesture();
        }
    };
    addAndMakeVisible (powerToggle);

    setupRotarySlider (decaySlider.slider, decaySlider.label, "Decay", 90, 20);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 84, 20);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 84, 20);
    setupRotarySlider (widthSlider.slider, widthSlider.label, "Width", 84, 20);
    setupRotarySlider (preDelaySlider.slider, preDelaySlider.label, "Pre-Delay", 78, 16);
    setupRotarySlider (dampingSlider.slider, dampingSlider.label, "Damping", 78, 16);
    setupRotarySlider (bassDecaySlider.slider, bassDecaySlider.label, "Bass Decay", 78, 16);
    setupRotarySlider (lowCutSlider.slider, lowCutSlider.label, "Low Cut", 78, 16);
    setupRotarySlider (highCutSlider.slider, highCutSlider.label, "High Cut", 78, 16);

    decayAttachment     = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::decayParameterID, decaySlider.slider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment    = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::outputParameterID, outputSlider.slider);
    widthAttachment     = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::widthParameterID, widthSlider.slider);
    preDelayAttachment  = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::preDelayParameterID, preDelaySlider.slider);
    dampingAttachment   = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::dampingParameterID, dampingSlider.slider);
    bassDecayAttachment = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::bassDecayParameterID, bassDecaySlider.slider);
    lowCutAttachment    = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::lowCutParameterID, lowCutSlider.slider);
    highCutAttachment   = std::make_unique<SliderAttachment> (apvts, SimplePlateAudioProcessor::highCutParameterID, highCutSlider.slider);

    // Version from the project definition (CMake project VERSION via
    // ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);

    setSize (640, 360);
    startTimerHz (10);
}
SimplePlateAudioProcessorEditor::~SimplePlateAudioProcessorEditor() { stopTimer(); }

void SimplePlateAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label,
                                                         const juce::String& name, int textBoxWidth, int textBoxHeight)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, textBoxWidth, textBoxHeight);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff4da3ff));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

//==============================================================================
// Preset menu: factory presets, then "User: <name>" items below a
// separator, then the Save / Delete actions - all in the one menu,
// exactly like ReviVerb 480.

void SimplePlateAudioProcessorEditor::openPresetMenu()
{
    // The editor's own preset menu, with the currently shown item
    // ticked. A PopupMenu reports every chosen id - including the
    // currently shown preset - and reports 0 when dismissed, so
    // re-selecting applies and cancelling changes nothing. Reached
    // from a plain button click with no ComboBox menuActive latch
    // in between (see the header), so it runs on every click.
    userPresetNames = audioProcessor.getUserPresetNames();
    juce::PopupMenu menu;
    const int currentId = currentPresetMenuId();
    for (int i = 0; i < factoryPresetNames.size(); ++i)
        menu.addItem (i + 1, factoryPresetNames[i], true, currentId == i + 1);

    if (! userPresetNames.isEmpty())
    {
        menu.addSeparator();
        for (int i = 0; i < userPresetNames.size(); ++i)
            menu.addItem (userPresetIdBase + i, "User: " + userPresetNames[i], true,
                          currentId == userPresetIdBase + i);
    }

    menu.addSeparator();
    menu.addItem (saveUserPresetId, "Save User Preset...");
    if (currentUserPresetName.isNotEmpty() && userPresetNames.contains (currentUserPresetName))
        menu.addItem (deleteUserPresetId, "Delete User Preset");

    ++presetMenuOpenCount;
    juce::Component::SafePointer<SimplePlateAudioProcessorEditor> safeThis (this);
    auto callback = [safeThis] (int result)
    {
        if (auto* self = safeThis.getComponent())
            self->handlePresetMenuResult (result);
    };
    if (presetMenuPresenter != nullptr)
        presetMenuPresenter (menu, callback);   // test hook only
    else
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBox), callback);
}

void SimplePlateAudioProcessorEditor::handlePresetMenuResult (int result)
{
    if (result == 0)
        return;   // dismissed: change nothing
    displayedPresetId = result;
    applyPresetMenuChoice (result);
    refreshPresetSelectionDisplay();
}

int SimplePlateAudioProcessorEditor::currentPresetMenuId()
{
    if (currentUserPresetName.isNotEmpty())
    {
        const int idx = userPresetNames.indexOf (currentUserPresetName);
        if (idx >= 0)
            return userPresetIdBase + idx;
        currentUserPresetName.clear(); // the file vanished; fall back
    }
    const int preset = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (SimplePlateAudioProcessor::presetParameterID)->load();
    return juce::jlimit (0, factoryPresetNames.size() - 1, preset) + 1;
}

void SimplePlateAudioProcessorEditor::rebuildPresetMenu()
{
    // The menu items live only in openPresetMenu()'s PopupMenu (the
    // trigger button holds no item list), so rebuilding just
    // refreshes the user preset names and the display.
    userPresetNames = audioProcessor.getUserPresetNames();
    refreshPresetSelectionDisplay();
}

void SimplePlateAudioProcessorEditor::refreshPresetSelectionDisplay()
{
    displayedPresetId = currentPresetMenuId();
    juce::String text;
    if (displayedPresetId >= userPresetIdBase
        && displayedPresetId < userPresetIdBase + userPresetNames.size())
        text = "User: " + userPresetNames[displayedPresetId - userPresetIdBase];
    else if (displayedPresetId >= 1 && displayedPresetId <= factoryPresetNames.size())
        text = factoryPresetNames[displayedPresetId - 1];
    presetBox.setDisplayedText (text);
}

void SimplePlateAudioProcessorEditor::applyPresetMenuChoice (int id)
{
    if (id >= 1 && id <= factoryPresetNames.size())
    {
        currentUserPresetName.clear();
        if (auto* param = audioProcessor.getValueTreeState()
                .getParameter (SimplePlateAudioProcessor::presetParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1)));
            param->endChangeGesture();
            // If this preset was already current, setting the
            // parameter changed nothing, so the processor's change
            // poll would never re-apply it; the explicit request
            // makes the re-selection land. When the value DID
            // change, the request is consumed harmlessly and the
            // preset is still applied exactly once.
            audioProcessor.requestPresetReapply (id - 1);
        }
        return;
    }

    if (id >= userPresetIdBase && id < userPresetIdBase + userPresetNames.size())
    {
        const auto name = userPresetNames[id - userPresetIdBase];
        if (audioProcessor.loadUserPreset (name))
            currentUserPresetName = name;
        refreshPresetSelectionDisplay();
        return;
    }

    if (id == saveUserPresetId)
    {
        saveUserPresetFlow();
        return;
    }

    if (id == deleteUserPresetId)
    {
        deleteUserPresetFlow();
        return;
    }

    refreshPresetSelectionDisplay();
}

void SimplePlateAudioProcessorEditor::saveUserPresetFlow()
{
    juce::Component::SafePointer<SimplePlateAudioProcessorEditor> safeThis (this);

    auto* window = new juce::AlertWindow ("Save User Preset",
                                          "Enter a name for the current settings.",
                                          juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", currentUserPresetName, "Name:");
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create (
        [safeThis, window] (int result)
        {
            const auto name = simpleplate::sanitiseUserPresetName (window->getTextEditorContents ("name"));
            if (safeThis == nullptr)
                return;
            if (result != 1 || name.isEmpty())
            {
                safeThis->refreshPresetSelectionDisplay();
                return;
            }
            if (safeThis->audioProcessor.userPresetExists (name)
                && name != safeThis->currentUserPresetName)
            {
                // Confirm before overwriting a different preset.
                juce::AlertWindow::showAsync (
                    juce::MessageBoxOptions()
                        .withIconType (juce::MessageBoxIconType::QuestionIcon)
                        .withTitle ("Overwrite User Preset")
                        .withMessage ("\"" + name + "\" already exists. Overwrite it?")
                        .withButton ("Overwrite")
                        .withButton ("Cancel")
                        .withAssociatedComponent (safeThis.getComponent()),
                    [safeThis, name] (int confirmed)
                    {
                        if (safeThis == nullptr)
                            return;
                        if (confirmed == 1 && safeThis->audioProcessor.saveUserPreset (name))
                        {
                            safeThis->currentUserPresetName = name;
                            safeThis->rebuildPresetMenu();
                        }
                        else
                        {
                            safeThis->refreshPresetSelectionDisplay();
                        }
                    });
                return;
            }
            if (safeThis->audioProcessor.saveUserPreset (name))
            {
                safeThis->currentUserPresetName = name;
                safeThis->rebuildPresetMenu();
            }
            else
            {
                safeThis->refreshPresetSelectionDisplay();
            }
        }), true);
}

void SimplePlateAudioProcessorEditor::deleteUserPresetFlow()
{
    if (currentUserPresetName.isEmpty())
    {
        refreshPresetSelectionDisplay();
        return;
    }
    juce::Component::SafePointer<SimplePlateAudioProcessorEditor> safeThis (this);
    const auto name = currentUserPresetName;
    juce::AlertWindow::showAsync (
        juce::MessageBoxOptions()
            .withIconType (juce::MessageBoxIconType::QuestionIcon)
            .withTitle ("Delete User Preset")
            .withMessage ("Delete the user preset \"" + name + "\"?")
            .withButton ("Delete")
            .withButton ("Cancel")
            .withAssociatedComponent (safeThis.getComponent()),
        [safeThis, name] (int result)
        {
            if (safeThis == nullptr)
                return;
            if (result == 1 && safeThis->audioProcessor.deleteUserPreset (name))
            {
                safeThis->currentUserPresetName.clear();
                safeThis->rebuildPresetMenu();
            }
            else
            {
                safeThis->refreshPresetSelectionDisplay();
            }
        });
}

//==============================================================================
// A/B comparison buttons

void SimplePlateAudioProcessorEditor::updateABButtons()
{
    const int active = audioProcessor.getActiveABSlot();
    abButtonA.setToggleState (active == 0, juce::dontSendNotification);
    abButtonB.setToggleState (active == 1, juce::dontSendNotification);
}

void SimplePlateAudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (SimplePlateAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != effectOn)
        powerToggle.setToggleState (effectOn, juce::dontSendNotification);

    // Keep the A/B highlight in sync if the slot was switched by a
    // state load while the editor is open.
    const int active = audioProcessor.getActiveABSlot();
    if (abButtonA.getToggleState() != (active == 0) || abButtonB.getToggleState() != (active == 1))
        updateABButtons();

    if (currentUserPresetName.isEmpty())
        refreshPresetSelectionDisplay();
}

void SimplePlateAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }

void SimplePlateAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 608 x 328, y 16..344

    titleLabel.setBounds (area.removeFromTop (30));
    area.removeFromTop (6);

    auto presetRow = area.removeFromTop (28);
    powerToggle.setBounds (presetRow.removeFromRight (76));
    presetLabel.setBounds (presetRow.removeFromLeft (56));
    presetRow.removeFromLeft (6);
    presetBox.setBounds (presetRow.removeFromLeft (200));
    presetRow.removeFromLeft (8);
    abButtonA.setBounds (presetRow.removeFromLeft (26));
    presetRow.removeFromLeft (4);
    abCopyButton.setBounds (presetRow.removeFromLeft (28));
    presetRow.removeFromLeft (4);
    abButtonB.setBounds (presetRow.removeFromLeft (26));
    area.removeFromTop (10);

    // Row A (150 high): Decay 200 wide, then 3 knobs across the remaining 396.
    auto rowA = area.removeFromTop (150);
    {
        auto column = rowA.removeFromLeft (200);
        decaySlider.label.setBounds (column.removeFromTop (20));
        decaySlider.slider.setBounds (column.removeFromTop (130));
    }
    rowA.removeFromLeft (12);
    const int knobWidthA = rowA.getWidth() / 3; // 396 / 3 = 132
    for (auto* item : { &mixSlider, &outputSlider, &widthSlider })
    {
        auto column = rowA.removeFromLeft (knobWidthA);
        item->label.setBounds (column.removeFromTop (20));
        item->slider.setBounds (column.removeFromTop (130));
    }
    area.removeFromTop (6);

    // Row B (98 high): 5 knobs across the full width.
    auto rowB = area.removeFromTop (98);
    const int knobWidthB = rowB.getWidth() / 5; // 608 / 5 = 121 (605 used)
    for (auto* item : { &preDelaySlider, &dampingSlider, &bassDecaySlider, &lowCutSlider, &highCutSlider })
    {
        auto column = rowB.removeFromLeft (knobWidthB);
        item->label.setBounds (column.removeFromTop (18));
        item->slider.setBounds (column.removeFromTop (80));
    }

    // Bottom-right strip below the content area (content ends at y 344).
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
