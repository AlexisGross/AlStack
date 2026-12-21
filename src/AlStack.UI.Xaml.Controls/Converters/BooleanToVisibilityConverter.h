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
					/// Converts between <see cref="bool"/> and <see cref="Windows::UI::Xaml::Visibility"/> values, with optional inversion.
					/// </summary>
					[Windows::Foundation::Metadata::WebHostHidden]
					public ref class BooleanToVisibilityConverter sealed : public Windows::UI::Xaml::Data::IValueConverter
					{
						// ==========================================
						// 3. Fields
						// ==========================================
#pragma region 3. Fields
					private:
						/// <summary>
						/// Indicates whether the boolean evaluation is inverted before mapping to <see cref="Windows::UI::Xaml::Visibility"/>.
						/// </summary>
						bool _isInverted;
#pragma endregion // 3. Fields

						// ==========================================
						// 4. Lifecycle
						// ==========================================
#pragma region 4. Lifecycle
					public:
						/// <summary>
						/// Initializes a new instance of the <see cref="BooleanToVisibilityConverter"/> class.
						/// </summary>
						BooleanToVisibilityConverter();
#pragma endregion // 4. Lifecycle

						// ==========================================
						// 5. Properties, Dependency Properties, and Events
						// ==========================================
#pragma region 5. Properties, Dependency Properties, and Events
					public:
						/// <summary>
						/// Gets or sets a value indicating whether <c>true</c> maps to <see cref="Windows::UI::Xaml::Visibility::Collapsed"/> instead of <see cref="Windows::UI::Xaml::Visibility::Visible"/>.
						/// </summary>
						property bool IsInverted
						{
							bool get();
							void set(bool value);
						}
#pragma endregion // 5. Properties, Dependency Properties, and Events

						// ==========================================
						// 6. Public Methods
						// ==========================================
#pragma region 6. Public Methods
					public:
						/// <summary>
						/// Converts a boxed <see cref="bool"/> value to a <see cref="Windows::UI::Xaml::Visibility"/> enumeration value.
						/// </summary>
						/// <param name="value">The boxed <see cref="bool"/> source value.</param>
						/// <param name="targetType">The type of the target property (unused).</param>
						/// <param name="parameter">An optional converter parameter (unused).</param>
						/// <param name="language">The language of the conversion (unused).</param>
						/// <returns><see cref="Windows::UI::Xaml::Visibility::Visible"/> or <see cref="Windows::UI::Xaml::Visibility::Collapsed"/> according to the boolean value and <see cref="IsInverted"/>.</returns>
						virtual Platform::Object^ Convert(
							Platform::Object^ value,
							Windows::UI::Xaml::Interop::TypeName targetType,
							Platform::Object^ parameter,
							Platform::String^ language);

						/// <summary>
						/// Converts a boxed <see cref="Windows::UI::Xaml::Visibility"/> value back to a boxed <see cref="bool"/> value.
						/// </summary>
						/// <param name="value">The boxed <see cref="Windows::UI::Xaml::Visibility"/> target value.</param>
						/// <param name="targetType">The type of the source property (unused).</param>
						/// <param name="parameter">An optional converter parameter (unused).</param>
						/// <param name="language">The language of the conversion (unused).</param>
						/// <returns>A boxed <see cref="bool"/> corresponding to the visibility state and <see cref="IsInverted"/>.</returns>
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