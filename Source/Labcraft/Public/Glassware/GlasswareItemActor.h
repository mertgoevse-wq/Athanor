// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Physics/GlasswarePhysicsComponent.h"
#include "GlasswareItemActor.generated.h"

class UStaticMeshComponent;
class UNiagaraComponent;
class UAudioComponent;
class UTorricelliOutflowComponent;

/**
 * Standard ground-glass taper joint sizes used in laboratory glassware.
 */
UENUM(BlueprintType)
enum class EJointTaperSize : uint8
{
	None UMETA(DisplayName = "No Joint / Open Neck"),
	Joint_14_20 UMETA(DisplayName = "14/20 Microscale"),
	Joint_19_22 UMETA(DisplayName = "19/22 Medium Scale"),
	Joint_24_40 UMETA(DisplayName = "24/40 Standard Laboratory"),
	Joint_29_42 UMETA(DisplayName = "29/42 Prep Scale"),
	ThreadedGL18 UMETA(DisplayName = "GL18 Threaded Screw Cap")
};

/**
 * Gender designation for ground-glass joints (ASTM standard taper).
 */
UENUM(BlueprintType)
enum class EJointGender : uint8
{
	Male UMETA(DisplayName = "Male (Inner Ground Cone)"),
	Female UMETA(DisplayName = "Female (Outer Ground Socket)")
};

/**
 * Represents a ground-glass joint socket on a laboratory glassware item.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FApparatusJointSocket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Joint")
	FName SocketId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Joint")
	EJointTaperSize TaperSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Joint")
	EJointGender Gender;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Joint")
	FTransform RelativeTransform;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Joint")
	bool bIsOccupied;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Joint")
	TWeakObjectPtr<class AGlasswareItemActor> ConnectedPiece;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Joint")
	FName ConnectedSocketId;

	FApparatusJointSocket()
		: SocketId(NAME_None)
		, TaperSize(EJointTaperSize::Joint_24_40)
		, Gender(EJointGender::Female)
		, RelativeTransform(FTransform::Identity)
		, bIsOccupied(false)
		, ConnectedPiece(nullptr)
		, ConnectedSocketId(NAME_None)
	{
	}

	FApparatusJointSocket(const FName& InSocketId, EJointTaperSize InSize, EJointGender InGender, const FTransform& InTransform = FTransform::Identity)
		: SocketId(InSocketId)
		, TaperSize(InSize)
		, Gender(InGender)
		, RelativeTransform(InTransform)
		, bIsOccupied(false)
		, ConnectedPiece(nullptr)
		, ConnectedSocketId(NAME_None)
	{
	}

	bool CanConnectTo(const FApparatusJointSocket& Other) const
	{
		if (bIsOccupied || Other.bIsOccupied)
		{
			return false;
		}
		if (TaperSize == EJointTaperSize::None || Other.TaperSize == EJointTaperSize::None)
		{
			return false;
		}
		return (TaperSize == Other.TaperSize) && (Gender != Other.Gender);
	}
};

/**
 * Types of laboratory glassware vessels and components.
 */
UENUM(BlueprintType)
enum class EGlasswareType : uint8
{
	ErlenmeyerFlask,
	RoundBottomFlask,
	TwoNeckFlask,
	ThreeNeckFlask,
	Beaker,
	GraduatedCylinder,
	SeparatoryFunnel,
	LiebigCondenser,
	AllihnCondenser,
	GrahamCondenser,
	VigreuxColumn,
	ClaisenAdapter,
	DistillationHead,
	VacuumTakeoffAdapter,
	AdditionFunnel,
	BuchiFlaskFilter,
	SoxhletExtractor,
	RetortStand,
	SpiritBurner,
	HeatingMantle
};

/**
 * Surface substrate category for spills and chemical reactivity.
 */
UENUM(BlueprintType)
enum class ESurfaceSubstrate : uint8
{
	LabBenchChemicalResistant,
	WoodOrganic,
	LimestoneCalcite,
	GraniteRock,
	SoilWilderness,
	MetalSheet,
	LivingTissueSkin
};

/**
 * Placement stability state determined by base geometry, cork ring support, slope angle, and friction.
 */
