#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <type_traits>
#include <utility>
#include "rack.hpp"
#include "sapphire_vcvrack.hpp"
#include "sapphire_random.hpp"

namespace Sapphire
{
    constexpr unsigned NSTEREO = 2;
    constexpr unsigned NPOLY = 16;
    constexpr float VOICE_OCTAVE_SPAN = 4.5;       // +/- this many octaves from C4 center (match VCV VCO range)
    constexpr float VOICE_OCTAVE_FADE = 0.5;       // what portion of the upper VOICE_OCTAVE_SPAN fades amplitude to zero
    constexpr float PEAK_VOLTS = 5;
    constexpr double OVERLAP_FADE_SECONDS = 0.1;    // how long a ringing note takes to fade out when it has to stop early

    constexpr float MapKnob(float x, float y1, float y2)
    {
        return Remap<float>(x, -1, +1, y1, y2);
    }

    constexpr float AmplitudeForPitch(float voct)
    {
        if (voct <= -VOICE_OCTAVE_SPAN || voct >= +VOICE_OCTAVE_SPAN)
            return 0;

        if (voct <= -VOICE_OCTAVE_SPAN + VOICE_OCTAVE_FADE)
            return (voct + VOICE_OCTAVE_SPAN) / VOICE_OCTAVE_FADE;

        if (voct >= VOICE_OCTAVE_SPAN - VOICE_OCTAVE_FADE)
            return (VOICE_OCTAVE_SPAN - voct) / VOICE_OCTAVE_FADE;

        return 1;
    }

    struct StereoFrame
    {
        std::array<float, NSTEREO> sample{};
        float phase{};

        explicit StereoFrame() {}

        explicit StereoFrame(float left, float right, float _phase)
        {
            sample[0] = left;
            sample[1] = right;
            phase = _phase;
        }
    };


    constexpr unsigned NUM_DYNAMIC_PARAMS = 4;


    enum class PitchMode
    {
        Follow,
        SampleHoldGate,
        SampleHoldLoop,
        Glide,
    };


    struct PitchTracker
    {
        PitchMode mode{};
        float pitch{};          // V/OCT relative to C4 (261.63 Hz).
        unsigned counter = 0;   // remaining frames before latch occurs
        unsigned limit = 48;    // roughly 1 ms at 48 kHz, but caller is free to calculate more precisely
        bool latched = false;

        void initialize()
        {
            latched = false;
            counter = 0;
        }

        void update(const GateTriggerReceiver& receiver, float voct, float glideOctavesPerSample, bool eocTrigger)
        {
            switch (mode)
            {
                default:
                    // Automatically convert invalid modes to FOLLOW.
                    mode = PitchMode::Follow;
                    [[fallthrough]];

                case PitchMode::Follow:
                {
                    pitch = voct;
                    latched = false;
                }
                break;

                case PitchMode::SampleHoldGate:
                case PitchMode::SampleHoldLoop:
                {
                    if (receiver.isTriggerActive() || ((mode == PitchMode::SampleHoldLoop) && eocTrigger))
                    {
                        latched = false;
                        counter = 0;
                    }
                    else if (!latched && receiver.isGateActive())
                    {
                        if (counter < limit)
                            ++counter;
                        else
                            latched = true;
                    }

                    if (!latched)
                        pitch = voct;
                }
                break;

                case PitchMode::Glide:
                {
                    latched = false;
                    if (pitch < voct)
                        pitch = std::min<float>(voct, pitch + glideOctavesPerSample);
                    else if (pitch > voct)
                        pitch = std::max<float>(voct, pitch - glideOctavesPerSample);
                }
                break;
            }
        }
    };


    enum class AdsrState
    {
        Quiet,
        Attack,
        Decay,
        Release,
    };


    struct VoiceOutput
    {
        SapphireRandom rand{rack::random::u64()};
        bool ringRotateTrigger{};           // one-shot trigger
        bool eocTrigger{};                  // one-shot trigger on the exact end-of-cycle sample, for v/oct sample-and-hold timing
        TriggerSender eocTriggerSender;     // envelope end-of-cycle trigger when envelope becomes zero after release
        double envelopeFraction{};
        AdsrState envelopeState{};

