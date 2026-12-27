#include <stdexcept>
#include "sapphire_multitap.hpp"

namespace Sapphire
{
    namespace MultiTap
    {
        struct LoopModule;
        struct LoopWidget;

        namespace Echo
        {
            struct EchoWidget;
        }


        struct DurationSlider : Slider
        {
            explicit DurationSlider(SapphireQuantity* _quantity)
            {
                quantity = _quantity;
                box.size.x = 200;
            }
        };


        struct DurationQuantity : SapphireQuantity
        {
            void setDisplayValue(float displayValue) override
            {
                float v = std::log10(displayValue);
                setValue(v);
            }

            float getDisplayValue() override
            {
                // The quantity's raw range is x = [-1, +1].
                // The represented time in seconds is 10^x.
                const float v = getValue();
                return TenToPower<float>(v);
            }

            std::string getDisplayValueString() override
            {
                float timeInSeconds = getDisplayValue();
                return rack::string::f("%0.3f seconds", timeInSeconds);
            }
        };


        struct TimeKnobInfo
        {
            TimeMode timeMode = TimeMode::Default;
            bool isMusicalInterval = false;
            bool isClockConnected = false;
            int deadClockCountdown = 0;
            bool isReceivingClockTriggers = false;

            void initialize()
            {
                timeMode = TimeMode::Default;
                isClockConnected = false;
                isMusicalInterval = false;
                deadClockCountdown = 0;
                isReceivingClockTriggers = false;
            }

            NVGcolor color() const
            {
                if (deadClockCountdown > 0)
                    return SCHEME_RED;

                if (isReceivingClockTriggers)
                    return SCHEME_CYAN;

                return nvgRGB(0xb0, 0xb0, 0x90);
            }
        };


        using time_knob_base_t = RoundSmallBlackKnob;
        struct TimeKnob : time_knob_base_t
        {
            TimeKnobInfo* info = nullptr;
            LoopModule* loopModule = nullptr;

            void onRemove(const RemoveEvent& e) override;

            TimeMode getMode() const
            {
                return info ? info->timeMode : TimeMode::Default;
            }

            bool isClockCableConnected() const
            {
                return info && info->isClockConnected;
            }

            bool snapMusicalIntervals() const
            {
                return info && info->isMusicalInterval;
            }

            bool isClockWarningEnabled() const
            {
                return info && (info->deadClockCountdown > 0);
            }

            void drawLayer(const DrawArgs& args, int layer) override
            {
                time_knob_base_t::drawLayer(args, layer);

                if (layer != 1)
                    return;

                switch (getMode())
                {
                case TimeMode::Seconds:
                default:
                    // Do not draw anything on the knob
                    break;

                case TimeMode::ClockSync:
                    drawClockSyncSymbol(args.vg);
                    if (snapMusicalIntervals())
                        drawIntervalSnapDot(args.vg);
                    break;
                }
            }

            void drawIntervalSnapDot(NVGcontext* vg)
            {
                float xc = box.size.x/2;
                float yc = 8.0 + (box.size.y/2);
                const NVGcolor color = SCHEME_ORANGE;

                nvgBeginPath(vg);
                nvgCircle(vg, xc, yc, 0.5);
                nvgStrokeColor(vg, color);
                nvgStrokeWidth(vg, 1.25);
                nvgStroke(vg);
            }

            void drawClockSyncSymbol(NVGcontext* vg)
            {
                float dx = 5.0;
                float x2 = box.size.x / 2;
                float x1 = x2 - dx;
                float x3 = x2 + dx;

                float dy = 4.0;
                float ym = box.size.y / 2;
                float y1 = ym - dy;
                float y2 = ym + dy;

                const NVGcolor color = info ? info->color() : nvgRGB(0x90, 0x90, 0x90);

                nvgBeginPath(vg);
                nvgMoveTo(vg, x1, y1);
                nvgLineTo(vg, x1, y2);
                nvgLineTo(vg, x3, y2);
                nvgLineTo(vg, x3, y1);
                nvgLineTo(vg, x1, y1);
                nvgStrokeColor(vg, color);
                nvgStrokeWidth(vg, 1.25);
                nvgStroke(vg);
            }

            void appendContextMenu(Menu* menu) override
            {
                if (info)
                {
                    menu->addChild(new MenuSeparator);
                    menu->addChild(CreateChangeEnumMenuItem(
                        "Time mode",
                        {
                            "Seconds",
                            "Clock sync"
                        },
                        "time mode change",
                        info->timeMode
                    ));
                }
            }
        };

        struct TimeKnobParamQuantity : ParamQuantity
        {
            std::string getString() override;
        };


        using insert_button_base_t = app::SvgSwitch;
        struct InsertButton : insert_button_base_t
        {
            LoopWidget* loopWidget{};

            explicit InsertButton()
            {
                momentary = true;
                addFrame(Svg::load(asset::plugin(pluginInstance, "res/right_extender_button.svg")));
            }

            void onButton(const event::Button& e) override;
        };

        using remove_button_base_t = app::SvgSwitch;
        struct RemoveButton : remove_button_base_t
        {
            //**********************************************************************************
            // WARNING: DO NOT try to make RemoveButton derive from SapphireTinyActionButton.
            // It will crash because the remove button deletes its own object!
            // This requires extremely careful coding to avoid corrupting memory.
            // Put simply: it works, so don't fix it!
            // Besides which, this button does not change its representation on the screen,
            // so there is no need to "blink" it in the first place.
            //**********************************************************************************

            LoopWidget* loopWidget{};

            explicit RemoveButton()
            {
                momentary = true;
                addFrame(Svg::load(asset::plugin(pluginInstance, "res/remove_button.svg")));
            }

            void onButton(const event::Button& e) override;
        };


        struct ClockButton : SapphireTinyActionButton
        {
            Echo::EchoWidget* echoWidget{};

            explicit ClockButton()
            {
                addTinyButtonFrames(this, "green");
            }

            void action() override;
        };


        struct IntervalButton : SapphireTinyToggleButton
        {
            explicit IntervalButton()
            {
                addTinyButtonFrames(this, "yellow");
            }
        };


        struct FaderButton : SapphireTinyToggleButton
        {
            explicit FaderButton()
            {
                addTinyButtonFrames(this, "red");
            }
        };


        struct InitChainButton : SapphireTinyActionButton
        {
            Echo::EchoWidget* echoWidget{};

            explicit InitChainButton()
            {
                addTinyButtonFrames(this, "green");
            }

            void action() override;
        };


        struct InitTapButton : SapphireTinyActionButton
        {
            LoopWidget* loopWidget = nullptr;

            explicit InitTapButton()
            {
                addTinyButtonFrames(this, "green");
            }

            void action() override;
        };


        struct SendReturnButton : SapphireTinyToggleButton
        {
            LoopWidget* loopWidget{};

            explicit SendReturnButton()
            {
                addTinyButtonFrames(this, "green");
            }
        };


        struct OutputChannelModeButton : SapphireTinyToggleButton
        {
            Echo::EchoWidget* echoWidget{};

            explicit OutputChannelModeButton()
            {
                addTinyButtonFrames(this, "green");
            }
        };


        struct MuteButton : app::SvgSwitch
        {
            LoopWidget* loopWidget{};

            explicit MuteButton()
            {
                momentary = false;
                addTinyButtonFrames(this, "red");
            }
        };


        struct SoloButton : app::SvgSwitch
        {
            LoopWidget* loopWidget{};

            explicit SoloButton()
            {
                momentary = false;
                addTinyButtonFrames(this, "green");
            }
        };


        struct MultiTapModule : SapphireModule
        {
            Message messageBuffer[2];
            BackwardMessage backwardMessageBuffer[2];
            int chainIndex = -1;
            float pendingMoveX{};
            int pendingMoveStepCount = 0;

            explicit MultiTapModule(std::size_t nParams, std::size_t nOutputPorts)
                : SapphireModule(nParams, nOutputPorts)
            {
                rightExpander.producerMessage = &messageBuffer[0];
                rightExpander.consumerMessage = &messageBuffer[1];

                leftExpander.producerMessage = &backwardMessageBuffer[0];
                leftExpander.consumerMessage = &backwardMessageBuffer[1];
            }

            virtual void initialize()
            {
            }

            void onReset(const ResetEvent& e) override
            {
                SapphireModule::onReset(e);
                initialize();
            }

            Message& rightMessageBuffer()
            {
                assert(rightExpander.producerMessage == &messageBuffer[0] || rightExpander.producerMessage == &messageBuffer[1]);
                return *static_cast<Message*>(rightExpander.producerMessage);
            }

            void sendMessage(const Message& message)
            {
                Message& destination = rightMessageBuffer();
                destination = message;
                destination.valid = true;
                rightExpander.requestMessageFlip();
            }

            const Message* receiveMessage()
            {
                if (IsEchoReceiver(this) && IsEchoSender(leftExpander.module))
                    return static_cast<const Message*>(leftExpander.module->rightExpander.consumerMessage);
                return nullptr;
            }

            Message receiveMessageOrDefault()
            {
                const Message* ptr = receiveMessage();
                return ptr ? *ptr : Message{};
            }

            void sendBackwardMessage(const BackwardMessage& backMessage)
            {
                BackwardMessage& destination = *static_cast<BackwardMessage*>(leftExpander.producerMessage);
                destination = backMessage;
                destination.valid = true;
                leftExpander.requestMessageFlip();
            }

            const BackwardMessage* receiveBackwardMessage()
            {
                if (IsEchoTap(rightExpander.module))
                    return static_cast<const BackwardMessage*>(rightExpander.module->leftExpander.consumerMessage);
                return nullptr;
            }

            BackwardMessage receiveBackwardMessageOrDefault()
            {
                const BackwardMessage* ptr = receiveBackwardMessage();
                return ptr ? *ptr : BackwardMessage{};
            }

            void writeSample(float voltage, Output& outLeft, Output& outRight, int c, int nc, bool polyphonic)
            {
                if (nc==2 && !polyphonic)
                {
                    // Stereo output.
                    if (c == 0)
                    {
                        outLeft.setChannels(1);
                        outLeft.setVoltage(voltage);
                    }
                    else if (c == 1)
                    {
                        outRight.setVoltage(voltage);
                    }
                }
                else if (nc > 0)
                {
                    // Polyphonic output.
                    outLeft.setChannels(nc);
                    if (0 <= c && c < nc)
                        outLeft.setVoltage(voltage, c);
                }
            }

            Frame readFrame(int leftInputId, int rightInputId, bool polyphonic, PortLabelMode& mode)
            {
                bool changed = false;   // avoid multi-thread UI label flickering: minimize changes to this->mode.

                Input& inLeft  = inputs.at(leftInputId);
                Input& inRight = inputs.at(rightInputId);

                Frame frame;
                frame.nchannels = 2;
                frame.sample[0] = inLeft.getVoltageSum();
                frame.sample[1] = inRight.getVoltageSum();

                if (!inRight.isConnected())
                {
                    const int ncLeft = inLeft.getChannels();
                    if (ncLeft > 0)
                    {
                        if (ncLeft == 1 || (ncLeft >= 3 && !polyphonic))
                        {
                            // Mono input, so normal the left input to the right channel.
                            frame.sample[1] = frame.sample[0];
                            mode = PortLabelMode::Mono;
                            changed = true;
                        }
                        else if (ncLeft == 2 || polyphonic)
                        {
                            // Polyphonic mode!
                            frame.nchannels = VcvSafeChannelCount(ncLeft);
                            for (int c = 0; c < frame.nchannels; ++c)
                                frame.sample[c] = inLeft.getVoltage(c);
                            mode = static_cast<PortLabelMode>(ncLeft);
                            changed = true;
                        }
                    }
                }

                // Wait until we know we haven't changed the mode to set
                // it to its default value (stereo).
                // I used to do this at the top of the function, and
                // I didn't have a `changed` flag.
                // I kept seeing "2" flickering briefly to "L R" in a particular patch.
                // This makes me believe that the module's call to this function can
                // be pre-empted by a graphics frame update in while mode==stereo.
                // Now the idea is we don't actually change the value in memory until
                // we know for sure that's the value it should have.
                if (!changed)
                    mode = PortLabelMode::Stereo;

                return frame;
            }

            void beginMoveChain(float x)
            {
                pendingMoveX = x;
                pendingMoveStepCount = 2;
            }
        };


        struct MultiTapWidget : SapphireWidget
        {
            explicit MultiTapWidget(const std::string& moduleCode, const std::string& panelSvgFileName)
                : SapphireWidget(moduleCode, panelSvgFileName)
                {}

            void step() override
            {
                SapphireWidget::step();

                auto mmod = dynamic_cast<MultiTapModule*>(module);
                if (mmod && OneShotCountdown(mmod->pendingMoveStepCount))
                {
                    // Make a list of all the widgets on the same row, here and to the right.
                    std::vector<MultiTapWidget*> widgetsToRight;
                    for (Widget* w : APP->scene->rack->getModuleContainer()->children)
                    {
                        auto other = dynamic_cast<MultiTapWidget*>(w);
                        if (other && other->box.pos.y == box.pos.y && other->box.pos.x >= box.pos.x)
                            widgetsToRight.push_back(other);
                    }

                    // Make an ordered list of all the remaining widgets in the chain, before moving anything.
                    std::vector<MultiTapWidget*> widgetsInOrder;
                    for (const Module* m = mmod; IsEchoReceiver(m); m = m->rightExpander.module)
                    {
                        if (auto otherModule =  dynamic_cast<const MultiTapModule*>(m))
                            for (MultiTapWidget* otherWidget : widgetsToRight)
                                if (otherWidget->module == otherModule)
                                    widgetsInOrder.push_back(otherWidget);
                    }

                    // Try to move everyone!

                    std::vector<PanelState> panelsInOrder;

                    const float dx = mmod->pendingMoveX - box.pos.x;
                    for (MultiTapWidget* w : widgetsInOrder)
                    {
                        PanelState s{w};
                        s.newPos = w->box.pos;
                        s.newPos.x += dx;
                        if (APP->scene->rack->requestModulePos(w, s.newPos))
                            panelsInOrder.push_back(s);
                    }

                    if (panelsInOrder.size() > 0)
                    {
                        // When we undo the movement, we have to execute them in reverse order.
                        std::reverse(panelsInOrder.begin(), panelsInOrder.end());

                        // Instead of pushing a separate action onto the history stack,
                        // try to inject the movement as part of the existing history action
                        // that deleted the module.  This is a ComplexAction, as seen in
                        // Rack/src/app/ModuleWidget.cpp, ModuleWidget::removeAction().

                        history::ComplexAction* existingComplexAction = nullptr;
                        if (!APP->history->actions.empty() && APP->history->actionIndex == (int)APP->history->actions.size())
                        {
                            history::Action* oldAction = APP->history->actions.back();
                            existingComplexAction = dynamic_cast<history::ComplexAction*>(oldAction);
                        }

                        auto moveAction = new MoveExpanderAction(panelsInOrder);
                        if (existingComplexAction)
                        {
                            // Good, we can extend the existing chain of actions.
                            existingComplexAction->push(moveAction);
                        }
                        else
                        {
                            // In case something goes wrong, at least push as a separate action.
                            // The user will have to undo twice to undo the deletion, but at least it is possible.
                            APP->history->push(moveAction);
                        }
                    }
                }
            }
        };


