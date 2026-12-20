#pragma once

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "PowderAudioSynth.h"
#include "PowderAudio.generated.h"

class USoundWaveProcedural;

UCLASS()
class UPowderAudio : public UAudioComponent
{
    GENERATED_BODY()

public:
    UPowderAudio(const FObjectInitializer& ObjectInitializer);

    // Game thread: advance after each physics step, then refill once per frame,
    // including paused frames. The audio thread only reads queued PCM.
    void Advance(const JapowSim::SkiMotion& Motion, const JapowSim::SnowField& Snow, float StepSeconds);
    void UpdatePlayback(bool bMoving);

private:
    JapowSim::PowderAudioSynth Synth;
    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> Wave;
};
