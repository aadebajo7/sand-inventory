#pragma once

#include "CoreMinimal.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/TextureDefines.h"
#include "Materials/MaterialRenderProxy.h"

#include "ComputeShader/Public/ComputeShader.h"
#include "MeshPassProcessor.h"
#include "RHICommandList.h"
#include "RenderGraphBuilder.h"
#include "RenderTargetPool.h"
#include "MeshMaterialShader.h"
#include "ShaderParameterUtils.h"
#include "RHIStaticStates.h"
#include "Shader.h"
#include "RHI.h"
#include "GlobalShader.h"
#include "RenderGraphUtils.h"
#include "ShaderParameterStruct.h"
#include "UniformBuffer.h"
#include "RHICommandList.h"
#include "ShaderCompilerCore.h"
#include "EngineDefines.h"
#include "RendererInterface.h"
#include "RenderResource.h"
#include "RenderGraphResources.h"

#include "RenderGraphResources.h"
#include "Runtime/Engine/Classes/Engine/TextureRenderTarget2D.h"


#include "ComputeShaderDispatcher.generated.h"

// todo: make variable and function names clearer

struct COMPUTESHADER_API FComputeShaderDispatchParams
{
	int X;
	int Y;
	int Z;

	
	FRenderTarget* RenderTarget;
	struct FPowderMaterial
	{
		FVector4f Colour;
		int32 Density;	// padding (int32 instead of int) IMPORTANT
		int32 GravityType;
		int32 AngleOfRepose;
		int32 padding = 0;
	};
	static_assert(sizeof(FPowderMaterial) == 32, "FPowderMaterial should match HLSL");
	int curMaterialIndex = 3; // starting material is sand
	FVector2f curLocation = FVector2f(0.5f,0.5f);;
	

	FComputeShaderDispatchParams(int x, int y, int z)
		: X(x)
		, Y(y)
		, Z(z)
	{
	}
};

// This is a public interface that we define so outside code can invoke our compute shader.
class COMPUTESHADER_API FSComputeShaderInterface {
public:
	// Executes this shader on the render thread
	static void DispatchRenderThread(
		FRHICommandListImmediate& RHICmdList,
		FComputeShaderDispatchParams Params
	);
	
	static void DispatchSpawnThread(
		FRHICommandListImmediate& RHICmdList,
		FComputeShaderDispatchParams Params
	);
	
	static void DispatchResetThread(
		FRHICommandListImmediate& RHICmdList,
		FComputeShaderDispatchParams Params
	);
	
	
	// Executes this shader on the render thread from the game thread via EnqueueRenderThreadCommand
	static void DispatchGameThread(
		FComputeShaderDispatchParams Params
	)
	{
		ENQUEUE_RENDER_COMMAND(SceneDrawCompletion)(
		[Params](FRHICommandListImmediate& RHICmdList)
		{
			DispatchRenderThread(RHICmdList, Params);
		});
	}
	
	static void DispatchSpawnerGameThread(
		FComputeShaderDispatchParams Params
	)
	{
		ENQUEUE_RENDER_COMMAND(SceneDrawCompletion)(
		[Params](FRHICommandListImmediate& RHICmdList)
		{
			DispatchSpawnThread(RHICmdList, Params);
		});
	}
	
	static void DispatchResetGameThread(
		FComputeShaderDispatchParams Params
	)
	{
		ENQUEUE_RENDER_COMMAND(SceneDrawCompletion)(
		[Params](FRHICommandListImmediate& RHICmdList)
		{
			DispatchResetThread(RHICmdList, Params);
		});
	}
	

	// Dispatches this shader. Can be called from any thread
	static void Dispatch(
		FComputeShaderDispatchParams Params
	)
	{
		if (IsInRenderingThread()) {
			DispatchRenderThread(GetImmediateCommandList_ForRenderCommand(), Params);
		}else{
			DispatchGameThread(Params);
		}
	}
	
	static void DispatchSpawner(
		FComputeShaderDispatchParams Params
	)
	{
		if (IsInRenderingThread()) {
			DispatchSpawnThread(GetImmediateCommandList_ForRenderCommand(), Params);
		}else{
			DispatchSpawnerGameThread(Params);
		}
	}
	
	static void DispatchResetter(
		FComputeShaderDispatchParams Params
	)
	{
		if (IsInRenderingThread()) {
			DispatchResetThread(GetImmediateCommandList_ForRenderCommand(), Params);
		}else{
			DispatchResetGameThread(Params);
		}
	}
	
	static void ReleasePersistentBuffers();
};


// This is a static blueprint library that can be used to invoke our compute shader from blueprints.
UCLASS()
class COMPUTESHADER_API USComputeShaderLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	static void ExecuteRTComputeShader(UTextureRenderTarget2D* RT)
	{
		if (!RT)
		{
			return;
		}
		RT->Filter = TF_Nearest;
		
		UE_LOG(LogTemp, Warning, TEXT("[Dispatch thread] : executing from the top"));
		// Create a dispatch parameters struct and fill it the input array with our args
		FComputeShaderDispatchParams Params(RT->SizeX, RT->SizeY, 1);
		Params.RenderTarget = RT->GameThread_GetRenderTargetResource();

		FSComputeShaderInterface::Dispatch(Params);
	}
	
	// On function call, spawns a / set of pixels of XYZ colour; todo: update cpp 
	UFUNCTION(BlueprintCallable)
	static void CallSpawn(UTextureRenderTarget2D* RT, FVector2f PxCoord, int MaterialIndex);
	
	UFUNCTION(BlueprintCallable)
	static void CallReset(UTextureRenderTarget2D* RT);
	
	UFUNCTION(BlueprintCallable)
	static void VoidData(UTextureRenderTarget2D* RT);
};
