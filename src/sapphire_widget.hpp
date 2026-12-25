/*
    sapphire_widget.hpp  -  Don Cross <cosinekitty@gmail.com>
    https://github.com/cosinekitty/sapphire
*/

#pragma once
#include <array>
#include <type_traits>
#include "plugin.hpp"
#include "sapphire_panel.hpp"
#include "sapphire_attenuverter_context.hpp"

namespace Sapphire
{
    constexpr float HP_MM = 5.08;
    constexpr float PANEL_HEIGHT_MM = 128.5;

    constexpr float DX_REMOVE_GAP = 0.3;    // fractional pixels to eliminate hairline gaps between adjacent expander modules

    inline int hpDistance(float mm)
    {
        return static_cast<int>(std::round(mm / HP_MM));
    }

    inline int railDistance(float mm)
    {
        return static_cast<int>(std::round(mm / PANEL_HEIGHT_MM));
    }

    constexpr float px2mm(float px)
    {
        constexpr float factor = 25.4 / 75;
        return px * factor;
    }

    inline Vec mm_to_px(const ComponentLocation& loc)
    {
        return Vec(mm2px(loc.cx), mm2px(loc.cy));
    }

    template <typename value_t>
    inline bool OneShotCountdown(value_t& counter)
    {
        static_assert(std::is_integral_v<value_t>);
        return (counter > 0) && (--counter == 0);
    }


