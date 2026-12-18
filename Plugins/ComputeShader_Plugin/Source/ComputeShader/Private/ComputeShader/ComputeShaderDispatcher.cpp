#include "ComputeShader/Public/ComputeShader/ComputeShaderDispatcher.h"
#include "PixelShaderUtils.h"
#include "MeshPassProcessor.inl"
#include "StaticMeshResources.h"
#include "DynamicMeshBuilder.h"
#include "RenderGraphResources.h"
#include "GlobalShader.h"
#include "UnifiedBuffer.h"
#include "CanvasTypes.h"
#include "ConstraintsEvaluationGraph.h"
#include "HLSLTypeAliases.h"
#include "MeshDrawShaderBindings.h"
#include "RHIGPUReadback.h"
#include "MeshPassUtils.h"
#include "MaterialShader.h"

#include "ShaderPasses/ColourPlacePass.h"

DECLARE_STATS_GROUP(TEXT("SandSim"), STATGROUP_SandSim, STATCAT_Advanced);
DECLARE_CYCLE_STAT(TEXT("SandSim Execute"), STAT_SandSim_Execute, STATGROUP_SandSim);

// Global buffers
TRefCountPtr<FRDGPooledBuffer> GPooledData1;
TRefCountPtr<FRDGPooledBuffer> GPooledData2;
	
void USComputeShaderLibrary::CallSpawn(UTextureRenderTarget2D* RT, FVector2f PxCoord, int MaterialIndex)
{
	if (!RT || RT->SizeX < 1 || RT->SizeY < 1)
	{
		return;
	}
	FComputeShaderDispatchParams Params(RT->SizeX, RT->SizeY, 1);
	FTextureRenderTargetResource* Res = RT->GameThread_GetRenderTargetResource();
	if (!Res)
	{
		return;
	}
	
	Params.RenderTarget = Res;
	Params.curMaterialIndex = MaterialIndex;
	Params.curLocation = PxCoord;
	FSComputeShaderInterface::DispatchSpawner(Params);
}

void USComputeShaderLibrary::CallReset(UTextureRenderTarget2D* RT)
{
	if (!RT || RT->SizeX < 1 || RT->SizeY < 1)
	{
		return;
	}
	FComputeShaderDispatchParams Params(RT->SizeX, RT->SizeY, 1);
	FTextureRenderTargetResource* Res = RT->GameThread_GetRenderTargetResource();
	if (!Res)
	{
		return;
	}
	
	Params.RenderTarget = Res;
	FSComputeShaderInterface::DispatchResetter(Params);
}

void USComputeShaderLibrary::VoidData(UTextureRenderTarget2D* RT)
{
	if (!RT || RT->SizeX < 1 || RT->SizeY < 1)
	{
		return;
	}
	FComputeShaderDispatchParams Params(RT->SizeX, RT->SizeY, 1);
	FTextureRenderTargetResource* Res = RT->GameThread_GetRenderTargetResource();
	if (!Res)
	{
		return;
	}
	
	//Params.RenderTarget = Res;
	FSComputeShaderInterface::ReleasePersistentBuffers();
}

void FSComputeShaderInterface::ReleasePersistentBuffers()
{
	ENQUEUE_RENDER_COMMAND(ReleaseDataBuffers)(
	   [](FRHICommandListImmediate& RHICmdList)
	   {
		   GPooledData1.SafeRelease();
		   GPooledData2.SafeRelease();
	   });
}

