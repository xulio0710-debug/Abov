#include "../Source/Processor.h"
#include <cstdio>
int main() {
    juce::ScopedJuceInitialiser_GUI init; int fails = 0;
    for (int mode : { 0, 1 }) for (int amt : { 0, 50, 100 }) {
        AbovProcessor p;
        auto set = [&] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        set ("amount", (float) amt); set ("mode", (float) mode);
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
        auto img = e->createComponentSnapshot (e->getLocalBounds());
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile ("ui_" + juce::String (mode) + "_" + juce::String (amt) + ".png");
        f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    for (float amt : { 0.f, 50.f, 100.f }) for (int mode : { 0, 1 }) {
        AbovProcessor p; p.disableNonMainBuses();
        auto set = [&] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        set ("amount", amt); if (amt == 0) set ("limiterDrive", 0); set ("mode", (float) mode);
        p.setRateAndBufferSizeDetails (fs, 480); p.prepareToPlay (fs, 480);
        const int lat = p.getLatencySamples(), total = 480 * 200;
        std::vector<float> in (total); juce::Random rnd (1);
        for (auto& v : in) v = rnd.nextFloat() * 1.6f - 0.8f;
        juce::MidiBuffer midi; float peak = 0, err = 0; bool finite = true;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < total; i += 480) {
            juce::AudioBuffer<float> b (2, 480);
            for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in.data() + i, 480);
            p.processBlock (b, midi);
            for (int j = 0; j < 480; ++j) {
                const float y = b.getSample (0, j); finite = finite && std::isfinite (y);
                peak = juce::jmax (peak, std::abs (y));
                if (i + j >= lat + 4800) err = juce::jmax (err, std::abs (y - in[(size_t) (i + j - lat)]));
            }
        }
        const double cpu = (juce::Time::getMillisecondCounterHiRes() - t0) / (total / fs * 1000.0) * 100;
        const bool ok = finite && (amt == 0 ? err < 1e-4f : peak <= juce::Decibels::decibelsToGain (-1.f) + 1e-4f);
        fails += ! ok;
        printf ("%6.0f amt=%3.0f mode=%d lat=%d peak=%.4f nullErr=%.2g cpu=%.2f%% %s\n", fs, amt, mode, lat, peak, amt == 0 ? err : 0.f, cpu, ok ? "OK" : "FAIL");
    }
    return fails;
}
