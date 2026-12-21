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
			/// Strongly typed bitmask of detected CPU instruction set extensions and architectural feature flags.
			/// Bits are segregated by target architecture family (x86/x64 vs ARM64) within a single 64-bit integer.
			/// </summary>
			enum class CpuFeature : uint64_t
			{
				/// <summary>Indicates no hardware acceleration features or an uninitialized feature set.</summary>
				None = 0ull,

				// --- x86 / x64 Instruction Sets (CPUID) ---

				/// <summary>Streaming SIMD Extensions 2 (128-bit integer and double-precision floating point).</summary>
				X86Sse2 = (1ull << 0),

				/// <summary>Streaming SIMD Extensions 3 (horizontal operations, asymmetric complex arithmetic).</summary>
				X86Sse3 = (1ull << 1),

				/// <summary>Supplemental Streaming SIMD Extensions 3 (byte shuffling via PSHUFB, packed integer alignment).</summary>
				X86Ssse3 = (1ull << 2),

				/// <summary>Streaming SIMD Extensions 4.1 (dot products, blend operations, round instructions).</summary>
				X86Sse41 = (1ull << 3),

				/// <summary>Streaming SIMD Extensions 4.2 (string and text processing instructions, CRC32).</summary>
				X86Sse42 = (1ull << 4),

				/// <summary>Advanced Vector Extensions (256-bit floating point vector operations, VEX prefix encoding).</summary>
				X86Avx = (1ull << 5),

				/// <summary>Advanced Vector Extensions 2 (256-bit integer vector operations, broadcast, per-element shifts).</summary>
				X86Avx2 = (1ull << 6),

				/// <summary>AVX-512 Foundation (512-bit vector registers ZMM0-ZMM31, opmask registers k0-k7, EVEX prefix).</summary>
				X86Avx512F = (1ull << 7),

				/// <summary>AVX-512 Byte and Word Instructions (512-bit vector operations on 8-bit and 16-bit integers).</summary>
				X86Avx512Bw = (1ull << 8),

				/// <summary>AVX-512 Vector Byte Manipulation Instructions (permute and cross-lane byte table lookups via VPERMB).</summary>
				X86Avx512Vbmi = (1ull << 9),

				/// <summary>Bit Manipulation Instruction Set 1 (ANDN, BEXTR, BLSI, BLSMSK, BLSR, TZCNT).</summary>
				X86Bmi1 = (1ull << 10),

				/// <summary>Bit Manipulation Instruction Set 2 (BZHI, MULX, PDEP, PEXT, RORX, SARX, SHLX, SHRX).</summary>
				X86Bmi2 = (1ull << 11),

				/// <summary>Hardware Population Count instruction (POPCNT) for calculating Hamming weights.</summary>
				X86Popcnt = (1ull << 12),

				// --- ARM Instruction Sets (ACLE / HWCAP) ---

				/// <summary>ARM Advanced SIMD (NEON) 128-bit vector execution unit.</summary>
				ArmNeon = (1ull << 40),

				/// <summary>ARM Scalable Vector Extension (variable length vector architecture from 128 to 2048 bits).</summary>
				ArmSve = (1ull << 41),

				/// <summary>ARM Scalable Vector Extension 2 (extended integer DSP, bit manipulation, and string processing).</summary>
				ArmSve2 = (1ull << 42)
			};

			/// <summary>
			/// Computes the bitwise OR union of two CPU feature masks.
			/// </summary>
			/// <param name="a">The first operand feature mask.</param>
			/// <param name="b">The second operand feature mask.</param>
			/// <returns>A new CpuFeature mask representing the union of both operands.</returns>
			[[nodiscard]] constexpr inline CpuFeature operator|(CpuFeature a, CpuFeature b) noexcept
			{
				return static_cast<CpuFeature>(static_cast<uint64_t>(a) | static_cast<uint64_t>(b));
			}

			/// <summary>
			/// Computes the bitwise AND intersection of two CPU feature masks.
			/// </summary>
			/// <param name="a">The first operand feature mask.</param>
			/// <param name="b">The second operand feature mask.</param>
			/// <returns>A new CpuFeature mask representing common features present in both operands.</returns>
			[[nodiscard]] constexpr inline CpuFeature operator&(CpuFeature a, CpuFeature b) noexcept
			{
				return static_cast<CpuFeature>(static_cast<uint64_t>(a) & static_cast<uint64_t>(b));
			}

			/// <summary>
			/// Computes the bitwise XOR symmetric difference of two CPU feature masks.
			/// </summary>
			/// <param name="a">The first operand feature mask.</param>
			/// <param name="b">The second operand feature mask.</param>
			/// <returns>A new CpuFeature mask containing features present in exactly one operand.</returns>
			[[nodiscard]] constexpr inline CpuFeature operator^(CpuFeature a, CpuFeature b) noexcept
			{
				return static_cast<CpuFeature>(static_cast<uint64_t>(a) ^ static_cast<uint64_t>(b));
			}

			/// <summary>
			/// Computes the bitwise NOT inversion of a CPU feature mask.
			/// </summary>
			/// <param name="a">The operand feature mask to invert.</param>
			/// <returns>The bitwise inverted CpuFeature mask.</returns>
			[[nodiscard]] constexpr inline CpuFeature operator~(CpuFeature a) noexcept
			{
				return static_cast<CpuFeature>(~static_cast<uint64_t>(a));
			}

			/// <summary>
			/// Assigns the bitwise OR union of two CPU feature masks into the left operand.
			/// </summary>
			/// <param name="a">The destination feature mask.</param>
			/// <param name="b">The feature mask to combine.</param>
			/// <returns>Reference to the updated destination mask.</returns>
			inline CpuFeature& operator|=(CpuFeature& a, CpuFeature b) noexcept
			{
				a = a | b;
				return a;
			}

			/// <summary>
			/// Assigns the bitwise AND intersection of two CPU feature masks into the left operand.
			/// </summary>
			/// <param name="a">The destination feature mask.</param>
			/// <param name="b">The feature mask to intersect.</param>
			/// <returns>Reference to the updated destination mask.</returns>
			inline CpuFeature& operator&=(CpuFeature& a, CpuFeature b) noexcept
			{
				a = a & b;
				return a;
			}

			/// <summary>
			/// Assigns the bitwise XOR difference of two CPU feature masks into the left operand.
			/// </summary>
			/// <param name="a">The destination feature mask.</param>
			/// <param name="b">The feature mask to differentiate.</param>
			/// <returns>Reference to the updated destination mask.</returns>
			inline CpuFeature& operator^=(CpuFeature& a, CpuFeature b) noexcept
			{
				a = a ^ b;
				return a;
			}

			/// <summary>
			/// Evaluates whether all processor feature flags specified in the required mask are present within the features set.
			/// </summary>
			/// <param name="features">The collection of available processor feature flags.</param>
			/// <param name="required">The mandatory feature flags to evaluate.</param>
			/// <returns>True if every bit in required is set in features and required is not None; otherwise, false.</returns>
			[[nodiscard]] constexpr inline bool HasFeature(CpuFeature features, CpuFeature required) noexcept
			{
				if (required == CpuFeature::None)
				{
					return false;
				}
				const uint64_t requiredMask = static_cast<uint64_t>(required);
				return (static_cast<uint64_t>(features) & requiredMask) == requiredMask;
			}

		}
	}
}