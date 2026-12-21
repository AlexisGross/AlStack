#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes
#include "Converters/ConverterResources.g.h"

// 4. Forward Declarations

namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				namespace Converters
				{
					/// <summary>
					/// Provides a reusable <see cref="Windows::UI::Xaml::ResourceDictionary"/> containing standard value converter instances for XAML bindings.
					/// </summary>
					[Windows::Foundation::Metadata::WebHostHidden]
					public ref class ConverterResources sealed
					{
						// ==========================================
						// 4. Lifecycle
						// ==========================================
#pragma region 4. Lifecycle
					public:
						/// <summary>
						/// Initializes a new instance of the <see cref="ConverterResources"/> class and loads its XAML resource definitions.
						/// </summary>
						ConverterResources();

						/// <summary>
						/// Finalizes the <see cref="ConverterResources"/> resource dictionary.
						/// </summary>
						virtual ~ConverterResources();
#pragma endregion // 4. Lifecycle
					};
				}
			}
		}
	}
}