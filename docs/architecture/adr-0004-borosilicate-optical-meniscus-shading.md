# ADR-0004: Borosilicate Optical Shading & Young-Dupré Meniscus Shading Pipeline

## Status
Accepted

## Date
2026-11-18

## Last Verified
2026-11-18

## Decision Makers
- Technical Artist (Shaders & VFX)
- Engine Programmer (Rendering & Substrate Pipeline)
- Art Director (Visual Identity & Realism)
- Technical Director (Architecture & Engine Boundaries)

## Summary
Implement a hybrid physical optical shading pipeline for laboratory borosilicate 3.3 glassware and enclosed liquid solutions. Model Cauchy chromatic dispersion ($n(\lambda) = A + B/\lambda^2$), dielectric Fresnel reflection ($R_0 \approx 0.0366$), Young-Dupré capillary meniscus surface normal perturbation, frosted ground-glass joint scattering, and thin-film solvent interference. Encapsulate all optical parameters in `FGlassMaterialParameters` and implement mathematical shading routines in custom HLSL (`Shaders/LabcraftGlassShading.usf`). Mount `/Project` as a virtual shader source directory in C++ to support UE 5.4 deferred translucent shading while ensuring seamless, forward-compatible translation to UE 5.8 Substrate multi-slab materials without modifying gameplay code.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Rendering |
| **Layer** | Presentation |
| **Knowledge Risk** | MEDIUM (UE 5.4 legacy deferred translucent pipeline vs UE 5.8 production Substrate framework) |
| **References Consulted** | `docs/engine-reference/unreal/modules/rendering.md`, `docs/engine-reference/unreal/VERSION.md`, `Source/Labcraft/Public/Rendering/GlassMaterialParameters.h` |
| **Post-Cutoff APIs Used** | None (uses HLSL include routines with custom material expression nodes) |
| **Verification Required** | Virtual shader directory mounting in C++ module startup, correct translucency depth sorting between inner fluid meniscus and outer glassware, Nanite disabled on translucent glassware meshes |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0002 (Glassware actor geometry, vertex color channel masking) |
| **Enables** | None |
| **Blocks** | Epic: `glassware-rendering` |
| **Ordering Note** | Can be authored and iterated in parallel with physics; visual polish layer |

## Context

### Problem Statement
Standard video game translucent materials look like generic shiny plastic or flat tinted acrylic. Authentic laboratory glassware is made of borosilicate 3.3 glass with distinct physical properties:
1. **Refraction & Dispersion**: High Abbe number ($V_d \approx 65$) causing subtle spectral color fringing (chromatic aberration) through curved flask bases and condensation droplets.
2. **Capillary Meniscus**: Liquid wetting contact angles ($\theta_c < 90^\circ$ for water, $\theta_c > 90^\circ$ for mercury) create curved boundary elevations near glass walls described by the Young-Dupré equation. Without accurate meniscus normal perturbation, liquid surfaces look unnaturally flat and video-gamey.
3. **Frosted Ground-Glass Joints**: Standard taper 14/20 and 24/40 joints feature rough, sandblasted frosted glass ($R_a \approx 1.6\,\mu\text{m}$) with anisotropic Beckmann scattering ($\alpha \approx 0.28$) that becomes transparent when lubricated with silicone grease.
4. **Engine Transition Gap**: Unreal Engine 5.4 uses legacy deferred shading for translucency, whereas Unreal Engine 5.8 features Substrate as the production standard. Developing purely in legacy material nodes creates immense technical debt, while hardcoding Substrate nodes breaks compilation on target UE 5.4.4.

### Constraints
- Must compile and render smoothly on UE 5.4.4 deferred renderer with DX12.
- Must run within a strict 60 FPS frame time budget ($< 1.5\,\text{ms}$ translucent pass allocation for up to 30 visible glassware items).
- Must avoid depth-sorting artifacts between outer glass containers and inner liquid volumes.

### Requirements
- Encapsulate optical inputs in `FGlassMaterialParameters` and HLSL routines in `Shaders/LabcraftGlassShading.usf`.
- Provide smooth upgrade path to UE 5.8 Substrate Slabs without altering C++ gameplay classes.
- Explicitly disable Nanite on translucent glassware meshes due to UE 5.4 engine limitations.

## Decision

We decide to implement an encapsulated, shader-driven optical shading pipeline:

