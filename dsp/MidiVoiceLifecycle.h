// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "ChannelSustain.h"
#include "VoiceSelection.h"

namespace dubstep {

// Channel-correct MIDI note lifecycle layered over the SDK allocator. The SDK
// allocator's sustain state is deliberately unused because it is global rather
// than channel-local. Callbacks let the plugin release/reset its DSP envelopes.
template <typename Allocator, int VoiceCount>
class MidiVoiceLifecycle
{
public:
    void reset()
    {
        sustain_.reset();
        for (bool& deferred : deferredNoteOff_) deferred = false;
    }

    int noteOn(Allocator& allocator, int note, int velocity, int channel, bool* stolen = nullptr)
    {
        const int voice = allocator.noteOn(note, velocity, stolen, channel);
        deferredNoteOff_[voice] = false;
        return voice;
    }

    template <typename Release>
    void noteOff(Allocator& allocator, int note, int channel, Release release)
    {
        if (sustain_.isDown(channel))
        {
            const int candidate = oldestHeldVoiceForNote(allocator, note, channel);
            if (candidate >= 0)
                deferredNoteOff_[candidate] = true;
            return;
        }

        const int voice = allocator.noteOff(note, channel);
        if (voice >= 0) release(voice);
        releaseDeferredNotes(allocator, channel, release);
    }

    template <typename Release, typename AllSoundOff>
    void controller(Allocator& allocator, int channel, int controller, int value,
                    Release release, AllSoundOff allSoundOff)
    {
        if (controller == 120) // All Sound Off: immediate, channel-scoped kill.
        {
            for (int i = 0; i < VoiceCount; ++i)
            {
                const auto& slot = allocator.slot(i);
                if (!slot.active || slot.channel != channel) continue;
                allSoundOff(i);
                deferredNoteOff_[i] = false;
                allocator.voiceFinished(i);
            }
        }
        else if (controller == 123) // All Notes Off behaves like key releases.
        {
            releaseChannelNotes(allocator, channel, release);
        }
        else if (controller == 64 && sustain_.update(channel, value))
        {
            releaseDeferredNotes(allocator, channel, release);
        }
        else if (controller == 121 && sustain_.update(channel, 0))
        {
            // Reset All Controllers releases this channel's sustain-held notes.
            releaseDeferredNotes(allocator, channel, release);
        }
    }

    bool sustainDown(int channel) const { return sustain_.isDown(channel); }
    bool deferred(int voice) const
    {
        return voice >= 0 && voice < VoiceCount && deferredNoteOff_[voice];
    }

private:
    int oldestHeldVoiceForNote(const Allocator& allocator, int note, int channel) const
    {
        return dubstep::oldestHeldVoiceForNote(allocator, note, channel, deferredNoteOff_);
    }

    template <typename Release>
    void releaseDeferredNotes(Allocator& allocator, int channel, Release release)
    {
        for (int released = 0; released < VoiceCount; ++released)
        {
            const int candidate = dubstep::oldestReleasableDeferredVoiceForChannel(
                allocator, channel, deferredNoteOff_);
            if (candidate < 0) break;
            const int note = allocator.slot(candidate).note;
            const int voice = allocator.noteOff(note, channel);
            deferredNoteOff_[candidate] = false;
            if (voice >= 0) release(voice);
        }
    }

    template <typename Release>
    void releaseChannelNotes(Allocator& allocator, int channel, Release release)
    {
        for (int released = 0; released < VoiceCount; ++released)
        {
            const int candidate = dubstep::oldestHeldVoiceForChannel(
                allocator, channel, deferredNoteOff_);
            if (candidate < 0) break;
            const int note = allocator.slot(candidate).note;
            if (sustain_.isDown(channel))
                deferredNoteOff_[candidate] = true;
            else
            {
                const int voice = allocator.noteOff(note, channel);
                if (voice >= 0) release(voice);
            }
        }
    }

    ChannelSustain sustain_;
    bool deferredNoteOff_[VoiceCount] = {};
};

} // namespace dubstep
