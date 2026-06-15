#pragma once

#include <vector>
#include <deque>
#include <cmath>

//==============================================================================
//  LoudnessMeter
//  Implements ITU-R BS.1770-4 / EBU R128 loudness measurement:
//    - K-weighting (two-stage: high-shelf + high-pass)
//    - Momentary  (400 ms sliding window)
//    - Short-term (3 s sliding window)
//    - Integrated (gated: -70 LUFS absolute gate + -10 LU relative gate)
//
//  Channel weights follow BS.1770 (L/R/C = 1.0, surround = 1.41).
//  This class is real-time safe after prepare() (no allocations in process()).
//==============================================================================
class LoudnessMeter
{
public:
    LoudnessMeter() = default;

    void prepare (double sampleRate, int numChannels);
    void reset();

    // Feed one block of audio (deinterleaved channel pointers).
    void process (const float* const* channelData, int numChannels, int numSamples);

    float getMomentaryLufs()  const { return momentaryLufs;  }
    float getShortTermLufs()  const { return shortTermLufs;  }
    float getIntegratedLufs() const { return integratedLufs; }

private:
    //--- Biquad used for the two K-weighting stages -----------------------------
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        // per-channel state
        std::vector<double> z1, z2;

        void resize (int ch) { z1.assign ((size_t) ch, 0.0); z2.assign ((size_t) ch, 0.0); }

        inline double processSample (double x, int ch)
        {
            double y = b0 * x + z1[(size_t) ch];
            z1[(size_t) ch] = b1 * x - a1 * y + z2[(size_t) ch];
            z2[(size_t) ch] = b2 * x - a2 * y;
            return y;
        }
    };

    void designKWeighting (double fs);

    // Compute mean-square (channel-weighted) loudness of a window of blocks.
    static double meanSquareToLufs (double meanSquare)
    {
        if (meanSquare <= 0.0) return -INFINITY;
        return -0.691 + 10.0 * std::log10 (meanSquare);
    }

    double sampleRate = 48000.0;
    int    channels   = 2;

    Biquad stage1, stage2;          // K-weighting filters
    std::vector<double> chWeights;  // BS.1770 channel weights

    // We accumulate energy into 100 ms "blocks"; windows are made of these.
    int    samplesPer100ms = 4800;
    int    sampleCounter    = 0;
    double blockSumSquares  = 0.0;  // running sum of weighted squares in current 100 ms

    std::deque<double> blockMeanSquares;   // history of 100 ms block mean-squares
    static constexpr int momentaryBlocks  = 4;   // 400 ms  = 4 x 100 ms
    static constexpr int shortTermBlocks  = 30;  // 3000 ms = 30 x 100 ms

    // For integrated measurement we keep every gated block's mean-square.
    std::vector<double> integratedBlocks;  // 400 ms momentary blocks for gating

    float momentaryLufs  = -INFINITY;
    float shortTermLufs  = -INFINITY;
    float integratedLufs = -INFINITY;

    void updateIntegrated();
};
