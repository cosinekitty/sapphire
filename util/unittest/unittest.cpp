#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include "sapphire_engine.hpp"
#include "galaxy_engine.hpp"
#include "tubeunit_engine.hpp"
#include "wavefile.hpp"
#include "chaos.hpp"
#include "chaos_fountain.hpp"
#include "pop_engine.hpp"
#include "env_pitch_detect.hpp"
#include "Galactic.h"
#include "sapphire_prog_chaos.hpp"
#include "file_updater.hpp"

static int Fail(const std::string name, const std::string message)
{
    fprintf(stderr, "%s: FAIL - %s\n", name.c_str(), message.c_str());
    return 1;
}

static int Pass(const std::string name, unsigned indent = 0)
{
    printf("%*s%s: PASS\n", 4*indent, "", name.c_str());
    return 0;
}

using UnitTestFunction = int (*) ();

struct UnitTest
{
    const char *name;
    UnitTestFunction func;
    bool skip;
};

static int AutoGainControl();
static int AutoScale();
static int CalculatorTest();
static int ChaosTest();
static int ChaosFountainTest();
static int DelayLineTest();
static int EnvPitchTest();
static int FastChaosTest();
static int FilterTest();
static int GalaxyTest();
static int InterpolatorTest();
static int PivotTest();
static int PopTest();
static int QuadraticTest();
static int ReadWave();
static int TaperTest();
static int TubeUnitTest();

static int FountainInitBootstrap();

static const UnitTest CommandTable[] =
{
    { "agc",        AutoGainControl     },
    { "boot",       FountainInitBootstrap, true },
    { "calc",       CalculatorTest      },
    { "chaos",      ChaosTest           },
    { "delay",      DelayLineTest       },
    { "env",        EnvPitchTest        },
    { "galaxy",     GalaxyTest          },
    { "fastchaos",  FastChaosTest       },
    { "filter",     FilterTest          },
    { "fountain",   ChaosFountainTest   },
    { "interp",     InterpolatorTest    },
    { "pivot",      PivotTest           },
    { "pop",        PopTest             },
    { "quad",       QuadraticTest       },
    { "readwave",   ReadWave            },
    { "scale",      AutoScale           },
    { "taper",      TaperTest           },
    { "tubeunit",   TubeUnitTest        },
    { nullptr, nullptr }
};


int main(int argc, const char *argv[])
{
    if (argc == 2)
    {
        if (!strcmp(argv[1], "all"))
        {
            for (int i = 0; CommandTable[i].name; ++i)
                if (!CommandTable[i].skip && CommandTable[i].func())
                    return 1;
            printf("unittest: All tests passed.\n");
            return 0;
        }

        for (int i = 0; CommandTable[i].name; ++i)
            if (!strcmp(argv[1], CommandTable[i].name))
                return CommandTable[i].func();
    }

    fprintf(stderr, "unittest: Invalid command line parameters.\n");
    return 1;
}


class TestSignal
{
public:
    virtual void getSample(float& left, float& right) = 0;
};


class FilteredRandom
{
private:
    std::mt19937 rand;
    double rspan;
    double rmid;
    Sapphire::StagedFilter<float, 3> lo;
    Sapphire::StagedFilter<float, 3> hi;
    double amplitude;
    double sampleRate;

public:
    FilteredRandom(unsigned _seed, double _amplitude, double _sampleRate)
        : rand(_seed)
        , rspan((std::mt19937::max() - std::mt19937::min()) / 2.0)
        , rmid((std::mt19937::max() + std::mt19937::min()) / 2.0)
        , amplitude(_amplitude)
        , sampleRate(_sampleRate)
    {
        lo.SetCutoffFrequency(1000.0);      // low-pass everything below 1000 Hz
        hi.SetCutoffFrequency(20.0);        // high-pass everything above 20 Hz
    }

    float getSample()
    {
        float s = (rand() - rmid) / rspan;
        s = lo.UpdateLoPass(s, sampleRate);
        s = hi.UpdateHiPass(s, sampleRate);
        return s * amplitude * 2.53474809;        // experimental fudge factor: compensates for filter losses
    }
};


static int AgcTestCase(
    const char *name,
    TestSignal& signal,
    int sampleRate,
    int durationSeconds,
    double overshootTolerance)
{
    using namespace std;

    const double ceiling = 1.0;
    const double amplitude = 10.0;
    Sapphire::AutomaticGainLimiter agc;
    agc.setCeiling(ceiling);

    auto harshFileName = std::string("output/agc_input_")  + name + ".wav";
    auto mildFileName  = std::string("output/agc_output_") + name + ".wav";

    WaveFileWriter harsh;
    if (!harsh.Open(harshFileName.c_str(), sampleRate, 2))
    {
        printf("AgcTestCase(%s): Cannot open output wave file: %s\n", name, harshFileName.c_str());
        return 1;
    }

    WaveFileWriter mild;
    if (!mild.Open(mildFileName.c_str(), sampleRate, 2))
    {
        printf("AgcTestCase(%s): Cannot open output wave file: %s\n", name, mildFileName.c_str());
        return 1;
    }

    // Burn a few samples to get the filters to settle down.
    float left, right;
    for (int i = 0; i < 10000; ++i)
        signal.getSample(left, right);

    float maxHarsh = 0.0f;
    float maxMild = 0.0f;
    float sample[2];
    const int durationSamples = sampleRate * durationSeconds;
    for (int i = 0; i < durationSamples; ++i)
    {
        signal.getSample(left, right);

        maxHarsh = max(maxHarsh, max(abs(left), abs(right)));

        sample[0] = left / amplitude;
        sample[1] = right / amplitude;
        harsh.WriteSamples(sample, 2);

        agc.process(sampleRate, left, right);

        if (i > durationSamples / 4)
            maxMild = max(maxMild, max(abs(left), abs(right)));

        sample[0] = left / amplitude;
        sample[1] = right / amplitude;
        mild.WriteSamples(sample, 2);
    }

    printf("AgcTestCase(%s): maxHarsh = %0.6f, maxMild = %0.6f\n", name, maxHarsh, maxMild);

    const double ideal = amplitude / ceiling;
    const double overshoot = ideal / agc.getFollower();
    printf("AgcTestCase(%s): ideal follower = %0.6lf, actual follower = %0.6lf, overshoot = %0.6lf\n",
        name, ideal, agc.getFollower(), overshoot);

    int error = 0;

    if (maxHarsh < 9.99 || maxHarsh > 10.01)
    {
        printf("AgcTestCase(%s) FAIL: maxHarsh was out of bounds.\n", name);
        error = 1;
    }

    if (overshoot < 1.0 || overshoot > overshootTolerance)
    {
        printf("AgcTestCase(%s) FAIL: overshoot was out of bounds.\n", name);
        error = 1;
    }

    if (error == 0)
        printf("AgcTestCase(%s): PASS\n", name);

    return error;
}


class TestSignal_Random: public TestSignal
{
private:
    FilteredRandom lrandom;
    FilteredRandom rrandom;

public:
    TestSignal_Random(double amplitude, int sampleRate)
        : lrandom { 0x539a0c27, amplitude, static_cast<double>(sampleRate) }
        , rrandom { 0x7ac5b398, amplitude, static_cast<double>(sampleRate) }
        {}

    void getSample(float& left, float& right) override
    {
        left  = lrandom.getSample();
        right = rrandom.getSample();
    }
};


class TestSignal_Pulses: public TestSignal
{
private:
    double amplitude;
    int sampleRate;
    int pulseFreqHz;
    int countdown;

public:
    TestSignal_Pulses(double _amplitude, int _sampleRate, int _pulseFreqHz)
        : amplitude(_amplitude)
        , sampleRate(_sampleRate)
        , pulseFreqHz(_pulseFreqHz)
        , countdown(_sampleRate / _pulseFreqHz)
        {}

    void getSample(float& left, float& right) override
    {
        if (countdown == 0)
        {
            countdown = sampleRate / pulseFreqHz;
            left = right = amplitude;
        }
        else
        {
            --countdown;
            left = right = 0.0f;
        }
    }
};


