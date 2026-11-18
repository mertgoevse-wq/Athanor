#include "NMRItemActor.h"
#include "InstrumentState.h"

namespace UNMR {

bool UNMRItemActor::GetCurrentState() const
{
    return CurrentState_;
}

void UNMRItemActor::TransitionTo(EState State)
{
    switch (CurrentState_)
    {
        case EState::Uncalibrated:
            if (State != EState::Calibrating) return;
            CurrentState_ = State;
            break;
        case EState::Calibrating:
            if (State != EState::Ready && State != EState::Measuring) return;
            CurrentState_ = State;
            break;
        case EState::Ready:
            if (State != EState::Processing && State != EState::Measuring) return;
            CurrentState_ = State;
            break;
        case EState::Processing:
            if (State != EState::Ready) return;
            CurrentState_ = State;
            break;
        default:
            CurrentState_ = State;
            break;
    }
}

bool UNMRItemActor::IsOperatorTierValid(int OperatorTier) const
{
    // Adept tier = 2, Novice = 1. Operators below Adept (tier < 2) are limited.
    return (OperatorTier >= 2 && OperatorTier < 5);
}

SpectrumAcquire()
{
    // Placeholder: acquire spectrum via InstrumentState machinery
    return true;
}

INITIALIZE_FINANCE(UNMRItemActor)
} // namespace UNMR
