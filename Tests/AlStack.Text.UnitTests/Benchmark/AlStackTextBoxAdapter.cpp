#include "pch.h"

// 1. Related Header
#include "Benchmark/AlStackTextBoxAdapter.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes
#include "Benchmark/BenchmarkSettings.h"

using namespace AlStack::Text::UnitTests::Benchmark;
using namespace AlStack::Text::UnitTests::Benchmark::Settings;
using namespace Platform;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

AlStackTextBoxAdapter::AlStackTextBoxAdapter(AlStack::UI::Xaml::Controls::TextBox^ textBox)
	: _textBox(textBox)
{
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

BenchmarkControl AlStackTextBoxAdapter::Id() const
{
	return BenchmarkControl::AlStack;
}

Windows::UI::Xaml::Controls::Control^ AlStackTextBoxAdapter::Element() const
{
	return _textBox;
}

int AlStackTextBoxAdapter::EditRepeats() const
{
	return AlStackEditRepeats;
}

void AlStackTextBoxAdapter::SetText(String^ text)
{
	_textBox->Text = text;
}

void AlStackTextBoxAdapter::Select(int start, int end)
{
	_textBox->SetSelectionRange(start, end);
}

void AlStackTextBoxAdapter::Replace(int start, int end, String^ text)
{
	Select(start, end);
	_textBox->InsertTextAtSelection(text);
}

#pragma endregion // 6. Public Methods