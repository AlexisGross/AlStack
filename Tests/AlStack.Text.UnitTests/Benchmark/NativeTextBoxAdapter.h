#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Benchmark/ITextBoxAdapter.h"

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
				/// Lets the benchmark use the UWP text box (<c>Windows::UI::Xaml::Controls::TextBox</c>).
				/// </summary>
				/// <remarks>Every member must be called on the UI thread.</remarks>
				class NativeTextBoxAdapter final : public ITextBoxAdapter
				{
					// ==========================================
					// 3. Fields
					// ==========================================
#pragma region 3. Fields
				private:
					/// <summary>
					/// The control every operation is forwarded to. Never null.
					/// </summary>
					Windows::UI::Xaml::Controls::TextBox^ _textBox;

#pragma endregion // 3. Fields

					// ==========================================
					// 4. Lifecycle
					// ==========================================
#pragma region 4. Lifecycle
				public:
					/// <summary>
					/// Creates an adapter for a control of the page.
					/// </summary>
					/// <param name="textBox">The UWP text box to test. Must not be null.</param>
					explicit NativeTextBoxAdapter(Windows::UI::Xaml::Controls::TextBox^ textBox);

#pragma endregion // 4. Lifecycle

					// ==========================================
					// 6. Public Methods
					// ==========================================
#pragma region 6. Public Methods
				public:
					/// <summary>
					/// Identifies which of the compared controls this adapter handles.
					/// </summary>
					/// <returns>Always <c>BenchmarkControl::Native</c>.</returns>
					BenchmarkControl Id() const override;

					/// <summary>
					/// Returns the adapted control, to give it the focus, update its layout or look for its ScrollViewer.
					/// </summary>
					/// <returns>The control. Never null.</returns>
					Windows::UI::Xaml::Controls::Control^ Element() const override;

					/// <summary>
					/// Returns how many times the edit test repeats each kind of edit on this control.
					/// </summary>
					/// <returns><c>Settings::NativeEditRepeats</c>.</returns>
					int EditRepeats() const override;

					/// <summary>
					/// Replaces the whole text of the control through its <c>Text</c> property. The call blocks the UI thread until the control accepts the text.
					/// </summary>
					/// <param name="text">The new text. Empty to clear the control.</param>
					void SetText(Platform::String^ text) override;

					/// <summary>
					/// Selects a range of the text with <c>TextBox::Select</c>, which takes a start and a length.
					/// </summary>
					/// <param name="start">Offset, in UTF-16 code units, of the first selected character.</param>
					/// <param name="end">Offset, in UTF-16 code units, after the last selected character. Equal to <paramref name="start"/> to only move the caret.</param>
					void Select(int start, int end) override;

					/// <summary>
					/// Selects a range and replaces it through its <c>SelectedText</c> property, as typing over a selection does.
					/// </summary>
					/// <param name="start">Offset, in UTF-16 code units, of the first character to replace.</param>
					/// <param name="end">Offset, in UTF-16 code units, after the last character to replace. Equal to <paramref name="start"/> to insert without replacing.</param>
					/// <param name="text">The text to write. Empty to delete the range.</param>
					void Replace(int start, int end, Platform::String^ text) override;

#pragma endregion // 6. Public Methods
				};
			}
		}
	}
}