#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "CpuFeature.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		/// <summary>
		/// Provides runtime CPU capability detection and topology queries for UWP consumers.
		/// </summary>
		public ref class CpuInformation sealed
		{
			// ==========================================
			// 4. Lifecycle
			// ==========================================
#pragma region 4. Lifecycle
		private:

			/// <summary>
			/// Private default constructor. The type exposes only static operations.
			/// </summary>
			CpuInformation();

#pragma endregion // 4. Lifecycle

			// ==========================================
			// 6. Public Methods
			// ==========================================
#pragma region 6. Public Methods
		public:

			/// <summary>Gets the bitmask of supported CPU instruction set features.</summary>
			static CpuFeature GetFeatures();

			/// <summary>Determines whether all specified CPU features are supported.</summary>
			static bool IsSupported(CpuFeature feature);

			/// <summary>Gets the number of logical processors.</summary>
			static uint32 GetLogicalProcessorCount();

			/// <summary>Gets the number of physical processor cores.</summary>
			static uint32 GetPhysicalCoreCount();

			/// <summary>Gets the CPU vendor and brand identifier string.</summary>
			static Platform::String^ GetVendorAndBrand();

#pragma endregion // 6. Public Methods
		};
	}
}