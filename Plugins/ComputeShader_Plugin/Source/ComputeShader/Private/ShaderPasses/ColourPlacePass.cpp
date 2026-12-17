#include "ShaderPasses/ColourPlacePass.h"

// Implementation       C++ kernel name          Path to shader.usf             HLSL kernel name       Shader type
IMPLEMENT_GLOBAL_SHADER(FKClear, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Clear", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FKReset, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Reset", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FKSwap, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Swap", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FKSpawn, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Spawn", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FKFalling, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Falling", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FKDiagonal, "/ComputeShaderShaders/ComputeShader/SandSim.usf", "K_Diagonal", SF_Compute);