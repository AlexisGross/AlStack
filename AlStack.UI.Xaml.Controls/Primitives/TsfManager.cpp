#include "pch.h"
// 1. Standard Library Includes
#include <algorithm>

// 2. Project Includes
#include "TsfManager.h"

using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace Platform;
using namespace Windows::Foundation;
using namespace Windows::UI::Text::Core;

// ==========================================
// 1. Lifecycle
// ==========================================
#pragma region 1. Lifecycle

TsfManager::TsfManager(ITsfTextProvider^ textProvider) : _providerRef(textProvider)
{
    // Retrieve the OS-level text services manager and establish an edit context for this view.
    CoreTextServicesManager^ manager = CoreTextServicesManager::GetForCurrentView();
    _editContext = manager->CreateEditContext();
    _editContext->InputScope = CoreTextInputScope::Text;
    
    // Bind the critical TSF callbacks.
    _textRequestedToken = _editContext->TextRequested += ref new TypedEventHandler<CoreTextEditContext^, CoreTextTextRequestedEventArgs^>(this, &TsfManager::OnTextRequested);
    _selectionRequestedToken = _editContext->SelectionRequested += ref new TypedEventHandler<CoreTextEditContext^, CoreTextSelectionRequestedEventArgs^>(this, &TsfManager::OnSelectionRequested);
    _textUpdatingToken = _editContext->TextUpdating += ref new TypedEventHandler<CoreTextEditContext^, CoreTextTextUpdatingEventArgs^>(this, &TsfManager::OnTextUpdating);
    _selectionUpdatingToken = _editContext->SelectionUpdating += ref new TypedEventHandler<CoreTextEditContext^, CoreTextSelectionUpdatingEventArgs^>(this, &TsfManager::OnSelectionUpdating);
    _layoutRequestedToken = _editContext->LayoutRequested += ref new TypedEventHandler<CoreTextEditContext^, CoreTextLayoutRequestedEventArgs^>(this, &TsfManager::OnLayoutRequested);
}

TsfManager::~TsfManager()
{
}

void TsfManager::Teardown()
{
    // Unhook all events to ensure the COM reference counts reach zero and prevent severe memory leaks.
    _editContext->TextRequested -= _textRequestedToken;
    _editContext->SelectionRequested -= _selectionRequestedToken;
    _editContext->TextUpdating -= _textUpdatingToken;
    _editContext->SelectionUpdating -= _selectionUpdatingToken;
    _editContext->LayoutRequested -= _layoutRequestedToken;
}

#pragma endregion

// ==========================================
// 2. Notification Hooks
// ==========================================
#pragma region 2. Notification Hooks

void TsfManager::NotifyFocusEnter() 
{ 
    _editContext->NotifyFocusEnter(); 
}

void TsfManager::NotifyFocusLeave() 
{ 
    _editContext->NotifyFocusLeave(); 
}

void TsfManager::NotifyTextChanged(int startOffset, int oldLength, int newLength)
{
    CoreTextRange modifiedRange;
    modifiedRange.StartCaretPosition = startOffset;
    modifiedRange.EndCaretPosition = startOffset + oldLength;
    
    ITsfTextProvider^ provider = _providerRef.Resolve<ITsfTextProvider>();
    if (provider == nullptr) return;
    
    int start, end;
    provider->GetSelectionRange(&start, &end);
    
    CoreTextRange newSelection;
    newSelection.StartCaretPosition = start;
    newSelection.EndCaretPosition = end;
    
    _editContext->NotifyTextChanged(modifiedRange, newLength, newSelection);
}

void TsfManager::NotifySelectionChanged()
{
    ITsfTextProvider^ provider = _providerRef.Resolve<ITsfTextProvider>();
    if (provider == nullptr) return;
    
    int start, end;
    provider->GetSelectionRange(&start, &end);
    
    CoreTextRange range;
    range.StartCaretPosition = start;
    range.EndCaretPosition = end;
    
    _editContext->NotifySelectionChanged(range);
}

void TsfManager::NotifyLayoutChanged()
{
    _editContext->NotifyLayoutChanged();
}

#pragma endregion

// ==========================================
// 4. Private Callbacks
// ==========================================
#pragma region 4. Private Callbacks

void TsfManager::OnTextRequested(CoreTextEditContext^ sender, CoreTextTextRequestedEventArgs^ args)
{
    ITsfTextProvider^ provider = _providerRef.Resolve<ITsfTextProvider>();
    if (provider == nullptr) return;
    
    int start = args->Request->Range.StartCaretPosition;
    int end = args->Request->Range.EndCaretPosition;
    int length = end - start;
    
    // Normalize the range if the selection was made right-to-left.
    if (length < 0)
    {
        start = end;
        length = -length;
    }
    
    args->Request->Text = provider->GetTextRange(start, length);
}

void TsfManager::OnSelectionRequested(CoreTextEditContext^ sender, CoreTextSelectionRequestedEventArgs^ args)
{
    ITsfTextProvider^ provider = _providerRef.Resolve<ITsfTextProvider>();
    if (provider == nullptr) return;
    
    int start, end;
    provider->GetSelectionRange(&start, &end);
    
    CoreTextRange range;
    range.StartCaretPosition = start;
    range.EndCaretPosition = end;
    
    args->Request->Selection = range;
}

void TsfManager::OnTextUpdating(CoreTextEditContext^ sender, CoreTextTextUpdatingEventArgs^ args)
{
    ITsfTextProvider^ provider = _providerRef.Resolve<ITsfTextProvider>();
    if (provider == nullptr)
    {
        args->Result = CoreTextTextUpdatingResult::Failed;
        return;
    }
    
    // Process the IME composition or standard text insertion.
    provider->SetSelectionRange(args->Range.StartCaretPosition, args->Range.EndCaretPosition);
    provider->InsertTextAtSelection(args->Text);
    provider->SetSelectionRange(args->NewSelection.StartCaretPosition, args->NewSelection.EndCaretPosition);
    
    args->Result = CoreTextTextUpdatingResult::Succeeded;
}

void TsfManager::OnSelectionUpdating(CoreTextEditContext^ sender, CoreTextSelectionUpdatingEventArgs^ args)
{
    ITsfTextProvider^ provider = _providerRef.Resolve<ITsfTextProvider>();
    if (provider == nullptr)
    {
        args->Result = CoreTextSelectionUpdatingResult::Failed;
        return;
    }
    
    provider->SetSelectionRange(args->Selection.StartCaretPosition, args->Selection.EndCaretPosition);
    args->Result = CoreTextSelectionUpdatingResult::Succeeded;
}

void TsfManager::OnLayoutRequested(CoreTextEditContext^ sender, CoreTextLayoutRequestedEventArgs^ args)
{
    ITsfTextProvider^ provider = _providerRef.Resolve<ITsfTextProvider>();
    if (provider == nullptr) return;
    
    args->Request->LayoutBounds->TextBounds = provider->GetCaretScreenBounds();
}

#pragma endregion