1. **Virtual Shader Directory Registration**:
   In `Source/Labcraft/Private/LabcraftModule.cpp`, mount the project shaders directory at startup:
   ```cpp
   void FLabcraftModule::StartupModule()
   {
       FString ShaderDir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Shaders"));
       AddShaderSourceDirectoryMapping(TEXT("/Project"), ShaderDir);
   }
   ```
   This permits `#include "/Project/LabcraftGlassShading.usf"` inside Custom Material Expression nodes in the Material Editor.

2. **Custom HLSL Shading Library (`LabcraftGlassShading.usf`)**:
   Implement physically-derived optical functions:
   - **Cauchy Chromatic Dispersion**:
     $$n(\lambda) = A + \frac{B}{\lambda^2}$$
     where for borosilicate 3.3: $A = 1.472$, $B = 4.35 \times 10^3\,\text{nm}^2$. Refraction separates RGB color channels along slightly divergent refracted ray vectors.
   - **Dielectric Fresnel Reflection**:
     $$R(\theta) = R_0 + (1 - R_0)(1 - \cos\theta)^5, \quad R_0 = \left(\frac{n - 1}{n + 1}\right)^2 \approx 0.0366$$
   - **Young-Dupré Capillary Meniscus Normal**:
     $$z(r) = z_0 \exp\left(-\frac{R - r}{\lambda_c}\right), \quad \lambda_c = \sqrt{\frac{\gamma}{\rho g}}$$
     Perturb the fluid surface normal $\mathbf{N}_{\text{perturbed}} = \text{Normalize}(\mathbf{N} - \nabla z(r))$ within the capillary boundary layer ($\sim 2.7\,\text{mm}$ for water).
   - **Frosted Joint Beckmann Scattering**:
     High roughness microfacet scattering ($\alpha = 0.28$) modulated by grease saturation vertex colors.

3. **Engine Bridge Strategy (UE 5.4 Target to UE 5.8 Reference)**:
   - **In UE 5.4.4**:
     - Outer Vessel: Standard Translucent Shading Model with `Surface Forward Shading` or `Surface TranslucencyVolume`.
     - Inner Liquid: Translucent mesh with `TranslucencySortPriority = 10` (higher than outer vessel `TranslucencySortPriority = 5`) to guarantee correct back-to-front alpha compositing.
     - Meshes: Procedural glassware generated via Blender uses traditional LODs (`LOD0` 2,500 tris, `LOD1` 800 tris, `LOD2` 250 tris) with Nanite disabled.
   - **In UE 5.8 (Forward Compatibility)**:
     - When `r.Substrate 1` is active, `FGlassMaterialParameters` maps directly into `Substrate Slab (Dielectric)` and `Substrate Slab (Rough Refraction)` nodes. Custom HLSL functions remain identical.

### Architecture Diagram

```text
┌────────────────────────────────────────────────────────────────────────┐
│ C++ Parameter Struct (FGlassMaterialParameters)                        │
│  - Cauchy Constants: A = 1.472, B = 4.35e3 nm^2                        │
│  - Abbe Number: Vd = 65.0                                              │
│  - Capillary Length: lambda_c = 2.7 mm                                 │
│  - Frosted Joint Roughness: Beckmann alpha = 0.28                      │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │
                                    ▼
┌────────────────────────────────────────────────────────────────────────┐
│ Shaders/LabcraftGlassShading.usf (Virtual Path: /Project/...)          │
│  ├── CalculateRefractiveIndexCauchy(WavelengthNm, A, B)                │
│  ├── CalculateFresnelDielectric(CosTheta, N1, N2)                      │
│  ├── CalculateMeniscusElevation(DistToWall, ContactAngle, lambda_c)   │
│  ├── CalculateMeniscusNormal(WorldPos, CylinderRadius, WallNormal)     │
│  └── CalculateThinFilmInterference(ThicknessNm, N_film, N_substrate)   │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │
           ┌────────────────────────┴────────────────────────┐
           ▼                                                 ▼
┌──────────────────────────────────────┐  ┌──────────────────────────────┐
│ UE 5.4.4 Deployment (Active Target)  │  │ UE 5.8 Forward Compatibility │
│ - Deferred Translucent Shading Model │  │ - Substrate Slabs (Dielectric│
│ - TranslucencySortPriority (Liq > Gls)│  │   & Rough Refraction)        │
│ - Nanite Disabled (Traditional LODs) │  │ - Lumen Translucent Direct   │
└──────────────────────────────────────┘  └──────────────────────────────┘
```

### Key Interfaces

