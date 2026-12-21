#include "pch.h"

#ifdef TESTING

// 1. Related Header
#include "Testing/AlStackTestHooks.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::UI::Xaml::Controls;
using namespace AlStack::UI::Xaml::Controls::Testing;
using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace Platform;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

TextEditorController^ AlStackTestHooks::GetController(TextBox^ textBox)
{
	// Ensure the provided TextBox is not null before extracting its internal state.
	if (textBox == nullptr) throw ref new InvalidArgumentException();
	return textBox->_controller;
}

Windows::Foundation::Point AlStackTestHooks::InvokePointerHitInfo(TextEditorController^ controller, Windows::Foundation::Point hitPoint)
{
	if (controller == nullptr) throw ref new InvalidArgumentException();
	uint32_t lineIndex = 0;
	uint32_t characterIndex = 0;
	controller->GetPointerHitInfo(hitPoint, lineIndex, characterIndex);
	return Windows::Foundation::Point(static_cast<float>(lineIndex), static_cast<float>(characterIndex));
}

#pragma endregion // 6. Public Methods

// ==========================================
// 10. Internal Methods
// ==========================================
#pragma region 10. Internal Methods

size_t AlStackTestHooks::GetCachedLayoutCount(TextEditorController^ controller)
{
	if (controller == nullptr) throw ref new InvalidArgumentException();
	return controller->_layoutList.size();
}

TsfManager^ AlStackTestHooks::GetTsfManager(TextEditorController^ controller)
{
	if (controller == nullptr) throw ref new InvalidArgumentException();
	return controller->_tsfManager;
}

#pragma endregion // 10. Internal Methods

#endif // TESTING