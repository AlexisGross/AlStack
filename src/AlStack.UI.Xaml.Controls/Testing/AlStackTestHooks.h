#pragma once

// 1. Standard Library Includes
#include <vector>

// 2. Platform Includes

// 3. Project Includes
#include "Primitives/TextEditorController.h"
#include "Primitives/TsfManager.h"
#include "TextBox/TextBox.h"

// 4. Forward Declarations
#ifdef TESTING

namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				namespace Testing
				{
					/// <summary>
					/// Bridge class to expose internal state for Unit Tests.
					/// Only compiled in UnitTestDebug and UnitTestRelease profiles.
					/// </summary>
					[Windows::Foundation::Metadata::WebHostHidden]
					public ref class AlStackTestHooks sealed
					{
						// ==========================================
						// 6. Public Methods
						// ==========================================
#pragma region 6. Public Methods
					public:

						/// <summary>Extracts the internal TextEditorController from the public TextBox.</summary>
						/// <param name="textBox">The TextBox instance.</param>
						/// <returns>The internal controller.</returns>
						static AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ GetController(AlStack::UI::Xaml::Controls::TextBox^ textBox);

						/// <summary>Invokes GetPointerHitInfo directly for math validation. Returns X as Line, Y as Character.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <param name="hitPoint">The pointer hit point.</param>
						/// <returns>A Point where X is the line index and Y is the character index.</returns>
						static Windows::Foundation::Point InvokePointerHitInfo(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller, Windows::Foundation::Point hitPoint);

#pragma endregion // 6. Public Methods

						// ==========================================
						// 10. Internal Methods
						// ==========================================
#pragma region 10. Internal Methods
					internal:

						/// <summary>Returns the current amount of cached CanvasTextLayouts.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <returns>The number of cached layouts.</returns>
						static size_t GetCachedLayoutCount(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller);

						/// <summary>Extracts the TsfManager pointer.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <returns>The TSF manager.</returns>
						static AlStack::UI::Xaml::Controls::Primitives::TsfManager^ GetTsfManager(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller);

#pragma endregion // 10. Internal Methods
					};
				}
			}
		}
	}
}

#endif // TESTING