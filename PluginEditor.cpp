#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
void promptPresetName (const juce::String& title, const juce::String& initial, std::function<void (juce::String)> onSave)
{
    auto* dialog = new juce::AlertWindow (title, "Enter a preset name:", juce::AlertWindow::NoIcon);
    dialog->addTextEditor ("presetName", initial);
    dialog->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialog->enterModalState (true,
        juce::ModalCallbackFunction::create ([dialog, onSave = std::move (onSave)] (int result)
        {
            if (result == 1)
                onSave (dialog->getTextEditorContents ("presetName"));
        }), true);
}
}
CucumberAudioProcessorEditor::CucumberAudioProcessorEditor (CucumberAudioProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    setSize (920, 720);
    reference = juce::ImageCache::getFromMemory (BinaryData::CucumberReference_png, BinaryData::CucumberReference_pngSize);
    title.setText ("Cucumber", juce::dontSendNotification); title.setFont (juce::Font (30.0f, juce::Font::bold)); title.setColour (juce::Label::textColourId, juce::Colour (0xffe9ece6)); addAndMakeVisible (title);
    status.setText ("Drag an ingredient into the blender to generate a sound", juce::dontSendNotification); status.setColour (juce::Label::textColourId, juce::Colour (0xff9da59a)); addAndMakeVisible (status);
    presetName.setText (processor.getPresetName(), juce::dontSendNotification); presetName.setFont (juce::Font (20.0f, juce::Font::bold)); presetName.setColour (juce::Label::textColourId, juce::Colour (0xffe9ece6)); addAndMakeVisible (presetName);
    parameterText.setColour (juce::Label::textColourId, juce::Colour (0xffbac0b7)); parameterText.setJustificationType (juce::Justification::topLeft); addAndMakeVisible (parameterText);
    for (int i=0;i<10;++i) { ingredients[(size_t)i]=std::make_unique<Ingredient> (*this, i); ingredients[(size_t)i]->onClick=[this,i]{ askBlend(i); }; addAndMakeVisible (*ingredients[(size_t)i]); }
    const juce::StringArray keyNames { "C4", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C5" };
    for(int i=0;i<13;++i){keys[(size_t)i]=std::make_unique<juce::TextButton>(keyNames[i]);auto* key=keys[(size_t)i].get();key->setColour(juce::TextButton::buttonColourId,(i==1||i==3||i==6||i==8||i==10)?juce::Colour(0xff151715):juce::Colour(0xffd6d9d2));key->setColour(juce::TextButton::textColourOffId,(i==1||i==3||i==6||i==8||i==10)?juce::Colour(0xffe8eae5):juce::Colour(0xff202220));key->onClick=[this,i]{processor.auditionNote(60+i,.78f,520);};addAndMakeVisible(*key);}
    for (auto* b : { &blendButton, &playButton, &regenButton, &saveButton, &exportMidiButton, &exportPresetButton, &libraryButton, &yesButton, &noButton }) { b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff30342e)); b->setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe7ebe2)); b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff829b68)); addAndMakeVisible (*b); }
    blendButton.onClick=[this]{ askBlend (selectedCategory); };
    yesButton.onClick=[this]{ confirming=false; yesButton.setVisible(false); noButton.setVisible(false); startBlend(); };
    noButton.onClick=[this]{ confirming=false; yesButton.setVisible(false); noButton.setVisible(false); status.setText ("Cucumber returned. Choose another ingredient.", juce::dontSendNotification); repaint(); };
    playButton.onClick=[this]{ processor.auditionNote (60, .8f, 800); };
    regenButton.onClick=[this]{ auto result=processor.generatePreset(selectedCategory); status.setText("Fresh " + result[1] + " preset blended.",juce::dontSendNotification); updatePresetDisplay(); };
    saveButton.onClick=[this]{ promptPresetName ("Save Cucumber preset", processor.getPresetName(), [this] (juce::String name) { if (name.isNotEmpty()) { processor.savePreset (name); status.setText ("Saved “" + name + "” to your Cucumber library.", juce::dontSendNotification); } }); };
    libraryButton.onClick=[this]{ auto names=processor.savedPresetNames(); if(names.isEmpty()){status.setText("Your preset library is empty.",juce::dontSendNotification);return;} juce::PopupMenu menu; for(int i=0;i<names.size();++i) menu.addItem(i+1,names[i]); menu.addSeparator(); menu.addItem(1000,"Rename saved preset…"); menu.addItem(1001,"Delete saved preset…"); menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&libraryButton),[this,names](int id){if(id>0&&id<=names.size()){processor.loadSavedPreset(names[id-1]);updatePresetDisplay();status.setText("Loaded “"+names[id-1]+"”.",juce::dontSendNotification);}else if(id==1000||id==1001){juce::PopupMenu sub;for(int i=0;i<names.size();++i)sub.addItem(i+1,names[i]);sub.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&libraryButton),[this,names,id](int n){if(n<=0||n>names.size())return;auto old=names[n-1];if(id==1001)processor.deleteSavedPreset(old);else{promptPresetName ("Rename preset", old, [this, old] (juce::String newer) { if (newer.isNotEmpty()) processor.renameSavedPreset (old, newer); });}});}}); };
    exportMidiButton.onClick=[this]{ chooser.launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,[this](const juce::FileChooser& fc){auto f=fc.getResult();if(f!=juce::File()){if(f.getFileExtension().isEmpty())f=f.withFileExtension(".mid");processor.exportMidi(f);status.setText("MIDI note exported.",juce::dontSendNotification);}}); };
    exportPresetButton.onClick=[this]{ presetChooser.launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,[this](const juce::FileChooser& fc){auto f=fc.getResult();if(f!=juce::File()){if(f.getFileExtension().isEmpty())f=f.withFileExtension(".cucumber.xml");processor.exportPreset(f);status.setText("Preset exported.",juce::dontSendNotification);}}); };
    yesButton.setVisible(false);noButton.setVisible(false);updatePresetDisplay();startTimerHz(15);
}

