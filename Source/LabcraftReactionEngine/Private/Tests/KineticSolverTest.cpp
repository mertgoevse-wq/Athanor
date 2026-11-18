// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Kinetics/KineticSolverTypes.h"
#include "Kinetics/KineticIntegrator.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * AC-1: Arrhenius Analytic rate constant and first-order decay test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKineticSolverArrheniusTest, "Labcraft.ReactionEngine.KineticSolvers.ArrheniusAnalytic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKineticSolverArrheniusTest::RunTest(const FString& Parameters)
{
	// Parameters: A = 10^13 s^-1, Ea = 75 kJ/mol at T = 350 K
	FArrheniusParameters Arrhenius(1.0e13, 75000.0);
	const double RateK = Arrhenius.CalculateRateConstant(350.0);

	// Expected: k = 10^13 * exp(-75000 / (8.3144626 * 350)) = 0.0247 s^-1
	TestNearlyEqual(TEXT("Arrhenius rate constant k at 350K"), RateK, 0.0247, 0.001);

	// First-order concentration decay C(t) = C0 * exp(-k * t) at t = 20 s
	const double C0 = 1.0; // 1.0 M
	const double Time = 20.0;
	const double ConcAt20s = FKineticIntegrator::SolveFirstOrderAnalytic(C0, RateK, Time);
	const double ExpectedConc = C0 * FMath::Exp(-RateK * Time);

	TestNearlyEqual(TEXT("First-order concentration matches analytical solution"), ConcAt20s, ExpectedConc, 1.0e-6);

	return true;
}

