/*  Copyright (c) MediaArea.net SARL
 *
 *  SPDX-License-Identifier: 0BSD
 *
 *  Permission to use, copy, modify, and/or distribute this software for any
 *  purpose with or without fee is hereby granted.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 *  WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 *  MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 *  ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 *  WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 *  ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 *  OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Base64 encoding and decoding, RFC 4648 section 4 (standard alphabet)
// C (C99 or newer) and C++ (C++11 or newer) interfaces
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaArea_Base64H
#define MediaArea_Base64H
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#ifdef __cplusplus
    #include <cstddef>
    #include <cstdint>
    #include <string>
    #define MEDIAAREA_BASE64_INLINE inline
#else
    #include <stddef.h>
    #include <stdint.h>
    #define MEDIAAREA_BASE64_INLINE static inline
#endif
//---------------------------------------------------------------------------

//***************************************************************************
// C interface
//***************************************************************************

//---------------------------------------------------------------------------
// Size of the output buffer to provide
#define BASE64_ENCODED_SIZE(Size) (((Size) / 3 + ((Size) % 3 ? 1 : 0)) * 4) // Exact
#define BASE64_DECODED_SIZE_MAX(Size) ((Size) / 4 * 3 + (Size) % 4 * 3 / 4) // Maximum

//---------------------------------------------------------------------------
// Encode, with padding and without line breaks
// Out: at least BASE64_ENCODED_SIZE(In_Size) bytes, not null-terminated
// Return the count of bytes written
MEDIAAREA_BASE64_INLINE size_t Base64_encode(char* Out, const void* In, size_t In_Size)
{
    static const char Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    const uint8_t* Data = (const uint8_t*)In;
    const size_t Remain = In_Size % 3;
    size_t Groups = In_Size / 3;

    // 3 bytes to 4 characters
    for (; Groups; Groups--, Data += 3, Out += 4)
    {
        const uint32_t Group = ((uint32_t)Data[0] << 16) | ((uint32_t)Data[1] << 8) | Data[2];
        Out[0] = Alphabet[Group >> 18];
        Out[1] = Alphabet[(Group >> 12) & 0x3F];
        Out[2] = Alphabet[(Group >> 6) & 0x3F];
        Out[3] = Alphabet[Group & 0x3F];
    }

    // Last 1 or 2 bytes, padded
    if (Remain)
    {
        const uint32_t Group = ((uint32_t)Data[0] << 16) | (Remain == 2 ? ((uint32_t)Data[1] << 8) : 0);
        Out[0] = Alphabet[Group >> 18];
        Out[1] = Alphabet[(Group >> 12) & 0x3F];
        Out[2] = Remain == 2 ? Alphabet[(Group >> 6) & 0x3F] : '=';
        Out[3] = '=';
    }

    return BASE64_ENCODED_SIZE(In_Size);
}

//---------------------------------------------------------------------------
// Decode, spaces and line breaks are ignored, padding is optional,
// decoding stops at the first padding or invalid character
// Out: at least BASE64_DECODED_SIZE_MAX(In_Size) bytes
// Return the count of bytes written
MEDIAAREA_BASE64_INLINE size_t Base64_decode(void* Out, const char* In, size_t In_Size)
{
    // Value of each character, or one of the special values (more than 6 bits)
    enum
    {
        Sp = 0x40, // Space or line break, ignored
        Xx = 0x80, // Padding or invalid, end of the data
    };
    static const uint8_t Values[256] =
    {
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Sp, Sp, Xx, Xx, Sp, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Sp, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, 62, Xx, Xx, Xx, 63,
        52, 53, 54, 55, 56, 57, 58, 59, 60, 61, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,
        15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, Xx, Xx, Xx, Xx, Xx,
        Xx, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
        41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
        Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx, Xx,
    };

    const uint8_t* Data = (const uint8_t*)In;
    uint8_t* const Output_Begin = (uint8_t*)Out;
    uint8_t* Output = Output_Begin;
    uint32_t Bits = 0;
    int Bits_Count = 0; // Count of bits not yet in the output

    while (In_Size)
    {
        uint8_t Value;

        // 4 characters to 3 bytes, as long as there is nothing special
        if (!Bits_Count)
        {
            for (; In_Size >= 4; In_Size -= 4, Data += 4, Output += 3)
            {
                const uint32_t V0 = Values[Data[0]];
                const uint32_t V1 = Values[Data[1]];
                const uint32_t V2 = Values[Data[2]];
                const uint32_t V3 = Values[Data[3]];
                const uint32_t Group = (V0 << 18) | (V1 << 12) | (V2 << 6) | V3;
                if ((V0 | V1 | V2 | V3) & (Sp | Xx))
                    break;
                Output[0] = (uint8_t)(Group >> 16);
                Output[1] = (uint8_t)(Group >> 8);
                Output[2] = (uint8_t)Group;
            }
            if (!In_Size)
                break;
        }

        // Character by character
        Value = Values[*Data++];
        In_Size--;
        if (Value == Sp)
            continue;
        if (Value == Xx)
            break;
        Bits = (Bits << 6) | Value;
        Bits_Count += 6;
        if (Bits_Count >= 8)
        {
            Bits_Count -= 8;
            *Output++ = (uint8_t)(Bits >> Bits_Count);
        }
    }

    return (size_t)(Output - Output_Begin);
}

//***************************************************************************
// C++ interface
//***************************************************************************

#ifdef __cplusplus
namespace Base64
{

//---------------------------------------------------------------------------
inline std::string encode(const std::string& Input)
{
    std::string Output(BASE64_ENCODED_SIZE(Input.size()), '\0');
    Base64_encode(&Output[0], Input.data(), Input.size());
    return Output;
}

//---------------------------------------------------------------------------
inline std::string decode(const std::string& Input)
{
    std::string Output(BASE64_DECODED_SIZE_MAX(Input.size()), '\0');
    Output.resize(Base64_decode(&Output[0], Input.data(), Input.size()));
    return Output;
}

} // namespace Base64
#endif // __cplusplus

#undef MEDIAAREA_BASE64_INLINE

#endif
