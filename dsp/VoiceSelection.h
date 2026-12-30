// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cstdint>

namespace dubstep {

// Select the oldest still-held instance of a note on a MIDI channel. Voice
// slot indices are reused, so slot order is not allocation order.
template <typename Allocator, int VoiceCount>
int oldestHeldVoiceForNote(const Allocator& allocator, int note, int channel,
                           const bool (&deferredNoteOff)[VoiceCount])
{
    int candidate = -1;
    uint32_t oldestOrder = 0xffffffffu;
    for (int i = 0; i < VoiceCount; ++i)
    {
        const auto& slot = allocator.slot(i);
        if (slot.active && slot.held && slot.note == note &&
            slot.channel == channel && !deferredNoteOff[i] &&
            slot.order < oldestOrder)
        {
            oldestOrder = slot.order;
            candidate = i;
        }
    }
    return candidate;
}


template <typename Allocator, int VoiceCount>
int oldestDeferredVoiceForChannel(const Allocator& allocator, int channel,
                                  const bool (&deferredNoteOff)[VoiceCount])
{
    int candidate = -1;
    uint32_t oldestOrder = 0xffffffffu;
    for (int i = 0; i < VoiceCount; ++i)
    {
        const auto& slot = allocator.slot(i);
        if (deferredNoteOff[i] && slot.active && slot.channel == channel &&
            slot.order < oldestOrder)
        {
            oldestOrder = slot.order;
            candidate = i;
        }
    }
    return candidate;
}

template <typename Allocator, int VoiceCount>
int oldestHeldVoiceForChannel(const Allocator& allocator, int channel,
                              const bool (&deferredNoteOff)[VoiceCount])
{
    int candidate = -1;
    uint32_t oldestOrder = 0xffffffffu;
    for (int i = 0; i < VoiceCount; ++i)
    {
        const auto& slot = allocator.slot(i);
        if (slot.active && slot.held && slot.channel == channel &&
            !deferredNoteOff[i] && slot.order < oldestOrder)
        {
            oldestOrder = slot.order;
            candidate = i;
        }
    }
    return candidate;
}

template <typename Allocator, int VoiceCount>
int oldestReleasableDeferredVoiceForChannel(const Allocator& allocator, int channel,
                                            const bool (&deferredNoteOff)[VoiceCount])
{
    int candidate = -1;
    uint32_t oldestOrder = 0xffffffffu;
    for (int i = 0; i < VoiceCount; ++i)
    {
        const auto& slot = allocator.slot(i);
        if (!deferredNoteOff[i] || !slot.active || !slot.held || slot.channel != channel)
            continue;
        // VoiceAllocator::noteOff() releases the oldest still-held instance
        // of a pitch. Only call it when that is exactly this deferred voice.
        int oldestHeld = -1;
        for (int j = 0; j < VoiceCount; ++j)
        {
            const auto& other = allocator.slot(j);
            if (other.active && other.held && other.note == slot.note &&
                other.channel == channel &&
                (oldestHeld < 0 || other.order < allocator.slot(oldestHeld).order))
                oldestHeld = j;
        }
        if (oldestHeld != i) continue;
        if (slot.order < oldestOrder)
        {
            oldestOrder = slot.order;
            candidate = i;
        }
    }
    return candidate;
}

} // namespace dubstep
