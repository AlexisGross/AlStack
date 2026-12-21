#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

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
					/// Negates a boxed <see cref="bool"/> value for one-way or two-way XAML bindings.
					/// </summary>
					[Windows::Foundation::Metadata::WebHostHidden]
					public ref class BooleanNegationConverter sealed : public Windows::UI::Xaml::Data::IValueConverter
					{
						// ==========================================
						// 4. Lifecycle
						// ==========================================
#pragma region 4. Lifecycle
					public:
						/// <summary>
						/// Initializes a new instance of the <see cref="BooleanNegationConverter"/> class.
						/// </summary>
						BooleanNegationConverter();
#pragma endregion // 4. Lifecycle

						// ==========================================
						// 6. Public Methods
						// ==========================================
#pragma region 6. Public Methods
					public:
						/// <summary>
						/// Negates a boxed <see cref="bool"/> source value.
						/// </summary>
						/// <param name="value">The boxed <see cref="bool"/> source value.</param>
						/// <param name="targetType">The type of the target property (unused).</param>
						/// <param name="parameter">An optional converter parameter (unused).</param>
						/// <param name="language">The language of the conversion (unused).</param>
						/// <returns>The negated boxed <see cref="bool"/> value, or <c>false</c> if <paramref name="value"/> is <c>nullptr</c>.</returns>
						virtual Platform::Object^ Convert(
							Platform::Object^ value,
							Windows::UI::Xaml::Interop::TypeName targetType,
							Platform::Object^ parameter,
							Platform::String^ language);

						/// <summary>
						/// Negates a boxed <see cref="bool"/> target value back to the source.
						/// </summary>
						/// <param name="value">The boxed <see cref="bool"/> target value.</param>
						/// <param name="targetType">The type of the source property (unused).</param>
						/// <param name="parameter">An optional converter parameter (unused).</param>
						/// <param name="language">The language of the conversion (unused).</param>
						/// <returns>The negated boxed <see cref="bool"/> value, or <c>false</c> if <paramref name="value"/> is <c>nullptr</c>.</returns>
						virtual Platform::Object^ ConvertBack(
							Platform::Object^ value,
							Windows::UI::Xaml::Interop::TypeName targetType,
							Platform::Object^ parameter,
							Platform::String^ language);
#pragma endregion // 6. Public Methods
					};
				}
			}
		}
	}
}