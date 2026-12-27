#include "SynthEngine.h"

namespace volt
{
SynthEngine::SynthEngine()
{
    for (int p = 0; p < NumParams; ++p)
        if (spec (p).type == ParamType::Float)
            floatParams.push_back (p);

    const auto& divs = choices::tempoDivisions();
    for (int i = 0; i < divs.size() && i < (int) lfoDivBeats.size(); ++i)
        lfoDivBeats[(size_t) i] = choices::divisionToBeats (divs[i]);
    const auto& ar = choices::arpRates();
    for (int i = 0; i < ar.size() && i < (int) arpRateBeats.size(); ++i)
        arpRateBeats[(size_t) i] = choices::divisionToBeats (ar[i]);
    const auto& dt = choices::delayTimes();
    for (int i = 0; i < dt.size() && i < (int) delayBeats.size(); ++i)
        delayBeats[(size_t) i] = choices::divisionToBeats (dt[i]);
    const auto& pr = choices::pumpRates();
    for (int i = 0; i < pr.size() && i < (int) pumpBeats.size(); ++i)
        pumpBeats[(size_t) i] = choices::divisionToBeats (pr[i]);

    for (int p = 0; p < NumParams; ++p)
        raw.v[(size_t) p] = spec (p).defaultValue;
}

void SynthEngine::prepare (double sr, int maxBlockSize)
{
    sampleRate = sr;
    ctx.sampleRate = sr;
    for (int i = 0; i < kMaxVoices; ++i)
        voices[(size_t) i].prepare (sr, 0x1234567u + (uint32_t) i * 7919u);
    globalLfo[0].reset (0.0, 99u);
    globalLfo[1].reset (0.25, 199u);
    arp.prepare (sr);
    fx.prepare (sr, maxBlockSize);
    reset();
}

void SynthEngine::reset()
{
    for (auto& v : voices)
        v.reset();
    stackSize = 0;
    modWheel = aftertouch = 0.0f;
    pitchWheel = bendSmooth = 0.0f;
    sustainDown = false;
    keyHeld.fill (false);
    keySustained.fill (false);
    lastNotePitch = -1.0f;
    smInit = false;
    freePpq = 0.0;
    arp.reset();
    fx.reset();
    fxSilentSamples = 0;
    fxAsleep = false;
}

int SynthEngine::getNumActiveVoices() const noexcept
{
    int n = 0;
    for (const auto& v : voices)
        n += v.isActive() ? 1 : 0;
    return n;
}

// ---------------------------------------------------------------------------------------------
void SynthEngine::handleMidi (const juce::MidiMessage& m) noexcept
{
    if (m.isNoteOn())
    {
        midiNoteOn (m.getNoteNumber(), m.getFloatVelocity());
    }
    else if (m.isNoteOff())
    {
        midiNoteOff (m.getNoteNumber());
    }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        if (cc == 1)
            modWheel = (float) m.getControllerValue() / 127.0f;
        else if (cc == 64)
            setSustain (m.getControllerValue() >= 64);
        else if (cc == 120)
            allNotesOff (true);
        else if (cc == 123)
            allNotesOff (false);
    }
    else if (m.isPitchWheel())
    {
        pitchWheel = juce::jlimit (-1.0f, 1.0f, (float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    }
    else if (m.isChannelPressure())
    {
        aftertouch = (float) m.getChannelPressureValue() / 127.0f;
    }
    else if (m.isAftertouch())
    {
        for (auto& v : voices)
            if (v.isActive() && v.note == m.getNoteNumber())
                v.polyPressure = (float) m.getAfterTouchValue() / 127.0f;
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        allNotesOff (m.isAllSoundOff());
    }
}

void SynthEngine::midiNoteOn (int note, float velocity) noexcept
{
    if (note >= 0 && note < 128)
    {
        keyHeld[(size_t) note] = true;
        keySustained[(size_t) note] = false;   // pressed again: the new note takes over
    }
    if (raw.b (ArpOn))
        arp.noteOn (note, velocity);
    else
        noteOn (note, velocity);
}

void SynthEngine::midiNoteOff (int note) noexcept
{
    if (note >= 0 && note < 128)
    {
        keyHeld[(size_t) note] = false;
        if (sustainDown)
        {
            keySustained[(size_t) note] = true;
            return;
        }
    }
    if (raw.b (ArpOn))
        arp.noteOff (note);
    else
        noteOff (note);
}

void SynthEngine::setSustain (bool down) noexcept
{
    if (down == sustainDown)
        return;
    sustainDown = down;
    if (down)
        return;
    for (int n = 0; n < 128; ++n)
        if (keySustained[(size_t) n])
        {
            keySustained[(size_t) n] = false;
            if (! keyHeld[(size_t) n])
                midiNoteOff (n);
        }
}

void SynthEngine::allNotesOff (bool hard) noexcept
{
    keyHeld.fill (false);
    keySustained.fill (false);
    arp.reset();
    for (auto& v : voices)
    {
        if (hard)
            v.kill();
        else if (v.isActive())
            v.release();
    }
    stackSize = 0;
}

void SynthEngine::noteOn (int note, float velocity) noexcept
{
    const int mode = raw.i (VoiceMode);
    const bool glideOn = raw[Glide] > 1.0e-3f;

    if (mode == choices::Poly)
    {
        Voice* target = nullptr;
        for (auto& v : voices) // same note already sounding: retrigger it
            if (v.isActive() && v.note == note) { target = &v; break; }

        if (target == nullptr)
            for (auto& v : voices)
                if (! v.isActive()) { target = &v; break; }

        if (target == nullptr) // steal: oldest released voice, otherwise the oldest voice
        {
            for (auto& v : voices)
                if (v.isReleasing() && (target == nullptr || v.age < target->age))
                    target = &v;
            if (target == nullptr)
                for (auto& v : voices)
                    if (target == nullptr || v.age < target->age)
                        target = &v;
        }

        const float startPitch = (glideOn && lastNotePitch >= 0.0f) ? lastNotePitch : (float) note;
        target->age = ++ageCounter;
        target->start (note, velocity, target->isActive() && glideOn ? target->currentPitch : startPitch, true, ctx);
        if (! glideOn)
            target->currentPitch = (float) note;
    }
    else
    {
        // Mono / Legato: one voice, last-note priority.
        for (int i = 0; i < stackSize; ++i)
            if (stackNotes[(size_t) i] == note)
            {
                for (int j = i; j < stackSize - 1; ++j)
                {
                    stackNotes[(size_t) j] = stackNotes[(size_t) j + 1];
                    stackVel[(size_t) j] = stackVel[(size_t) j + 1];
                }
                --stackSize;
                break;
            }
        const bool othersHeld = stackSize > 0;
        if (stackSize < (int) stackNotes.size())
        {
            stackNotes[(size_t) stackSize] = note;
            stackVel[(size_t) stackSize] = velocity;
            ++stackSize;
        }

        Voice& v = voices[0];
        v.age = ++ageCounter;
        if (mode == choices::Legato && othersHeld && v.isActive())
        {
            v.glideTo (note);
            if (! glideOn)
                v.currentPitch = (float) note;
        }
        else
        {
            const bool canGlide = glideOn && v.isActive() && (mode == choices::Mono);
            const float from = canGlide ? v.currentPitch : (float) note;
            v.start (note, velocity, from, true, ctx);
        }
    }
    lastNotePitch = (float) note;
}

void SynthEngine::noteOff (int note) noexcept
{
    const int mode = raw.i (VoiceMode);
    if (mode == choices::Poly)
    {
        for (auto& v : voices)
            if (v.isGateOn() && v.note == note)
                v.release();
        return;
    }

    int idx = -1;
    for (int i = 0; i < stackSize; ++i)
        if (stackNotes[(size_t) i] == note) { idx = i; break; }
    if (idx < 0)
        return;
    for (int j = idx; j < stackSize - 1; ++j)
    {
        stackNotes[(size_t) j] = stackNotes[(size_t) j + 1];
        stackVel[(size_t) j] = stackVel[(size_t) j + 1];
    }
    --stackSize;

    Voice& v = voices[0];
    if (v.note != note)
        return;

    if (stackSize > 0)
    {
        const int back = stackNotes[(size_t) stackSize - 1];
        if (mode == choices::Legato)
        {
            v.glideTo (back);
            if (raw[Glide] <= 1.0e-3f)
                v.currentPitch = (float) back;
        }
        else
        {
            v.start (back, stackVel[(size_t) stackSize - 1], raw[Glide] > 1.0e-3f ? v.currentPitch : (float) back, true, ctx);
        }
        lastNotePitch = (float) back;
    }
    else
    {
        v.release();
    }
}

// ---------------------------------------------------------------------------------------------
void SynthEngine::beginChunk (int n) noexcept
{
    const float alpha = smInit ? smoothAlpha (n, sampleRate, 0.012f) : 1.0f;
    for (int p : floatParams)
        sm[(size_t) p] += (raw.v[(size_t) p] - sm[(size_t) p]) * alpha;
    const float cutPitch = hzToPitch (raw[FltCutoff]);
    smCutoffPitch += (cutPitch - smCutoffPitch) * alpha;
    if (! smInit)
    {
        for (int p = 0; p < NumParams; ++p)
            if (spec (p).type != ParamType::Float)
                sm[(size_t) p] = raw.v[(size_t) p];
        smCutoffPitch = cutPitch;
        smInit = true;
    }

    ctx.raw = &raw;
    ctx.smooth = sm.data();
    ctx.cutoffPitch = smCutoffPitch;

    const auto& bank = WavetableBank::get();
    ctx.table[0] = &bank[raw.i (OscA_Table)];
    ctx.table[1] = &bank[raw.i (OscB_Table)];
    const auto fade = [alpha] (float& now, bool isOn)
    {
        const float on = isOn ? 1.0f : 0.0f;
        now += (on - now) * alpha;
        if (std::abs (on - now) < 1.0e-4f) now = on;
    };
    for (int o = 0; o < 2; ++o)
    {
        fade (oscOn[o], raw.b (OscA_On + o));
        ctx.oscOn[o] = oscOn[o];
    }
    ctx.modWheel = modWheel;
    ctx.aftertouch = aftertouch;
    // Pitch bend glides over ~5 ms so a stepped wheel does not produce audible pitch steps.
    const float bendTarget = pitchWheel * (float) raw.i (BendRange);
    bendSmooth += (bendTarget - bendSmooth) * (smInit ? smoothAlpha (n, sampleRate, 0.005f) : 1.0f);
    if (std::abs (bendTarget - bendSmooth) < 1.0e-4f)
        bendSmooth = bendTarget;
    ctx.bendSemis = bendSmooth;
    for (int m = 0; m < kNumMacros; ++m)
        ctx.macros[m] = sm[(size_t) (Macro1 + m)];

    const double bpm = juce::jlimit (20.0, 999.0, transport.bpm);
    for (int l = 0; l < 2; ++l)
    {
        const int b = Lfo1_Shape + l * kLfoParamCount;
        const bool sync = raw.b (b + 1);
        double inc;
        double beats = 1.0;
        if (sync)
        {
            beats = lfoDivBeats[(size_t) juce::jlimit (0, (int) lfoDivBeats.size() - 1, raw.i (b + 3))];
            inc = (bpm / 60.0) / beats / sampleRate;
        }
        else
        {
            inc = (double) raw[b + 2] / sampleRate;
        }
        ctx.lfoInc[l] = inc;
        ctx.lfoOnce[l] = raw.b (Lfo1_Once + l);
        ctx.lfoRetrig[l] = raw.b (b + 5) || ctx.lfoOnce[l];
        ctx.lfoTable[l] = raw.b (Lfo1_Drawn + l) ? &lfoTables[l].read() : nullptr;
        ctx.lfoShape[l] = raw.i (b + 0);
        fade (lfoOn[l], raw.b (Lfo1_On + l));
        ctx.lfoDepth[l] = sm[(size_t) (b + 4)] * lfoOn[l];
        globalLfo[l].setShape (ctx.lfoShape[l], ctx.lfoTable[l]);
        if (sync)
            globalLfo[l].setPhase (chunkPpq / beats);
        else
            globalLfo[l].advance (inc, n);
        ctx.lfoGlobal[l] = globalLfo[l].value() * ctx.lfoDepth[l];
    }

    ctx.numSlots = 0;
    for (int m = 0; m < kNumModSlots; ++m)
    {
        const int b = Mod1_Src + m * kModSlotParamCount;
        const int src = raw.i (b), dst = raw.i (b + 1);
        const float amt = sm[(size_t) (b + 2)];
        if (src > 0 && dst > 0 && src < choices::NumModSources && dst < choices::NumModDests && std::abs (amt) > 1.0e-5f)
            ctx.slots[(size_t) ctx.numSlots++] = { src, dst, amt };
    }

    const float glide = raw[Glide];
    ctx.glideAlpha = glide > 1.0e-3f ? 1.0f - std::exp (-4.6051702f * (float) n / (glide * (float) sampleRate)) : 1.0f;
}

const Voice* SynthEngine::newestVoice() const noexcept
{
    const Voice* newest = nullptr;
    for (const auto& v : voices)
        if (v.isActive() && (newest == nullptr || v.age > newest->age))
            newest = &v;
    return newest;
}

void SynthEngine::showLfos() noexcept
{
    const auto* v = newestVoice();
    shownSounding.store (v != nullptr, std::memory_order_relaxed);
    for (int l = 0; l < 2 && v != nullptr; ++l)
    {
        shownPhase[l].store (ctx.lfoRetrig[l] ? v->getLfoPhase (l) : (float) globalLfo[l].getPhase(), std::memory_order_relaxed);
        shownValue[l].store (v->lastLfo[l], std::memory_order_relaxed);
    }
}

void SynthEngine::computeGlobalMods (float* dst) const noexcept
{
    // Global targets use free-running LFOs, controllers, macros and the newest sounding voice. An LFO that plays once per note
    // has no free-running copy: it follows that voice.
    const Voice* newest = newestVoice();

    float src[choices::NumModSources] {};
    src[choices::SrcLfo1] = ctx.lfoOnce[0] ? onceHeld[0] : ctx.lfoGlobal[0];
    src[choices::SrcLfo2] = ctx.lfoOnce[1] ? onceHeld[1] : ctx.lfoGlobal[1];
    src[choices::SrcFilterEnv] = newest != nullptr ? newest->lastFenv : 0.0f;
    src[choices::SrcVelocity] = newest != nullptr ? newest->velocity : 0.0f;
    src[choices::SrcModWheel] = modWheel;
    src[choices::SrcAftertouch] = aftertouch;
    src[choices::SrcKeyTrack] = newest != nullptr ? clampf ((newest->currentPitch - 60.0f) / 60.0f, -1.0f, 1.0f) : 0.0f;
    for (int m = 0; m < kNumMacros; ++m)
        src[choices::SrcMacro1 + m] = ctx.macros[m];
    src[choices::SrcModEnv] = newest != nullptr ? newest->lastMenv : 0.0f;
    src[choices::SrcRandom] = newest != nullptr ? newest->randomValue : 0.0f;

    for (int i = 0; i < ctx.numSlots; ++i)
        dst[ctx.slots[(size_t) i].dst] += ctx.slots[(size_t) i].amt * src[ctx.slots[(size_t) i].src];
}

void SynthEngine::renderChunk (float* L, float* R, int n) noexcept
{
    beginChunk (n);
    std::fill (L, L + n, 0.0f);
    std::fill (R, R + n, 0.0f);
    bool sounding = false;
    for (auto& v : voices)
    {
        sounding = sounding || v.isActive();
        v.render (ctx, L, R, n);
    }
    if (sounding)
    {
        fxSilentSamples = 0;
        fxAsleep = false;
    }
    else if (fxAsleep)
    {
        chunkPpq += (double) n / sampleRate * (transport.bpm / 60.0);
        return;   // output stays silent, the effects keep their (already silent) state
    }

    for (int l = 0; l < 2; ++l)
        if (const auto* v = ctx.lfoOnce[l] ? newestVoice() : nullptr)
            onceHeld[l] = v->lastLfo[l];
        else
            onceHeld[l] *= lfoOn[l];

    float gdst[choices::NumModDests] {};
    computeGlobalMods (gdst);

    FxParams fp;
    fp.distType = raw.i (DistType);
    fp.distKeepLow = raw.b (DistKeepLow);
    fp.distDrive = sm[DistDrive] + gdst[choices::DstDistDrive];
    fp.distTone = sm[DistTone];
    fp.distMix = sm[DistMix] + gdst[choices::DstDistMix];
    // "Mod FX Mix" in the matrix moves the mix of chorus, phaser and flanger (old presets used one of them).
    fp.choRate = sm[ChoRate];
    fp.choDepth = sm[ChoDepth];
    fp.choMix = sm[ChoMix] + gdst[choices::DstModFxMix];
    fp.phaRate = sm[PhaRate];
    fp.phaDepth = sm[PhaDepth];
    fp.phaMix = sm[PhaMix] + gdst[choices::DstModFxMix];
    fp.flaRate = sm[FlaRate];
    fp.flaDepth = sm[FlaDepth];
    fp.flaMix = sm[FlaMix] + gdst[choices::DstModFxMix];
    fp.fxfType = raw.i (FxfType);
    fp.fxfCutoff = sm[FxfCutoff];
    fp.fxfRes = sm[FxfRes];
    fp.fxfMix = sm[FxfMix];
    fp.eqLowFreq = sm[EqLowFreq];
    fp.eqLowGain = sm[EqLowGain];
    fp.eqMidFreq = sm[EqMidFreq];
    fp.eqMidGain = sm[EqMidGain];
    fp.eqMidQ = sm[EqMidQ];
    fp.eqHighFreq = sm[EqHighFreq];
    fp.eqHighGain = sm[EqHighGain];
    fp.revLowCut = sm[RevLowCut];
    fp.revHighCut = sm[RevHighCut];
    fp.compThreshold = sm[CompThreshold];
    fp.compRatio = sm[CompRatio];
    fp.compAttack = raw[CompAttack];
    fp.compRelease = raw[CompRelease];
    fp.compGain = sm[CompGain];
    fp.pumpAmount = sm[PumpAmount];
    fp.pumpBeats = pumpBeats[(size_t) juce::jlimit (0, (int) pumpBeats.size() - 1, raw.i (PumpRate))];
    fp.dlyMode = raw.i (DlyMode);
    fp.dlyBeats = delayBeats[(size_t) juce::jlimit (0, choices::delayTimes().size() - 1, raw.i (DlyTime))];
    fp.dlyFeedback = sm[DlyFeedback];
    fp.dlyMix = sm[DlyMix] + gdst[choices::DstDelayMix];
    fp.revSize = sm[RevSize];
    fp.revDamp = sm[RevDamp];
    fp.revMix = sm[RevMix] + gdst[choices::DstReverbMix];
    fp.squash = sm[Squash];
    fp.outGainDb = sm[OutGain];
    // Switched-off effects: mix / amount forced to zero (they fade out and stop costing CPU).
    if (! raw.b (FxDistOn)) fp.distMix = 0.0f;
    if (! raw.b (FxChorusOn)) fp.choMix = 0.0f;
    if (! raw.b (FxPhaserOn)) fp.phaMix = 0.0f;
    if (! raw.b (FxFlangerOn)) fp.flaMix = 0.0f;
    if (! raw.b (FxFilterOn)) fp.fxfMix = 0.0f;
    fp.eqOn = raw.b (FxEqOn);
    if (! raw.b (FxPumpOn)) fp.pumpAmount = 0.0f;
    if (! raw.b (FxDelayOn)) fp.dlyMix = 0.0f;
    if (! raw.b (FxReverbOn)) fp.revMix = 0.0f;
    fp.compOn = raw.b (FxCompOn);
    if (! fp.compOn) fp.squash = 0.0f;
    {
        const auto packed = fxOrderPacked.load (std::memory_order_relaxed);
        for (int i = 0; i < fx::NumEffects; ++i)
            fp.order[(size_t) i] = (int) ((packed >> (4 * i)) & 0xF);
    }
    fp.ppq = chunkPpq;
    fp.bpm = transport.bpm;
    fx.process (L, R, n, fp);

    if (! sounding)
    {
        float peak = 0.0f;
        for (int i = 0; i < n; ++i)
            peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
        fxSilentSamples = peak < 1.0e-5f ? fxSilentSamples + n : 0;
        // Silence must outlast the gap between two echoes, or a quiet moment between repeats would cut the tail.
        const double delaySec = fp.dlyMix > 1.0e-4f ? fp.dlyBeats * 60.0 / juce::jlimit (20.0, 999.0, transport.bpm) : 0.0;
        if ((double) fxSilentSamples > sampleRate * (1.0 + 1.5 * delaySec))
            fxAsleep = true;
    }

    chunkPpq += (double) n / sampleRate * (transport.bpm / 60.0);
}

void SynthEngine::process (float* outL, float* outR, int numSamples, const juce::MidiBuffer& midi,
                           const ParamSnapshot& params, const TransportInfo& t) noexcept
{
    raw = params;
    transport = t;
    if (transport.playing)
    {
        chunkPpq = transport.ppq;
    }
    else
    {
        chunkPpq = freePpq;
        freePpq += (double) numSamples / sampleRate * (transport.bpm / 60.0);
    }

    const int mode = raw.i (VoiceMode);
    if (mode != lastMode)
    {
        if (lastMode >= 0)
            allNotesOff (false);
        lastMode = mode;
    }
    const bool arpOn = raw.b (ArpOn);
    if (arpOn != lastArpOn)
    {
        allNotesOff (false);
        lastArpOn = arpOn;
    }

    const double bpm = juce::jlimit (20.0, 999.0, transport.bpm);
    const double beatsPerSample = bpm / 60.0 / sampleRate;
    const double blockBeat = chunkPpq;
    const double arpStep = arpRateBeats[(size_t) juce::jlimit (0, choices::arpRates().size() - 1, raw.i (ArpRate))];
    const int arpMode = raw.i (ArpMode), arpOct = raw.i (ArpOct);
    const float arpGate = raw[ArpGate];

    auto it = midi.begin();
    const auto end = midi.end();
    int pos = 0;
    while (pos < numSamples)
    {
        while (it != end && (*it).samplePosition <= pos)
        {
            handleMidi ((*it).getMessage());
            ++it;
        }
        int next = numSamples;
        if (it != end)
            next = std::min (next, std::max ((*it).samplePosition, pos + 1));
        if (arpOn)
        {
            const int a = arp.tick (blockBeat + (double) pos * beatsPerSample, transport.playing, beatsPerSample, arpStep,
                                    arpMode, arpOct, arpGate,
                                    [this] (int nn, float v) { noteOn (nn, v); },
                                    [this] (int nn) { noteOff (nn); });
            if (a < numSamples)
                next = std::min (next, pos + a);
        }
        const int n = std::min (kChunk, next - pos);
        renderChunk (outL + pos, outR + pos, n);
        pos += n;
    }
    while (it != end) // events stamped past the block end
    {
        handleMidi ((*it).getMessage());
        ++it;
    }
    showLfos();
}
} // namespace volt
