// Renders the editor to a PNG without opening a window:
//   EditorSnapshot out.png              the first preset playing on the internal clock
//   EditorSnapshot out.png rec          a synthetic 3-minute recording analysed and used as the kit
//   EditorSnapshot out.png busy         density and variety raised, so alternatives tilt
#include "../Source/plugin/PluginEditor.h"
#include "../tests/chopper/SyntheticScene.h"
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String mode0 = argc > 2 ? argv[2] : "";
    if (mode0 == "vst") juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_VST3);   // the plugin's layout
    NodalProcessor p;
    p.setPlayConfigDetails (0, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    const juce::String mode = argc > 2 ? argv[2] : "";
    auto set = [&] (const char* id, float v) { auto* prm = p.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    if (mode == "rec" || mode == "refresh" || mode == "edit")
    {
        test::SceneBuilder sb (48000.0, 180.0, 5);
        sb.addAmbience (-52.f);
        sb.scatterEvents (0.15, 1.2);
        auto wav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Kitchen walk.wav");
        wav.deleteFile();
        {
            juce::WavAudioFormat fmt;
            std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (wav.createOutputStream().release(), 48000, 1, 24, {}, 0));
            juce::AudioBuffer<float> b (1, (int) sb.src.data.size());
            b.copyFrom (0, 0, sb.src.data.data(), b.getNumSamples());
            w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        }
        p.loadRecording (wav);
        for (int i = 0; i < 1200 && p.apvts.getRawParameterValue ("kitRec")->load() < 0.5f; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    }
    if (mode == "refresh")
    {
        p.refreshSampleSet();
        for (int i = 0; i < 200; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
    }
    if (mode == "busy") { set ("preset", 9); for (int i = 0; i < 4; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (60); }
    set ("play", 1.f);
    juce::AudioBuffer<float> warm (2, 512); juce::MidiBuffer wm; p.processBlock (warm, wm);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (80);
    if (mode == "busy") { set ("density", 0.8f); set ("variety", 0.5f); set ("ornament", 0.4f); set ("dynamics", 0.8f); }
    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    for (int i = 0; i < 1100; ++i) { p.processBlock (buf, midi); if (i % 50 == 0) juce::MessageManager::getInstance()->runDispatchLoopUntil (1); }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    auto* e = dynamic_cast<NodalEditor*> (ed.get());
    if (mode == "rec" || mode == "kit" || mode == "refresh" || mode == "edit" || mode == "editsyn") e->showTab (1);
    if (mode == "start") e->showTab (2);
    if (mode == "perform") { p.storeScene (0); p.storeScene (1); set ("morph", 40); for (int i = 0; i < 700; ++i) { p.processBlock (buf, midi); if (i % 20 == 0) juce::MessageManager::getInstance()->runDispatchLoopUntil (2); } e->showTab (3); juce::MessageManager::getInstance()->runDispatchLoopUntil (150); }
    if (mode == "edit" || mode == "editsyn")
    {   // open the kick's main slice and give it an envelope and a filter
        e->tick();
        const auto snap = p.snapshot();
        e->openSliceEditor (0, snap.poolIds[0].empty() ? 1 : snap.poolIds[0][0]);
        nodal::SliceEdit x = p.sliceEditor().edit;
        x.attackMs = 4; x.holdMs = 60; x.decayMs = 180; x.sustain = 0.35; x.filter = 3; x.freq = 2400; x.q = 1.2; x.filterDb = 2;
        if (mode == "edit") x.shift = 0.12;
        p.setSliceEdit (x, false);
        e->openSliceEditor (0, p.sliceEditor().id);   // re-open so the panel shows the edit
        for (int i = 0; i < 6; ++i) { juce::AudioBuffer<float> bb (2, 512); juce::MidiBuffer mm; p.processBlock (bb, mm); juce::MessageManager::getInstance()->runDispatchLoopUntil (40); }
    }
    for (int i = 0; i < 3; ++i) e->tick();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File out (argv[1]); out.deleteFile();
    juce::FileOutputStream os (out); juce::PNGImageFormat png; png.writeImageToStream (img, os);
    return 0;
}