        void initialize()
        {
            ringRotateTrigger = false;
            envelopeState = AdsrState::Quiet;
            envelopeFraction = 0;
            eocTrigger = false;
            eocTriggerSender.initialize();
        }

        void update(AdsrState state, double fraction, bool eoc, bool rotate, double sampleRateHz)
        {
            ringRotateTrigger = rotate;
            envelopeState = state;
            envelopeFraction = fraction;
            eocTrigger = eoc;
            eocTriggerSender.process(sampleRateHz, eoc);
        }
    };


    struct VoiceContext
    {
        GateTriggerReceiver gateTriggerReceiver;
        float attack{};
        float decay{};
        float sustain{};
        float release{};
        float mod[NUM_DYNAMIC_PARAMS]{};    // Dynamic parameters. Their meaning depends on the selected engine.
        float pan{};        // -1 .. +1
        PitchTracker trackerPitch;
        PitchTracker trackerFreq;
        PitchTracker trackerOct;

        explicit VoiceContext()
        {
            initialize();
        }

        void initialize()
        {
            gateTriggerReceiver.initialize();
            trackerPitch.initialize();
            trackerFreq.initialize();
            trackerOct.initialize();
        }

        // Start from the pitch where another note left off, so that Glide moves from that note to this one.
        void continuePitchFrom(const VoiceContext& other)
        {
            trackerPitch.pitch = other.trackerPitch.pitch;
            trackerFreq.pitch  = other.trackerFreq.pitch;
            trackerOct.pitch   = other.trackerOct.pitch;
        }

        void updateGatePitch(float gateVoltage, float pitch, float freq, float oct, float glideOctavesPerSample, const VoiceOutput& vox, bool notesCanOverlap)
        {
            gateTriggerReceiver.update(gateVoltage);

            // When notes can overlap, a note keeps its pitch from when its gate goes low until it is silent.
            // If a new gate arrives before then, it is about to start a different note, and the new pitch belongs to that note.
            const bool isRinging = notesCanOverlap && (
                gateTriggerReceiver.isGateActive()
                    ? (vox.envelopeState == AdsrState::Release)
                    : (vox.envelopeState != AdsrState::Quiet)
            );

            if (!isRinging)
            {
                trackerPitch.update(gateTriggerReceiver, pitch, glideOctavesPerSample, vox.eocTrigger);
                trackerFreq.update(gateTriggerReceiver, freq, glideOctavesPerSample, vox.eocTrigger);
                trackerOct.update(gateTriggerReceiver, oct, glideOctavesPerSample, vox.eocTrigger);
            }
        }

        float getPitchVoct() const
        {
            return trackerPitch.pitch + trackerFreq.pitch + trackerOct.pitch;
        }

        float getFrequency() const
        {
            return std::exp2(getPitchVoct()) * C4_FREQUENCY_HZ;
        }

        float amplitudeForPitch() const
        {
            return AmplitudeForPitch(getPitchVoct());
        }
    };


    inline double RampTimeSeconds(double knob)      // knob in range [-1, +1]
    {
        return TenToPower(2*knob - 1);
    }


    struct VoiceOptions
    {
        bool isLoopModeEnabled{};
        bool isNoteStackingEnabled{};

        void initialize()
        {
            isLoopModeEnabled = false;
            isNoteStackingEnabled = false;
        }
    };


    struct AdsrEnvelope
    {
        AdsrState state{};
        double fraction{};          // 0 = silence, 1 = full power envelope; linear scale
        double decaySeconds{};      // time offset into DECAY phase, otherwise 0.
        double decayRampTime{1};    // the total decay time that `decaySeconds` is relative to

        void initialize()
        {
            state = AdsrState::Quiet;
            fraction = 0;
            decaySeconds = 0;
            decayRampTime = 1;
        }

        double process(double sampleRateHz, const VoiceContext &context, VoiceOutput& vox, const VoiceOptions& options);
    };


