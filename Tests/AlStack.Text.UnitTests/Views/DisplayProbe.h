#pragma once

// 1. Standard Library Includes

// 2. Platform Includes
#include <ppltasks.h>

// 3. Project Includes
#include "Views/DisplayDetails.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Views
			{
				/// <summary>
				/// Finds out on which screen a point is and measures its refresh rate with DXGI. UWP only reports the resolution.
				/// </summary>
				class DisplayProbe final
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Static class: cannot be instantiated.
					/// </summary>
					DisplayProbe() = delete;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Describes the screen that contains a point. The refresh rate is measured by timing vertical blanks on a background thread, so a busy UI thread does not affect it.
					/// </summary>
					/// <param name="x">Horizontal position, in physical pixels of the virtual desktop.</param>
					/// <param name="y">Vertical position, in physical pixels of the virtual desktop.</param>
					/// <returns>A task with the description of the screen, whose number is 0 when no screen contains the point.</returns>
					/// <remarks>Takes about one second on a 60 Hz screen.</remarks>
					static concurrency::task<DisplayDetails> DescribeAsync(long x, long y);

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}