#include "sapphire_voice.hpp"

namespace Sapphire
{
    double AdsrEnvelope::process(
        double sampleRateHz,
        const VoiceContext &context,
        VoiceOutput& vox,
        const VoiceOptions& options)
    {
        const bool gate = context.gateTriggerReceiver.isGateActive();

        bool eoc = false;           // end-of-cycle trigger
        bool rotate = false;        // rotate to next ring position trigger

        switch (state)
        {
            default:
                // Automatically heal any invalid state: convert to Quiet.
                state = AdsrState::Quiet;
                // Now that we are in Quiet mode, drop directly into the correct code...
                [[fallthrough]];

            case AdsrState::Quiet:
            {
                // On the rising edge of a gate, begin the attack phase.
                if (gate)
                {
                    state = AdsrState::Attack;
                    fraction = 0;
                }
            }
            break;

            case AdsrState::Attack:
            {
                // Gradually rise from 0 to 1.
                double rampSamples = sampleRateHz * RampTimeSeconds(context.attack);
                fraction = std::clamp<double>(fraction + 1/rampSamples, 0, 1);

                if (gate)
                {
                    if (fraction == 1)
                    {
                        state = AdsrState::Decay;
                        decaySeconds = 0;       // start a chrono to measure how much decay time has elapsed
                    }
                }
                else
                {
                    state = AdsrState::Release;
                }
            }
            break;

            case AdsrState::Decay:
            {
                if (gate)
                {
                    double rampTime = RampTimeSeconds(context.decay);
                    if (rampTime != decayRampTime)
                    {
                        // The DECAY control sets only how fast we approach the sustain level.
                        // Rescale the elapsed time so we stay at the same point in the decay.
                        // This way, changing DECAY never makes the envelope jump, and it has
                        // no effect after the envelope reaches the sustain level.
                        decaySeconds *= rampTime / decayRampTime;
                        decayRampTime = rampTime;
                    }
                    decaySeconds += 1/sampleRateHz;
                    if (decaySeconds >= rampTime)
                    {
                        fraction = context.sustain;
                        if (options.isLoopModeEnabled)
                            state = AdsrState::Release;
                    }
                    else
                    {
                        // We can't use `fraction` to track time like we do in Attack and Release.
                        // So instead we tally time spent in the decay state in `decaySeconds`,
                        // and use this sum to calculate the envelope fraction.
                        // This works for all values of sustain, from 0% to 100%.
                        fraction = LinearMix<double>(decaySeconds/rampTime, 1, context.sustain);
                    }
                }
                else
                {
                    state = AdsrState::Release;
                }
            }
            break;

            case AdsrState::Release:
            {
                double rampSamples = sampleRateHz * RampTimeSeconds(context.release);
                fraction = std::clamp<double>(fraction - 1/rampSamples, 0, 1);
                if (gate && !options.isLoopModeEnabled)
                {
                    if (options.isNoteStackingEnabled)
                        rotate = true;
                    else
                        state = AdsrState::Attack;
                }
                else if (fraction == 0)
                {
                    eoc = true;
                    if (gate && options.isLoopModeEnabled)
                        state = AdsrState::Attack;
                    else
                        state = AdsrState::Quiet;
                }
            }
            break;
        }

        vox.update(state, fraction, eoc, rotate, sampleRateHz);

        return fraction;
    }

    //--------------------------------------------------------------------------------------------------

    void PolyStereoVoice::enableNoteStacking(bool enable)
    {
        if (options.isNoteStackingEnabled != enable)
        {
            options.isNoteStackingEnabled = enable;

            // When note stacking is turned off, `process` fades out the notes that are still ringing and then erases them.
            // Therefore, there is never lingering garbage from a previous session when it is turned on again.
            isFadingRingingNotes = !enable;
        }
    }

    //--------------------------------------------------------------------------------------------------

    double BlepDelaySamples(const blep_t& blep)
    {
        // Rack calculates the BLEP's step table when it runs. The delay depends on tiny
        // rounding errors in that calculation, so it could differ between computers.
        // Therefore, don't replace this with a constant.
        // The delay is the area between an ideal step and the table's step.
        // Use the trapezoid rule because the BLEP interpolates linearly between table entries.
        constexpr unsigned n = BlepLengthSamples * BlepOversample;
        double area = 0;
        for (unsigned i = 0; i < n; ++i)
            area += 1 - (static_cast<double>(blep.impulse[i]) + blep.impulse[i+1])/2;
        return area / BlepOversample;
    }