        constexpr unsigned GraphSliceCount = 400;
        constexpr float HorMarginPx = 1.0;
        constexpr float VerMarginPx = 1.0;
        constexpr float GraphVoltageLimit = 10;

        constexpr unsigned SliceInc(unsigned sliceIndex)
        {
            return (sliceIndex + 1) % (GraphSliceCount + 1);
        }


        struct GraphSlice
        {
            // Polyphonic sums-of-squares to measure mean power density in each slice.
            unsigned nsamples = 0;
            Frame sumOutput;
            Frame sumInput;

            void initialize()
            {
                nsamples = 0;
                sumInput.initialize();
                sumOutput.initialize();
            }
        };


        struct GraphWidget : OpaqueWidget
        {
            static constexpr float ThinLineFraction = 0.01;
            LoopModule* loopModule = nullptr;
            std::vector<GraphSlice> sliceArray;      // each slice is an "envelope" frame that summarizes the energy in that slice
            unsigned sliceIndex = 0;
            double timeAccum = 0;
            double delayTimeSeconds = 0;
            int currentNumChannels = 0;
            float zoom = 5;     // FIXFIXFIX: allow zooming?

            explicit GraphWidget(LoopModule* _loopModule, float x1, float y1, float x2, float y2)
                : loopModule(_loopModule)
            {
                sliceArray.resize(GraphSliceCount+1);
                box.pos.x  = mm2px(x1);
                box.pos.y  = mm2px(y1);
                box.size.x = mm2px(x2-x1);
                box.size.y = mm2px(y2-y1);
                initialize();
            }

            void onRemove(const RemoveEvent& e) override;

            void initialize()
            {
                for (GraphSlice& slice : sliceArray)
                    slice.initialize();

                timeAccum = 0;
                sliceIndex = 0;
                currentNumChannels = 0;
            }

            void drawLayer(const DrawArgs& args, int layer) override;
            void drawPowerFrame(NVGcontext* vg, const Frame& power, int sliceIndex, NVGcolor color, float left, float right);

            void draw(const DrawArgs& args) override
            {
                math::Rect r = box.zeroPos();
                nvgBeginPath(args.vg);
                nvgRect(args.vg, RECT_ARGS(r));
                nvgFillColor(args.vg, SCHEME_BLACK);
                nvgFill(args.vg);
                OpaqueWidget::draw(args);
            }

            Vec position(
                unsigned s,  // slice vertical position: 0..GraphSliceCount
                int c,       // channel: 0..(currentNumChannels-1)
                float p      // relative position in column: (-1)..(+1)
            ) const
            {
                if (currentNumChannels<=0 || currentNumChannels>PORT_MAX_CHANNELS)
                    return Vec{0, 0};

                float pixelsPerChannel = box.size.x / currentNumChannels;
                float xmid = (c + 0.5f)*pixelsPerChannel;
                float pixelsPerUnit = std::max<float>(2, pixelsPerChannel/2 - HorMarginPx/(1+currentNumChannels));
                float x = xmid + (pixelsPerUnit * std::clamp<float>(p, -1, +1));

                float yRatio = static_cast<float>(s) / static_cast<float>(GraphSliceCount);
                float y = VerMarginPx + yRatio*(box.size.y - 2*VerMarginPx);

                return Vec{x, y};
            }

            void setDelayTime(float _delayTimeSeconds)
            {
                delayTimeSeconds = _delayTimeSeconds;
            }

            void process(const Frame& inputAudio, const Frame& outputAudio, double sampleRateHz)
            {
                // No graphics until we know the delay time!
                if (!std::isfinite(delayTimeSeconds) || delayTimeSeconds<=0)
                    return;

                currentNumChannels = std::max(
                    inputAudio.safeChannelCount(),
                    outputAudio.safeChannelCount()
                );

                // To summarize "power" in a slice, we use RMS amplitude:
                // root-mean-square = sqrt((s0^2 + s1^2 + ...)/n)
                // In each slice we store the running sum of squares.
                GraphSlice& slice = sliceArray.at(sliceIndex);
                ++slice.nsamples;
                slice.sumInput.nchannels = currentNumChannels;
                slice.sumOutput.nchannels = currentNumChannels;
                for (int c = 0; c < currentNumChannels; ++c)
                {
                    slice.sumInput.sample[c]  += Square(inputAudio.sample[c]);
                    slice.sumOutput.sample[c] += Square(outputAudio.sample[c]);
                }

                timeAccum += 1/sampleRateHz;
                const double timeLimit = delayTimeSeconds / GraphSliceCount;
                if (timeAccum >= timeLimit)
                {
                    // We have finished another slice!
                    // Do the final RMS = sqrt(sum/nsamples) calculation for both input and output.
                    timeAccum = 0;
                    slice.sumInput.rootMeanSquare(slice.nsamples);
                    slice.sumOutput.rootMeanSquare(slice.nsamples);

                    // Start fresh on the next slice.
                    // Erase the old power value and start with a new sum-of-squares.
                    sliceIndex = SliceInc(sliceIndex);
                    sliceArray.at(sliceIndex).initialize();
                }
            }
        };


        struct LoopModule : MultiTapModule
        {
            const float L1 = std::log2(TAPELOOP_MIN_DELAY_SECONDS);
            const float L2 = std::log2(TAPELOOP_MAX_DELAY_SECONDS);
            bool recordingLevelOverflow = false;
            TimeKnob* timeKnob = nullptr;
            TimeKnobInfo timeKnobInfo;
            ToggleGroup reverseToggleGroup;
            ChannelInfo info[PORT_MAX_CHANNELS];
            PolyControls controls;
            TapInputRouting receivedInputRouting{};
            bool clearRequested{};
            Smoother clearSmoother;
            unsigned recordSilenceCountdown = 0;    // anti-sliding phase 1: after reset/CLR, how many frames to record silence.
            Crossfader recordingFader;              // anti-sliding phase 2: fade in audio from front = 0 (silence) to back = 1 (full volume).
            ReverseComboSmoother reverseComboSmoother;
            bool flip{};
            bool controlsAreReady = false;      // prevents accessing invalid memory for uninitialized controls
            PortLabelMode sendReturnPortLabels = PortLabelMode::Stereo;
            SendReturnLocationSmoother sendReturnLocationSmoother;
            Crossfader muteFader;
            Crossfader soloFader;
            GraphWidget* graph = nullptr;
            int totalSoloCount = 0;
            ClockSignalFormat clockSignalFormat = ClockSignalFormat::Default;

            explicit LoopModule(std::size_t nParams, std::size_t nOutputPorts)
                : MultiTapModule(nParams, nOutputPorts)
            {
                enableEnvelopeFollower();
                LoopModule_initialize();
            }

            void onRemove(const RemoveEvent& e) override
            {
                if (graph)
                {
                    graph->loopModule = nullptr;
                    graph = nullptr;
                }

                if (timeKnob)
                {
                    timeKnob->info = nullptr;
                    timeKnob->loopModule = nullptr;
                    timeKnob = nullptr;
                }

                MultiTapModule::onRemove(e);
            }

            void LoopModule_initialize()
            {
                timeKnobInfo.initialize();
                reverseComboSmoother.initialize();
                reverseToggleGroup.initialize();
                for (int c = 0; c < PORT_MAX_CHANNELS; ++c)
                    info[c].initialize();
                recordingLevelOverflow = false;
                clearSmoother.initialize();
                clearRequested = true;
                recordingFader.snapToBack();        // front=0 (silence), back=1 (normal recording level)
                recordSilenceCountdown = 0;
                sendReturnLocationSmoother.initialize();
                flip = false;
                muteFader.snapToFront();
                soloFader.snapToFront();
                totalSoloCount = 0;
                if (graph)
                    graph->initialize();
                clockSignalFormat = ClockSignalFormat::Default;
                envelopeFollower.initialize();
            }

            void initialize() override
            {
                MultiTapModule::initialize();
                LoopModule_initialize();
            }

            void updateFlipControls()
            {
                if (controlsAreReady)
                {
                    const bool trigger = (reverseToggleGroup.mode == ToggleGroupMode::Trigger);
                    auto name = std::string(flip ? "Flip" : "Reverse");
                    getInputInfo(controls.revFlipInputId)->name = name + (trigger ? " trigger" : " gate");
                    getParamQuantity(controls.revFlipButtonId)->name = name;
                }
            }

            void updateSendReturnControls()
            {
                if (controlsAreReady)
                {
                    updateToggleButtonTooltip(
                        controls.sendReturnButtonId,
                        "Send/return before delay",
                        "Send/return after delay"
                    );
                }
            }

            void updateMuteSoloControls()
            {
                if (controlsAreReady)
                {
                    updateToggleButtonTooltip(controls.muteButtonId, "Mute: OFF", "Mute: ON");
                    updateToggleButtonTooltip(controls.soloButtonId, "Solo: OFF", "Solo: ON");
                }
            }

            void toggleFlip()
            {
                InvokeAction(new BoolToggleAction(flip, "reverse/flip"));
            }

            bool isActivelyClocked() const
            {
                // Actively clocked means both are true:
                // 1. The user enabled clocking on this tape loop.
                // 2. There is a cable connected to the CLOCK input port.
                return (timeKnobInfo.timeMode == TimeMode::ClockSync) && timeKnobInfo.isClockConnected;
            }

            void updateReverseState(int inputId, int buttonParamId, int lightId, float sampleRateHz)
            {
                const bool active = reverseToggleGroup.process();
                if (active)
                    reverseComboSmoother.targetValue = flip ? ReverseFlipMode::Flip : ReverseFlipMode::Reverse;
                else
                    reverseComboSmoother.targetValue = ReverseFlipMode::Forward;
                reverseComboSmoother.process(sampleRateHz);
            }

            json_t* dataToJson() override
            {
                json_t* root = MultiTapModule::dataToJson();
                jsonSetEnum(root, "timeMode", timeKnobInfo.timeMode);
                jsonSetBool(root, "flip", flip);
                sendReturnLocationSmoother.jsonSave(root);
                reverseToggleGroup.jsonSave(root);
                return root;
            }

            void dataFromJson(json_t* root) override
            {
                MultiTapModule::dataFromJson(root);
                jsonLoadEnum(root, "timeMode", timeKnobInfo.timeMode);
                jsonLoadBool(root, "flip", flip);
                sendReturnLocationSmoother.jsonLoad(root);
                reverseToggleGroup.jsonLoad(root);
                updateFlipControls();
            }

            int updateSolo(Frame& soloAudio, const Frame& rawAudio, int soloButtonParamId, float sampleRateHz)
            {
                soloFader.setTarget(isButtonEnabled(soloButtonParamId));
                float factor = soloFader.process(sampleRateHz, 0, 1);
                if (factor > 0)
                {
                    soloAudio += factor * rawAudio;
                    return 1;
                }
                return 0;
            }

            float updateMuteState(float sampleRateHz, int muteButtonId)
            {
                muteFader.setTarget(isButtonEnabled(muteButtonId));
                return muteFader.process(sampleRateHz, 1, 0);
            }

            bool isAudible() const
            {
                // If there is someone else doing a solo, but not us, they can't hear us!
                if (totalSoloCount>0 && !soloFader.atBack())
                    return false;

                // If we are not muted, we are audible.
                return !muteFader.atBack();
            }

            struct TapeLoopResult
            {
                Frame envelopeAudio;
                Frame globalAudioOutput;
                Frame chainAudioOutput;
                Frame clockVoltage;
            };

            virtual void bumpTapInputRouting()
            {
                // Do nothing... only EchoModule uses this.
            }

