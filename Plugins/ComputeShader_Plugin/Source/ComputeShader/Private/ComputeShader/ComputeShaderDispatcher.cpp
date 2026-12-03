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

DECLARE_STATS_GROUP(TEXT("SComputeShader"), STATGROUP_SComputeShader, STATCAT_Advanced);
DECLARE_CYCLE_STAT(TEXT("SComputeShader Execute"), STAT_SComputeShader_Execute, STATGROUP_SComputeShader);

	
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
		SCOPE_CYCLE_COUNTER(STAT_SComputeShader_Execute);
		DECLARE_GPU_STAT(SComputeShader);
		RDG_EVENT_SCOPE(GraphBuilder, "SComputeShader");
		RDG_GPU_STAT_SCOPE(GraphBuilder, SComputeShader);
		// unreal profiling metrics
		
		typename FSComputeShader::FPermutationDomain PermutationVector;
		
		// Add any static permutation options here
		// PermutationVector.Set<FExampleComputeShader::FMyPermutationName>(12345);

		TShaderMapRef<FSComputeShader> ComputeShader(GetGlobalShaderMap(GMaxRHIFeatureLevel), PermutationVector);
		

		bool bIsShaderValid = ComputeShader.IsValid();

		if (bIsShaderValid) {
			FSComputeShader::FParameters* PassParameters = GraphBuilder.AllocParameters<FSComputeShader::FParameters>();
			
			FRDGTextureDesc Desc(FRDGTextureDesc::Create2D(Params.RenderTarget->GetSizeXY(), PF_B8G8R8A8, FClearValueBinding::White, TexCreate_RenderTargetable | TexCreate_ShaderResource | TexCreate_UAV));
			FRDGTextureRef TmpTexture = GraphBuilder.CreateTexture(Desc, TEXT("ComputeShader_TempTexture"));
			FRDGTextureRef TargetTexture = RegisterExternalTexture(GraphBuilder, Params.RenderTarget->GetRenderTargetTexture(), TEXT("ComputeShader_RT"));
			PassParameters->RenderTarget = GraphBuilder.CreateUAV(TmpTexture);
			
			/*
			if (Params.RenderTarget)
			{
				FIntPoint RTSize = Params.RenderTarget->GetSizeXY();
				PassParameters->RTwidth = RTSize.X;
				PassParameters->RTheight = RTSize.Y;
			}*/
			
			//PassParameters->Pxpalette = PowderMaterial newMat;
			//PassParameters->selectedMaterial = 0;
			//PassParameters->Data1 = ;
			//PassParameters->Data2 = ;
			
			
			// RGB Channels 
			//FRDGTextureRef RedTex = GraphBuilder.CreateTexture(Desc, TEXT("Grid.R"));
			//FRDGTextureRef RGBTex = GraphBuilder.CreateTexture(Desc, TEXT("Px.Colour"));

			
			
			// Red
			/*{
				FCRed::FParameters* P = GraphBuilder.AllocParameters<FCRed::FParameters>();
				P->CellSize = 16;
				P->Channel = GraphBuilder.CreateUAV(RedTex);
				P->PixelCoord = Params.PixelCoord;
				P->PixelColour = Params.PixelColour;
				TShaderMapRef<FCRed> CS(GetGlobalShaderMap(GMaxRHIFeatureLevel), FCRed::FPermutationDomain());
				FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("RedCS"), CS, P, GroupCount);
				PassParameters->RedTex = RedTex;
			}*/
			
			//Ideal rotation: KClear -> KFalling -> KDiagonal -> KSwap -> KColour / to rendertarget
			
			
			auto GroupCount = FComputeShaderUtils::GetGroupCount(FIntVector(Params.X, Params.Y, Params.Z), FComputeShaderUtils::kGolden2DGroupSize);
			GraphBuilder.AddPass(
				RDG_EVENT_NAME("ExecuteComputeShader"),
				PassParameters,
				ERDGPassFlags::AsyncCompute,
				[&PassParameters, ComputeShader, GroupCount](FRHIComputeCommandList& RHICmdList)
			{
				FComputeShaderUtils::Dispatch(RHICmdList, ComputeShader, *PassParameters, GroupCount);
			});
			
			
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