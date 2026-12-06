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

	
void USComputeShaderLibrary::SetPixel(UTextureRenderTarget2D* RT, FIntPoint PxCoord, FVector PxColour)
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
	FSComputeShaderInterface::Dispatch(Params);
}


void FSComputeShaderInterface::DispatchRenderThread(FRHICommandListImmediate& RHICmdList, FComputeShaderDispatchParams Params) {
	FRDGBuilder GraphBuilder(RHICmdList);
UE_LOG(LogTemp, Warning, TEXT("[Dispatch thread] : running the compute shader!"));
	{
		SCOPE_CYCLE_COUNTER(STAT_SandSim_Execute);
		DECLARE_GPU_STAT(SComputeShader);
		RDG_EVENT_SCOPE(GraphBuilder, "SComputeShader");
		RDG_GPU_STAT_SCOPE(GraphBuilder, SComputeShader);
		// unreal profiling metrics
		
		typename FKClear::FPermutationDomain PermutationVector;
		
		// Add any static permutation options here
		// PermutationVector.Set<FExampleComputeShader::FMyPermutationName>(12345);

		TShaderMapRef<FKClear> ComputeShader(GetGlobalShaderMap(GMaxRHIFeatureLevel), PermutationVector);
		

		bool bIsShaderValid = ComputeShader.IsValid();

		if (bIsShaderValid) {
			FKClear::FParameters* PassParameters = GraphBuilder.AllocParameters<FKClear::FParameters>();
			
			FRDGTextureDesc Desc(FRDGTextureDesc::Create2D(Params.RenderTarget->GetSizeXY(), PF_B8G8R8A8, FClearValueBinding::White, TexCreate_RenderTargetable | TexCreate_ShaderResource | TexCreate_UAV));
			FRDGTextureRef TmpTexture = GraphBuilder.CreateTexture(Desc, TEXT("ComputeShader_TempTexture"));
			FRDGTextureRef TargetTexture = RegisterExternalTexture(GraphBuilder, Params.RenderTarget->GetRenderTargetTexture(), TEXT("ComputeShader_RT"));
			
			PassParameters->RenderTarget = GraphBuilder.CreateUAV(TmpTexture);
			PassParameters->RenderSize = FUintVector2(256, 256);
			
			TArray<FComputeShaderDispatchParams::FPowderMaterial> PaletteData;
			FComputeShaderDispatchParams::FPowderMaterial Sand;
			Sand.Colour = FVector3f(0.9f, 0.8f, 0.4f);
			Sand.Density = 3;
			Sand.GravityType = 1;
			PaletteData.Add(Sand);

			FComputeShaderDispatchParams::FPowderMaterial Water;
			Water.Colour = FVector3f(0.1f, 0.3f, 0.9f);
			Water.Density = 2;
			Water.GravityType = 2;
			PaletteData.Add(Water);
			
			int numElements = PaletteData.Num(); 
			FRDGBufferRef PaletteBuffer = CreateStructuredBuffer(
				GraphBuilder, 
				TEXT("PxPalette"), 
				sizeof(FComputeShaderDispatchParams::FPowderMaterial), 
				numElements, 
				PaletteData.GetData(), 
				sizeof(FComputeShaderDispatchParams::FPowderMaterial) * numElements);
			PassParameters->Pxpalette = GraphBuilder.CreateUAV(PaletteBuffer);
			
			int NumElements = PassParameters->RenderSize.X * PassParameters->RenderSize.Y;
			FRDGBufferRef Data1Buffer = GraphBuilder.CreateBuffer(
				FRDGBufferDesc::CreateStructuredDesc(sizeof(int32), NumElements),
	TEXT("Data1Buffer"));
			FRDGBufferRef Data2Buffer = GraphBuilder.CreateBuffer(
				FRDGBufferDesc::CreateStructuredDesc(sizeof(int32), NumElements),
	TEXT("Data2Buffer"));
			
			PassParameters->Data1 = GraphBuilder.CreateUAV(Data1Buffer);
			PassParameters->Data2 = GraphBuilder.CreateUAV(Data2Buffer);
			PassParameters->selectedMaterial = 1;
			
			//Ideal rotation: KClear -> KFalling -> KDiagonal -> KSwap -> KColour / to rendertarget
			auto GroupCount = FComputeShaderUtils::GetGroupCount(FIntVector(Params.X, Params.Y, Params.Z), FComputeShaderUtils::kGolden2DGroupSize);
			
			// Clear kernel
			FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("ClearCS"), ComputeShader, PassParameters, GroupCount);
			
			// Spawn kernel
			{
				FKSpawn::FParameters* SpawnParams = GraphBuilder.AllocParameters<FKSpawn::FParameters>();
				FKSpawn::FPermutationDomain SpawnPermutationVector;
				TShaderMapRef<FKSpawn> SpawnCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), SpawnPermutationVector);
				
				SpawnParams->RenderTarget = PassParameters->RenderTarget;
				SpawnParams->RenderSize = PassParameters->RenderSize;
				SpawnParams->selectedMaterial = PassParameters->selectedMaterial;
				SpawnParams->Data1 = PassParameters->Data1;
				SpawnParams->Data2 = PassParameters->Data2;
				
				SpawnParams->Pxpalette;
				
				//FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("SpawnCS"), SpawnCS, SpawnParams, GroupCount);
			}
			
			// Falling kernel
			{
				FKFalling::FParameters* FallingParams = GraphBuilder.AllocParameters<FKFalling::FParameters>();
				FKFalling::FPermutationDomain FallingPermutationVector;
				TShaderMapRef<FKFalling> FallingCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), FallingPermutationVector);
				
				FallingParams->RenderTarget = PassParameters->RenderTarget;
				FallingParams->RenderSize = PassParameters->RenderSize;
				FallingParams->selectedMaterial = PassParameters->selectedMaterial;
				FallingParams->Data1 = PassParameters->Data1;
				FallingParams->Data2 = PassParameters->Data2;
				
				FallingParams->Pxpalette;
				
				//FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("FallingCS"), FallingCS, FallingParams, GroupCount);
			}
			
			// Swap kernel
			{
				FKSwap::FParameters* SwapParams = GraphBuilder.AllocParameters<FKSwap::FParameters>();
				FKSwap::FPermutationDomain SwapPermutationVector;
				TShaderMapRef<FKSwap> SwapCS(GetGlobalShaderMap(GMaxRHIFeatureLevel), SwapPermutationVector);
				
				SwapParams->RenderTarget = PassParameters->RenderTarget;
				SwapParams->RenderSize = PassParameters->RenderSize;
				SwapParams->selectedMaterial = PassParameters->selectedMaterial;
				SwapParams->Data1 = PassParameters->Data1;
				SwapParams->Data2 = PassParameters->Data2;
				
				SwapParams->Pxpalette;
				
				//FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("SwapCS"), SwapCS, SwapParams, GroupCount);
			}
			
			
			// incompatible with AddPass (within this func), but replaces below pass
			//FComputeShaderUtils::Dispatch(RHICmdList, ComputeShader, *PassParameters, GroupCount);
			
			// happens every frame
			/*GraphBuilder.AddPass(
				RDG_EVENT_NAME("ExecuteClearShader"),
				PassParameters,
				ERDGPassFlags::AsyncCompute,
				[&PassParameters, ComputeShader, GroupCount](FRHIComputeCommandList& RHICmdList)
			{
				FComputeShaderUtils::Dispatch(RHICmdList, ComputeShader, *PassParameters, GroupCount); // to be sequenced
			});
			*/
			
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
}