#pragma once

// 1. Standard Library Includes
#include <cstdint>

// 2. Platform Includes

// 3. Project Includes
#include "Dispatch/ComputeBackend.h"
#include "Dispatch/ThreadingModel.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace System
	{
		namespace Native
		{

			/// <summary>
			/// Defines the canonical execution configuration and dispatch options passed to compute engines,
			/// controlling backend selection, threading concurrency, and thread count override.
			/// </summary>
			struct ExecutionConfig
			{
				/// <summary>Target hardware compute backend requested for execution.</summary>
				ComputeBackend Backend = ComputeBackend::AutoSelect;

				/// <summary>Threading concurrency policy guiding thread pool allocation.</summary>
				ThreadingModel Threading = ThreadingModel::Auto;

				/// <summary>Explicit thread count requested when Threading is configured as CustomThreadCount; otherwise ignored.</summary>
				uint32_t ThreadCount = 0;

			};

		}
	}
}