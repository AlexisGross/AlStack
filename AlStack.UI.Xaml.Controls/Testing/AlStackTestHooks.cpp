#include "pch.h"

#ifdef ALSTACK_TESTING

// 1. Project Includes
#include "Testing/AlStackTestHooks.h"

using namespace AlStack::UI::Xaml::Controls;
using namespace AlStack::UI::Xaml::Controls::Primitives;
using namespace AlStack::Engine::Document;
using namespace AlStack::Engine::Document;
using namespace Platform;

namespace AlStack
{
    namespace UI
    {
        namespace Xaml
        {
            namespace Controls
            {
                namespace Testing
                {
// ==========================================
// 1. Public Methods
// ==========================================
#pragma region 1. Public Methods

                    TextEditorController^ AlStackTestHooks::GetController(TextBox^ textBox)
                    {
                        // Ensure the provided TextBox is not null before extracting its internal state.
                        if (textBox == nullptr) throw ref new InvalidArgumentException();
                        return textBox->_controller;
                    }

                    Windows::Foundation::Point AlStackTestHooks::InvokePointerHitInfo(TextEditorController^ controller, Windows::Foundation::Point hitPoint)
                    {
                        if (controller == nullptr) throw ref new InvalidArgumentException();
                        size_t line = 0;
                        size_t ch = 0;
                        controller->GetPointerHitInfo(hitPoint, line, ch);
                        return Windows::Foundation::Point(static_cast<float>(line), static_cast<float>(ch));
                    }

#pragma endregion

// ==========================================
// 2. Internal Methods
// ==========================================
#pragma region 2. Internal Methods

                    TextModel* AlStackTestHooks::GetTextModel(TextEditorController^ controller)
                    {
                        if (controller == nullptr) throw ref new InvalidArgumentException();
                        return controller->_textModel.get();
                    }

                    EditorState* AlStackTestHooks::GetEditorState(TextEditorController^ controller)
                    {
                        if (controller == nullptr) throw ref new InvalidArgumentException();
                        return controller->_editorState.get();
                    }

                    AlStack::Engine::Document::LineOffsetIndexer* AlStackTestHooks::GetLineOffsetIndexer(AlStack::UI::Xaml::Controls::Primitives::TextEditorController^ controller)
                    {
                        if (controller == nullptr) throw ref new InvalidArgumentException();
                        return controller->_offsetIndexer.get();
                    }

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

#pragma endregion
                }
            }
        }
    }
}

#endif // ALSTACK_TESTING