static int AutoGainControl()
{
    const int sampleRate = 44100;
    const int durationSeconds = 5;
    const double amplitude = 10.0;

    {
        TestSignal_Random signal { amplitude, sampleRate };
        if (AgcTestCase("random", signal, sampleRate, durationSeconds, 1.084))
            return 1;
    }

    {
        TestSignal_Pulses signal { amplitude, sampleRate, 40 };
        if (AgcTestCase("pulses", signal, sampleRate, durationSeconds, 1.001))
            return 1;
    }

    return 0;
}


static int ReadWave()
{
    const char *inFileName = "input/genesis.wav";
    const char *outFileName = "output/genesis.wav";

    WaveFileReader inwave;
    if (!inwave.Open(inFileName))
        return Fail("ReadWave", std::string("Could not open input file: ") + inFileName);

    int sampleRate = inwave.SampleRate();
    int channels = inwave.Channels();
    if (sampleRate != 44100 || channels != 2)
    {
        fprintf(stderr, "ReadWave: FAIL - Expected 44100 Hz stereo, but found %d Hz, %d channels.\n", sampleRate, channels);
        return 1;
    }

    WaveFileWriter outwave;
    if (!outwave.Open(outFileName, sampleRate, channels))
        return Fail("ReadWave", std::string("Could not open output file: ") + outFileName);

    const size_t bufsize = 1024;
    std::vector<int16_t> buffer;
    buffer.resize(bufsize);

    for(;;)
    {
        size_t received = inwave.Read(buffer.data(), bufsize);
        outwave.WriteSamples(buffer.data(), received);
        if (received < bufsize)
            break;
    }

    return Pass("ReadWave");
}


static int AutoScale()
{
    // Verify that class ScaledWaveFileWriter can automatically adjust the level
    // of an output signal by a two-pass approach: write floating point data and
    // remember maximum amplitude, then go back and use maximum amplitude to scale
    // to 16-bit integer audio.

    const char *outFileName = "output/scale.wav";
    const int sampleRate = 44100;
    const int channels = 2;

    ScaledWaveFileWriter outwave;
    if (!outwave.Open(outFileName, sampleRate, channels))
        return Fail("AutoScale", std::string("Could not open output file: ") + outFileName);

    const size_t bufsize = 1024;
    const size_t durationBuffers = (3 * static_cast<size_t>(sampleRate * channels)) / bufsize;
    std::vector<float> buffer;
    buffer.resize(bufsize);

    float a = 1.0f;
    float b = 0.0f;
    float radians = (440.0 * 2.0 * M_PI) / sampleRate;
    float c = cos(radians);
    float s = sin(radians);

    for (size_t n = 0; n < durationBuffers; ++n)
    {
        for (size_t i = 0; i < bufsize; i += channels)
        {
            // Generate a stereo 440 Hz (cosine, sine) pair.
            buffer[i] = a;
            buffer[i+1] = b;
            float t = a*c - b*s;
            b = a*s + b*c;
            a = t;
        }

        outwave.WriteSamples(buffer.data(), bufsize);
    }

    return Pass("AutoScale");
}


static int DelayLineTest()
{
    using delay_t = Sapphire::DelayLine<float>;
    delay_t delay;
    const size_t m = delay.getMaxLength();

    // Should start out as a 1-sample buffer.
    if (delay.getLength() != 1)
        return Fail("DelayLineTest", std::string("Expected length=1, but found: ") + std::to_string(delay.getLength()));

    float x = delay.readForward(0);
    if (x != 0.0f)
        return Fail("DelayLineTest", "Expected initial read of 0.");

    delay.write(123.0f);
    x = delay.readForward(0);
    if (x != 123.0f)
        return Fail("DelayLineTest", std::string("Second read: did not find expected value. Found: ") + std::to_string(x));

    delay.write(456.0f);
    x = delay.readForward(0);
    if (x != 456.0f)
        return Fail("DelayLineTest", "Third read: did not find expected value.");

    // Set a longer buffer length.
    size_t n = delay.setLength(5);
    if (n != 5)
        return Fail("DelayLineTest", "delay.setLength(5) did not return 5.");

    // Verify the length is coherent.
    if (delay.getLength() != 5)
        return Fail("DelayLineTest", "Did not read back length = 5.");

    delay.clear();
    for (int i = 1; i <= 5; ++i)
    {
        x = delay.readForward(0);
        if (x != 0.0f)
            return Fail("DelayLineTest", std::string("i=") + std::to_string(i) + ": did not read zero.");

        delay.write(static_cast<float>(i));
    }

    for (size_t offset = 0; offset < 5; ++offset)
    {
        x = delay.readForward(offset);
        if (x != static_cast<float>(offset+1))
            return Fail("DelayLineTest", "Incorrect result returned by readForward.");

        x = delay.readBackward(offset);
        if (x != static_cast<float>(5-offset))
            return Fail("DelayLineTest", "Incorrect result returned by readBackward.");
    }

    for (int i = 1; i <= 5; ++i)
    {
        x = delay.readForward(0);
        if (x != static_cast<float>(i))
            return Fail("DelayLineTest", std::string("i=") + std::to_string(i) + ": did not read back i value.");

        delay.write(0.0f);
    }

    // Verify that invalid lengths get clamped.
    n = delay.setLength(0);
    if (n != 1)
        return Fail("DelayLineTest", "delay.setLength(0) did not return 1  -- clamp failure.");

    if (delay.getLength() != 1)
        return Fail("DelayLineTest", "delay.getLength() != 1 after delay.setLength(0) -- clamp failure.");

    n = delay.setLength(m + 1);
    if (n != m)
        return Fail("DelayLineTest", "delay.setLength(m+1) did return m -- clamp failure.");

    if (delay.getLength() != m)
        return Fail("DelayLineTest", "delay.getLength() != m after delay.setLength(m+1) -- clamp failure.");

    return Pass("DelayLineTest");
}


static int InterpolatorTest()
{
    using namespace Sapphire;

    // Verify the Blackman function is working as expected.
    // It is necessary for the Interpolator's functioning.
    double y = Blackman(0.0);
    if (std::abs(y) > 1.0e-7)
        return Fail("InterpolatorTest", std::string("Expected Blackman(0.0) = 0.0, but found ") + std::to_string(y));

    y = Blackman(0.5);
    if (std::abs(y-1.0) > 1.0e-7)
        return Fail("InterpolatorTest", std::string("Expected Blackman(0.5) = 1.0, but found ") + std::to_string(y));

    y = Blackman(1.0);
    if (std::abs(y) > 1.0e-7)
        return Fail("InterpolatorTest", std::string("Expected Blackman(1.0) = 0.0, but found ") + std::to_string(y));

    Interpolator<float, 5> interp;
    interp.write(-5, 1.0f);
    interp.write(-4, 2.0f);
    interp.write(-3, 3.0f);
    interp.write(-2, 4.0f);
    interp.write(-1, 5.0f);
    interp.write( 0, 6.0f);
    interp.write(+1, 5.0f);
    interp.write(+2, 4.0f);
    interp.write(+3, 3.0f);
    interp.write(+4, 2.0f);
    interp.write(+5, 1.0f);

    // Verify the 3 central integer offsets interpolate exactly.
    float x = interp.read(-1.0);
    float diff = std::abs(x - 5.0f);
    if (diff > 1.0e-6)
    {
        fprintf(stderr, "InterpolatorTest: interp.read(-1.0) excessive error: %e\n", diff);
        return 1;
    }

    x = interp.read(0.0);
    diff = std::abs(x - 6.0f);
    if (diff > 1.0e-6)
    {
        fprintf(stderr, "InterpolatorTest: interp.read(0.0) excessive error: %e\n", diff);
        return 1;
    }

    x = interp.read(+1.0);
    diff = std::abs(x - 5.0f);
    if (diff > 1.0e-6)
    {
        fprintf(stderr, "InterpolatorTest: interp.read(+1.0) excessive error: %e\n", diff);
        return 1;
    }

#if 0
    // Dump intermediate values for manual inspection.
    for (double position = -1.0; position <= +1.005; position += 0.01)
    {
        if (position > 1.0) position = 1.0;
        x = interp.read(position);
        printf("InterpolatorTest: position = %0.3lf, x = %0.6f\n", position, x);
    }
#endif

    return Pass("InterpolatorTest");
}


