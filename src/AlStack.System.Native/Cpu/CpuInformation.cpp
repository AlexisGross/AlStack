#include "pch.h"

// 1. Related Header
#include "Cpu/CpuInformation.h"

// 2. Standard Library Includes
#include <array>
#include <cstdint>
#include <cstring>
#include <string>

// 3. Platform Includes
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // !WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif // defined(_WIN32)

#if defined(_MSC_VER)
#include <intrin.h>
#if defined(_M_IX86) || defined(_M_X64)
#include <immintrin.h>
#endif // defined(_M_IX86) || defined(_M_X64)
#elif defined(__GNUC__) || defined(__clang__)
#if defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#include <immintrin.h>
#endif // defined(__x86_64__) || defined(__i386__)
#if defined(__linux__)
#include <unistd.h>
#if defined(__aarch64__) || defined(__arm__)
#include <sys/auxv.h>
#include <asm/hwcap.h>
#endif // defined(__aarch64__) || defined(__arm__)
#endif // defined(__linux__)
#endif // defined(_MSC_VER)

// 4. Project Includes

using namespace AlStack::System::Native;
using namespace std;

namespace
{
	/// <summary>Executes CPUID for the given leaf (sub-leaf 0) in a compiler-portable way.</summary>
	/// <param name="cpuInfo">Receives EAX, EBX, ECX, and EDX; all zero on non-x86 targets.</param>
	/// <param name="leaf">The CPUID leaf.</param>
	void ExecuteCpuId(int cpuInfo[4], int leaf) noexcept
	{
#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
		__cpuid(cpuInfo, leaf);
#elif (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__i386__))
		__cpuid_count(leaf, 0, cpuInfo[0], cpuInfo[1], cpuInfo[2], cpuInfo[3]);
#else
		(void)leaf;
		cpuInfo[0] = cpuInfo[1] = cpuInfo[2] = cpuInfo[3] = 0;
#endif // defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
	}

	/// <summary>Executes CPUID for the given leaf and sub-leaf in a compiler-portable way.</summary>
	/// <param name="cpuInfo">Receives EAX, EBX, ECX, and EDX; all zero on non-x86 targets.</param>
	/// <param name="leaf">The CPUID leaf.</param>
	/// <param name="subLeaf">The CPUID sub-leaf (ECX input).</param>
	void ExecuteCpuIdEx(int cpuInfo[4], int leaf, int subLeaf) noexcept
	{
#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
		__cpuidex(cpuInfo, leaf, subLeaf);
#elif (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__i386__))
		__cpuid_count(leaf, subLeaf, cpuInfo[0], cpuInfo[1], cpuInfo[2], cpuInfo[3]);
#else
		(void)leaf;
		(void)subLeaf;
		cpuInfo[0] = cpuInfo[1] = cpuInfo[2] = cpuInfo[3] = 0;
#endif // defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
	}