UENUM(BlueprintType)
enum class EGlasswarePlacementStability : uint8
{
	Stable UMETA(DisplayName = "Stable (Resting Upright)"),
	StableClamped UMETA(DisplayName = "Stable Clamped (Locked to Stand)"),
	UnstableRollingTipping UMETA(DisplayName = "Unstable Rolling / Tipping (Round-Bottom Unsupported)"),
	UnstableSlopeTipping UMETA(DisplayName = "Unstable Tipping (Slope >= 15 deg)"),
	SlidingSlipping UMETA(DisplayName = "Sliding / Slipping (Slope > 18 deg Static-to-Kinetic Transition)")
};

/**
 * Structural integrity and failure threshold parameters for laboratory glassware.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FStructuralIntegrityData
{
	GENERATED_BODY()

	/** Maximum internal pressure before catastrophic hoop stress burst (atm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Structural")
	float MaxPressureAtm;

	/** Current internal pneumatic pressure (atm) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Structural")
	float CurrentInternalPressureAtm;

	/** Maximum thermal gradient delta-T across vessel wall before thermal shock fracture (deg C / K) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Structural")
	float ThermalShockDeltaTCeiling;

	/** Current vessel wall temperature (deg C) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Structural")
	float WallTemperatureC;

	/** Whether vessel has ruptured due to overpressure, thermal shock, or impact */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Structural")
	bool bIsRuptured;

	FStructuralIntegrityData()
		: MaxPressureAtm(2.5f)
		, CurrentInternalPressureAtm(1.0f)
		, ThermalShockDeltaTCeiling(160.0f)
		, WallTemperatureC(20.0f)
		, bIsRuptured(false)
	{
	}
};

/**
 * Chemical properties of liquid reagents deposited in a surface spill.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSpillChemicalData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	FString PrimaryReagent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	double VolumeL;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	double pH;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	bool bIsStrongAcid;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	bool bIsStrongBase;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	bool bIsVolatileOrganicSolvent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	bool bIsOxidizerOrNitrating;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	float FlashPointC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Chemical")
	float TemperatureC;

	FSpillChemicalData()
		: PrimaryReagent(TEXT("Water"))
		, VolumeL(0.1)
		, pH(7.0)
		, bIsStrongAcid(false)
		, bIsStrongBase(false)
		, bIsVolatileOrganicSolvent(false)
		, bIsOxidizerOrNitrating(false)
		, FlashPointC(100.0f)
		, TemperatureC(20.0f)
	{
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnGlasswareFractureEvent, class AGlasswareItemActor*, FracturedPiece, const FVector&, FractureLocation, const FString&, FractureReason);

/**
 * Physical interactive glassware actor deployable in lab facilities or open-world terrain.
 */
UCLASS()
class LABCRAFT_API AGlasswareItemActor : public AActor
{
	GENERATED_BODY()

public:
	AGlasswareItemActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Components")
	TObjectPtr<UStaticMeshComponent> GlasswareMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Components")
	TObjectPtr<UGlasswarePhysicsComponent> PhysicsComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Components")
	TObjectPtr<UTorricelliOutflowComponent> OutflowComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Properties")
	EGlasswareType GlasswareType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Properties")
	EJointTaperSize MainJointSize;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Properties")
	bool bIsDeployedOnTerrain;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Properties")
	bool bIsClampedToStand;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Properties")
	float MaxStabilitySlopeAngle;

	/** Tare mass of the empty glassware in kilograms */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Mass")
	double TareMassKg;

	/** Geometric centroid / Center-of-Mass of tare glassware in local mesh coordinates (UU / cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Mass")
	FVector TareCoMLocalUU;

	/** Liquid density in kg/L (water = 1.0 kg/L) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Mass")
	double LiquidDensityKg_L;

	/** Overall vessel height in meters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Geometry")
	double VesselHeightM;

	/** Whether round-bottom vessel is resting in an elastomeric cork support ring */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Placement")
	bool bIsCorkRingSupported;

	/** Throttle interval for Chaos physics Center-of-Mass and inertia updates (0.1 s = 10 Hz) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Physics")
	float CoMUpdateIntervalS;

	/** Current composite Center-of-Mass in local coordinates (UU / cm) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Telemetry")
	FVector CurrentCompositeCoMLocal;

	/** Current total mass (tare + liquid) in kilograms */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Telemetry")
	float CurrentTotalMassKg;

