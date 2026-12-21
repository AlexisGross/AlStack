#include "pch.h"

// 1. Related Header
#include "Dispatch/Dispatcher.h"

// 2. Standard Library Includes
#include <array>
#include <cstdint>
#include <system_error>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::System::Native;
using namespace std;

namespace
{
	/// <summary>Display names of the compute backends, indexed by the backend enumeration value.</summary>
	constexpr array<const char*, 12> BackendNames = {
		"AutoSelect",
		"AutoSelectCpu",
		"ScalarStandard",
		"ScalarBmi2",
		"SimdSse2",
		"SimdSsse3",
		"SimdAvx2",
		"SimdAvx512",
		"SimdNeon",
		"SimdSve",
		"SimdSve2"
	};
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

ComputeBackend Dispatcher::ResolveBackend(ComputeBackend requested, CpuFeature features)
{
	switch (requested)
	{
	case ComputeBackend::AutoSelect:
	case ComputeBackend::AutoSelectCpu:
		// Evaluate x86 vector capabilities in descending performance order
		if (IsBackendSupported(ComputeBackend::SimdAvx512, features))
		{
			return ComputeBackend::SimdAvx512;
		}
		if (IsBackendSupported(ComputeBackend::SimdAvx2, features))
		{
			return ComputeBackend::SimdAvx2;
		}
		if (IsBackendSupported(ComputeBackend::SimdSsse3, features))
		{
			return ComputeBackend::SimdSsse3;
		}
		if (IsBackendSupported(ComputeBackend::SimdSse2, features))
		{
			return ComputeBackend::SimdSse2;
		}

		// Evaluate ARM vector capabilities in descending performance order
		if (IsBackendSupported(ComputeBackend::SimdSve2, features))
		{
			return ComputeBackend::SimdSve2;
		}
		if (IsBackendSupported(ComputeBackend::SimdSve, features))
		{
			return ComputeBackend::SimdSve;
		}
		if (IsBackendSupported(ComputeBackend::SimdNeon, features))
		{
			return ComputeBackend::SimdNeon;
		}

		return ComputeBackend::ScalarStandard;

	case ComputeBackend::ScalarStandard:
	case ComputeBackend::ScalarBmi2:
	case ComputeBackend::SimdSse2:
	case ComputeBackend::SimdSsse3:
	case ComputeBackend::SimdAvx2:
	case ComputeBackend::SimdAvx512:
	case ComputeBackend::SimdNeon:
	case ComputeBackend::SimdSve:
	case ComputeBackend::SimdSve2:
		if (IsBackendSupported(requested, features))
		{
			return requested;
		}
		break;

	}

	throw system_error(
		error_code(static_cast<int>(errc::not_supported), generic_category()),
		"Requested compute backend is not supported on this hardware");
}

bool Dispatcher::IsBackendSupported(ComputeBackend backend, CpuFeature features)
{
	switch (backend)
	{
	case ComputeBackend::ScalarStandard:
		return true;

	case ComputeBackend::ScalarBmi2:
#if defined(_M_IX86) || defined(_M_X64) || defined(__x86_64__) || defined(__i386__)
		return HasFeature(features, CpuFeature::X86Bmi2);
#else
		return false;
#endif // defined(_M_IX86) || defined(_M_X64) || defined(__x86_64__) || defined(__i386__)

	case ComputeBackend::SimdSse2:
		return HasFeature(features, CpuFeature::X86Sse2);

	case ComputeBackend::SimdSsse3:
		return HasFeature(features, CpuFeature::X86Ssse3);

	case ComputeBackend::SimdAvx2:
		return HasFeature(features, CpuFeature::X86Avx2);

	case ComputeBackend::SimdAvx512:
		return HasFeature(features, CpuFeature::X86Avx512F | CpuFeature::X86Avx512Bw | CpuFeature::X86Avx512Vbmi);

	case ComputeBackend::SimdNeon:
		return HasFeature(features, CpuFeature::ArmNeon);

	case ComputeBackend::SimdSve:
		return HasFeature(features, CpuFeature::ArmSve);

	case ComputeBackend::SimdSve2:
		return HasFeature(features, CpuFeature::ArmSve2);

	case ComputeBackend::AutoSelect:
	case ComputeBackend::AutoSelectCpu:
		return true;

	default:
		return false;
	}
}

uint32_t Dispatcher::ResolveThreadCount(const ExecutionConfig& config) noexcept
{
	switch (config.Threading)
	{
	case ThreadingModel::SingleThreaded:
		return 1u;

	case ThreadingModel::AllThreads:
		return CpuInformation::GetLogicalProcessorCount();

	case ThreadingModel::CustomThreadCount:
		return config.ThreadCount > 0u ? config.ThreadCount : 1u;

	case ThreadingModel::Auto:
	default:
		return CpuInformation::GetPhysicalCoreCount();
	}
}

const char* Dispatcher::ToString(ComputeBackend backend)
{
	const auto index = static_cast<size_t>(backend);
	return index < BackendNames.size() ? BackendNames[index] : "Unknown";
}

#pragma endregion // 6. Public Methods