void FSComputeShaderInterface::DispatchResetThread(FRHICommandListImmediate& RHICmdList, FComputeShaderDispatchParams Params)
{
	FRDGBuilder GraphBuilder(RHICmdList);
	UE_LOG(LogTemp, Warning, TEXT("[Dispatch thread] : running the RESETTER compute shader!"));
	{
		typename FKReset::FPermutationDomain ResetPermutationVector;
		
		// Add any static permutation options here
		// PermutationVector.Set<FExampleComputeShader::FMyPermutationName>(12345);

		TShaderMapRef<FKReset> ResetCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), ResetPermutationVector);
		

		bool bIsShaderValid = ResetCS.IsValid();

		if (bIsShaderValid)
		{
			FKReset::FParameters* PassParameters = GraphBuilder.AllocParameters<FKReset::FParameters>();
			FIntPoint RTSize = Params.RenderTarget->GetSizeXY();
			
			FRDGTextureDesc Desc(FRDGTextureDesc::Create2D(Params.RenderTarget->GetSizeXY(), PF_B8G8R8A8, FClearValueBinding::White, TexCreate_RenderTargetable | TexCreate_ShaderResource | TexCreate_UAV));
			FRDGTextureRef TmpTexture = GraphBuilder.CreateTexture(Desc, TEXT("ComputeShader_TempTexture"));
			FRDGTextureRef TargetTexture = RegisterExternalTexture(GraphBuilder, Params.RenderTarget->GetRenderTargetTexture(), TEXT("ComputeShader_RT"));
			
			PassParameters->RenderSize = FUintVector2(RTSize.X, RTSize.Y);
		
			int renderElements = PassParameters->RenderSize.X * PassParameters->RenderSize.Y;
			TArray<int> renderData;
			renderData.Init(0, renderElements);
			FRDGBufferRef Data1Buffer;
			
			if (!GPooledData1.IsValid())
			{
				Data1Buffer = CreateStructuredBuffer(
				GraphBuilder,
				TEXT("Data1"),
				sizeof(int),
				renderElements,
				renderData.GetData(),
				sizeof(int) * renderElements);
			} else
			{
				Data1Buffer = GraphBuilder.RegisterExternalBuffer(GPooledData1);
			}
			
			auto GroupCount = FComputeShaderUtils::GetGroupCount(FIntVector(Params.X, Params.Y, Params.Z), FComputeShaderUtils::kGolden2DGroupSize);
			
			PassParameters->Data1 = GraphBuilder.CreateUAV(Data1Buffer);
			
			// Reset kernel dispatch
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("ResetCS"), ResetCS, PassParameters, GroupCount);
			

			// Pass pooled params out of the graphbuilder
			GraphBuilder.QueueBufferExtraction(Data1Buffer, &GPooledData1);
			
			// The copy will fail if we don't have matching formats, let's check and make sure we do.
			if (TargetTexture->Desc.Format == PF_B8G8R8A8) {
				AddCopyTexturePass(GraphBuilder, TmpTexture, TargetTexture, FRHICopyTextureInfo());
			} else {
				#if WITH_EDITOR
				GEngine->AddOnScreenDebugMessage((uint64)42145125184, 6.f, FColor::Red, FString(TEXT("The provided render target has an incompatible format (Please change the RT format to: RGBA8).")));
				#endif
			}
			
		} else {
			#if WITH_EDITOR
			GEngine->AddOnScreenDebugMessage((uint64)42145125184, 6.f, FColor::Red, FString(TEXT("The compute shader has a problem.")));
			#endif

			// We exit here as we don't want to crash the game if the shader is not found or has an error.
			
		}
	}

	GraphBuilder.Execute();
	
	// check if valid
	check(GPooledData1);
}


