#pragma once

#include "CoreMinimal.h"
#include "ShaderParameterStruct.h"

#define NUM_THREADS_ComputeShader_X 8 // note: lookup defs and check whether this amount is necessary: check texture size / graphics unit
#define NUM_THREADS_ComputeShader_Y 8  // todo: remove
#define NUM_THREADS_ComputeShader_Z 1

/*
 * CLEAR Kernel
 */
class COMPUTESHADER_API FKClear: public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FKClear);
	
	// Generates shader bindings for FParameters
	SHADER_USE_PARAMETER_STRUCT(FKClear, FGlobalShader);
	
	// Inline shader parameter definition, FParameters is used by convention
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, COMPUTESHADER_API) 
// These parameters map to their namesakes in HLSL code
		SHADER_PARAMETER(FUintVector2, RenderSize)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
	
	END_SHADER_PARAMETER_STRUCT()
	
	// todo: check if everything below this line can be removed (only params necessary)
	class FKClear_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Clear", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKClear_Perm_TEST
	>;
	
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		return true;
		//return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
		
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		OutEnvironment.SetDefine(TEXT("THREADS_X"), NUM_THREADS_ComputeShader_X);
		OutEnvironment.SetDefine(TEXT("THREADS_Y"), NUM_THREADS_ComputeShader_Y);
		OutEnvironment.SetDefine(TEXT("THREADS_Z"), NUM_THREADS_ComputeShader_Z);
	}
};



/*
 * RESET Kernel
 */
class COMPUTESHADER_API FKReset: public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FKReset);
	SHADER_USE_PARAMETER_STRUCT(FKReset, FGlobalShader);
	
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

		SHADER_PARAMETER(FUintVector2, RenderSize)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
	
	END_SHADER_PARAMETER_STRUCT()
	
	class FKReset_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Reset", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKReset_Perm_TEST
	>;
	
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
		
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		OutEnvironment.SetDefine(TEXT("THREADS_X"), NUM_THREADS_ComputeShader_X);
		OutEnvironment.SetDefine(TEXT("THREADS_Y"), NUM_THREADS_ComputeShader_Y);
		OutEnvironment.SetDefine(TEXT("THREADS_Z"), NUM_THREADS_ComputeShader_Z);
	}
};



/*
 * SWAP Kernel
 */
class COMPUTESHADER_API FKSwap: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKSwap);
	SHADER_USE_PARAMETER_STRUCT(FKSwap, FGlobalShader);
	
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

		SHADER_PARAMETER(FUintVector2, RenderSize)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
		SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D, RenderTarget) // RWTexture2D
	
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<PowderMaterial>, Pxpalette)
	
	END_SHADER_PARAMETER_STRUCT()
	
	class FKSwap_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Swap", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKSwap_Perm_TEST
	>;
	
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
		
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		OutEnvironment.SetDefine(TEXT("THREADS_X"), NUM_THREADS_ComputeShader_X);
		OutEnvironment.SetDefine(TEXT("THREADS_Y"), NUM_THREADS_ComputeShader_Y);
		OutEnvironment.SetDefine(TEXT("THREADS_Z"), NUM_THREADS_ComputeShader_Z);
	}
};



/*
 * SPAWN Kernel
 */
class COMPUTESHADER_API FKSpawn: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKSpawn);
	SHADER_USE_PARAMETER_STRUCT(FKSpawn, FGlobalShader);
	
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

		SHADER_PARAMETER(FUintVector2, RenderSize)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
		SHADER_PARAMETER(FVector2f, spawnLoc)
		SHADER_PARAMETER(uint, selectedMaterial)
	
	END_SHADER_PARAMETER_STRUCT()
	
	class FKSpawn_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Spawn", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKSpawn_Perm_TEST
	>;
	
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
		
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		OutEnvironment.SetDefine(TEXT("THREADS_X"), NUM_THREADS_ComputeShader_X);
		OutEnvironment.SetDefine(TEXT("THREADS_Y"), NUM_THREADS_ComputeShader_Y);
		OutEnvironment.SetDefine(TEXT("THREADS_Z"), NUM_THREADS_ComputeShader_Z);
	}
};



/*
 * FALLING Kernel
 */
class COMPUTESHADER_API FKFalling: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKFalling);
	SHADER_USE_PARAMETER_STRUCT(FKFalling, FGlobalShader);
	
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

		SHADER_PARAMETER(FUintVector2, RenderSize)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
	
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<PowderMaterial>, Pxpalette)
	
	END_SHADER_PARAMETER_STRUCT()
	
	class FKFalling_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Falling", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKFalling_Perm_TEST
	>;
	
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
		
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		OutEnvironment.SetDefine(TEXT("THREADS_X"), NUM_THREADS_ComputeShader_X);
		OutEnvironment.SetDefine(TEXT("THREADS_Y"), NUM_THREADS_ComputeShader_Y);
		OutEnvironment.SetDefine(TEXT("THREADS_Z"), NUM_THREADS_ComputeShader_Z);
	}
};



/*
 * DIAGONAL Kernel
 */
class COMPUTESHADER_API FKDiagonal: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKDiagonal);
	SHADER_USE_PARAMETER_STRUCT(FKDiagonal, FGlobalShader);
	
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

		SHADER_PARAMETER(FUintVector2, RenderSize)
		SHADER_PARAMETER(float, rand)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
	
		SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<PowderMaterial>, Pxpalette)
	
	END_SHADER_PARAMETER_STRUCT()
	
	class FKDiagonal_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Diagonal", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKDiagonal_Perm_TEST
	>;
	
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);
		
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		OutEnvironment.SetDefine(TEXT("THREADS_X"), NUM_THREADS_ComputeShader_X);
		OutEnvironment.SetDefine(TEXT("THREADS_Y"), NUM_THREADS_ComputeShader_Y);
		OutEnvironment.SetDefine(TEXT("THREADS_Z"), NUM_THREADS_ComputeShader_Z);
	}
};