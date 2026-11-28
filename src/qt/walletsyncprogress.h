// Copyright (c) 2026 The wallet developers
// Distributed under the MIT software license; see COPYING.
#ifndef BITCOIN_QT_WALLETSYNCPROGRESS_H
#define BITCOIN_QT_WALLETSYNCPROGRESS_H
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <utility>

// Display-only estimates. Never changes the node's synchronization decisions.
namespace WalletSync {
inline double fraction(int height, int target, double verification)
{
    const double value = target > 0 && height >= 0 && height <= target
        ? double(height) / target : verification;
    return std::isfinite(value) ? std::max(0.0, std::min(0.999, value)) : 0.0;
}
class Rate {
    std::deque<std::pair<int64_t, int>> samples;
public:
    void observe(int64_t ms, int height)
    {
        if (height < 0) { samples.clear(); return; }
        if (!samples.empty() && (ms < samples.back().first || height < samples.back().second)) samples.clear();
        if (samples.empty() || height > samples.back().second) samples.emplace_back(ms, height);
        while (samples.size() > 2 && (samples.size() > 120 || ms - samples.front().first > 300000)) samples.pop_front();
    }
    bool stalled(int64_t ms) const { return !samples.empty() && ms - samples.back().first >= 30000; }
    double blocksPerSecond(int64_t ms) const
    {
        if (samples.size() < 2 || stalled(ms)) return 0;
        const int64_t dt = samples.back().first - samples.front().first;
        return dt >= 5000 ? (samples.back().second - samples.front().second) * 1000.0 / dt : 0;
    }
    int64_t secondsLeft(int64_t ms, int height, int target) const
    {
        const double rate = blocksPerSecond(ms);
        if (height < 0 || target <= height || rate <= 0) return -1;
        const double seconds = (double(target) - height) / rate;
        return std::isfinite(seconds) && seconds <= 315360000 ? std::max<int64_t>(1, std::ceil(seconds)) : -1;
    }
};
}
#endif
