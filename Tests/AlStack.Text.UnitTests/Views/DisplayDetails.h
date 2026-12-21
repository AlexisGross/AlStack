#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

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
				/// Name, resolution and refresh rate of a screen.
				/// </summary>
				struct DisplayDetails
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				public:
					/// <summary>
					/// Number Windows gives to the screen, the one in its device name (for example 2 for "\\.\DISPLAY2").
					/// It can differ from the number in the display settings. 0 when the screen was not found.
					/// </summary>
					int number = 0;

					/// <summary>
					/// Horizontal resolution, in physical pixels.
					/// </summary>
					int width = 0;

					/// <summary>
					/// Vertical resolution, in physical pixels.
					/// </summary>
					int height = 0;

					/// <summary>
					/// Measured refresh rate, in hertz, rounded to an integer. 0 when it could not be measured.
					/// </summary>
					int refreshRate = 0;

#pragma endregion // 3. Fields
				};
			}
		}
	}
}