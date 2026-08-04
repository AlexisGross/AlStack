#pragma once

// 2. Project Includes
#include "MainPage.g.h"

namespace AlStack_UnitTests
{
	/// <summary>
	/// The main testing page of the application used for visual benchmarks.
	/// </summary>
	[Windows::Foundation::Metadata::WebHostHidden]
	public ref class MainPage sealed
	{
	// ==========================================
	// 1. Initialization
	// ==========================================
	#pragma region 1. Initialization

	public:
		/// <summary>
		/// Initializes the main page.
		/// </summary>
		MainPage();

	#pragma endregion

	// ==========================================
	// 2. Event Handlers
	// ==========================================
	#pragma region 2. Event Handlers

	private:
		/// <summary>
		/// Invoked when the page is loaded into the visual tree.
		/// </summary>
		/// <param name="sender">The object that raised the event.</param>
		/// <param name="e">Event data.</param>
		void Page_Loaded(Platform::Object^ sender, Windows::UI::Xaml::RoutedEventArgs^ e);

	#pragma endregion
	};
}