    BlepSquareResult MonoVoiceEngine::blepSquare(float sampleRateHz, const VoiceContext &context, const MonoSideInfo& side)
    {
        // IMPORTANT: This function is used directly for square waves,
        // and integrated with respect to time for triangle waves.
        //
        // The square wave has an adjustable duty cycle.
        //
        //      0 <= phase < duty   -->   voltage = +5V
        //      duty <= phase < 1   -->   voltage = -5V
        //
        // There are 2 discontinuities in the above function:
        // 1. when the low cycle ends at phase=0.       +10V jump
        // 2. when the duty cycle ends at phase=duty.   -10V drop

        const float delta = DeltaPhase(sampleRateHz, context, side);

        phase += delta;
        if (phase >= 1)
        {
            phase -= 1;
            blep.insertDiscontinuity(-phase/delta, +2);
        }

        // At higher frequencies, it is possible for the PWM high or low to be
        // less than one sample wide. This causes aliasing outside the Nyquist range.
        // Prevent this from happening by dynamically clamping the PWM range.
        // We provide multiple wavelengths for the SPLIT effect below.

        float pwmMargin = 0.05;
        if (pwmMargin < 7*delta)
        {
            pwmMargin = 7*delta;
            if (pwmMargin > 0.5)
                pwmMargin = 0.5;
        }

        const float duty = MapKnob(context.mod[1], pwmMargin, 1-pwmMargin);
        if (phase < duty)
        {
            square = +1;
            prevState = true;
        }
        else
        {
            if (prevState)
                blep.insertDiscontinuity((duty - phase)/delta, -2);

            square = -1;
            prevState = false;
        }

        // Calculate the net positive DC signal of the square wave integrated over a full period.
        float area = 2*duty - 1;
        float splitFactor = 1;

        static constexpr float loFadeSplitDelta = 0.03;
        static constexpr float hiFadeSplitDelta = 0.04;
        const float split = context.mod[2];
        if (split && (delta < hiFadeSplitDelta))
        {
            // Fade out amplitude of SPLIT effect as we get too close to Nyquist.
            const float fade =
                (delta < loFadeSplitDelta)
                ? 1.0f
                : (hiFadeSplitDelta - delta) / (hiFadeSplitDelta - loFadeSplitDelta);

            float w, h;
            if (split > 0)
            {
                w = 0.15f + 0.75f*(1-split);
                h = 2 * fade * split;
            }
            else
            {
                w = (1 + duty/2)/3;
                h = -2 * fade * split;
            }
            w = std::max(w, 2*delta);

            // There are two split-pulses: one for the high portion (duty)
            // and one for the low portion (1-duty).
            // The high split-pulse subtracts from the area.
            // The low split-pulse adds to the area.
            // Include both adjustments, after careful algebra to simplify and reduce...
            splitFactor = 1 - w*h;
            area -= w*h*area;

            const float a1 = duty*(1-w)/2;
            const float a2 = duty*(1+w)/2;

            if (phase >= a1 && phase <= a2)
                square -= h;

            if (phase-delta < a1 && phase >= a1)
                blep.insertDiscontinuity((a1-phase)/delta, -h);

            if (phase-delta < a2 && phase >= a2)
                blep.insertDiscontinuity((a2-phase)/delta, +h);

            const float b1 = duty + (1-duty)*(1-w)/2;
            const float b2 = duty + (1-duty)*(1+w)/2;

            if (phase >= b1 && phase <= b2)
                square += h;

            if (phase-delta < b1 && phase >= b1)
                blep.insertDiscontinuity((b1-phase)/delta, +h);

            if (phase-delta < b2 && phase >= b2)
                blep.insertDiscontinuity((b2-phase)/delta, -h);
        }

        square += blep.process();

        return BlepSquareResult(delta, area, duty, splitFactor);
    }

    float MonoVoiceEngine::process(float sampleRateHz, const VoiceContext& context, const MonoSideInfo& side, VoiceOutput& vox)
    {
        if (usesOversampling)
        {
            std::array<float, VoiceOversample> buffer;
            for (float& y : buffer)
                y = update(sampleRateHz * VoiceOversample, context, side, vox);
            return decimator.process(buffer.data());
        }
        return update(sampleRateHz, context, side, vox);
    }

    //--------------------------------------------------------------------------------------------------

    void SineEngine::initialize()
    {
        phase = 0;
        y1 = 0;
        y2 = 0;
        decimator.reset();
    }


    float SineEngine::update(float sampleRateHz, const VoiceContext &context, const MonoSideInfo& side, VoiceOutput& vox)
    {
        phase += DeltaPhase(sampleRateHz, context, side);
        if (phase >= 1)
            phase -= 1;

        const float beta = 0.11f * context.mod[2];
        const float angle = phase + beta*(y1+y2);
        y2 = y1;
        y1 = sin_2pi_9<float>(angle);      // This sine operates on angles in phase units [0, 1]; not radians [0, 2pi].

        return PEAK_VOLTS * y1;
    }

    //--------------------------------------------------------------------------------------------------

    void SawEngine::initialize()
    {
        phase = rack::random::uniform();
    }


