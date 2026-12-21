#pragma once

// 1. Standard Library Includes
#include <cstdint>
#include <string>

// 2. Platform Includes

// 3. Project Includes
#include "Cpu/CpuFeatures.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{
			/// <summary>
			/// Interrogates the physical host processor at runtime and acts as the authoritative source
			/// of truth for processor instruction set extensions, physical topology, and vendor metadata.
			/// </summary>
			class CpuInformation final
			{
				// ==========================================
				// 4. Lifecycle
				// ==========================================
#pragma region 4. Lifecycle
			public:

				CpuInformation() = delete;

#pragma endregion // 4. Lifecycle

				// ==========================================
				// 6. Public Methods
				// ==========================================
#pragma region 6. Public Methods
			public:

				/// <summary>
				/// Obtains the bitmask union of all hardware instruction set extensions supported by the current CPU.
				/// Results are evaluated once upon first invocation and cached immutably for the lifetime of the process.
				/// </summary>
				/// <returns>A CpuFeature bitmask identifying detected processor capabilities.</returns>
				[[nodiscard]] static CpuFeature GetFeatures();

				/// <summary>
				/// Determines whether all instruction set extensions specified in the required mask are physically supported
				/// by the host CPU and enabled by the underlying operating system kernel.
				/// </summary>
				/// <param name="required">The mandatory processor features to validate.</param>
				/// <returns>True if all requested features are available and enabled; otherwise, false.</returns>
				[[nodiscard]] static bool IsSupported(CpuFeature required);

				/// <summary>
				/// Retrieves the total count of logical processor execution contexts visible to the current process.
				/// </summary>
				/// <returns>The number of active logical processors.</returns>
				[[nodiscard]] static uint32_t GetLogicalProcessorCount();

				/// <summary>
				/// Retrieves the total count of physical processor execution cores by collapsing Simultaneous Multithreading (SMT) units.
				/// </summary>
				/// <returns>The number of physical CPU cores, or the logical processor count if physical topology cannot be determined.</returns>
				[[nodiscard]] static uint32_t GetPhysicalCoreCount();

				/// <summary>
				/// Retrieves the comprehensive processor brand and model identification string as reported by CPUID.
				/// </summary>
				/// <returns>A formatted ASCII string containing CPU vendor and brand name information.</returns>
				[[nodiscard]] static std::string GetVendorAndBrand();

#pragma endregion // 6. Public Methods

				// ==========================================
				// 11. Private Methods
				// ==========================================
#pragma region 11. Private Methods
			private:

				/// <summary>
				/// Executes low-level CPUID leaf interrogation and operating system register validation probes
				/// to build the initial feature mask.
				/// </summary>
				/// <returns>The raw CpuFeature mask determined during hardware probing.</returns>
				[[nodiscard]] static CpuFeature DetectFeatures();

#pragma endregion // 11. Private Methods
			};
		}
	}
}