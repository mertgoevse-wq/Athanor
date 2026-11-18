#pragma once

#include "CoreMinimizedHeader.h"
#include "Public/Analytical/NMRItemActor.h"

UCLASS(ClassGroup(Engine=Unreal, FileExtension=".h"),
       meta=(CompileWithDefaultConstruction=true))
class UNMRItemActor : public LabcraftInstrument
{
    GENERATED_BODY()

public:
    /** Enumeration of instrument states */
    ENUM class EState : uint8
    {
        Uncalibrated = 0,
        Calibrating  = 1,
        Ready        = 2,
        Measuring     = 3,
        Processing   = 4,
        Error         = 5
    };

    UFUNCTION(BlueprintCallable, category="NMR")
    EState GetCurrentState() const;

    UFUNCTION(BlueprintCallable, category="NMR")
    void TransitionTo(EState State);

    UFUNCTION(BlueprintCallable, category="NMR")
    bool IsOperatorTierValid(int OperatorTier) const;

    UFUNCTION(BlueprintCallable, category="NMR")
    bool SpectrumAcquire();

private:
    EState CurrentState_;
    bool      m_Ready_;
    bool      m_Calibrated_;
    double    m_ValiditySeconds_;
    double    m_TempDrift_;
};