static int TaperTest()
{
    using namespace Sapphire;

    // Verify the accuracy of the sinc window optimization.
    // Compare the original `SlowTaper` calculation with the
    // fast approximation in `InterpolatorTable::Taper`.

    const size_t nsteps = 5;
    const size_t nsegments = 0x8001;
    InterpolatorTable table {nsteps, nsegments};

    const float limit = static_cast<float>(nsteps + 1);
    const float increment = 8.675309e-6f;
    float sum = 0.0f;
    float maxdy = 0.0f;
    int n = 0;
    for (float x = -limit; x <= +limit; x += increment)
    {
        float y1 = SlowTaper(x, nsteps);
        float y2 = table.Taper(x);
        float dy = y1 - y2;
        maxdy = std::max(maxdy, dy);
        sum += (dy * dy);
        ++n;
    }

    float dev = std::sqrt(sum / n);
    printf("TaperTest: n = %d, standard deviation = %0.4e, max error = %0.4e\n", n, dev, maxdy);
    if (dev > 2.71e-8f)
        return Fail("TaperTest", "Excessive error standard deviation.");

    if (maxdy > 2.39e-7f)
        return Fail("TaperTest", "Excessive maximum error.");

    return Pass("TaperTest");
}


static int QuadEndpointCheck(float Q, float R, float S)
{
    using namespace Sapphire;

    float q = QuadInterp(Q, R, S, -1.0f);
    float r = QuadInterp(Q, R, S,  0.0f);
    float s = QuadInterp(Q, R, S, +1.0f);

    float error = std::max({std::abs(Q-q), std::abs(R-r), std::abs(S-s)});
    if (error > 0.0f)
    {
        fprintf(stderr, "QuadEndpointCheck(%f, %f, %f): EXCESSIVE ERROR %e\n", Q, R, S, error);
        return 1;
    }
    return 0;
}


static int QuadraticTest()
{
    using namespace Sapphire;

    // Verify the quadratic interpolator hits the endpoints of a parabola.
    if (QuadEndpointCheck(-3.0f, +4.0f, -7.0f))
        return 1;

    return Pass("QuadraticTest");
}


static int CheckLimits(const Sapphire::ChaoticOscillator& osc, double range)
{
    double x = osc.xpos();
    double y = osc.ypos();
    double z = osc.zpos();
    if (!std::isfinite(x) || std::abs(x) > range)
    {
        printf("x is out of bounds: %lg is beyond limit %lg\n", x, range);
        return 1;
    }
    if (!std::isfinite(y) || std::abs(y) > range)
    {
        printf("y is out of bounds: %lg is beyond limit %lg\n", y, range);
        return 1;
    }
    if (!std::isfinite(z) || std::abs(z) > range)
    {
        printf("z is out of bounds: %lg is beyond limit %lg\n", z, range);
        return 1;
    }
    return 0;
}


static int SetMode(Sapphire::ChaoticOscillator& circuit, int mode, const char *name)
{
    int mc = circuit.getModeCount();
    if (mode < 0 || mode >= mc)
        return Fail(name, "Invalid mode select");

    int checkMode = circuit.setMode(mode);
    if (checkMode != mode)
        return Fail(name, "Selected mode did not stick!");

    return 0;
}


static int RangeTest(
    Sapphire::ChaoticOscillator& osc,
    int mode,
    const char *name,
    double range,
    double dilate = 1)
{
    using namespace std::chrono;

    printf("RangeTest(%s): starting\n", name);

    osc.initialize();
    if (SetMode(osc, mode, name))
        return 1;

    osc.setDilate(dilate);

    const long SAMPLE_RATE = 44100;
    const long SIM_SECONDS = 3600;
    const long SIM_SAMPLES = SIM_SECONDS * SAMPLE_RATE;
    const double dt = 1.0 / SAMPLE_RATE;

    double xMin = osc.xpos();
    double xMax = osc.xpos();
    double yMin = osc.ypos();
    double yMax = osc.ypos();
    double zMin = osc.zpos();
    double zMax = osc.zpos();

    auto start = high_resolution_clock::now();
    for (long i = 0; i < SIM_SAMPLES; ++i)
    {
        osc.update(dt, 1);
        if (CheckLimits(osc, range)) return 1;
        xMin = std::min(xMin, osc.xpos());
        xMax = std::max(xMax, osc.xpos());
        yMin = std::min(yMin, osc.ypos());
        yMax = std::max(yMax, osc.ypos());
        zMin = std::min(zMin, osc.zpos());
        zMax = std::max(zMax, osc.zpos());
    }
    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start);
    double seconds = duration.count() / 1.0e+6;
    printf("Runtime = %0.3lf seconds\n", seconds);

    printf("vx range: %10.6lf %10.6lf\n", xMin, xMax);
    printf("vy range: %10.6lf %10.6lf\n", yMin, yMax);
    printf("vz range: %10.6lf %10.6lf\n", zMin, zMax);

    return 0;
}


static int ChaosTest()
{
    Sapphire::Rucklidge ruck;
    ruck.setKnob(+1.0);     // maximum chaos and maximum range

    Sapphire::Aizawa aiza;

    Sapphire::DequanLi deq;
    deq.setKnob(0.3);   // Modes A,E,K,F are identical when CHAOS=0, so test with nonzero CHAOS knob.

    return
        RangeTest(deq, 0, "DequanLi_Aardvark",  5.1) ||
        RangeTest(deq, 1, "DequanLi_Elephant", 10.1) ||
        RangeTest(deq, 2, "DequanLi_Ferret",    5.0) ||
        RangeTest(deq, 3, "DequanLi_Kangaroo",  7.2) ||
        RangeTest(ruck, 0, "Rucklidge", 5.1) ||
        RangeTest(aiza, 0, "Aizawa_Apple", 5.3) ||
        RangeTest(aiza, 1, "Aizawa_Banana", 6.0) ||
        RangeTest(aiza, 2, "Aizawa_Cantaloupe", 5.0) ||
        RangeTest(aiza, 3, "Aizawa_Elderberry", 4.85) ||
        Pass("ChaosTest");
}


static int FountainInitBootstrap()
{
    using namespace Sapphire;

    static constexpr unsigned nbits = 8;
    static constexpr unsigned npoints = 1 << nbits;

    // Simulate running at turbo mode with speed = +7.
    // Thus the effective speed is +12 octaves.
    const double speedFactor = (1 << 12);
    const double sampleRateHz = 48000;
    const double dt = speedFactor / sampleRateHz;

    Aizawa glee;
    glee.setMode(0);
    glee.setKnob(+0.10);

    constexpr unsigned startcount = 10000;
    unsigned countdown = startcount;
    std::vector<ChaoticOscillatorState> list;
    while (list.size() < npoints)
    {
        if (countdown == 0)
        {
            list.push_back(glee.getState());
            countdown = startcount;
        }
        else
            --countdown;

        glee.update(dt, 1);
    }

    printf("FountainInitBootstrap: found %u points\n", static_cast<unsigned>(list.size()));
    if (FILE *outfile = fopen("t.cpp", "wt"))
    {
        for (const ChaoticOscillatorState& state : list)
            fprintf(outfile, "{ %20.16f, %20.16f, %20.16f },\n", state.x, state.y, state.z);

        fclose(outfile);
    }
    else
        return Fail("FountainInitBootstrap", "Cannot open output file");

    return Pass("FountainInitBootstrap");
}


static constexpr unsigned nFastChaosSignals = 16;
using fast_fountain_t = Sapphire::ChaosFountain<nFastChaosSignals>;