void FSComputeShaderInterface::DispatchSpawnThread(FRHICommandListImmediate& RHICmdList, FComputeShaderDispatchParams Params)
{
	FRDGBuilder GraphBuilder(RHICmdList);
	UE_LOG(LogTemp, Warning, TEXT("[Dispatch thread] : running the SPAWNER compute shader!"));
	{
		typename FKSpawn::FPermutationDomain SpawnPermutationVector;
		
		// Add any static permutation options here
		// PermutationVector.Set<FExampleComputeShader::FMyPermutationName>(12345);

		TShaderMapRef<FKSpawn> SpawnCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), SpawnPermutationVector);
		

		bool bIsShaderValid = SpawnCS.IsValid();

		if (bIsShaderValid)
		{
			FKSpawn::FParameters* PassParameters = GraphBuilder.AllocParameters<FKSpawn::FParameters>();
			FIntPoint RTSize = Params.RenderTarget->GetSizeXY();
			
			FRDGTextureDesc Desc(FRDGTextureDesc::Create2D(Params.RenderTarget->GetSizeXY(), PF_B8G8R8A8, FClearValueBinding::White, TexCreate_RenderTargetable | TexCreate_ShaderResource | TexCreate_UAV));
			FRDGTextureRef TmpTexture = GraphBuilder.CreateTexture(Desc, TEXT("ComputeShader_TempTexture"));
			FRDGTextureRef TargetTexture = RegisterExternalTexture(GraphBuilder, Params.RenderTarget->GetRenderTargetTexture(), TEXT("ComputeShader_RT"));
			
			PassParameters->RenderSize = FUintVector2(RTSize.X, RTSize.Y);
		
			int renderElements = PassParameters->RenderSize.X * PassParameters->RenderSize.Y;
			TArray<int> renderData;
			renderData.Init(0, renderElements);
			FRDGBufferRef Data1Buffer;
			
			if (!GPooledData1.IsValid())
			{
				Data1Buffer = CreateStructuredBuffer(
				GraphBuilder,
				TEXT("Data1"),
				sizeof(int),
				renderElements,
				renderData.GetData(),
				sizeof(int) * renderElements);
			} else
			{
				Data1Buffer = GraphBuilder.RegisterExternalBuffer(GPooledData1);
			}
			
			auto GroupCount = FComputeShaderUtils::GetGroupCount(FIntVector(Params.X, Params.Y, Params.Z), FComputeShaderUtils::kGolden2DGroupSize);
			
			PassParameters->Data1 = GraphBuilder.CreateUAV(Data1Buffer);
			PassParameters->selectedMaterial = Params.curMaterialIndex;
			PassParameters->spawnLoc = Params.curLocation;
			
			// Spawn kernel dispatch
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("SpawnCS"), SpawnCS, PassParameters, GroupCount);
			

			// Pass pooled params out of the graphbuilder
			GraphBuilder.QueueBufferExtraction(Data1Buffer, &GPooledData1);
			
			// The copy will fail if we don't have matching formats, let's check and make sure we do.
			if (TargetTexture->Desc.Format == PF_B8G8R8A8) {
				AddCopyTexturePass(GraphBuilder, TmpTexture, TargetTexture, FRHICopyTextureInfo());
			} else {
				#if WITH_EDITOR
				GEngine->AddOnScreenDebugMessage((uint64)42145125184, 6.f, FColor::Red, FString(TEXT("The provided render target has an incompatible format (Please change the RT format to: RGBA8).")));
				#endif
			}
			
		} else {
			#if WITH_EDITOR
			GEngine->AddOnScreenDebugMessage((uint64)42145125184, 6.f, FColor::Red, FString(TEXT("The compute shader has a problem.")));
			#endif

			// We exit here as we don't want to crash the game if the shader is not found or has an error.
			
		}
	}

	GraphBuilder.Execute();
	
	// check if valid
	check(GPooledData1);
}


