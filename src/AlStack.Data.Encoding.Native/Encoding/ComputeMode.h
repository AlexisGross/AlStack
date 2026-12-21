#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Data
	{
		namespace Encoding
		{
			namespace Native
			{
				/// <summary>
				/// Specifies the hardware execution backend to utilize for high-throughput encoding and decoding algorithms.
				/// </summary>
				enum class ComputeMode
				{
					/// <summary>
					/// Single-threaded scalar general-purpose CPU execution.
					/// </summary>
					Scalar,

					/// <summary>
					/// Hardware-accelerated CPU scalar execution utilizing advanced Bit Manipulation Instructions (BMI1, BMI2, POPCNT, LZCNT, TZCNT).
					/// </summary>
					ScalarBitManipulation,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using SSE2 instructions (baseline for x64).
					/// </summary>
					SimdSse2,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using SSE3 instructions.
					/// </summary>
					SimdSse3,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using SSSE3 instructions (Crucial for 128-bit shuffles).
					/// </summary>
					SimdSsse3,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using SSE4.1 instructions.
					/// </summary>
					SimdSse41,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using SSE4.2 instructions.
					/// </summary>
					SimdSse42,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using AVX instructions.
					/// </summary>
					SimdAvx,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using AVX2 instructions (Standard for 256-bit).
					/// </summary>
					SimdAvx2,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using AVX-512 instructions.
					/// </summary>
					SimdAvx512,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using ARM NEON instructions.
					/// </summary>
					SimdNeon,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using ARM SVE (Scalable Vector Extension).
					/// </summary>
					SimdSve,

					/// <summary>
					/// Hardware-accelerated CPU vectorization using ARM SVE2.
					/// </summary>
					SimdSve2,

					/// <summary>
					/// Hardware-accelerated compute pipeline using DirectCompute / GPU pipelines.
					/// </summary>
					GPU,

					/// <summary>
					/// Automatically determines and selects the optimal CPU instruction set (ignoring GPU) based on runtime CPU interrogation (CPUID).
					/// </summary>
					AutoSelectCpu,

					/// <summary>
					/// Automatically determines and selects the absolute optimal backend, including the GPU if available.
					/// </summary>
					AutoSelect
				};
			}
		}
	}
}