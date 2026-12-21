#pragma once

// 1. Standard Library Includes
#include <cstdint>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{

			/// <summary>
			/// Identifies the hardware execution backend selected to process compute tasks.
			/// Defines the CPU execution tier, spanning portable scalar logic and vector SIMD extensions.
			/// </summary>
			enum class ComputeBackend : uint32_t
			{
				/// <summary>Dynamic heuristic resolving the optimal supported CPU backend.</summary>
				AutoSelect = 0,

				/// <summary>Dynamic heuristic resolving the highest available vector or scalar instruction set on the CPU.</summary>
				AutoSelectCpu = 1,

				/// <summary>Universal portable scalar algorithm operating on standard integer registers without SIMD dependencies.</summary>
				ScalarStandard = 2,

				/// <summary>Hardware bit manipulation backend leveraging x86 PDEP and PEXT instructions (BMI2).</summary>
				ScalarBmi2 = 3,

				/// <summary>128-bit legacy vector backend executing via Streaming SIMD Extensions 2.</summary>
				SimdSse2 = 4,

				/// <summary>128-bit vector backend leveraging byte shuffle instructions (PSHUFB) via SSSE3.</summary>
				SimdSsse3 = 5,

				/// <summary>256-bit vector backend executing via Advanced Vector Extensions 2.</summary>
				SimdAvx2 = 6,

				/// <summary>512-bit vector backend leveraging AVX-512 Foundation, Byte/Word, and VBMI extensions.</summary>
				SimdAvx512 = 7,

				/// <summary>128-bit vector backend executing via ARM Advanced SIMD (NEON) instructions.</summary>
				SimdNeon = 8,

				/// <summary>Variable length vector backend executing via ARM Scalable Vector Extension.</summary>
				SimdSve = 9,

				/// <summary>Variable length vector backend executing via ARM Scalable Vector Extension 2.</summary>
				SimdSve2 = 10,
			};

		}
	}
}