	/** Current placement stability regime */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Telemetry")
	EGlasswarePlacementStability PlacementStabilityState;

	/** Maximum slope angle (degrees) for stable flat-bottom vessel resting without tipping (< 15 deg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Placement")
	float FlatBottomMaxSlopeDeg;

	/** Incline angle (degrees) triggering static-to-kinetic friction transition (> 18 deg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Friction")
	float StaticFrictionMaxSlopeDeg;

	/** Static friction coefficient (mu_s = tan(18 deg) ~= 0.325) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Friction")
	float StaticFrictionCoeff;

	/** Kinetic friction coefficient (mu_k ~= 0.22) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Friction")
	float KineticFrictionCoeff;

	/** Effective friction coefficient currently active */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Friction")
	float CurrentFrictionCoeff;

	/** Flag indicating static-to-kinetic friction transition has occurred */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Glassware|Friction")
	bool bHasTransitionedToKineticFriction;

	/** Structural failure and burst pressure integrity data */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Structural")
	FStructuralIntegrityData StructuralIntegrity;

	/** Chemical reagents and properties contained inside this vessel */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Chemical")
	FSpillChemicalData ContainedChemicalData;

	/** Event broadcast when vessel experiences catastrophic fracture */
	UPROPERTY(BlueprintAssignable, Category = "Glassware|Events")
	FOnGlasswareFractureEvent OnGlasswareFractured;

	/** Available ground-glass joint sockets on this glassware piece */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glassware|Joints")
	TArray<FApparatusJointSocket> JointSockets;

	/** Registers a new joint socket on this glassware piece */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Joints")
	void RegisterJointSocket(const FApparatusJointSocket& Socket);

	/** Finds a socket by identifier */
	UFUNCTION(BlueprintPure, Category = "Glassware|Joints")
	bool FindJointSocket(const FName& SocketName, FApparatusJointSocket& OutSocket) const;

	/** Direct pointer access to a joint socket */
	FApparatusJointSocket* GetJointSocketPtr(const FName& SocketName);

	/**
	 * Attempts to deploy glassware at hit location aligned to surface normal.
	 * Returns true if slope is stable or supported by stand.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Interaction")
	bool DeployToSurface(const FVector& HitLocation, const FVector& SurfaceNormal, AActor* HitActor);

	/**
	 * Checks if vessel tilt exceeds spill angle and drains liquid into environment or receiving vessel.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Physics")
	void EvaluateTiltAndSpill(float DeltaTime);

	/**
	 * Handles liquid spilling onto terrain or floor, calculating chemical reaction with substrate.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Reactions")
	void ProcessSurfaceSpill(const FVector& SpillLocation, double SpilledVolumeL, ESurfaceSubstrate Substrate);

	/**
	 * Connects another glassware item to one of this actor's ground-glass joint sockets.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Assembly")
	bool ConnectJoint(const FName& SocketName, AGlasswareItemActor* ChildPiece);

	/**
	 * Connects another glassware item specifying both parent and child sockets with ASTM validation.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Assembly")
	bool ConnectJointWithSockets(const FName& MySocketName, AGlasswareItemActor* ChildPiece, const FName& ChildSocketName);

	/**
	 * Disconnects attached glassware piece.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Assembly")
	void DisconnectJoint(AGlasswareItemActor* ChildPiece);

	/**
	 * Enables or disables Chaos rigid-body physics simulation.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Physics")
	void SetGlasswarePhysicsSimulated(bool bSimulate);

	/**
	 * Checks if this glassware is grounded directly (clamped to stand / placed on terrain) or via DAG ancestor.
	 */
	UFUNCTION(BlueprintPure, Category = "Glassware|Physics")
	bool IsGrounded() const;