```cpp
USTRUCT(BlueprintType)
struct LABCRAFT_API FGlassMaterialParameters
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Optics")
    float CauchyA = 1.472f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Optics")
    float CauchyB = 4350.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Optics")
    float ContactAngleDegrees = 15.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Optics")
    float CapillaryLengthMm = 2.7f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Optics")
    float FrostedRoughness = 0.28f;

    void ApplyToMaterialInstance(UMaterialInstanceDynamic* TargetMID) const;
};
```

### Implementation Guidelines
- Programmers must never enable Nanite on translucent glassware assets in UE 5.4.4 builds.
- Material authors must set the liquid mesh component's `TranslucencySortPriority` higher than the container glassware to prevent inverted interior sorting.
- Custom HLSL calls must be referenced using `#include "/Project/LabcraftGlassShading.usf"` to ensure modularity.

## Alternatives Considered

### Alternative 1: Default Engine Translucent PBR Material
- **Description**: Use standard Unreal translucent materials with a single constant Index of Refraction (IOR).
- **Pros**: Zero custom shader code.
- **Cons**: Completely lacks chromatic dispersion, frosted ground-glass scattering, and capillary meniscus curvature; looks like cheap plastic.
- **Rejection Reason**: Unacceptable visual fidelity for a photorealistic chemistry simulator.

### Alternative 2: Pure Substrate Slabs on UE 5.4
- **Description**: Force Substrate Beta in UE 5.4 project settings.
- **Pros**: Modern multi-slab architecture.
- **Cons**: Substrate was experimental/Beta in 5.4, exhibiting significant crashes, shadow artifacts, and packaging failures on DX12.
- **Rejection Reason**: Violates the stability mandate for the target development engine.

## Consequences

### Positive
- Photorealistic visual representation of laboratory glassware, fluid fill heights, and capillary menisci.
- Seamless upgrade to UE 5.8 Substrate without reworking gameplay C++ actors.
- Accurately conveys physical lab cues: wetting vs non-wetting menisci indicate surface contamination; frosted joints clarify connection tightness.

### Negative
- Higher pixel shader complexity on translucent passes.
- Requires procedural meshes to carry 4 vertex color channels (R: body, G: frosted joint, B: fill height, A: Fresnel mask).

## Risks & Mitigations
- **Risk: Translucency Depth Sorting Artifacts**: In complex assemblies (e.g., three concentric condenser tubes), deferred translucency sorting can invert overlapping faces.
  - *Mitigation*: Separate outer jacket and inner vapor tube into distinct mesh components with discrete `TranslucencySortPriority` layers.
- **Risk: Shader Compile Failures on Missing Virtual Directory**: If `/Project` mapping is omitted, packaged builds fail shader compilation.
  - *Mitigation*: Register the shader directory mapping in `FLabcraftModule::StartupModule()` and verify in `GlassRenderingTest.cpp`.

## GDD Requirements Addressed

| GDD System | Requirement | How This ADR Addresses It |
|------------|-------------|--------------------------|
| `glassware-physics.md` | §3.1 Photorealistic Borosilicate 3.3 Optics | Cauchy dispersion $n(\lambda) = A + B/\lambda^2$ and dielectric Fresnel |
| `glassware-physics.md` | §3.2 Young-Dupré Meniscus Shading | Normal perturbation function $z(r) = z_0 \exp(-(R-r)/\lambda_c)$ in HLSL |
| `glassware-physics.md` | §3.3 Frosted Joint Scattering | Beckmann $\alpha = 0.28$ scattering modulated by grease vertex color mask |

## Performance Implications
- **GPU**: ~1.2 ms on NVIDIA RTX 3070 for 30 on-screen glassware items with active translucent meniscus refraction.
- **Memory**: Static shader permutation overhead $< 15\,\text{MB}$.
- **Load Time**: Zero runtime overhead; material shaders compile at cook time.
- **Network**: Zero replication overhead; purely client-side rendering.

## Migration Plan
1. Add `AddShaderSourceDirectoryMapping` to `LabcraftModule.cpp`.
2. Ensure `tools/blender/generate_glassware_assets.py` encodes vertex color masks correctly.
3. Verify rendering with automation test `GlassRenderingTest.cpp`.

## Validation Criteria
- Automated test `Labcraft.Rendering.GlassMaterialParameters` verifies Cauchy refractive index output at $400\,\text{nm}$, $589\,\text{nm}$, and $700\,\text{nm}$.
- Visual confirmation of capillary meniscus curvature in sample beaker test map.

## Related
- Depends On: `ADR-0002` (Apparatus Joint DAG)
- Design Document: `design/gdd/glassware-physics.md`