static int RunFastChaos(fast_fountain_t& fountain, unsigned enableMask)
{
    using namespace std::chrono;

    const std::string testName = "fastchaos(" + std::to_string(enableMask) + ")";

    fountain.reset();
    fountain.enabledOscillatorsMask = enableMask;

    // Capture values before the update.
    const auto batch1 = fountain.getBatch(1);

    // Update the fountain enough times to make sure everything gets a chance to change significantly.
    constexpr double sampleRateHz = 48000;
    constexpr double dt = 1.0 / sampleRateHz;

    auto start = high_resolution_clock::now();

    for (unsigned i = 0; i < 1000; ++i)
        fountain.update(dt);

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start);
    long micros = duration.count();

    // Capture values after the update.
    const auto batch2 = fountain.getBatch(1);

    // Count how many of the oscillators have changed.
    // Do this by comparing batch1 and batch2.
    // Any signal that changed has the origin oscillator(s) mask bits turned on.

    unsigned changedOscillatorsMask = 0;
    for (unsigned i = 0; i < nFastChaosSignals; ++i)
    {
        const auto& a = batch1.items.at(i);
        const auto& b = batch2.items.at(i);

        // It would never make sense for the origin masks to differ.
        if (a.originMask != b.originMask)
            return Fail(testName, "Origin mask mismatch [i=" + std::to_string(i) + "]: " + std::to_string(a.originMask) + " != " + std::to_string(a.originMask));

        if (a.signal != b.signal)
        {
            // This signal changed. Accumulate the oscillators responsible.
            changedOscillatorsMask |= b.originMask;
        }
    }

    printf("    %s: enabled=%u, changed=%u, time=%ld μs\n", testName.c_str(), fountain.enabledOscillatorsMask, changedOscillatorsMask, micros);
    if (fountain.enabledOscillatorsMask != changedOscillatorsMask)
        return Fail(testName, "Oscillator bitmasks did not match - see line above.");

    return 0;
}


static int FastChaosTest()
{
    // A chaos fountain must be able to report which oscillator(s)
    // were involved with calculating a chaotic signal.
    // Some subset of those chaotic signals might actually be used by the client.
    // The client can bitwise-OR origin bitmasks for all relevant signals.
    // The resulting mask defines which oscillators need to be updated.

    static_assert(fast_fountain_t::nTriplets == 6);      // 6*3 = 18, to satisfy 16 signals with 2 wasted.
    static_assert(fast_fountain_t::allOscillatorsMask == 0b111111);

    // # To obtain a 64-bit random seed value, run this...
    // python -c "import random; print(random.SystemRandom().getrandbits(64))"
    fast_fountain_t fountain(6811678188552049027);

    if (fountain.enabledOscillatorsMask != fast_fountain_t::allOscillatorsMask)
        return Fail("FastChaosTest", std::string("enabled=") + std::to_string(fountain.enabledOscillatorsMask) + ", all=" + std::to_string(fast_fountain_t::allOscillatorsMask));

    return
        RunFastChaos(fountain, 0b000000) ||
        RunFastChaos(fountain, 0b000001) ||
        RunFastChaos(fountain, 0b000010) ||
        RunFastChaos(fountain, 0b000100) ||
        RunFastChaos(fountain, 0b001000) ||
        RunFastChaos(fountain, 0b010000) ||
        RunFastChaos(fountain, 0b100000) ||
        RunFastChaos(fountain, 0b111111) ||
        RunFastChaos(fountain, 0b101001) ||
        RunFastChaos(fountain, 0b010110) ||
        Pass("FastChaosTest");
}


static int ChaosFountainTest()
{
    constexpr float speedKnob = 7;
    constexpr unsigned nsignals = 7;
    constexpr float sampleRateHz = 48000;
    constexpr float simTimeSeconds = 900;
    constexpr unsigned nsamples = static_cast<unsigned>(sampleRateHz * simTimeSeconds);

    const double dt = Sapphire::SimulationTimeIncrement(sampleRateHz, speedKnob);

    // Simulate restoring a seed for determinstic behavior.
    using fountain_t = Sapphire::ChaosFountain<nsignals>;
    fountain_t fountain(1775060954301140506);

    printf("Chaos fountain has %u signals ==> %u oscillators.\n", nsignals, fountain_t::nTriplets);
    for (unsigned i = 0; i < fountain_t::nTriplets; ++i)
        printf("    rate[%u] = %0.6f\n", i, fountain.rateFactor[i]);

    std::array<float, nsignals> minValue{};
    std::array<float, nsignals> maxValue{};
    std::array<unsigned, nsignals> orbitCount{};
    Sapphire::ChaosBatch<nsignals> prevBatch;

    printf("ChaosFountainTest: Running the fountain for %u iterations...\n", nsamples);
    for (unsigned s = 0; s < nsamples; ++s)
    {
        fountain.update(dt);
        Sapphire::ChaosBatch<nsignals> batch = fountain.getBatch(1);
        if (s == 0)
        {
            for (unsigned i = 0; i < nsignals; ++i)
            {
                minValue[i] = maxValue[i] = batch.items.at(i).signal;
                orbitCount[i] = 0;
            }
        }
        else
        {
            for (unsigned i = 0; i < nsignals; ++i)
            {
                float signal = batch.items.at(i).signal;
                minValue[i] = std::min(minValue[i], signal);
                maxValue[i] = std::max(maxValue[i], signal);
                if (prevBatch.items.at(i).signal < 0 && signal >= 0)
                    ++orbitCount[i];
            }
        }
        prevBatch = batch;
    }

    printf("ChaosFountainTest results:\n");
    for (unsigned i = 0; i < nsignals; ++i)
    {
        const unsigned count = orbitCount.at(i);
        const double freq = count / simTimeSeconds;

        printf("    signal[%2u] : min=%8.3f, max=%8.3f, orbits=%4u  (%0.1f Hz)\n",
            i, minValue.at(i), maxValue.at(i), count, freq);

        if (minValue[i] < -5.8 || minValue[i] > -4.7)
            return Fail("ChaosFountainTest", "Minimum value is out of bounds.");

        if (maxValue[i] < 5.0 || maxValue[i] > 5.4)
            return Fail("ChaosFountaintest", "Maximum value is out of bounds.");

        if (freq < 18.0 || freq > 40.0)
            return Fail("ChaosFountainTest", "Frequency is out of bounds.");
    }

    return Pass("ChaosFountainTest");
}


static int GalaxyTest_Genesis()
{
    const char *inFileName = "input/genesis.wav";
    const char *outFileName = "output/galaxy_genesis.wav";
    const int sampleRate = 44100;
    const int channels = 2;

    WaveFileReader inwave;
    if (!inwave.Open(inFileName))
        return Fail("GalaxyTest_Genesis", std::string("Could not open input file: ") + inFileName);

    ScaledWaveFileWriter outwave;
    if (!outwave.Open(outFileName, sampleRate, channels))
        return Fail("GalaxyTest_Genesis", std::string("Could not open output file: ") + outFileName);

    Sapphire::Galaxy::Engine engine;
    engine.setReplace(0.5);
    engine.setBrightness(0.5);
    engine.setDetune(0.5);
    engine.setBigness(1.0);
    engine.setMix(1.0);

    float inFrame[channels]{};
    float outFrame[channels]{};

    while (inwave.Read(inFrame, channels) == channels)
    {
        engine.process(sampleRate, inFrame[0], inFrame[1], outFrame[0], outFrame[1]);
        outwave.WriteSamples(outFrame, channels);
    }

    const int flushSeconds = 6;
    const int flushFrames = sampleRate * flushSeconds;
    for (int frame = 0; frame < flushFrames; ++frame)
    {
        engine.process(sampleRate, 0, 0, outFrame[0], outFrame[1]);
        outwave.WriteSamples(outFrame, channels);
    }

    outwave.Close();
    inwave.Close();
    return Pass("GalaxyTest_Genesis");
}


