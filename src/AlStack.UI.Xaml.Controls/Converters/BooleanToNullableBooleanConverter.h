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
					/// Converts between <see cref="bool"/> and nullable <see cref="Platform::IBox{bool}"/> for two-way XAML bindings targeting nullable boolean dependency properties.
					/// </summary>
					[Windows::Foundation::Metadata::WebHostHidden]
					public ref class BooleanToNullableBooleanConverter sealed : public Windows::UI::Xaml::Data::IValueConverter
					{
						// ==========================================
						// 4. Lifecycle
						// ==========================================
#pragma region 4. Lifecycle
					public:
						/// <summary>
						/// Initializes a new instance of the <see cref="BooleanToNullableBooleanConverter"/> class.
						/// </summary>
						BooleanToNullableBooleanConverter();
#pragma endregion // 4. Lifecycle

						// ==========================================
						// 6. Public Methods
						// ==========================================
#pragma region 6. Public Methods
					public:
						/// <summary>
						/// Converts a boxed <see cref="bool"/> value into a <see cref="Platform::IBox{bool}"/> instance suitable for nullable targets.
						/// </summary>
						/// <param name="value">The source data being passed to the target.</param>
						/// <param name="targetType">The type of the target property.</param>
						/// <param name="parameter">An optional converter parameter (unused).</param>
						/// <param name="language">The language of the conversion (unused).</param>
						/// <returns>A boxed <see cref="bool"/> value; defaults to <c>false</c> if <paramref name="value"/> is <c>nullptr</c> or not boolean.</returns>
						virtual Platform::Object^ Convert(
							Platform::Object^ value,
							Windows::UI::Xaml::Interop::TypeName targetType,
							Platform::Object^ parameter,
							Platform::String^ language);

						/// <summary>
						/// Converts a <see cref="Platform::IBox{bool}"/> value back into a non-nullable boxed <see cref="bool"/> value.
						/// </summary>
						/// <param name="value">The target data being passed to the source.</param>
						/// <param name="targetType">The type of the source property.</param>
						/// <param name="parameter">An optional converter parameter (unused).</param>
						/// <param name="language">The language of the conversion (unused).</param>
						/// <returns>A boxed <see cref="bool"/> containing the underlying boolean value, or <c>false</c> when <paramref name="value"/> is <c>nullptr</c>.</returns>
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