    constexpr unsigned BlepZeroCrossings = 16;
    constexpr unsigned BlepLengthSamples = 2 * BlepZeroCrossings;
    constexpr unsigned BlepOversample = 16;
    using blep_t = rack::dsp::MinBlepGenerator<BlepZeroCrossings, BlepOversample, float>;

    // Returns how many samples a BLEP delays a step, on average.
    double BlepDelaySamples(const blep_t& blep);


    struct MonoSideInfo         // any parameters that differ from left/right sides
    {
        float detuneFactor{};
    };


    inline float InstantFrequency(const VoiceContext& context, const MonoSideInfo& side)
    {
        return context.getFrequency() * side.detuneFactor;
    }


    inline float DeltaPhase(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side)
    {
        // Return change in 0 <= phase <= 1 over expressed in fractional periods/sample.
        return InstantFrequency(context, side) / sampleRateHz;
    }


    constexpr unsigned VoiceOversample = 4;
    constexpr unsigned VoiceQuality = 32;
    constexpr float VoiceDecimatorCutoff = 0.17;    // mitigate aliasing while preserving high frequency response
    using decimator_t = rack::dsp::Decimator<VoiceOversample, VoiceQuality, float>;


    struct BlepSquareResult
    {
        float delta{};
        float area{};
        float duty{};
        float splitFactor{};    // SPLIT pulses reduce the average height of the high and low portions by this factor

        explicit BlepSquareResult(float _delta, float _area, float _duty, float _splitFactor)
            : delta(_delta)
            , area(_area)
            , duty(_duty)
            , splitFactor(_splitFactor)
            {}
    };


    struct MonoVoiceEngine
    {
        float phase = 0;            // 0 <= phase < 1
        float square = 0;           // pure signal at ±1, not scaled for 5 volts.
        bool prevState = false;     // helps track phase wraparound from 1 back to 0.
        blep_t blep;                // for anti-aliasing discontinuities between samples
        bool supportsSaturation = false;
        bool usesOversampling = false;
        decimator_t decimator{VoiceDecimatorCutoff};

        virtual void initialize() = 0;
        virtual float update(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox) = 0;
        BlepSquareResult blepSquare(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side);

        float process(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox);
    };


    struct SineEngine : MonoVoiceEngine
    {
        float y1{};
        float y2{};

        explicit SineEngine()
        {
            supportsSaturation = true;
            usesOversampling = true;
        }
        void initialize() override;
        float update(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox) override;
    };


    struct TriangleEngine : MonoVoiceEngine
    {
        float triangle = 0;    // integral of BLEP-ed square
        bool isStarting = true;
        double blepDelay = BlepDelaySamples(blep);

        float settledStart(const BlepSquareResult& br) const;
        void initialize() override;
        float update(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox) override;
    };


    struct SawEngine : MonoVoiceEngine
    {
        double blepDelay = BlepDelaySamples(blep);

        void initialize() override;
        float update(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox) override;
    };


    struct SquareEngine : MonoVoiceEngine
    {
        void initialize() override;
        float update(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox) override;
    };


    struct WindEngine : MonoVoiceEngine
    {
        static constexpr unsigned NSTAGES = 3;
        std::array<StateVariableFilter<float>, NSTAGES> filterStage;    // bandpass filters in series
        std::normal_distribution<float> dist {0.0f, 1.0f};

        explicit WindEngine()
        {
            supportsSaturation = true;
            WindEngine::initialize();
        }

        void initialize() override;
        float update(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox) override;
    };


    struct SilenceEngine : MonoVoiceEngine
    {
        // The silence model makes no audio. Belle still runs the envelope and
        // pitch trackers, so it can provide the ENV, PITCH and EOC outputs to
        // drive another VCO, while using almost no CPU time.

        void initialize() override {}

        float update(float, const VoiceContext&, const MonoSideInfo&, VoiceOutput&) override
        {
            return 0;   // never called: StereoSource::process returns before rendering audio
        }
    };


    template <typename mono_engine_t>
    constexpr bool IsSilentEngine = std::is_same_v<mono_engine_t, SilenceEngine>;


    struct PolyStereoFrame
    {
        unsigned nchannels{};
        std::array<StereoFrame, NPOLY> poly;
    };


