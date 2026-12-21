#include "pch.h"

// 1. Related Header
#include "Collections/ObjectModel/ReadOnlyObservableVectorView.h"

// 2. Standard Library Includes

// 3. Platform Includes

// 4. Project Includes
#include "Localization/LocalizationHelper.h"

using namespace AlStack::Shared;
using namespace AlStack::System::Collections::ObjectModel;
using namespace Platform;
using namespace Windows::Foundation;
using namespace Windows::UI::Xaml::Interop;

// ==========================================
// 4. Lifecycle
// ==========================================
#pragma region 4. Lifecycle

ReadOnlyObservableVectorView::ReadOnlyObservableVectorView(IBindableObservableVector^ innerVector) :
	_innerVector(innerVector),
	_vectorChangedToken{}
{
	if (innerVector == nullptr)
	{
		throw ref new InvalidArgumentException(GetResourceString(L"ErrInnerNull/Text"));
	}

	WeakReference weakSelf(this);
	_vectorChangedToken = _innerVector->VectorChanged += ref new BindableVectorChangedEventHandler(
		[weakSelf](IBindableObservableVector^ sender, Object^ arguments)
		{
			ReadOnlyObservableVectorView^ self = weakSelf.Resolve<ReadOnlyObservableVectorView>();
			if (self != nullptr)
			{
				self->OnInnerVectorChanged(sender, arguments);
			}
		});
}

ReadOnlyObservableVectorView::~ReadOnlyObservableVectorView()
{
	if (_innerVector != nullptr && _vectorChangedToken.Value != 0)
	{
		_innerVector->VectorChanged -= _vectorChangedToken;
		_vectorChangedToken.Value = 0;
	}
}

#pragma endregion // 4. Lifecycle

// ==========================================
// 5. Properties, Dependency Properties, and Events
// ==========================================
#pragma region 5. Properties, Dependency Properties, and Events

unsigned int ReadOnlyObservableVectorView::Size::get()
{
	return _innerVector->Size;
}

#pragma endregion // 5. Properties, Dependency Properties, and Events

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

Object^ ReadOnlyObservableVectorView::GetAt(unsigned int index)
{
	return _innerVector->GetAt(index);
}

IBindableVectorView^ ReadOnlyObservableVectorView::GetView()
{
	return _innerVector->GetView();
}

bool ReadOnlyObservableVectorView::IndexOf(Object^ value, unsigned int* index)
{
	if (index == nullptr)
	{
		throw ref new InvalidArgumentException(GetResourceString(L"ErrIndexOfOutIndexNull/Text"));
	}

	return _innerVector->IndexOf(value, index);
}

IBindableIterator^ ReadOnlyObservableVectorView::First()
{
	return _innerVector->First();
}

void ReadOnlyObservableVectorView::SetAt(unsigned int index, Object^ value)
{
	(void)index;
	(void)value;
	throw ref new AccessDeniedException(GetResourceString(L"ErrSetAtDenied/Text"));
}

void ReadOnlyObservableVectorView::InsertAt(unsigned int index, Object^ value)
{
	(void)index;
	(void)value;
	throw ref new AccessDeniedException(GetResourceString(L"ErrInsertAtDenied/Text"));
}

void ReadOnlyObservableVectorView::RemoveAt(unsigned int index)
{
	(void)index;
	throw ref new AccessDeniedException(GetResourceString(L"ErrRemoveAtDenied/Text"));
}

void ReadOnlyObservableVectorView::Append(Object^ value)
{
	(void)value;
	throw ref new AccessDeniedException(GetResourceString(L"ErrAppendDenied/Text"));
}

void ReadOnlyObservableVectorView::RemoveAtEnd()
{
	throw ref new AccessDeniedException(GetResourceString(L"ErrRemoveAtEndDenied/Text"));
}

void ReadOnlyObservableVectorView::Clear()
{
	throw ref new AccessDeniedException(GetResourceString(L"ErrClearDenied/Text"));
}

#pragma endregion // 6. Public Methods

// ==========================================
// 11. Private Methods
// ==========================================
#pragma region 11. Private Methods

void ReadOnlyObservableVectorView::OnInnerVectorChanged(IBindableObservableVector^ sender, Object^ arguments)
{
	(void)sender;
	VectorChanged(this, arguments);
}

String^ ReadOnlyObservableVectorView::GetResourceString(const wchar_t* resourceKey)
{
	return ::Internal::LocalizationHelper::GetString(L"AlStack.System/Resources", resourceKey);
}

#pragma endregion // 11. Private Methods