static int GalaxyTest_OriginalGenesis()
{
    const char *inFileName = "input/genesis.wav";
    const char *outFileName = "output/airwindows_genesis.wav";
    const int sampleRate = 44100;
    const int channels = 2;

    WaveFileReader inwave;
    if (!inwave.Open(inFileName))
        return Fail("GalaxyTest_OriginalGenesis", std::string("Could not open input file: ") + inFileName);

    ScaledWaveFileWriter outwave;
    if (!outwave.Open(outFileName, sampleRate, channels))
        return Fail("GalaxyTest_OriginalGenesis", std::string("Could not open output file: ") + outFileName);

    float inFrame[channels]{};
    float outFrame[channels]{};

    float *inputs[channels] = {&inFrame[0], &inFrame[1]};
    float *outputs[channels] = {&outFrame[0], &outFrame[1]};
    auto galactic = std::make_unique<Galactic>();
    galactic->setParameter(0, 0.5);
    galactic->setParameter(1, 0.5);
    galactic->setParameter(2, 0.5);
    galactic->setParameter(3, 1.0);
    galactic->setParameter(4, 1.0);

    while (inwave.Read(inFrame, channels) == channels)
    {
        galactic->process(sampleRate, inputs, outputs, 1);
        outwave.WriteSamples(outFrame, channels);
    }

    const int flushSeconds = 6;
    const int flushFrames = sampleRate * flushSeconds;
    inFrame[0] = inFrame[1] = 0;
    for (int frame = 0; frame < flushFrames; ++frame)
    {
        galactic->process(sampleRate, inputs, outputs, 1);
        outwave.WriteSamples(outFrame, channels);
    }

    outwave.Close();
    inwave.Close();
    return Pass("GalaxyTest_OriginalGenesis");
}


static int GalaxyTest()
{
    return
        GalaxyTest_OriginalGenesis() ||
        GalaxyTest_Genesis() ||
        Pass("GalaxyTest");
}



static int TryPivot(float steps, float x, float y, float z)
{
    const float tolerance = 1.1e-7;

    Sapphire::PhysicsVector vec = Sapphire::PivotAxis(steps);
    float dx = vec[0] - x;
    float dy = vec[1] - y;
    float dz = vec[2] - z;
    float ds = std::sqrt(dx*dx + dy*dy + dz*dz);
    printf("TryPivot(steps=%0.1f) ds=%g, vec=(%0.6f, %0.6f, %0.6f)\n", steps, ds, vec[0], vec[1], vec[2]);
    if (ds > tolerance)
        return Fail("TryPivot", "EXCESSIVE ERROR");
    return 0;
}


static int TryAxes(
    float steps,
    float xx, float xy, float xz)
{
    using namespace Sapphire;

    const float tolerance = 1.5e-7;

    RotationMatrix rot = PivotAxes(steps);
    PhysicsVector xAxis{1, 0, 0, 0};
    float x = Dot(xAxis, rot.xAxis);
    float y = Dot(xAxis, rot.yAxis);
    float z = Dot(xAxis, rot.zAxis);

    float dx = x - xx;
    float dy = y - xy;
    float dz = z - xz;
    float ds = std::sqrt(dx*dx + dy*dy + dz*dz);

    printf("TryAxes(%f): x=%f, y=%f, z=%f, ds=%g\n", steps, x, y, z, ds);
    if (ds > tolerance)
        return Fail("TryAxes", "EXCESSIVE ERROR");
    return 0;
}


static int PivotTest()
{
    return
        TryPivot(0, 1, 0, 0) ||
        TryPivot(1, 0, 1, 0) ||
        TryPivot(2, 0, 0, 1) ||
        TryPivot(0.5, 2.0/3, 2.0/3, -1.0/3) ||
        TryAxes(-3, 1,0,0) ||
        TryAxes(-2, 0,1,0) ||
        TryAxes(-1, 0,0,1) ||
        TryAxes( 0, 1,0,0) ||
        TryAxes(+1, 0,1,0) ||
        TryAxes(+2, 0,0,1) ||
        TryAxes(+3, 1,0,0) ||
        Pass("PivotTest");
}


static int PopSpeed(double speed, double sampleRate = 48000)
{
    const int pulseLimit = 1000;

    Sapphire::Pop::Engine engine{8675309};
    engine.setSpeed(speed);
    engine.setChaos(0);

    // Verify that when CHAOS=0 the interval between pulses
    // is exactly controlled by the SPEED parameter.
    // Specifically, the time between pulses is proportial to 2^(-speed).
    int minInterval = -1;
    int maxInterval = -1;
    float prev = 0;
    int pulseCount = 0;
    int prevPulseSample = -1;
    int triggerSamples = 0;
    for (int sample = 0; pulseCount < pulseLimit; ++sample)
    {
        float s = engine.process(sampleRate);
        if (s > 1)
            ++triggerSamples;
        if (s > 1 && prev < 1)
        {
            if (prevPulseSample >= 0)
            {
                int interval = sample - prevPulseSample;
                if (maxInterval < 0)
                {
                    minInterval = maxInterval = interval;
                }
                else
                {
                    minInterval = std::min(minInterval, interval);
                    maxInterval = std::max(maxInterval, interval);
                }
            }
            ++pulseCount;
            prevPulseSample = sample;
        }
        if (s < 1 && prev > 1)
        {
            // Verify that each trigger lasts at least one millisecond, but not too much longer than that.
            double triggerMillis = (1000.0 * triggerSamples) / sampleRate;
            if (triggerMillis < 1.0 || triggerMillis > 1.0 + 1000.0/sampleRate)
            {
                printf("PopSpeed(%g): sampleRate=%g, triggerSamples=%d, triggerMillis=%0.16lf\n", speed, sampleRate, triggerSamples, triggerMillis);
                return Fail("PopSpeed", "trigger pulse was not close enough to 1 millisecond.");
            }
            triggerSamples = 0;
        }
        prev = s;
    }

    double expectedInterval = sampleRate / std::pow(static_cast<double>(2), 1+speed);
    double diff = std::abs(expectedInterval - maxInterval);

    printf("PopSpeed(%lg): minInterval=%d, maxInterval=%d, expected=%lg, diff=%lg\n", speed, minInterval, maxInterval, expectedInterval, diff);
    if (minInterval != maxInterval)
        return Fail("PopSpeed", "Inconsistent intervals even though CHAOS=0.");

    if (diff > 0.0)
        return Fail("PopSpeed", "Excessive interval time error.");

    return Pass("PopSpeed");
}


static int PopHistogram(double chaos)
{
    printf("PopHistogram: starting chaos = %0.3lf\n", chaos);

    const double sampleRate = 48000;
    const double dt = 1 / sampleRate;

    Sapphire::Pop::Engine engine{8675309};
    engine.setSpeed(0.0f);
    engine.setChaos(chaos);

    const int nbands = 20;
    const double histLimit = 2.0;
    int hist[nbands]{};

    const int popLimit = 1000;
    int popCount = 0;
    int sampleCount = 0;
    double prev = 0;
    double t = 0;    // time in seconds
    double prevClickTime = -1;
    double clickTime = -1;
    while (popCount < popLimit)
    {
        ++sampleCount;
        float s = engine.process(sampleRate);
        if (s > 1 && prev < 1)
        {
            ++popCount;
            prevClickTime = clickTime;
            clickTime = t;
            if (prevClickTime >= 0)
            {
                double elapsed = clickTime - prevClickTime;
                //printf("PopTest(%d @ %d): t = %0.3f, dt = %lg\n", popCount, sampleCount, t, elapsed);
                int h = static_cast<int>(std::round(nbands*(elapsed / histLimit)));
                if (h >= 0 && h < nbands)
                    ++hist[h];
            }
        }
        prev = s;
        t += dt;
    }

    double elapsedSeconds = sampleCount / sampleRate;
    printf("PopHistogram: popCount=%d, sampleCount=%d, mean dt = %0.6lf seconds\n", popCount, sampleCount, elapsedSeconds/popCount);
    for (int h = 0; h < nbands; ++h)
        printf("PopHistogram[%2d]: %6d\n", h, hist[h]);

    return Pass("PopHistogram");
}


