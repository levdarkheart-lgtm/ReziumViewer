// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include <algorithm>
#include <optional>

namespace ALLogin
{
// A presentation context can be invalidated many times during the fade.
// That changes whether we may reveal the world, not the work already done.
class SignInProgress
{
public:
    void begin() { mPercent = 0.f; }
    void end() { mPercent.reset(); }
    void worldPresented() { mPercent = 100.f; }
    bool entering() const { return mPercent == 100.f; }

    float advance(float percent)
    {
        if (!mPercent) return percent; // The same widget also displays logout.
        *mPercent = std::max(*mPercent, std::min(percent, 99.f));
        return *mPercent;
    }

private:
    std::optional<float> mPercent;
};

inline float precacheFraction(float elapsed)
{
    // An unusually slow avatar can outlast the nominal precache delay.
    return .60f + .30f * std::clamp(elapsed, 0.f, 1.f);
}
}
