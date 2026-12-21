#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/BenchmarkControl.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		namespace UnitTests
		{
			namespace Benchmark
			{
				/// <summary>
				/// Common interface of the operations the benchmark runs on a text box. It lets the steps test both controls with the same code, although their APIs differ.
				/// </summary>
				/// <remarks>Every member must be called on the UI thread.</remarks>
				class ITextBoxAdapter
				{
					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Destroys the adapter. The control stays in the page.
					/// </summary>
					virtual ~ITextBoxAdapter() = default;

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Identifies which of the compared controls this adapter handles.
					/// </summary>
					/// <returns>The identifier of the control.</returns>
					virtual BenchmarkControl Id() const = 0;

					/// <summary>
					/// Returns the adapted control, to give it the focus, update its layout or look for its ScrollViewer.
					/// </summary>
					/// <returns>The control. Never null.</returns>
					virtual Windows::UI::Xaml::Controls::Control^ Element() const = 0;

					/// <summary>
					/// Returns how many times the edit test repeats each kind of edit on this control.
					/// </summary>
					/// <returns>The number of repetitions. Always even, so the document ends as it started.</returns>
					virtual int EditRepeats() const = 0;

					/// <summary>
					/// Replaces the whole text of the control. The call blocks the UI thread until the control accepts the text.
					/// </summary>
					/// <param name="text">The new text. Empty to clear the control.</param>
					virtual void SetText(Platform::String^ text) = 0;

					/// <summary>
					/// Selects a range of the text.
					/// </summary>
					/// <param name="start">Offset, in UTF-16 code units, of the first selected character.</param>
					/// <param name="end">Offset, in UTF-16 code units, after the last selected character. Equal to <paramref name="start"/> to only move the caret.</param>
					virtual void Select(int start, int end) = 0;

					/// <summary>
					/// Selects a range and replaces it, as typing over a selection does.
					/// </summary>
					/// <param name="start">Offset, in UTF-16 code units, of the first character to replace.</param>
					/// <param name="end">Offset, in UTF-16 code units, after the last character to replace. Equal to <paramref name="start"/> to insert without replacing.</param>
					/// <param name="text">The text to write. Empty to delete the range.</param>
					virtual void Replace(int start, int end, Platform::String^ text) = 0;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}