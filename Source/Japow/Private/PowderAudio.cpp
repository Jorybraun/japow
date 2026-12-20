#include "PowderAudio.h"
#include "Sound/SoundWaveProcedural.h"

UPowderAudio::UPowderAudio(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bAutoActivate = false;
    bAllowSpatialization = false;
}

void UPowderAudio::Advance(const JapowSim::SkiMotion& Motion, const JapowSim::SnowField& Snow, float StepSeconds)
{
    Synth.Advance(Motion, Snow, StepSeconds);
}

void UPowderAudio::UpdatePlayback(bool bMoving)
{
    using FRenderer = JapowSim::PowderAudioSynth;
    if (!bMoving)
    {
        if (Wave)
        {
            Stop();
            SetSound(nullptr);
            Wave = nullptr;
            Synth = FRenderer{};
        }
        return;
    }

    if (!Wave)
    {
        Wave = NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(FRenderer::SampleRate, false);
        Wave->NumChannels = FRenderer::Channels;
        Wave->Duration = INDEFINITELY_LOOPING_DURATION;
        SetSound(Wave);
    }

    // Follow device consumption, including during slow motion. Bound both the
    // queued latency and the amount of catch-up work after a long frame.
    FRenderer::Block Stereo;
    constexpr int32 BlockBytes = sizeof(Stereo);
    constexpr int32 BufferBytes = 6 * BlockBytes;
    int32 Available = Wave->GetAvailableAudioByteCount();
    while (Available + BlockBytes <= BufferBytes)
    {
        Synth.Render(Stereo);
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Stereo), BlockBytes);
        Available += BlockBytes;
    }
    if (!IsPlaying())
    {
        Play();
    }
}
