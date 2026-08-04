#include "pch.h"

// 1. Standard Library Includes
#include <string>

// 2. Project Includes
#include "MainPage.xaml.h"

using namespace AlStack_UnitTests;

using namespace Platform;
using namespace std;
using namespace Windows::Foundation;
using namespace Windows::Foundation::Collections;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Controls::Primitives;
using namespace Windows::UI::Xaml::Data;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI::Xaml::Navigation;

// ==========================================
// 1. Initialization
// ==========================================
#pragma region 1. Initialization

MainPage::MainPage()
{
    InitializeComponent();
}

#pragma endregion

// ==========================================
// 2. Event Handlers
// ==========================================
#pragma region 2. Event Handlers

void MainPage::Page_Loaded(Object^ sender, RoutedEventArgs^ e)
{
#ifndef ALSTACK_TESTING
    // Generate a massive payload of text to benchmark rendering latency and virtualization performance.
    constexpr int TotalLines = 100000;
    constexpr int NativeLines = 12500;

    wstring customText;
    for (int index = 1; index <= TotalLines; ++index)
    {
        customText += L"█ [Benchmark] 👨‍💻👍🏽(مرحبا)🛠📦🛡 日本語 💻⚙⚡👨‍👩‍👧‍👦🔌📡 | Line #" + to_wstring(index) + L"\n";
        if (index == NativeLines)
        {
            NativeTextBox->Text = ref new String(customText.c_str());
        }
    }
    CustomTextBox->Text = ref new String(customText.c_str());
#endif // !ALSTACK_TESTING
}

#pragma endregion