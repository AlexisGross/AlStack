#pragma once

// 1. Standard Library Includes

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Text
	{
		/// <summary>
		/// Provides Windows Runtime projection utilities for composite formatting of strings using the {0} placeholder syntax.
		/// </summary>
		[Windows::Foundation::Metadata::WebHostHidden]
		public ref class CompositeFormat sealed
		{
			// ==========================================
			// 4. Lifecycle
			// ==========================================
		#pragma region 4. Lifecycle

		private:

			CompositeFormat();

		#pragma endregion // 4. Lifecycle

			// ==========================================
			// 6. Public Methods
			// ==========================================
		#pragma region 6. Public Methods

		public:

			/// <summary>
			/// Formats a string using composite formatting with zero arguments.
			/// </summary>
			/// <param name="format">The format string containing {0} placeholders.</param>
			/// <returns>The formatted string.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="format"/> is null or malformed (for example, an unbalanced brace or a placeholder index without a matching argument).</exception>
			static Platform::String^ Format(Platform::String^ format);

			/// <summary>
			/// Formats a string using composite formatting with one argument.
			/// </summary>
			/// <param name="format">The format string containing {0} placeholders.</param>
			/// <param name="arg0">The first argument to format.</param>
			/// <returns>The formatted string.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="format"/> is null or malformed (for example, an unbalanced brace or a placeholder index without a matching argument).</exception>
			static Platform::String^ Format(Platform::String^ format, Platform::String^ arg0);

			/// <summary>
			/// Formats a string using composite formatting with two arguments.
			/// </summary>
			/// <param name="format">The format string containing {0}, {1} placeholders.</param>
			/// <param name="arg0">The first argument to format.</param>
			/// <param name="arg1">The second argument to format.</param>
			/// <returns>The formatted string.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="format"/> is null or malformed (for example, an unbalanced brace or a placeholder index without a matching argument).</exception>
			static Platform::String^ Format(Platform::String^ format, Platform::String^ arg0, Platform::String^ arg1);

			/// <summary>
			/// Formats a string using composite formatting with three arguments.
			/// </summary>
			/// <param name="format">The format string containing {0}, {1}, {2} placeholders.</param>
			/// <param name="arg0">The first argument to format.</param>
			/// <param name="arg1">The second argument to format.</param>
			/// <param name="arg2">The third argument to format.</param>
			/// <returns>The formatted string.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="format"/> is null or malformed (for example, an unbalanced brace or a placeholder index without a matching argument).</exception>
			static Platform::String^ Format(Platform::String^ format, Platform::String^ arg0, Platform::String^ arg1, Platform::String^ arg2);

			/// <summary>
			/// Formats a string using composite formatting with an array of arguments.
			/// </summary>
			/// <param name="format">The format string containing {0}, {1}, ... placeholders.</param>
			/// <param name="args">Array of arguments to format.</param>
			/// <returns>The formatted string.</returns>
			/// <exception cref="Platform::InvalidArgumentException">Thrown if <paramref name="format"/> is null or malformed (for example, an unbalanced brace or a placeholder index without a matching argument), or if <paramref name="args"/> contains more than 10 elements.</exception>
			[Windows::Foundation::Metadata::DefaultOverload]
			static Platform::String^ Format(Platform::String^ format, const Platform::Array<Platform::String^>^ args);

		#pragma endregion // 6. Public Methods
		};
	}
}