static int PopTest()
{
    return
        PopSpeed(0.0) ||
        PopSpeed(+1.0) ||
        PopSpeed(+2.0) ||
        PopSpeed(+3.0) ||
        PopSpeed(+4.0) ||
        PopSpeed(-1.0) ||
        PopSpeed(-2.0) ||
        PopSpeed(-3.0) ||
        PopSpeed(-4.0) ||
        PopSpeed(-1.0, 44100) ||
        PopSpeed(+1.0, 44100) ||
        PopHistogram(0.0) ||
        PopHistogram(0.5) ||
        PopHistogram(1.0) ||
        Pass("Pop");
}


//---------------------------------------------------------------------------------------


static int FilterCase(const char *outFileName, float freq, float res, Sapphire::FilterMode mode)
{
    using filter_t = Sapphire::StateVariableFilter<float>;
    using result_t = Sapphire::FilterResult<float>;

    const char *inFileName = "input/genesis.wav";
    WaveFileReader inwave;
    if (!inwave.Open(inFileName))
        return Fail("FilterCase", std::string("Cannot open input file: ") + inFileName);

    const int sampleRate = 44100;
    const int channels = 2;

    ScaledWaveFileWriter outwave;
    if (!outwave.Open(outFileName, sampleRate, channels))
        return Fail("FilterCase", std::string("Could not open output file: ") + outFileName);

    float inFrame[channels]{};
    float outFrame[channels]{};

    filter_t filter[channels];

    while (inwave.Read(inFrame, channels) == channels)
    {
        for (int c = 0; c < channels; ++c)
        {
            result_t result = filter[c].process(sampleRate, freq, res, inFrame[c]);
            outFrame[c] = result.select(mode);
        }
        outwave.WriteSamples(outFrame, channels);
    }
    outwave.Close();
    printf("FilterCase: Wrote %s\n", outFileName);
    return 0;
}


static int FilterTest()
{
    using namespace Sapphire;

    return
        FilterCase("output/filter_lp_440.wav", 440.0, 0.5, FilterMode::Lowpass)  ||
        FilterCase("output/filter_bp_440.wav", 440.0, 0.5, FilterMode::Bandpass) ||
        FilterCase("output/filter_hp_440.wav", 440.0, 0.5, FilterMode::Highpass) ||
        Pass("FilterTest");
}


//---------------------------------------------------------------------------------------

static int EnvPitch_EnvelopeAmplitude()
{
    // Verify that the pitch detector envelope output closely
    // matches the actual peak amplitude of the input signal.

    const int nchannels = 1;

    using engine_t = Sapphire::EnvPitchDetector<float, nchannels>;
    engine_t engine;

    const int sampleRate = 48000;
    const int settleSamples = sampleRate / 4;
    const int nsamples = 5*sampleRate;
    float envelope = 0;
    float pitch = 0;
    const float amplitude = 5;
    float minEnvelope = NAN;
    float maxEnvelope = NAN;
    double envelopeSum = 0;
    float minPitch = NAN;
    float maxPitch = NAN;
    double pitchSum = 0;
    int count = 0;
    bool firstEnvelope = true;
    for (int i = 0; i < nsamples; ++i)
    {
        float signal = amplitude * std::sin((440*2*M_PI*i)/sampleRate);
        engine.process(nchannels, sampleRate, &signal, &envelope, &pitch);
        if (i >= settleSamples)
        {
            ++count;
            envelopeSum += static_cast<double>(envelope) * static_cast<double>(envelope);
            pitchSum += static_cast<double>(pitch) * static_cast<double>(pitch);

            if (firstEnvelope)
            {
                firstEnvelope = false;
                minEnvelope = maxEnvelope = envelope;
                minPitch = maxPitch = pitch;
            }
            else
            {
                minEnvelope = std::min(minEnvelope, envelope);
                maxEnvelope = std::max(maxEnvelope, envelope);
                minPitch = std::min(minPitch, pitch);
                maxPitch = std::max(maxPitch, pitch);
            }
        }
    }
    double envelopeRms = std::sqrt(envelopeSum/count);
    float envelopeJitter = (maxEnvelope-minEnvelope) / envelopeRms;
    printf("EnvelopeAmplitude: min=%0.6f, max=%0.6f, rms=%0.16f, jitter=%0.3e\n", minEnvelope, maxEnvelope, envelopeRms, envelopeJitter);
    if (envelopeJitter > 3.7e-3)
        return Fail("EnvelopeAmplitude", "Excessive envelope jitter");

    // Output amplitude should be very close to input amplitude.
    float diff = envelopeRms/amplitude - 1;
    printf("EnvelopeAmplitude: amplitude error = %0.3g\n", diff);
    if (std::abs(diff) > 1.3e-8)
        return Fail("EnvelopeAmplitude", "Amplitude is not accurate enough");

    double rmsPitch = std::sqrt(pitchSum/count);
    printf("EnvelopeAmplitude PITCH: min=%0.6f, max=%0.6f, rms=%0.6f\n", minPitch, maxPitch, rmsPitch);

    const double exactPitch = 0.75;     // 440 Hz = 3/4 octave above C4
    double pitchDiff = rmsPitch/exactPitch - 1;
    printf("EnvelopeAmplitude PITCH diff = %e\n", pitchDiff);
    if (std::abs(pitchDiff) > 6.2e-4)
        return Fail("EnvelopeAmplitude", "Pitch is not accurate enough");

    float warble = (maxPitch - minPitch) / rmsPitch;
    printf("EnvelopeAmplitude PITCH warble = %e\n", warble);
    if (warble > 2.3e-3)
        return Fail("EnvelopeAmplitude", "Too much pitch variation");

    return 0;
}


static int EnvPitchTest()
{
    return
        EnvPitch_EnvelopeAmplitude() ||
        Pass("EnvPitchTest");
}

//---------------------------------------------------------------------------------------


using calc_t = Sapphire::RealCalculator<float>;


static int Calc_CheckResult(calc_t& calc, const char* postfix, float correct, float tolerance)
{
    calc.execute(postfix);

    const std::string name = std::string("Calc_CheckResult(") + postfix + ")";

    if (calc.stackHeight() != 1)
        return Fail(name, std::string("Expected 1 item on stack, but found ") + std::to_string(calc.stackHeight()));

    const float result = calc.pop();
    const float diff = std::abs(result - correct);
    if (diff > tolerance)
    {
        printf("%s: correct=%f, result=%f, diff=%g\n", name.c_str(), correct, result, diff);
        return Fail(name, "Excessive calculation error.");
    }
    return 0;
}


static int VerifyCalcException(const char *expectedErrorMessage, std::function<void()> test)
{
    try
    {
        test();
    }
    catch (const Sapphire::CalcError& ex)
    {
        if (strcmp(ex.what(), expectedErrorMessage))
            return Fail("VerifyCalcException", std::string("Expected '") + expectedErrorMessage + "' but caught '" + ex.what() + "'");
        return 0;
    }
    return Fail("VerifyCalcException", std::string("Required exception did not occur: '") + expectedErrorMessage + "'");
}


static int VerifyUnterminatedLiteral()
{
    calc_t calc;
    return VerifyCalcException(
        "Command has unterminated literal: '{456}{123'",
        [&calc]()
        {
            calc.execute("{456}{123");      // do not allow unterminated literals
        }
    );
}


