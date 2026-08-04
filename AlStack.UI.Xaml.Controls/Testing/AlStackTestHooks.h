#pragma once

#ifdef ALSTACK_TESTING

// 1. Standard Library Includes
#include <vector>

// 2. Project Includes
#include "Document/LineOffsetIndexer.h"
#include "Document/TextModel.h"
#include "Primitives/TextEditorController.h"
#include "Primitives/TsfManager.h"
#include "TextBox/TextBox.h"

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
					public:
						// ==========================================
						// 1. Public Methods
						// ==========================================

						/// <summary>Extracts the internal TextEditorController from the public TextBox.</summary>
						/// <param name="textBox">The TextBox instance.</param>
						/// <returns>The internal controller.</returns>
						static AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ GetController(AlStack::UI::Xaml::Controls::TextBox^ textBox);

						/// <summary>Invokes GetPointerHitInfo directly for math validation. Returns X as Line, Y as Character.</summary>
						static Windows::Foundation::Point InvokePointerHitInfo(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller, Windows::Foundation::Point hitPoint);

					internal:
						// ==========================================
						// 2. Internal Methods
						// ==========================================

						/// <summary>Extracts the native C++ TextModel pointer.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <returns>The native text model.</returns>
						static AlStack::Engine::Document::TextModel* GetTextModel(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller);
						
						/// <summary>Extracts the native C++ EditorState pointer.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <returns>The native editor state.</returns>
						static AlStack::Engine::Document::EditorState* GetEditorState(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller);
						
						/// <summary>Extracts the native C++ LineOffsetIndexer pointer.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <returns>The line offset indexer.</returns>
						static AlStack::Engine::Document::LineOffsetIndexer* GetLineOffsetIndexer(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller);

						/// <summary>Returns the current amount of cached CanvasTextLayouts.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <returns>The number of cached layouts.</returns>
						static size_t GetCachedLayoutCount(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller);
						
						/// <summary>Extracts the TsfManager pointer.</summary>
						/// <param name="controller">The text editor controller.</param>
						/// <returns>The TSF manager.</returns>
						static AlStack::UI::Xaml::Controls::Primitives::TsfManager^ GetTsfManager(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller);
					};
				}
			}
		}
	}
}

#endif // ALSTACK_TESTING