            TapeLoopResult updateTapeLoops(
                const Frame& inAudio,
                float sampleRateHz,
                const Message& message,
                const BackwardMessage& backMessage)
            {
                if (inAudio.nchannels==2 && !message.polyphonic)
                    sendReturnPortLabels = PortLabelMode::Stereo;
                else if (inAudio.nchannels==1)
                    sendReturnPortLabels = PortLabelMode::Mono;
                else
                    sendReturnPortLabels = static_cast<PortLabelMode>(inAudio.nchannels);

                clearSmoother.process(sampleRateHz);

                sendReturnLocationSmoother.targetValue =
                    (params.at(controls.sendReturnButtonId).getValue() < 0.5)
                    ? SendReturnLocation::BeforeDelay
                    : SendReturnLocation::AfterDelay;

                sendReturnLocationSmoother.process(sampleRateHz);
                const float srSmooth = sendReturnLocationSmoother.getGain();
                const float smooth = srSmooth * message.routingSmooth;
                receivedInputRouting = message.inputRouting;

                const int nc = inAudio.safeChannelCount();
                Output& sendLeft   = outputs.at(controls.sendLeftOutputId);
                Output& sendRight  = outputs.at(controls.sendRightOutputId);
                Input& returnLeft  = inputs.at(controls.returnLeftInputId);
                Input& returnRight = inputs.at(controls.returnRightInputId);

                TapeLoopResult result;
                result.envelopeAudio.nchannels = nc;
                result.globalAudioOutput.nchannels = nc;
                result.chainAudioOutput.nchannels = nc;
                result.clockVoltage.nchannels = nc;

                float cvDelayTime = 0;
                float vClock = 0;
                float fbk = 0;
                float cvGain = 0;
                int unhappyCount = 0;
                float delayTimeSum = 0;

                const bool isFirstTap = IsEcho(this);
                const bool isSingleTap = isFirstTap && !IsEchoTap(rightExpander.module);

                // In order to have consistent behavior when there is a single tap,
                // parallel mode and serial mode should mean the same thing.
                // It makes the code simpler to pretend like we are in parallel mode in that case.
                const bool parallelMode = isSingleTap || (message.inputRouting == TapInputRouting::Parallel);
                const bool loopback = isFirstTap && backMessage.valid && !parallelMode;
                const bool clocked = isActivelyClocked();

                // After clearing, the tape motor is likely to change speed rapidly due to incoming clock/rate signals.
                // This can cause audio recorded to the tape to be later played back at a different tape speed,
                // causing unwanted pitch shift effects.
                // The fader option allows the user to reduce unwanted pitch shift by
                // silencing the audio written to the tape loop for a configurable amount of time,
                // followed by ramping the gain from 0 to 1 over another configurable amount of time.
                float fade = 1;
                if (message.fader.enabled)
                {
                    if (clearSmoother.isDelayedActionReady())
                        recordSilenceCountdown = static_cast<unsigned>(message.fader.silenceSeconds * sampleRateHz);

                    if (recordSilenceCountdown > 0)
                    {
                        fade = 0;
                        if (--recordSilenceCountdown == 0)
                        {
                            // We ran out of silent time (phase 1).
                            // Begin phase 2: ramp up from 0 to 1 over a configurable amount of time.
                            recordingFader.setCrossfadeDuration(message.fader.rampSeconds);
                            recordingFader.snapToFront();       // start at front = 0 = silence.
                            recordingFader.setTarget(true);     // head toward back = 1 = normal volume.
                        }
                    }
                    else
                    {
                        fade = recordingFader.process(sampleRateHz, 0, 1);
                    }
                }

                float feedbackSample = 0;
                int numDeadClocks = 0;
                int numReceivingTriggers = 0;
                for (int c = 0; c < nc; ++c)
                {
                    ChannelInfo& q = info[c];

                    if (controls.clockInputId < 0)
                        vClock = message.clockVoltage.sample[c];
                    else
                        vClock = nextChannelInputVoltage(vClock, controls.clockInputId, c);
                    result.clockVoltage.sample[c] = vClock;

                    // Assume the delay time is in seconds.
                    float delayTime = TwoToPower(controlGroupRawCv(c, cvDelayTime, controls.delayTime, L1, L2));

                    // But it might be a dimensionless clock multiplier instead.
                    if (clocked)
                    {
                        if (clockSignalFormat == ClockSignalFormat::Pulses)
                        {
                            float elapsedSeconds = q.samplesSinceClockTrigger / sampleRateHz;
                            q.clockReceiver.update(vClock);
                            if (q.clockReceiver.isTriggerActive())
                            {
                                q.samplesSinceClockTrigger = 0;
                                if (!q.isReceivingTriggers)
                                    q.isReceivingTriggers = true;
                                else if (elapsedSeconds > TAPELOOP_MAX_DELAY_SECONDS)
                                    q.isReceivingTriggers = false;
                                else
                                    q.clockSyncTime = std::clamp<float>(elapsedSeconds, TAPELOOP_MIN_DELAY_SECONDS, TAPELOOP_MAX_DELAY_SECONDS);
                            }
                            else
                            {
                                ++q.samplesSinceClockTrigger;
                                if (elapsedSeconds > TAPELOOP_MAX_DELAY_SECONDS)
                                    ++numDeadClocks;
                            }

                            if (q.isReceivingTriggers)
                                ++numReceivingTriggers;
                        }
                        else    // assume ClockSignalFormat::Voct
                        {
                            float timeSeconds = TwoToPower(-vClock);    // delay time goes down as RATE increases
                            q.clockSyncTime = std::clamp(timeSeconds, TAPELOOP_MIN_DELAY_SECONDS, TAPELOOP_MAX_DELAY_SECONDS);
                            q.isReceivingTriggers = true;
                            ++numReceivingTriggers;
                        }

                        if (q.clockSyncTime > 0)
                        {
                            // Are musical intervals enabled? If so, snap to closest fraction.
                            if (timeKnobInfo.isMusicalInterval)
                                delayTime = PickClosestFraction(delayTime).value();
                            delayTime *= q.clockSyncTime;
                        }
                    }
                    else
                    {
                        q.samplesSinceClockTrigger = 0;
                        q.isReceivingTriggers = false;
                        q.clockSyncTime = 0;
                    }

                    delayTimeSum += delayTime;
                    q.loop.setSlewRate(message.tapeSlewRate);
                    q.loop.setDelayTime(delayTime, sampleRateHz);
                    q.loop.setInterpolatorKind(message.interpolatorKind);

                    if (clearSmoother.isDelayedActionReady())
                    {
                        // clearSmoother just told us this is the right time to
                        // perform any discontinuous operation that would ordinarily
                        // cause a click/pop in the output audio.
                        // In our case, we are clearing out the tape loops.
                        q.loop.clear();
                        if (graph)
                            graph->initialize();
                    }

                    float forward = q.loop.readForward() * clearSmoother.getGain();
                    float reverse = 0;
                    if (reverseComboSmoother.isReverseNeeded())
                        reverse = q.loop.readReverse() * clearSmoother.getGain();
                    q.loop.updateReversePlaybackHead();

                    constexpr float sensitivity = 1.0 / 5.0;  // A 5V change in CV should cause swing of 1 knob unit.
                    float gain = controlGroupRawCv(c, cvGain, controls.gain, 0, 1, sensitivity);
                    reverseComboSmoother.select(
                        forward,
                        reverse,
                        result.envelopeAudio.sample[c],
                        result.chainAudioOutput.sample[c]
                    );

                    if (sendReturnLocationSmoother.currentValue == SendReturnLocation::AfterDelay)
                    {
                        writeSample(srSmooth * result.envelopeAudio.sample[c], sendLeft, sendRight, c, nc, message.polyphonic);
                        result.envelopeAudio.sample[c] = readSample(result.envelopeAudio.sample[c], returnLeft, returnRight, c);
                    }
                    result.envelopeAudio.sample[c] *= srSmooth;

                    result.globalAudioOutput.sample[c] = gain * result.envelopeAudio.sample[c];

                    if (loopback)
                    {
                        // When we are in serial mode with more than one tap,
                        // feedback comes from the output of the final tap.
                        feedbackSample = backMessage.loopAudio.sample[c];
                    }
                    else if (parallelMode)
                    {
                        // In parallel mode, or in serial mode when there is a single tap,
                        // feedback comes from the same tap's chain output.
                        feedbackSample = result.chainAudioOutput.sample[c];
                    }
                    else
                    {
                        // In serial mode, every tap other than the first has NO FEEDBACK;
                        // feedbackSample started at zero and we don't change it.
                    }

                    if (c < message.feedback.nchannels)
                        fbk = message.feedback.sample[c];

                    const float loopAudio = inAudio.sample[c] + (fbk * feedbackSample);
                    float delayLineInput = loopAudio;
                    if (sendReturnLocationSmoother.currentValue == SendReturnLocation::BeforeDelay)
                    {
                        writeSample(smooth * loopAudio, sendLeft, sendRight, c, nc, message.polyphonic);
                        delayLineInput = readSample(loopAudio, returnLeft, returnRight, c);
                    }
                    delayLineInput = smooth * LinearMix(message.freezeMix, delayLineInput, forward);

                    if (!q.loop.write(delayLineInput, fade * clearSmoother.getGain()))
                        ++unhappyCount;
                }

                if (numDeadClocks > 0)
                    timeKnobInfo.deadClockCountdown = static_cast<int>(sampleRateHz / 4);
                else if (timeKnobInfo.deadClockCountdown > 0)
                    --timeKnobInfo.deadClockCountdown;

                timeKnobInfo.isReceivingClockTriggers = (numReceivingTriggers > 0);

                if (graph && nc>0 && delayTimeSum>0)
                {
                    const float meanDelayTime = delayTimeSum / nc;
                    graph->setDelayTime(meanDelayTime);
                    graph->process(inAudio, result.envelopeAudio, sampleRateHz);
                }

                result.globalAudioOutput = panFrame(result.globalAudioOutput);
                recordingLevelOverflow = (unhappyCount > 0);
                return result;
            }

            Frame panFrame(const Frame& rawAudio)
            {
                Frame pannedAudio = rawAudio;
                if (const int nc = rawAudio.safeChannelCount(); nc >= 2)
                {
                    constexpr float sensitivity = 1.0 / 5.0;        // 1 knob unit per 5V at 100%
                    const float x = getControlValueCustom(controls.pan, -1, +1, sensitivity);
                    const PanningFactors pf = Panning(x);

                    // Support panning for all pairs of supplied channels.
                    // Any odd channels left over are ignored.
                    for (int c=0; c+1 < nc; c+=2)
                    {
                        pannedAudio.sample[c+0] *= pf.left;
                        pannedAudio.sample[c+1] *= pf.right;
                    }
                }
                return pannedAudio;
            }

            void configTimeControls(int paramId, int attenId, int cvInputId)
            {
                const std::string name = "Delay time";
                configParam<TimeKnobParamQuantity>(paramId, L1, L2, 0, name, "", 2, 1);
                configAttenCv(attenId, cvInputId, name);
            }

            void configFeedbackControls(int paramId, int attenId, int cvInputId)
            {
                const std::string name = "Feedback";
                configParam(paramId, 0, 1, 0, name, "%", 0, 100);
                configAttenCv(attenId, cvInputId, name);
            }

            void configPanControls(int paramId, int attenId, int cvInputId)
            {
                const std::string name = "Panning";
                configParam(paramId, -1, +1, 0, name, "%", 0, 100);
                configAttenCv(attenId, cvInputId, name);
            }

            void configGainControls(int paramId, int attenId, int cvInputId)
            {
                const std::string name = "Level";
                configParam(paramId, 0, 1, 1, name, " dB", -10, 20);
                configAttenCv(attenId, cvInputId, name);
            }

            void updateInsertButtonTooltip(int insertButtonParamId)
            {
                std::string text = "Add tap\n";

                if (IsShiftKeyPressed())
                    text += "SHIFT: default settings\n";
                else
                    text += "SHIFT: copy settings\n";

                if (IsControlKeyPressed())
                    text += "CTRL: silent output level";
                else
                    text += "CTRL: normal output level";

                updateParamTooltip(insertButtonParamId, text);
            }

            virtual void silentLevelHook()
            {
            }
        };


        void ToggleAllClockSyncAction::undo()
        {
            for (const ClockSyncState& s : stateList)
                if (LoopModule* lmod = FindSapphireModule<LoopModule>(s.moduleId))
                    lmod->timeKnobInfo.timeMode = s.oldTimeMode;
        }


        void ToggleAllClockSyncAction::redo()
        {
            for (const ClockSyncState& s : stateList)
                if (LoopModule* lmod = FindSapphireModule<LoopModule>(s.moduleId))
                    lmod->timeKnobInfo.timeMode = newTimeMode;
        }


        void GraphWidget::onRemove(const RemoveEvent& e)
        {
            if (loopModule)
            {
                loopModule->graph = nullptr;
                loopModule = nullptr;
            }
            OpaqueWidget::onRemove(e);
        }


        void TimeKnob::onRemove(const RemoveEvent& e)
        {
            info = nullptr;
            if (loopModule)
            {
                loopModule->timeKnob = nullptr;
                loopModule = nullptr;
            }
            time_knob_base_t::onRemove(e);
        }


        void GraphWidget::drawLayer(const DrawArgs& args, int layer)
        {
            const NVGcolor mutedColor = nvgRGB(0x20, 0x40, 0x50);
            const NVGcolor oldInputColor = nvgRGB(0x56, 0xd1, 0x2a);
            const NVGcolor newInputColor = nvgRGB(0xf5, 0xbc, 0x42);

            if (loopModule && layer==1 && currentNumChannels>0 && currentNumChannels<=PORT_MAX_CHANNELS)
            {
                unsigned s = SliceInc(sliceIndex);  // skip currently active slice (not finalized yet)
                for (unsigned k = 0; k < GraphSliceCount; ++k, s = SliceInc(s))
                {
                    NVGcolor inputColor = mutedColor;
                    NVGcolor outputColor = mutedColor;
                    if (loopModule->isAudible())
                    {
                        const float fade = static_cast<float>(k) / static_cast<float>(GraphSliceCount+1);
                        inputColor  = FadeColor(fade, 1.0, oldInputColor, newInputColor);
                        outputColor = FadeColor(fade, 1.0, SCHEME_PURPLE, SCHEME_CYAN);
                    }
                    drawPowerFrame(args.vg, sliceArray.at(s).sumInput,  k, inputColor,  -1,  0);
                    drawPowerFrame(args.vg, sliceArray.at(s).sumOutput, k, outputColor,  0, +1);
                }
            }
            OpaqueWidget::drawLayer(args, layer);
        }


        void GraphWidget::drawPowerFrame(NVGcontext* vg, const Frame& power, int sindex, NVGcolor color, float leftLimit, float rightLimit)
        {
            // Draw a horizontal line segment for each channel at the corresponding y-coordinate.
            // Use a bicubic limiter to keep the numbers inside a desired range.

            constexpr float strokeWidthPx = 0.5;

            // NanoVG can't anti-alias the ends of a segment that is shorter than one physical screen pixel.
            // Its color and brightness would depend on where it falls on the pixel grid,
            // making identical channels look different. So we widen such segments to one pixel.
            // See: https://github.com/cosinekitty/sapphire/issues/152
            float xform[6];
            nvgCurrentTransform(vg, xform);
            const float screenScale = std::max<float>(0.01, xform[0]);      // physical pixels per drawing unit
            const float minLength = 1 / screenScale;

            // The more we zoom in, the more completely the overlapping strokes cover each pixel.
            // Then a line that straddles two pixels looks brighter than a line centered on one pixel.
            // Compensate by making the widened segments more transparent. The factor 0.4 was found by experiment.
            const float minOpacity = std::min<float>(1, 0.4 / screenScale);

            for (int c = 0; c < currentNumChannels; ++c)
            {
                float zs = power.sample[c] * zoom;
                float p = BicubicLimiter<float>(zs, GraphVoltageLimit) / GraphVoltageLimit;
                p = std::max(ThinLineFraction, p);
                Vec left   = position(sindex, c, p*leftLimit);
                Vec right  = position(sindex, c, p*rightLimit);

                color.a = 1;
                const float length = right.x - left.x;
                if (length < minLength)
                {
                    // Blend smoothly into the normal appearance as the length approaches one pixel.
                    const float extra = (minLength - length) / 2;
                    left.x  -= extra;
                    right.x += extra;
                    color.a = minOpacity + (1 - minOpacity)*(length / minLength);
                }

                nvgBeginPath(vg);
                nvgLineCap(vg, NVG_BUTT);
                nvgStrokeWidth(vg, strokeWidthPx);
                nvgStrokeColor(vg, color);
                nvgMoveTo(vg, left.x, left.y);
                nvgLineTo(vg, right.x, right.y);
                nvgStroke(vg);
            }
        }


        struct LoopWidget : MultiTapWidget
        {
            LoopModule* loopModule{};
            const std::string chainFontPath = asset::system("res/fonts/DejaVuSans.ttf");
            const float mmShiftFirstTap = (PanelWidth("echo") - PanelWidth("echotap")) / 2;
            const float mmModeButtonRadius = 3.5;
            const float mmChainIndexCenterY = 4.5;
            const NVGcolor mouseHoverColor = nvgRGB(0x6f, 0x02, 0xb8);
            SvgOverlay* revLabel = nullptr;
            SvgOverlay* revSelLabel = nullptr;
            SvgOverlay* flpLabel = nullptr;
            SvgOverlay* flpSelLabel = nullptr;
            Vec flpRevLabelPos;
            float dxFlipRev{};
            float dyFlipRev{};
            bool hilightInputRoutingButton = false;
            bool hilightRevFlipButton = false;
            bool hilightRevGateTrigger = false;
            SapphireTooltip* routingTooltip = nullptr;
            SapphireTooltip* revFlipTooltip = nullptr;
            SapphireTooltip* revGateTriggerTooltip = nullptr;
            bool isMouseInsideRevFlipGateTriggerToggle = false;

            explicit LoopWidget(
                const std::string& moduleCode,
                LoopModule* lmod,
                const std::string& panelSvgFileName,
                const std::string& revSvgFileName,
                const std::string& revSelSvgFileName,
                const std::string& flpSvgFileName,
                const std::string& flpSelSvgFileName
            )
                : MultiTapWidget(moduleCode, panelSvgFileName)
                , loopModule(lmod)
            {
                // We can toggle REV/FLP.
                // We also have different colors depending on mouse hover.
                // Both pairs of states multiply, resulting in
                // 4 special cases. Only one of the 4 cases may be
                // visible at a time. In fact, we should maintain
                // the visibility count equalling one as an invariant.
                // We have to make one of them visible for the sake of
                // the Echo screenshot, where module==nullptr, preventing
                // the real visibility logic from running.
                // So pass visible=true in exactly one of the 4 addLabelOverlay calls.
                revLabel    = addLabelOverlay(revSvgFileName, true);
                revSelLabel = addLabelOverlay(revSelSvgFileName, false);
                flpLabel    = addLabelOverlay(flpSvgFileName, false);
                flpSelLabel = addLabelOverlay(flpSelSvgFileName, false);

                addEnvelopeFollowerLabels();

                flpRevLabelPos  = mm_to_px(FindComponent(modcode, "label_flp_rev"));
                ComponentLocation inputLoc  = FindComponent(modcode, "reverse_input");
                ComponentLocation buttonLoc = FindComponent(modcode, "reverse_button");
                constexpr float dxCushion = 8.0;
                dxFlipRev = mm2px(buttonLoc.cx - inputLoc.cx - dxCushion) / 2;
                dyFlipRev = mm2px(2.5);

                addGraphWidget();
            }

