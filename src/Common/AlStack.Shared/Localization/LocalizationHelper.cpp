#include "pch.h"

// 1. Related Header
#include "Localization/LocalizationHelper.h"

// 2. Standard Library Includes
#include <mutex>
#include <string>
#include <unordered_map>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Shared::Internal;
using namespace Platform;
using namespace Windows::ApplicationModel::Resources;

// ==========================================
// 10. Internal Methods
// ==========================================
#pragma region 10. Internal Methods

ResourceLoader^ LocalizationHelper::GetResourceLoader(const wchar_t* resourceMapName)
{
	if (resourceMapName == nullptr || resourceMapName[0] == L'\0')
	{
		throw ref new InvalidArgumentException();
	}

	// Function-local statics are initialized thread-safely (C++11) and live for the lifetime of the component.
	static std::mutex loaderCacheLock;
	static std::unordered_map<std::wstring, ResourceLoader^> loaderCache;

	const std::lock_guard<std::mutex> cacheGuard(loaderCacheLock);
	ResourceLoader^& cachedLoader = loaderCache[resourceMapName];
	if (cachedLoader == nullptr)
	{
		try
		{
			cachedLoader = ResourceLoader::GetForViewIndependentUse(StringReference(resourceMapName));
		}
		catch (...)
		{
			// Do not cache a failed resolution: drop the empty slot so a later call can retry.
			loaderCache.erase(resourceMapName);
			throw;
		}
	}
	return cachedLoader;
}

String^ LocalizationHelper::GetString(const wchar_t* resourceMapName, const wchar_t* resourceKey)
{
	if (resourceKey == nullptr || resourceKey[0] == L'\0')
	{
		throw ref new InvalidArgumentException();
	}

	return GetResourceLoader(resourceMapName)->GetString(StringReference(resourceKey));
}

#pragma endregion // 10. Internal Methods