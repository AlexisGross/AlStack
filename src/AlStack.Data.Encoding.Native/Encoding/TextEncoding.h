#pragma once

// 1. Standard Library Includes
#include <cstdint>

// 2. Platform Includes

// 3. Project Includes

// 4. Forward Declarations

namespace AlStack
{
	namespace Data
	{
		namespace Encoding
		{
			namespace Native
			{
				/// <summary>
				/// Specifies the character encoding format based on standardized Windows, .NET, and IANA Code Page Identifiers (CPID).
				/// </summary>
				enum class TextEncoding : uint32_t
				{
					/// <summary>
					/// Default system fallback encoding.
					/// </summary>
					Default = 0,

					/// <summary>
					/// 8-bit variable-length Unicode Transformation Format (CP_UTF8, RFC 3629).
					/// </summary>
					UTF8 = 65001,

					/// <summary>
					/// 16-bit Unicode Transformation Format in Little-Endian byte order (standard Windows wide-character representation).
					/// </summary>
					UTF16LE = 1200,

					/// <summary>
					/// 16-bit Unicode Transformation Format in Big-Endian byte order.
					/// </summary>
					UTF16BE = 1201,

					/// <summary>
					/// 32-bit fixed-length Unicode Transformation Format in Little-Endian byte order.
					/// </summary>
					UTF32LE = 12000,

					/// <summary>
					/// 32-bit fixed-length Unicode Transformation Format in Big-Endian byte order.
					/// </summary>
					UTF32BE = 12001,

					/// <summary>
					/// 7-bit US-ASCII character encoding (ANSI X3.4).
					/// </summary>
					ASCII = 20127,

					/// <summary>
					/// 7-bit modified UTF-7 encoding for legacy transport mechanisms (RFC 2152).
					/// </summary>
					UTF7 = 65000,

					/// <summary>
					/// Windows Western European Latin-1 ANSI code page (Windows-1252).
					/// </summary>
					Windows1252 = 1252,

					/// <summary>
					/// ISO 8859-1 Latin-1 Western European 8-bit character encoding.
					/// </summary>
					ISO_8859_1 = 28591
				};
			}
		}
	}
}