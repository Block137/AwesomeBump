#ifndef AUTOLEVELS_H
#define AUTOLEVELS_H

// Auto levels for Color levels (with "Levels" normalization on, Details = 0).
//
// Finds the linear mapping  out = clamp(0.5 + a*(h - c), 0, 1)  such that
//   * at most topPercent    % of the pixels end up at 1.0,
//   * at most bottomPercent % of the pixels end up at 0.0,
//   * the average of the result is 0.5,
// and expresses it with Color levels' Min. value, Max. value and Offset.
// One of the two percentages is met exactly; the other side clips less.
// A linear mapping has only two degrees of freedom, so all three targets
// can't be exact at once. The scale a is kept >= 1 because Min./Max. lie in
// [0,1] (Max. - Min. <= 1); when that limit is hit, the clip limits are kept
// and the average lands as close to 0.5 as they allow.

#include <vector>
#include <algorithm>
#include <cmath>

struct AutoLevelsResult {
    float minValue;
    float maxValue;
    float offset;
};

inline AutoLevelsResult computeAutoLevels(std::vector<float> h, float topPercent, float bottomPercent){
    AutoLevelsResult r = {0.0f, 1.0f, 0.0f};
    if(h.size() < 2) return r;

    auto percentile = [&h](double p){
        size_t k = (size_t)std::floor(std::max(0.0, std::min(1.0, p)) * (h.size() - 1));
        std::nth_element(h.begin(), h.begin() + k, h.end());
        return (double)h[k];
    };
    double pLo = percentile(bottomPercent / 100.0);
    double pHi = percentile(1.0 - topPercent / 100.0);
    double hMin = *std::min_element(h.begin(), h.end());
    double hMax = *std::max_element(h.begin(), h.end());
    if(hMax - hMin < 1e-9) return r;                    // flat image: nothing to do

    auto clampedMean = [&h](double a, double c){
        double s = 0.0;
        for(float v : h) s += std::min(1.0, std::max(0.0, 0.5 + a * (v - c)));
        return s / h.size();
    };

    const double eps = 1e-9;
    double c = 0.0;
    for(float v : h) c += v;
    c /= h.size();
    double a = 1.0;
    for(int round = 0; round < 4; round++){
        // largest scale that clips no more than the requested percentages
        double aTop    = (pHi - c > eps) ? 0.5 / (pHi - c) : 1e9;
        double aBottom = (c - pLo > eps) ? 0.5 / (c - pLo) : 1e9;
        a = std::max(1.0, std::min(aTop, aBottom));
        if(a > 1e6) a = 1e6;
        // centre so that the clamped result averages 0.5 (mean falls as c rises)
        double lo = hMin - 1.0, hi = hMax + 1.0;
        for(int i = 0; i < 40; i++){
            double mid = 0.5 * (lo + hi);
            if(clampedMean(a, mid) > 0.5) lo = mid; else hi = mid;
        }
        c = 0.5 * (lo + hi);
    }
    // The clip limits win over the average: keep c where neither side clips
    // more than asked (matters when the scale is held at its minimum of 1).
    c = std::min(std::max(c, pHi - 0.5 / a), pLo + 0.5 / a);

    // out = a*h + b  ->  Min./Max./Offset, keeping Min., Max. inside [0,1]
    double b     = 0.5 - a * c;
    double span  = 1.0 / a;                              // Max. - Min.
    double lowIn = c - 0.5 * span;                       // input mapped to 0.0
    double mn    = std::min(std::max(lowIn, 0.0), 1.0 - span);
    r.minValue = (float)mn;
    r.maxValue = (float)(mn + span);
    r.offset   = (float)std::max(-1.0, std::min(1.0, b + a * mn));
    return r;
}

#endif // AUTOLEVELS_H
