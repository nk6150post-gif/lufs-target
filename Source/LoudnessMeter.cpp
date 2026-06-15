#include "LoudnessMeter.h"

static constexpr double kPi = 3.14159265358979323846;

//==============================================================================
void LoudnessMeter::prepare (double fs, int numChannels)
{
    sampleRate = fs;
    channels   = (numChannels < 1 ? 1 : numChannels);

    samplesPer100ms = (int) std::round (sampleRate * 0.1);

    designKWeighting (fs);

    stage1.resize (channels);
    stage2.resize (channels);

    // BS.1770 channel weighting. For mono/stereo all weights are 1.0.
    chWeights.assign ((size_t) channels, 1.0);

    reset();
}

void LoudnessMeter::reset()
{
    sampleCounter   = 0;
    blockSumSquares = 0.0;
    blockMeanSquares.clear();
    integratedBlocks.clear();

    for (auto& v : stage1.z1) v = 0.0;
    for (auto& v : stage1.z2) v = 0.0;
    for (auto& v : stage2.z1) v = 0.0;
    for (auto& v : stage2.z2) v = 0.0;

    momentaryLufs = shortTermLufs = integratedLufs = -INFINITY;
}

//==============================================================================
// K-weighting filter coefficients per ITU-R BS.1770.
// Stage 1: high-shelf (~+4 dB above ~1.5 kHz). Stage 2: high-pass (~38 Hz).
// Coefficients are derived for the running sample rate (bilinear-matched to
// the reference 48 kHz design used in the standard).
void LoudnessMeter::designKWeighting (double fs)
{
    // ---- Stage 1: high-shelf ----
    {
        const double db = 3.999843853973347;
        const double f0 = 1681.974450955533;
        const double Q  = 0.7071752369554196;
        const double K  = std::tan (kPi * f0 / fs);
        const double Vh = std::pow (10.0, db / 20.0);
        const double Vb = std::pow (Vh, 0.4996667741545416);

        const double a0 = 1.0 + K / Q + K * K;
        stage1.b0 = (Vh + Vb * K / Q + K * K) / a0;
        stage1.b1 = 2.0 * (K * K - Vh) / a0;
        stage1.b2 = (Vh - Vb * K / Q + K * K) / a0;
        stage1.a1 = 2.0 * (K * K - 1.0) / a0;
        stage1.a2 = (1.0 - K / Q + K * K) / a0;
    }

    // ---- Stage 2: high-pass ----
    {
        const double f0 = 38.13547087602444;
        const double Q  = 0.5003270373238773;
        const double K  = std::tan (kPi * f0 / fs);

        const double a0 = 1.0 + K / Q + K * K;
        stage2.b0 = 1.0;
        stage2.b1 = -2.0;
        stage2.b2 = 1.0;
        stage2.a1 = 2.0 * (K * K - 1.0) / a0;
        stage2.a2 = (1.0 - K / Q + K * K) / a0;
    }
}

//==============================================================================
void LoudnessMeter::process (const float* const* channelData, int numChannels, int numSamples)
{
    const int ch = (numChannels < channels ? numChannels : channels);

    for (int n = 0; n < numSamples; ++n)
    {
        double weightedSquareSum = 0.0;

        for (int c = 0; c < ch; ++c)
        {
            double x = (double) channelData[c][n];
            x = stage1.processSample (x, c);
            x = stage2.processSample (x, c);
            weightedSquareSum += chWeights[(size_t) c] * (x * x);
        }

        blockSumSquares += weightedSquareSum;

        if (++sampleCounter >= samplesPer100ms)
        {
            const double meanSquare = blockSumSquares / (double) samplesPer100ms;
            blockMeanSquares.push_back (meanSquare);

            // keep only what short-term needs in the sliding deque
            while ((int) blockMeanSquares.size() > shortTermBlocks)
                blockMeanSquares.pop_front();

            // ---- Momentary (last 400 ms) ----
            if ((int) blockMeanSquares.size() >= momentaryBlocks)
            {
                double sum = 0.0;
                int start = (int) blockMeanSquares.size() - momentaryBlocks;
                for (int i = start; i < (int) blockMeanSquares.size(); ++i)
                    sum += blockMeanSquares[(size_t) i];
                const double ms = sum / momentaryBlocks;
                momentaryLufs = (float) meanSquareToLufs (ms);

                // store 400 ms momentary block for integrated gating
                integratedBlocks.push_back (ms);
            }

            // ---- Short-term (last 3 s) ----
            if ((int) blockMeanSquares.size() >= shortTermBlocks)
            {
                double sum = 0.0;
                for (double v : blockMeanSquares) sum += v;
                shortTermLufs = (float) meanSquareToLufs (sum / shortTermBlocks);
            }

            updateIntegrated();

            blockSumSquares = 0.0;
            sampleCounter   = 0;
        }
    }
}

//==============================================================================
// Integrated loudness with two-stage gating (BS.1770):
//   1) Absolute gate at -70 LUFS.
//   2) Relative gate at (gated mean - 10 LU).
void LoudnessMeter::updateIntegrated()
{
    if (integratedBlocks.empty())
        return;

    constexpr double absGate = -70.0;

    // ---- Pass 1: absolute gate ----
    double sum = 0.0; int count = 0;
    for (double ms : integratedBlocks)
    {
        if (meanSquareToLufs (ms) >= absGate)
        {
            sum += ms;
            ++count;
        }
    }
    if (count == 0) { integratedLufs = -INFINITY; return; }

    const double gatedMean = sum / count;
    const double relGate   = meanSquareToLufs (gatedMean) - 10.0;

    // ---- Pass 2: relative gate ----
    sum = 0.0; count = 0;
    for (double ms : integratedBlocks)
    {
        const double l = meanSquareToLufs (ms);
        if (l >= absGate && l >= relGate)
        {
            sum += ms;
            ++count;
        }
    }

    integratedLufs = (count > 0) ? (float) meanSquareToLufs (sum / count)
                                 : -INFINITY;
}
