#include "pch.h"

// 1. Related Header
#include "Cpu/CpuInformation.h"
#include "CpuInformation.h"

// 2. Standard Library Includes
#include <string>
#include <string_view>

// 3. Platform Includes

// 4. Project Includes
#include "Cpu/CpuFeatures.h"

using namespace AlStack::System;
using namespace Platform;
using namespace std;

namespace
{
	/// <summary>Widens an ASCII string to a WinRT string.</summary>
	/// <param name="asciiText">The ASCII text (for example, a CPU brand string).</param>
	/// <returns>The equivalent WinRT string.</returns>
	String^ ToPlatformString(string_view asciiText)
	{
		if (asciiText.empty()) return ref new String();
		wstring wideText(asciiText.begin(), asciiText.end());
		return ref new String(wideText.c_str(), static_cast<unsigned int>(wideText.size()));
	}

	/// <summary>Translates a WinRT CPU feature mask to the native engine's 64-bit mask, bit by bit.</summary>
	/// <param name="feature">The WinRT feature flags.</param>
	/// <returns>The equivalent native feature flags.</returns>
	::Native::CpuFeature ToNativeCpuFeature(CpuFeature feature)
	{
		const uint32 winrtFeatureMask = static_cast<uint32>(feature);
		uint64_t nativeMask = 0;
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Sse2)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Sse2);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Sse3)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Sse3);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Ssse3)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Ssse3);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Sse41)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Sse41);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Sse42)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Sse42);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Avx)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Avx);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Avx2)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Avx2);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Avx512F)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Avx512F);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Bmi1)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Bmi1);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::X86Bmi2)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::X86Bmi2);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::ArmNeon)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::ArmNeon);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::ArmSve)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::ArmSve);
		if (winrtFeatureMask & static_cast<uint32>(CpuFeature::ArmSve2)) nativeMask |= static_cast<uint64_t>(::Native::CpuFeature::ArmSve2);
		return static_cast<::Native::CpuFeature>(nativeMask);
	}
}

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

CpuFeature CpuInformation::GetFeatures()
{
	const uint64_t nativeMask = static_cast<uint64_t>(::Native::CpuInformation::GetFeatures());
	uint32 winrtFeatureMask = 0;
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Sse2)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Sse2);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Sse3)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Sse3);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Ssse3)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Ssse3);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Sse41)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Sse41);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Sse42)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Sse42);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Avx)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Avx);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Avx2)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Avx2);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Avx512F)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Avx512F);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Bmi1)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Bmi1);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::X86Bmi2)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::X86Bmi2);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::ArmNeon)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::ArmNeon);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::ArmSve)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::ArmSve);
	if (nativeMask & static_cast<uint64_t>(::Native::CpuFeature::ArmSve2)) winrtFeatureMask |= static_cast<uint32>(CpuFeature::ArmSve2);
	return static_cast<CpuFeature>(winrtFeatureMask);
}

bool CpuInformation::IsSupported(CpuFeature feature)
{
	return ::Native::CpuInformation::IsSupported(ToNativeCpuFeature(feature));
}

uint32 CpuInformation::GetLogicalProcessorCount()
{
	return ::Native::CpuInformation::GetLogicalProcessorCount();
}

uint32 CpuInformation::GetPhysicalCoreCount()
{
	return ::Native::CpuInformation::GetPhysicalCoreCount();
}

String^ CpuInformation::GetVendorAndBrand()
{
	return ToPlatformString(::Native::CpuInformation::GetVendorAndBrand());
}

#pragma endregion // 6. Public Methods