    struct ScalarFrame
    {
        unsigned nchannels{};
        std::array<float, NPOLY> poly{};
    };


    struct PolyResult
    {
        PolyStereoFrame audio;      // mixed audio from all simultaneous notes on the ring
        PolyStereoFrame graph;      // single waveform audio for oscilloscope graphing
        PolyStereoFrame phase;
        ScalarFrame env;

        void setChannelCount(unsigned n)
        {
            audio.nchannels = n;
            graph.nchannels = n;
            phase.nchannels = n;
            env.nchannels = n;
        }
    };


    struct NoteInfo
    {
        VoiceContext    context;
        VoiceOutput     vox;
        double          fadeGain = 1;       // less than 1 only for a ringing note that had to stop early (see mixRingingNotes)

        void initialize()
        {
            fadeGain = 1;
            context.initialize();
            vox.initialize();
        }
    };


    constexpr unsigned NSIMUL = 8;      // maximum simultaneous notes per channel (1 current + NSIMUL-1 in envelope-release)

    // Extra ring positions where the oldest notes fade out after newer notes replace them.
    // The fade speed doubles at each position, so a note finishes fading before its position
    // is reused if notes start at least OVERLAP_FADE_SECONDS / (2^NSPARE - 1) apart.
    // For NSPARE = 4, that is 6.7 ms, or 150 notes per second on one channel.
    constexpr unsigned NSPARE = 4;
    constexpr unsigned NRING = NSIMUL + NSPARE;


    struct NoteRing
    {
        std::array<NoteInfo, NRING> noteArray;
        unsigned currentIndex{};

        NoteRing()
        {
            initialize();
        }

        void initialize()
        {
            for (NoteInfo& note : noteArray)
                note.initialize();

            currentIndex = 0;
        }

        NoteInfo& currentNote()
        {
            return noteArray[currentIndex];
        }
    };


    struct PolyStereoVoice
    {
        using string = std::string;

        std::array<NoteRing, NPOLY> noteRingForChannel;
        VoiceOptions options;
        bool isFadingRingingNotes = false;      // true after note stacking is turned off, until all ringing notes are silent
        string name;
        string mod0;
        string mod1;
        string mod2;
        string mod3;

        explicit PolyStereoVoice(const string& _name, const string& m0, const string& m1, const string& m2, const string& m3)
            : name(_name)
            , mod0(m0)
            , mod1(m1)
            , mod2(m2)
            , mod3(m3)
        {
            PolyStereoVoice_initialize();
        }

        void PolyStereoVoice_initialize()
        {
            options.initialize();
            isFadingRingingNotes = false;
            for (NoteRing& ring : noteRingForChannel)
                ring.initialize();
        }

        virtual void initialize()
        {
            PolyStereoVoice_initialize();
        }

        virtual PolyResult process(float sampleRateHz, unsigned nchannels) = 0;

        virtual bool isSilent() const = 0;

        NoteInfo& currentNoteForChannel(unsigned c)
        {
            return noteRingForChannel[c].currentNote();
        }

        virtual void eraseNote(unsigned c, unsigned r)
        {
            noteRingForChannel[c].noteArray[r].initialize();
        }

        void enableNoteStacking(bool enable);
    };


    template <typename mono_engine_t, unsigned MonoVoiceLog>
    struct StereoSource
    {
        static constexpr unsigned MonoVoiceCount = (1 << MonoVoiceLog);
        std::array<mono_engine_t, MonoVoiceCount> chorus;
        std::array<StateVariableFilter<float>, MonoVoiceCount> lopass{};  // lazy-initialized via flag `needSnap`
        AdsrEnvelope  envelope;
        bool needSnap = true;
        float lpResonance = 0.3;
        float detuneWeight = 1;

        void initialize()
        {
            for (mono_engine_t& voice : chorus)
                voice.initialize();

            envelope.initialize();
            needSnap = true;        // initialize lopass filters right before processing the next audio frame
        }