void CucumberAudioProcessorEditor::askBlend (int cat)
{
    if (blending) return; selectedCategory=cat; confirming=true; status.setText ("Are you sure you want to blend this cucumber?  " + processor.getCategories()[cat], juce::dontSendNotification); yesButton.setVisible(true); noButton.setVisible(true); resized(); repaint();
}
bool CucumberAudioProcessorEditor::isInterestedInDragSource (const SourceDetails& d) { return d.description.isInt() && (int)d.description >= 0 && (int)d.description < 10; }
void CucumberAudioProcessorEditor::itemDropped (const SourceDetails& d) { auto target=juce::Rectangle<int>(static_cast<int>(getWidth()*.40f),160,static_cast<int>(getWidth()*.20f),300);if(target.contains(d.localPosition))askBlend((int)d.description);else status.setText("Drop the cucumber into the blender.",juce::dontSendNotification); }
void CucumberAudioProcessorEditor::startBlend() { blending=true; blendTicks=0; processor.blendSound (1130); status.setText("Blending “"+processor.getCategories()[selectedCategory]+"”…",juce::dontSendNotification); repaint(); startTimerHz(30); }
void CucumberAudioProcessorEditor::finishBlend() { blending=false; auto p=processor.generatePreset(selectedCategory); status.setText("New " + p[1] + " preset ready.",juce::dontSendNotification); updatePresetDisplay(); repaint(); startTimerHz(15); }
void CucumberAudioProcessorEditor::timerCallback() { if(blending){++blendTicks;if(blendTicks>=34)finishBlend();repaint();} }
void CucumberAudioProcessorEditor::updatePresetDisplay()
{
    presetName.setText (processor.getPresetName(),juce::dontSendNotification);
    auto fmt=[this](const char* id,int places=2){return juce::String(processor.state.getRawParameterValue(id)->load(),places);};
    parameterText.setText("CATEGORY  " + processor.getCategory()+"\nOSCILLATOR  "+juce::String((int)processor.state.getRawParameterValue("wave")->load())+"\nCUTOFF  "+fmt("cutoff",0)+" Hz\nRESONANCE  "+fmt("resonance")+"\nADSR  "+fmt("attack")+" / "+fmt("decay")+" / "+fmt("sustain")+" / "+fmt("release")+"\nDETUNE  "+fmt("detune",1)+" ct   REVERB  "+fmt("reverb")+"\nDELAY  "+fmt("delay")+"   DRIVE  "+fmt("distortion")+"   WIDTH  "+fmt("width",0)+"%",juce::dontSendNotification);
}

void CucumberAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1d1b)); auto stage=getLocalBounds().reduced(14).withHeight(430).translated(0,65); g.setColour(juce::Colour(0xff252825));g.fillRoundedRectangle(stage.toFloat(),14);g.setColour(juce::Colour(0xff3b403b));g.drawRoundedRectangle(stage.toFloat(),14,1.0f);
    if(reference.isValid()){auto imageBox=juce::Rectangle<float>(getWidth()*.33f,110,getWidth()*.34f,340);g.setOpacity(.58f);g.drawImageWithin(reference,imageBox.getX(),imageBox.getY(),imageBox.getWidth(),imageBox.getHeight(),juce::RectanglePlacement::centred);g.setOpacity(1.0f);}
    auto shake=blending?std::sin(blendTicks*1.6f)*3.0f:0.0f;auto jar=juce::Rectangle<float>(getWidth()*.42f+shake,190,getWidth()*.16f,155);g.setColour(juce::Colour(0x1affffff));g.fillRoundedRectangle(jar,12);g.setColour(juce::Colour(0x75d7ded6));g.drawRoundedRectangle(jar,12,3.0f);auto base=juce::Rectangle<float>(getWidth()*.405f+shake,350,getWidth()*.19f,105);g.setGradientFill(juce::ColourGradient(juce::Colour(0xffb6bab3),base.getX(),base.getY(),juce::Colour(0xff3a3c39),base.getRight(),base.getBottom(),false));g.fillRoundedRectangle(base,13);g.setColour(juce::Colour(0xff181a18));g.fillEllipse(getWidth()*.465f+shake,370,50,50);g.setColour(juce::Colour(0xff888d85));g.drawEllipse(getWidth()*.465f+shake,370,50,50,2.0f);if(blending){g.setColour(juce::Colour(0xff252724));g.fillRoundedRectangle(getWidth()*.42f+shake,163,getWidth()*.16f,24,6);}
    if(blending){g.setColour(juce::Colour(0x4996b873));g.fillRoundedRectangle(jar.reduced(8),10);g.setColour(juce::Colour(0xffa5c485));g.drawLine(jar.getCentreX()-12,jar.getCentreY(),jar.getCentreX()+12,jar.getCentreY(),3.0f);}
    if(blending||confirming){g.setColour(juce::Colour(0xdd171917));g.fillRoundedRectangle(juce::Rectangle<float>(getWidth()*.27f,stage.getBottom()-95,getWidth()*.46f,72),10);g.setColour(juce::Colour(0xff829b68));g.drawRoundedRectangle(juce::Rectangle<float>(getWidth()*.27f,stage.getBottom()-95,getWidth()*.46f,72),10,1.2f);}
    g.setColour(juce::Colour(0xff91b96d));g.setFont(13.0f);g.drawText("AN INSTRUMENT BY LOZANOKD",getWidth()-250,18,230,24,juce::Justification::centredRight);
}
void CucumberAudioProcessorEditor::resized()
{
    title.setBounds(18,12,300,38);status.setBounds(18,45,getWidth()-36,24);
    std::array<juce::Point<int>,10> pos{{{70,130},{getWidth()-190,130},{70,235},{getWidth()-190,235},{70,340},{getWidth()-190,340},{getWidth()/2-60,385},{getWidth()/2-230,155},{getWidth()/2+130,155},{getWidth()/2-60,465}}};
    for(int i=0;i<10;++i) ingredients[(size_t)i]->setBounds(pos[(size_t)i].x,pos[(size_t)i].y,120,38);
    presetName.setBounds(24,510,280,30);parameterText.setBounds(24,544,575,115);
    playButton.setBounds(getWidth()-290,512,78,32);regenButton.setBounds(getWidth()-204,512,120,32);saveButton.setBounds(getWidth()-290,555,122,32);libraryButton.setBounds(getWidth()-160,555,122,32);exportMidiButton.setBounds(getWidth()-290,598,122,32);exportPresetButton.setBounds(getWidth()-160,598,122,32);
    for(int i=0;i<13;++i)keys[(size_t)i]->setBounds(24+i*36,650,33,43);
    yesButton.setBounds(getWidth()/2-92,static_cast<int>(getHeight()*.72f),78,31);noButton.setBounds(getWidth()/2+14,static_cast<int>(getHeight()*.72f),78,31);
}