            void onRemove(const RemoveEvent& e) override
            {
                destroyTooltip(routingTooltip);
                destroyTooltip(revFlipTooltip);
                destroyTooltip(revGateTriggerTooltip);
                MultiTapWidget::onRemove(e);
            }

            virtual void resetTapAction() = 0;

            void addSendReturnButton(int buttonParamId)
            {
                auto button = createParamCentered<SendReturnButton>(Vec{}, module, buttonParamId);
                button->loopWidget = this;
                addSapphireParam(button, "sendreturn_button");
            }

            void addExpanderInsertButton(int paramId)
            {
                auto button = createParamCentered<InsertButton>(Vec{}, loopModule, paramId);
                button->loopWidget = this;
                addSapphireParam(button, "insert_button");
            }

            void addReverseToggleGroup(int inputId, int buttonParamId, int buttonLightId)
            {
                ToggleGroup* group = loopModule ? &(loopModule->reverseToggleGroup) : nullptr;

                addToggleGroup(
                    group,
                    "reverse",
                    inputId,
                    buttonParamId,
                    buttonLightId,
                    -1,     // no port mode button
                    '\0',
                    7.0,
                    SCHEME_PURPLE
                );
            }

            void addGraphWidget()
            {
                ComponentLocation upperLeft  = FindComponent(modcode, "graph_upper_left");
                ComponentLocation lowerRight = FindComponent(modcode, "graph_lower_right");
                auto graph = new GraphWidget(loopModule, upperLeft.cx, upperLeft.cy, lowerRight.cx, lowerRight.cy);
                if (loopModule)
                    loopModule->graph = graph;
                addChild(graph);
            }

            void addExpanderRemoveButton(int paramId)
            {
                auto button = createParamCentered<RemoveButton>(Vec{}, loopModule, paramId);
                button->loopWidget = this;
                addSapphireParam(button, "remove_button");
            }

            Module* echoReceiverWithinRange()
            {
                if (module == nullptr)
                    return nullptr;

                Module* right = module->rightExpander.module;

                if (IsEchoReceiver(right))
                    return right;

                if (right == nullptr)
                {
                    // There is no module immediately to the right.
                    // Search all modules in the Rack for anything to the right of this module.
                    // Pick the module closest to this one, but only if it is within the width
                    // we need for the hypothetical EchoTap we are about to insert.
                    const int hpEchoTap = hpDistance(PanelWidth("echotap"));
                    assert(hpEchoTap > 0);
                    ModuleWidget* closestWidget = FindWidgetClosestOnRight(this, hpEchoTap);
                    if (closestWidget && IsEchoReceiver(closestWidget->module))
                        return closestWidget->module;
                }

                return nullptr;
            }

            void insertExpander()
            {
                if (module == nullptr)
                    return;

                // We either insert a "EchoTap" module or an "EchoOut" module, depending on the situation.
                // If the module to the right is a EchoTap or an EchoOut, insert another EchoTap.
                // Otherwise, assume we are at the end of a chain that is not terminated by
                // an EchoOut, so insert an EchoOut.

                Module* right = echoReceiverWithinRange();
                Model* model = right ? modelSapphireEchoTap : modelSapphireEchoOut;

                // Erase any obsolete chain indices already in the remaining modules.
                // This prevents them briefly flashing on the screen before being replaced.
                for (Module* m = right; IsEchoReceiver(m); m = m->rightExpander.module)
                    if (auto lmod = dynamic_cast<MultiTapModule*>(m))
                        lmod->chainIndex = -1;

                // Create the expander module.
                bool clone = !IsShiftKeyPressed();
                if (LoopModule* lmod = AddExpanderModule<LoopModule>(model, this, ExpanderDirection::Right, clone))
                    if (IsControlKeyPressed())
                        lmod->silentLevelHook();
            }

            void removeExpander()
            {
                if (module == nullptr)
                    return;

                // Hand responsibility for moving the rest of the chain to the next module in the chain.
                if (auto nextModule = dynamic_cast<MultiTapModule*>(module->rightExpander.module))
                    nextModule->beginMoveChain(box.pos.x);

                // *** DANGER DANGER DANGER ***
                // The following code deletes `this`.
                // Can't do anything more to this object!
                removeAction();
            }

            virtual bool isConnectedOnLeft() const = 0;

            bool isConnectedOnRight() const
            {
                return module && IsEchoReceiver(module->rightExpander.module);
            }

            void updateFlipReverse()
            {
                flpLabel->setVisible(loopModule->flip && !hilightRevFlipButton);
                flpSelLabel->setVisible(loopModule->flip && hilightRevFlipButton);
                revLabel->setVisible(!loopModule->flip && !hilightRevFlipButton);
                revSelLabel->setVisible(!loopModule->flip && hilightRevFlipButton);
            }

            void step() override
            {
                MultiTapWidget::step();
                if (loopModule)
                {
                    loopModule->hideLeftBorder  = isConnectedOnLeft();
                    loopModule->hideRightBorder = isConnectedOnRight();
                    loopModule->updateFlipControls();
                    loopModule->updateSendReturnControls();
                    loopModule->updateMuteSoloControls();
                    updateFlipReverse();
                    updateEnvDuck();
                    updateRevGateTriggerTooltip(isMouseInsideRevFlipGateTriggerToggle);
                }
            }

            Vec getChainIndexCenterPos() const
            {
                float yCenter = mm2px(mmChainIndexCenterY);
                float xCenter = box.size.x/2;
                if (IsEcho(module))
                    xCenter += mm2px(mmShiftFirstTap);
                return Vec(xCenter, yCenter);
            }

            Vec getTapInputRoutingPos() const
            {
                float yCenter = mm2px(mmChainIndexCenterY);
                float xCenter = mm2px(FindComponent(modcode, "reverse_input").cx);
                return Vec(xCenter, yCenter);
            }

            bool isInsideInputRoutingButton(Vec pos) const
            {
                if (!IsEcho(module))
                    return false;
                Vec center = getTapInputRoutingPos();
                float distance = center.minus(pos).norm();
                return distance <= mm2px(mmModeButtonRadius);
            }

            bool isInsideFlipRevButton(Vec pos) const
            {
                const float dx = pos.x - flpRevLabelPos.x;
                const float dy = pos.y - flpRevLabelPos.y;
                return (std::abs(dx) < dxFlipRev) && (std::abs(dy) < dyFlipRev);
            }

            virtual void onMousePress(const ButtonEvent& e)
            {
                if (loopModule)
                {
                    if (offerRoutingModeChange() && isInsideInputRoutingButton(e.pos))
                        loopModule->bumpTapInputRouting();

                    if (isInsideFlipRevButton(e.pos))
                        loopModule->toggleFlip();

                    if (isInsideGateTriggerToggle(flpRevLabelPos, e.pos))
                    {
                        InvokeAction(new ChangeEnumAction<ToggleGroupMode>(
                            loopModule->reverseToggleGroup.mode,
                            NextEnumValue(loopModule->reverseToggleGroup.mode),
                            "toggle gate/trigger input on REV/FLP port"
                        ));
                    }
                }
            }

            void onMouseRelease(const ButtonEvent& e)
            {
            }

            void onButton(const ButtonEvent& e) override
            {
                if (e.button == GLFW_MOUSE_BUTTON_LEFT)
                {
                    switch (e.action)
                    {
                    case GLFW_PRESS:    onMousePress(e);     break;
                    case GLFW_RELEASE:  onMouseRelease(e);   break;
                    }
                }
                MultiTapWidget::onButton(e);
            }

            void updateRoutingButton(bool state)
            {
                updateTooltip(hilightInputRoutingButton, state, routingTooltip, "Toggle serial/parallel");
            }

            void updateFlipRevButton(bool state)
            {
                updateTooltip(hilightRevFlipButton, state, revFlipTooltip, "Toggle reverse/flip");
            }

            void updateRevGateTriggerTooltip(bool state)
            {
                updateTooltip(hilightRevGateTrigger, state, revGateTriggerTooltip, "");
                if (revGateTriggerTooltip)
                {
                    const bool trigger = loopModule && (loopModule->reverseToggleGroup.mode == ToggleGroupMode::Trigger);
                    revGateTriggerTooltip->text = std::string("Input mode: ") + (trigger ? "trigger" : "gate");
                }
            }

            void onHover(const HoverEvent& e) override
            {
                updateRoutingButton(isInsideInputRoutingButton(e.pos));
                updateFlipRevButton(isInsideFlipRevButton(e.pos));
                updateEnvDuckButton(isInsideEnvDuckButton(e.pos));
                isMouseInsideRevFlipGateTriggerToggle = isInsideGateTriggerToggle(flpRevLabelPos, e.pos);
                updateRevGateTriggerTooltip(isMouseInsideRevFlipGateTriggerToggle);
                MultiTapWidget::onHover(e);
            }

            void onLeave(const LeaveEvent& e) override
            {
                updateRoutingButton(false);
                updateFlipRevButton(false);
                updateEnvDuckButton(false);
                isMouseInsideRevFlipGateTriggerToggle = false;
                MultiTapWidget::onLeave(e);
            }

            bool offerRoutingModeChange() const
            {
                // Do not show S/P when the chain consists of a single Echo module.
                // In this case, Serial and Parallel mean the exact same thing,
                // so it would be confusing to offer a choice that has no effect.
                return IsEcho(module) && IsEchoTap(module->rightExpander.module);
            }

            void drawChainIndex(
                NVGcontext* vg,
                int chainIndex,
                TapInputRouting routing,
                NVGcolor textColor)
            {
                if (module == nullptr)
                    return;

                if (auto font = APP->window->loadFont(chainFontPath))
                {
                    char text[20];

                    nvgFontSize(vg, 18);
                    nvgFontFaceId(vg, font->handle);
                    nvgFillColor(vg, textColor);

                    const bool isDisconnectedEcho = IsEcho(module) && !IsEchoReceiver(module->rightExpander.module);
                    if ((chainIndex > 0) && !isDisconnectedEcho)
                    {
                        snprintf(text, sizeof(text), "%d", chainIndex);
                        Vec center = getChainIndexCenterPos();
                        DrawCenteredText(vg, center.x, center.y, text);
                    }

                    if (offerRoutingModeChange())
                    {
                        text[0] = InputRoutingChar(routing);
                        text[1] = '\0';
                        Vec center = getTapInputRoutingPos();
                        DrawCenteredText(vg, center.x, center.y, text);
                        if (hilightInputRoutingButton)
                        {
                            const float mmAdjustY = 0.4;

                            nvgBeginPath(vg);
                            nvgStrokeColor(vg, textColor);
                            nvgStrokeWidth(vg, 1.0);
                            nvgCircle(vg, center.x, center.y + mm2px(mmAdjustY), mm2px(mmModeButtonRadius));
                            nvgStroke(vg);
                        }
                    }
                }
            }

            static constexpr float triggerGateStrokeWidth = 0.7;

            bool isInsideGateTriggerToggle(Vec labelPos, Vec mousePos) const
            {
                const float ey = mm2px(1.3);       // peak height
                const float dy = mm2px(3.4);       // height above label center
                const float dx = mm2px(1.4);       // half base of trigger symbol width
                Vec togglePos{labelPos.x, labelPos.y - dy};
                Vec dv = togglePos.minus(mousePos);
                return (std::abs(dv.x) <= dx) && (0 <= dv.y) && (dv.y <= ey);
            }

            void drawTriggerSymbol(NVGcontext* vg, Vec labelPos, NVGcolor color)
            {
                const float dy = mm2px(3.4);       // height above label center
                const float dx = mm2px(1.4);       // half base of trigger symbol width
                const float ex = mm2px(0.2);       // half gap for peak
                const float ey = mm2px(1.3);       // peak height

                float xc = labelPos.x;
                float yc = labelPos.y - dy;

                nvgBeginPath(vg);
                nvgStrokeColor(vg, color);
                nvgMoveTo(vg, xc-dx, yc);
                nvgLineTo(vg, xc-ex, yc);
                nvgLineTo(vg, xc, yc-ey);
                nvgLineTo(vg, xc+ex, yc);
                nvgLineTo(vg, xc+dx, yc);
                nvgStrokeWidth(vg, triggerGateStrokeWidth);
                nvgStroke(vg);
            }

            void drawGateSymbol(NVGcontext* vg, Vec labelPos, NVGcolor color)
            {
                const float dy = mm2px(3.4);       // height above label center
                const float dx = mm2px(1.4);       // half base of trigger symbol width
                const float ex = mm2px(0.8);       // half gap for square pulse
                const float ey = mm2px(1.6);       // peak height

                float xc = labelPos.x;
                float yc = labelPos.y - dy;

                nvgBeginPath(vg);
                nvgStrokeColor(vg, color);
                nvgMoveTo(vg, xc-dx, yc);
                nvgLineTo(vg, xc-ex, yc);
                nvgLineTo(vg, xc-ex, yc-ey);
                nvgLineTo(vg, xc+ex, yc-ey);
                nvgLineTo(vg, xc+ex, yc);
                nvgLineTo(vg, xc+dx, yc);
                nvgStrokeWidth(vg, triggerGateStrokeWidth);
                nvgStroke(vg);
            }

            void drawTriggerGateSymbol(NVGcontext* vg, Vec pos, bool isTrigger, NVGcolor color)
            {
                if (isTrigger)
                    drawTriggerSymbol(vg, pos, color);
                else
                    drawGateSymbol(vg, pos, color);
            }

            void drawTriggerGateSymbol(NVGcontext* vg, Vec pos, const ToggleGroup& toggleGroup, NVGcolor color)
            {
                drawTriggerGateSymbol(vg, pos, toggleGroup.mode == ToggleGroupMode::Trigger, color);
            }

            void draw(const DrawArgs& args) override
            {
                MultiTapWidget::draw(args);
                if (loopModule)
                {
                    if (!loopModule->neonMode)
                        drawChainIndex(args.vg, loopModule->chainIndex, loopModule->receivedInputRouting, nvgRGB(0x66, 0x06, 0x5c));

                    ComponentLocation L = FindComponent(modcode, "sendreturn_label_left");
                    ComponentLocation R = FindComponent(modcode, "sendreturn_label_right");
                    drawAudioPortLabels(args.vg, loopModule->sendReturnPortLabels, L.cx, L.cy, R.cx, R.cy);
                    NVGcolor color = isMouseInsideRevFlipGateTriggerToggle ? mouseHoverColor : SCHEME_BLACK;
                    drawTriggerGateSymbol(args.vg, flpRevLabelPos, loopModule->reverseToggleGroup, color);

                    if (!loopModule->isAudible())
                        drawMuteIndicator(args.vg);
                }
            }

            void drawLayer(const DrawArgs& args, int layer) override
            {
                MultiTapWidget::drawLayer(args, layer);
                if (layer==1 && loopModule)
                {
                    if (loopModule->neonMode)
                        drawChainIndex(args.vg, loopModule->chainIndex, loopModule->receivedInputRouting, getNeonColor());

                    if (loopModule->recordingLevelOverflow)
                        splash.begin(0xb0, 0x10, 0x00);
                }
            }

