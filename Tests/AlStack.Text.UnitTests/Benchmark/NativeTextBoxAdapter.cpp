#include "pch.h"

// 1. Related Header
#include "Benchmark/NativeTextBoxAdapter.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkSettings.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace Platform;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

NativeTextBoxAdapter::NativeTextBoxAdapter(Windows::UI::Xaml::Controls::TextBox^ textBox)
	: _textBox(textBox)
{
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

BenchmarkControl NativeTextBoxAdapter::Id() const
{
	return BenchmarkControl::Native;
}

Windows::UI::Xaml::Controls::Control^ NativeTextBoxAdapter::Element() const
{
	return _textBox;
}

int NativeTextBoxAdapter::EditRepeats() const
{
	return Settings::NativeEditRepeats;
}

void NativeTextBoxAdapter::SetText(String^ text)
{
	_textBox->Text = text;
}

void NativeTextBoxAdapter::Select(int start, int end)
{
	_textBox->Select(start, end - start);
}

void NativeTextBoxAdapter::Replace(int start, int end, String^ text)
{
	Select(start, end);
	_textBox->SelectedText = text;
}

#pragma endregion // 6. Public Methods