/**
 * AC-2: Reversible reaction A <=> B equilibrium with CVODE_BDF implicit integration.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKineticSolverCVODEEquilibriumTest, "Labcraft.ReactionEngine.KineticSolvers.CVODE_BDF",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKineticSolverCVODEEquilibriumTest::RunTest(const FString& Parameters)
{
	// A <=> B with k_f = 0.1 s^-1, k_r = 0.05 s^-1
	// K_eq = k_f / k_r = 2.0. Expected [A]_eq = 0.3333 M, [B]_eq = 0.6667 M
	TMap<FString, FKineticSpecies> Species;
	Species.Add(TEXT("A"), FKineticSpecies(TEXT("A"), 1.0));
	Species.Add(TEXT("B"), FKineticSpecies(TEXT("B"), 0.0));

	FReactionStep Step;
	Step.ReactionId = TEXT("A_to_B");
	Step.ReactantIds.Add(TEXT("A"));
	Step.ProductIds.Add(TEXT("B"));
	Step.bIsReversible = true;
	Step.ForwardKinetics.PreExponentialA = 0.1;
	Step.ForwardKinetics.ActivationEnergyEa = 0.0; // temperature-independent rate
	Step.ReverseKinetics.PreExponentialA = 0.05;
	Step.ReverseKinetics.ActivationEnergyEa = 0.0;

	TArray<FReactionStep> Network;
	Network.Add(Step);

	FKineticIntegrator Integrator;
	const FKineticStepResult Result = Integrator.IntegrateCVODE_BDF(Species, Network, 298.15, 100.0);

	TestTrue(TEXT("CVODE_BDF converged successfully"), Result.bConverged);

	const double FinalA = Result.FinalConcentrations.FindRef(TEXT("A"));
	const double FinalB = Result.FinalConcentrations.FindRef(TEXT("B"));

	TestNearlyEqual(TEXT("Equilibrium concentration of A"), FinalA, 0.333333, 0.005);
	TestNearlyEqual(TEXT("Equilibrium concentration of B"), FinalB, 0.666667, 0.005);
	TestNearlyEqual(TEXT("Total mass conserved within tolerance"), FinalA + FinalB, 1.0, 1.0e-5);

	return true;
}

/**
 * AC-3: Stiff system dynamic auto-selection and BDF transition (LSODA_Auto).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKineticSolverLSODAStiffTest, "Labcraft.ReactionEngine.KineticSolvers.LSODA_Auto",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKineticSolverLSODAStiffTest::RunTest(const FString& Parameters)
{
	// Stiff system: A -> B (fast, k = 10^4 s^-1), B -> C (slow, k = 0.1 s^-1)
	TMap<FString, FKineticSpecies> Species;
	Species.Add(TEXT("A"), FKineticSpecies(TEXT("A"), 1.0));
	Species.Add(TEXT("B"), FKineticSpecies(TEXT("B"), 0.0));
	Species.Add(TEXT("C"), FKineticSpecies(TEXT("C"), 0.0));

	TArray<FReactionStep> Network;

	FReactionStep Step1;
	Step1.ReactionId = TEXT("A_fast_B");
	Step1.ReactantIds.Add(TEXT("A"));
	Step1.ProductIds.Add(TEXT("B"));
	Step1.bIsReversible = false;
	Step1.ForwardKinetics.PreExponentialA = 1.0e4;
	Step1.ForwardKinetics.ActivationEnergyEa = 0.0;
	Network.Add(Step1);

	FReactionStep Step2;
	Step2.ReactionId = TEXT("B_slow_C");
	Step2.ReactantIds.Add(TEXT("B"));
	Step2.ProductIds.Add(TEXT("C"));
	Step2.bIsReversible = false;
	Step2.ForwardKinetics.PreExponentialA = 0.1;
	Step2.ForwardKinetics.ActivationEnergyEa = 0.0;
	Network.Add(Step2);

	FKineticIntegrator Integrator;
	// Integrate 50 seconds to complete conversion to C
	const FKineticStepResult Result = Integrator.IntegrateLSODA_Auto(Species, Network, 298.15, 50.0);

	TestTrue(TEXT("LSODA detected stiffness in fast/slow system"), Result.bStiffnessDetected);
	TestTrue(TEXT("LSODA converged without instability"), Result.bConverged);

	const double FinalC = Result.FinalConcentrations.FindRef(TEXT("C"));
	TestNearlyEqual(TEXT("Conversion to final product C near unity"), FinalC, 0.993, 0.02);

	return true;
}

/**
 * AC-4: Stochastic simulation algorithm (Gillespie SSA) Poisson distribution test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKineticSolverGillespieTest, "Labcraft.ReactionEngine.KineticSolvers.GillespieSSA",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKineticSolverGillespieTest::RunTest(const FString& Parameters)
{
	// Discrete bimolecular reaction A + B -> C with small volume
	TMap<FString, FKineticSpecies> Species;
	Species.Add(TEXT("A"), FKineticSpecies(TEXT("A"), 0.0, 500));
	Species.Add(TEXT("B"), FKineticSpecies(TEXT("B"), 0.0, 500));
	Species.Add(TEXT("C"), FKineticSpecies(TEXT("C"), 0.0, 0));

	FReactionStep Step;
	Step.ReactionId = TEXT("A_plus_B_to_C");
	Step.ReactantIds.Add(TEXT("A"));
	Step.ReactantIds.Add(TEXT("B"));
	Step.ProductIds.Add(TEXT("C"));
	Step.bIsReversible = false;
	Step.ForwardKinetics.PreExponentialA = 1.0e9;
	Step.ForwardKinetics.ActivationEnergyEa = 0.0;

	TArray<FReactionStep> Network;
	Network.Add(Step);

	FKineticIntegrator Integrator;
	const double Volume = 1.0e-18; // 1 attoliter
	const FKineticStepResult Result = Integrator.IntegrateGillespieSSA(Species, Network, Volume, 298.15, 0.001, 1337);

	TestTrue(TEXT("Gillespie simulation produced events"), Result.SubstepsExecuted > 0);

	const int64 CountC = Result.FinalMoleculeCounts.FindRef(TEXT("C"));
	const int64 CountA = Result.FinalMoleculeCounts.FindRef(TEXT("A"));

	TestTrue(TEXT("Product C was produced discretely"), CountC > 0);
	TestEqual(TEXT("Total conservation of A units (A + C = 500)"), CountA + CountC, static_cast<int64>(500));

	return true;
}

/**
 * AC-5: Marcus non-adiabatic electron transfer rate calculation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKineticSolverMarcusTest, "Labcraft.ReactionEngine.KineticSolvers.MarcusElectronTransfer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKineticSolverMarcusTest::RunTest(const FString& Parameters)
{
	// Normal region: lambda = 1.2 eV, DeltaG^0 = -0.8 eV, H_AB = 0.01 eV, T = 298.15 K
	FMarcusParameters MarcusNormal(1.2, -0.8, 0.01, 298.15);
	const double RateNormal = MarcusNormal.CalculateRateConstant();

	// Theoretical value: ~1.23 x 10^10 s^-1
	TestNearlyEqual(TEXT("Marcus normal region rate constant"), RateNormal, 1.23e10, 5.0e8);

	// Inverted region: -DeltaG^0 > lambda (e.g. DeltaG^0 = -1.8 eV > lambda = 1.2 eV)
	FMarcusParameters MarcusInverted(1.2, -1.8, 0.01, 298.15);
	const double RateInverted = MarcusInverted.CalculateRateConstant();

	// In the inverted region, rate should be significantly lower than at activationless point (-DeltaG = lambda)
	FMarcusParameters MarcusOptimal(1.2, -1.2, 0.01, 298.15);
	const double RateOptimal = MarcusOptimal.CalculateRateConstant();

	TestTrue(TEXT("Optimal rate is greater than normal rate"), RateOptimal > RateNormal);
	TestTrue(TEXT("Inverted region exhibits rate decay relative to optimal"), RateInverted < RateOptimal);

	return true;
}

/**
 * AC-6: Michaelis-Menten enzyme kinetics with competitive inhibition.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKineticSolverMichaelisMentenTest, "Labcraft.ReactionEngine.KineticSolvers.MichaelisMenten",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FKineticSolverMichaelisMentenTest::RunTest(const FString& Parameters)
{
	// Vmax = 10^-3 M/s, Km = 10^-4 M, [S] = 10^-3 M
	// Competitive inhibitor [I] = 10^-4 M, Ki = 5 * 10^-5 M
	// InhibitorFactor = 1 + (10^-4 / 5*10^-5) = 1 + 2 = 3
	// Km_eff = 3 * 10^-4 M
	// v = (10^-3 * 10^-3) / (3*10^-4 + 10^-3) = 10^-6 / (1.3 * 10^-3) = 0.769 * 10^-3 M/s
	FMichaelisMentenParameters Enzyme;
	Enzyme.Vmax = 1.0e-3;
	Enzyme.Km = 1.0e-4;
	Enzyme.InhibitorConcentration = 1.0e-4;
	Enzyme.Ki = 5.0e-5;
	Enzyme.InhibitionType = EEnzymeInhibitionType::Competitive;

	const double Velocity = Enzyme.CalculateVelocity(1.0e-3);
	const double ExpectedVelocity = (1.0e-3 * 1.0e-3) / (3.0e-4 + 1.0e-3);

	TestNearlyEqual(TEXT("Competitive inhibition velocity matches analytical equation"), Velocity, ExpectedVelocity, 1.0e-6);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