        float saturation(float v, float d)
        {
            static constexpr float margin = 0.001;
            static constexpr float headroom = PEAK_VOLTS * 1.05;

            const float dabs = std::abs(d);
            if (!chorus[0].supportsSaturation || (dabs <= margin))
                return v;

            const float x = v / headroom;
            const float k = 1 + 5*dabs;
            float y;
            if (d > +margin)
            {
                y = std::tanh(k*x) / std::tanh(k);
            }
            else
            {
                static constexpr float R = 0.36;
                static constexpr float Q = 2.5;
                y = std::sin(R*(k + Q)*x);
            }

            y *= PEAK_VOLTS;

            static constexpr float fade = 0.1;
            const float u = (dabs - margin) / fade;
            if (u >= 0 && u <= 1)
                y = LinearMix<float>(u, v, y);

            return y;
        }

        float updateVoice(unsigned k, float sampleRateHz, const VoiceContext& context, VoiceOutput& vox, MonoSideInfo& side, float env, float lopassCornerFreqHz)
        {
            float audio = chorus[k].process(sampleRateHz, context, side, vox);
            audio = saturation(audio, context.mod[1]);
            audio = lopass[k].process(sampleRateHz, lopassCornerFreqHz, lpResonance, env*audio).lowpass;
            return audio;
        }

        StereoFrame process(float sampleRateHz, const VoiceContext& context, VoiceOutput& vox, const VoiceOptions& options)
        {
            float env = envelope.process(sampleRateHz, context, vox, options);

            if constexpr (IsSilentEngine<mono_engine_t>)
            {
                // Only the envelope matters. Don't spend any time rendering audio.
                return StereoFrame(0, 0, 0);
            }

            // In addition to the ADSR envelope, we have a frequency attenuation envelope.
            // Always track the center frequency pitch.
            env *= context.amplitudeForPitch();

            if (env == 0)   // Are we completely silent right now?
            {
                // Anti-click: force lazy init of the lowpass filters as soon as we are no longer silent.
                needSnap = true;

                // Don't burn CPU updating the voice models on silent samples.
                return StereoFrame(0, 0, 0);
            }

            // Calculate detune.
            const float detune = context.mod[0];    // range = [0, 1]: the caller clamps knob + attenuverter*CV.

            std::array<MonoSideInfo, MonoVoiceCount> sideArray;
            static_assert(MonoVoiceCount >= 2);     // otherwise we can't have stereo detuning

            // Calculate a spectrum of detuning factors to smear out the pitch frequency.
            const float tuneShift = 0.014 * detuneWeight * FourthPower(detune);
            const float loFactor = 1 + tuneShift;
            const float hiFactor = 1 - tuneShift;

            for (unsigned k = 0; k < MonoVoiceCount; ++k)
            {
                float u = static_cast<float>(k) / (MonoVoiceCount-1);
                sideArray[k].detuneFactor = LinearMix<float>(u, loFactor, hiFactor);
            }

            const float lopassCornerFreqHz = std::min<float>(
                std::exp2(1.5 + 5.5*context.mod[3]) * C4_FREQUENCY_HZ,
                sampleRateHz/2
            );

            if (needSnap)
            {
                needSnap = false;
                for (auto& f : lopass)
                    f.initialize();
            }

            if constexpr (MonoVoiceCount == 2)
            {
                // Most stereo models are simply a pair of two voices: (left, right).
                const float L = updateVoice(0, sampleRateHz, context, vox, sideArray[0], env, lopassCornerFreqHz);
                const float R = updateVoice(1, sampleRateHz, context, vox, sideArray[1], env, lopassCornerFreqHz);
                const PanningFactors pf = Panning(context.pan);
                return StereoFrame(pf.left*L, pf.right*R, chorus[0].phase);
            }
            else
            {
                // Models like 'saw' use a chorus effect with more than 2 voices running.
                // Use the PAN knob's raw range [-1, +1] for all intermediate angular calculations.
                // This allows us to do all the angle calculations first, then call Panning().
                // Center of monaural field is at 0 "knobs", my new unit of angular measure.
                // The left ear is at -1 knobs, the right ear is at +1 knobs.
                // Arrange the voices around a semicircular arc in the stereo knob range [-1, +1].

                // CHORUS: the number of saw engines we actually render (variable CPU load).
                const float chorusCountRaw = std::exp2(MapKnob(context.mod[1], 1, MonoVoiceLog));
                const unsigned chorusCount = std::clamp<unsigned>(std::ceil(chorusCountRaw), 2, MonoVoiceCount);

                // The center angle is defined by context.pan.
                // The total angular spread is defined by the SPREAD control.
                static constexpr float maxSpread = 10.0;
                const float spread = maxSpread * Cube(MapKnob(context.mod[2], 0, 1));
                float leftSum = 0;
                float rightSum = 0;
                for (unsigned k = 0; k < chorusCount; ++k)
                {
                    float audio = updateVoice(k, sampleRateHz, context, vox, sideArray[k], env, lopassCornerFreqHz);
                    if (k+1 == chorusCount)
                        audio *= (1 - (chorusCount-chorusCountRaw));   // final voice fader/attenuation
                    const float pos = Remap<float>(k, 0, chorusCountRaw, context.pan-spread, context.pan+spread);
                    const PanningFactors pf = Panning(pos);
                    leftSum  += pf.left  * audio;
                    rightSum += pf.right * audio;
                }

                const float denom = std::sqrt(2 * chorusCountRaw);
                return StereoFrame(leftSum/denom, rightSum/denom, chorus[0].phase);
            }
        }
    };


