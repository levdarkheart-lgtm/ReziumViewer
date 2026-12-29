/**
 * @file alwaternormalpair.h
 * @brief Publish water normals together at the water field frame boundary.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include <algorithm>
#include <initializer_list>

// A fetched texture can exist for many frames before it owns a native image.
// Keep owning texture handles here, never a borrowed GPU pointer. A single
// normal uses both sampler slots with zero blend, as for a fixed environment.
template<class Handle>
struct ALWaterNormalPair
{
    Handle current{};
    Handle next{};
    float blend = 0.f;

    template<class Resident>
    void update(const Handle& a, const Handle& b, float factor, Resident resident)
    {
        const bool first_ready = resident(a);
        const bool second_ready = a == b ? first_ready : resident(b);
        if (first_ready && second_ready)
        {
            current = a;
            next = b;
            blend = a == b ? 0.f : factor;
            return;
        }

        // A transition can start with one ready endpoint, or with neither
        // after teleport. Never blend an incoming map with an unrelated map
        // from the previous environment.
        if (first_ready || second_ready)
        {
            current = first_ready ? a : b;
        }
        else if (!resident(current))
        {
            current = resident(next) ? next : Handle{};
        }
        else if (current != next && resident(next))
        {
            return;
        }
        next = current;
        blend = 0.f;
    }
};

// Give the two active, decoded water endpoints a turn immediately after
// the admitted FIFO head. No other request changes relative order. A grant
// cannot renew until its entire prefix has drained, including on retries.
class ALWaterUploadTurn
{
public:
    template<class Queue, class Image>
    unsigned grant(Queue& queue, Image* first, Image* second)
    {
        if (mRemaining || queue.size() < 3 || (!first && !second)) return 0;
        auto next = queue.begin() + 1;
        unsigned moved = 0;
        for (auto* image : {first, second})
        {
            if (!image || queue.front().get() == image) continue;
            const auto found = std::find_if(next, queue.end(),
                [image](const auto& entry) { return entry.get() == image; });
            if (found == queue.end()) continue;
            if (found != next)
            {
                std::rotate(next, found, found + 1);
                ++moved;
            }
            ++next;
        }
        if (moved) mRemaining = static_cast<unsigned>(next - queue.begin());
        return moved;
    }
    void popped() noexcept { if (mRemaining) --mRemaining; }

private:
    unsigned mRemaining = 0;
};