            void appendContextMenu(Menu *menu) override
            {
                MultiTapWidget::appendContextMenu(menu);
                if (loopModule)
                {
                    menu->addChild(loopModule->createToggleAllSensitivityMenuItem());
                    loopModule->addPolyphonicEnvelopeMenuItem(menu);
                    loopModule->reverseToggleGroup.addMenuItems(menu);
                }
            }

            void addTimeControlGroup(int paramId, int attenId, int cvInputId)
            {
                TimeKnob* timeKnob = addSapphireFlatControlGroup<TimeKnob>("time", paramId, attenId, cvInputId);
                if (loopModule)
                {
                    loopModule->timeKnob = timeKnob;
                    timeKnob->loopModule = loopModule;
                    timeKnob->info = &(loopModule->timeKnobInfo);
                }
            }

            EnvelopeOutputPort* addEnvelopeOutput(int outputId)
            {
                return addSapphireOutput<EnvelopeOutputPort>(outputId, "env_output");
            }

            void addInitTapButton(int buttonParamId)
            {
                auto button = createParamCentered<InitTapButton>(Vec{}, module, buttonParamId);
                button->loopWidget = this;
                addSapphireParam(button, "init_tap_button");
            }

            void addMuteSoloButtons(int muteButtonId, int soloButtonId)
            {
                auto muteButton = createParamCentered<MuteButton>(Vec{}, module, muteButtonId);
                muteButton->loopWidget = this;
                addSapphireParam(muteButton, "mute_button");

                auto soloButton = createParamCentered<SoloButton>(Vec{}, module, soloButtonId);
                soloButton->loopWidget = this;
                addSapphireParam(soloButton, "solo_button");
            }
        };


        void InsertButton::onButton(const event::Button& e)
        {
            insert_button_base_t::onButton(e);
            if (loopWidget)
            {
                if (e.action == GLFW_RELEASE && e.button == GLFW_MOUSE_BUTTON_LEFT)
                    loopWidget->insertExpander();
            }
        }


        void RemoveButton::onButton(const event::Button& e)
        {
            remove_button_base_t::onButton(e);
            if (loopWidget)
            {
                if (e.action == GLFW_RELEASE && e.button == GLFW_MOUSE_BUTTON_LEFT)
                    loopWidget->removeExpander();
            }
        }


        static const std::vector<Fraction> MusicalFractions =
        {
            { 1,  8, "1/32 note"   },   //  0
            { 1,  6, "1/16 trip"   },   //  1
            { 3, 16, "1/32 dot"    },   //  2
            { 1,  4, "1/16 note"   },   //  3
            { 1,  3, "1/8 trip"    },   //  4
            { 3,  8, "1/16 dot"    },   //  5
            { 1,  2, "1/8 note"    },   //  6
            { 2,  3, "1/4 trip"    },   //  7
            { 3,  4, "1/8 dot"     },   //  8
            { 1,  1, "1/4 note"    },   //  9
            { 4,  3, "1/2 trip"    },   // 10
            { 3,  2, "1/4 dot"     },   // 11
            { 2,  1, "1/2 note"    },   // 12
            { 3,  1, "1/2 dot"     },   // 13
            { 4,  1, "whole note"  },   // 14
            { 6,  1, "whole dot"   },   // 15
            { 8,  1, "double note" },   // 16
        };


        const Fraction& PickClosestFraction(float ratio)
        {
            // Hand-rolled decision tree.

            if (!std::isfinite(ratio) || ratio > 8.0)
                return MusicalFractions.back();

            if (ratio <= 0.0)
                return MusicalFractions.front();

            int index = 0;
            const float x = ratio * 48;     // least common multiple for our musical denominators
            if (x < 42)
            {
                if (x < 17)
                {
                    if (x < 10.5)
                    {
                        if (x < 8.5)
                            index = (x < 7) ? 0 : 1;
                        else
                            index = 2;
                    }
                    else
                    {
                        index = (x < 14) ? 3 : 4;
                    }
                }
                else
                {
                    if (x < 28)
                        index = (x < 21) ? 5 : 6;
                    else
                        index = (x < 34) ? 7 : 8;
                }
            }
            else
            {
                if (x < 120)
                {
                    if (x < 68)
                        index = (x < 56) ? 9 : 10;
                    else
                        index = (x < 84) ? 11 : 12;
                }
                else
                {
                    if (x < 240)
                        index = (x < 168) ? 13 : 14;
                    else
                        index = (x < 336) ? 15 : 16;
                }
            }
            return MusicalFractions.at(index);
        }


        std::string TimeKnobParamQuantity::getString()
        {
            float value = rack::normalizeZero(getDisplayValue());
            std::string timeText = rack::string::f("%.5g", value);
            std::string freqText = rack::string::f("%.5g", 1/value);
            if (auto lmod = dynamic_cast<const LoopModule*>(module))
            {
                if (lmod->isActivelyClocked())
                {
                    if (lmod->timeKnobInfo.isMusicalInterval)
                    {
                        const Fraction& frac = PickClosestFraction(value);
                        return frac.format();
                    }
                    return "CLOCK x " + timeText + "\nRATE x " + freqText;
                }
            }
            return timeText + " sec\n" + freqText + " Hz";
        }


        namespace Echo
        {
            constexpr float FaderParamDefault = 0;  // disabled by default, for backward compatibility

            enum ParamId
            {
                INSERT_BUTTON_PARAM,
                TIME_PARAM,
                TIME_ATTEN,
                FEEDBACK_PARAM,
                FEEDBACK_ATTEN,
                PAN_PARAM,
                PAN_ATTEN,
                DC_REJECT_PARAM,
                INTERVAL_BUTTON_PARAM,
                LEVEL_PARAM,
                LEVEL_ATTEN,
                REVERSE_BUTTON_PARAM,
                FREEZE_BUTTON_PARAM,
                CLEAR_BUTTON_PARAM,
                ENV_GAIN_PARAM,
                CLOCK_BUTTON_PARAM,
                SEND_RETURN_BUTTON_PARAM,
                INIT_CHAIN_BUTTON_PARAM,
                INIT_TAP_BUTTON_PARAM,
                OUTPUT_CHANNEL_MODE_BUTTON_PARAM,
                MUTE_BUTTON_PARAM,
                SOLO_BUTTON_PARAM,
                TAPE_SLEW_PARAM,
                INPUT_GAIN_PARAM,
                INPUT_GAIN_ATTEN,
                FADER_BUTTON_PARAM,
                SILENT_TIME_PARAM,
                RAMP_TIME_PARAM,
                PARAMS_LEN
            };

            enum InputId
            {
                AUDIO_LEFT_INPUT,
                AUDIO_RIGHT_INPUT,
                TIME_CV_INPUT,
                FEEDBACK_CV_INPUT,
                PAN_CV_INPUT,
                INPUT_GAIN_CV_INPUT,
                LEVEL_CV_INPUT,
                RETURN_LEFT_INPUT,
                RETURN_RIGHT_INPUT,
                REVERSE_INPUT,
                FREEZE_INPUT,
                CLEAR_INPUT,
                CLOCK_INPUT,
                INPUTS_LEN
            };

            enum OutputId
            {
                SEND_LEFT_OUTPUT,
                SEND_RIGHT_OUTPUT,
                ENV_OUTPUT,
                OUTPUTS_LEN
            };

            enum LightId
            {
                REVERSE_BUTTON_LIGHT,
                FREEZE_BUTTON_LIGHT,
                CLEAR_BUTTON_LIGHT,
                LIGHTS_LEN
            };

            class RoutingSmoother : public EnumSmoother<TapInputRouting>
            {
            public:
                explicit RoutingSmoother()
                    : EnumSmoother(TapInputRouting::Default, "tapInputRouting")
                    {}
            };


            struct EchoModule : LoopModule
            {
                // Global controls
                ToggleGroup freezeToggleGroup;
                AnimatedTriggerReceiver clearReceiver;
                RoutingSmoother routingSmoother;
                InterpolatorKind interpolatorKind{};
                Crossfader freezeFader;
                PortLabelMode inputLabels{};
                SapphireQuantity* tapeSlewQuantity{};
                DurationQuantity* silentTimeQuantity{};
                DurationQuantity* rampTimeQuantity{};

                using dc_reject_t = StagedFilter<float, 3>;
                dc_reject_t inputFilter[PORT_MAX_CHANNELS];

                EchoModule()
                    : LoopModule(PARAMS_LEN, OUTPUTS_LEN)
                {
                    chainIndex = 1;
                    config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
                    defineControls();
                    configButton(INSERT_BUTTON_PARAM);
                    configStereoInputs(AUDIO_LEFT_INPUT, AUDIO_RIGHT_INPUT, "audio");
                    configStereoOutputs(SEND_LEFT_OUTPUT, SEND_RIGHT_OUTPUT, "send");
                    configOutput(ENV_OUTPUT, "Envelope follower");
                    configStereoInputs(RETURN_LEFT_INPUT, RETURN_RIGHT_INPUT, "return");
                    configTimeControls(TIME_PARAM, TIME_ATTEN, TIME_CV_INPUT);
                    configFeedbackControls(FEEDBACK_PARAM, FEEDBACK_ATTEN, FEEDBACK_CV_INPUT);
                    configPanControls(PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT);
                    configGainControls(LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT);
                    configInputGainControls();
                    reverseToggleGroup.config(this, "Reverse/flip", "reverseToggleGroup", REVERSE_INPUT, REVERSE_BUTTON_PARAM, REVERSE_BUTTON_LIGHT, "Reverse", "");
                    freezeToggleGroup.config(this, "Freeze", "freezeToggleGroup", FREEZE_INPUT, FREEZE_BUTTON_PARAM, FREEZE_BUTTON_LIGHT, "Freeze", "");
                    configToggleGroup(CLEAR_INPUT, CLEAR_BUTTON_PARAM, "Clear", "Clear trigger");
                    configInput(CLOCK_INPUT, "Clock");
                    configButton(CLOCK_BUTTON_PARAM, "Toggle all clock sync");
                    configButton(INTERVAL_BUTTON_PARAM, "Snap to musical intervals");
                    configButton(FADER_BUTTON_PARAM);           // tooltip changed dynamically
                    configButton(SEND_RETURN_BUTTON_PARAM);     // tooltip changed dynamically
                    configButton(INIT_CHAIN_BUTTON_PARAM, "Initialize entire chain");
                    configButton(INIT_TAP_BUTTON_PARAM, "Initialize this tap only");
                    configButton(OUTPUT_CHANNEL_MODE_BUTTON_PARAM);      // tooltip changed dynamically
                    configButton(MUTE_BUTTON_PARAM);            // tooltip changed dynamically
                    configButton(SOLO_BUTTON_PARAM);            // tooltip changed dynamically
                    configParam(ENV_GAIN_PARAM, 0, 2, 1, "Envelope follower gain", " dB", -10, 20*4);
                    addDcRejectQuantity(DC_REJECT_PARAM, 20);
                    addTapeSpeedQuantity();
                    addSilentTimeQuantity();
                    addRampTimeQuantity();
                    EchoModule_initialize();
                    controlsAreReady = true;
                }

                void EchoModule_initialize()
                {
                    params.at(REVERSE_BUTTON_PARAM).setValue(0);
                    routingSmoother.initialize();
                    interpolatorKind = InterpolatorKind::Linear;
                    freezeToggleGroup.initialize();
                    clearReceiver.initialize();
                    freezeFader.snapToFront();      // front=false=0, back=true=1
                    tapeSlewQuantity->initialize();
                    silentTimeQuantity->initialize();
                    rampTimeQuantity->initialize();
                }

                void addSilentTimeQuantity()
                {
                    silentTimeQuantity = configParam<DurationQuantity>(
                        SILENT_TIME_PARAM,
                        -1,
                        +1,
                        0,
                        "Post-reset silence time"
                    );

                    silentTimeQuantity->value = 0;
                    silentTimeQuantity->changed = true;
                }


                void addRampTimeQuantity()
                {
                    rampTimeQuantity = configParam<DurationQuantity>(
                        RAMP_TIME_PARAM,
                        -1,
                        +1,
                        0,
                        "Post-reset ramp time"
                    );

                    rampTimeQuantity->value = 0;
                    rampTimeQuantity->changed = true;
                }


                void addTapeSpeedQuantity()
                {
                    tapeSlewQuantity = configParam<SapphireQuantity>(
                        TAPE_SLEW_PARAM,
                        0,
                        1,
                        0.5,
                        "Tape speed slew rate"
                    );

                    tapeSlewQuantity->value = 0.5;
                    tapeSlewQuantity->changed = true;
                }

                void resetTap()
                {
                    LoopModule_initialize();
                    params.at(TIME_PARAM).setValue(0);
                    params.at(TIME_ATTEN).setValue(0);
                    params.at(PAN_PARAM).setValue(0);
                    params.at(PAN_ATTEN).setValue(0);
                    params.at(LEVEL_PARAM).setValue(1);
                    params.at(LEVEL_ATTEN).setValue(0);
                    params.at(REVERSE_BUTTON_PARAM).setValue(0);
                    params.at(ENV_GAIN_PARAM).setValue(1);
                    params.at(SEND_RETURN_BUTTON_PARAM).setValue(0);
                    params.at(MUTE_BUTTON_PARAM).setValue(0);
                    params.at(SOLO_BUTTON_PARAM).setValue(0);
                    params.at(FADER_BUTTON_PARAM).setValue(FaderParamDefault);
                    setLowSensitive(TIME_ATTEN, false);
                    setLowSensitive(PAN_ATTEN, false);
                    setLowSensitive(LEVEL_ATTEN, false);
                }

                void initialize() override
                {
                    LoopModule::initialize();
                    EchoModule_initialize();
                }

                void defineControls()
                {
                    controls.delayTime = ControlGroupIds(TIME_PARAM, TIME_ATTEN, TIME_CV_INPUT);
                    controls.gain = ControlGroupIds(LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT);
                    controls.pan = ControlGroupIds(PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT);
                    controls.sendLeftOutputId   = SEND_LEFT_OUTPUT;
                    controls.sendRightOutputId  = SEND_RIGHT_OUTPUT;
                    controls.returnLeftInputId  = RETURN_LEFT_INPUT;
                    controls.returnRightInputId = RETURN_RIGHT_INPUT;
                    controls.clockInputId = CLOCK_INPUT;
                    controls.revFlipButtonId = REVERSE_BUTTON_PARAM;
                    controls.revFlipInputId = REVERSE_INPUT;
                    controls.sendReturnButtonId = SEND_RETURN_BUTTON_PARAM;
                    controls.muteButtonId = MUTE_BUTTON_PARAM;
                    controls.soloButtonId = SOLO_BUTTON_PARAM;
                }

                bool polyphonicMode()
                {
                    return isButtonEnabled(OUTPUT_CHANNEL_MODE_BUTTON_PARAM);
                }

