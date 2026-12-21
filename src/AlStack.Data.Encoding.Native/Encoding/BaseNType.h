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
				/// Specifies the mathematical positional numeral system and alphabet encoding format supported by the native engine.
				/// Uses the canonical scheme (Radix * 100) + VariantId, allowing deterministic radix extraction via (value / 100).
				/// </summary>
				enum class BaseNType : uint16_t
				{
					/// <summary>
					/// Automatically detects the mathematical base and alphabet from the input payload.
					/// </summary>
					AutoDetect = 0,

					/// <summary>
					/// Base2 (Binary) encoding with alphabet '0', '1' (Radix 2).
					/// </summary>
					Base2 = 200,

					/// <summary>
					/// Base8 (Octal) encoding with alphabet '0'-'7' (Radix 8).
					/// </summary>
					Base8 = 800,

					/// <summary>
					/// Base16 (Hexadecimal) uppercase encoding (RFC 4648 Section 8, Radix 16).
					/// </summary>
					Base16 = 1600,

					/// <summary>
					/// Base16 (Hexadecimal) lowercase encoding variant (Radix 16).
					/// </summary>
					Base16Lower = 1601,

					/// <summary>
					/// Base32 encoding with standard alphabet (RFC 4648 Section 6, Radix 32).
					/// </summary>
					Base32 = 3200,

					/// <summary>
					/// Base32 encoding with extended hex alphabet (RFC 4648 Section 7, Radix 32).
					/// </summary>
					Base32Hex = 3201,

					/// <summary>
					/// Crockford Base32 using its ambiguity-reduced alphabet and tolerant decoding aliases (Radix 32).
					/// </summary>
					Base32Crockford = 3202,

					/// <summary>
					/// z-base-32 human-oriented encoding alphabet (Tahoe-LAFS, Radix 32).
					/// </summary>
					Base32ZBase = 3203,

					/// <summary>
					/// Geohash Base32 geospatial indexing alphabet (Radix 32).
					/// </summary>
					Base32Geohash = 3204,

					/// <summary>
					/// Base36 alphanumeric case-insensitive encoding '0'-'9', 'A'-'Z' (Radix 36).
					/// </summary>
					Base36 = 3600,

					/// <summary>
					/// Base45 alphanumeric and symbol encoding (RFC 9285, Radix 45).
					/// </summary>
					Base45 = 4500,

					/// <summary>
					/// Base58 encoding using the Bitcoin alphabet (Satoshi Nakamoto, Radix 58).
					/// </summary>
					Base58Bitcoin = 5800,

					/// <summary>
					/// Base58 encoding using the Ripple alphabet (Radix 58).
					/// </summary>
					Base58Ripple = 5801,

					/// <summary>
					/// Base58 encoding using the Flickr alphabet (Radix 58).
					/// </summary>
					Base58Flickr = 5802,

					/// <summary>
					/// Base62 alphanumeric URL-safe encoding '0'-'9', 'a'-'z', 'A'-'Z' (Radix 62).
					/// </summary>
					Base62 = 6200,

					/// <summary>
					/// Base64 encoding with standard alphabet (RFC 4648 Section 4, Radix 64).
					/// </summary>
					Base64 = 6400,

					/// <summary>
					/// Base85 encoding using the RFC 1924 IPv6 representation alphabet (Radix 85).
					/// </summary>
					Base85Rfc1924 = 8500,

					/// <summary>
					/// Adobe Ascii85 (btoa / PostScript / PDF) encoding with run-length zero/space compression (Radix 85).
					/// </summary>
					Base85Ascii85 = 8501,

					/// <summary>
					/// ZeroMQ Z85 specification encoding safe for C strings (Radix 85).
					/// </summary>
					Base85Z85 = 8502,

					/// <summary>
					/// basE91 high-density binary-to-ASCII encoding (Radix 91).
					/// </summary>
					Base91 = 9100,

					/// <summary>
					/// Custom mathematical base computed using a caller-provided arbitrary alphabet.
					/// </summary>
					Custom = 0xFFFF
				};
			}
		}
	}
}