void FSComputeShaderInterface::DispatchRenderThread(FRHICommandListImmediate& RHICmdList, FComputeShaderDispatchParams Params) 
{
	FRDGBuilder GraphBuilder(RHICmdList);
	UE_LOG(LogTemp, Warning, TEXT("[Dispatch thread] : running the TICK compute shader!"));
	{
		SCOPE_CYCLE_COUNTER(STAT_SandSim_Execute);
		DECLARE_GPU_STAT(SMainShader);
		RDG_EVENT_SCOPE(GraphBuilder, "SMainShader");
		RDG_GPU_STAT_SCOPE(GraphBuilder, SMainShader);
		// unreal profiling metrics
		
		typename FKSwap::FPermutationDomain SwapPermutationVector;
		
		// Add any static permutation options here
		// PermutationVector.Set<FExampleComputeShader::FMyPermutationName>(12345);

		TShaderMapRef<FKSwap> SwapCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), SwapPermutationVector);
		

		bool bIsShaderValid = SwapCS.IsValid();

		if (bIsShaderValid) {
			FKSwap::FParameters* PassParameters = GraphBuilder.AllocParameters<FKSwap::FParameters>();
			
			FIntPoint RTSize = Params.RenderTarget->GetSizeXY();
			FRDGTextureDesc Desc(FRDGTextureDesc::Create2D(Params.RenderTarget->GetSizeXY(), PF_B8G8R8A8, FClearValueBinding::White, TexCreate_RenderTargetable | TexCreate_ShaderResource | TexCreate_UAV));
			FRDGTextureRef TmpTexture = GraphBuilder.CreateTexture(Desc, TEXT("ComputeShader_TempTexture"));
			FRDGTextureRef TargetTexture = RegisterExternalTexture(GraphBuilder, Params.RenderTarget->GetRenderTargetTexture(), TEXT("ComputeShader_RT"));
			
			PassParameters->RenderTarget = GraphBuilder.CreateUAV(TmpTexture);
			PassParameters->RenderSize = FUintVector2(RTSize.X, RTSize.Y);
			
			// Palette info and material list
			TArray<FComputeShaderDispatchParams::FPowderMaterial> PaletteData;
			FComputeShaderDispatchParams::FPowderMaterial Empty;
			Empty.Colour = FVector4f(0.0f, 0.0f, 0.0f, 1.0f);
			Empty.Density = 0;
			Empty.GravityType = 0;
			Empty.AngleOfRepose = 1;
			PaletteData.Add(Empty);
			
			FComputeShaderDispatchParams::FPowderMaterial Wall;
			Wall.Colour = FVector4f(1.0f, 1.0f, 1.0f, 1.0f);
			Wall.Density = 255;
			Wall.GravityType = 0;
			Wall.AngleOfRepose = 1;
			PaletteData.Add(Wall);
			
			FComputeShaderDispatchParams::FPowderMaterial Glass;
			Glass.Colour = FVector4f(0.68f, 0.91f, 1.0f, 0.5f);
			Glass.Density = 2;
			Glass.GravityType = 1;
			Glass.AngleOfRepose = 20;
			PaletteData.Add(Glass);
			
			FComputeShaderDispatchParams::FPowderMaterial Sand;
			Sand.Colour = FVector4f(0.9f, 0.8f, 0.4f, 1.0f);
			Sand.Density = 3;
			Sand.GravityType = 1;
			Sand.AngleOfRepose = 34;
			PaletteData.Add(Sand);
			
			FComputeShaderDispatchParams::FPowderMaterial Gravel;
			Gravel.Colour = FVector4f(0.33f, 0.33f, 0.33f, 1.0f);
			Gravel.Density = 4;
			Gravel.GravityType = 1;
			Gravel.AngleOfRepose = 45;
			PaletteData.Add(Gravel);
			
			
			int paletteElements = PaletteData.Num();
			FRDGBufferRef PaletteBuffer = CreateStructuredBuffer(
				GraphBuilder, 
				TEXT("PxPalette"), 
				sizeof(FComputeShaderDispatchParams::FPowderMaterial), 
				paletteElements, 
				PaletteData.GetData(), 
				sizeof(FComputeShaderDispatchParams::FPowderMaterial) * paletteElements);
			PassParameters->Pxpalette = GraphBuilder.CreateUAV(PaletteBuffer);
			
			int renderElements = PassParameters->RenderSize.X * PassParameters->RenderSize.Y;
			TArray<int> renderData;
			renderData.Init(0, renderElements);
			FRDGBufferRef Data1Buffer;
			FRDGBufferRef Data2Buffer;
			
			if (!GPooledData1.IsValid())
			{
				Data1Buffer = CreateStructuredBuffer(
				GraphBuilder,
				TEXT("Data1"),
				sizeof(int),
				renderElements,
				renderData.GetData(),
				sizeof(int) * renderElements);
			} else
			{
				Data1Buffer = GraphBuilder.RegisterExternalBuffer(GPooledData1);
			}
			if (!GPooledData2.IsValid())
			{
				Data2Buffer = CreateStructuredBuffer(
				GraphBuilder,
				TEXT("Data2"),
				sizeof(int),
				renderElements,
				renderData.GetData(),
				sizeof(int) * renderElements);
			} else
			{
				Data2Buffer = GraphBuilder.RegisterExternalBuffer(GPooledData2);
			}
			
			PassParameters->Data1 = GraphBuilder.CreateUAV(Data1Buffer);
			PassParameters->Data2 = GraphBuilder.CreateUAV(Data2Buffer);
			
			//Ideal rotation: KClear -> KFalling -> KDiagonal -> KSwap -> repeat
			auto GroupCount = FComputeShaderUtils::GetGroupCount(FIntVector(Params.X, Params.Y, Params.Z), FComputeShaderUtils::kGolden2DGroupSize);
			
			// Falling kernel
				FKFalling::FParameters* FallingParams = GraphBuilder.AllocParameters<FKFalling::FParameters>();
				FKFalling::FPermutationDomain FallingPermutationVector;
				TShaderMapRef<FKFalling> FallingCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), FallingPermutationVector);
				
				FallingParams->Data1 = PassParameters->Data1;
				FallingParams->Data2 = PassParameters->Data2;
				FallingParams->Pxpalette = PassParameters->Pxpalette;
				FallingParams->RenderSize = PassParameters->RenderSize;
			
			
			// Diagonal kernel
				FKDiagonal::FParameters* DiagonalParams = GraphBuilder.AllocParameters<FKDiagonal::FParameters>();
				FKDiagonal::FPermutationDomain DiagonalPermutationVector;
				TShaderMapRef<FKDiagonal> DiagonalCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), DiagonalPermutationVector);
				
				DiagonalParams->Data1 = PassParameters->Data1;
				DiagonalParams->Data2 = PassParameters->Data2;
				DiagonalParams->Pxpalette = PassParameters->Pxpalette;
				DiagonalParams->RenderSize = PassParameters->RenderSize;
				DiagonalParams->rand = 0.4f;
				
			
			// Clear kernel
				FKClear::FParameters* ClearParams = GraphBuilder.AllocParameters<FKClear::FParameters>();
				FKClear::FPermutationDomain ClearPermutationVector;
				TShaderMapRef<FKClear> ClearCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), ClearPermutationVector);
				
				ClearParams->Data2 = PassParameters->Data2;
				ClearParams->RenderSize = PassParameters->RenderSize;
			
			
			// Dispatches
			// Clear kernel dispatch
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("ClearCS"), ClearCS, ClearParams, GroupCount);
			// Falling kernel dispatch
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("FallingCS"), FallingCS, FallingParams, GroupCount);
			// Diagonal kernel dispatch
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("DiagonalCS"), DiagonalCS, DiagonalParams, GroupCount);
			// Swap kernel dispatch
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("SwapCS"), SwapCS, PassParameters, GroupCount);
			
			
			// Pass pooled params out of the graphbuilder
			GraphBuilder.QueueBufferExtraction(Data1Buffer, &GPooledData1);
			GraphBuilder.QueueBufferExtraction(Data2Buffer, &GPooledData2);
			
			// The copy will fail if we don't have matching formats, let's check and make sure we do.
			if (TargetTexture->Desc.Format == PF_B8G8R8A8) {
				AddCopyTexturePass(GraphBuilder, TmpTexture, TargetTexture, FRHICopyTextureInfo());
			} else {
				#if WITH_EDITOR
					GEngine->AddOnScreenDebugMessage((uint64)42145125184, 6.f, FColor::Red, FString(TEXT("The provided render target has an incompatible format (Please change the RT format to: RGBA8).")));
				#endif
			}
			
		} else {
			#if WITH_EDITOR
				GEngine->AddOnScreenDebugMessage((uint64)42145125184, 6.f, FColor::Red, FString(TEXT("The compute shader has a problem.")));
			#endif

			// We exit here as we don't want to crash the game if the shader is not found or has an error.
			
		}
	}

	GraphBuilder.Execute();
	
	// check if valid
	check(GPooledData1);
	check(GPooledData2);
}