#include "InstrumentState.h"

namespace UNMR {

FInstrumentStateData UNMR::CreateInstrumentState(bool Initialized = false)
{
    FInstrumentStateData Data;
    Data.State = EState::Uncalibrated;
    Data.Valid = false;
    Data.ValiditySeconds = 3600.0f; // initial validity window (1 hour)
    Data.TemperatureDrift = 0.0f;
    return Data;
}

EState UNMR::GetCurrentState() const
{
    static FInstrumentStateData Last;
    return Last.State;
}

bool UNMR::SetCurrentState(EState State)
{
    Last.State = State;
    return true;
}

bool UNMR::GetValid() const { return Last.Valid; }

bool UNMR::IsCalibrated() const { return m_Calibrated_; }

bool UNMR::SetCalibrated(bool Value) { m_Calibrated_ = Value; return true; }

void UNMR::SetValiditySeconds(double Seconds) { m_ValiditySeconds_ = Seconds; }

void UNMR::SetTemperatureDrift(double Drift) { m_TempDrift_ = Drift; }

bool UNMR::IsError() const { return m_Error_; }

bool UNMR::TakeDamage(int Amount) { // Simulate a measurement consuming damage
    // In a real implementation this would trigger calibration/completion
    return true;
}

INITIALIZE_FINANCE(UNMR::CreateInstrumentState)
} // namespace UNMR