    inline bool IsShiftKeyPressed()
    {
        return
            glfwGetKey(APP->window->win, GLFW_KEY_LEFT_SHIFT ) == GLFW_PRESS ||
            glfwGetKey(APP->window->win, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    }


    inline bool IsControlKeyPressed()
    {
        return
            glfwGetKey(APP->window->win, GLFW_KEY_LEFT_CONTROL ) == GLFW_PRESS ||
            glfwGetKey(APP->window->win, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;
    }


    struct BoolToggleAction : history::Action
    {
        bool& flag;

        explicit BoolToggleAction(bool& _flag, const std::string& toggledThing)
            : flag(_flag)
        {
            name = "toggle " + toggledThing;
        }

        void toggle()
        {
            flag = !flag;
        }

        void undo() override
        {
            toggle();
        }

        void redo() override
        {
            toggle();
        }

        static MenuItem* CreateMenuItem(
            bool& flag,
            const std::string& menuItemText,
            const std::string& toggledThing
        );

        static void AddMenuItem(
            Menu* menu,
            bool& flag,
            const std::string& menuItemText,
            const std::string& toggledThing)
        {
            if (menu)
                menu->addChild(CreateMenuItem(flag, menuItemText, toggledThing));
        }
    };


    template <typename base_knob_t>
    struct OutputLimiterKnob : base_knob_t, RemovalSubscriber
    {
        SapphireModule* sapphireModule{};
        WarningLightWidget* warningLight{};

        void appendContextMenu(Menu* menu) override
        {
            base_knob_t::appendContextMenu(menu);
            if (sapphireModule)
                sapphireModule->addLimiterMenuItems(menu);
        }

        void disconnect() override
        {
            sapphireModule = nullptr;
            warningLight = nullptr;
        }

        void onRemove(const Widget::RemoveEvent& e) override
        {
            if (sapphireModule)
                sapphireModule->unsubscribe(this);

            base_knob_t::onRemove(e);
        }
    };


    using OutputLimiterLargeKnob = OutputLimiterKnob<RoundLargeBlackKnob>;
    using OutputLimiterSmallKnob = OutputLimiterKnob<RoundSmallBlackKnob>;

    constexpr float DX_SATELLITE_A = -4.0;
    constexpr float DY_SATELLITE_A = -2.5;
    constexpr float DX_SATELLITE_B = +4.75;
    constexpr float DY_SATELLITE_B = -3.0;

    struct ChaosModulationInfo
    {
        bool isActive{};
        bool isVisible{};
        unsigned nchannels{};
        chaos_item_array_t chaosArray;

        bool shouldRender() const
        {
            return isVisible && (nchannels > 0) && (nchannels <= CHAOS_MAX_CHANNELS);
        }
    };


    struct SapphireAttenuverterKnob : Trimpot
    {
        Vec satelliteDelta{};
        SapphireAttenuverterContext* context{};

        void appendContextMenu(Menu* menu) override;

        bool isLowSensitive() const
        {
            return context && context->persist.lowSensitivityMode;
        }

        void setLowSensitive(bool lowSensitivityMode)
        {
            if (context)
                context->persist.lowSensitivityMode = lowSensitivityMode;
        }

        bool isUnipolarMode() const
        {
            return context && context->persist.unipolar;
        }

        void setUnipolarMode(bool unipolar)
        {
            if (context)
                context->persist.unipolar = unipolar;
        }

        ChaosModulationInfo getChaosModulationInfo();

        void drawLayer(const DrawArgs& args, int layer) override;

    protected:

        float xSatellite() const
        {
            return box.size.x/2 + satelliteDelta.x;
        }

        float ySatellite() const
        {
            return box.size.y/2 + satelliteDelta.y;
        }
    };


    struct SnapVoctAction : history::Action
    {
        Param* atten{};
        SapphireAttenuverterKnob* knob{};
        const bool prevLowSensitive;
        const bool prevUnipolar;
        const float prevAttenValue;
        const float voctSetting;

        explicit SnapVoctAction(Param* _atten, SapphireAttenuverterKnob* _knob, const float _voctSetting)
            : atten(_atten)
            , knob(_knob)
            , prevLowSensitive(_knob && _knob->isLowSensitive())
            , prevUnipolar(_knob && _knob->isUnipolarMode())
            , prevAttenValue(_atten ? _atten->getValue() : 0.0f)
            , voctSetting(_voctSetting)
        {
            name = "configure attenuverter for V/OCT";
        }

        void undo() override
        {
            if (atten && knob)
            {
                atten->setValue(prevAttenValue);
                knob->setUnipolarMode(prevUnipolar);
                knob->setLowSensitive(prevLowSensitive);
            }
        }

        void redo() override
        {
            if (atten && knob)
            {
                // Disable low sensitivity if set, in order to get the correct percentage.
                knob->setLowSensitive(false);
                knob->setUnipolarMode(false);
                atten->setValue(voctSetting);
            }
        }
    };


    struct SnapVoctAttenuverterKnob : SapphireAttenuverterKnob
    {
        Param* atten = nullptr;
        float voctSetting = 1;

        void drawLayer(const DrawArgs& args, int layer) override;

        void appendContextMenu(Menu* menu) override
        {
            SapphireAttenuverterKnob::appendContextMenu(menu);
            if (atten)
            {
                menu->addChild(createMenuItem(
                    "Configure for V/OCT",
                    "",
                    [=]()
                    {
                        InvokeAction(new SnapVoctAction(atten, this, voctSetting));
                    }
                ));
            }
        }

        bool isVoct() const
        {
            return
                context &&
                !context->persist.unipolar &&
                !context->persist.lowSensitivityMode &&
                atten &&
                atten->value == voctSetting;
        }
    };


    struct SapphireChannelDisplay : Widget
    {
        SapphireModule* module = nullptr;
        std::string fontPath = asset::system("res/fonts/DSEG7ClassicMini-BoldItalic.ttf");
        std::string text;
        float fontSize = 16;
        NVGcolor fgColor = SCHEME_ORANGE;
        Vec textPos{22, 20};

        void prepareFont(const DrawArgs& args)
        {
            std::shared_ptr<Font> font = APP->window->loadFont(fontPath);
            if (!font)
                return;
            nvgFontFaceId(args.vg, font->handle);
            nvgFontSize(args.vg, fontSize);
            nvgTextLetterSpacing(args.vg, 0.0);
            nvgTextAlign(args.vg, NVG_ALIGN_RIGHT);
        }

        void draw(const DrawArgs& args) override
        {
            nvgBeginPath(args.vg);
            nvgRoundedRect(args.vg, 0, 0, box.size.x, box.size.y, 2);
            nvgFillColor(args.vg, nvgRGB(0x19, 0x19, 0x19));
            nvgFill(args.vg);
        }

        void drawLayer(const DrawArgs& args, int layer) override
        {
            if (layer == 1)
            {
                prepareFont(args);
                nvgFillColor(args.vg, fgColor);
                nvgText(args.vg, textPos.x, textPos.y, text.c_str(), nullptr);
            }
            Widget::drawLayer(args, layer);
        }

        void step() override
        {
            int channels = module ? module->currentChannelCount : 0;

            // The channel count display can actually show any number from 0..19,
            // even though we generally don't need numbers bigger than 16.
            if (channels >= 0 && channels <= 19)
                text = string::f("%d", channels);
            else
                text = "";
        }
    };


    using caption_button_base_t = VCVLightBezel<GrayModuleLightWidget>;
    struct SapphireCaptionButton : caption_button_base_t
    {
        std::string fontPath = asset::system("res/fonts/DejaVuSans.ttf");
        char caption[2]{};
        float dxText =  8.0;
        float dyText = 10.0;
        bool baseColorInitialized = false;

        void drawLayer(const DrawArgs& args, int layer) override
        {
            caption_button_base_t::drawLayer(args, layer);

            if (layer == 1)
            {
                if (caption[0])
                {
                    initBaseColor(SCHEME_WHITE);

                    std::shared_ptr<Font> font = APP->window->loadFont(fontPath);
                    if (font)
                    {
                        nvgFontSize(args.vg, 15);
                        nvgFontFaceId(args.vg, font->handle);
                        nvgFillColor(args.vg, nvgRGBA(0, 0, 0, 0xff));
                        float tx = (box.size.x - dxText) / 2;
                        float ty = (box.size.y + dyText) / 2;
                        nvgText(args.vg, tx, ty, caption, caption+1);
                    }
                }
            }
        }

        void setCaption(char c)
        {
            caption[0] = c;
        }

        void initBaseColor(NVGcolor color)
        {
            if (!baseColorInitialized)
            {
                baseColorInitialized = true;
                light->addBaseColor(color);
            }
        }
    };


    struct SapphireCaptionKnob : RoundLargeBlackKnob
    {
        std::string fontPath = asset::system("res/fonts/DejaVuSans.ttf");
        float dyText = 9.0;

        static float dxText(char c)
        {
            // I tried to use nvgTextBounds() to measure the dimenions of the rendered letters,
            // but I could never get results that looked good. So I have manually calibrated
            // the alignment by trial and error to look acceptable.
            switch (c)
            {
            case 'B':   return 8.4;
            case 'C':   return 9.0;
            case 'F':   return 8.3;
            default:    return 8.5;
            }
        }

        virtual char getCaption() const = 0;

        void drawLayer(const DrawArgs& args, int layer) override
        {
            RoundLargeBlackKnob::drawLayer(args, layer);
            if (layer == 1)
            {
                char caption[2];
                caption[0] = getCaption();
                caption[1] = '\0';
                if (caption[0])
                {
                    std::shared_ptr<Font> font = APP->window->loadFont(fontPath);
                    if (font)
                    {
                        nvgBeginPath(args.vg);
                        nvgStrokeColor(args.vg, SCHEME_BLACK);
                        nvgFillColor(args.vg, nvgRGBA(0x17, 0x17, 0x70, 0xc0));
                        const float dotRadius = 7.0;
                        nvgCircle(args.vg, box.size.x / 2, box.size.y / 2, dotRadius);
                        nvgFill(args.vg);

                        nvgFontSize(args.vg, 15);
                        nvgFontFaceId(args.vg, font->handle);
                        nvgFillColor(args.vg, SCHEME_ORANGE);
                        float tx = (box.size.x - dxText(caption[0])) / 2;
                        float ty = (box.size.y + dyText) / 2;
                        nvgText(args.vg, tx, ty, caption, caption+1);
                    }
                }
            }
        }
    };


    using tiny_button_base_t = app::SvgSwitch;

    struct SapphireTinyButton : tiny_button_base_t
    {
        bool chainButtonClicks = true;

        virtual void action() {}
        virtual void restartChrono() {}

        void onButton(const ButtonEvent& e) override
        {
            if (module && e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS)
            {
                action();
                restartChrono();
            }

            if (chainButtonClicks)
                tiny_button_base_t::onButton(e);
        }
    };


    struct SapphireTinyToggleButton : SapphireTinyButton
    {
        explicit SapphireTinyToggleButton()
        {
            momentary = false;
        }
    };


    inline void addTinyButtonFrames(tiny_button_base_t* button, const std::string& name)
    {
        if (button)
        {
            button->addFrame(Svg::load(asset::plugin(pluginInstance, "res/" + name + "_button_0.svg")));
            button->addFrame(Svg::load(asset::plugin(pluginInstance, "res/" + name + "_button_1.svg")));
        }
    }


    struct SapphireTinyActionButton : SapphireTinyButton
    {
        float blinkTimeSeconds = 0.02;
        Stopwatch stopwatch;

        explicit SapphireTinyActionButton()
        {
            momentary = true;
        }

        void step() override
        {
            SapphireTinyButton::step();

            if (stopwatch.elapsedSeconds() >= blinkTimeSeconds)
            {
                stopwatch.reset();
                if (ParamQuantity *quantity = getParamQuantity())
                    if (quantity->getValue() > 0)
                        quantity->setValue(0);
            }
        }

        void restartChrono() override
        {
            stopwatch.restart();
        }
    };


    struct SapphireStereoButton : SapphireTinyButton
    {
        const char *actionText{};
        SapphireModule* smod{};
        bool* flag{};

        explicit SapphireStereoButton(const char* name, const char *_actionText)
            : actionText(_actionText)
        {
            momentary = true;
            addTinyButtonFrames(this, name);
        }

        void step() override
        {
            if (smod && flag)
            {
                auto qty = getParamQuantity();
                qty->setValue(*flag ? 1.0f : 0.0f);
            }
            SapphireTinyButton::step();
        }

        void action() override
        {
            if (smod && flag)
                InvokeAction(new BoolToggleAction(*flag, actionText));
        }
    };


    struct StereoSplitterButton : SapphireStereoButton
    {
        explicit StereoSplitterButton()
            : SapphireStereoButton("green", "input stereo splitter")
            {}
    };


    struct StereoMergeButton : SapphireStereoButton
    {
        explicit StereoMergeButton()
            : SapphireStereoButton("yellow", "output stereo merge")
            {}
    };


    struct SplashState
    {
        bool active = false;
        Stopwatch stopwatch;
        double durationSeconds = 0;
        double emphasis = 0;
        int rgb[3]{};
        float x1 = 0;

        void begin(int red, int green, int blue, double _durationSeconds = 0.25, double _emphasis = 0.5)
        {
            rgb[0] = red;
            rgb[1] = green;
            rgb[2] = blue;
            stopwatch.restart();
            durationSeconds = std::clamp<double>(_durationSeconds, 0.01, 10.0);
            emphasis = std::clamp<double>(_emphasis, 0, 1);
            active = true;
        }

        void end()
        {
            stopwatch.reset();
            active = false;
        }

        double remainingTime()
        {
            if (!active)
                return 0;

            double seconds = stopwatch.elapsedSeconds();
            return std::max<double>(0, durationSeconds - seconds);
        }
    };


    inline SvgOverlay* MakeSapphirePanel(const std::string& panelSvgFileName)
    {
        return new SvgOverlay(window::Svg::load(panelSvgFileName));
    }


    struct SapphireTooltip : Tooltip
    {
        bool isPositionLocked = false;
        Vec lockedPos{};

        void step() override
        {
            Tooltip::step();
            if (isPositionLocked)
            {
                box.pos = lockedPos;
            }
            else
            {
                lockedPos = box.pos;
                isPositionLocked = true;
            }
        }
    };


    enum class PortLabelMode
    {
        Stereo = -2,
        Mono = -1,
        Poly = 0,       // add the number of channels: +1..16
    };


    struct VectorInsertButton : app::SvgSwitch
    {
        SapphireWidget* parentWidget{};
        Model* expanderModel{};
        ExpanderDirection direction{};

        explicit VectorInsertButton()
        {
            momentary = true;
        }

        void onButton(const event::Button& e) override;
    };


    inline void DrawCenteredText(NVGcontext* vg, float xCenter, float yCenter, const char *text)
    {
        float bounds[4]{};
        nvgTextBounds(vg, 0, 0, text, nullptr, bounds);
        // "L" => bounds=[0.000000, -14.353189, 9.333333, 3.646812]
        //                xmin       ymin       xmax      ymax
        float width = bounds[2] - bounds[0];
        float ascent = -bounds[1];
        nvgText(vg, xCenter - width/2, yCenter + ascent/2, text, nullptr);
    }


    inline void DrawCenteredText(
        NVGcontext* vg,
        const std::string& fontPath,
        float fontSize,
        NVGcolor textColor,
        float xCenter,
        float yCenter,
        const std::string& text)
    {
        if (auto font = APP->window->loadFont(fontPath))
        {
            nvgFontSize(vg, fontSize);
            nvgFontFaceId(vg, font->handle);
            nvgFillColor(vg, textColor);
            DrawCenteredText(vg, xCenter, yCenter, text.c_str());
        }
    }


    struct SapphireWidget : ModuleWidget
    {
        const std::string modcode;
        SplashState splash;

        SvgOverlay* outputStereoLabelLR{};
        SvgOverlay* outputStereoLabel2{};

        SvgOverlay* inputStereoLabelLR{};
        SvgOverlay* inputStereoLabelL2{};
        SvgOverlay* inputStereoLabelR2{};

        SvgOverlay* envLabel{};
        SvgOverlay* envSelLabel{};
        SvgOverlay* dckLabel{};
        SvgOverlay* dckSelLabel{};
        bool hilightEnvDuckButton{};
        SapphireTooltip* envDuckTooltip{};
        Vec envDuckLabelPos{};

        SvgOverlay* chaosRunningOverlay{};      // CHAOS box border and label while the chaos engine is running
        SvgOverlay* chaosStoppedOverlay{};      // the same artwork in a duller color, while it is stopped

        float xMuteLeft = 0;

        const std::string portLabelFontPath = asset::system("res/fonts/DejaVuSans.ttf");

        explicit SapphireWidget(const std::string& moduleCode, const std::string& panelSvgFileName)
            : modcode(moduleCode)
        {
            setPanel(MakeSapphirePanel(panelSvgFileName));
            envDuckLabelPos = mm_to_px(FindComponent(modcode, "label_env_duck"));
        }

        void onRemove(const RemoveEvent& e) override
        {
            destroyTooltip(envDuckTooltip);
            ModuleWidget::onRemove(e);
        }

        void onButton(const ButtonEvent& e) override
        {
            if (SapphireModule* smod = getSapphireModule())
            {
                if (e.button == GLFW_MOUSE_BUTTON_LEFT)
                {
                    if (e.action == GLFW_PRESS)
                    {
                        if (isInsideEnvDuckButton(e.pos))
                            smod->toggleEnvDuck();
                    }
                }
            }
            ModuleWidget::onButton(e);
        }

        void updateEnvDuckButton(bool state)
        {
            updateTooltip(hilightEnvDuckButton, state, envDuckTooltip, "Toggle envelope follow/duck");
        }

        void onHover(const HoverEvent& e) override
        {
            updateEnvDuckButton(isInsideEnvDuckButton(e.pos));
            ModuleWidget::onHover(e);
        }

        void onLeave(const LeaveEvent& e) override
        {
            updateEnvDuckButton(false);
            ModuleWidget::onLeave(e);
        }

        bool isNeonModeActive() const
        {
            const SapphireModule* sm = getSapphireModule();
            return sm && sm->neonMode;
        }

        static NVGcolor getNeonColor();
        static void ToggleAllNeonBorders();
        static void ToggleNeonBorder(const SapphireModule* smod);

        SvgOverlay* addEnvelopeLabel(const std::string& suffix, bool visible = false)
        {
            const std::string svgFileName = asset::plugin(
                pluginInstance,
                "res/" + modcode + "_" + suffix + ".svg"
            );
            return addLabelOverlay(svgFileName, visible);
        }

        bool isInsideEnvDuckButton(Vec pos) const;
        void addEnvelopeFollowerLabels();
        void updateEnvDuck();
        void appendContextMenu(Menu* menu) override;

        void position(Widget* widget, const std::string& label)
        {
            ComponentLocation loc = FindComponent(modcode, label);
            Vec vec = mm2px(Vec{loc.cx, loc.cy});
            widget->box.pos = vec.minus(widget->box.size.div(2));
        }

        void addSapphireParam(ParamWidget* param, const std::string& label)
        {
            addParam(param);
            position(param, label);
        }

        void addSapphireInput(PortWidget* input, const std::string& label)
        {
            addInput(input);
            position(input, label);
        }

        template <typename port_t = SapphirePort>
        port_t* addSapphireInput(int inputId, const std::string& label)
        {
            port_t* port = createInputCentered<port_t>(Vec{}, module, inputId);
            addSapphireInput(port, label);
            return port;
        }

        void addSapphireOutput(PortWidget* output, const std::string& label)
        {
            addOutput(output);
            position(output, label);
        }

        template <typename port_t = SapphirePort>
        port_t* addSapphireOutput(int outputId, const std::string& label)
        {
            port_t *port = createOutputCentered<port_t>(Vec{}, module, outputId);
            port->module = dynamic_cast<SapphireModule*>(module);
            addSapphireOutput(port, label);
            return port;
        }

        void addStereoInputPorts(int leftPortId, int rightPortId, const std::string& prefix)
        {
            addSapphireInput(leftPortId,  prefix + "_left_input");
            addSapphireInput(rightPortId, prefix + "_right_input");
        }

        void addStereoOutputPorts(int leftPortId, int rightPortId, const std::string& prefix)
        {
            addSapphireOutput(leftPortId,  prefix + "_left_output");
            addSapphireOutput(rightPortId, prefix + "_right_output");
        }

        template <typename knob_t = RoundLargeBlackKnob>
        knob_t *addKnob(int paramId, const std::string& label)
        {
            knob_t *knob = createParamCentered<knob_t>(Vec{}, module, paramId);
            addSapphireParam(knob, label);
            return knob;
        }

        template <typename knob_t = RoundSmallBlackKnob>
        knob_t *addSmallKnob(int paramId, const std::string& label)
        {
            knob_t *knob = createParamCentered<knob_t>(Vec{}, module, paramId);
            addSapphireParam(knob, label);
            return knob;
        }

        template <typename knob_t>      // knob_t = OutputLimiterLargeKnob, OutputLimiterSmallKnob
        void installWarningLight(knob_t* knob)
        {
            if (SapphireModule* smod = getSapphireModule())
            {
                knob->sapphireModule = smod;
                smod->subscribe(knob);

                // Superimpose a warning light on the output level knob.
                // We turn the warning light on when the limiter is distoring the output.
                auto w = new WarningLightWidget(smod);
                w->box.pos = Vec{};
                w->box.size = knob->box.size;

                knob->warningLight = w;
                knob->addChild(w);
            }
        }

        template <typename knob_t>      // knob_t = OutputLimiterLargeKnob, OutputLimiterSmallKnob
        knob_t *addOutputLimiterKnob(int paramId, const std::string& label)
        {
            knob_t* knob = createParamCentered<knob_t>(Vec{}, module, paramId);
            installWarningLight(knob);
            addSapphireParam(knob, label);
            return knob;
        }

        SapphirePort* addFlippableOutputPort(int outputId, const std::string& label, SapphireModule* module)
        {
            SapphirePort* port = addSapphireOutput(outputId, label);
            port->allowsVoltageFlip = true;
            port->module = module;
            port->outputId = outputId;
            return port;
        }

        SapphireChannelDisplay* addSapphireChannelDisplay(const std::string& label)
        {
            SapphireChannelDisplay* display = createWidget<SapphireChannelDisplay>(Vec{});
            display->box.size = mm2px(Vec(8.197, 8.197));
            display->module = getSapphireModule();
            position(display, label);
            addChild(display);
            return display;
        }

        SapphireModule* getSapphireModule()
        {
            if (module == nullptr)
                return nullptr;

            SapphireModule* sapphireModule = dynamic_cast<SapphireModule*>(module);

            // Crash immediately to assist debugging if the module exists but is not a Sapphire module.
            // This means I likely started coding a new module but forgot to make it derive from SapphireModule.
            if (sapphireModule == nullptr)
                throw std::logic_error("Invalid usage of a non-Sapphire module.");

            return sapphireModule;
        }

        const SapphireModule* getSapphireModule() const
        {
            return const_cast<const SapphireModule*>(const_cast<SapphireWidget*>(this)->getSapphireModule());
        }

        template <typename knob_t = SapphireAttenuverterKnob>
        knob_t *addSapphireAttenuverter(
            int attenId,
            int cvInputId,
            const std::string& label,
            float dxSatellite = DX_SATELLITE_A,
            float dySatellite = DY_SATELLITE_A)
        {
            knob_t *knob = createParamCentered<knob_t>(Vec{}, module, attenId);
            knob->satelliteDelta = mm2px(Vec{dxSatellite, dySatellite});

            if (SapphireModule* sapphireModule = getSapphireModule())
            {
                // Restore the persisted sensitivity state we loaded from JSON (or false if none).
                knob->context = sapphireModule->getAttenuverterContext(attenId);

                // Let the sensitivity toggler know this ID belongs to an attenuverter knob.
                sapphireModule->defineAttenuverterId(attenId, cvInputId);
            }

            // We need to put the knob on the screen whether this is a preview widget or a live module.
            addSapphireParam(knob, label);
            return knob;
        }

        template <typename knob_t = RoundLargeBlackKnob>
        knob_t* addSapphireControlGroup(
            const std::string& prefix,
            int knobId,
            int attenId,
            int cvInputId,
            float dxSatellite = DX_SATELLITE_B,
            float dySatellite = DY_SATELLITE_B)
        {
            knob_t* knob = addKnob<knob_t>(knobId, prefix + "_knob");
            addSapphireAttenuverter(attenId, cvInputId, prefix + "_atten", dxSatellite, dySatellite);
            addSapphireInput(cvInputId, prefix + "_cv");
            return knob;
        }

        template <typename knob_t = RoundSmallBlackKnob>
        knob_t* addSapphireFlatControlGroup(
            const std::string& prefix,
            int knobId,
            int attenId,
            int cvInputId,
            float dxSatellite = DX_SATELLITE_A,
            float dySatellite = DY_SATELLITE_A)
        {
            knob_t* knob = addSmallKnob<knob_t>(knobId, prefix + "_knob");
            addSapphireAttenuverter(attenId, cvInputId, prefix + "_atten", dxSatellite, dySatellite);
            addSapphireInput(cvInputId, prefix + "_cv");
            return knob;
        }

        template <typename knob_t = RoundSmallBlackKnob>
        knob_t* addSnapVoctFlatControlGroup(
            const std::string& prefix,
            int knobId,
            int attenId,
            int cvInputId,
            float dxSatellite = DX_SATELLITE_A,
            float dySatellite = DY_SATELLITE_A)
        {
            knob_t* knob = addSmallKnob<knob_t>(knobId, prefix + "_knob");
            addSnapVoctAttenuverter(attenId, cvInputId, prefix + "_atten", 1, dxSatellite, dySatellite);
            addSapphireInput(cvInputId, prefix + "_cv");
            return knob;
        }

        template <typename knob_t = OutputLimiterLargeKnob>
        knob_t* addSapphireControlGroupWithWarningLight(
            const std::string& prefix,
            int knobId,
            int attenId,
            int cvInputId)
        {
            knob_t* knob = addSapphireControlGroup<knob_t>(prefix, knobId, attenId, cvInputId);
            installWarningLight(knob);
            return knob;
        }

        template <typename knob_t = OutputLimiterSmallKnob>
        knob_t* addSapphireFlatControlGroupWithWarningLight(
            const std::string& prefix,
            int knobId,
            int attenId,
            int cvInputId)
        {
            knob_t* knob = addSapphireFlatControlGroup<knob_t>(prefix, knobId, attenId, cvInputId);
            installWarningLight(knob);
            return knob;
        }

        struct InputPortModeToggleButton : SapphireTinyToggleButton
        {
            explicit InputPortModeToggleButton()
            {
                addTinyButtonFrames(this, "xyellow");
            }
        };

        template <typename button_t, typename port_t>
        struct ToggleGroupControls
        {
            button_t* button{};
            port_t* port{};
            InputPortModeToggleButton* portModeButton{};

            ToggleGroupControls(button_t* _button, port_t* _port, InputPortModeToggleButton* _pmb)
                : button(_button)
                , port(_port)
                , portModeButton(_pmb)
                {}
        };

        template <typename caption_button_t = SapphireCaptionButton, typename input_port_t = ToggleGroupInputPort>
        ToggleGroupControls<caption_button_t, input_port_t> addToggleGroup2(
            ToggleGroup* group,
            const std::string& prefix,
            int inputId,
            int buttonId,
            int lightId,
            int portModeButtonId,   // or -1 to skip
            char buttonLetter,
            float dxText,
            NVGcolor baseColor,
            bool momentary)
        {
            caption_button_t* button = createLightParamCentered<caption_button_t>(Vec{}, module, buttonId, lightId);
            button->momentary = momentary;
            button->dxText = dxText;
            button->setCaption(buttonLetter);
            button->initBaseColor(baseColor);
            addSapphireParam(button, prefix + "_button");

            input_port_t* port = addSapphireInput<input_port_t>(inputId, prefix + "_input");
            port->group = group;

            InputPortModeToggleButton* pmb = nullptr;
            if (portModeButtonId >= 0)     // optional button; allow caller to skip creating it by passing -1
            {
                pmb = createParamCentered<InputPortModeToggleButton>(Vec{}, module, portModeButtonId);
                addSapphireParam(pmb, prefix + "_portmode");
            }

            return {button, port, pmb};
        }

        template <typename caption_button_t = SapphireCaptionButton, typename input_port_t = ToggleGroupInputPort>
        input_port_t* addToggleGroup(
            ToggleGroup* group,
            const std::string& prefix,
            int inputId,
            int buttonId,
            int lightId,
            int portModeButtonId,   // or -1 to skip
            char buttonLetter,
            float dxText,
            NVGcolor baseColor,
            bool momentary = false)
        {
            auto tg = addToggleGroup2(group, prefix, inputId, buttonId, lightId, portModeButtonId, buttonLetter, dxText, baseColor, momentary);
            return tg.port;
        }

        SnapVoctAttenuverterKnob* addSnapVoctAttenuverter(
            int attenId,
            int cvInputId,
            const std::string& label,
            float voctSetting,
            float dxSatellite,
            float dySatellite)
        {
            auto knob = addSapphireAttenuverter<SnapVoctAttenuverterKnob>(attenId, cvInputId, label, dxSatellite, dySatellite);
            knob->atten = module ? &module->getParam(attenId) : nullptr;
            knob->voctSetting = voctSetting;
            return knob;
        }

        SvgOverlay* addLabelOverlay(const std::string& svgFileName, bool visible)
        {
            SvgOverlay* overlay = SvgOverlay::Load(svgFileName);
            overlay->setVisible(visible);
            addChild(overlay);
            return overlay;
        }

        void addChaosBoxOverlays(const std::string& moduleName)
        {
            // Show the running state by default, so the module browser matches a newly added module.
            chaosRunningOverlay = addLabelOverlay("res/" + moduleName + "_chaos_running.svg", true);
            chaosStoppedOverlay = addLabelOverlay("res/" + moduleName + "_chaos_stopped.svg", false);
        }

        void updateChaosBoxOverlays(bool running)
        {
            if (chaosRunningOverlay)
                chaosRunningOverlay->setVisible(running);

            if (chaosStoppedOverlay)
                chaosStoppedOverlay->setVisible(!running);
        }

        void loadOutputStereoLabels()
        {
            outputStereoLabel2  = addLabelOverlay("res/stereo_out_2.svg", false);
            outputStereoLabelLR = addLabelOverlay("res/stereo_out_lr.svg", true);
        }

        void loadInputStereoLabels()
        {
            inputStereoLabelL2 = addLabelOverlay("res/stereo_in_l2.svg", false);
            inputStereoLabelR2 = addLabelOverlay("res/stereo_in_r2.svg", false);
            inputStereoLabelLR = addLabelOverlay("res/stereo_in_lr.svg", false);
        }

        bool isOutputStereoMergeEnabled()
        {
            const SapphireModule *sapphireModule = getSapphireModule();
            return sapphireModule && sapphireModule->enableStereoMerge;
        }

        InputStereoMode getInputStereoMode()
        {
            const SapphireModule *sapphireModule = getSapphireModule();
            if (sapphireModule == nullptr)
                return InputStereoMode::LeftRight;
            return sapphireModule->inputStereoMode;
        }

        virtual void randomizeChaos() {}     // hook for modules that have a chaos fountain

        void drawSplash(NVGcontext* vg, float x1);
        void drawLayer(const DrawArgs& args, int layer) override;

        void step() override
        {
            ModuleWidget::step();

            if (outputStereoLabel2 && outputStereoLabelLR)
            {
                const bool merge = isOutputStereoMergeEnabled();
                if (outputStereoLabel2->isVisible() != merge)
                {
                    outputStereoLabel2->setVisible(merge);
                    outputStereoLabelLR->setVisible(!merge);
                }
            }

            if (inputStereoLabelL2 && inputStereoLabelR2 && inputStereoLabelLR)
            {
                const InputStereoMode mode = getInputStereoMode();
                inputStereoLabelLR->setVisible(mode == InputStereoMode::LeftRight);
                inputStereoLabelL2->setVisible(mode == InputStereoMode::Left2);
                inputStereoLabelR2->setVisible(mode == InputStereoMode::Right2);
            }

            animateRedAlert();
        }

        void animateRedAlert()
        {
            if (SapphireModule* smod = getSapphireModule(); smod && smod->redAlert)
            {
                smod->redAlert = false;
                splash.begin(0xb0, 0x10, 0x00);
            }
        }

        bool isRightBorderHidden() const
        {
            const SapphireModule* smod = getSapphireModule();
            return smod && smod->hideRightBorder;
        }

        bool isLeftBorderHidden() const
        {
            const SapphireModule* smod = getSapphireModule();
            return smod && smod->hideLeftBorder;
        }

        void draw(const DrawArgs& args) override;

        void createTooltip(SapphireTooltip*& tooltip, const std::string& text);
        void destroyTooltip(SapphireTooltip*& tooltip);
        void updateTooltip(bool& flag, bool state, SapphireTooltip*& tooltip, const std::string& text);

        bool shouldOfferTricorder();
        void addTricorderExpander();

        bool shouldOfferChaops();
        void addChaopsExpander();

        void drawMuteIndicator(NVGcontext* vg)
        {
            NVGcolor color = nvgRGBA(0x20, 0x20, 0x20, 0x40);
            nvgBeginPath(vg);
            nvgRect(vg, xMuteLeft, 0, box.size.x - xMuteLeft, box.size.y);
            nvgFillColor(vg, color);
            nvgFill(vg);
        }

        void drawAudioPortLabels(
            NVGcontext* vg,
            PortLabelMode mode,
            float xL_mm,
            float yL_mm,
            float xR_mm,
            float yR_mm)
        {
            char left[3]{};
            char right[3]{};

            switch (mode)
            {
            case PortLabelMode::Mono:
                left[0] = 'M';
                break;

            case PortLabelMode::Stereo:
                left[0] = 'L';
                right[0] = 'R';
                break;

            default:
                const int nc = static_cast<int>(mode);
                if (nc >= 1 && nc <= 9)
                {
                    left[0] = '0' + nc;
                }
                else if (nc >= 10 && nc <= 16)
                {
                    left[0] = '1';
                    left[1] = '0' + (nc % 10);
                }
                else
                {
                    left[0] = '?';
                }
                break;
            }

            if (auto font = APP->window->loadFont(portLabelFontPath))
            {
                nvgFontSize(vg, 12);
                nvgFontFaceId(vg, font->handle);
                nvgFillColor(vg, SCHEME_BLACK);

                float yNudge = -0.3;
                float xL = mm2px(xL_mm);
                float xR = mm2px(xR_mm);
                float yL = mm2px(yL_mm + yNudge);
                float yR = mm2px(yR_mm + yNudge);

                DrawCenteredText(vg, xL, yL, left);

                if (right[0])
                    DrawCenteredText(vg, xR, yR, right);
            }
        }

        void drawAudioPortLabels(
            NVGcontext* vg,
            PortLabelMode mode,
            const std::string& leftLabel,
            const std::string& rightLabel)
        {
            ComponentLocation L = FindComponent(modcode, leftLabel);
            ComponentLocation R = FindComponent(modcode, rightLabel);
            drawAudioPortLabels(vg, mode, L.cx, L.cy, R.cx, R.cy);
        }

        void addStereoSplitterButton(int buttonParamId)
        {
            auto button = createParamCentered<StereoSplitterButton>(Vec{}, module, buttonParamId);
            button->smod = getSapphireModule();
            button->flag = &button->smod->enableStereoSplitter;
            addSapphireParam(button, "stereo_split_button");
        }

        void addStereoMergeButton(int buttonParamId)
        {
            auto button = createParamCentered<StereoMergeButton>(Vec{}, module, buttonParamId);
            button->smod = getSapphireModule();
            button->flag = &button->smod->enableStereoMerge;
            addSapphireParam(button, "stereo_merge_button");
        }

        void addInsertTricorderButton(int buttonParamId)
        {
            auto button = createParamCentered<VectorInsertButton>(Vec{}, module, buttonParamId);
            button->addFrame(Svg::load(asset::plugin(pluginInstance, "res/right_extender_button.svg")));
            button->parentWidget = this;
            button->expanderModel = modelSapphireTricorder;
            button->direction = ExpanderDirection::Right;
            addSapphireParam(button, "tricorder_button");
        }

        void addInsertTricorderButtonLeft(int buttonParamId)
        {
            auto button = createParamCentered<VectorInsertButton>(Vec{}, module, buttonParamId);
            button->addFrame(Svg::load(asset::plugin(pluginInstance, "res/left_extender_button.svg")));
            button->parentWidget = this;
            button->expanderModel = modelSapphireTricorder;
            button->direction = ExpanderDirection::Left;
            addSapphireParam(button, "tricorder_button");
        }
    };

    SapphireModule* AddExpander(Model* model, ModuleWidget* parentModWidget, ExpanderDirection dir, bool clone);

    template <typename module_t>
    module_t* AddExpanderModule(Model* model, ModuleWidget* parentModWidget, ExpanderDirection dir, bool clone)
    {
        return dynamic_cast<module_t*>(AddExpander(model, parentModWidget, dir, clone));
    }

    ModuleWidget* FindWidgetClosestOnRight(const ModuleWidget* origin, int hpDistanceLimit);
    void AppendFactoryPresets(ui::Menu *menu, WeakPtr<ModuleWidget> moduleWidget, std::string presetDir);
    const Model* PeekAdjacentModel(const ModuleWidget* origin, ExpanderDirection dir);

    struct PanelState
    {
        int64_t moduleId = -1;
        Vec oldPos{};
        Vec newPos{};
        Vec size{};

        explicit PanelState(ModuleWidget* mw)
            : moduleId(mw->module->id)
            , oldPos(mw->box.pos)
            , size(mw->box.size)
            {}
    };


    inline bool operator < (const PanelState& a, const PanelState& b)
    {
        if (a.oldPos.y != b.oldPos.y)
            return a.oldPos.y < b.oldPos.y;

        return a.oldPos.x < b.oldPos.x;
    }

    struct MoveExpanderAction : history::Action
    {
        std::vector<PanelState> movedPanels;

        explicit MoveExpanderAction(const std::vector<PanelState>& movedPanelList)
            : movedPanels(movedPanelList)
        {
            name = "move expander chain";
        }

        void undo() override
        {
            // Put any modules that were moved back where they came from.
            // We do this in ascending x-order, so that each module has
            // an empty space to land in.
            for (const PanelState& p : movedPanels)
                if (ModuleWidget* widget = FindWidgetForId(p.moduleId))
                    APP->scene->rack->requestModulePos(widget, p.oldPos);
        }

        void redo() override
        {
            // Do everything in the same chronological that we did them originally.
            // Move modules out of the way, the same way the force-position thing does.
            // Move right-to-left by iterating in reverse order.
            for (auto p = movedPanels.rbegin(); p != movedPanels.rend(); ++p)
                if (ModuleWidget* widget = FindWidgetForId(p->moduleId))
                    APP->scene->rack->requestModulePos(widget, p->newPos);
        }
    };

    struct AddExpanderAction : MoveExpanderAction
    {
        history::ModuleAdd addAction;

        explicit AddExpanderAction(
            const Model* model,
            SapphireWidget* widget,
            const std::vector<PanelState>& movedPanelList
        )
            : MoveExpanderAction(movedPanelList)
        {
            name = "insert expander " + model->name;
            addAction.setModule(widget);
        }

        void undo() override
        {
            addAction.undo();
            MoveExpanderAction::undo();
        }

        void redo() override
        {
            MoveExpanderAction::redo();
            addAction.redo();
        }
    };

    std::vector<PanelState> SnapshotPanelPositions();

    struct InitChainNode
    {
        json_t* json;
        int64_t moduleId;

        explicit InitChainNode(Module* module)
            : json(module->toJson())
            , moduleId(module->id)
            {}
    };


    struct InitChainAction : history::Action
    {
        std::vector<InitChainNode> list;

        explicit InitChainAction(const std::vector<InitChainNode>& _list)
            : list(_list)
        {
            name = "initialize expander chain";
        }

        virtual ~InitChainAction()
        {
            for (const InitChainNode& node : list)
                json_decref(node.json);
        }

        void undo() override;
        void redo() override;
    };

    struct ChaosStereoButton : SapphireTinyToggleButton
    {
        explicit ChaosStereoButton()
        {
            addTinyButtonFrames(this, "green");
        }
    };

    struct ChaosDisplayVoltagesButton : SapphireTinyToggleButton
    {
        explicit ChaosDisplayVoltagesButton()
        {
            addTinyButtonFrames(this, "red");
        }
    };

    struct ChaosRandomButton : SapphireTinyActionButton
    {
        SapphireWidget* parentWidget{};

        explicit ChaosRandomButton()
        {
            addTinyButtonFrames(this, "red");
        }

        void action() override
        {
            if (parentWidget)
                parentWidget->randomizeChaos();
        }
    };


    struct ChaosFreezeButton : SapphireTinyToggleButton
    {
        explicit ChaosFreezeButton()
        {
            addTinyButtonFrames(this, "xyellow");   // inverted colors: 0=yellow, 1=dark
        }
    };

    struct ChaosFountainInfo
    {
        double dt{};              // time increment in seconds, calculated from speed knob
        float levelKnob{};
        float stereoCrossfade{};  // 0 = mono chaotic CV, 1 = stereo chaotic CV
        float antiClick{};        // 1 most of the time, but ramps down to 0 before, and back up to 1 after changing all chaotic seeds
        bool  reset{};            // set to true only on the specific process() call where all chaos fountains should pick a new random 64-bit chaos seed and regenerate from that new starting position.
        bool  frozen{};           // when true, completely turns off all chaos fountains to reduce CPU usage
        bool  shouldDisplayVoltages{};  // whether or not to show red/green arcs around chaos-influenced attenuverter knobs
    };

    struct ChaosFountainRestoreInfo
    {
        int64_t moduleId;
        uint64_t oldSeed;
        uint64_t newSeed;

        explicit ChaosFountainRestoreInfo(int64_t fountainModuleId, uint64_t fountainSeed)
            : moduleId(fountainModuleId)
            , oldSeed(fountainSeed)
            , newSeed(rack::random::u64())
            {}
    };


    struct RandomizeChaosAction : history::Action
    {
        using list_t = std::vector<ChaosFountainRestoreInfo>;

        list_t list;

        explicit RandomizeChaosAction(const list_t& _list)
            : list(_list)
        {
            name = "randomize chaos generators";
        }

        void undo() override;
        void redo() override;
    };
}