	/// <summary>Reads the XCR0 register (XGETBV 0), which reports the register states the operating system saves (needed to trust AVX/AVX-512 CPUID bits).</summary>
	/// <returns>The XCR0 value, or 0 on non-x86 targets.</returns>
	/// <remarks>Call only after CPUID reports OSXSAVE; otherwise XGETBV faults.</remarks>
	[[nodiscard]] uint64_t ReadXcr0() noexcept
	{
#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
		return _xgetbv(0);
#elif (defined(__GNUC__) || defined(__clang__)) && (defined(__x86_64__) || defined(__i386__))
		uint32_t eax = 0;
		uint32_t edx = 0;
		__asm__ volatile("xgetbv" : "=a"(eax), "=d"(edx) : "c"(0));
		return (static_cast<uint64_t>(edx) << 32) | eax;
#else
		return 0ull;
#endif // defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

CpuFeature CpuInformation::GetFeatures()
{
	static const CpuFeature features = DetectFeatures();
	return features;
}

bool CpuInformation::IsSupported(CpuFeature required)
{
	return HasFeature(GetFeatures(), required);
}

uint32_t CpuInformation::GetLogicalProcessorCount()
{
#if defined(_WIN32)
	SYSTEM_INFO systemInfo;
	GetSystemInfo(&systemInfo);
	return static_cast<uint32_t>(systemInfo.dwNumberOfProcessors);
#elif defined(__linux__)
	const long count = sysconf(_SC_NPROCESSORS_ONLN);
	return count > 0 ? static_cast<uint32_t>(count) : 1u;
#else
	return 1u;
#endif // defined(_WIN32)
}

uint32_t CpuInformation::GetPhysicalCoreCount()
{
#if defined(_WIN32)
#if defined(_M_ARM64) || defined(_M_ARM)
	return GetLogicalProcessorCount();
#elif defined(_M_IX86) || defined(_M_X64)
	DWORD length = 0;
	if (!GetLogicalProcessorInformation(nullptr, &length))
	{
		const DWORD lastError = GetLastError();
		if (lastError != ERROR_INSUFFICIENT_BUFFER || length == 0)
		{
			return GetLogicalProcessorCount();
		}
	}

	PSYSTEM_LOGICAL_PROCESSOR_INFORMATION buffer =
		static_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION>(_aligned_malloc(length, sizeof(void*) * 2));
	if (buffer == nullptr)
	{
		return GetLogicalProcessorCount();
	}

	uint32_t physicalCores = 0;
	if (GetLogicalProcessorInformation(buffer, &length))
	{
		const DWORD count = length / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION);
		for (DWORD processorRelationshipIndex = 0; processorRelationshipIndex < count; ++processorRelationshipIndex)
		{
			if (buffer[processorRelationshipIndex].Relationship == RelationProcessorCore)
			{
				++physicalCores;
			}
		}
	}

	_aligned_free(buffer);
	return physicalCores > 0 ? physicalCores : GetLogicalProcessorCount();
#else
	return GetLogicalProcessorCount();
#endif // defined(_M_ARM64) || defined(_M_ARM)
#elif defined(__linux__)
	const long count = sysconf(_SC_NPROCESSORS_ONLN);
	return count > 0 ? static_cast<uint32_t>(count) : 1u;
#else
	return GetLogicalProcessorCount();
#endif // defined(_WIN32)
}

string CpuInformation::GetVendorAndBrand()
{
#if defined(_M_IX86) || defined(_M_X64) || defined(__x86_64__) || defined(__i386__)
	int cpuInfo[4] = { 0 };
	ExecuteCpuId(cpuInfo, 0);

	array<char, 13> vendor{};
	memcpy(vendor.data(), &cpuInfo[1], 4);
	memcpy(vendor.data() + 4, &cpuInfo[3], 4);
	memcpy(vendor.data() + 8, &cpuInfo[2], 4);
	vendor[12] = '\0';

	string result = vendor.data();

	int extInfo[4] = { 0 };
	ExecuteCpuId(extInfo, static_cast<int>(0x80000000u));
	const uint32_t maxExtLeaf = static_cast<uint32_t>(extInfo[0]);

	if (maxExtLeaf >= 0x80000004u)
	{
		char brand[49] = { 0 };
		constexpr uint32_t brandStringLeaves[3] = { 0x80000002u, 0x80000003u, 0x80000004u };
		size_t offset = 0;
		for (uint32_t leafIndex : brandStringLeaves)
		{
			int data[4] = { 0 };
			ExecuteCpuId(data, static_cast<int>(leafIndex));
			memcpy(brand + offset, data, sizeof(data));
			offset += sizeof(data);
		}
		brand[48] = '\0';

		string brandString(brand);
		const auto firstNonSpace = brandString.find_first_not_of(" \t\r\n");
		if (firstNonSpace != string::npos)
		{
			const auto lastNonSpace = brandString.find_last_not_of(" \t\r\n");
			brandString = brandString.substr(firstNonSpace, lastNonSpace - firstNonSpace + 1);
			if (!brandString.empty())
			{
				result += " - ";
				result += brandString;
			}
		}
	}

	return result;
#elif defined(_WIN32) && (defined(_M_ARM64) || defined(_M_ARM))
	return "Windows on ARM";
#elif defined(__linux__) && (defined(__aarch64__) || defined(__arm__))
	return "Linux on ARM";
#else
	return "Generic CPU";
#endif // defined(_M_IX86) || defined(_M_X64) || defined(__x86_64__) || defined(__i386__)
}

#pragma endregion // 6. Public Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

CpuFeature CpuInformation::DetectFeatures()
{
	CpuFeature features = CpuFeature::None;

#if defined(_M_IX86) || defined(_M_X64) || defined(__x86_64__) || defined(__i386__)
	int cpuInfo[4] = { 0 };
	ExecuteCpuId(cpuInfo, 0);

	const int maxLeaf = cpuInfo[0];

	bool osAvxSupported = false;
	bool osAvx512Supported = false;

	if (maxLeaf >= 1)
	{
		int leaf1[4] = { 0 };
		ExecuteCpuId(leaf1, 1);

		const uint32_t edx = static_cast<uint32_t>(leaf1[3]);
		const uint32_t ecx = static_cast<uint32_t>(leaf1[2]);

		if (edx & (1u << 26)) features |= CpuFeature::X86Sse2;
		if (ecx & (1u << 0))  features |= CpuFeature::X86Sse3;
		if (ecx & (1u << 9))  features |= CpuFeature::X86Ssse3;
		if (ecx & (1u << 19)) features |= CpuFeature::X86Sse41;
		if (ecx & (1u << 20)) features |= CpuFeature::X86Sse42;
		if (ecx & (1u << 23)) features |= CpuFeature::X86Popcnt;

		// Bit 27 of ECX indicates OSXSAVE support by the OS
		if (ecx & (1u << 27))
		{
			const uint64_t xcr0 = ReadXcr0();
			// XMM (bit 1) and YMM (bit 2) state must be enabled: 0x6
			osAvxSupported = (xcr0 & 0x6ull) == 0x6ull;
			// Opmask (bit 5), ZMM_Hi256 (bit 6), and Hi16_ZMM (bit 7) must be enabled: 0xE6
			osAvx512Supported = osAvxSupported && ((xcr0 & 0xE6ull) == 0xE6ull);
		}

		if (osAvxSupported && (ecx & (1u << 28)))
		{
			features |= CpuFeature::X86Avx;
		}
	}

	if (maxLeaf >= 7)
	{
		int leaf7[4] = { 0 };
		ExecuteCpuIdEx(leaf7, 7, 0);

		const uint32_t ebx = static_cast<uint32_t>(leaf7[1]);
		const uint32_t ecx = static_cast<uint32_t>(leaf7[2]);

		if (ebx & (1u << 3)) features |= CpuFeature::X86Bmi1;
		if (ebx & (1u << 8)) features |= CpuFeature::X86Bmi2;

		if (osAvxSupported && (ebx & (1u << 5)))
		{
			features |= CpuFeature::X86Avx2;
		}

		if (osAvx512Supported)
		{
			if (ebx & (1u << 16)) features |= CpuFeature::X86Avx512F;
			if (ebx & (1u << 30)) features |= CpuFeature::X86Avx512Bw;
			if (ecx & (1u << 1))  features |= CpuFeature::X86Avx512Vbmi;
		}
	}
#elif defined(_WIN32) && (defined(_M_ARM64) || defined(_M_ARM))
	if (IsProcessorFeaturePresent(PF_ARM_V8_INSTRUCTIONS_AVAILABLE))
	{
		features |= CpuFeature::ArmNeon;
	}
#ifdef PF_ARM_SVE_INSTRUCTIONS_AVAILABLE
	if (IsProcessorFeaturePresent(PF_ARM_SVE_INSTRUCTIONS_AVAILABLE))
	{
		features |= CpuFeature::ArmSve;
	}
#endif // PF_ARM_SVE_INSTRUCTIONS_AVAILABLE
#ifdef PF_ARM_SVE2_INSTRUCTIONS_AVAILABLE
	if (IsProcessorFeaturePresent(PF_ARM_SVE2_INSTRUCTIONS_AVAILABLE))
	{
		features |= CpuFeature::ArmSve2;
	}
#endif // PF_ARM_SVE2_INSTRUCTIONS_AVAILABLE
#elif defined(__linux__) && (defined(__aarch64__) || defined(__arm__))
	const unsigned long hwcaps = getauxval(AT_HWCAP);
#ifdef HWCAP_ASIMD
	if (hwcaps & HWCAP_ASIMD) features |= CpuFeature::ArmNeon;
#endif // HWCAP_ASIMD
#ifdef HWCAP_SVE
	if (hwcaps & HWCAP_SVE) features |= CpuFeature::ArmSve;
#endif // HWCAP_SVE
#ifdef AT_HWCAP2
	const unsigned long hwcaps2 = getauxval(AT_HWCAP2);
#ifdef HWCAP2_SVE2
	if (hwcaps2 & HWCAP2_SVE2) features |= CpuFeature::ArmSve2;
#endif // HWCAP2_SVE2
#endif // AT_HWCAP2
#endif // defined(_M_IX86) || defined(_M_X64) || defined(__x86_64__) || defined(__i386__)

	return features;
}

#pragma endregion // 11. Private Methods