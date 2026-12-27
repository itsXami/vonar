#include <thread>
#include "TestHelpers.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

using namespace volt;
using namespace volt::test;

// Version 1.1: drawn LFO shapes, LFOs dragged onto knobs, favourites.
struct LfoTests final : juce::UnitTest
{
    LfoTests() : juce::UnitTest ("Drawn LFO, links and favourites", "VOLT") {}

    static void set (VoltAudioProcessor& p, int param, float v) { ui::setOnce (p.apvts, param, v); }
    static float get (VoltAudioProcessor& p, int param) { return ui::plainValue (p.apvts, param); }

    // The level of a held note over time, in steps of 5 ms, with LFO 1 on the level of oscillator A.
    static std::vector<float> levels (ParamSnapshot s, const LfoCurve& c, double seconds)
    {
        SynthEngine e;
        e.prepare (48000.0, 240);
        e.setLfoTable (0, c.table());
        s.v[OscA_Level] = 0.5f;
        s.v[AmpA] = 0.0f;
        s.v[AmpS] = 1.0f;
        s.v[Mod1_Src] = choices::SrcLfo1;
        s.v[Mod1_Dst] = choices::DstLevelA;
        s.v[Mod1_Amt] = 0.5f;
        s.v[Lfo1_Rate] = 2.0f;   // one cycle in half a second
        const auto r = renderNotes (e, s, { 84 }, seconds, -1.0, 48000.0, 240);
        std::vector<float> out;
        for (size_t i = 0; i + 240 <= r.L.size(); i += 240) out.push_back (rms (r.L.data() + i, 240));
        return out;
    }

