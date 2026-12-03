#pragma once

#include "CoreMinimal.h"
#include "ShaderParameterStruct.h"

#define NUM_THREADS_ExampleComputeShader_X 8 // note: lookup defs and check whether this amount is necessary: check texture size / graphics unit
#define NUM_THREADS_ExampleComputeShader_Y 8
#define NUM_THREADS_ExampleComputeShader_Z 1

BEGIN_SHADER_PARAMETER_STRUCT(FMainParameters, )

	//SHADER_PARAMETER(uint32, RTwidth)
	//SHADER_PARAMETER(uint32, RTheight)
	//SHADER_PARAMETER(uint32, selectedMaterial)
	//SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float>, RedTex)
	//SHADER_PARAMETER_RDG_TEXTURE(RWTexture2D, ColourTex) 

	//SHADER_PARAMETER_SRV(PowderMaterial, Pxpalette)
	//SHADER_PARAMETER_UAV(RWStructuredBuffer<int>, Data1)
	//SHADER_PARAMETER_UAV(RWStructuredBuffer<int>, Data2)

	SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D, RenderTarget)
	
END_SHADER_PARAMETER_STRUCT()

/*namespace ComputeShaderSpace
{
	//
}*/

// This class carries our parameter declarations and acts as the bridge between cpp and HLSL.
class COMPUTESHADER_API FSComputeShader: public FGlobalShader
{
public:
	
	DECLARE_GLOBAL_SHADER(FSComputeShader);
	using FParameters = FMainParameters;
	SHADER_USE_PARAMETER_STRUCT(FSComputeShader, FGlobalShader);
	
	class FSComputeShader_Perm_TEST : SHADER_PERMUTATION_INT("TEST", 1); //
	using FPermutationDomain = TShaderPermutationDomain<
		FSComputeShader_Perm_TEST
	>;

public:
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		const FPermutationDomain PermutationVector(Parameters.PermutationId);
		
		return true;
	}

	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters, FShaderCompilerEnvironment& OutEnvironment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters, OutEnvironment);

		const FPermutationDomain PermutationVector(Parameters.PermutationId);

		// When changing these, you may need to change something in the shader for it to take effect
		// A simple comment with a bit of gibberish seems to be enough
		OutEnvironment.SetDefine(TEXT("THREADS_X"), NUM_THREADS_ExampleComputeShader_X);
		OutEnvironment.SetDefine(TEXT("THREADS_Y"), NUM_THREADS_ExampleComputeShader_Y);
		OutEnvironment.SetDefine(TEXT("THREADS_Z"), NUM_THREADS_ExampleComputeShader_Z);
	}
private:
};

/*
class COMPUTESHADER_API FKClear: public FGlobalShader
{
public:
	
	DECLARE_GLOBAL_SHADER(FKClear);
	using FParameters = FMainParameters;
	SHADER_USE_PARAMETER_STRUCT(FKClear, FGlobalShader);
	
};

class COMPUTESHADER_API FKSpawn: public FGlobalShader
{
public:
	
	DECLARE_GLOBAL_SHADER(FKSpawn);
	using FParameters = FMainParameters;
	SHADER_USE_PARAMETER_STRUCT(FKSpawn, FGlobalShader);
	
};

class COMPUTESHADER_API FKFalling: public FGlobalShader
{
public:
	
	DECLARE_GLOBAL_SHADER(FKFalling);
	using FParameters = FMainParameters;
	SHADER_USE_PARAMETER_STRUCT(FKFalling, FGlobalShader);
	
};

class COMPUTESHADER_API FKDiagonal: public FGlobalShader
{
public:
	
	DECLARE_GLOBAL_SHADER(FKDiagonal);
	using FParameters = FMainParameters;
	SHADER_USE_PARAMETER_STRUCT(FKDiagonal, FGlobalShader);
	
};

class COMPUTESHADER_API FKSwapBuffers: public FGlobalShader
{
public:
	
	DECLARE_GLOBAL_SHADER(FKSwapBuffers);
	using FParameters = FMainParameters;
	SHADER_USE_PARAMETER_STRUCT(FKSwapBuffers, FGlobalShader);
	
};*/