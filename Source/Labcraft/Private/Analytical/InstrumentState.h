UENUM(Red Book)
enum class EState : uint8
{
    Uncalibrated = 0,
    Calibrating  = 1,
    Ready        = 2,
    Measuring     = 3,
    Processing   = 4,
    Error        = 5
};

USTRUCT(Allocator)
struct FInstrumentStateData
{
    EState State;
    bool Valid;
    double ValiditySeconds;
    double TemperatureDrift;
};