                void process(const ProcessArgs& args) override
                {
                    Message outMessage;
                    const BackwardMessage inBackMessage = receiveBackwardMessageOrDefault();
                    totalSoloCount = inBackMessage.soloCount;
                    timeKnobInfo.isMusicalInterval = outMessage.musicalInterval = (params.at(INTERVAL_BUTTON_PARAM).getValue() > 0.5);
                    outMessage.routingSmooth = routingSmoother.process(args.sampleRate);
                    outMessage.inputRouting = routingSmoother.currentValue;
                    outMessage.polyphonic = polyphonicMode();
                    outMessage.freezeMix = updateFreezeState(args.sampleRate);
                    updateReverseState(REVERSE_INPUT, REVERSE_BUTTON_PARAM, REVERSE_BUTTON_LIGHT, args.sampleRate);
                    outMessage.clear = updateClearState(args.sampleRate);
                    outMessage.fader.enabled = isFaderEnabled();
                    outMessage.fader.silenceSeconds = silentTimeQuantity->getDisplayValue();
                    outMessage.fader.rampSeconds = rampTimeQuantity->getDisplayValue();
                    outMessage.chainIndex = 2;
                    outMessage.originalAudio = readOriginalAudio(args.sampleRate, outMessage.polyphonic, inputLabels);
                    outMessage.feedback = getFeedbackPoly();
                    timeKnobInfo.isClockConnected = outMessage.isClockConnected = inputs.at(CLOCK_INPUT).isConnected();
                    outMessage.interpolatorKind = interpolatorKind;
                    TapeLoopResult result = updateTapeLoops(outMessage.originalAudio, args.sampleRate, outMessage, inBackMessage);
                    result.globalAudioOutput *= updateMuteState(args.sampleRate, MUTE_BUTTON_PARAM);
                    outMessage.chainAudio = result.chainAudioOutput;
                    outMessage.summedAudio = result.globalAudioOutput;
                    outMessage.soloCount = updateSolo(outMessage.soloAudio, result.globalAudioOutput, SOLO_BUTTON_PARAM, args.sampleRate);
                    outMessage.clockVoltage = result.clockVoltage;
                    outMessage.neonMode = neonMode;
                    outMessage.clockSignalFormat = clockSignalFormat;
                    outMessage.tapeSlewRate = tapeSlewQuantity->getValue();
                    updateEnvelope(ENV_OUTPUT, ENV_GAIN_PARAM, args.sampleRate, result.envelopeAudio.nchannels, result.envelopeAudio.sample);
                    sendMessage(outMessage);
                }

                Frame readOriginalAudio(float sampleRateHz, bool polyphonic, PortLabelMode& mode)
                {
                    Frame audio = readFrame(AUDIO_LEFT_INPUT, AUDIO_RIGHT_INPUT, polyphonic, mode);
                    const int nc = audio.safeChannelCount();
                    float cvInputGain = 0;
                    for (int c = 0; c < nc; ++c)
                    {
                        nextChannelInputVoltage(cvInputGain, INPUT_GAIN_CV_INPUT, c);
                        float gain = Cube(cvGetControlValue(INPUT_GAIN_PARAM, INPUT_GAIN_ATTEN, cvInputGain, 0, 2));
                        inputFilter[c].SetCutoffFrequency(dcRejectQuantity->value);
                        audio.sample[c] = gain * inputFilter[c].UpdateHiPass(audio.sample[c], sampleRateHz);
                    }
                    return audio;
                }

                json_t* dataToJson() override
                {
                    json_t* root = LoopModule::dataToJson();
                    routingSmoother.jsonSave(root);
                    freezeToggleGroup.jsonSave(root);
                    jsonSetEnum(root, "interpolatorKind", interpolatorKind);
                    jsonSetEnum(root, "clockSignalFormat", clockSignalFormat);
                    tapeSlewQuantity->save(root, "tapeSlewRate");
                    silentTimeQuantity->save(root, "silentTime");
                    rampTimeQuantity->save(root, "rampTime");
                    return root;
                }

                void dataFromJson(json_t* root) override
                {
                    LoopModule::dataFromJson(root);
                    routingSmoother.jsonLoad(root);
                    freezeToggleGroup.jsonLoad(root);
                    jsonLoadEnum(root, "interpolatorKind", interpolatorKind);
                    jsonLoadEnum(root, "clockSignalFormat", clockSignalFormat);
                    tapeSlewQuantity->load(root, "tapeSlewRate");
                    silentTimeQuantity->load(root, "silentTime");
                    rampTimeQuantity->load(root, "rampTime");
                }

                Frame getFeedbackPoly()
                {
                    // We don't actually allow 100% feedback because it
                    // is completely unstable and will most often over-volt the record head.
                    // So scale to maxFeedbackRatio as the true feedback ratio.
                    const float maxFeedbackRatio = 0.9;
                    Frame feedback;
                    Input& cvInput = inputs.at(FEEDBACK_CV_INPUT);
                    const int nc = VcvSafeChannelCount(cvInput.getChannels());
                    feedback.nchannels = std::max(1, nc);
                    float cv = 0;
                    constexpr float sensitivity = 0.5 / 5.0;    // half of knob range per 5V change in CV
                    for (int c = 0; c < feedback.nchannels; ++c)
                    {
                        nextChannelInputVoltage(cv, FEEDBACK_CV_INPUT, c);
                        feedback.sample[c] = maxFeedbackRatio * cvGetVoltPerOctave(FEEDBACK_PARAM, FEEDBACK_ATTEN, cv * sensitivity, 0, 1);
                    }
                    return feedback;
                }

                float updateFreezeState(float sampleRateHz)
                {
                    const bool active = freezeToggleGroup.process();
                    freezeFader.setTarget(active);
                    return freezeFader.process(sampleRateHz, 0, 1);
                }

                bool updateClearState(float sampleRateHz)
                {
                    updateTriggerGroup(
                        sampleRateHz,
                        clearReceiver,
                        CLEAR_INPUT,
                        CLEAR_BUTTON_PARAM,
                        CLEAR_BUTTON_LIGHT
                    );

                    if (clearRequested || clearReceiver.isTriggerActive())
                    {
                        clearRequested = false;
                        clearSmoother.begin();
                        return true;
                    }

                    return false;
                }

                void bumpTapInputRouting() override
                {
                    InvokeAction(new BumpEnumAction<TapInputRouting>(routingSmoother, "signal routing change"));
                }

                void configInputGainControls()
                {
                    const std::string name = "Input gain";
                    configParam(INPUT_GAIN_PARAM, 0, 2, 1, name, " dB", -10, 20*3);
                    configAttenCv(INPUT_GAIN_ATTEN, INPUT_GAIN_CV_INPUT, name);
                }

                void silentLevelHook() override
                {
                    params.at(LEVEL_PARAM).setValue(0);
                }

                bool isFaderEnabled()
                {
                    return isButtonEnabled(FADER_BUTTON_PARAM);
                }

                void updateFaderButtonTooltip()
                {
                    std::string text = "Fader: ";
                    text += isFaderEnabled() ? "ENABLED" : "DISABLED";
                    updateParamTooltip(FADER_BUTTON_PARAM, text);
                }
            };


            struct EchoWidget : LoopWidget
            {
                EchoModule* echoModule{};
                int creationCountdown = 8;
                SvgOverlay* clockLabel = nullptr;
                SvgOverlay* clockSelLabel = nullptr;
                SvgOverlay* rateLabel = nullptr;
                SvgOverlay* rateSelLabel = nullptr;
                Vec clockLabelPos;
                bool isMouseInsideClockLabel = false;
                bool hilightClockRateButton = false;
                SapphireTooltip* clockRateTooltip = nullptr;
                Vec freezeLabelPos;
                ToggleGroupInputPort* freezeInputPortWidget{};
                bool isMouseInsideFreezeGateTriggerToggle = false;
                bool hilightFreezeTrigger = false;
                SapphireTooltip* freezeGateTriggerTooltip = nullptr;

                explicit EchoWidget(EchoModule* module)
                    : LoopWidget(
                        "echo",
                        module,
                        asset::plugin(pluginInstance, "res/echo.svg"),
                        asset::plugin(pluginInstance, "res/echo_rev.svg"),
                        asset::plugin(pluginInstance, "res/echo_rev_sel.svg"),
                        asset::plugin(pluginInstance, "res/echo_flp.svg"),
                        asset::plugin(pluginInstance, "res/echo_flp_sel.svg")
                    )
                    , echoModule(module)
                {
                    splash.x1 = 6 * HP_MM;
                    xMuteLeft = mm2px(6 * HP_MM);
                    setModule(module);
                    addExpanderInsertButton(INSERT_BUTTON_PARAM);
                    addLabelOverlays();

                    // Global controls/ports
                    addStereoInputPorts(AUDIO_LEFT_INPUT, AUDIO_RIGHT_INPUT, "audio");
                    addSapphireControlGroup("feedback", FEEDBACK_PARAM, FEEDBACK_ATTEN, FEEDBACK_CV_INPUT);
                    addSapphireFlatControlGroup("drive", INPUT_GAIN_PARAM, INPUT_GAIN_ATTEN, INPUT_GAIN_CV_INPUT, 3.0, 3.5);
                    addFreezeToggleGroup();
                    addClearTriggerGroup();
                    addSapphireInput(CLOCK_INPUT, "clock_input");
                    addClockButton();
                    addIntervalButton();
                    addFaderButton();
                    addInitChainButton();
                    addOutputChannelModeButton();

                    // Per-tap controls/ports
                    addSendReturnButton(SEND_RETURN_BUTTON_PARAM);
                    addStereoOutputPorts(SEND_LEFT_OUTPUT, SEND_RIGHT_OUTPUT, "send");
                    addStereoInputPorts(RETURN_LEFT_INPUT, RETURN_RIGHT_INPUT, "return");
                    addTimeControlGroup(TIME_PARAM, TIME_ATTEN, TIME_CV_INPUT);
                    addReverseToggleGroup(REVERSE_INPUT, REVERSE_BUTTON_PARAM, REVERSE_BUTTON_LIGHT);
                    addSapphireFlatControlGroup("pan", PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT);
                    addSapphireFlatControlGroup("gain", LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT);
                    addEnvelopeOutput(ENV_OUTPUT);
                    addSmallKnob(ENV_GAIN_PARAM, "env_gain_knob");
                    addInitTapButton(INIT_TAP_BUTTON_PARAM);
                    addMuteSoloButtons(MUTE_BUTTON_PARAM, SOLO_BUTTON_PARAM);

                    clockLabelPos  = mm_to_px(FindComponent(modcode, "clock_label"));
                    freezeLabelPos = mm_to_px(FindComponent(modcode, "freeze_label"));
                }

                void onRemove(const RemoveEvent& e) override
                {
                    destroyTooltip(clockRateTooltip);
                    destroyTooltip(freezeGateTriggerTooltip);
                    LoopWidget::onRemove(e);
                }

                bool isInsideClockLabel(Vec pos) const
                {
                    const float dx = pos.x - clockLabelPos.x;
                    const float dy = pos.y - clockLabelPos.y;
                    const float width  = mm2px(12.0);
                    const float height = mm2px(4.0);
                    return (std::abs(dx) < width/2) && (std::abs(dy) < height/2);
                }

                void addLabelOverlays()
                {
                    clockLabel    = addLabelOverlay(asset::plugin(pluginInstance, "res/echo_clock.svg"), true);
                    clockSelLabel = addLabelOverlay(asset::plugin(pluginInstance, "res/echo_clock_sel.svg"), false);
                    rateLabel     = addLabelOverlay(asset::plugin(pluginInstance, "res/echo_voct.svg"), false);
                    rateSelLabel  = addLabelOverlay(asset::plugin(pluginInstance, "res/echo_voct_sel.svg"), false);
                }

                void updateClockRateButton(bool state)
                {
                    updateTooltip(hilightClockRateButton, state, clockRateTooltip, "Toggle input format: CLOCK/RATE");
                }

                void onHover(const HoverEvent& e) override
                {
                    LoopWidget::onHover(e);
                    isMouseInsideClockLabel = isInsideClockLabel(e.pos);
                    isMouseInsideFreezeGateTriggerToggle = isInsideGateTriggerToggle(freezeLabelPos, e.pos);
                }

                void onLeave(const LeaveEvent& e) override
                {
                    LoopWidget::onLeave(e);
                    isMouseInsideClockLabel = false;
                    isMouseInsideFreezeGateTriggerToggle = false;
                }

                void resetTapAction() override
                {
                    if (!echoModule)
                        return;

                    // Preserve state before reset.
                    auto h = new history::ModuleChange;
                    h->name = "Initialize Echo tap";
                    h->moduleId = echoModule->id;
                    h->oldModuleJ = echoModule->toJson();

                    // Reset tap controls only.
                    echoModule->resetTap();

                    h->newModuleJ = echoModule->toJson();
                    APP->history->push(h);
                }

                void addOutputChannelModeButton()
                {
                    auto button = createParamCentered<OutputChannelModeButton>(Vec{}, echoModule, OUTPUT_CHANNEL_MODE_BUTTON_PARAM);
                    button->echoWidget = this;
                    addSapphireParam(button, "channel_mode_button");
                }

                void addClockButton()
                {
                    auto button = createParamCentered<ClockButton>(Vec{}, echoModule, CLOCK_BUTTON_PARAM);
                    button->echoWidget = this;
                    addSapphireParam(button, "clock_button");
                }

                void addIntervalButton()
                {
                    auto button = createParamCentered<IntervalButton>(Vec{}, echoModule, INTERVAL_BUTTON_PARAM);
                    addSapphireParam(button, "interval_button");
                }

                void addFaderButton()
                {
                    auto button = createParamCentered<FaderButton>(Vec{}, echoModule, FADER_BUTTON_PARAM);
                    addSapphireParam(button, "fader_button");
                }

                void addInitChainButton()
                {
                    auto button = createParamCentered<InitChainButton>(Vec{}, echoModule, INIT_CHAIN_BUTTON_PARAM);
                    button->echoWidget = this;
                    addSapphireParam(button, "init_chain_button");
                }

                void addFreezeToggleGroup()
                {
                    ToggleGroup* group = echoModule ? &(echoModule->freezeToggleGroup) : nullptr;

                    freezeInputPortWidget = addToggleGroup(
                        group,
                        "freeze",
                        FREEZE_INPUT,
                        FREEZE_BUTTON_PARAM,
                        FREEZE_BUTTON_LIGHT,
                        -1,     // no port mode button
                        '\0',
                        0.0,
                        SCHEME_BLUE
                    );
                }

                void addClearTriggerGroup()
                {
                    addToggleGroup(
                        nullptr,
                        "clear",
                        CLEAR_INPUT,
                        CLEAR_BUTTON_PARAM,
                        CLEAR_BUTTON_LIGHT,
                        -1,     // no port mode button
                        '\0',
                        0.0,
                        SCHEME_GREEN,
                        true
                    );
                }

                bool isConnectedOnLeft() const override
                {
                    return false;
                }

