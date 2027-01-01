// Sapphire Belle for VCV Rack, by Don Cross <cosinekitty@gmail.com>
// https://github.com/cosinekitty/sapphire

#include <atomic>
#include <cassert>
#include <cstring>
#include "sapphire_vcvrack.hpp"
#include "sapphire_widget.hpp"
#include "sapphire_voice.hpp"
#include "chaos_fountain.hpp"
#include "sapphire_smoother.hpp"

namespace Sapphire
{
    namespace Belle
    {
        struct BelleModule;

        constexpr int OctaveRange = 4;            // +/- octave range around default frequency

        // The DETUNE knob range is also the final clamped range after adding attenuverter*CV.
        constexpr float DetuneMin = 0;
        constexpr float DetuneMax = 1;
        constexpr float DetuneDefault = 0.5;

        constexpr unsigned nBatchSize = PORT_MAX_CHANNELS;
        using fountain_t = ChaosFountain<nBatchSize>;
        using rand_t = fountain_t::random_t;
        using batch_t = ChaosBatch<nBatchSize>;
        using randbits_t = RandomBitSource<rand_t>;

        enum ParamId
        {
            FREQ_PARAM,
            FREQ_ATTEN,
            OCT_PARAM,
            OCT_ATTEN,
            ATTACK_PARAM,
            ATTACK_ATTEN,
            DECAY_PARAM,
            DECAY_ATTEN,
            SUSTAIN_PARAM,
            SUSTAIN_ATTEN,
            RELEASE_PARAM,
            RELEASE_ATTEN,
            MOD_PARAM_0,
            MOD_PARAM_1,
            MOD_PARAM_2,
            MOD_PARAM_3,
            MOD_ATTEN_0,
            MOD_ATTEN_1,
            MOD_ATTEN_2,
            MOD_ATTEN_3,
            MODEL_SELECT_PARAM,
            CHAOS_SPEED_PARAM,
            CHAOS_SPEED_ATTEN,
            CHAOS_LEVEL_PARAM,
            CHAOS_LEVEL_ATTEN,
            PITCH_MODE_BUTTON_PARAM,
            CHAOS_RANDOMIZE_BUTTON_PARAM,
            CHAOS_FREEZE_BUTTON_PARAM,
            CHAOS_DISPLAY_VOLTAGES_BUTTON_PARAM,
            PAN_PARAM,
            PAN_ATTEN,
            OUTPUT_MODE_BUTTON_PARAM,
            GLIDE_PARAM,
            GLIDE_ATTEN,
            LEVEL_PARAM,
            LEVEL_ATTEN,
            FREQ_MODE_BUTTON_PARAM,
            OCT_MODE_BUTTON_PARAM,
            CHAOS_SPREAD_PARAM,
            CHAOS_SPREAD_ATTEN,
            FREQ_POLY_BUTTON,
            OCT_POLY_BUTTON,
            GLIDE_POLY_BUTTON,
            PAN_POLY_BUTTON,
            ATTACK_POLY_BUTTON,
            DECAY_POLY_BUTTON,
            SUSTAIN_POLY_BUTTON,
            RELEASE_POLY_BUTTON,
            MOD_POLY_BUTTON_0,
            MOD_POLY_BUTTON_1,
            MOD_POLY_BUTTON_2,
            MOD_POLY_BUTTON_3,
            LEVEL_POLY_BUTTON,
            CHAOS_TOGGLE_POLY_PARAM,
            CHAOS_OUTPUT_CHANNELS_PARAM,
            CHAOS_OUTPUT_LEVEL_PARAM,
            DRONE_BUTTON_PARAM,
            LOOP_BUTTON_PARAM,
            NOTE_OVERLAP_BUTTON_PARAM,

            PARAMS_LEN
        };

        enum InputId
        {
            GATE_INPUT,
            PITCH_INPUT,
            FREQ_CV_INPUT,
            OCT_CV_INPUT,
            ATTACK_CV_INPUT,
            DECAY_CV_INPUT,
            SUSTAIN_CV_INPUT,
            RELEASE_CV_INPUT,
            MOD_CV_INPUT_0,
            MOD_CV_INPUT_1,
            MOD_CV_INPUT_2,
            MOD_CV_INPUT_3,
            CHAOS_SPEED_CV_INPUT,
            CHAOS_LEVEL_CV_INPUT,
            PAN_CV_INPUT,
            GLIDE_CV_INPUT,
            LEVEL_CV_INPUT,
            CHAOS_SPREAD_CV_INPUT,
            MODEL_INPUT,

            INPUTS_LEN
        };

        enum OutputId
        {
            AUDIO_LEFT_OUTPUT,
            AUDIO_RIGHT_OUTPUT,
            ENVELOPE_OUTPUT,
            PITCH_OUTPUT,
            CHAOS_OUTPUT,
            EOC_OUTPUT,

            OUTPUTS_LEN
        };

        enum LightId
        {
            LIGHTS_LEN
        };


        constexpr unsigned DefaultEngineIndex = 0;

        constexpr float SpreadMix(float spread, float vc, float vneg, float vpos)
        {
            return (spread < 0)
                ? LinearMix<float>(-spread, vc, vneg)
                : LinearMix<float>(+spread, vc, vpos);
        }


        constexpr unsigned SpreadMask(float spread, unsigned cMask, unsigned negMask, unsigned posMask)
        {
            unsigned mask = 0;
            if (-1 < spread && spread < +1)
                mask |= cMask;
            if (spread < 0)
                mask |= negMask;
            if (spread > 0)
                mask |= posMask;
            return mask;
        }


        inline ChaosItem ChaosSpreadMix(
            float spread,
            const ChaosItem& center,
            const ChaosItem& neg,
            const ChaosItem& pos)
        {
            float voltage = SpreadMix(spread, center.signal, neg.signal, pos.signal);
            unsigned originMask = SpreadMask(spread, center.originMask, neg.originMask, pos.originMask);
            return ChaosItem(voltage, originMask);
        }


        struct GraphWidget : OpaqueWidget
        {
            BelleModule* belleModule{};

            explicit GraphWidget(BelleModule* bmod, const std::string& prefix)
                : belleModule(bmod)
            {
                ComponentLocation upperLeft  = FindComponent("belle", prefix + "_upper_left");
                ComponentLocation lowerRight = FindComponent("belle", prefix + "_lower_right");
                box.pos.x = mm2px(upperLeft.cx);
                box.pos.y = mm2px(upperLeft.cy);
                box.size.x = mm2px(lowerRight.cx - upperLeft.cx);
                box.size.y = mm2px(lowerRight.cy - upperLeft.cy);
            }

            void draw(const DrawArgs& args) override
            {
                drawBlackRectangle(args);
                OpaqueWidget::draw(args);   // in case we ever have children to draw on top
            }

            void drawBlackRectangle(const DrawArgs& args)
            {
                math::Rect r = box.zeroPos();
                nvgBeginPath(args.vg);
                nvgRect(args.vg, RECT_ARGS(r));
                nvgFillColor(args.vg, SCHEME_BLACK);
                nvgFill(args.vg);
            }

            float sx(float i, float n) const
            {
                if (n < 2)
                    return 0;
                return box.size.x * (i/n);
            }

            float sy(float voltage, float scale) const
            {
                if (scale < 1)
                    scale = 1;
                return (box.size.y/2) * (1 - voltage/scale);
            }
        };


        struct ModelGraphWidget : GraphWidget
        {
            const std::string fontPath;

            explicit ModelGraphWidget(BelleModule* bmod)
                : GraphWidget(bmod, "model")
                , fontPath(asset::system("res/fonts/ShareTechMono-Regular.ttf"))
            {
            }

            void drawLayer(const DrawArgs& args, int layer) override;
        };


        struct EnvelopeGraphWidget : GraphWidget
        {
            float margin = mm2px(1.5);

            explicit EnvelopeGraphWidget(BelleModule* bmod)
                : GraphWidget(bmod, "envelope")
            {
            }

            float xenv(float t) const
            {
                return margin + t*(box.size.x - 2*margin);
            }

            float yenv(float e) const
            {
                return margin + (1-e)*(box.size.y - 2*margin);
            }

            void drawLayer(const DrawArgs& args, int layer) override;
        };


        struct AudioSection
        {
            unsigned front{};
            unsigned back{};

            explicit AudioSection(unsigned _front, unsigned _back)
                : front(_front)
                , back(_back)
                {}

            bool isLongEnoughToGraph() const
            {
                return front + 10 < back;
            }
        };


        struct AudioSnapshot
        {
            unsigned channel = -1;
            unsigned requestedSamples{};
            std::vector<float> signal;
            std::vector<float> phase;

            unsigned size() const
            {
                return std::min<unsigned>(signal.size(), phase.size());
            }

            void resize(unsigned n)
            {
                signal.resize(n);
                phase.resize(n);
            }

            bool isValid() const
            {
                const unsigned n = signal.size();
                return
                    (n > 0) &&
                    (n == phase.size()) &&
                    (channel < PORT_MAX_CHANNELS) &&
                    (requestedSamples > 0) &&
                    (requestedSamples < n);
            }

            float peakAmplitude(const AudioSection& w) const
            {
                float peak = 0;
                for (unsigned i = w.front; i < w.back; ++i)
                    peak = std::max<float>(peak, std::abs(signal[i]));
                return peak;
            }

            AudioSection findWave() const
            {
                // Back up by exactly one wavelength from the end.
                // Then keep searching backwards until we find the first ascending node,
                // or we hit the front of the array.
                const unsigned n = size();
                unsigned front = n;

                if (requestedSamples > front)
                    return AudioSection(0, 0);

                front -= requestedSamples;
                while (front > 0 && phase[front-1] < phase[front])
                    --front;

                unsigned back = std::min<unsigned>(n, front + requestedSamples);
                return AudioSection(front, back);
            }
        };


        struct WaveformGraphWidget : GraphWidget
        {
            float verticalScale = 0;
            bool graphRight = false;

            explicit WaveformGraphWidget(BelleModule* bmod)
                : GraphWidget(bmod, "waveform")
            {
            }

            void drawLayer(const DrawArgs& args, int layer) override;

            void drawSignalTrace(
                const DrawArgs &args,
                float vscale,
                const AudioSnapshot& s,
                const AudioSection& w
            );
        };


        struct ChaosPolyRestoreInfo
        {
            int64_t moduleId;
            int buttonParamId;
            bool oldState;
            bool newState;

            explicit ChaosPolyRestoreInfo(int64_t _moduleId, int _buttonParamId, bool _oldState, bool _newState)
                : moduleId(_moduleId)
                , buttonParamId(_buttonParamId)
                , oldState(_oldState)
                , newState(_newState)
                {}
        };


