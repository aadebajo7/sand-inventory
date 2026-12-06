#include "ShaderPasses/ColourPlacePass.h"

IMPLEMENT_GLOBAL_SHADER(FKClear, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Clear", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FKSwap, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Swap", SF_Compute);

//IMPLEMENT_GLOBAL_SHADER(FKFalling, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Falling", SF_Compute);
//IMPLEMENT_GLOBAL_SHADER(FKDiagonal, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Diagonal", SF_Compute);
//IMPLEMENT_GLOBAL_SHADER(FKSwapBuffers, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_SwapBuffers", SF_Compute);