static int Calc_Postfix()
{
    calc_t calc;

    if (VerifyCalcException(
        "Attempt to pop from empty stack.",
        [&calc]()
        {
            calc.pop();     // cannot pop because stack is empty
        }
    )) return 1;

    constexpr float x = 3.4;
    constexpr float y = 7.2;
    calc.defineVariable('x', x);
    calc.defineVariable('y', y);

    if (Calc_CheckResult(calc, "xy*", x*y, 0)) return 1;
    if (Calc_CheckResult(calc, "xy+", x+y, 0)) return 1;
    if (Calc_CheckResult(calc, "xy-", x-y, 0)) return 1;
    if (Calc_CheckResult(calc, "xy+xy-*", (x+y)*(x-y), 0)) return 1;

    // Define a custom function H (for Half) that divides a number by 2.
    calc.defineFunction(
        'H',
        [&calc]()
        {
            calc.push(calc.pop() / 2);
        }
    );
    if (Calc_CheckResult(calc, "xy+H", (x+y)/2, 0)) return 1;

    // Define a "macro" which expands to another string of postfix opcodes.
    // In this case, K causes the top of stack to be cubed.
    calc.defineMacro('K', ";;**");
    if (Calc_CheckResult(calc, "xK", x*x*x, 0)) return 1;

    // Verify that we can handle custom literals.
    if (VerifyUnterminatedLiteral()) return 1;
    if (Calc_CheckResult(calc, "{123}{456}*", 123*456, 0)) return 1;
    if (Calc_CheckResult(calc, "{1.23e-3}{-4.56e+6}*", (1.23e-3f)*(-4.56e+6f), 0)) return 1;
    if (Calc_CheckResult(calc, "xN", -x, 0)) return 1;

    return Pass("Calc_Postfix");
}


static int Calc_ScannerTest()
{
    using namespace Sapphire;

    const std::vector<CalcToken> correct =
    {
        CalcToken("b", 0),
        CalcToken("+", 1),
        CalcToken("z", 2),
        CalcToken("*", 3),
        CalcToken("(", 4),
        CalcToken("x", 5),
        CalcToken("^", 6),
        CalcToken("3.14e+6", 7),
        CalcToken("-", 14),
        CalcToken("sqrt", 15),
        CalcToken("(", 19),
        CalcToken("c", 20),
        CalcToken(")", 21),
        CalcToken(")", 22),
    };

    const char *text = "b+z*(x^3.14e+6-sqrt(c))";
    CalcScanner scanner(text);
    std::vector<CalcToken> result;

    while (const CalcToken* token = scanner.getNextToken())
    {
        //printf("Calc_ScannerTest:  offset=%d, token='%s'\n", token->offset, token->text.c_str());
        result.push_back(*token);
    }

    const int n = static_cast<int>(correct.size());
    const int m = static_cast<int>(result.size());
    if (m != n)
    {
        printf("**** EXPECTED %d tokens, found %d\n", n, m);
        return Fail("Calc_ScannerTest", "incorrect number of tokens scanned.");
    }

    for (int i = 0; i < n; ++i)
    {
        if (correct[i].text != result[i].text)
        {
            printf("**** EXPECTED text '%s', found '%s'\n", correct[i].text.c_str(), result[i].text.c_str());
            return Fail("Calc_ScannerTest", "incorrect token text");
        }

        if (correct[i].offset != result[i].offset)
        {
            printf("**** EXPECTED offset %d, found %d\n", correct[i].offset, result[i].offset);
            return Fail("Calc_ScannerTest", "incorrect token offset");
        }
    }

    return Pass("Calc_ScannerTest");
}


static int Calc_ScannerWhitespace()
{
    using namespace Sapphire;

    // One final thing: make sure we handle whitespace correctly.
    const char *spacey = "abc + def";
    CalcScanner scanner(spacey);
    int count = 0;
    while (const CalcToken* token = scanner.getNextToken())
    {
        printf("Calc_ScannerWhitespace: token '%s', offset %d\n", token->text.c_str(), token->offset);
        ++count;
    }

    if (count != 3)
        return Fail("Calc_ScannerWhitespace", "Wrong number of tokens (expected 3)");

    return Pass("Calc_ScannerWhitespace");
}


static int Calc_ParseInfix(std::string infix, std::string correctFunctorNotation)
{
    using namespace Sapphire;
    std::string caller = "Calc_ParseInfix[";
    caller += infix;
    caller += "]";
    try
    {
        auto expr = CalcParseNumericExpression(infix);
        std::string f = expr->functorNotation();
        printf("Calc_ParseInfix: [%s] ==> [%s]\n", infix.c_str(), f.c_str());
        if (f != correctFunctorNotation)
        {
            printf("**** DOES NOT MATCH EXPECTED FUNCTOR: [%s]\n", correctFunctorNotation.c_str());
            return Fail(caller, "Parser error");
        }
    }
    catch (const CalcError& ex)
    {
        return Fail(caller, std::string("EXCEPTION: ") + ex.what());
    }
    return 0;
}


static int Calc_Compile(std::string infix, std::string correctPostfix)
{
    using namespace Sapphire;
    std::string caller = "Calc_Compile[";
    caller += infix;
    caller += "]";
    try
    {
        auto expr = CalcParseNumericExpression(infix);

        // postfix test
        std::string f = expr->postfixNotation();
        printf("Calc_Compile: [%s] ==> [%s]\n", infix.c_str(), f.c_str());
        if (f != correctPostfix)
        {
            printf("**** DOES NOT MATCH EXPECTED POSTFIX: [%s]\n", correctPostfix.c_str());
            return Fail(caller, "Parser error");
        }
    }
    catch (const CalcError& ex)
    {
        return Fail(caller, std::string("EXCEPTION: ") + ex.what());
    }
    return 0;
}

static int ProgChaosTest()
{
    using namespace Sapphire;

    // Raw range data:
    // RangeTest(Rossler): starting
    // vx range: -11.148710  13.874508
    // vy range: -13.203760   9.605794
    // vz range:   0.011030  33.692633

    ProgOscillator osc(
        0.01,
        -3.4423733871317674, 9.699573232290314, 0.006054606899164795,
        -1, +1,
        -1, +1,
        -1, +1,
        0.15, 0.20, 0.04
    );

    auto infix = std::vector<std::string>
    {
        "-y-z",         // vx formula
        "x + a*y",      // vy formula
        "b + z*(x-c)"   // vz formula
    };

    printf("\n");
    for (int v = 0; v < 3; ++v)     // 'v' iterates through variables 0=x, 1=y, 2=z.
    {
        std::string name = "ProgChaosTest(v=" + std::to_string(v) + ")";
        auto result = osc.compile(infix[v]);
        if (result.failure())
            return Fail(name, result.message);
        printf("compile(v%c = %s)\n", 'x' + v, infix[v].c_str());
        if (v == 2)
            result.payload.print();
    }

    if (RangeTest(osc, 0, "Rossler", 100, 0.2)) return 1;
    return Pass("ProgChaosTest");
}


static int Calc_Bytecode(std::string infix, double a, double b, double c, double correct)
{
    using namespace Sapphire;
    std::string caller = "Calc_Bytecode[";
    caller += infix;
    caller += "]";

    try
    {
        printf("\n");
        auto expr = CalcParseNumericExpression(infix);
        BytecodeProgram prog;
        prog.setVar('a', a);
        prog.setVar('b', b);
        prog.setVar('c', c);
        prog.compile(expr);
        printf("%s: running...\n", caller.c_str());
        prog.run();
        prog.print();
        if (prog.outputs.size() != 1)
            return Fail(caller, "Expected 1 output, found " + std::to_string(static_cast<int>(prog.outputs.size())));
        const double answer = prog.reg.at(prog.outputs.at(0));
        const double diff = std::abs(answer - correct);
        printf("%s: answer=%0.6lg, correct=%0.6lg, diff=%g\n", caller.c_str(), answer, correct, diff);
        if (diff > 1.0e-12)
            return Fail(caller, "Excessive numeric error in calculation.");
        return Pass(caller);
    }
    catch (const CalcError& ex)
    {
        return Fail(caller, std::string("EXCEPTION: ") + ex.what());
    }
}


