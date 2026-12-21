#include "pch.h"

// 1. Related Header
#include "Converters/BooleanToVisibilityConverter.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::UI::Xaml::Controls::Converters;
using namespace Platform;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Interop;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

BooleanToVisibilityConverter::BooleanToVisibilityConverter() :
	_isInverted(false)
{

}

#pragma endregion // 4. Lifecycle

// ==========================================
// 5. Properties, Dependency Properties, and Events
// ==========================================
#pragma region 5. Properties, Dependency Properties, and Events

bool BooleanToVisibilityConverter::IsInverted::get()
{
	return _isInverted;
}

void BooleanToVisibilityConverter::IsInverted::set(bool value)
{
	_isInverted = value;
}

#pragma endregion // 5. Properties, Dependency Properties, and Events

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

Object^ BooleanToVisibilityConverter::Convert(Object^ value, TypeName targetType, Object^ parameter, String^ language)
{
	IBox<bool>^ boxedBool = dynamic_cast<IBox<bool>^>(value);
	bool isVisible = (boxedBool != nullptr) ? boxedBool->Value : false;
	if (_isInverted)
	{
		isVisible = !isVisible;
	}

	return isVisible ? Visibility::Visible : Visibility::Collapsed;
}

Object^ BooleanToVisibilityConverter::ConvertBack(Object^ value, TypeName targetType, Object^ parameter, String^ language)
{
	IBox<Visibility>^ boxedVisibility = dynamic_cast<IBox<Visibility>^>(value);
	bool isVisible = (boxedVisibility != nullptr) && (boxedVisibility->Value == Visibility::Visible);
	if (_isInverted)
	{
		isVisible = !isVisible;
	}

	return isVisible;
}

#pragma endregion // 6. Public Methods