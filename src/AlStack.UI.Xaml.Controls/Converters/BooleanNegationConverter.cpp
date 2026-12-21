#include "pch.h"

// 1. Related Header
#include "Converters/BooleanNegationConverter.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::UI::Xaml::Controls::Converters;
using namespace Platform;
using namespace Windows::UI::Xaml::Interop;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

BooleanNegationConverter::BooleanNegationConverter()
{

}

#pragma endregion // 4. Lifecycle

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

Object^ BooleanNegationConverter::Convert(Object^ value, TypeName targetType, Object^ parameter, String^ language)
{
	IBox<bool>^ boxedBool = dynamic_cast<IBox<bool>^>(value);
	return (boxedBool != nullptr) ? !boxedBool->Value : false;
}

Object^ BooleanNegationConverter::ConvertBack(Object^ value, TypeName targetType, Object^ parameter, String^ language)
{
	IBox<bool>^ boxedBool = dynamic_cast<IBox<bool>^>(value);
	return (boxedBool != nullptr) ? !boxedBool->Value : false;
}

#pragma endregion // 6. Public Methods