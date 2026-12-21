#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Events/TextChangedEventArgs.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				namespace Events
				{
					/// <summary>
					/// Defines the contract for the method that processes the TextChanged routed event across all AlStack text controls.
					/// Utilizes an untyped Platform::Object^ sender to guarantee seamless interface reusability across TextBox, TextBlock, CodeEditBox, and future virtualized controls.
					/// </summary>
					/// <param name="sender">The control instance where the event handler is attached.</param>
					/// <param name="arguments">The routed event data payload.</param>
					public delegate void TextChangedEventHandler(Platform::Object^ sender, TextChangedEventArgs^ arguments);
				}
			}
		}
	}
}