static int CalculatorTest()
{
    constexpr double a = 2;
    constexpr double b = 3;
    constexpr double c = 5;

    return
        Calc_Postfix() ||
        Calc_ScannerTest() ||
        Calc_ScannerWhitespace() ||
        Calc_ParseInfix("b + z*(x - c)", "+(b, *(z, -(x, c)))") ||
        Calc_ParseInfix("x^3", "^(x, 3)") ||
        Calc_ParseInfix("x^a^(b+c)", "^(x, ^(a, +(b, c)))") ||      // ^ is right-associative
        Calc_ParseInfix("x*a*(b+c)", "*(*(x, a), +(b, c))") ||      // * is left-associative
        Calc_ParseInfix("+x", "x") ||       // unary positive is "optimized out"
        Calc_ParseInfix("-x", "-(x)") ||    // unary negative
        Calc_Compile("-x", "xN") ||         // postfix unary negative needs a different symbol
        Calc_Compile("b+z*(x-c)", "bzxc-*+") ||
        Calc_Compile("(f+b)/2.718", "fb+{2.718}/") ||
        Calc_Bytecode("a-b", a, b, c, a-b) ||
        Calc_Bytecode("a*(b+c) + (a+b)*c", a, b, c, a*(b+c) + (a+b)*c) ||
        Calc_Bytecode("a^3+b^2", a, b, c, a*a*a + b*b) ||
        Calc_Bytecode("(a+b+c)^4", a, b, c, Sapphire::FourthPower(a+b+c)) ||
        Calc_Bytecode("a/7.7 + b/9.2 - c/11.5", a, b, c, a/7.7 + b/9.2 - c/11.5) ||
        Calc_Bytecode("a/-2+(b/(-3))", a, b, c, a/(-2) + b/(-3)) ||
        Calc_Bytecode("(c-3.14)/(2/3 + 77.9)", a, b, c, (c-3.14)/(2.0/3.0 + 77.9)) ||
        Calc_Bytecode("a^5", a, b, c, std::pow(a, 5.0)) ||
        Calc_Bytecode("a^6", a, b, c, std::pow(a, 6.0)) ||
        Calc_Bytecode("a^7", a, b, c, std::pow(a, 7.0)) ||
        Calc_Bytecode("a^8", a, b, c, std::pow(a, 8.0)) ||
        Calc_Bytecode("a^9", a, b, c, std::pow(a, 9.0)) ||
        Calc_Bytecode("a^9 + b^8 + c^(3+4) + a^6 + b^5", a, b, c, std::pow(a,9.0) + std::pow(b,8.0) + std::pow(c,7.0) + std::pow(a,6.0) + std::pow(b,5.0)) ||
        ProgChaosTest()
    ;
}


//---------------------------------------------------------------------------------------


static int TubeUnitTest_Case(float sampleRate, float rootFrequency)
{
    const std::string caller =
        "TubeUnitTest(rate=" + std::to_string(static_cast<int>(sampleRate)) +
        ", root=" + std::to_string(static_cast<int>(rootFrequency)) + ")";

    try
    {
        Sapphire::TubeUnitEngine engine;
        engine.setSampleRate(sampleRate);
        engine.setRootFrequency(rootFrequency);
        engine.setAirflow(1.0f);

        float peak = 0;
        const int nsamples = static_cast<int>(sampleRate);
        for (int i = 0; i < nsamples; ++i)
        {
            float left, right;
            engine.process(left, right, 0.0f, 0.0f);
            if (!std::isfinite(left) || !std::isfinite(right))
                return Fail(caller, "Non-finite output at sample " + std::to_string(i));
            peak = std::max({peak, std::abs(left), std::abs(right)});
        }

        if (peak <= 0)
            return Fail(caller, "The output is silent.");

        return Pass(caller);
    }
    catch (const std::exception& ex)
    {
        return Fail(caller, std::string("EXCEPTION: ") + ex.what());
    }
}


static int TubeUnitTest_Stability(float sampleRate)
{
    // Use the same settings as a freshly initialized Tube Unit module.
    // Without the limiter, the raw output must stay at a reasonable level.
    // At low sample rates, the mouth pressure used to blow up, with peaks in the thousands.
    const std::string caller = "TubeUnitTest_Stability(rate=" + std::to_string(static_cast<int>(sampleRate)) + ")";

    Sapphire::TubeUnitEngine engine;
    engine.setSampleRate(sampleRate);
    engine.setAgcEnabled(false);
    engine.setAirflow(1.0f);
    engine.setRootFrequency(26.5f);
    engine.setReflectionDecay(0.5f);
    engine.setReflectionAngle(M_PI * 0.1f);
    engine.setSpringConstant(0.5f);
    engine.setBypassWidth(6.0f);
    engine.setBypassCenter(5.0f);
    engine.setVortex(0.0f);

    float peak = 0;
    const int nsamples = static_cast<int>(4 * sampleRate);
    for (int i = 0; i < nsamples; ++i)
    {
        float left, right;
        engine.process(left, right, 0.0f, 0.0f);
        if (!std::isfinite(left) || !std::isfinite(right))
            return Fail(caller, "Non-finite output at sample " + std::to_string(i));
        peak = std::max({peak, std::abs(left), std::abs(right)});
    }

    printf("%s: peak = %g\n", caller.c_str(), peak);
    if (peak < 0.1f || peak > 5.0f)
        return Fail(caller, "Peak output level is out of range.");

    return Pass(caller);
}


static double TubeUnitTest_Rms(Sapphire::TubeUnitEngine& engine, int nsamples)
{
    double sum = 0;
    for (int i = 0; i < nsamples; ++i)
    {
        float left, right;
        engine.process(left, right, 0.0f, 0.0f);
        sum += static_cast<double>(left) * left;
    }
    return std::sqrt(sum / nsamples);
}


static int TubeUnitTest_RateChange(float oldRate, float newRate)
{
    // Changing the sample rate must silence the waves stored in the delay lines.
    // Setting the same sample rate again must leave them alone.
    const std::string caller =
        "TubeUnitTest_RateChange(" + std::to_string(static_cast<int>(oldRate)) +
        ", " + std::to_string(static_cast<int>(newRate)) + ")";

    Sapphire::TubeUnitEngine engine;
    engine.setAgcEnabled(false);
    engine.setSampleRate(oldRate);
    engine.setAirflow(1.0f);
    engine.setRootFrequency(26.5f);
    engine.setReflectionAngle(M_PI * 0.1f);
    engine.setSpringConstant(0.5f);
    engine.setBypassWidth(6.0f);
    engine.setBypassCenter(5.0f);

    TubeUnitTest_Rms(engine, static_cast<int>(2 * oldRate));    // let the sound settle
    const double before = TubeUnitTest_Rms(engine, static_cast<int>(oldRate / 4));

    engine.setSampleRate(oldRate);
    const double same = TubeUnitTest_Rms(engine, static_cast<int>(oldRate / 4));

    engine.setSampleRate(newRate);
    const double after = TubeUnitTest_Rms(engine, static_cast<int>(newRate / 40));

    printf("%s: RMS before=%g, same rate=%g, after=%g\n", caller.c_str(), before, same, after);
    if (same < 0.8 * before)
        return Fail(caller, "Setting the same sample rate changed the sound.");
    if (after > 0.5 * before)
        return Fail(caller, "The delay lines were not silenced.");

    return Pass(caller);
}


static int TubeUnitTest()
{
    // The ROOT knob goes up to 1024 Hz. At low sample rates, the tube is then
    // so short that it needs special care to fill the interpolator window.
    return
        TubeUnitTest_Case(11025.0f, 1024.0f) ||
        TubeUnitTest_Case(22050.0f, 1002.0f) ||
        TubeUnitTest_Case(22050.0f, 1003.0f) ||
        TubeUnitTest_Case(22050.0f, 1024.0f) ||
        TubeUnitTest_Case(44100.0f, 1024.0f) ||
        TubeUnitTest_Stability(11025.0f) ||
        TubeUnitTest_Stability(12000.0f) ||
        TubeUnitTest_Stability(16000.0f) ||
        TubeUnitTest_Stability(22050.0f) ||
        TubeUnitTest_Stability(44100.0f) ||
        TubeUnitTest_RateChange(44100.0f, 48000.0f) ||
        TubeUnitTest_RateChange(48000.0f, 96000.0f) ||
        TubeUnitTest_RateChange(96000.0f, 44100.0f) ||
        Pass("TubeUnitTest")
    ;
}


//---------------------------------------------------------------------------------------