        struct ToggleAllChaosPolyAction : history::Action
        {
            using list_t = std::vector<ChaosPolyRestoreInfo>;

            list_t list;

            explicit ToggleAllChaosPolyAction(const list_t& _list)
                : list(_list)
            {
                name = "toggle all chaos mono/poly";
            }

            void undo() override;
            void redo() override;
        };


        using shuffle_t = std::array<unsigned, PORT_MAX_CHANNELS>;
        using toggle_t  = std::array<int, PORT_MAX_CHANNELS>;

        struct ChaosTransform
        {
            shuffle_t   shuffle{};
            toggle_t    toggle{};
        };

        using transform_pool_t = std::array<ChaosTransform, PARAMS_LEN>;


        constexpr float RecentAudioBufferTimeSeconds = 0.1;     // enough to capture 2 wavelengths at 20 Hz
        constexpr unsigned RecentAudioBufferCapacity = 76800;   // enough frames for VCV Rack's highest sample rate, 768 kHz

        // The audio thread writes the recent audio while the UI thread reads it to draw the waveform.
        // Lock-free atomics make that safe without ever blocking the audio thread.
        static_assert(std::atomic<float>::is_always_lock_free && std::atomic<unsigned>::is_always_lock_free);


        struct RecentAudioSample
        {
            std::atomic<float> signal{};
            std::atomic<float> phase{};

            void store(float _signal, float _phase)
            {
                signal.store(_signal, std::memory_order_relaxed);
                phase.store(_phase, std::memory_order_relaxed);
            }

            void clear()
            {
                store(0, 0);
            }
        };


        struct RecentAudioFrame
        {
            RecentAudioSample left;
            RecentAudioSample right;

            void clear()
            {
                left.clear();
                right.clear();
            }
        };


        struct RecentAudioBuffer
        {
            // Never resize `frames`: that would free memory the UI thread might be reading.
            // Only the first `frameCount` frames are in use at the current sample rate.
            std::vector<RecentAudioFrame> frames = std::vector<RecentAudioFrame>(RecentAudioBufferCapacity);
            std::atomic<unsigned> frameCount{};
            std::atomic<unsigned> activeChannel{};
            std::atomic<unsigned> nextAudioOffset{};
            std::atomic<unsigned> wavelengthSamples{};

            void initialize()
            {
                frameCount = 0;     // causes process() to clear the frames
                activeChannel = 0;
                nextAudioOffset = 0;
                wavelengthSamples = 0;
            }

            void process(float sampleRateHz, PolyResult& result)
            {
                const int bufferSizeNeeded = std::ceil(RecentAudioBufferTimeSeconds * sampleRateHz);
                if (bufferSizeNeeded > 0)
                {
                    const unsigned size = std::min(static_cast<unsigned>(bufferSizeNeeded), RecentAudioBufferCapacity);
                    if (size != frameCount.load(std::memory_order_relaxed))
                    {
                        nextAudioOffset = 0;
                        for (unsigned i = 0; i < size; ++i)
                            frames[i].clear();
                        frameCount = size;
                    }

                    const unsigned offset = nextAudioOffset.load(std::memory_order_relaxed);
                    const unsigned channel = activeChannel.load(std::memory_order_relaxed);
                    const auto& signal = result.graph.poly[channel];
                    const auto& phase = result.phase.poly[channel];

                    RecentAudioFrame& rec = frames[offset];
                    rec.left.store(signal.sample[0], phase.sample[0]);
                    rec.right.store(signal.sample[1], phase.sample[1]);

                    nextAudioOffset.store((offset + 1) % size, std::memory_order_relaxed);
                }
            }
        };


        struct EngineInfo
        {
            PolyStereoVoice* engine{};
            std::array<float, PARAMS_LEN> params{};
            std::vector<SapphireAttenuverterRecord> attenRecords;

            explicit EngineInfo(PolyStereoVoice* _engine)
                : engine(_engine)
                {}
        };


        static bool ShouldRestoreParameter(unsigned paramId)
        {
            return
                paramId == FREQ_PARAM ||
                paramId == FREQ_ATTEN ||
                paramId == OCT_PARAM ||
                paramId == OCT_ATTEN ||
                paramId == ATTACK_PARAM ||
                paramId == ATTACK_ATTEN ||
                paramId == DECAY_PARAM ||
                paramId == DECAY_ATTEN ||
                paramId == SUSTAIN_PARAM ||
                paramId == SUSTAIN_ATTEN ||
                paramId == RELEASE_PARAM ||
                paramId == RELEASE_ATTEN ||
                paramId == MOD_PARAM_0 ||
                paramId == MOD_PARAM_1 ||
                paramId == MOD_PARAM_2 ||
                paramId == MOD_PARAM_3 ||
                paramId == MOD_ATTEN_0 ||
                paramId == MOD_ATTEN_1 ||
                paramId == MOD_ATTEN_2 ||
                paramId == MOD_ATTEN_3 ||
                paramId == PAN_PARAM ||
                paramId == PAN_ATTEN ||
                paramId == GLIDE_PARAM ||
                paramId == GLIDE_ATTEN ||
                paramId == FREQ_MODE_BUTTON_PARAM ||
                paramId == OCT_MODE_BUTTON_PARAM ||
                paramId == FREQ_POLY_BUTTON ||
                paramId == OCT_POLY_BUTTON ||
                paramId == GLIDE_POLY_BUTTON ||
                paramId == PAN_POLY_BUTTON ||
                paramId == ATTACK_POLY_BUTTON ||
                paramId == DECAY_POLY_BUTTON ||
                paramId == SUSTAIN_POLY_BUTTON ||
                paramId == RELEASE_POLY_BUTTON ||
                paramId == MOD_POLY_BUTTON_0 ||
                paramId == MOD_POLY_BUTTON_1 ||
                paramId == MOD_POLY_BUTTON_2 ||
                paramId == MOD_POLY_BUTTON_3;
        }


        struct EnvelopeState
        {
            AdsrState state{};
            float attack{};     // knob position [-1, +1]
            float decay{};      // knob position [-1, +1]
            float sustain{};    // fraction [0, +1]
            float release{};    // knob position [-1, +1]
            float envelopeFraction{};
        };


        struct BelleModule : SapphireModule
        {
            fountain_t fountain{rack::random::u64()};
            unsigned chaosOutputOriginMask{};
            Smoother chaosSeedSmoother{0.025};
            Smoother modelChangeSmoother{0.015};
            bool requestSeedSplash = false;
            uint64_t seedToRestore = 0;
            unsigned nPolyChannels = 1;
            transform_pool_t transformForAtten{};
            ChaosTransform chaosOutputTransform;
            AdsrVoiceEngine<SineEngine> polySine{"sine", "Detune", "Saturation", "Feedback", "Lowpass cutoff"};
            AdsrVoiceEngine<TriangleEngine> polyTriangle{"triangle", "Detune", "PWM", "Split", "Lowpass cutoff"};
            AdsrVoiceEngine<SawEngine, 4> polySaw{"saw", "Detune", "Chorus", "Spread", "Lowpass cutoff", 8.0};
            AdsrVoiceEngine<SquareEngine> polySquare{"square", "Detune", "PWM", "Split", "Lowpass cutoff"};
            AdsrVoiceEngine<WindEngine> polyWind{"wind", "Detune", "Saturation", "Resonance", "Lowpass cutoff"};
            AdsrVoiceEngine<SilenceEngine> polySilence{"silence", "Unused", "Unused", "Unused", "Unused"};
            std::vector<EngineInfo> polyEngineList;
            unsigned currentEngineIndex{};
            float mildSensitivityLevel = 0.2;
            RecentAudioBuffer recentAudio;
            EnvelopeState envelopeState;        // for graphing purposes: use the active channel in recentAudio

