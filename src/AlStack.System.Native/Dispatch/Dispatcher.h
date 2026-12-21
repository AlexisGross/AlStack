#pragma once

// 1. Standard Library Includes
#include <cstdint>

// 2. Platform Includes

// 3. Project Includes
#include "Cpu/CpuFeatures.h"
#include "Cpu/CpuInformation.h"
#include "Dispatch/ComputeBackend.h"
#include "Dispatch/ExecutionConfig.h"
#include "Dispatch/ThreadingModel.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			/// <summary>
			/// Hardware capability arbitration engine resolving requested ComputeBackend and ThreadingModel policies
			/// against host CPU feature flags and system topology. Enforces deterministic fail-fast behavior:
			/// requesting an unsupported backend throws std::system_error(errc::not_supported) with zero silent fallbacks.
			/// </summary>
			class Dispatcher final
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				Dispatcher() = delete;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Resolves a requested ComputeBackend into a concrete hardware execution path supported by the host CPU.
				/// For AutoSelect and AutoSelectCpu, selects the highest available SIMD tier (e.g. AVX-512 -> AVX2 -> SSSE3 -> SSE2
				/// on x86, or SVE2 -> SVE -> NEON on ARM). If an explicit backend is requested but unsupported, throws std::system_error.
				/// </summary>
				/// <param name="requested">The desired compute backend mode.</param>
				/// <param name="features">The CPU feature mask to evaluate against (defaults to cached hardware features).</param>
				/// <returns>The resolved concrete ComputeBackend.</returns>
				/// <exception cref="std::system_error">Thrown with errc::not_supported if requested backend cannot execute on this hardware.</exception>
				[[nodiscard]] static ComputeBackend ResolveBackend(ComputeBackend requested,
					CpuFeature features = CpuInformation::GetFeatures());

				/// <summary>
				/// Evaluates whether a specific ComputeBackend is physically supported and runnable on the current hardware.
				/// For SimdAvx512, strictly requires that X86Avx512F, X86Avx512Bw, and X86Avx512Vbmi are all present.
				/// </summary>
				/// <param name="backend">The backend to inspect.</param>
				/// <param name="features">The CPU feature mask to evaluate against (defaults to cached hardware features).</param>
				/// <returns>True if the backend is runnable; otherwise, false.</returns>
				[[nodiscard]] static bool IsBackendSupported(ComputeBackend backend,
					CpuFeature features = CpuInformation::GetFeatures());

				/// <summary>
				/// Resolves the effective worker thread count dictated by the specified ExecutionConfig.
				/// Maps SingleThreaded to 1, AllThreads to logical processor count, CustomThreadCount to config.ThreadCount (minimum 1),
				/// and Auto to physical core count.
				/// </summary>
				/// <param name="config">The execution configuration containing threading policies.</param>
				/// <returns>The resolved active worker thread count.</returns>
				[[nodiscard]] static uint32_t ResolveThreadCount(const ExecutionConfig& config) noexcept;

				/// <summary>
				/// Retrieves the human-readable string representation of a ComputeBackend identifier.
				/// </summary>
				/// <param name="backend">The compute backend to stringify.</param>
				/// <returns>A null-terminated string containing the backend name, or "Unknown".</returns>
				[[nodiscard]] static const char* ToString(ComputeBackend backend);

#pragma endregion // 6. Public Methods
			};
		}
	}
}