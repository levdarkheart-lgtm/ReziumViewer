// Rezium Viewer, 2026. Licensed under the GNU LGPL version 2.1 only.
#pragma once

#include "lluuid.h"
#include <algorithm>
#include <unordered_map>

namespace ALPortrait
{
// Track requests by the immutable photo ID. The texture list stays the
// sole owner of idle pixels and can still release them under pressure.
class Recent
{
public:
    static constexpr size_t capacity = 64;

    void requested(const LLUUID& id)
    {
        if (id.isNull()) return;
        auto& stamp = mRequests[id];
        stamp = ++mSequence;
        if (mRequests.size() > capacity)
        {
            // Eviction work only on a new request at capacity, never a draw.
            mRequests.erase(std::min_element(mRequests.begin(), mRequests.end(),
                [](const auto& a, const auto& b) { return a.second < b.second; }));
        }
    }

    bool keep(const LLUUID& id, S32 width, S32 height, F32 idle_seconds, bool pressure) const
    {
        return !pressure && idle_seconds < 600.f &&
               width > 0 && height > 0 && width <= 128 && height <= 128 &&
               mRequests.contains(id);
    }

    void clear()
    {
        mRequests.clear();
        mSequence = 0;
    }

private:
    std::unordered_map<LLUUID, U64> mRequests;
    U64 mSequence = 0;
};
}