                void drawClockSyncSymbol(NVGcontext* vg, NVGcolor color, float strokeWidth)
                {
                    ComponentLocation clock = FindComponent(modcode, "clock_input");
                    ComponentLocation syncButton = FindComponent(modcode, "clock_button");
                    ComponentLocation intervalButton = FindComponent(modcode, "interval_button");
                    ComponentLocation faderButton = FindComponent(modcode, "fader_button");
                    static constexpr float MULTITAP_CLOCK_BUTTON_RADIUS = 1.5;
                    float bx = mm2px(syncButton.cx - MULTITAP_CLOCK_BUTTON_RADIUS);
                    float by = mm2px(syncButton.cy);

                    float cx = mm2px(intervalButton.cx - MULTITAP_CLOCK_BUTTON_RADIUS);
                    float cy = mm2px(intervalButton.cy);

                    float fx = mm2px(faderButton.cx + MULTITAP_CLOCK_BUTTON_RADIUS);
                    float fy = mm2px(faderButton.cy);

                    float dx = 6.0;
                    float dy = 4.5;
                    float x1 = mm2px(clock.cx - dx);
                    float x2 = mm2px(clock.cx + dx);
                    float y1 = mm2px(clock.cy - dy);
                    float y2 = mm2px(clock.cy + dy);

                    nvgBeginPath(vg);

                    nvgStrokeColor(vg, color);
                    nvgMoveTo(vg, x1, y1);
                    nvgLineTo(vg, x2, y1);
                    nvgLineTo(vg, x2, y2);
                    nvgLineTo(vg, x1, y2);
                    nvgLineTo(vg, x1, y1);

                    // Draw connector line from right edge of rectangle
                    // to the edge of the clock-sync toggle button.
                    nvgMoveTo(vg, x2, by);
                    nvgLineTo(vg, bx, by);

                    // Draw another connector line to the interval button.
                    nvgMoveTo(vg, x2, cy);
                    nvgLineTo(vg, cx, cy);

                    // Draw a connector line to the fader button, this time on the left.
                    nvgMoveTo(vg, x1, fy);
                    nvgLineTo(vg, fx, fy);

                    nvgStrokeWidth(vg, strokeWidth);
                    nvgStroke(vg);
                }

                bool isClockPortConnected()
                {
                    return echoModule && echoModule->inputs.at(CLOCK_INPUT).isConnected();
                }

                void drawLayer(const DrawArgs& args, int layer) override
                {
                    // There is a rectangle around the CLOCK input port.
                    // This rectangle should glow when one or more taps
                    // have an active clock sync.
                    // Otherwise it should be opaque black on the panel layer.
                    LoopWidget::drawLayer(args, layer);
                    if (layer == 1)
                    {
                        if (isClockPortConnected())
                            drawClockSyncSymbol(args.vg, echoModule->timeKnobInfo.color(), 1.25);
                    }
                }

                void draw(const DrawArgs& args) override
                {
                    LoopWidget::draw(args);

                    PortLabelMode label = echoModule ? echoModule->inputLabels : PortLabelMode::Stereo;
                    ComponentLocation L = FindComponent(modcode, "input_label_left");
                    ComponentLocation R = FindComponent(modcode, "input_label_right");
                    drawAudioPortLabels(args.vg, label, L.cx, L.cy, R.cx, R.cy);

                    if (!isClockPortConnected())
                        drawClockSyncSymbol(args.vg, SCHEME_BLACK, 1.25);

                    if (echoModule)
                        drawTriggerGateSymbol(args.vg, freezeLabelPos, echoModule->freezeToggleGroup, isMouseInsideFreezeGateTriggerToggle ? mouseHoverColor : SCHEME_BLACK);
                }

                void onMousePress(const ButtonEvent& e) override
                {
                    LoopWidget::onMousePress(e);
                    if (echoModule)
                    {
                        if (isInsideClockLabel(e.pos))
                        {
                            InvokeAction(new ChangeEnumAction<ClockSignalFormat>(
                                echoModule->clockSignalFormat,
                                NextEnumValue(echoModule->clockSignalFormat),
                                "toggle CLOCK/RATE"
                            ));
                        }

                        if (isInsideGateTriggerToggle(freezeLabelPos, e.pos))
                        {
                            InvokeAction(new ChangeEnumAction<ToggleGroupMode>(
                                echoModule->freezeToggleGroup.mode,
                                NextEnumValue(echoModule->freezeToggleGroup.mode),
                                "toggle gate/trigger input on FRZ port"
                            ));
                        }
                    }
                }

                void updateFreezePortTooltip()
                {
                    if (freezeInputPortWidget)
                    {
                        if (auto portInfo = freezeInputPortWidget->getPortInfo())
                        {
                            bool trigger = echoModule && (echoModule->freezeToggleGroup.mode == ToggleGroupMode::Trigger);
                            portInfo->name = std::string("Freeze ") + (trigger ? "trigger" : "gate");
                        }
                    }
                }

                void updateFreezeGateTriggerTooltip()
                {
                    updateTooltip(hilightFreezeTrigger, isMouseInsideFreezeGateTriggerToggle, freezeGateTriggerTooltip, "");
                    if (freezeGateTriggerTooltip)
                    {
                        bool trigger = echoModule && (echoModule->freezeToggleGroup.mode == ToggleGroupMode::Trigger);
                        freezeGateTriggerTooltip->text = std::string("Input mode: ") + (trigger ? "trigger" : "gate");
                    }
                }

                bool isEchoReceiverOnRight() const
                {
                    // Use this function when we absolutely must know if there is an Echo receiver module
                    // on the right of this widget, even when expander logic isn't working!
                    // This caused redundant insertions of modules before this fix.

                    // Short-cut: use expander logic when it is working (faster).
                    if (module && module->rightExpander.module)
                        return IsEchoReceiver(module->rightExpander.module);

                    // Otherwise, search all widgets for one immediately to the right (slower).
                    const Model* right = PeekAdjacentModel(this, ExpanderDirection::Right);
                    return right == modelSapphireEchoTap || right == modelSapphireEchoOut;
                }

                void step() override
                {
                    LoopWidget::step();

                    if (echoModule)
                    {
                        echoModule->updateToggleButtonTooltip(OUTPUT_CHANNEL_MODE_BUTTON_PARAM, "Stereo mode", "Polyphonic mode");

                        clockLabel   ->setVisible(!isMouseInsideClockLabel && echoModule->clockSignalFormat == ClockSignalFormat::Pulses);
                        clockSelLabel->setVisible( isMouseInsideClockLabel && echoModule->clockSignalFormat == ClockSignalFormat::Pulses);
                        rateLabel    ->setVisible(!isMouseInsideClockLabel && echoModule->clockSignalFormat == ClockSignalFormat::Voct);
                        rateSelLabel ->setVisible( isMouseInsideClockLabel && echoModule->clockSignalFormat == ClockSignalFormat::Voct);

                        updateClockRateButton(isMouseInsideClockLabel);
                        updateFreezePortTooltip();
                        updateFreezeGateTriggerTooltip();

                        echoModule->updateInsertButtonTooltip(INSERT_BUTTON_PARAM);

                        echoModule->updateFaderButtonTooltip();

                        // Automatically add an EchoOut expander when we first insert Echo.
                        // But we have to wait more than one step call, because otherwise
                        // it screws up the undo/redo history stack.

                        if (OneShotCountdown(creationCountdown))
                        {
                            if (!isEchoReceiverOnRight() && !APP->history->canRedo())
                                AddExpander(modelSapphireEchoOut, this, ExpanderDirection::Right, false);
                        }
                    }
                }

                void appendContextMenu(Menu* menu) override
                {
                    LoopWidget::appendContextMenu(menu);
                    if (echoModule)
                    {
                        menu->addChild(new MenuSeparator);

                        menu->addChild(createMenuItem(
                            "Initialize Echo expander chain",
                            "",
                            [=]{ initializeExpanderChain(); }
                        ));

                        menu->addChild(CreateChangeEnumMenuItem(
                            "Signal routing",
                            {
                                "Parallel",
                                "Serial"
                            },
                            "signal routing change",
                            echoModule->routingSmoother.targetValue
                        ));

                        menu->addChild(CreateChangeEnumMenuItem(
                            "Interpolator",
                            {
                                "Linear (uses less CPU)",
                                "Sinc (cleaner audio)"
                            },
                            "change interpolator",
                            echoModule->interpolatorKind
                        ));

                        menu->addChild(new DurationSlider(echoModule->silentTimeQuantity));
                        menu->addChild(new DurationSlider(echoModule->rampTimeQuantity));

                        menu->addChild(createMenuItem(
                            "Toggle all clock sync",
                            "",
                            [=]{ toggleAllClockSync(); }
                        ));

                        menu->addChild(createMenuItem(
                            "Toggle polyphonic/mono on all envelope followers",
                            "",
                            [=]{ toggleAllPolyphonicEnvelope(); }
                        ));

                        echoModule->freezeToggleGroup.addMenuItems(menu);

                        menu->addChild(new SapphireSlider(
                            echoModule->tapeSlewQuantity,
                            "change tape speed limit"
                        ));
                    }
                }

                void initializeExpanderChain()
                {
                    if (echoModule)
                    {
                        // We need to create a history item for the undo/redo stack.
                        // This item has to remember the json-serialized form of each module
                        // before we reset it. We do not need to remember the reset state, because
                        // we can always reset again!

                        std::vector<InitChainNode> list;
                        list.push_back(InitChainNode(echoModule));
                        APP->engine->resetModule(echoModule);

                        Module* module = echoModule->rightExpander.module;
                        while (IsEchoReceiver(module))
                        {
                            list.push_back(InitChainNode(module));
                            APP->engine->resetModule(module);
                            module = module->rightExpander.module;
                        }

                        APP->history->push(new InitChainAction(list));
                    }
                }

                void visitTaps(std::function<void(LoopModule* lmod)> visit)
                {
                    if (echoModule)
                    {
                        visit(echoModule);
                        for (Module* m = echoModule->rightExpander.module; IsEchoTap(m); m = m->rightExpander.module)
                            if (auto lmod = dynamic_cast<LoopModule*>(m))
                                visit(lmod);
                    }
                }

                void visitTaps(std::function<void(const LoopModule* lmod)> visit) const
                {
                    if (echoModule)
                    {
                        visit(echoModule);
                        for (const Module* m = echoModule->rightExpander.module; IsEchoTap(m); m = m->rightExpander.module)
                            if (auto lmod = dynamic_cast<const LoopModule*>(m))
                                visit(lmod);
                    }
                }

                int tallyTaps(std::function<bool(const LoopModule*)> predicate) const
                {
                    int count = 0;
                    visitTaps([predicate, &count](const LoopModule* lmod)
                    {
                        if (lmod && predicate(lmod))
                            ++count;
                    });
                    return count;
                }

                void toggleAllPolyphonicEnvelope()
                {
                    if (!echoModule)
                        return;

                    const int countPoly = tallyTaps(
                        [](const LoopModule *lmod)
                        {
                            return lmod->envelopeFollower.polyphonicOutput;
                        }
                    );

                    const int countMono = tallyTaps(
                        [](const LoopModule *lmod)
                        {
                            return !lmod->envelopeFollower.polyphonicOutput;
                        }
                    );

                    auto action = new ToggleAllPolyphonicEnvelopeAction(
                        echoModule->id,
                        countPoly < countMono
                    );

                    visitTaps(
                        [=](const LoopModule *lmod)
                        {
                            action->stateList.push_back(PolyEnvelopeState(lmod->id, lmod->envelopeFollower.polyphonicOutput));
                        }
                    );

                    InvokeAction(action);
                }

                void toggleAllClockSync()
                {
                    const int totalCount = tallyTaps(
                        [](const LoopModule *lmod)
                        {
                            return true;
                        }
                    );

                    const int clockCount = tallyTaps(
                        [](const LoopModule *lmod)
                        {
                            return lmod->timeKnobInfo.timeMode == TimeMode::ClockSync;
                        }
                    );

                    auto action = new ToggleAllClockSyncAction(
                        (2*clockCount > totalCount) ?
                        TimeMode::Seconds :
                        TimeMode::ClockSync
                    );

                    visitTaps([=](const LoopModule *lmod)
                    {
                        action->stateList.push_back(ClockSyncState(lmod->id, lmod->timeKnobInfo.timeMode));
                    });

                    InvokeAction(action);
                }
            };
        }

        void ClockButton::action()
        {
            if (echoWidget)
                echoWidget->toggleAllClockSync();
        }

        void InitChainButton::action()
        {
            if (echoWidget)
                echoWidget->initializeExpanderChain();
        }

        void InitTapButton::action()
        {
            if (loopWidget)
                loopWidget->resetTapAction();
        }

        void ToggleAllPolyphonicEnvelopeAction::undo()
        {
            for (const PolyEnvelopeState& s : stateList)
                if (LoopModule* lmod = FindSapphireModule<LoopModule>(s.moduleId))
                    lmod->envelopeFollower.polyphonicOutput = s.state;
        }

        void ToggleAllPolyphonicEnvelopeAction::redo()
        {
            auto echoWidget = FindSapphireWidget<Echo::EchoWidget>(moduleId);
            if (echoWidget)
            {
                echoWidget->visitTaps(
                    [=](LoopModule* lmod)
                    {
                        lmod->envelopeFollower.polyphonicOutput = newState;
                    }
                );
            }
        }

        namespace EchoTap
        {
            enum ParamId
            {
                INSERT_BUTTON_PARAM,
                TIME_PARAM,
                TIME_ATTEN,
                PAN_PARAM,
                PAN_ATTEN,
                SEND_RETURN_BUTTON_PARAM,
                REMOVE_BUTTON_PARAM,
                LEVEL_PARAM,
                LEVEL_ATTEN,
                REVERSE_BUTTON_PARAM,
                ENV_GAIN_PARAM,
                INIT_CHAIN_BUTTON_PARAM,
                INIT_TAP_BUTTON_PARAM,
                MUTE_BUTTON_PARAM,
                SOLO_BUTTON_PARAM,
                PARAMS_LEN
            };

            enum InputId
            {
                TIME_CV_INPUT,
                PAN_CV_INPUT,
                _OBSOLETE_INPUT,
                LEVEL_CV_INPUT,
                RETURN_LEFT_INPUT,
                RETURN_RIGHT_INPUT,
                REVERSE_INPUT,
                INPUTS_LEN
            };

            enum OutputId
            {
                SEND_LEFT_OUTPUT,
                SEND_RIGHT_OUTPUT,
                ENV_OUTPUT,
                OUTPUTS_LEN
            };

            enum LightId
            {
                REVERSE_BUTTON_LIGHT,
                LIGHTS_LEN
            };

            struct EchoTapModule : LoopModule
            {
                EchoTapModule()
                    : LoopModule(PARAMS_LEN, OUTPUTS_LEN)
                {
                    config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
                    defineControls();
                    configStereoOutputs(SEND_LEFT_OUTPUT, SEND_RIGHT_OUTPUT, "send");
                    configStereoInputs(RETURN_LEFT_INPUT, RETURN_RIGHT_INPUT, "return");
                    configOutput(ENV_OUTPUT, "Envelope follower");
                    configButton(INSERT_BUTTON_PARAM);
                    configButton(REMOVE_BUTTON_PARAM, "Remove tap");
                    configButton(SEND_RETURN_BUTTON_PARAM);     // tooltip changed dynamically
                    configTimeControls(TIME_PARAM, TIME_ATTEN, TIME_CV_INPUT);
                    configPanControls(PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT);
                    configGainControls(LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT);
                    reverseToggleGroup.config(this, "Reverse/flip", "reverseToggleGroup", REVERSE_INPUT, REVERSE_BUTTON_PARAM, REVERSE_BUTTON_LIGHT, "Reverse", "Reverse gate");
                    configParam(ENV_GAIN_PARAM, 0, 2, 1, "Envelope follower gain", " dB", -10, 20*4);
                    configButton(INIT_CHAIN_BUTTON_PARAM, "Initialize entire chain");
                    configButton(INIT_TAP_BUTTON_PARAM, "Initialize this tap only");
                    configButton(MUTE_BUTTON_PARAM);    // tooltip changed dynamically
                    configButton(SOLO_BUTTON_PARAM);    // tooltip changed dynamically
                    EchoTapModule_initialize();
                    controlsAreReady = true;
                }