    float SawEngine::update(float sampleRateHz, const VoiceContext &context, const MonoSideInfo& side, VoiceOutput& vox)
    {
        const float delta = DeltaPhase(sampleRateHz, context, side);
        phase += delta;
        if (phase >= 1)
        {
            phase -= 1;
            blep.insertDiscontinuity(-phase/delta, -2);
        }

        // Empirically correct amplitude for BLEP effects to achieve 10 volts peak-to-peak.
        static constexpr float amplitude = PEAK_VOLTS * 0.839;

        // The BLEP delays each downward step, which adds the same area to every cycle.
        // That is a DC offset proportional to frequency, so remove it.
        // The step's height is 2.
        const float offset = 2 * blepDelay * delta;

        return amplitude * ((2*phase - 1) - offset + blep.process());
    }

    //--------------------------------------------------------------------------------------------------

    void TriangleEngine::initialize()
    {
        phase = 0;
        square = triangle = 0;
        prevState = false;
        isStarting = true;
    }


    // The DC blocker keeps this fraction of the triangle's value on every sample.
    static constexpr double TriangleLeak = 0.998;


    float TriangleEngine::settledStart(const BlepSquareResult& br) const
    {
        // Calculate where a triangle that has been running for a long time would be at phase=0.
        // That is near the bottom of the wave. Starting there prevents a loud DC offset
        // at the beginning of a note, which would otherwise take many cycles to die away.

        // Over one cycle, we integrate a high portion for the fraction `duty`, then a low portion.
        // Find the value that comes back to itself after a full cycle, including the DC blocker's decay.
        const double duty = br.duty;
        const double k = -std::log(TriangleLeak) / br.delta;    // DC blocker's decay exponent per cycle
        const double cycle = std::exp(-k);
        const double low = std::exp(-k*(1-duty));
        const double bottom = (8*br.splitFactor/k) * ((1-duty)*(low-cycle) - duty*(1-low)) / (1-cycle);

        // The BLEP delays each step of the square wave, so the triangle is still on its
        // way down to the bottom. Half a sample of the delay has already passed.
        const double remaining = std::min((blepDelay - 0.5) * br.delta, (1-duty)/2);
        return bottom + 4*(1+br.area)*remaining;
    }


    float TriangleEngine::update(float sampleRateHz, const VoiceContext &context, const MonoSideInfo& side, VoiceOutput& vox)
    {
        if (isStarting)
        {
            // Remove any unfinished steps left over from an earlier note.
            for (unsigned i = 0; i < BlepLengthSamples; ++i)
                blep.process();

            // The square wave steps up at phase=0, just before the first sample.
            blep.insertDiscontinuity(0, +2);
            blep.process();
        }

        // Update the underlying square wave, which we integrate.
        const BlepSquareResult br = blepSquare(sampleRateHz, context, side);

        if (isStarting)
        {
            isStarting = false;
            triangle = settledStart(br);
        }

        // Apply a super-simple DC blocker to suppress DC drift in the output.
        triangle *= TriangleLeak;

        // Integrate blepped square wave, minus DC correction, to obtain the AC triangle signal.
        triangle += 4 * br.delta * (square - br.area);

        static constexpr float amplitude = 1.007 * PEAK_VOLTS;   // for 10 volts pp amplitude
        return amplitude * triangle;
    }

    //--------------------------------------------------------------------------------------------------

    void SquareEngine::initialize()
    {
        phase = 0;
        square = 0;
        prevState = false;
    }


    float SquareEngine::update(float sampleRateHz, const VoiceContext &context, const MonoSideInfo& side, VoiceOutput& vox)
    {
        blepSquare(sampleRateHz, context, side);
        static constexpr float amplitude = PEAK_VOLTS / 1.4;    // empirical DECREASE of volume to match sine p/p
        return amplitude * square;
    }

    //--------------------------------------------------------------------------------------------------

    void WindEngine::initialize()
    {
        for (auto& filter : filterStage)
            filter.initialize();
    }


    float WindEngine::update(float sampleRateHz, const VoiceContext &context, const MonoSideInfo& side, VoiceOutput& vox)
    {
        const float resknob = context.mod[2];
        const float resonance = MapKnob(resknob, 0.3, 0.7);
        const float frequency = InstantFrequency(context, side);

        // Higher resonance makes the filter much louder, so the gain must be much lower.
        // Give each stage's input an equal share of the total gain (the cube root for 3 stages).
        // Then the signal stored inside every stage stays near its normal level, and a sudden
        // change in resonance causes neither a spike nor a click.
        // Applying all of the gain before or after the filter would cause huge spikes.
        static constexpr float maxGain = 2;     // per stage: a total of 2^3 = 8
        const float gain = std::min<float>(maxGain, TenToPower<float>((1.4*(1-resknob) - 1.75) / NSTAGES));

        float audio = dist(vox.rand);
        for (auto& filter : filterStage)
            audio = filter.process(sampleRateHz, frequency, resonance, gain*audio).bandpass;

        return audio;
    }

    //--------------------------------------------------------------------------------------------------
}