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
				namespace Events
				{
					/// <summary>
					/// Provides strictly immutable data payloads for pre-mutation text-changing lifecycle events across AlStack high-performance controls.
					/// Engineered as an ABI-compliant, detached replacement for the native UWP TextBoxTextChangingEventArgs.
					/// </summary>
					public ref class TextBoxTextChangingEventArgs sealed
					{
						// ==========================================
						// 3. Fields
						// ==========================================
#pragma region 3. Fields
					private:

						/// <summary>
						/// Backing field for the IsContentChanging property.
						/// </summary>
						bool _isContentChanging;

#pragma endregion // 3. Fields

						// ==========================================
						// 4. Lifecycle
						// ==========================================
#pragma region 4. Lifecycle
					internal:

						/// <summary>
						/// Initializes a new instance of the TextBoxTextChangingEventArgs class.
						/// Restricted to internal scope to enforce strict architectural encapsulation; only core rendering engines may instantiate these lifecycle payloads.
						/// </summary>
						/// <param name="isContentChanging">True if the document model is altering; otherwise, false.</param>
						explicit TextBoxTextChangingEventArgs(bool isContentChanging) : _isContentChanging(isContentChanging) {}

#pragma endregion // 4. Lifecycle

						// ==========================================
						// 5. Properties, Dependency Properties, and Events
						// ==========================================
#pragma region 5. Properties, Dependency Properties, and Events
					public:

						/// <summary>
						/// Gets a deterministic boolean indicating whether the internal text model is actively undergoing a physical content mutation.
						/// </summary>
						property bool IsContentChanging
						{
							bool get() { return _isContentChanging; }
						}

#pragma endregion // 5. Properties, Dependency Properties, and Events
					};
				}
			}
		}
	}
}