    void runTest() override
    {
        beginTest ("Curve: values, points and text");
        {
            LfoCurve c;
            expectWithinAbsoluteError (c.valueAt (0.0f), 1.0f, 1.0e-6f);
            expectWithinAbsoluteError (c.valueAt (0.25f), 0.75f, 1.0e-6f);
            expectWithinAbsoluteError (c.valueAt (1.0f), 0.0f, 1.0e-6f);
            // A new point on a bent line does not change the rest of it.
            c.points[0].bend = -4.0f;
            const auto before = c;
            expectEquals (c.add (0.3f, before.valueAt (0.3f)), 1);
            for (float x = 0.0f; x <= 1.0f; x += 0.01f) expectWithinAbsoluteError (c.valueAt (x), before.valueAt (x), 1.0e-3f);
            c.move (1, 5.0f, -3.0f);
            expect (c.points[1].x <= 1.0f && c.points[1].y >= 0.0f, "a point stays inside");
            expect (! c.remove (0) && ! c.remove ((int) c.points.size() - 1), "the ends stay");
            expect (c.remove (1));
            for (float m : { 0.1f, 0.5f, 0.8f }) expectWithinAbsoluteError (LfoCurve::bent (0.5f, LfoCurve::bendThrough (m)), m, 0.002f);
            for (const auto& s : LfoCurve::shapes())
            {
                LfoCurve a, b;
                a.points = s.points;
                expect (LfoCurve::fromString (a.toString(), b), s.name);
                expectEquals (b.toString(), a.toString());
                for (float x = 0.0f; x <= 1.0f; x += 0.013f) expectWithinAbsoluteError (b.valueAt (x), a.valueAt (x), 0.002f);
            }
            LfoCurve full;
            while (full.add (0.5f, 0.5f) >= 0) {}
            expectEquals ((int) full.points.size(), LfoCurve::kMaxPoints);
            const auto kept = c.toString();
            for (const char* bad : { "", "0,1,0", "0,1,0;0.5,0,0", "0,1,0;0.7,1,0;0.2,1,0;1,0,0", "0,2,0;1,0,0", "0,nan,0;1,0,0", "x;y", "0,1,0;1,0" })
                expect (! LfoCurve::fromString (bad, c), bad);
            expectEquals (c.toString(), kept, "nonsense changes nothing");
        }

        beginTest ("The newest table reaches the reader, whole, while it is being written");
        {
            LfoTableBox box;
            std::atomic<bool> stop { false };
            std::thread writer ([&] { for (int i = 1; i <= 20000; ++i) { LfoTable t; t.v.fill ((float) i); box.write (t); } stop = true; });
            float last = 0.0f;
            bool whole = true, forward = true;
            while (! stop)
            {
                const auto& t = box.read();
                const float first = t.v[0];
                for (float v : t.v) whole = whole && juce::exactlyEqual (v, first);
                forward = forward && first >= last;
                last = first;
            }
            writer.join();
            expect (whole && forward);
            expectEquals (box.read().v[5], 20000.0f);
        }

        beginTest ("A drawing is heard, only when it is switched on, and once per note if wanted");
        {
            LfoCurve gate;
            gate.points = LfoCurve::shapes()[2].points;   // full, then nothing
            auto s = defaults();
            s.v[Lfo1_Retrig] = 1.0f;
            const auto sine = levels (s, gate, 0.5);
            s.v[Lfo1_Drawn] = 1.0f;
            const auto cycle = levels (s, gate, 1.0);
            expect (cycle[20] > 0.05f && cycle[45] > 0.05f, "first half sounds");
            expect (cycle[60] < 0.002f && cycle[95] < 0.002f, "second half is silent");
            expect (cycle[120] > 0.05f, "and again");
            expect (std::abs (sine[60] - cycle[60]) > 0.01f, "the ready shape is another one");
            s.v[Lfo1_Retrig] = 0.0f;
            s.v[Lfo1_Once] = 1.0f;
            const auto once = levels (s, gate, 1.5);
            expect (once[20] > 0.05f, "once: starts with the note, also without Retrigger");
            for (size_t i = 60; i < once.size(); ++i) expect (once[i] < 0.002f, "once: stays at the end");
        }

        beginTest ("The On/Off switch: off moves nothing, and nothing clicks");
        {
            LfoCurve gate;
            gate.points = LfoCurve::shapes()[2].points;
            auto s = defaults();
            s.v[Lfo1_Drawn] = 1.0f;
            s.v[Lfo1_Retrig] = 1.0f;
            const auto on = levels (s, gate, 1.0);
            expect (on[60] < 0.002f, "on: the gate closes");
            for (const bool once : { false, true })
            {
                s.v[Lfo1_Once] = once ? 1.0f : 0.0f;
                s.v[Lfo1_On] = 0.0f;
                const auto off = levels (s, gate, 1.0);
                s.v[Lfo1_On] = 1.0f;
                s.v[Lfo1_Depth] = 0.0f;
                const auto flat = levels (s, gate, 1.0);
                s.v[Lfo1_Depth] = 1.0f;
                for (size_t i = 0; i < off.size(); ++i) expectWithinAbsoluteError (off[i], flat[i], 1.0e-6f, "off is the same as no depth");
            }
        }

        beginTest ("Oscillators off: the same as at level 0, and nothing left of FM and RM");
        {
            const auto render = [] (const ParamSnapshot& s)
            {
                SynthEngine e;
                e.prepare (48000.0, 256);
                return renderNotes (e, s, { 48, 55 }, 0.6, 0.4, 48000.0).L;
            };
            const auto same = [this] (const std::vector<float>& x, const std::vector<float>& y, const char* what)
            {
                float most = 0;
                for (size_t i = 0; i < x.size(); ++i) most = std::max (most, std::abs (x[i] - y[i]));
                expect (most < 1.0e-6f, juce::String (what) + ": " + juce::String (most, 6));
            };
            for (const bool strings : { false, true })
            {
                auto s = defaults();
                s.v[OscA_Level] = 0.8f;
                s.v[OscB_Level] = 0.6f;
                s.v[OscB_Semi] = 7.0f;
                s.v[OscA_Type] = s.v[OscB_Type] = strings ? 1.0f : 0.0f;
                const auto both = render (s);
                for (int o = 0; o < 2; ++o)
                {
                    const int level = OscA_Level + o * kOscParamCount;
                    auto off = s, silent = s;
                    off.v[(size_t) (OscA_On + o)] = 0.0f;
                    silent.v[(size_t) level] = 0.0f;
                    const auto one = render (off);
                    same (one, render (silent), "off is silent");
                    expect (peak (one) > 0.02f && peak (one) < peak (both), "the other one still plays");
                }
                s.v[OscA_On] = s.v[OscB_On] = 0.0f;
                expect (peak (render (s)) < 1.0e-6f, "both off: silence");
            }
            for (const int mode : { (int) choices::WarpFM, (int) choices::WarpRM })
            {
                auto s = defaults();
                s.v[OscB_Semi] = 7.0f;
                const auto plain = render (s);
                s.v[OscA_Warp] = (float) mode;
                s.v[OscA_WarpAmt] = 0.7f;
                const auto shaped = render (s);
                float most = 0;
                for (size_t i = 0; i < plain.size(); ++i) most = std::max (most, std::abs (plain[i] - shaped[i]));
                expect (most > 0.05f, "B shapes A, also at level 0");
                s.v[OscB_On] = 0.0f;
                same (render (s), plain, "and stops when it is off");
            }

            // Switched while a note is held: no jump larger than the wave itself has.
            auto s = defaults();
            s.v[OscA_Table] = (float) (int) spec (OscB_Table).defaultValue;    // a sine
            s.v[AmpS] = 1.0f;
            SynthEngine e;
            e.prepare (48000.0, 256);
            std::vector<float> all;
            for (int block = 0; block < 200; ++block)
            {
                float l[256] {}, r[256] {};
                juce::MidiBuffer midi;
                if (block == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0);
                s.v[OscA_On] = (block / 40) % 2 == 0 ? 1.0f : 0.0f;
                e.process (l, r, 256, midi, s, {});
                all.insert (all.end(), l, l + 256);
            }
            const auto step = [&all] (int from, int to) { float m = 0; for (int i = from * 256 + 1; i < to * 256; ++i) m = std::max (m, std::abs (all[(size_t) i] - all[(size_t) i - 1])); return m; };
            const float usual = step (20, 39);
            expect (usual > 1.0e-4f && step (39, 200) < usual * 1.6f, "no click: " + juce::String (step (39, 200) / usual, 2));
            expect (rms (all.data() + 70 * 256, 256) < 1.0e-5f && rms (all.data() + 110 * 256, 256) > 0.01f, "off, then on again");
        }

        beginTest ("The switches of the oscillators in the window");
        {
            VoltAudioProcessor p;
            std::unique_ptr<VoltAudioProcessorEditor> editor (dynamic_cast<VoltAudioProcessorEditor*> (p.createEditor()));
            auto& panel = editor->getPanel();
            p.getPresetManager().loadPresetByName ("Init");
            panel.setTab (ui::MainPanel::SynthTab);
            panel.refresh();
            const auto off = [&panel] (juce::Point<int> knob) { int target; return panel.targetAt (knob.toFloat(), target) == nullptr; };
            const auto positionA = ui::place::position (0), positionB = ui::place::position (1), levelB = ui::place::oscKnob (1, 0, 1);
            expect (panel.isOscOn (0) && ! panel.isOscOn (1), "B is at 0 %, so it is off");
            expect (! off (positionA) && off (positionB) && ! off (levelB), "its level can still be turned up");
            set (p, OscB_Level, 0.3f);
            panel.refresh();
            expect (panel.isOscOn (1) && ! off (positionB));
            panel.switchOsc (1);
            expect (! panel.isOscOn (1) && get (p, OscB_On) < 0.5f && off (positionB) && off (levelB));
            expectWithinAbsoluteError (get (p, OscB_Level), 0.3f, 1.0e-4f, "its settings stay");
            panel.switchOsc (1);
            expect (panel.isOscOn (1));
            expectWithinAbsoluteError (get (p, OscB_Level), 0.3f, 1.0e-4f);
            set (p, OscB_Level, 0.0f);
            panel.switchOsc (1);
            expect (panel.isOscOn (1) && get (p, OscB_Level) > 0.5f, "switched on at 0 %, it is turned up, so that it is heard");
            // At 0 %, but shaping the other one: that is on.
            set (p, OscB_Level, 0.0f);
            set (p, OscA_Warp, (float) choices::WarpFM);
            expect (panel.isOscOn (1));
            panel.switchOsc (1);
            expect (! panel.isOscOn (1) && get (p, OscB_On) < 0.5f);
            panel.switchOsc (1);
            expect (panel.isOscOn (1) && get (p, OscB_Level) < 0.01f);
            set (p, OscA_Warp, 0.0f);
            expect (! panel.isOscOn (1));
            set (p, Mod1_Amt, 0.4f);
            set (p, Mod1_Dst, (float) choices::DstLevelB);
            set (p, Mod1_Src, (float) choices::SrcLfo1);
            expect (panel.isOscOn (1), "something turns its level up");
        }

        beginTest ("Projects and presets keep the drawing; older ones sound as before");
        {
            VoltAudioProcessor a, b;
            LfoCurve c;
            c.points = LfoCurve::shapes()[3].points;
            c.points[0].bend = 1.5f;
            juce::MemoryBlock old;
            a.getStateInformation (old);
            PresetManager::setLfoCurve (a.apvts, 1, c);
            set (a, Lfo2_Drawn, 1.0f);
            set (a, Lfo2_Once, 1.0f);
            set (a, Lfo1_On, 0.0f);
            set (a, OscB_On, 0.0f);
            juce::MemoryBlock state;
            a.getStateInformation (state);
            b.setStateInformation (state.getData(), (int) state.getSize());
            expectEquals (PresetManager::getLfoCurve (b.apvts, 1).toString(), c.toString());
            expect (get (b, Lfo2_Drawn) > 0.5f && get (b, Lfo2_Once) > 0.5f && get (b, Lfo1_Drawn) < 0.5f);
            expect (get (b, Lfo1_On) < 0.5f && get (b, Lfo2_On) > 0.5f && get (b, OscB_On) < 0.5f && get (b, OscA_On) > 0.5f, "the switches are saved");

            PresetInfo info;
            juce::StringArray errors;
            expect (PresetManager::parsePreset (juce::JSON::toString (a.getPresetManager().currentStateToJson ("Test", "Lead", { "User" }, "Test.")), info, errors), errors.joinIntoString ("; "));
            VoltAudioProcessor d;
            d.getPresetManager().applyPreset (info);
            expectEquals (PresetManager::getLfoCurve (d.apvts, 1).toString(), c.toString());
            expect (get (d, Lfo2_Drawn) > 0.5f);
            d.getPresetManager().loadPresetByName ("Init");
            expectEquals (PresetManager::getLfoCurve (d.apvts, 1).toString(), LfoCurve().toString(), "the next preset starts with a new drawing");
            expect (get (d, Lfo2_Drawn) < 0.5f);
            expect (get (d, Lfo1_On) > 0.5f && get (d, OscB_On) > 0.5f, "and with everything switched on");
            for (const auto& p : d.getPresetManager().getPresets()) if (p.isFactory) expect (! p.params.hasProperty ("lfo1_drawn"));

            // A project from before 1.1 has none of the new entries.
            auto xml = juce::AudioProcessor::getXmlFromBinary (old.getData(), (int) old.getSize());
            for (const char* id : { "lfo1_drawn", "lfo2_drawn", "lfo1_once", "lfo2_once", "lfo1_on", "lfo2_on", "oscA_on", "oscB_on" })
            {
                auto* e = xml->getChildByAttribute ("id", id);
                expect (e != nullptr);
                xml->removeChildElement (e, true);
            }
            xml->removeAttribute ("lfo1Curve");
            xml->removeAttribute ("lfo2Curve");
            juce::MemoryBlock older;
            juce::AudioProcessor::copyXmlToBinary (*xml, older);
            b.setStateInformation (older.getData(), (int) older.getSize());
            expect (get (b, Lfo2_Drawn) < 0.5f && get (b, Lfo2_Once) < 0.5f, "switched off again");
            expect (get (b, Lfo1_On) > 0.5f && get (b, Lfo2_On) > 0.5f && get (b, OscA_On) > 0.5f && get (b, OscB_On) > 0.5f, "in older projects everything is on");
        }

        beginTest ("An LFO dropped on a knob makes a connection");
        {
            VoltAudioProcessor p;
            std::unique_ptr<VoltAudioProcessorEditor> editor (dynamic_cast<VoltAudioProcessorEditor*> (p.createEditor()));
            auto& panel = editor->getPanel();
            panel.setTab (ui::MainPanel::SynthTab);
            const auto cutoff = ui::place::cutoff.toFloat();
            const auto slot = [&] (int m, int i) { return Mod1_Src + m * kModSlotParamCount + i; };
            for (int m = 0; m < kNumModSlots; ++m) for (int i = 0; i < 3; ++i) set (p, slot (m, i), 0.0f);   // Init has the macros connected
            panel.dragLfo (0, cutoff);
            expectEquals (get (p, slot (0, 0)), 0.0f, "nothing before the drop");
            set (p, Lfo1_On, 0.0f);
            panel.dropLfo (0, cutoff);
            expect (get (p, Lfo1_On) > 0.5f, "an LFO that is dropped on a knob is on");
            expectEquals (juce::roundToInt (get (p, slot (0, 0))), (int) choices::SrcLfo1);
            expectEquals (juce::roundToInt (get (p, slot (0, 1))), (int) choices::DstCutoff);
            expectWithinAbsoluteError (get (p, slot (0, 2)), 0.3f, 1.0e-4f);
            expect (panel.getDial (0).isVisible() && ! panel.getDial (1).isVisible());
            set (p, slot (0, 2), -0.6f);
            panel.dropLfo (0, cutoff);
            expectWithinAbsoluteError (get (p, slot (0, 2)), -0.6f, 1.0e-4f, "the same again changes nothing");
            expectEquals (get (p, slot (1, 0)), 0.0f);
            panel.dropLfo (1, cutoff);
            expectEquals (juce::roundToInt (get (p, slot (1, 0))), (int) choices::SrcLfo2);
            expect (! panel.getDial (0).getBounds().intersects (panel.getDial (1).getBounds()));
            panel.dropLfo (0, { 1096, 130 + 300 });                       // the envelope faders: no target
            panel.dropLfo (0, ui::place::oscKnob (0, 0, 0).toFloat());     // Warp is off
            expectEquals (get (p, slot (2, 0)), 0.0f);
            set (p, OscA_Table + 9, 1.0f);
            panel.refresh();
            panel.dropLfo (0, ui::place::oscKnob (0, 0, 0).toFloat());
            expectEquals (juce::roundToInt (get (p, slot (2, 1))), (int) choices::DstWarpA);
            panel.setTab (ui::MainPanel::ModTab);
            for (int m = 0; m < kNumModSlots; ++m) expect (! panel.getDial (m).isVisible(), "dials belong to the page of their knob");
            panel.setTab (ui::MainPanel::SynthTab);
            panel.getDial (0).remove();
            panel.refresh();
            expect (! panel.getDial (0).isVisible());
            for (int m = 0; m < kNumModSlots; ++m) { set (p, slot (m, 0), (float) choices::SrcModWheel); set (p, slot (m, 1), (float) choices::DstPitch); }
            panel.dropLfo (0, cutoff);
            for (int m = 0; m < kNumModSlots; ++m) expectEquals (juce::roundToInt (get (p, slot (m, 0))), (int) choices::SrcModWheel, "all in use: nothing is replaced");

            expectWithinAbsoluteError (ui::movedPosition (p.apvts, FltCutoff, choices::DstCutoff, 0.0f), ui::parameter (p.apvts, FltCutoff).getValue(), 1.0e-4f);
            expect (ui::movedPosition (p.apvts, OscA_Pan, choices::DstPanA, -3.0f) <= 0.0f);
        }

        beginTest ("Favourites: one list, kept in a file");
        {
            const juce::TemporaryFile temp (".txt");
            const juce::String polish = juce::String::fromUTF8 ("Mój żółty bas");
            {
                Favourites f (temp.getFile());
                expect (f.toggle ("Velvet Rope Bass"));
                expect (f.toggle (polish));
                expect (f.toggle ("Init"));
                expect (! f.toggle ("Init"));
            }
            const Favourites again (temp.getFile());
            expect (again.contains ("Velvet Rope Bass") && again.contains (polish) && ! again.contains ("Init"));

            VoltAudioProcessor p;
            auto& pm = p.getPresetManager();
            const auto preset = pm.getPresets()[3].name;
            const bool was = pm.isFavourite (pm.getPresets()[3]);
            ui::PresetFilter filter;
            filter.favourites = true;
            const auto count = filter.apply (pm).size();
            pm.getFavourites().toggle (preset);
            expectEquals ((int) filter.apply (pm).size(), (int) count + (was ? -1 : 1));
            pm.getFavourites().toggle (preset);                             // as it was before the test
            expectEquals ((int) filter.apply (pm).size(), (int) count);
        }
    }
};

static LfoTests lfoTests;
