#include "pch.h"

// 1. Related Header
#include "UrlSafeConverter.h"

// 2. Standard Library Includes
#include <algorithm>

// 3. Platform Includes

// 4. Project Includes

using namespace AlStack::Data::Encoding::Native;
using namespace std;

// ==========================================
// 6. Public Methods
// ==========================================
#pragma region 6. Public Methods

wstring UrlSafeConverter::ToUrlSafeBase64(wstring_view base64)
{
	if (base64.empty()) return L"";
	wstring urlSafeBuffer(base64);
	replace(urlSafeBuffer.begin(), urlSafeBuffer.end(), L'+', L'-');
	replace(urlSafeBuffer.begin(), urlSafeBuffer.end(), L'/', L'_');
	while (!urlSafeBuffer.empty() && urlSafeBuffer.back() == L'=')
	{
		urlSafeBuffer.pop_back();
	}
	return urlSafeBuffer;
}

wstring UrlSafeConverter::FromUrlSafeBase64(wstring_view urlSafeBase64)
{
	if (urlSafeBase64.empty()) return L"";
	wstring urlSafeBuffer(urlSafeBase64);
	replace(urlSafeBuffer.begin(), urlSafeBuffer.end(), L'-', L'+');
	replace(urlSafeBuffer.begin(), urlSafeBuffer.end(), L'_', L'/');
	while (urlSafeBuffer.length() % 4 != 0)
	{
		urlSafeBuffer.push_back(L'=');
	}
	return urlSafeBuffer;
}

#pragma endregion // 6. Public Methods