    template <typename mono_engine_t, unsigned MonoVoiceLog = 1>
    struct AdsrVoiceEngine : PolyStereoVoice
    {
        static_assert(MonoVoiceLog >= 1);   // min = 2 voices (required for stereo)
        static_assert(MonoVoiceLog <= 8);   // max = 256 voices (absolute limit for CPU usage)
        static constexpr unsigned MonoVoiceCount = (1 << MonoVoiceLog);
        using stereo_source_t = StereoSource<mono_engine_t, MonoVoiceLog>;

        struct VoiceRing
        {
            std::array<stereo_source_t, NRING> sourceArray;        // current source index is shared with NoteRing::currentIndex

            void initialize()
            {
                for (stereo_source_t& source : sourceArray)
                    source.initialize();
            }

            void setDetuneWeight(float w)
            {
                for (stereo_source_t& source : sourceArray)
                    source.detuneWeight = w;
            }
        };

        std::array<VoiceRing, NPOLY> voiceRingForChannel;

        explicit AdsrVoiceEngine(const char *_name, const char *m0, const char *m1, const char *m2, const char *m3, float detuneWeight = 1.0)
            : PolyStereoVoice(_name, m0, m1, m2, m3)
        {
            for (VoiceRing& vr : voiceRingForChannel)
                vr.setDetuneWeight(detuneWeight);

            AdsrVoiceEngine_initialize();
        }

        void AdsrVoiceEngine_initialize()
        {
            for (VoiceRing& vr : voiceRingForChannel)
                vr.initialize();
        }

        void initialize() override
        {
            PolyStereoVoice::initialize();
            AdsrVoiceEngine_initialize();
        }

        bool isSilent() const override
        {
            return IsSilentEngine<mono_engine_t>;
        }

        void eraseNote(unsigned c, unsigned r) override
        {
            PolyStereoVoice::eraseNote(c, r);
            voiceRingForChannel[c].sourceArray[r].initialize();
        }

