#pragma once

#include "CoreMinimal.h"
#include "ShaderParameterStruct.h"

#define NUM_THREADS_ComputeShader_X 8 // note: lookup defs and check whether this amount is necessary: check texture size / graphics unit
#define NUM_THREADS_ComputeShader_Y 8  // todo: remove
#define NUM_THREADS_ComputeShader_Z 1


class COMPUTESHADER_API FKClear: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKClear);
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

	SHADER_PARAMETER(FUintVector2, RenderSize)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
	
	END_SHADER_PARAMETER_STRUCT()
	SHADER_USE_PARAMETER_STRUCT(FKClear, FGlobalShader);
	
	class FKClear_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Clear", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKClear_Perm_TEST
	>;
	
public:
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
private:
};

class COMPUTESHADER_API FKSwap: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKSwap);
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

	SHADER_PARAMETER(FUintVector2, RenderSize)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
	SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D, RenderTarget) // RWTexture2D<float3>
	
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<PowderMaterial>, Pxpalette)
	
	END_SHADER_PARAMETER_STRUCT()
	SHADER_USE_PARAMETER_STRUCT(FKSwap, FGlobalShader);
	
	class FKSwap_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Swap", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKSwap_Perm_TEST
	>;
	
public:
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

class COMPUTESHADER_API FKSpawn: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKSpawn);
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

	SHADER_PARAMETER(FUintVector2, RenderSize)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
	SHADER_PARAMETER(FVector2f, spawnLoc)
	SHADER_PARAMETER(uint, selectedMaterial)
	
	END_SHADER_PARAMETER_STRUCT()
	SHADER_USE_PARAMETER_STRUCT(FKSpawn, FGlobalShader);
	
	class FKSpawn_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Spawn", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKSpawn_Perm_TEST
	>;
	
public:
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

class COMPUTESHADER_API FKFalling: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKFalling);
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

	SHADER_PARAMETER(FUintVector2, RenderSize)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
	
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<PowderMaterial>, Pxpalette)
	
	END_SHADER_PARAMETER_STRUCT()
	SHADER_USE_PARAMETER_STRUCT(FKFalling, FGlobalShader);
	
	class FKFalling_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Falling", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKFalling_Perm_TEST
	>;
	
public:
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

class COMPUTESHADER_API FKDiagonal: public FGlobalShader
{
public:
	// 
	DECLARE_GLOBAL_SHADER(FKDiagonal);
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )

	SHADER_PARAMETER(FUintVector2, RenderSize)
	SHADER_PARAMETER(float, rand)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data1)
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, Data2)
	
	SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<PowderMaterial>, Pxpalette)
	
	END_SHADER_PARAMETER_STRUCT()
	SHADER_USE_PARAMETER_STRUCT(FKDiagonal, FGlobalShader);
	
	class FKDiagonal_Perm_TEST : SHADER_PERMUTATION_INT("TEST_Diagonal", 1);
	using FPermutationDomain = TShaderPermutationDomain<
		FKDiagonal_Perm_TEST
	>;
	
public:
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