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
			/// Specifies concurrency and thread allocation policies applied during dispatch of compute workloads.
			/// </summary>
			enum class ThreadingModel : uint32_t
			{
				/// <summary>Automatically determines thread concurrency based on physical CPU core count and workload size.</summary>
				Auto = 0,

				/// <summary>Enforces synchronous single-threaded execution on the calling thread without thread pool delegation.</summary>
				SingleThreaded = 1,

				/// <summary>Distributes execution across all available logical processors visible to the process.</summary>
				AllThreads = 2,

				/// <summary>Deploys execution across a custom developer-specified thread count specified in ExecutionConfig.</summary>
				CustomThreadCount = 3
			};

		}
	}
}