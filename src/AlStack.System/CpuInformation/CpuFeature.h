#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		/// <summary>
		/// Bitmask of detected CPU instruction set extensions and architectural feature flags.
		/// </summary>
		[Platform::Metadata::Flags]
		public enum class CpuFeature : uint32
		{
			/// <summary>No hardware acceleration features.</summary>
			None = 0u,
			/// <summary>x86/x64 SSE2.</summary>
			X86Sse2 = (1u << 0),
			/// <summary>x86/x64 SSE3.</summary>
			X86Sse3 = (1u << 1),
			/// <summary>x86/x64 SSSE3.</summary>
			X86Ssse3 = (1u << 2),
			/// <summary>x86/x64 SSE4.1.</summary>
			X86Sse41 = (1u << 3),
			/// <summary>x86/x64 SSE4.2.</summary>
			X86Sse42 = (1u << 4),
			/// <summary>x86/x64 AVX.</summary>
			X86Avx = (1u << 5),
			/// <summary>x86/x64 AVX2.</summary>
			X86Avx2 = (1u << 6),
			/// <summary>x86/x64 AVX-512F.</summary>
			X86Avx512F = (1u << 7),
			/// <summary>x86/x64 BMI1.</summary>
			X86Bmi1 = (1u << 8),
			/// <summary>x86/x64 BMI2.</summary>
			X86Bmi2 = (1u << 9),
			/// <summary>ARM NEON.</summary>
			ArmNeon = (1u << 16),
			/// <summary>ARM SVE.</summary>
			ArmSve = (1u << 17),
			/// <summary>ARM SVE2.</summary>
			ArmSve2 = (1u << 18)
		};
	}
}