	/**
	 * Sets clamp state to retort stand. Clamping grounds the assembly root, preventing tipping under gravity.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Assembly")
	void SetClampedToStand(bool bClamped, AActor* InStand = nullptr);

	/**
	 * Triggered when glassware shatters from thermal shock, impact, or vacuum buckling implosion.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Destruction")
	void ShatterGlassware(const FVector& ImpactPoint, float FractureImpulse, const FString& Reason = TEXT("Mechanical Impact / Fracture"));

	/**
	 * Applies external temperature change (e.g. ambient quench) and checks for thermal shock.
	 * If |NewTemperatureC - WallTemperatureC| > ThermalShockDeltaTCeiling, triggers shatter.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Destruction")
	bool ApplyTemperatureChange(float NewTemperatureC);

	/**
	 * Updates internal pneumatic pressure (e.g. from ideal gas law expansion).
	 * If CurrentInternalPressureAtm > MaxPressureAtm, triggers overpressure burst.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Destruction")
	bool ApplyInternalPressure(float NewPressureAtm);

	/**
	 * Accumulates additional internal pressure over time.
	 */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Destruction")
	bool AccumulatePressure(float DeltaPressureAtm);

	/**
	 * Pure static thermal shock threshold evaluation for unit testing.
	 * Returns true if |InitialTempC - QuenchTempC| > ThresholdDeltaT.
	 */
	UFUNCTION(BlueprintPure, Category = "Glassware|Destruction")
	static bool CheckThermalShockStatic(float InitialTempC, float QuenchTempC, float ThresholdDeltaT = 160.0f);

	/**
	 * Pure static overpressure burst threshold evaluation for unit testing.
	 * Returns true if InternalPressureAtm > BurstPressureAtm.
	 */
	UFUNCTION(BlueprintPure, Category = "Glassware|Destruction")
	static bool CheckOverpressureBurstStatic(float InternalPressureAtm, float BurstPressureAtm = 2.5f);

	/**
	 * Calculates spill angle based on geometry and current liquid fill fraction.
	 */
	UFUNCTION(BlueprintPure, Category = "Glassware|Geometry")
	float CalculateSpillThresholdDegrees() const;

	/** Returns true if vessel geometry has a flat resting base (e.g. beaker, Erlenmeyer) */
	UFUNCTION(BlueprintPure, Category = "Glassware|Geometry")
	bool IsFlatBottomVessel() const;

	/** Evaluates placement stability on a given slope angle */
	UFUNCTION(BlueprintPure, Category = "Glassware|Placement")
	EGlasswarePlacementStability EvaluatePlacementStability(float SlopeAngleDeg) const;

	/** Pure static stability evaluation function for deterministic unit testing */
	UFUNCTION(BlueprintPure, Category = "Glassware|Placement")
	static EGlasswarePlacementStability EvaluatePlacementStabilityStatic(
		EGlasswareType InType,
		float SlopeAngleDeg,
		bool bClamped,
		bool bCorkRing,
		float MaxSlope = 15.0f,
		float FrictionSlope = 18.0f);

	/** Computes composite Center-of-Mass combining tare glass and liquid fill height (UU / cm) */
	UFUNCTION(BlueprintPure, Category = "Glassware|Physics")
	static FVector CalculateCompositeCenterOfMass(
		double InTareMassKg,
		const FVector& InTareCoMLocalUU,
		double InLiquidVolumeL,
		double InLiquidDensityKg_L,
		double InVesselRadiusM,
		double InVesselHeightM,
		float InTiltAngleDeg = 0.0f);

	/** Marks Center-of-Mass as dirty, scheduling an update at the next 10 Hz throttle window */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Physics")
	void MarkCoMDirty();

	/** Updates composite Center-of-Mass and total mass in Chaos physics primitive */
	UFUNCTION(BlueprintCallable, Category = "Glassware|Physics")
	void UpdateCompositeCenterOfMass(bool bForce = false);

	TArray<AGlasswareItemActor*>& GetConnectedItems() { return ConnectedGlassware; }

	UPROPERTY(BlueprintReadWrite, Category = "Glassware|Assembly")
	TWeakObjectPtr<class AApparatusAssemblyActor> OwningAssembly;

	UPROPERTY(BlueprintReadOnly, Category = "Glassware|Assembly")
	TWeakObjectPtr<AGlasswareItemActor> ParentGlassware;

	UPROPERTY(BlueprintReadOnly, Category = "Glassware|Assembly")
	FName ParentSocketId;

protected:
	UPROPERTY()
	TArray<TObjectPtr<AGlasswareItemActor>> ConnectedGlassware;

	UPROPERTY()
	TObjectPtr<AActor> ParentStand;

	float CurrentTiltAngleDegrees;

	float CoMAccumulator;
	bool bCoMIsDirty;
};