            BelleModule()
                : SapphireModule(PARAMS_LEN, OUTPUTS_LEN)
            {
                polyEngineList.push_back(EngineInfo(&polySine));
                polyEngineList.push_back(EngineInfo(&polyTriangle));
                polyEngineList.push_back(EngineInfo(&polySaw));
                polyEngineList.push_back(EngineInfo(&polySquare));
                polyEngineList.push_back(EngineInfo(&polyWind));
                polyEngineList.push_back(EngineInfo(&polySilence));     // keep new models after existing ones, so saved MODEL knob values keep their meaning

                config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

                configInput(GATE_INPUT, "Gate");
                configInput(PITCH_INPUT, "Pitch (V/OCT)");
                configInput(MODEL_INPUT, "Model CV");

                configOutput(ENVELOPE_OUTPUT, "Envelope");
                configOutput(PITCH_OUTPUT, "Pitch");
                configOutput(CHAOS_OUTPUT, "Chaos");
                configOutput(EOC_OUTPUT, "Envelope end-of-cycle trigger");
                configOutput(AUDIO_LEFT_OUTPUT,  "Left audio");
                configOutput(AUDIO_RIGHT_OUTPUT, "Right audio");
                configButton(OUTPUT_MODE_BUTTON_PARAM);
                configPitchModeButton(PITCH_MODE_BUTTON_PARAM, "Pitch tracker");
                configPitchModeButton(FREQ_MODE_BUTTON_PARAM,  "Frequency tracker");
                configPitchModeButton(OCT_MODE_BUTTON_PARAM,   "Octave tracker");
                configSwitch(DRONE_BUTTON_PARAM, 0, 1, 0, "Drone", {"OFF", "ON"});
                configSwitch(LOOP_BUTTON_PARAM, 0, 1, 0, "Loop", {"OFF", "ON"});
                configSwitch(NOTE_OVERLAP_BUTTON_PARAM, 0, 1, 0, "Notes per channel", {"1", std::to_string(NSIMUL) + " (higher CPU)"});

                configControlGroup("Frequency", FREQ_PARAM, FREQ_ATTEN, FREQ_CV_INPUT, -OctaveRange, +OctaveRange, 0, " Hz", 2, C4_FREQUENCY_HZ);
                configControlGroup("Octave", OCT_PARAM, OCT_ATTEN, OCT_CV_INPUT, -OctaveRange, +OctaveRange, 0);
                paramQuantities.at(OCT_PARAM)->snapEnabled = true;

                configControlGroup("Pitch glide (portamento)", GLIDE_PARAM, GLIDE_ATTEN, GLIDE_CV_INPUT, -2, +1, -1, " sec/oct", 10);
                configControlGroup("Panning", PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT, -1, +1, 0, "%", 0, 100);
                configControlGroup("Attack", ATTACK_PARAM, ATTACK_ATTEN, ATTACK_CV_INPUT, -1, +1, -1, " ms", 100, 100);
                configControlGroup("Decay", DECAY_PARAM, DECAY_ATTEN, DECAY_CV_INPUT, -1, +1, 0, " ms", 100, 100);
                configControlGroup("Sustain", SUSTAIN_PARAM, SUSTAIN_ATTEN, SUSTAIN_CV_INPUT, 0, 1, 1, "%", 0, 100);
                configControlGroup("Release", RELEASE_PARAM, RELEASE_ATTEN, RELEASE_CV_INPUT, -1, +1, 0, " ms", 100, 100);
                configControlGroup("Output level", LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT, 0, 2, 1, " dB", -10, 20*3);

                configControlGroup("", MOD_PARAM_0 + 0, MOD_ATTEN_0 + 0, MOD_CV_INPUT_0 + 0, DetuneMin, DetuneMax, DetuneDefault);     // ADSR: detune
                configControlGroup("", MOD_PARAM_0 + 1, MOD_ATTEN_0 + 1, MOD_CV_INPUT_0 + 1, -1, +1,  0  );
                configControlGroup("", MOD_PARAM_0 + 2, MOD_ATTEN_0 + 2, MOD_CV_INPUT_0 + 2, -1, +1,  0  );
                configControlGroup("", MOD_PARAM_0 + 3, MOD_ATTEN_0 + 3, MOD_CV_INPUT_0 + 3, -1, +1, +1  );     // ADSR: lowpass filter cutoff freq

                configParam(MODEL_SELECT_PARAM, 0, engineCount()-1, DefaultEngineIndex, "Model");
                paramQuantities.at(MODEL_SELECT_PARAM)->snapEnabled = true;

                configParam(CHAOS_OUTPUT_CHANNELS_PARAM, 0, PORT_MAX_CHANNELS, 0, "Chaos output channels");
                paramQuantities.at(CHAOS_OUTPUT_CHANNELS_PARAM)->snapEnabled = true;

                configParam(CHAOS_OUTPUT_LEVEL_PARAM, 0, 2, 1, "Chaos level", " dB", -10, 20*3);

                attenuverterChaosOptIn(FREQ_ATTEN,      ChaoticModulation::Polyphonic, 1);
                attenuverterChaosOptIn(OCT_ATTEN,       ChaoticModulation::Polyphonic, 1);
                attenuverterChaosOptIn(GLIDE_ATTEN,     ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(PAN_ATTEN,       ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(ATTACK_ATTEN,    ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(DECAY_ATTEN,     ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(SUSTAIN_ATTEN,   ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(RELEASE_ATTEN,   ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(MOD_ATTEN_0 + 0, ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(MOD_ATTEN_0 + 1, ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(MOD_ATTEN_0 + 2, ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(MOD_ATTEN_0 + 3, ChaoticModulation::Polyphonic, mildSensitivityLevel);
                attenuverterChaosOptIn(LEVEL_ATTEN,     ChaoticModulation::Polyphonic, 1);

                configChaosBox();
                configPolyButtons();

                initialize();
            }

            void configPitchModeButton(int buttonParamId, const std::string& name)
            {
                configSwitch(
                    buttonParamId,
                    static_cast<float>(PitchMode::Follow),
                    static_cast<float>(PitchMode::Glide),
                    static_cast<float>(PitchMode::Follow),
                    name,
                    {
                        "FOLLOW",                   // PitchMode::Follow
                        "SAMPLE & HOLD / GATE",     // PitchMode::SampleHoldGate
                        "SAMPLE & HOLD / LOOP",     // PitchMode::SampleHoldLoop
                        "GLIDE"                     // PitchMode::Glide
                    }
                );
            }

            void configChaosBox()
            {
                configControlGroup("Chaos speed",  CHAOS_SPEED_PARAM, CHAOS_SPEED_ATTEN, CHAOS_SPEED_CV_INPUT, -ChaosOctaveRange, +ChaosOctaveRange);
                configControlGroup("Chaos level",  CHAOS_LEVEL_PARAM, CHAOS_LEVEL_ATTEN, CHAOS_LEVEL_CV_INPUT, 0, 2, 1, " dB", -10, 20*3);
                configControlGroup("Chaos spread", CHAOS_SPREAD_PARAM, CHAOS_SPREAD_ATTEN, CHAOS_SPREAD_CV_INPUT, -1, +1, 0, "%", 0, 100);
                configButton(CHAOS_RANDOMIZE_BUTTON_PARAM, "Randomize chaotic CV");
                configButton(CHAOS_FREEZE_BUTTON_PARAM);
                configButton(CHAOS_DISPLAY_VOLTAGES_BUTTON_PARAM)->defaultValue = 1;
                configButton(CHAOS_TOGGLE_POLY_PARAM, "Toggle all mono/poly");
                attenuverterChaosOptIn(CHAOS_SPEED_ATTEN, ChaoticModulation::Monophonic);
            }

            void configPolyButton(int buttonId)
            {
                configSwitch(buttonId, 0, 1, 0, "Chaos", {"MONOPHONIC", "POLYPHONIC"});
            }

            void configPolyButtons()
            {
                configPolyButton(FREQ_POLY_BUTTON);
                configPolyButton(OCT_POLY_BUTTON);
                configPolyButton(GLIDE_POLY_BUTTON);
                configPolyButton(PAN_POLY_BUTTON);
                configPolyButton(ATTACK_POLY_BUTTON);
                configPolyButton(DECAY_POLY_BUTTON);
                configPolyButton(SUSTAIN_POLY_BUTTON);
                configPolyButton(RELEASE_POLY_BUTTON);
                configPolyButton(MOD_POLY_BUTTON_0 + 0);
                configPolyButton(MOD_POLY_BUTTON_0 + 1);
                configPolyButton(MOD_POLY_BUTTON_0 + 2);
                configPolyButton(MOD_POLY_BUTTON_0 + 3);
                configPolyButton(LEVEL_POLY_BUTTON);
            }

            bool shouldDisplayChaosVoltages() override
            {
                return isButtonEnabled(CHAOS_DISPLAY_VOLTAGES_BUTTON_PARAM);
            }

            unsigned chaosVoltagesCount() override
            {
                return nPolyChannels;
            }

            unsigned engineCount() const
            {
                return polyEngineList.size();
            }

            void initialize()
            {
                resetFountain(fountain.getSeed());
                chaosOutputOriginMask = 0;
                chaosSeedSmoother.initialize();
                modelChangeSmoother.initialize();
                params.at(OUTPUT_MODE_BUTTON_PARAM).setValue(1);    // polyphonic output by default
                params.at(CHAOS_DISPLAY_VOLTAGES_BUTTON_PARAM).setValue(1);     // display voltage colors on attenuverters by default
                nPolyChannels = 1;
                recentAudio.initialize();
                initializeEngines();
                snapshotAllEngineSettings();
                currentChannelCount = 0;
            }

            void initializeEngines()
            {
                for (EngineInfo& info : polyEngineList)
                    if (info.engine)
                        info.engine->initialize();
            }

            // Everything random about Belle's chaos must come from this one seed,
            // so that a saved patch behaves the same way every time it is loaded.
            void resetFountain(uint64_t seed)
            {
                auto callback = [this](rand_t& gen) -> void
                {
                    randbits_t rbs(gen);

                    for (unsigned attenId = 0; attenId < PARAMS_LEN; ++attenId)
                        resetTransform(gen, rbs, transformForAtten.at(attenId));

                    resetTransform(gen, rbs, chaosOutputTransform);
                };

                fountain.reset(seed, callback);
            }

            void resetTransform(rand_t& gen, randbits_t& rbs, ChaosTransform& xform)
            {
                MakePermutation<PORT_MAX_CHANNELS, rand_t>(gen, xform.shuffle);
                validateShuffle(xform.shuffle);     // a little unit testing at startup
                makeToggle(rbs, xform.toggle);
            }

            void makeToggle(randbits_t& rbs, toggle_t& toggle)
            {
                for (int& t : toggle)
                    t = rbs.nextRandomBit() ? -1 : +1;
            }

            static void validateShuffle(const shuffle_t& shuffle)
            {
                shuffle_t tally{};

                for (unsigned c = 0; c < PORT_MAX_CHANNELS; ++c)
                    ++tally.at(shuffle.at(c));

                for (unsigned c = 0; c < PORT_MAX_CHANNELS; ++c)
                    assert(tally.at(c) == 1);
            }

            std::vector<std::string> getEngineNames() const
            {
                std::vector<std::string> list;
                for (const EngineInfo& e : polyEngineList)
                    list.push_back(e.engine->name);
                return list;
            }

            PolyStereoVoice& getCurrentEngine() const
            {
                return *polyEngineList[currentEngineIndex].engine;
            }

            bool isSilentEngineSelected() const
            {
                return getCurrentEngine().isSilent();
            }

            void onReset(const ResetEvent& e) override
            {
                SapphireModule::onReset(e);
                initialize();
            }

            json_t* dataToJson() override
            {
                json_t* root = SapphireModule::dataToJson();
                jsonSaveSeed(root, "chaosFountainSeed", fountain.getSeed());
                jsonSavePerEngineSettings(root);
                return root;
            }

            void dataFromJson(json_t* root) override
            {
                SapphireModule::dataFromJson(root);
                if (uint64_t seed = jsonLoadOrGenerateSeed(root, "chaosFountainSeed"))
                    resetFountain(seed);
                jsonLoadPerEngineSettings(root);
            }

            void jsonSavePerEngineSettings(json_t* root)
            {
                // Copy knob parameter values into the per-model persistent record.
                snapshotEngineSettings(currentEngineIndex);
                json_object_set_new(root, "currentEngineIndex", json_integer(currentEngineIndex));

                json_t* engineList = json_array();
                for (const EngineInfo& info : polyEngineList)
                {
                    json_t* jEngine = json_object();

                    json_t* paramList = json_array();
                    for (float value : info.params)
                        json_array_append_new(paramList, json_real(value));
                    json_object_set_new(jEngine, "paramList", paramList);

                    json_t* attenList = json_array();
                    for (const SapphireAttenuverterRecord& rec : info.attenRecords)
                    {
                        json_t* jrec = json_object();
                        json_object_set_new(jrec, "attenId", json_integer(rec.attenId));
                        json_object_set_new(jrec, "lowSensitivity", json_boolean(rec.persist.lowSensitivityMode));
                        json_object_set_new(jrec, "unipolar", json_boolean(rec.persist.unipolar));
                        json_object_set_new(jrec, "adjust", json_real(rec.persist.adjust));
                        json_array_append_new(attenList, jrec);
                    }
                    json_object_set_new(jEngine, "attenList", attenList);

                    json_array_append_new(engineList, jEngine);
                }
                json_object_set_new(root, "engineSettings", engineList);
            }

            SapphireAttenuverterRecord jsonLoadAttenuverter(json_t* ja)
            {
                SapphireAttenuverterRecord rec;

                if (json_t* jAttenId = json_object_get(ja, "attenId"); json_is_integer(jAttenId))
                    rec.attenId = json_integer_value(jAttenId);

                if (json_t* jLowSens = json_object_get(ja, "lowSensitivity"); json_is_boolean(jLowSens))
                    rec.persist.lowSensitivityMode = json_boolean_value(jLowSens);

                if (json_t* jUnipolar = json_object_get(ja, "unipolar"); json_is_boolean(jUnipolar))
                    rec.persist.unipolar = json_boolean_value(jUnipolar);

                if (json_t* jAdjust = json_object_get(ja, "adjust"); json_is_real(jAdjust))
                    rec.persist.adjust = json_real_value(jAdjust);

                return rec;
            }

            void jsonLoadPerEngineSettings(json_t* root)
            {
                if (json_t* jEngineIndex = json_object_get(root, "currentEngineIndex"); json_is_integer(jEngineIndex))
                    if (unsigned ei = json_integer_value(jEngineIndex); ei < engineCount())
                        currentEngineIndex = ei;

                if (json_t* jEngineList = json_object_get(root, "engineSettings"); json_is_array(jEngineList))
                {
                    const unsigned nEngines = std::min<unsigned>(engineCount(), json_array_size(jEngineList));
                    for (unsigned e = 0; e < nEngines; ++e)
                    {
                        EngineInfo& info = polyEngineList.at(e);
                        if (json_t* jEngine = json_array_get(jEngineList, e); json_is_object(jEngine))
                        {
                            if (json_t* paramList = json_object_get(jEngine, "paramList"); json_is_array(paramList))
                            {
                                const unsigned nParams = std::min<unsigned>(PARAMS_LEN, json_array_size(paramList));
                                for (unsigned paramId = 0; paramId < nParams; ++paramId)
                                    if (json_t* jvalue = json_array_get(paramList, paramId); json_is_number(jvalue))
                                        info.params.at(paramId) = json_real_value(jvalue);
                            }

                            if (json_t* attenList = json_object_get(jEngine, "attenList"); json_is_array(attenList))
                            {
                                const unsigned nAtten = json_array_size(attenList);
                                info.attenRecords.clear();
                                for (unsigned a = 0; a < nAtten; ++a)
                                    if (json_t* ja = json_array_get(attenList, a); json_is_object(ja))
                                        info.attenRecords.push_back(jsonLoadAttenuverter(ja));
                            }
                        }
                    }
                }
            }

            void updateSelectedEngine(float sampleRateHz)
            {
                const float knob = params[MODEL_SELECT_PARAM].value;
                const float cv = inputs[MODEL_INPUT].getVoltageSum();
                const unsigned targetEngineIndex = MOD(std::round(knob + cv), engineCount());
                const bool changing = (targetEngineIndex != currentEngineIndex);

                if (modelChangeSmoother.isStable() && changing)
                    modelChangeSmoother.begin();

                modelChangeSmoother.process(sampleRateHz);

                if (modelChangeSmoother.isDelayedActionReady() && changing)
                {
                    snapshotEngineSettings(currentEngineIndex);

                    // Silence the current engine before leaving.
                    // Otherwise it leaves residual energy in the system when we come back.
                    getCurrentEngine().initialize();

                    restoreSettingsForEngine(targetEngineIndex);

                    // Switch to the new engine.
                    currentEngineIndex = targetEngineIndex;
                }
            }


            void snapshotAllEngineSettings()
            {
                const unsigned n = engineCount();
                for (unsigned i = 0; i < n; ++i)
                    snapshotEngineSettings(i);
            }


            void snapshotEngineSettings(unsigned engineIndex)
            {
                EngineInfo& info = polyEngineList.at(engineIndex);
                info.attenRecords.clear();

                for (unsigned paramId = 0; paramId < PARAMS_LEN; ++paramId)
                {
                    info.params.at(paramId) = params.at(paramId).value;
                    if (const SapphireParamInfo& p = paramInfo.at(paramId); p.isAttenuverter && ShouldRestoreParameter(paramId))
                    {
                        SapphireAttenuverterRecord rec;
                        rec.attenId = paramId;
                        rec.persist = p.context.persist;
                        info.attenRecords.push_back(rec);
                    }
                }
            }


            void restoreSettingsForEngine(unsigned engineIndex)
            {
                EngineInfo& info = polyEngineList.at(engineIndex);

                for (unsigned paramId = 0; paramId < PARAMS_LEN; ++paramId)
                    if (ShouldRestoreParameter(paramId))
                        params.at(paramId).value = info.params.at(paramId);

                for (const SapphireAttenuverterRecord& rec : info.attenRecords)
                    if (ShouldRestoreParameter(rec.attenId))
                        paramInfo.at(rec.attenId).context.persist = rec.persist;
            }


            float updateChaos(float sampleRateHz, batch_t& batch)
            {
                const bool isChaosLevelZero =
                    (params[CHAOS_LEVEL_PARAM].value == 0) &&
                    (params[CHAOS_LEVEL_ATTEN].value == 0);

                const bool isChaosFreezeButtonPressed =
                    (params[CHAOS_FREEZE_BUTTON_PARAM].value == 1);

                const float chaosGain = Cube(getControlValueVoltPerOctave(
                    CHAOS_LEVEL_PARAM,
                    CHAOS_LEVEL_ATTEN,
                    CHAOS_LEVEL_CV_INPUT,
                    0,
                    2
                ));

                const float spread = getControlValueVoltPerOctave(
                    CHAOS_SPREAD_PARAM,
                    CHAOS_SPREAD_ATTEN,
                    CHAOS_SPREAD_CV_INPUT,
                    -1,
                    +1,
                    0.2
                );

                if (!isChaosLevelZero && !isChaosFreezeButtonPressed && fountain.enabledOscillatorsMask)
                {
                    const float speedKnob = getControlValueChaos(
                        CHAOS_SPEED_PARAM,
                        CHAOS_SPEED_ATTEN,
                        CHAOS_SPEED_CV_INPUT,
                        chaosSignal(CHAOS_SPEED_ATTEN, 0),
                        -ChaosOctaveRange,
                        +ChaosOctaveRange
                    );
                    const double dt = SimulationTimeIncrement(sampleRateHz, speedKnob);
                    fountain.update(dt);
                }

                batch = fountain.getBatch(chaosGain);

                reportChaosPoly(FREQ_ATTEN,         FREQ_POLY_BUTTON,       spread, batch,  0);
                reportChaosPoly(OCT_ATTEN,          OCT_POLY_BUTTON,        spread, batch,  1);
                reportChaosPoly(ATTACK_ATTEN,       ATTACK_POLY_BUTTON,     spread, batch,  2);
                reportChaosPoly(DECAY_ATTEN,        DECAY_POLY_BUTTON,      spread, batch,  3);
                reportChaosPoly(SUSTAIN_ATTEN,      SUSTAIN_POLY_BUTTON,    spread, batch,  4);
                reportChaosPoly(RELEASE_ATTEN,      RELEASE_POLY_BUTTON,    spread, batch,  5);
                reportChaosPoly(MOD_ATTEN_0+0,      MOD_POLY_BUTTON_0 + 0,  spread, batch,  6);
                reportChaosPoly(MOD_ATTEN_0+1,      MOD_POLY_BUTTON_0 + 1,  spread, batch,  7);
                reportChaosPoly(MOD_ATTEN_0+2,      MOD_POLY_BUTTON_0 + 2,  spread, batch,  8);
                reportChaosPoly(MOD_ATTEN_0+3,      MOD_POLY_BUTTON_0 + 3,  spread, batch,  9);
                reportChaosPoly(CHAOS_SPEED_ATTEN,  -1,                     spread, batch, 10);
                reportChaosPoly(PAN_ATTEN,          PAN_POLY_BUTTON,        spread, batch, 11);
                reportChaosPoly(LEVEL_ATTEN,        LEVEL_POLY_BUTTON,      spread, batch, 12);
                reportChaosPoly(GLIDE_ATTEN,        GLIDE_POLY_BUTTON,      spread, batch, 13);

                chaosSeedSmoother.process(sampleRateHz);
                if (chaosSeedSmoother.isDelayedActionReady() && seedToRestore)
                {
                    resetFountain(seedToRestore);
                    seedToRestore = 0;
                }

                return spread;
            }

            float chaosSignal(int attenId, unsigned channel) const
            {
                static_assert(CHAOS_MAX_CHANNELS == PORT_MAX_CHANNELS);     // otherwise fix chaos_fountain.hpp
                const SapphireAttenuverterContext& context = paramInfo.at(attenId).context;
                return context.chaosArray[channel % PORT_MAX_CHANNELS].signal;
            }

            void reportChaosPoly(int attenId, int buttonId, float spread, const batch_t& batch, unsigned offset)
            {
                const bool poly = isButtonEnabledSafe(buttonId);    // use "safe" to skip buttonId == -1 for CHAOS_SPEED_ATTEN.
                const ChaosTransform& xform = transformForAtten[attenId];
                SapphireAttenuverterContext& context = paramInfo[attenId].context;
                ChaosItem negItem = batch.fetch(offset+0);
                ChaosItem posItem = batch.fetch(offset+1);
                if (poly)
                {
                    for (unsigned c = 0; c < nPolyChannels; ++c)
                    {
                        ChaosItem cItem = batch.fetch(offset + xform.shuffle[c]);
                        ChaosItem vc = cItem.multiplyScalar(xform.toggle[c]);
                        context.chaosArray[c] = ChaosSpreadMix(spread, vc, negItem, posItem);
                    }
                }
                else
                {
                    ChaosItem cItem = batch.fetch(offset + xform.shuffle[0]);
                    ChaosItem vc = cItem.multiplyScalar(xform.toggle[0]);
                    context.chaosArray[0] = ChaosSpreadMix(spread, vc, negItem, posItem);
                    for (unsigned c = 1; c < nPolyChannels; ++c)
                        context.chaosArray[c] = context.chaosArray[0];
                }
            }

            void optimizeChaosFountain()    // called by widget.step(), not module.process().
            {
                // Start with oscillators already known to be in use for the CHAOS output port.
                unsigned mask = chaosOutputOriginMask;

                // Scan through the most recent sample's chaos signals, attenuverter knobs,
                // and CV input ports to calculate the bitmask of oscillators whose outputs
                // are currently being used. Only enable oscillators that have at least one consumer.

                for (int attenId = 0; attenId < PARAMS_LEN; ++attenId)
                {
                    if (const SapphireParamInfo& param = paramInfo[attenId]; param.isAttenuverter)
                    {
                        const SapphireAttenuverterContext& context = param.context;
                        if (context.inputPortId < INPUTS_LEN)
                        {
                            unsigned nchannels = nPolyChannels;
                            if (context.chaosOption == ChaoticModulation::Monophonic)
                                nchannels = std::min<unsigned>(nchannels, 1);

                            if (!inputs[context.inputPortId].isConnected())
                                if (params[attenId].value != 0)
                                    for (unsigned c = 0; c < nchannels; ++c)
                                        mask |= context.chaosArray[c].originMask;
                        }
                    }
                }

                fountain.enabledOscillatorsMask = mask;     // the single source of truth for Belle's fountain
            }

            unsigned numChaosOutputChannels() const
            {
                // Allow user to manually override the automatic channel count by setting
                // the knob to a value 1..16.
                const unsigned knob = static_cast<unsigned>(params[CHAOS_OUTPUT_CHANNELS_PARAM].value);
                if (knob > 0 && knob <= PORT_MAX_CHANNELS)
                    return knob;

                // When the chaos output channel count knob is at zero (the default),
                // we make the output chaos signal have the same number of channels as
                // the output audio.
                return nPolyChannels;
            }

            void sendChaosOutput(float spread, const batch_t& batch, unsigned offset)
            {
                unsigned mask = 0;
                if (outputs[CHAOS_OUTPUT].isConnected())
                {
                    const unsigned nOutputChannels = numChaosOutputChannels();
                    outputs[CHAOS_OUTPUT].setChannels(nOutputChannels);

                    const float chaosGain = Cube(params[CHAOS_OUTPUT_LEVEL_PARAM].value);
                    const batch_t outbatch = fountain.getBatch(chaosGain);
                    ChaosItem vneg = outbatch.fetch(offset+0);
                    ChaosItem vpos = outbatch.fetch(offset+1);

                    for (unsigned c = 0; c < nOutputChannels; ++c)
                    {
                        ChaosItem item = outbatch.fetch(offset + chaosOutputTransform.shuffle[c]);
                        ChaosItem vc = item.multiplyScalar(chaosOutputTransform.toggle[c]);
                        ChaosItem outVoltage = ChaosSpreadMix(spread, vc, vneg, vpos);
                        outputs[CHAOS_OUTPUT].setVoltage(outVoltage.signal, c);
                        mask |= outVoltage.originMask;
                    }
                }
                chaosOutputOriginMask = mask;
            }

            PitchMode getPitchMode(int buttonParamId) const
            {
                return static_cast<PitchMode>(static_cast<int>(params[buttonParamId].value));
            }

            float nextSignal(float& voltage, int attenId, int inputId, unsigned channel)
            {
                Input& input = inputs[inputId];
                if (!input.isConnected())
                    voltage = chaosSignal(attenId, channel);
                else if (channel < static_cast<unsigned>(input.getChannels()))
                    voltage = input.getVoltage(channel);
                return voltage;
            }

            void process(const ProcessArgs& args) override
            {
                updateSelectedEngine(args.sampleRate);

                nPolyChannels = std::max(
                    1,
                    std::max(
                        inputs[GATE_INPUT].getChannels(),
                        inputs[PITCH_INPUT].getChannels()
                    )
                );

                currentChannelCount = nPolyChannels;    // keep channel count display up to date
                PolyStereoVoice& polyEngine = getCurrentEngine();

                batch_t batch;
                const float spread = updateChaos(args.sampleRate, batch);
                sendChaosOutput(spread, batch, 14);

                const PitchMode pitchMode = getPitchMode(PITCH_MODE_BUTTON_PARAM);
                const PitchMode freqMode  = getPitchMode(FREQ_MODE_BUTTON_PARAM);
                const PitchMode octMode   = getPitchMode(OCT_MODE_BUTTON_PARAM);

                const bool drone = isButtonEnabled(DRONE_BUTTON_PARAM);
                polyEngine.enableNoteStacking(isButtonEnabled(NOTE_OVERLAP_BUTTON_PARAM));
                polyEngine.options.isLoopModeEnabled = isButtonEnabled(LOOP_BUTTON_PARAM);
                const bool notesCanOverlap = polyEngine.options.isNoteStackingEnabled && !polyEngine.options.isLoopModeEnabled;

                float levelVoltage = 0;
                float gateVoltage = 0;
                float pitchVoltage = 0;
                float freqVoltage = 0;
                float octaveVoltage = 0;
                float glideVoltage = 0;
                float panVoltage = 0;
                float attackVoltage = 0;
                float decayVoltage = 0;
                float sustainVoltage = 0;
                float releaseVoltage = 0;
                float modVoltage[NUM_DYNAMIC_PARAMS]{};
                float gain[PORT_MAX_CHANNELS]{};
                for (unsigned c = 0; c < nPolyChannels; ++c)
                {
                    NoteInfo& note = polyEngine.currentNoteForChannel(c);
                    VoiceContext& context = note.context;
                    context.trackerPitch.mode = pitchMode;
                    context.trackerFreq.mode = freqMode;
                    context.trackerOct.mode = octMode;

                    nextChannelInputVoltage(gateVoltage, GATE_INPUT, c);
                    nextChannelInputVoltage(pitchVoltage, PITCH_INPUT, c);
                    nextSignal(freqVoltage, FREQ_ATTEN, FREQ_CV_INPUT, c);
                    nextSignal(octaveVoltage, OCT_ATTEN, OCT_CV_INPUT, c);
                    nextSignal(attackVoltage, ATTACK_ATTEN, ATTACK_CV_INPUT, c);
                    nextSignal(decayVoltage, DECAY_ATTEN, DECAY_CV_INPUT, c);
                    nextSignal(sustainVoltage, SUSTAIN_ATTEN, SUSTAIN_CV_INPUT, c);
                    nextSignal(releaseVoltage, RELEASE_ATTEN, RELEASE_CV_INPUT, c);
                    nextSignal(modVoltage[0], MOD_ATTEN_0, MOD_CV_INPUT_0, c);
                    nextSignal(modVoltage[1], MOD_ATTEN_1, MOD_CV_INPUT_1, c);
                    nextSignal(modVoltage[2], MOD_ATTEN_2, MOD_CV_INPUT_2, c);
                    nextSignal(modVoltage[3], MOD_ATTEN_3, MOD_CV_INPUT_3, c);
                    nextSignal(panVoltage, PAN_ATTEN, PAN_CV_INPUT, c);
                    nextSignal(levelVoltage, LEVEL_ATTEN, LEVEL_CV_INPUT, c);
                    nextSignal(glideVoltage, GLIDE_ATTEN, GLIDE_CV_INPUT, c);

                    static constexpr float gainSensitivity = 1.0 / 5.0;    // one knob unit per 5V change in CV
                    gain[c] = Cube(cvGetVoltPerOctave(LEVEL_PARAM, LEVEL_ATTEN, levelVoltage * gainSensitivity, 0, 2));
                    float freq = cvGetVoltPerOctave(FREQ_PARAM, FREQ_ATTEN, freqVoltage, -OctaveRange, +OctaveRange);
                    float oct = std::round(cvGetVoltPerOctave(OCT_PARAM, OCT_ATTEN, octaveVoltage, -OctaveRange, +OctaveRange));
                    context.pan = cvGetVoltPerOctave(PAN_PARAM, PAN_ATTEN, panVoltage, -1, +1);
                    const float glideKnob = cvGetVoltPerOctave(GLIDE_PARAM, GLIDE_ATTEN, glideVoltage, -2, +1);
                    const float glideSamples = TenToPower<float>(glideKnob) * args.sampleRate;
                    context.updateGatePitch(drone ? 10.f : gateVoltage, pitchVoltage, freq, oct, 1/glideSamples, note.vox, notesCanOverlap);
                    context.attack  = cvGetVoltPerOctave(ATTACK_PARAM,  ATTACK_ATTEN,  attackVoltage,  -1, +1);
                    context.decay   = cvGetVoltPerOctave(DECAY_PARAM,   DECAY_ATTEN,   decayVoltage,   -1, +1);
                    context.sustain = cvGetVoltPerOctave(SUSTAIN_PARAM, SUSTAIN_ATTEN, sustainVoltage,  0, +1);
                    context.release = cvGetVoltPerOctave(RELEASE_PARAM, RELEASE_ATTEN, releaseVoltage, -1, +1);
                    context.mod[0]  = cvGetVoltPerOctave(MOD_PARAM_0, MOD_ATTEN_0, modVoltage[0], DetuneMin, DetuneMax);
                    context.mod[1]  = cvGetVoltPerOctave(MOD_PARAM_1, MOD_ATTEN_1, modVoltage[1], -1, +1);
                    context.mod[2]  = cvGetVoltPerOctave(MOD_PARAM_2, MOD_ATTEN_2, modVoltage[2], -1, +1);
                    context.mod[3]  = cvGetVoltPerOctave(MOD_PARAM_3, MOD_ATTEN_3, modVoltage[3], -1, +1);
                }

                PolyResult result = polyEngine.process(args.sampleRate, nPolyChannels);
                recentAudio.process(args.sampleRate, result);

                const float antiClick = chaosSeedSmoother.getGain() * modelChangeSmoother.getGain();

                outputs[ENVELOPE_OUTPUT].setChannels(nPolyChannels);
                outputs[EOC_OUTPUT].setChannels(nPolyChannels);
                outputs[PITCH_OUTPUT].setChannels(nPolyChannels);

                bool foundTrigger = false;
                for (unsigned c = 0; c < nPolyChannels; ++c)
                {
                    const NoteInfo& note = polyEngine.currentNoteForChannel(c);

                    outputs[ENVELOPE_OUTPUT].setVoltage(10 * result.env.poly[c] * antiClick, c);
                    outputs[EOC_OUTPUT].setVoltage(note.vox.eocTriggerSender.getOutputVoltage(), c);
                    outputs[PITCH_OUTPUT].setVoltage(note.context.getPitchVoct(), c);

                    // Maintain audio data snippet to be graphed on the oscilloscope display.
                    // Any rising gate on a channel makes it become the actively graphed channel.
                    // Break ties by whichever channel number is higher (arbitrary).
                    if (note.context.gateTriggerReceiver.isTriggerActive())
                    {
                        foundTrigger = true;
                        recentAudio.activeChannel = c;
                        recentAudio.wavelengthSamples = static_cast<int>(args.sampleRate / note.context.getFrequency());
                    }
                }

                if (!foundTrigger &&
                    (result.env.nchannels > 0) &&
                    (recentAudio.activeChannel >= result.env.nchannels || result.env.poly[recentAudio.activeChannel] == 0))
                {
                    // If the active channel has gone quiet, search for any other
                    // channel that is still making sound.
                    // Pick the "loudest", based on the envelope.
                    unsigned lc = 0;
                    for (unsigned c = 1; c < result.env.nchannels; ++c)
                        if (result.env.poly[c] > result.env.poly[lc])
                            lc = c;

                    recentAudio.activeChannel = lc;
                    const float freq = polyEngine.currentNoteForChannel(lc).context.getFrequency();
                    if (std::isfinite(freq) && freq > 10 && freq < args.sampleRate/2)
                        recentAudio.wavelengthSamples = static_cast<int>(args.sampleRate / freq);
                }

                if (recentAudio.activeChannel < nPolyChannels)
                {
                    const NoteInfo& note = polyEngine.currentNoteForChannel(recentAudio.activeChannel);
                    // Keep the envelope graphics up to date.
                    // Just save knob values. Converting to time values is expensive, so only do that in graphics updates.
                    envelopeState.attack  = note.context.attack;
                    envelopeState.decay   = note.context.decay;
                    envelopeState.sustain = note.context.sustain;
                    envelopeState.release = note.context.release;

                    envelopeState.envelopeFraction = result.env.poly[recentAudio.activeChannel];
                    envelopeState.state = note.vox.envelopeState;
                }

                if (isButtonEnabled(OUTPUT_MODE_BUTTON_PARAM))
                {
                    outputs[AUDIO_LEFT_OUTPUT ].setChannels(nPolyChannels);
                    outputs[AUDIO_RIGHT_OUTPUT].setChannels(nPolyChannels);
                    for (unsigned c = 0; c < nPolyChannels; ++c)
                    {
                        outputs[AUDIO_LEFT_OUTPUT ].setVoltage(result.audio.poly[c].sample[0] * antiClick * gain[c], c);
                        outputs[AUDIO_RIGHT_OUTPUT].setVoltage(result.audio.poly[c].sample[1] * antiClick * gain[c], c);
                    }
                }
                else
                {
                    outputs[AUDIO_LEFT_OUTPUT ].setChannels(1);
                    outputs[AUDIO_RIGHT_OUTPUT].setChannels(1);
                    float sumL = 0;
                    float sumR = 0;
                    for (unsigned c = 0; c < nPolyChannels; ++c)
                    {
                        sumL += result.audio.poly[c].sample[0] * gain[c];
                        sumR += result.audio.poly[c].sample[1] * gain[c];
                    }
                    outputs[AUDIO_LEFT_OUTPUT ].setVoltage(sumL * antiClick, 0);
                    outputs[AUDIO_RIGHT_OUTPUT].setVoltage(sumR * antiClick, 0);
                }
            }

            void updateControls()
            {
                const PolyStereoVoice& engine = getCurrentEngine();
                updateDynamicControlGroup(MOD_PARAM_0, MOD_ATTEN_0, MOD_CV_INPUT_0, engine.mod0);
                updateDynamicControlGroup(MOD_PARAM_1, MOD_ATTEN_1, MOD_CV_INPUT_1, engine.mod1);
                updateDynamicControlGroup(MOD_PARAM_2, MOD_ATTEN_2, MOD_CV_INPUT_2, engine.mod2);
                updateDynamicControlGroup(MOD_PARAM_3, MOD_ATTEN_3, MOD_CV_INPUT_3, engine.mod3);

                updateToggleButtonTooltip(CHAOS_FREEZE_BUTTON_PARAM, "Chaos engine: RUNNING", "Chaos engine: STOPPED");
                updateToggleButtonTooltip(CHAOS_DISPLAY_VOLTAGES_BUTTON_PARAM, "Display chaos voltages: NO", "Display chaos voltages: YES");

                updateParamTooltip(
                    CHAOS_RANDOMIZE_BUTTON_PARAM,
                    "Randomize chaotic CV\nseed = " + SeedString(fountain.getSeed())
                );

                updateToggleButtonTooltip(
                    OUTPUT_MODE_BUTTON_PARAM,
                    "Output format: (L monophonic, R monophonic)",
                    "Output format: (L polyphonic, R polyphonic)"
                );
            }

            AudioSnapshot getAudioSnapshot(unsigned side)
            {
                AudioSnapshot s;

                s.channel = recentAudio.activeChannel;
                s.requestedSamples = 2 * recentAudio.wavelengthSamples;

                // The audio thread can change these at any time, so read each one only once.
                // Every index below is less than n, which never exceeds the fixed buffer capacity.
                const unsigned n = recentAudio.frameCount;
                const unsigned offset = recentAudio.nextAudioOffset;
                s.resize(n);

                // Return the samples in chronological order.
                for (unsigned i = 0; i < n; ++i)
                {
                    const RecentAudioFrame& ra = recentAudio.frames[(i + offset) % n];
                    const RecentAudioSample& sample = side ? ra.right : ra.left;
                    s.signal[i] = sample.signal.load(std::memory_order_relaxed);
                    s.phase[i]  = sample.phase.load(std::memory_order_relaxed);
                }

                return s;
            }

            void updateDynamicControlGroup(int paramId, int attenId, int inputId, const std::string& name)
            {
                getParamQuantity(paramId)->name = name;
                getParamQuantity(attenId)->name = name + " attenuverter";
                getInputInfo(inputId)->name = name + " CV";
            }

            void beginSeedChangeAntiClick(uint64_t seed) override
            {
                seedToRestore = seed;
                requestSeedSplash = true;
                chaosSeedSmoother.begin();
            }

            void randomizeChaos()
            {
                InvokeAction(new RandomizeChaosAction({
                    ChaosFountainRestoreInfo(id, fountain.getSeed())
                }));
            }

            void beginToggleAllChoasPoly()
            {
                static const std::initializer_list<int> toggleButtonList
                {
                    FREQ_POLY_BUTTON,
                    OCT_POLY_BUTTON,
                    ATTACK_POLY_BUTTON,
                    DECAY_POLY_BUTTON,
                    SUSTAIN_POLY_BUTTON,
                    RELEASE_POLY_BUTTON,
                    MOD_POLY_BUTTON_0,
                    MOD_POLY_BUTTON_1,
                    MOD_POLY_BUTTON_2,
                    MOD_POLY_BUTTON_3,
                    PAN_POLY_BUTTON,
                    LEVEL_POLY_BUTTON,
                    GLIDE_POLY_BUTTON
                };

                // FIXFIXFIX #1: add crossover logic for anti-click.

                std::vector<ChaosPolyRestoreInfo> list;

                unsigned active = 0;
                for (int buttonId : toggleButtonList)
                    if (isButtonEnabled(buttonId))
                        ++active;

                const float opposite = (2*active < toggleButtonList.size()) ? 1 : 0;
                for (int buttonId : toggleButtonList)
                    list.push_back(ChaosPolyRestoreInfo(id, buttonId, isButtonEnabled(buttonId), opposite));

                InvokeAction(new ToggleAllChaosPolyAction(list));
            }
        };


        struct BelleOverlayInfo
        {
            std::string engineName;
            SvgOverlay* layer{};

            explicit BelleOverlayInfo(const std::string &_engineName, SvgOverlay* _layer)
                : engineName(_engineName)
                , layer(_layer)
                {}
        };


        struct SampleHoldButton : SapphireTinyToggleButton
        {
            explicit SampleHoldButton()
            {
                addTinyButtonFrames(this, "red");
            }
        };


        struct PitchModeButton : SapphireTinyToggleButton
        {
            explicit PitchModeButton()
            {
                addFrame(Svg::load(asset::plugin(pluginInstance, "res/yellow_button_0.svg")));  // PitchMode::Follow
                addFrame(Svg::load(asset::plugin(pluginInstance, "res/yellow_button_1.svg")));  // PitchMode::SampleHoldGate
                addFrame(Svg::load(asset::plugin(pluginInstance, "res/red_button_1.svg")));     // PitchMode::SampleHoldLoop
                addFrame(Svg::load(asset::plugin(pluginInstance, "res/green_button_1.svg")));   // PitchMode::Glide
            }
        };


        struct PolyButton : SapphireTinyToggleButton
        {
            explicit PolyButton()
            {
                // HISTORICAL MARKER. The very first grey button was used here on 6 Oct 2026.
                addTinyButtonFrames(this, "grey");
            }
        };


        struct OutputModeButton : SapphireTinyToggleButton
        {
            explicit OutputModeButton()
            {
                addTinyButtonFrames(this, "green");
            }
        };


        struct DroneButton : SapphireTinyToggleButton
        {
            explicit DroneButton()
            {
                addTinyButtonFrames(this, "yellow");
            }
        };


        struct LoopButton : SapphireTinyToggleButton
        {
            explicit LoopButton()
            {
                addTinyButtonFrames(this, "red");
            }
        };


        struct ChaosTogglePolyButton : SapphireTinyActionButton
        {
            BelleModule* belleModule{};

            explicit ChaosTogglePolyButton()
            {
                addTinyButtonFrames(this, "green");
            }

            void action() override
            {
                if (belleModule)
                    belleModule->beginToggleAllChoasPoly();
            }
        };


        struct OverlapNoteButton : SapphireTinyToggleButton
        {
            explicit OverlapNoteButton()
            {
                addTinyButtonFrames(this, "green");
            }
        };


        struct UnusedParamVeil : OpaqueWidget
        {
            // Covers a knob or button that has no effect in the selected model.
            // It absorbs left clicks and hovering, so the control can't be moved
            // and shows no tooltip. Right-clicks still open the module's menu.

            explicit UnusedParamVeil(const Widget* control)
            {
                const float margin = mm2px(0.4);
                box = control->box.grow(Vec(margin, margin));
                hide();
            }

            void draw(const DrawArgs& args) override
            {
                const float radius = std::min(box.size.x, box.size.y) / 2;
                nvgBeginPath(args.vg);
                nvgRoundedRect(args.vg, 0, 0, box.size.x, box.size.y, radius);
                nvgFillColor(args.vg, nvgRGBA(0x30, 0x40, 0x58, 0x88));    // dark gray with a blue tint, so unused controls fade into the panel
                nvgFill(args.vg);
            }
        };


        struct BelleWidget : SapphireWidget
        {
            BelleModule* belleModule{};
            std::vector<BelleOverlayInfo> labelOverlayList;
            std::vector<Widget*> silenceVeilList;      // covers controls that do nothing in the silence model
            SvgOverlay* panLabel{};                     // hidden in the silence model

            explicit BelleWidget(BelleModule* module)
                : SapphireWidget("belle", asset::plugin(pluginInstance, "res/belle.svg"))
                , belleModule(module)
            {
                setModule(module);
                addChaosBoxOverlays("belle");       // must come first, to draw underneath the controls
                addKnob(MODEL_SELECT_PARAM, "model_select");
                addKnob<Trimpot>(CHAOS_OUTPUT_CHANNELS_PARAM, "chaos_channels_knob");
                addKnob<Trimpot>(CHAOS_OUTPUT_LEVEL_PARAM, "chaos_output_level");
                addSapphireInput(GATE_INPUT, "gate_input");
                addSapphireInput(PITCH_INPUT, "pitch_input");
                addSapphireInput(MODEL_INPUT, "model_input");
                addSapphireOutput(AUDIO_LEFT_OUTPUT, "audio_left_output");
                addSapphireOutput(AUDIO_RIGHT_OUTPUT, "audio_right_output");
                addSapphireOutput(ENVELOPE_OUTPUT, "envelope_output");
                addSapphireOutput(PITCH_OUTPUT, "pitch_output");
                addSapphireOutput(CHAOS_OUTPUT, "chaos_output");
                addSapphireOutput(EOC_OUTPUT, "eoc_output");
                addOutputModeButton();
                addPitchModeButton(PITCH_MODE_BUTTON_PARAM, "pitch_mode_button");
                addPitchModeButton(FREQ_MODE_BUTTON_PARAM, "freq_mode_button");
                addPitchModeButton(OCT_MODE_BUTTON_PARAM, "oct_mode_button");
                addSnapVoctFlatControlGroup("freq", FREQ_PARAM, FREQ_ATTEN, FREQ_CV_INPUT);
                addSnapVoctFlatControlGroup("oct", OCT_PARAM, OCT_ATTEN, OCT_CV_INPUT);
                addSapphireFlatControlGroup("glide", GLIDE_PARAM, GLIDE_ATTEN, GLIDE_CV_INPUT);
                addSapphireFlatControlGroup("pan", PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT);
                addSapphireFlatControlGroup("attack", ATTACK_PARAM, ATTACK_ATTEN, ATTACK_CV_INPUT);
                addSapphireFlatControlGroup("decay", DECAY_PARAM, DECAY_ATTEN, DECAY_CV_INPUT);
                addSapphireFlatControlGroup("sustain", SUSTAIN_PARAM, SUSTAIN_ATTEN, SUSTAIN_CV_INPUT);
                addSapphireFlatControlGroup("release", RELEASE_PARAM, RELEASE_ATTEN, RELEASE_CV_INPUT);
                addSapphireControlGroup("level", LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT);
                addSapphireFlatControlGroup("mod0", MOD_PARAM_0, MOD_ATTEN_0, MOD_CV_INPUT_0);
                addSapphireFlatControlGroup("mod1", MOD_PARAM_1, MOD_ATTEN_1, MOD_CV_INPUT_1);
                addSapphireFlatControlGroup("mod2", MOD_PARAM_2, MOD_ATTEN_2, MOD_CV_INPUT_2);
                addSapphireFlatControlGroup("mod3", MOD_PARAM_3, MOD_ATTEN_3, MOD_CV_INPUT_3);
                addModelDisplayWidget();
                addEnvelopeWidget();
                addWaveformWidget();
                addChaosBox();
                addPolyButtons();
                addDroneButton();
                addLoopButton();
                addOverlappingNoteButton();
                addSapphireChannelDisplay("channel_display");
                addOverlays();
                addPanLabel();
                addSilenceVeils();
            }

            void addPanLabel()
            {
                // Visible even without a module, so the module browser shows the PAN label.
                panLabel = SvgOverlay::Load("res/belle_label_pan.svg");
                addChild(panLabel);
            }

            void addParamVeil(int paramId)
            {
                if (ParamWidget* control = getParam(paramId))
                {
                    auto veil = new UnusedParamVeil(control);
                    addChild(veil);
                    silenceVeilList.push_back(veil);
                }
            }

            void addControlGroupVeils(int paramId, int attenId)
            {
                // Veil only the knob and its attenuverter. The mono/poly chaos button stays usable,
                // so the button that toggles all of them works the same way in every model.
                addParamVeil(paramId);
                addParamVeil(attenId);
            }

            void addSilenceVeils()
            {
                // Veils appear only inside the 3x4 grid of control groups, because that grid
                // is the only part of the panel that changes when the user changes models.
                // Controls outside it, such as LEVEL and the output format button, are
                // universal across all models: a silent signal can still be amplified or attenuated.
                // Ports get no veil: cables can be connected and removed as usual, and an unused
                // CV input is no different from one whose attenuverter is at zero.
                for (int m = 0; m < static_cast<int>(NUM_DYNAMIC_PARAMS); ++m)
                    addControlGroupVeils(MOD_PARAM_0 + m, MOD_ATTEN_0 + m);

                addControlGroupVeils(PAN_PARAM, PAN_ATTEN);
            }

            void addOutputModeButton()
            {
                auto button = createParamCentered<OutputModeButton>(Vec{}, belleModule, OUTPUT_MODE_BUTTON_PARAM);
                addSapphireParam(button, "output_mode_button");
            }

            void addDroneButton()
            {
                auto button = createParamCentered<DroneButton>(Vec{}, belleModule, DRONE_BUTTON_PARAM);
                addSapphireParam(button, "drone_button");
            }

            void addLoopButton()
            {
                auto button = createParamCentered<LoopButton>(Vec{}, belleModule, LOOP_BUTTON_PARAM);
                addSapphireParam(button, "loop_button");
            }

            void addOverlappingNoteButton()
            {
                auto button = createParamCentered<OverlapNoteButton>(Vec{}, belleModule, NOTE_OVERLAP_BUTTON_PARAM);
                addSapphireParam(button, "note_overlap_button");
            }

            void randomizeChaos() override
            {
                if (belleModule)
                    belleModule->randomizeChaos();
            }

            void addPitchModeButton(int buttonParamId, const std::string& label)
            {
                auto button = createParamCentered<PitchModeButton>(Vec{}, belleModule, buttonParamId);
                addSapphireParam(button, label);
            }

            void addPolyButton(int buttonParamId, const std::string& label)
            {
                auto button = createParamCentered<PolyButton>(Vec{}, belleModule, buttonParamId);
                addSapphireParam(button, label);
            }

            void addPolyButtons()
            {
                addPolyButton(FREQ_POLY_BUTTON,       "freq_poly_button");
                addPolyButton(OCT_POLY_BUTTON,        "oct_poly_button");
                addPolyButton(GLIDE_POLY_BUTTON,      "glide_poly_button");
                addPolyButton(PAN_POLY_BUTTON,        "pan_poly_button");
                addPolyButton(ATTACK_POLY_BUTTON,     "attack_poly_button");
                addPolyButton(DECAY_POLY_BUTTON,      "decay_poly_button");
                addPolyButton(SUSTAIN_POLY_BUTTON,    "sustain_poly_button");
                addPolyButton(RELEASE_POLY_BUTTON,    "release_poly_button");
                addPolyButton(MOD_POLY_BUTTON_0,      "mod0_poly_button");
                addPolyButton(MOD_POLY_BUTTON_1,      "mod1_poly_button");
                addPolyButton(MOD_POLY_BUTTON_2,      "mod2_poly_button");
                addPolyButton(MOD_POLY_BUTTON_3,      "mod3_poly_button");
                addPolyButton(LEVEL_POLY_BUTTON,      "level_poly_button");
            }

            void addChaosBox()
            {
                addSnapVoctFlatControlGroup("cspeed",  CHAOS_SPEED_PARAM,  CHAOS_SPEED_ATTEN,  CHAOS_SPEED_CV_INPUT );
                addSapphireFlatControlGroup("clevel",  CHAOS_LEVEL_PARAM,  CHAOS_LEVEL_ATTEN,  CHAOS_LEVEL_CV_INPUT );
                addSapphireFlatControlGroup("cspread", CHAOS_SPREAD_PARAM, CHAOS_SPREAD_ATTEN, CHAOS_SPREAD_CV_INPUT);
                addChaosRandomButton();
                addChaosFreezeButton();
                addChaosDisplayVoltagesButton();
                addToggleAllChaosPolyButton();
            }

            void addToggleAllChaosPolyButton()
            {
                auto button = createParamCentered<ChaosTogglePolyButton>(Vec{}, belleModule, CHAOS_TOGGLE_POLY_PARAM);
                button->belleModule = belleModule;
                addSapphireParam(button, "chaos_stereo_button");
            }

            void addChaosRandomButton()
            {
                auto button = createParamCentered<ChaosRandomButton>(Vec{}, belleModule, CHAOS_RANDOMIZE_BUTTON_PARAM);
                button->parentWidget = this;
                addSapphireParam(button, "chaos_random_button");
            }

            void addChaosFreezeButton()
            {
                auto button = createParamCentered<ChaosFreezeButton>(Vec{}, belleModule, CHAOS_FREEZE_BUTTON_PARAM);
                addSapphireParam(button, "chaos_freeze_button");
            }

            void addChaosDisplayVoltagesButton()
            {
                auto button = createParamCentered<ChaosDisplayVoltagesButton>(Vec{}, belleModule, CHAOS_DISPLAY_VOLTAGES_BUTTON_PARAM);
                addSapphireParam(button, "chaos_display_button");
            }

            void step() override
            {
                SapphireWidget::step();
                if (belleModule)
                {
                    const std::string& currentEngineName = belleModule->getCurrentEngine().name;
                    for (const BelleOverlayInfo& info : labelOverlayList)
                        info.layer->setVisible(info.engineName == currentEngineName);

                    const bool silent = belleModule->isSilentEngineSelected();
                    for (Widget* veil : silenceVeilList)
                        veil->setVisible(silent);

                    panLabel->setVisible(!silent);

                    updateChaosBoxOverlays(!belleModule->isButtonEnabled(CHAOS_FREEZE_BUTTON_PARAM));

                    belleModule->updateControls();
                    if (belleModule->requestSeedSplash)
                    {
                        belleModule->requestSeedSplash = false;
                        splash.begin(0x80, 0x40, 0x80, 0.1, 0.25);
                    }

                    belleModule->optimizeChaosFountain();
                }
            }

            void addModelDisplayWidget()
            {
                auto widget = new ModelGraphWidget(belleModule);
                addChild(widget);
            }

            void addEnvelopeWidget()
            {
                auto widget = new EnvelopeGraphWidget(belleModule);
                addChild(widget);
            }

            void addWaveformWidget()
            {
                auto widget = new WaveformGraphWidget(belleModule);
                addChild(widget);
            }

            void addOverlays()
            {
                if (belleModule)
                {
                    for (const std::string& engine : belleModule->getEngineNames())
                    {
                        SvgOverlay* layer = SvgOverlay::Load("res/belle_overlay_" + engine + ".svg");
                        addChild(layer);
                        layer->hide();
                        labelOverlayList.push_back(BelleOverlayInfo(engine, layer));
                    }
                }
            }
        };


        void ModelGraphWidget::drawLayer(const DrawArgs &args, int layer)
        {
            if (belleModule)
            {
                if (layer == 1)
                {
                    DrawCenteredText(
                        args.vg,
                        fontPath,
                        14,
                        SCHEME_YELLOW,
                        box.size.x / 2,
                        box.size.y / 2,
                        belleModule->getCurrentEngine().name
                    );
                }
            }
        }


        void WaveformGraphWidget::drawSignalTrace(
            const DrawArgs &args,
            float vscale,
            const AudioSnapshot& s,
            const AudioSection& w)
        {
            const unsigned n = (w.back - w.front) - 1;
            const float xLeft   = sx(0, n);
            const float xRight  = sx(n, n);
            const float yMiddle = sy( 0, vscale);
            const float yTop    = sy(+5, vscale);
            const float yBottom = sy(-5, vscale);

            NVGcolor bgCurve = nvgRGBA(0, 0, 0, 0);

            // Positive regions (green gradient).
            nvgBeginPath(args.vg);
            nvgMoveTo(args.vg, xLeft, yMiddle);
            for (unsigned i = w.front; i < w.back; ++i)
            {
                float x = sx(i-w.front, n);
                float y = std::min(sy(s.signal.at(i), vscale), yMiddle);
                nvgLineTo(args.vg, x, y);
            }
            nvgLineTo(args.vg, xRight, yMiddle);
            nvgClosePath(args.vg);

            NVGpaint posPaint = nvgLinearGradient(args.vg, 0, yMiddle, 0, yTop, bgCurve, SCHEME_GREEN);
            nvgFillPaint(args.vg, posPaint);
            nvgFill(args.vg);

            // Negative regions (red gradient).
            nvgBeginPath(args.vg);
            nvgMoveTo(args.vg, xLeft, yMiddle);
            for (unsigned i = w.front; i < w.back; ++i)
            {
                float x = sx(i-w.front, n);
                float y = std::max(sy(s.signal.at(i), vscale), yMiddle);
                nvgLineTo(args.vg, x, y);
            }
            nvgLineTo(args.vg, xRight, yMiddle);
            nvgClosePath(args.vg);

            NVGpaint negPaint = nvgLinearGradient(args.vg, 0.0f, yMiddle, 0.0f, yBottom, bgCurve, SCHEME_RED);
            nvgFillPaint(args.vg, negPaint);
            nvgFill(args.vg);

            // Draw the crisp outline last (on top of everything else).
            nvgBeginPath(args.vg);
            nvgMoveTo(args.vg, xLeft, sy(s.signal.at(w.front), vscale));
            for (unsigned i = w.front + 1; i < w.back; ++i)
            {
                float x = sx(i-w.front, n);
                float y = sy(s.signal.at(i), vscale);
                nvgLineTo(args.vg, x, y);
            }
            nvgStrokeColor(args.vg, SCHEME_GREEN);
            nvgStrokeWidth(args.vg, 1.25);
            nvgStroke(args.vg);
        }


        void WaveformGraphWidget::drawLayer(const DrawArgs &args, int layer)
        {
            GraphWidget::drawLayer(args, layer);
            if (belleModule && layer==1)
            {
                // Try to take a snapshot for both sides.
                AudioSnapshot sL = belleModule->getAudioSnapshot(0);
                AudioSnapshot sR = belleModule->getAudioSnapshot(1);

                // Both most be valid. (Why would one succeed but the other fail?)
                if (sL.isValid() && sR.isValid())
                {
                    // Both must have graphable sections.
                    AudioSection wL = sL.findWave();
                    AudioSection wR = sR.findWave();
                    if (wL.isLongEnoughToGraph() && wR.isLongEnoughToGraph())
                    {
                        float aL = sL.peakAmplitude(wL);
                        float aR = sR.peakAmplitude(wR);
                        AudioSection *w;
                        AudioSnapshot *s;

                        // Toggle with hysteresis
                        if (graphRight)
                        {
                            if (aL > 2*aR)
                                graphRight = false;
                        }
                        else
                        {
                            if (aR > 2*aL)
                                graphRight = true;
                        }

                        float vscale;
                        if (graphRight)
                        {
                            s = &sR;
                            w = &wR;
                            vscale = aR;
                        }
                        else
                        {
                            s = &sL;
                            w = &wL;
                            vscale = aL;
                        }

                        // Now that we have color gradients for voltage level,
                        // it makes more sense to try to keep the vertical scale as stable as possible.
                        // Let's enforce a minimum of 5V half-peak, or 10V pp.
                        if (vscale < 5)
                            vscale = 5;

                        // Zoom out a little bit to preserve margins.
                        vscale *= 1.125;

                        // Reset the slow-morph verticalScale if it has gone insane.
                        if (!std::isfinite(verticalScale) || verticalScale > 1.0e+6f)
                            verticalScale = 0;

                        // Simple envelope detector logic: increase instantly, fall slowly.
                        if (vscale >= verticalScale)
                        {
                            verticalScale = vscale;
                        }
                        else
                        {
                            vscale = verticalScale;
                            verticalScale *= 0.97;      // FIXFIXFIX(animation smoothness): consider using realtime clock to measure fade rate exponentially
                        }

                        drawSignalTrace(args, vscale, *s, *w);
                    }
                }
            }
        }


        void ToggleAllChaosPolyAction::redo()
        {
            for (const ChaosPolyRestoreInfo& node : list)
                if (auto bmod = FindSapphireModule<BelleModule>(node.moduleId))
                    bmod->params.at(node.buttonParamId).setValue(node.newState);
        }


        void ToggleAllChaosPolyAction::undo()
        {
            for (const ChaosPolyRestoreInfo& node : list)
                if (auto bmod = FindSapphireModule<BelleModule>(node.moduleId))
                    bmod->params.at(node.buttonParamId).setValue(node.oldState);
        }

        void EnvelopeGraphWidget::drawLayer(const DrawArgs &args, int layer)
        {
            GraphWidget::drawLayer(args, layer);
            if (belleModule && layer==1)
            {
                const EnvelopeState& es = belleModule->envelopeState;
                const double A = RampTimeSeconds(es.attack);
                const double D = RampTimeSeconds(es.decay);
                const double R = RampTimeSeconds(es.release);
                const double S = es.sustain;
                const double T = A + D + R;
                const double f = es.envelopeFraction;

                const float xLeft   = xenv(0);
                const float xRight  = xenv(1);
                const float yBottom = yenv(0);
                const float yTop    = yenv(1);
                const float xAtt    = xenv(A/T);
                const float xSus    = xenv((A+D)/T);
                const float ySus    = yenv(S);

                // Draw faint blue guide lines beneath the graph.
                // That means we draw them before anything else.
                nvgBeginPath(args.vg);
                nvgMoveTo(args.vg, xLeft, ySus);
                nvgLineTo(args.vg, xRight, ySus);
                nvgMoveTo(args.vg, xSus, yBottom);
                nvgLineTo(args.vg, xSus, yTop);
                nvgMoveTo(args.vg, xAtt, yTop);
                nvgLineTo(args.vg, xAtt, yBottom);
                nvgStrokeColor(args.vg, nvgRGB(0x10, 0x80, 0xef));
                nvgStrokeWidth(args.vg, 0.75);
                nvgStroke(args.vg);

                // Build the ADSR curve's path.
                nvgBeginPath(args.vg);
                nvgMoveTo(args.vg, xLeft, yBottom);
                nvgLineTo(args.vg, xAtt, yTop);
                nvgLineTo(args.vg, xSus, ySus);
                nvgLineTo(args.vg, xRight, yBottom);

                // Fill the area under the curve with a gradient.
                NVGcolor bottomColor = nvgRGBA(0, 0, 0, 0);
                NVGpaint fillPaint = nvgLinearGradient(args.vg, 0, yBottom, 0, yTop, bottomColor, SCHEME_ORANGE);
                nvgFillPaint(args.vg, fillPaint);
                nvgFill(args.vg);

                // Stroke the top of the curve.
                nvgStrokeColor(args.vg, SCHEME_ORANGE);
                nvgStrokeWidth(args.vg, 1.25);
                nvgStroke(args.vg);

                // Draw a white dot at the current location.
                if ((f >= 0) && (f <= 1) && (es.state != AdsrState::Quiet))
                {
                    double t = -1;      // intentionally outside the valid range [0, A+D+R].
                    // We know the envelope fraction, which is the vertical
                    // amplitude coordinate in the range [0, 1].
                    // I tried also recording the horizontal time offset, but
                    // the problem is that modulating the ADSR envelope causes
                    // the line segments to wiggle around. Whatever time offset
                    // I freeze for the dot location, it can become obsolete
                    // by the time I draw the graph. The result is a white dot
                    // that comes free of the envelope line segments.
                    // So now my solution is to track only the vertical position
                    // and the enumerated phase we are in (Attack, Decay, Release).
                    // Use algebra after the fact to solve for the time coordinate
                    // that puts the dot on the appropriate line segment.

                    if (es.state == AdsrState::Attack)
                    {
                        t = A*f;
                    }
                    else if (f >= S)
                    {
                        // Attribute to the Decay phase, even if we are in Release.
                        // This can happen when the gate goes low during Decay before descending all the way to S.
                        if (S > 0.999)
                            t = A + D;      // consider this an expired decay
                        else
                            t = A + D*(1-f)/(1-S);
                    }
                    else
                    {
                        // Attribute anything after Attack to the Release phase if fraction is below S.
                        if (S < 0.001)
                            t = A + D + R;
                        else
                            t = A + D + R*(1-(f/S));
                    }

                    if (const double u = t/T; (0.0 <= u) && (u <= 1.0))
                    {
                        // Calculate screen coordinates of the cursor dot.
                        float xCursor = xenv(u);
                        float yCursor = yenv(f);

                        // Draw a line from the floor up to the cursor dot.
                        nvgBeginPath(args.vg);
                        nvgMoveTo(args.vg, xCursor, yBottom);
                        nvgLineTo(args.vg, xCursor, yCursor);
                        nvgStrokeColor(args.vg, SCHEME_BLUE);
                        nvgStrokeWidth(args.vg, 1.0);
                        nvgStroke(args.vg);

                        // Draw the cursor dot itself.
                        nvgBeginPath(args.vg);
                        nvgCircle(args.vg, xCursor, yCursor, 1.5);
                        nvgFillColor(args.vg, SCHEME_CYAN);
                        nvgFill(args.vg);
                        nvgStrokeColor(args.vg, SCHEME_WHITE);
                        nvgStrokeWidth(args.vg, 1.0);
                        nvgStroke(args.vg);
                    }
                }
            }
        }
    }
}


Model* modelSapphireBelle = createSapphireModel<Sapphire::Belle::BelleModule, Sapphire::Belle::BelleWidget>(
    "Belle",
    Sapphire::ExpanderRole::None
);