        // Mix the notes that are still ringing on channel `c`, other than its current note.
        // Returns true if any of them are still ringing afterward.
        bool mixRingingNotes(StereoFrame& audio, float sampleRateHz, unsigned c)
        {
            NoteRing& noteRing = noteRingForChannel[c];
            const double change = 1/(OVERLAP_FADE_SECONDS * sampleRateHz);
            bool ringing = false;
            for (unsigned age = 1; age < NRING; ++age)      // age = how many notes have started since this one
            {
                const unsigned r = (noteRing.currentIndex + NRING - age) % NRING;
                stereo_source_t& source = voiceRingForChannel[c].sourceArray[r];
                if (source.envelope.state == AdsrState::Quiet)
                    continue;

                // Anti-click: a ringing note that has to stop early fades out instead of stopping instantly.
                // Each note has its own gain, because a note that was current until now must stay at full volume.
                NoteInfo& note = noteRing.noteArray[r];
                double gainStep;
                if (age >= NSIMUL)
                    gainStep = -change * (1 << (age - NSIMUL));     // too many notes: fade faster as we get closer to reusing this ring position
                else if (options.isNoteStackingEnabled)
                    gainStep = +change;     // usually already 1, unless note stacking was turned off and quickly back on
                else
                    gainStep = -change;     // note stacking was turned off
                note.fadeGain = std::clamp<double>(note.fadeGain + gainStep, 0, 1);
                if (note.fadeGain == 0)
                {
                    eraseNote(c, r);
                    continue;
                }

                note.context.gateTriggerReceiver.initialize();   // force gate low, in case it was high when we left it
                const StereoFrame frame = source.process(sampleRateHz, note.context, note.vox, options);
                const float gain = static_cast<float>(note.fadeGain);
                audio.sample[0] += gain * frame.sample[0];
                audio.sample[1] += gain * frame.sample[1];
                ringing = true;
            }
            return ringing;
        }

        // Silence the ringing notes on channels that are not in use, so they can't come back later.
        void eraseRingingNotes(unsigned firstChannel)
        {
            for (unsigned c = firstChannel; c < NPOLY; ++c)
                for (unsigned r = 0; r < NRING; ++r)
                    if (r != noteRingForChannel[c].currentIndex && voiceRingForChannel[c].sourceArray[r].envelope.state != AdsrState::Quiet)
                        eraseNote(c, r);
        }

        PolyResult process(float sampleRateHz, unsigned nchannels) override
        {
            const bool mixRinging = options.isNoteStackingEnabled || isFadingRingingNotes;
            bool ringing = false;
            if (isFadingRingingNotes)
                eraseRingingNotes(nchannels);

            PolyResult result;
            result.setChannelCount(nchannels);
            for (unsigned c = 0; c < nchannels; ++c)
            {
                NoteRing& noteRing = noteRingForChannel[c];
                VoiceRing& voiceRing = voiceRingForChannel[c];

                NoteInfo& currentNote = noteRing.currentNote();
                stereo_source_t& currentSource = voiceRing.sourceArray[noteRing.currentIndex];   // voiceRing and noteRing are indexed by noteRing.currentIndex
                result.graph.poly[c] = currentSource.process(sampleRateHz, currentNote.context, currentNote.vox, options);
                result.audio.poly[c] = result.graph.poly[c];    // graph and audio are the same, unless note stacking is enabled (see below)
                result.phase.poly[c].sample[0] = currentSource.chorus[0].phase;
                result.phase.poly[c].sample[1] = currentSource.chorus[1].phase;
                result.env.poly[c] = currentSource.envelope.fraction;

                if (mixRinging && mixRingingNotes(result.audio.poly[c], sampleRateHz, c))
                    ringing = true;

                if (options.isNoteStackingEnabled)
                {
                    if (currentNote.vox.ringRotateTrigger)
                    {
                        // Cycle to the next (note, source) pair in the parallel rings.
                        noteRing.currentIndex = (noteRing.currentIndex + 1) % NRING;

                        // We are taking over a (note, source) pair that has normally finished fading out.
                        // It can still be playing if notes start extremely fast, so force it into the quiet state.
                        NoteInfo& nextNote = noteRing.noteArray[noteRing.currentIndex];
                        nextNote.initialize();
                        nextNote.context.continuePitchFrom(currentNote.context);
                        voiceRing.sourceArray[noteRing.currentIndex].initialize();
                    }
                }
            }

            if (!ringing)
                isFadingRingingNotes = false;

            return result;
        }
    };

    // The following optimized sine function was copied from VCV Rack's VCO source code.
    template <typename T>
    inline T sin_2pi_9(T x)
    {
        // Shift argument to [-1, 1]
        x = T(2) * x - T(1);
        T x2 = x * x;
        return x * (x2 - T(1)) * (T(3.1415211942925003) + x2 * (T(-2.0247734792732333) + x2 * (T(0.51749274223813413) + x2 * T(-0.063691093590695858))));
    }
}