                void EchoTapModule_initialize()
                {
                    params.at(REVERSE_BUTTON_PARAM).setValue(0);
                }

                void initialize() override
                {
                    LoopModule::initialize();
                    EchoTapModule_initialize();
                }

                void defineControls()
                {
                    controls.delayTime = ControlGroupIds(TIME_PARAM, TIME_ATTEN, TIME_CV_INPUT);
                    controls.gain = ControlGroupIds(LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT);
                    controls.pan = ControlGroupIds(PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT);
                    controls.sendLeftOutputId   = SEND_LEFT_OUTPUT;
                    controls.sendRightOutputId  = SEND_RIGHT_OUTPUT;
                    controls.returnLeftInputId  = RETURN_LEFT_INPUT;
                    controls.returnRightInputId = RETURN_RIGHT_INPUT;
                    controls.revFlipButtonId = REVERSE_BUTTON_PARAM;
                    controls.revFlipInputId = REVERSE_INPUT;
                    controls.sendReturnButtonId = SEND_RETURN_BUTTON_PARAM;
                    controls.muteButtonId = MUTE_BUTTON_PARAM;
                    controls.soloButtonId = SOLO_BUTTON_PARAM;
                }

                void copyParamFrom(Echo::EchoModule* echoModule, EchoTap::ParamId targetId, Echo::ParamId sourceId)
                {
                    float x = echoModule->params.at(sourceId).getValue();
                    params.at(targetId).setValue(x);
                }

                void tryCopySettingsFrom(SapphireModule* other) override
                {
                    if (auto emod = dynamic_cast<Echo::EchoModule*>(other))
                    {
                        timeKnobInfo = emod->timeKnobInfo;
                        envelopeFollower.copyFrom(emod->envelopeFollower);
                        flip = emod->flip;
                        clockSignalFormat = emod->clockSignalFormat;
                        reverseToggleGroup.mode = emod->reverseToggleGroup.mode;
                        copyParamFrom(emod, TIME_PARAM, Echo::TIME_PARAM);
                        copyParamFrom(emod, TIME_ATTEN, Echo::TIME_ATTEN);
                        copyParamFrom(emod, PAN_PARAM, Echo::PAN_PARAM);
                        copyParamFrom(emod, PAN_ATTEN, Echo::PAN_ATTEN);
                        copyParamFrom(emod, SEND_RETURN_BUTTON_PARAM, Echo::SEND_RETURN_BUTTON_PARAM);
                        copyParamFrom(emod, LEVEL_PARAM, Echo::LEVEL_PARAM);
                        copyParamFrom(emod, LEVEL_ATTEN, Echo::LEVEL_ATTEN);
                        copyParamFrom(emod, REVERSE_BUTTON_PARAM, Echo::REVERSE_BUTTON_PARAM);
                        copyParamFrom(emod, ENV_GAIN_PARAM, Echo::ENV_GAIN_PARAM);
                        copyParamFrom(emod, MUTE_BUTTON_PARAM, Echo::MUTE_BUTTON_PARAM);
                        copyParamFrom(emod, SOLO_BUTTON_PARAM, Echo::SOLO_BUTTON_PARAM);
                    }
                }

                void silentLevelHook() override
                {
                    params.at(LEVEL_PARAM).setValue(0);
                }

                void process(const ProcessArgs& args) override
                {
                    const Message inMessage = receiveMessageOrDefault();
                    const BackwardMessage inBackMessage = receiveBackwardMessageOrDefault();

                    // Copy input to output by default, then patch whatever is different.
                    Message outMessage = inMessage;
                    timeKnobInfo.isMusicalInterval = inMessage.musicalInterval;
                    chainIndex = inMessage.chainIndex;
                    timeKnobInfo.isClockConnected = inMessage.isClockConnected;
                    includeNeonModeMenuItem = !inMessage.valid;
                    clockSignalFormat = inMessage.clockSignalFormat;

                    if (inMessage.valid)
                        neonMode = inMessage.neonMode;

                    updateReverseState(REVERSE_INPUT, REVERSE_BUTTON_PARAM, REVERSE_BUTTON_LIGHT, args.sampleRate);

                    if (inMessage.clear)
                        clearSmoother.begin();

                    outMessage.chainIndex = (chainIndex < 0) ? -1 : (1 + chainIndex);

                    const Frame& tapInputAudio =
                        (inMessage.inputRouting == TapInputRouting::Parallel) ?
                        inMessage.originalAudio :
                        inMessage.chainAudio;

                    TapeLoopResult result = updateTapeLoops(tapInputAudio, args.sampleRate, outMessage, inBackMessage);
                    result.globalAudioOutput *= updateMuteState(args.sampleRate, MUTE_BUTTON_PARAM);
                    outMessage.chainAudio = result.chainAudioOutput;
                    outMessage.summedAudio += result.globalAudioOutput;
                    outMessage.soloCount += updateSolo(outMessage.soloAudio, result.globalAudioOutput, SOLO_BUTTON_PARAM, args.sampleRate);
                    outMessage.clockVoltage = result.clockVoltage;
                    updateEnvelope(ENV_OUTPUT, ENV_GAIN_PARAM, args.sampleRate, result.envelopeAudio.nchannels, result.envelopeAudio.sample);
                    sendMessage(outMessage);

                    BackwardMessage outBackMessage;
                    if (inBackMessage.valid)
                    {
                        // We received a backward message from the right, so just copy it.
                        outBackMessage = inBackMessage;
                    }
                    else
                    {
                        // I am the final EchoTap module, the ultimate source of truth!
                        outBackMessage.loopAudio = result.chainAudioOutput;
                        outBackMessage.soloCount = outMessage.soloCount;
                    }
                    totalSoloCount = outBackMessage.soloCount;
                    sendBackwardMessage(outBackMessage);
                }
            };


            struct EchoTapWidget : LoopWidget
            {
                EchoTapModule* echoTapModule{};

                explicit EchoTapWidget(EchoTapModule* module)
                    : LoopWidget(
                        "echotap",
                        module,
                        asset::plugin(pluginInstance, "res/echotap.svg"),
                        asset::plugin(pluginInstance, "res/echotap_rev.svg"),
                        asset::plugin(pluginInstance, "res/echotap_rev_sel.svg"),
                        asset::plugin(pluginInstance, "res/echotap_flp.svg"),
                        asset::plugin(pluginInstance, "res/echotap_flp_sel.svg")
                    )
                    , echoTapModule(module)
                {
                    setModule(module);
                    addExpanderInsertButton(INSERT_BUTTON_PARAM);
                    addExpanderRemoveButton(REMOVE_BUTTON_PARAM);
                    addSendReturnButton(SEND_RETURN_BUTTON_PARAM);
                    addStereoOutputPorts(SEND_LEFT_OUTPUT, SEND_RIGHT_OUTPUT, "send");
                    addStereoInputPorts(RETURN_LEFT_INPUT, RETURN_RIGHT_INPUT, "return");
                    addTimeControlGroup(TIME_PARAM, TIME_ATTEN, TIME_CV_INPUT);
                    addReverseToggleGroup(REVERSE_INPUT, REVERSE_BUTTON_PARAM, REVERSE_BUTTON_LIGHT);
                    addSapphireFlatControlGroup("pan", PAN_PARAM, PAN_ATTEN, PAN_CV_INPUT);
                    addSapphireFlatControlGroup("gain", LEVEL_PARAM, LEVEL_ATTEN, LEVEL_CV_INPUT);
                    addEnvelopeOutput(ENV_OUTPUT);
                    addSmallKnob(ENV_GAIN_PARAM, "env_gain_knob");
                    addInitTapButton(INIT_TAP_BUTTON_PARAM);
                    addMuteSoloButtons(MUTE_BUTTON_PARAM, SOLO_BUTTON_PARAM);
                }

                bool isConnectedOnLeft() const override
                {
                    return module && IsEchoSender(module->leftExpander.module);
                }

                void resetTapAction() override
                {
                    resetAction();
                }

                void step() override
                {
                    LoopWidget::step();

                    if (echoTapModule)
                        echoTapModule->updateInsertButtonTooltip(INSERT_BUTTON_PARAM);
                }
            };
        }

        namespace EchoOut
        {
            enum ParamId
            {
                GLOBAL_MIX_PARAM,
                GLOBAL_MIX_ATTEN,
                GLOBAL_LEVEL_PARAM,
                GLOBAL_LEVEL_ATTEN,
                PARAMS_LEN
            };

            enum InputId
            {
                GLOBAL_MIX_CV_INPUT,
                GLOBAL_LEVEL_CV_INPUT,
                INPUTS_LEN
            };

            enum OutputId
            {
                AUDIO_LEFT_OUTPUT,
                AUDIO_RIGHT_OUTPUT,
                OUTPUTS_LEN
            };

            enum LightId
            {
                LIGHTS_LEN
            };

            struct EchoOutModule : MultiTapModule
            {
                PortLabelMode outputLabels = PortLabelMode::Stereo;
                Crossfader firstSoloFader;      // crossfades the transition between muting everyone else or not

                EchoOutModule()
                    : MultiTapModule(PARAMS_LEN, OUTPUTS_LEN)
                {
                    config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
                    configOutput(AUDIO_LEFT_OUTPUT, "Left audio");
                    configOutput(AUDIO_RIGHT_OUTPUT, "Right audio");
                    configControlGroup("Output mix", GLOBAL_MIX_PARAM, GLOBAL_MIX_ATTEN, GLOBAL_MIX_CV_INPUT, 0, 1, 0.5, "%", 0, 100);
                    configControlGroup("Output level", GLOBAL_LEVEL_PARAM, GLOBAL_LEVEL_ATTEN, GLOBAL_LEVEL_CV_INPUT, 0, 2, 1, " dB", -10, 20*3);
                    EchoOutModule_initialize();
                }

                void EchoOutModule_initialize()
                {
                    firstSoloFader.snapToFront();
                }

                void initialize() override
                {
                    MultiTapModule::initialize();
                    EchoOutModule_initialize();
                }

                void process(const ProcessArgs& args) override
                {
                    const Message message = receiveMessageOrDefault();
                    chainIndex = message.chainIndex;

                    includeNeonModeMenuItem = !message.valid;
                    if (message.valid)
                        neonMode = message.neonMode;

                    Frame audio;
                    audio.nchannels = VcvSafeChannelCount(
                        std::max(
                            message.chainAudio.nchannels,
                            message.originalAudio.nchannels
                        )
                    );

                    firstSoloFader.setTarget(message.soloCount > 0);
                    float solo = firstSoloFader.process(args.sampleRate, 0, 1);

                    constexpr float gainSensitivity = 1.0 / 5.0;    // one knob unit per 5V change in CV
                    constexpr float mixSensitivity  = 0.5 / 5.0;    // half a knob unit per 5V change in CV
                    float cvLevel = 0;
                    float cvMix = 0;
                    for (int c = 0; c < audio.nchannels; ++c)
                    {
                        nextChannelInputVoltage(cvLevel, GLOBAL_LEVEL_CV_INPUT, c);
                        float gain = Cube(cvGetVoltPerOctave(GLOBAL_LEVEL_PARAM, GLOBAL_LEVEL_ATTEN, cvLevel * gainSensitivity, 0, 2));

                        nextChannelInputVoltage(cvMix, GLOBAL_MIX_CV_INPUT, c);
                        float mix = cvGetVoltPerOctave(GLOBAL_MIX_PARAM, GLOBAL_MIX_ATTEN, cvMix * mixSensitivity, 0, 1);

                        float wetSample = LinearMix(
                            solo,
                            message.summedAudio.sample[c],
                            message.soloAudio.sample[c]
                        );

                        audio.sample[c] = gain * LinearMix(
                            mix,
                            message.originalAudio.sample[c],
                            wetSample
                        );
                    }

                    Output& audioLeftOutput  = outputs.at(AUDIO_LEFT_OUTPUT);
                    Output& audioRightOutput = outputs.at(AUDIO_RIGHT_OUTPUT);
                    if (!message.polyphonic && audio.nchannels == 2)
                    {
                        outputLabels = PortLabelMode::Stereo;

                        audioLeftOutput.setChannels(1);
                        audioLeftOutput.setVoltage(audio.sample[0], 0);

                        audioRightOutput.setChannels(1);
                        audioRightOutput.setVoltage(audio.sample[1], 0);
                    }
                    else
                    {
                        // Polyphonic output to the L port only.

                        outputLabels = static_cast<PortLabelMode>(audio.nchannels);

                        audioLeftOutput.setChannels(audio.nchannels);
                        for (int c = 0; c < audio.nchannels; ++c)
                            audioLeftOutput.setVoltage(audio.sample[c], c);

                        audioRightOutput.setChannels(1);
                        audioRightOutput.setVoltage(0, 0);
                    }
                }
            };

            struct EchoOutWidget : MultiTapWidget
            {
                EchoOutModule* echoOutModule{};

                explicit EchoOutWidget(EchoOutModule* module)
                    : MultiTapWidget("echoout", asset::plugin(pluginInstance, "res/echoout.svg"))
                    , echoOutModule(module)
                {
                    setModule(module);
                    addSapphireOutput(AUDIO_LEFT_OUTPUT, "audio_left_output");
                    addSapphireOutput(AUDIO_RIGHT_OUTPUT, "audio_right_output");
                    addSapphireControlGroup("global_mix", GLOBAL_MIX_PARAM, GLOBAL_MIX_ATTEN, GLOBAL_MIX_CV_INPUT);
                    addSapphireControlGroup("global_level", GLOBAL_LEVEL_PARAM, GLOBAL_LEVEL_ATTEN, GLOBAL_LEVEL_CV_INPUT);
                }

                bool isConnectedOnLeft() const
                {
                    return module && IsEchoSender(module->leftExpander.module);
                }

                void step() override
                {
                    MultiTapWidget::step();
                    if (echoOutModule)
                        echoOutModule->hideLeftBorder = isConnectedOnLeft();
                }

                void draw(const DrawArgs& args) override
                {
                    MultiTapWidget::draw(args);
                    PortLabelMode label = echoOutModule ? echoOutModule->outputLabels : PortLabelMode::Stereo;
                    ComponentLocation L = FindComponent(modcode, "output_label_left");
                    ComponentLocation R = FindComponent(modcode, "output_label_right");
                    drawAudioPortLabels(args.vg, label, L.cx, L.cy, R.cx, R.cy);
                }
            };
        }
    }
}


Model* modelSapphireEcho = createSapphireModel<Sapphire::MultiTap::Echo::EchoModule, Sapphire::MultiTap::Echo::EchoWidget>(
    "Echo",
    Sapphire::ExpanderRole::None
);

Model* modelSapphireEchoTap = createSapphireModel<Sapphire::MultiTap::EchoTap::EchoTapModule, Sapphire::MultiTap::EchoTap::EchoTapWidget>(
    "EchoTap",
    Sapphire::ExpanderRole::None
);

Model* modelSapphireEchoOut = createSapphireModel<Sapphire::MultiTap::EchoOut::EchoOutModule, Sapphire::MultiTap::EchoOut::EchoOutWidget>(
    "EchoOut",
    Sapphire::ExpanderRole::None
);
