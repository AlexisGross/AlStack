#include "pch.h"

// 1. Related Header
#include "Converters/BooleanToNullableBooleanConverter.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::UI::Xaml::Controls::Converters;
using namespace Platform;
using namespace Windows::Foundation;
using namespace Windows::UI::Xaml::Interop;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

BooleanToNullableBooleanConverter::BooleanToNullableBooleanConverter()
{

}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

Object^ BooleanToNullableBooleanConverter::Convert(Object^ value, TypeName targetType, Object^ parameter, String^ language)
{
	IBox<bool>^ box = dynamic_cast<IBox<bool>^>(value);
	return box != nullptr ? box : PropertyValue::CreateBoolean(false);
}

Object^ BooleanToNullableBooleanConverter::ConvertBack(Object^ value, TypeName targetType, Object^ parameter, String^ language)
{
	IBox<bool>^ box = dynamic_cast<IBox<bool>^>(value);
	return PropertyValue::CreateBoolean(box != nullptr ? box->Value : false);
}

#pragma endregion // 6. Public Methods