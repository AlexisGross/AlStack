#pragma once

namespace AlStack
{
	namespace UI
	{
		namespace Xaml
		{
			namespace Controls
			{
				/// <summary>
				/// Represents a highly optimized, read-only text display control designed as a high-performance alternative to the native UWP TextBlock.
				/// It leverages DirectX (Win2D) virtualization for rendering massive text payloads with minimal memory overhead.
				/// </summary>
				public ref class TextBlock sealed
				{
					// ==========================================
					// 1. Lifecycle
					// ==========================================
#pragma region 1. Lifecycle

				public:

					/// <summary>
					/// Initializes a new instance of the TextBlock class, preparing the underlying display logic.
					/// </summary>
					TextBlock() {}

#pragma endregion
				};
			}
		}
	}
}