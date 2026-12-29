/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
// Pre-compilation
#include "MediaInfo/PreComp.h"
#ifdef __BORLANDC__
    #pragma hdrstop
#endif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Setup.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "MediaInfo/MediaInfo_Config.h"
#include "MediaInfo/MediaInfo_Internal.h" //Only for XML escape. TODO: move XML escape function somewhere more generic
#include "MediaInfo/Tag/File__Tags.h"
#if MEDIAINFO_IBIUSAGE && MEDIAINFO_SEEK
    #include "MediaInfo/Multiple/File_Ibi.h"
#endif //MEDIAINFO_IBIUSAGE && MEDIAINFO_SEEK
#if MEDIAINFO_IBIUSAGE
    #include "MediaInfo/Multiple/File_Ibi_Creation.h"
#endif //MEDIAINFO_IBIUSAGE
#include "ThirdParty/TimeCode/TimeCode.h"
#include <cstring>
#include <algorithm>
using namespace std;
using namespace tinyxml2;
#if MEDIAINFO_EVENTS
    #include "MediaInfo/MediaInfo_Events_Internal.h"
#endif //MEDIAINFO_EVENTS
#ifdef MEDIAINFO_SSE2_YES
    #ifndef ZENLIB_MEMUTILS_SSE2
        #define ZENLIB_MEMUTILS_SSE2
    #endif //ZENLIB_MEMUTILS_SSE2
    #include "ZenLib/MemoryUtils.h"
#else //MEDIAINFO_SSE2_YES
    #define memcpy_Unaligned_Unaligned std::memcpy
    #define memcpy_Unaligned_Unaligned_Once1024 std::memcpy
#endif //MEDIAINFO_SSE2_YES
#define FMT_UNICODE 0
#include "ThirdParty/fmt/format.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern MediaInfo_Config Config;
//---------------------------------------------------------------------------

//***************************************************************************
// Info
//***************************************************************************

//---------------------------------------------------------------------------
extern const wchar_t ISO_6937_2_Tables[] = // ISO 6937-2 to Unicode
{   //  0xC0-xCF (6937-2 diacritical marks) x 0x40-0x7F (ASCII letters)
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //C0
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x00C0', L'\x0000', L'\x0000', L'\x0000', L'\x00C8', L'\x0000', L'\x0000', L'\x0000', L'\x00CC', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00D2', //4 //C1
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00D9', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x00E0', L'\x0000', L'\x0000', L'\x0000', L'\x00E8', L'\x0000', L'\x0000', L'\x0000', L'\x00EC', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00F2', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00F9', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x00C1', L'\x0000', L'\x0106', L'\x0000', L'\x00C9', L'\x0000', L'\x0000', L'\x0000', L'\x00CD', L'\x0000', L'\x0000', L'\x0139', L'\x0000', L'\x0143', L'\x00D3', //4 //C2
    L'\x0000', L'\x0000', L'\x0154', L'\x015A', L'\x0000', L'\x00DA', L'\x0000', L'\x0000', L'\x0000', L'\x00DD', L'\x0179', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x00E1', L'\x0000', L'\x0107', L'\x0000', L'\x00E9', L'\x0000', L'\x0000', L'\x0000', L'\x00ED', L'\x0000', L'\x0000', L'\x013A', L'\x0000', L'\x0144', L'\x00F3', //6
    L'\x0000', L'\x0155', L'\x015B', L'\x0000', L'\x0000', L'\x00FA', L'\x0000', L'\x0000', L'\x0000', L'\x00FD', L'\x017A', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x00C2', L'\x0000', L'\x0108', L'\x0000', L'\x00CA', L'\x0000', L'\x011C', L'\x0124', L'\x00CE', L'\x0134', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00D4', //4 //C3
    L'\x0000', L'\x0000', L'\x0000', L'\x015C', L'\x0000', L'\x00DB', L'\x0000', L'\x0174', L'\x0000', L'\x0176', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x00E2', L'\x0000', L'\x0109', L'\x0000', L'\x00EA', L'\x0000', L'\x011D', L'\x0125', L'\x00EE', L'\x0135', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00F4', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x015D', L'\x0000', L'\x00FB', L'\x0000', L'\x0175', L'\x0000', L'\x0177', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x00C3', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0128', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00D1', L'\x00D5', //4 //C4
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0168', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x00E3', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0129', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00F1', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0169', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0100', L'\x0000', L'\x0000', L'\x0000', L'\x0112', L'\x0000', L'\x0000', L'\x0000', L'\x012A', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //C5
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x016A', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0101', L'\x0000', L'\x0000', L'\x0000', L'\x0113', L'\x0000', L'\x0000', L'\x0000', L'\x012B', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x014D', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x016B', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0102', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x011E', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //C6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x016C', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0103', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x011F', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x016D', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0000', L'\x0000', L'\x010A', L'\x0000', L'\x0116', L'\x0000', L'\x0120', L'\x0000', L'\x0130', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //C7
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x017B', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0000', L'\x0000', L'\x010B', L'\x0000', L'\x0117', L'\x0000', L'\x0121', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x017C', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x00C4', L'\x0000', L'\x0000', L'\x0000', L'\x00CB', L'\x0000', L'\x0000', L'\x0000', L'\x00CF', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00D6', //4 //C8
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00DC', L'\x0000', L'\x0000', L'\x0000', L'\x0178', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x00E4', L'\x0000', L'\x0000', L'\x0000', L'\x00EB', L'\x0000', L'\x0000', L'\x0000', L'\x00EF', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00F6', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x00FC', L'\x0000', L'\x0000', L'\x0000', L'\x00FF', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //C9
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x00C5', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //CA
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x016E', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x00E5', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x016F', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0000', L'\x0000', L'\x00C7', L'\x0000', L'\x0000', L'\x0000', L'\x0122', L'\x0000', L'\x0000', L'\x0000', L'\x0136', L'\x013B', L'\x0000', L'\x0145', L'\x0000', //4 //CB
    L'\x0000', L'\x0000', L'\x0156', L'\x015E', L'\x0162', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0162', L'\x0000', L'\x00E7', L'\x0000', L'\x0000', L'\x0000', L'\x0123', L'\x0000', L'\x0000', L'\x0000', L'\x0137', L'\x013C', L'\x0000', L'\x0146', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0157', L'\x015F', L'\x0163', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //CC
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0150', //4 //CD
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0170', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0151', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0171', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0104', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0118', L'\x0000', L'\x0000', L'\x0000', L'\x012E', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //4 //CE
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0172', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0105', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0119', L'\x0000', L'\x0000', L'\x0000', L'\x012F', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0173', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
    //     0          1          2          3          4          5          6          7          8          9          A          B          C          D          E          F
    L'\x0000', L'\x0000', L'\x0000', L'\x010C', L'\x010E', L'\x011A', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x013D', L'\x0000', L'\x0147', L'\x0000', //4 //CF
    L'\x0000', L'\x0000', L'\x0158', L'\x0160', L'\x0164', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x017D', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //5
    L'\x0000', L'\x0000', L'\x0000', L'\x010D', L'\x010F', L'\x011B', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x013E', L'\x0000', L'\x0148', L'\x0000', //6
    L'\x0000', L'\x0000', L'\x0159', L'\x0161', L'\x0165', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x017E', L'\x0000', L'\x0000', L'\x0000', L'\x0000', L'\x0000', //7
};

//---------------------------------------------------------------------------
// Do not use int128::toString(), it is not thread-safe
string uint128toString(uint128 ii, int radix)
{
    if (!ii)
        return string(1, '0');
    if (radix < 2 || radix > 37)
        return string();

    char sz[256];
    memset(sz, 0, 256);

    uint128 r;
    int i = 255;

    while (!!ii && i) {
        ii = ii.div(radix, r);
        sz[--i] = (char)(r.toUint() + ((r.toUint() > 9) ? 'A' - 10 : '0'));
    };

    return string(&sz[i]);
}

//***************************************************************************
// Conformance
//***************************************************************************

#if MEDIAINFO_CONFORMANCE
struct field_value
{
    string Field;
    string Value;
    bitset8 Flags;
    stream_t StreamKind = Stream_Max;
    size_t StreamPos = (size_t)-1;
    conformance::id Id = conformance::None;
    conformance::args Args;
    string AdditionalConstraint;
    string StreamID;
    struct frame_pos
    {
        int64u Frame_Count_Min = (int64u)-1;
        int64u Frame_Count_NotParsedIncluded_Min = (int64u)-1;
        int64u SubFramePos_Min = (int64u)-1;
        int64u PTS_Min = (int64u)-1;
        int64u File_Offset_Min = (int64u)-1;
        int64u Frame_Count_Max = (int64u)-1;
        int64u Frame_Count_NotParsedIncluded_Max = (int64u)-1;
        int64u SubFramePos_Max = (int64u)-1;
        int64u PTS_Max = (int64u)-1;
        int64u File_Offset_Max = (int64u)-1;

        frame_pos(int64u Frame_Count = (int64u)-1, int64u Frame_Count_NotParsedIncluded = (int64u)-1, int64u SubFramePos = (int64u)-1, int64u PTS = (int64u)-1, int64u File_Offset = (int64u)-1)
            : Frame_Count_Min(Frame_Count)
            , Frame_Count_NotParsedIncluded_Min(Frame_Count_NotParsedIncluded)
            , SubFramePos_Min(SubFramePos)
            , PTS_Min(PTS)
            , File_Offset_Min(File_Offset)
        {}
    };
    vector<frame_pos> FramePoss;

    field_value(string&& Field = {}, string&& Value = {}, bitset8 Flags = {}, int64u Frame_Count = (int64u)-1, int64u Frame_Count_NotParsedIncluded = (int64u)-1, int64u SubFramePos = (int64u)-1, int64u PTS = (int64u)-1, int64u File_Offset = (int64u)-1)
        : Field(Field)
        , Value(Value)
        , Flags(Flags)
    {
        FramePoss.push_back({ Frame_Count, Frame_Count_NotParsedIncluded, SubFramePos, PTS, File_Offset });
    }

    friend bool operator==(const field_value& l, const field_value& r)
    {
        return l.Field == r.Field && l.Value == r.Value && l.Flags.to_int8u() == r.Flags.to_int8u() && l.StreamKind == r.StreamKind && l.StreamPos == r.StreamPos;
    }
};
struct conformance_data
{
    conformance_data(File__Analyze* A) : A(A) {}

    File__Analyze*                  A;
    int64u                          Frame_Count = (int64u)-1;
    int64u                          Frame_Count_NotParsedIncluded = (int64u)-1;
    int64u                          PTS = (int64u)-1;
    int64u                          File_Offset = (int64u)-1;
    stream_t                        StreamKind_Last = Stream_General;
    size_t                          StreamPos_Last = 0;

    int64u                          SubFramePos = (int64u)-1;
    vector<field_value>             ConformanceErrors_Total[Conformance_Max];
    vector<field_value>             ConformanceErrors[Conformance_Max];
    bool                            Warning_Error = false;
    bool                            CheckIf(const bitset8 Flags) { return !Flags || (A->ConformanceFlags & Flags); }

    void                            Fill_Conformance(conformance::id Id, conformance::args&& Args, bitset8 Flags, stream_t StreamKind, size_t StreamPos);
    void                            Fill_Conformance(conformance::id Id, conformance::args&& Args, string&& Field, string&& Value, bitset8 Flags, conformance_type Level, stream_t StreamKind, size_t StreamPos, const string& AdditionalConstraint = {}, const string& StreamID = {}); //Field and text already rendered, level of the catalog if Conformance_Max
    void                            Clear_Conformance();
    void                            Merge_Conformance(bool FromConfig = false);
    void                            Streams_Finish_Conformance();
};
#endif //MEDIAINFO_CONFORMANCE
static const char* Conformance_Type_String[] = {
    "Errors",
    "Warnings",
    "Infos",
};
static_assert(sizeof(Conformance_Type_String) / sizeof(Conformance_Type_String[0]) == Conformance_Max, "");

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void conformance_data::Fill_Conformance(conformance::id Id, conformance::args&& Args, bitset8 Flags, stream_t StreamKind, size_t StreamPos)
{
    auto Field = conformance::Field_Get(Id, Args);
    auto Value = conformance::Text_Get(Id, Args);
    Fill_Conformance(Id, std::move(Args), std::move(Field), std::move(Value), Flags, Conformance_Max, StreamKind, StreamPos);
}
void conformance_data::Fill_Conformance(conformance::id Id, conformance::args&& Args, string&& Field, string&& Value, bitset8 Flags, conformance_type Level, stream_t StreamKind, size_t StreamPos, const string& AdditionalConstraint, const string& StreamID)
{
    if (Level == Conformance_Max)
        Level = conformance::Message_Get(Id).Level;
    if (Level == Conformance_Warning && Warning_Error)
        Level = Conformance_Error;
    field_value FieldValue(std::move(Field), std::move(Value), Flags, Frame_Count, Frame_Count_NotParsedIncluded, SubFramePos, PTS, File_Offset);
    FieldValue.StreamKind = StreamKind;
    FieldValue.StreamPos = StreamPos;
    auto& Conformance = ConformanceErrors[Level];
    auto Current = find(Conformance.begin(), Conformance.end(), FieldValue);
    if (Current != Conformance.end())
        return;
    FieldValue.Id = Id;
    FieldValue.Args = std::move(Args);
    FieldValue.AdditionalConstraint = AdditionalConstraint;
    FieldValue.StreamID = StreamID;
    Conformance.emplace_back(std::move(FieldValue));
}

//---------------------------------------------------------------------------
// Time of a position in seconds, rounded to the millisecond as in the text
static string Conformance_Seconds(int64u Time)
{
    auto Value = (int64_t)Time;
    Value = Value / 1000000 + (Value % 1000000) / 500000; //Rounded from the remainder, adding the half before the division overflows near the limits
    string Result;
    if (Value < 0) {
        Result += '-';
        Value = -Value;
    }
    Result += to_string(Value / 1000);
    Result += '.';
    const auto Milliseconds = to_string(Value % 1000);
    Result.append(3 - Milliseconds.size(), '0');
    Result += Milliseconds;
    return Result;
}

#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void conformance_data::Clear_Conformance()
{
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        auto& Conformance = ConformanceErrors[Level];
        Conformance.clear();
    }
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
static bool Conformance_IsSameOrNextFrame(int64u Frame_Count, int64u Previous)
{
    return Previous != (int64u)-1 && Previous != (int64u)-2 && Frame_Count >= Previous && Frame_Count - Previous <= 1;
}
void conformance_data::Merge_Conformance(bool FromConfig)
{
    size_t Level_First = 0;
    while (Level_First < Conformance_Max && ConformanceErrors[Level_First].empty()) {
        Level_First++;
    }
    if (Level_First == Conformance_Max) {
        return; //Nothing to merge, as after most elements (no lock of the configuration for the limit)
    }
    auto Limit = MediaInfoLib::Config.Conformance_Limit_Get();
    if (!Limit) {
        return;
    }
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        auto& Conformance = ConformanceErrors[Level];
        auto& Conformance_Total = ConformanceErrors_Total[Level];
        for (const auto& FieldValue : Conformance) {
            const auto& Item = FieldValue.FramePoss[0]; //Position of the item when it was filled
            auto Current = find(Conformance_Total.begin(), Conformance_Total.end(), FieldValue);
            if (Current != Conformance_Total.end()) {
                if (!FromConfig && !Current->FramePoss.empty()) {
                    const auto& Last = Current->FramePoss.back();
                    if (Last.Frame_Count_Min == Item.Frame_Count_Min
                     && Last.Frame_Count_NotParsedIncluded_Min == Item.Frame_Count_NotParsedIncluded_Min
                     && Last.SubFramePos_Min == Item.SubFramePos_Min
                     && Last.PTS_Min == Item.PTS_Min
                     && Last.File_Offset_Min == Item.File_Offset_Min
                     && Last.Frame_Count_Max == (int64u)-1) {
                        continue; //Same position, e.g. an element parsed again when more data is available
                    }
                }
                if (Current->FramePoss.size() < Limit) {
                    if (FromConfig) {
                        //After the previous configurations, a configuration at the same place is listed once
                        auto Pos = Current->FramePoss.begin();
                        auto IsPresent = false;
                        while (Pos != Current->FramePoss.end() && Pos->Frame_Count_Min == (int64u)-2) {
                            if (Pos->SubFramePos_Min == Item.SubFramePos_Min && Pos->File_Offset_Min == Item.File_Offset_Min) {
                                IsPresent = true;
                            }
                            ++Pos;
                        }
                        if (!IsPresent) {
                            Current->FramePoss.emplace(Pos, (int64u)-2, (int64u)-1, Item.SubFramePos_Min, (int64u)-1, Item.File_Offset_Min);
                        }
                    }
                    else if (Item.Frame_Count_Min != (int64u)-1 && !Current->FramePoss.empty()
                          && Current->FramePoss.back().SubFramePos_Min == (int64u)-1 && Item.SubFramePos_Min == (int64u)-1
                          && (Conformance_IsSameOrNextFrame(Item.Frame_Count_Min, Current->FramePoss.back().Frame_Count_Min) || Conformance_IsSameOrNextFrame(Item.Frame_Count_Min, Current->FramePoss.back().Frame_Count_Max))) {
                        Current->FramePoss.back().Frame_Count_Max = Item.Frame_Count_Min;
                        Current->FramePoss.back().Frame_Count_NotParsedIncluded_Max = Item.Frame_Count_NotParsedIncluded_Min;
                        Current->FramePoss.back().PTS_Max = Item.PTS_Min;
                        Current->FramePoss.back().File_Offset_Max = Item.File_Offset_Min;
                    }
                    else {
                        Current->FramePoss.push_back(Item);
                    }
                }
                else if (Current->FramePoss.size() == Limit)
                    Current->FramePoss.push_back({}); //Indicating "..."
                continue;
            }
            if (!CheckIf(FieldValue.Flags)) {
                continue;
            }
            if (Conformance_Total.size() < Limit) {
                Conformance_Total.push_back(FieldValue);
                if (FromConfig) {
                    Conformance_Total.back().FramePoss.front() = { (int64u)-2, (int64u)-1, Item.SubFramePos_Min, (int64u)-1, Item.File_Offset_Min };
                }
            }
            else {
                if (Conformance_Total.size() == Limit) {
                    static const conformance::id TooMany_Ids[Conformance_Max] = {
                        conformance::General_Messages_MoreThanLimit,
                        conformance::General_Messages_MoreThanLimitWarning,
                        conformance::General_Messages_MoreThanLimitInformation,
                    };
                    field_value TooMany;
                    TooMany.Id = TooMany_Ids[Level];
                    TooMany.Field = conformance::Field_Get(TooMany.Id, TooMany.Args);
                    TooMany.Value = conformance::Text_Get(TooMany.Id, TooMany.Args);
                    Conformance_Total.push_back(TooMany);
                }
                break;
            }
        }
        Conformance.clear();
    }
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void conformance_data::Streams_Finish_Conformance()
{
    Merge_Conformance(true);

    for (size_t Level = 0; Level < Conformance_Max; Level++)
    {
        auto& Conformance_Total = ConformanceErrors_Total[Level];
        if (Conformance_Total.empty())
            continue;
        for (size_t i = Conformance_Total.size(); i-- > 0;) {
            if (!CheckIf(Conformance_Total[i].Flags)) {
                Conformance_Total.erase(Conformance_Total.begin() + i);
            }
        }
        if (Conformance_Total.empty())
            continue;

        // Items without stream go to the last stream
        vector<pair<stream_t, size_t>> Streams;
        for (auto& ConformanceError : Conformance_Total) {
            if (ConformanceError.StreamKind == Stream_Max) {
                ConformanceError.StreamKind = StreamKind_Last;
                ConformanceError.StreamPos = StreamPos_Last;
            }
            const pair<stream_t, size_t> Stream(ConformanceError.StreamKind, ConformanceError.StreamPos);
            if (find(Streams.begin(), Streams.end(), Stream) == Streams.end()) {
                Streams.push_back(Stream);
            }
        }

        for (const auto& Stream : Streams) {
            const auto StreamKind = Stream.first;
            const auto StreamPos = Stream.second;
            size_t Count = 0;
            for (const auto& ConformanceError : Conformance_Total) {
                if (ConformanceError.StreamKind == StreamKind && ConformanceError.StreamPos == StreamPos) {
                    Count++;
                }
            }
            string Conformance_String = "Conformance";
            Conformance_String += Conformance_Type_String[Level];
            A->Fill(StreamKind, StreamPos, Conformance_String.c_str(), A->Retrieve_Value(StreamKind, StreamPos, Conformance_String.c_str()).To_int64u() + Count, 10, true); // Added to the count of the items of another parser already in the stream (e.g. a container after the stream parser)
            Conformance_String += ' ';
            for (const auto& ConformanceError : Conformance_Total) {
                if (ConformanceError.StreamKind != StreamKind || ConformanceError.StreamPos != StreamPos) {
                    continue;
                }
                string Extra;
                conformance::data Data;
                if (!ConformanceError.FramePoss.empty())
                {
                    string Frames, Times, Offsets;
                    auto Pos_Total = ConformanceError.FramePoss.size();
                    if (ConformanceError.FramePoss.back().File_Offset_Min == (int64u)-1) {
                        Pos_Total--;
                    }
                    size_t Frames_HasContent, Times_HasContent, Offsets_HasContent;
                    Frames_HasContent = Times_HasContent = Offsets_HasContent = Pos_Total;
                    bool HasFrames = false;
                    for (size_t i = 0; i < Pos_Total; i++) {
                        if (ConformanceError.FramePoss[i].Frame_Count_Min != (int64u)-2) {
                            HasFrames = true;
                        }
                    }
                    bool IsConfAndFrames = false;
                    for (size_t i = 0; i < Pos_Total; i++) {
                        auto& FramePos = ConformanceError.FramePoss[i];

                        //Position as values
                        conformance::location Location;
                        if (FramePos.Frame_Count_Min == (int64u)-2) {
                            Location.IsConfiguration = true;
                        }
                        else {
                            if (FramePos.Frame_Count_NotParsedIncluded_Min != (int64u)-1) {
                                Location.Frame = to_string(FramePos.Frame_Count_NotParsedIncluded_Min);
                                if (FramePos.SubFramePos_Min != (int64u)-1) {
                                    Location.SubFrame = to_string(FramePos.SubFramePos_Min);
                                }
                                if (FramePos.Frame_Count_NotParsedIncluded_Max != (int64u)-1) {
                                    Location.Frame_Last = to_string(FramePos.Frame_Count_NotParsedIncluded_Max);
                                    if (FramePos.SubFramePos_Min != (int64u)-1) {
                                        Location.SubFrame_Last = to_string(FramePos.SubFramePos_Max);
                                    }
                                }
                            }
                            if (FramePos.PTS_Min != (int64u)-1) {
                                Location.Time = Conformance_Seconds(FramePos.PTS_Min);
                                if (FramePos.PTS_Max != (int64u)-1) {
                                    Location.Time_Last = Conformance_Seconds(FramePos.PTS_Max);
                                }
                            }
                        }
                        if (FramePos.File_Offset_Min != (int64u)-1) {
                            Location.Offset = to_string(FramePos.File_Offset_Min);
                            if (FramePos.File_Offset_Max != (int64u)-1) {
                                Location.Offset_Last = to_string(FramePos.File_Offset_Max);
                            }
                        }
                        Data.Locations.push_back(std::move(Location));

                        //Position as text
                        if (FramePos.Frame_Count_Min == (int64u)-2 && HasFrames) {
                            //In the configuration and in frames: "conf & " before the frames, which are the only ones listed
                            IsConfAndFrames = true;
                            Frames_HasContent--;
                            Times_HasContent--;
                            Offsets_HasContent--;
                            continue;
                        }
                        if (FramePos.Frame_Count_Min == (int64u)-2) {
                            Frames += "conf";
                            Times_HasContent--; //No time for a configuration
                        }
                        else {
                            if (FramePos.Frame_Count_NotParsedIncluded_Min != (int64u)-1) {
                                if (FramePos.Frame_Count_NotParsedIncluded_Max != (int64u)-1) {
                                    Frames += '[';
                                }
                                Frames += to_string(FramePos.Frame_Count_NotParsedIncluded_Min);
                                if (FramePos.SubFramePos_Min != (int64u)-1) {
                                    Frames += '.';
                                    Frames += to_string(FramePos.SubFramePos_Min);
                                }
                                if (FramePos.Frame_Count_NotParsedIncluded_Max != (int64u)-1) {
                                    Frames += '.';
                                    Frames += '.';
                                    Frames += to_string(FramePos.Frame_Count_NotParsedIncluded_Max);
                                    if (FramePos.SubFramePos_Min != (int64u)-1) {
                                        Frames += '.';
                                        Frames += to_string(FramePos.SubFramePos_Max);
                                    }
                                    Frames += ']';
                                }
                            }
                            else {
                                Frames += '?';
                                Frames_HasContent--;
                            }
                            if (FramePos.PTS_Min != (int64u)-1) {
                                if (FramePos.PTS_Max != (int64u)-1) {
                                    Times += '[';
                                }
                                auto PTS = (int64_t)FramePos.PTS_Min;
                                PTS = PTS / 1000000 + (PTS % 1000000) / 500000;
                                TimeCode TC(PTS, 999, TimeCode::Timed());
                                Times += TC.ToString();
                                if (FramePos.PTS_Max != (int64u)-1) {
                                    Times += '.';
                                    Times += '.';
                                    auto PTS = (int64_t)FramePos.PTS_Max;
                                    PTS = PTS / 1000000 + (PTS % 1000000) / 500000;
                                    TimeCode TC(PTS, 999, TimeCode::Timed());
                                    Times += TC.ToString();
                                    Times += ']';
                                }
                            }
                            else {
                                Times += '?';
                                Times_HasContent--;
                            }
                        }
                        if (FramePos.File_Offset_Min != (int64u)-1) {
                            if (FramePos.File_Offset_Max != (int64u)-1) {
                                Offsets += '[';
                            }
                            Offsets += "0x" + Ztring::ToZtring(FramePos.File_Offset_Min, 16).To_UTF8();
                            if (FramePos.File_Offset_Max != (int64u)-1) {
                                Offsets += '.';
                                Offsets += '.';
                                Offsets += "0x" + Ztring::ToZtring(FramePos.File_Offset_Max, 16).To_UTF8();
                                Offsets += ']';
                            }
                        }
                        else {
                            Offsets += '?';
                            Offsets_HasContent--;
                        }
                        Frames += '+';
                        Times += '+';
                        Offsets += '+';
                    }
                    if (ConformanceError.FramePoss.back().File_Offset_Min == (int64u)-1) {
                        Frames += "...";
                        Times += "...";
                        Offsets += "...";
                        Data.Locations_More = true;
                    }
                    else {
                        Frames.pop_back();
                        Times.pop_back();
                        Offsets.pop_back();
                    }
                    if (Frames_HasContent + Times_HasContent + Offsets_HasContent) {
                        if (IsConfAndFrames) {
                            Extra += "conf & ";
                        }
                        if (Frames == "conf") {
                            Extra += Frames;
                        }
                        else {
                            if (Frames_HasContent) {
                                Extra += "frame ";
                                Extra += Frames;
                            }
                            if (Times_HasContent) {
                                if (Frames_HasContent) {
                                    Extra += ',';
                                    Extra += ' ';
                                }
                                Extra += "time ";
                                Extra += Times;
                            }
                        }
                        if (Offsets_HasContent) {
                            if (Frames_HasContent + Times_HasContent) {
                                Extra += ',';
                                Extra += ' ';
                            }
                            Extra += "offset ";
                            Extra += Offsets;
                        }
                    }
                    else {
                        // Locations are not shown
                        Data.Locations.clear();
                        Data.Locations_More = false;
                    }
                }
                auto Value = ConformanceError.Value;
                if (!Extra.empty())
                    conformance::Text_Detail_Add(Value, Extra);
                string Data_Serialized;
                if (ConformanceError.Id) {
                    conformance::Data_Set(Data, ConformanceError.Id, ConformanceError.Args);
                    Data.AdditionalConstraint = ConformanceError.AdditionalConstraint;
                    Data.StreamID = ConformanceError.StreamID;
                    Data_Serialized = conformance::Data_Serialize(Data);
                }
                A->Fill_Conformance_Text(StreamKind, StreamPos, Conformance_String + ConformanceError.Field, Value, Data_Serialized);
            }
        }
        Conformance_Total.clear();
    }
}
#endif

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File__Analyze::File__Analyze ()
:File__Base()
{
    //Info for speed optimization
    #if MEDIAINFO_TRACE
        Config_Trace_Level=MediaInfoLib::Config.Trace_Level_Get();
        Config_Trace_Layers=MediaInfoLib::Config.Trace_Layers_Get();
        Config_Trace_Format=MediaInfoLib::Config.Trace_Format_Get();
        Trace_DoNotSave=false;
        Trace_Strings=NULL;
        Trace_InfosToParent=false;
        Trace_Parent_Level=(size_t)-1;
        Trace_Parent_Pos=0;
        Trace_Layers.set();
        Trace_Layers_Update();
    #endif //MEDIAINFO_TRACE
    Config_Demux=MediaInfoLib::Config.Demux_Get();
    Config_LineSeparator=MediaInfoLib::Config.LineSeparator_Get();
    IsSub=false;
    StreamSource=IsContainer;
    StreamSource_IsShared=false;

    //In
    #if MEDIAINFO_EVENTS
        StreamIDs_Size=1;
        ParserIDs[0]=0x0;
        StreamIDs[0]=0;
        StreamIDs_Width[0]=0;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_DEMUX
        Demux_Level=1; //Frame
        Demux_random_access=false;
        Demux_UnpacketizeContainer=false;
        Demux_IntermediateItemFound=true;
        Demux_Offset=0;
        Demux_TotalBytes=0;
        Demux_CurrentParser=NULL;
        Demux_EventWasSent_Accept_Specific=false;
    #endif //MEDIAINFO_DEMUX
    PTS_DTS_Needed=false;
    PTS_Begin=(int64u)-1;
    #if MEDIAINFO_ADVANCED2
        PTS_Begin_Segment=(int64u)-1;
    #endif //MEDIAINFO_ADVANCED2
    PTS_End=0;
    DTS_Begin=(int64u)-1;
    DTS_End=0;
    Frequency_c=0;
    Frequency_b=0;
    #if MEDIAINFO_ADVANCED2
    PTSb=NoTs;
    DTSb=NoTs;
    #endif //MEDIAINFO_ADVANCED2
    Offsets_Pos=(size_t)-1;
    OriginalBuffer=NULL;
    OriginalBuffer_Size=0;
    OriginalBuffer_Capacity=0;
    #if defined(MEDIAINFO_EIA608_YES) || defined(MEDIAINFO_EIA708_YES)
        ServiceDescriptors=NULL;
    #endif
    #if defined(MEDIAINFO_TELETEXT_YES)
        Teletexts=NULL;
    #endif

    //Out
    Frame_Count=0;
    Frame_Count_Previous=0;
    Frame_Count_InThisBlock=0;
    Field_Count=0;
    Field_Count_Previous=0;
    Field_Count_InThisBlock=0;
    Frame_Count_NotParsedIncluded=(int64u)-1;
    FrameNumber_PresentationOrder=(int64u)-1;

    //Configuration
    DataMustAlwaysBeComplete=true;
    MustUseAlternativeParser=false;
    MustSynchronize=false;
    CA_system_ID_MustSkipSlices=false;
    FillAllMergedStreams=false;
    Tags_AtStart_AreParsed=false;

    //Buffer
    #if MEDIAINFO_SEEK
        Seek_Duration_Detected=false;
    #endif //MEDIAINFO_SEEK
    Buffer=NULL;
    Buffer_Temp=NULL;
    Buffer_Size=0;
    File_Size_Real=(int64u)-1;
    Buffer_Temp_Size=0;
    Buffer_Temp_Size_Max=0;
    Buffer_Offset=0;
    Buffer_Offset_Temp=0;
    Buffer_AddedBytes=0;
    Buffer_MinimumSize=0;
    Buffer_MaximumSize=16*1024*1024;
    SubStream_IsEnding=false;
    Buffer_TotalBytes_FirstSynched=0;
    Buffer_TotalBytes_LastSynched=0;
    Buffer_TotalBytes=0;
    FirstSynched_TagEnd=0;
    if (MediaInfoLib::Config.FormatDetection_MaximumOffset_Get())
        Buffer_TotalBytes_FirstSynched_Max=MediaInfoLib::Config.FormatDetection_MaximumOffset_Get();
    else
        Buffer_TotalBytes_FirstSynched_Max=16*1024*1024;
    if (Buffer_TotalBytes_FirstSynched_Max<(int64u)-1-64*1024*1024)
        Buffer_TotalBytes_Fill_Max=Buffer_TotalBytes_FirstSynched_Max+64*1024*1024;
    else
        Buffer_TotalBytes_Fill_Max=(int64u)-1;
    Buffer_PaddingBytes=0;
    Buffer_JunkBytes=0;
    Buffer_NotStreamBytes=0;
    Stream_BitRateFromContainer=0;

    //Synchro
    MustParseTheHeaderFile=true;
    FrameIsAlwaysComplete=false;
    Synched=false;
    UnSynched_IsNotJunk=false;
    MustExtendParsingDuration=false;
    Trusted=Error;
    Trusted_Multiplier=1;

    //Header
    Header_Size=0;
    Header_IsProblem=false;

    //Elements
    Element_WantNextLevel=false;

    //Element
    Element_Offset=0;
    Element_Size=0;

    //Elements
    Element.resize(64);
    Element[0].Code=0;
    Element[0].Next=File_Size;
    Element[0].WaitForMoreData=false;
    Element[0].UnTrusted=false;
    Element[0].IsComplete=false;
    #if MEDIAINFO_TRACE
    //TraceNode part
    if (Config_Trace_Level!=0)
        Element[0].TraceNode.Init();
    #endif //MEDIAINFO_TRACE
    Element_Level_Base=0;
    Element_Level=0;
    Element_Level_Overflow=0;
    Data_Parse_IsRunning=false;

    //BitStream
    BS=new BitStream_Fast_Mixed;
    BT=new BitStream_LE;
    #if MEDIAINFO_TRACE
        BS_Size=0;
    #endif //MEDIAINFO_TRACE

    //Temp
    Status[IsAccepted]=false;
    Status[IsFilled]=false;
    Status[IsUpdated]=false;
    Status[IsFinished]=false;
    ShouldContinueParsing=false;

    //Events data
    PES_FirstByte_IsAvailable=false;
    PES_FirstByte_Value=false;

    //AES
    #if MEDIAINFO_AES
        AES=NULL;
        AES_IV=NULL;
        AES_Decrypted=NULL;
        AES_Decrypted_Size=0;
    #endif //MEDIAINFO_AES

    //Hash
    #if MEDIAINFO_HASH
        Hash=NULL;
        Hash_Offset=0;
        Hash_Only_Offset=(int64u)-1;
    #endif //MEDIAINFO_HASH

    #if MEDIAINFO_CONFORMANCE
        Conformance_Data=nullptr;
    #endif //MEDIAINFO_CONFORMANCE

    Unsynch_Frame_Count=(int64u)-1;
    #if MEDIAINFO_IBIUSAGE
        Ibi_SynchronizationOffset_Current=0;
        Ibi_SynchronizationOffset_BeginOfFrame=0;
    #endif //MEDIAINFO_IBIUSAGE
    #if MEDIAINFO_IBIUSAGE
        Config_Ibi_Create=false;
        IbiStream=NULL;
    #endif //MEDIAINFO_IBIUSAGE
}

//---------------------------------------------------------------------------
File__Analyze::~File__Analyze ()
{
    //Buffer
    delete[] Buffer_Temp; //Buffer_Temp=NULL;
    delete[] OriginalBuffer;

    //BitStream
    delete BS; //BS=NULL;
    delete BT; //BS=NULL;

    //AES
    #if MEDIAINFO_AES
        delete AES; //AES=NULL;
        delete [] AES_IV; //AES_IV=NULL;
        delete [] AES_Decrypted; //AES_Decrypted=NULL;
    #endif //MEDIAINFO_AES

    //Hash
    #if MEDIAINFO_HASH
        delete Hash; //Hash=NULL;
    #endif //MEDIAINFO_HASH

    #if MEDIAINFO_CONFORMANCE
        delete (conformance_data*)Conformance_Data;
    #endif //MEDIAINFO_CONFORMANCE

    #if MEDIAINFO_IBIUSAGE
        if (!IsSub)
            delete IbiStream; //IbiStream=NULL;
    #endif //MEDIAINFO_IBIUSAGE

    #if MEDIAINFO_TRACE
        delete[] Trace_Strings; //Nodes keep their own reference to the strings
    #endif //MEDIAINFO_TRACE
}

//***************************************************************************
// Open
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Init (int64u File_Size_)
{
    //Preparing
    File_Size=File_Size_;
    Element[0].Next=File_Size;

    //Buffer - Global
    Read_Buffer_Init();

    //Integrity
    if (File_Offset>File_Size)
    {
        Reject();
        return; //There is a problem
    }

    //Jump handling
    if (File_GoTo!=(int64u)-1)
    {
        Open_Buffer_Unsynch();
        File_GoTo=(int64u)-1;
    }

    //Configuring
    if (MediaInfoLib::Config.FormatDetection_MaximumOffset_Get())
        Buffer_TotalBytes_FirstSynched_Max=MediaInfoLib::Config.FormatDetection_MaximumOffset_Get();
    Config->File_ParseSpeed_Set(MediaInfoLib::Config.ParseSpeed_Get(), true);
    EOF_AlreadyDetected=(Config->ParseSpeed>=1.0)?true:false;
    if (Config->File_IsSub_Get())
        IsSub=true;
    #if MEDIAINFO_DEMUX
        if (Demux_Level&1 && !IsSub && Config->Demux_Unpacketize_Get()) //If Demux_Level is Frame
        {
            if (!(Demux_Level&2)) // Special case when a stream is both container and stream: keep it
                Demux_Level=2; //Container
            Demux_UnpacketizeContainer=true;
        }
    #endif //MEDIAINFO_DEMUX
    #if MEDIAINFO_EVENTS
        if (StreamIDs_Size && StreamSource==IsStream)
            StreamIDs[StreamIDs_Size-1]=(int64u)-1;
        if (!IsSub)
        {
            ZtringListList SubFile_IDs;
            SubFile_IDs.Separator_Set(0, EOL);
            SubFile_IDs.Separator_Set(1, __T(","));
            SubFile_IDs.Write(Config->SubFile_IDs_Get());
            if (!SubFile_IDs.empty() && SubFile_IDs.size()<sizeof(StreamIDs)/sizeof(*StreamIDs)-1)
            {
                StreamIDs_Size=1+SubFile_IDs.size();
                StreamIDs[SubFile_IDs.size()]=StreamSource==IsStream?(int64u)-1:StreamIDs[0];
                StreamIDs_Width[SubFile_IDs.size()]=StreamIDs_Width[0];
                ParserIDs[SubFile_IDs.size()]=ParserIDs[0];
                for (size_t Pos=0; Pos<SubFile_IDs.size(); Pos++)
                {
                    StreamIDs[Pos]=SubFile_IDs[Pos](0).To_int64u();
                    StreamIDs_Width[Pos]=SubFile_IDs[Pos](1).To_int8u();
                    ParserIDs[Pos]=SubFile_IDs[Pos](2).To_int8u();
                }
            }
        }
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_IBIUSAGE
        Config_Ibi_Create=Config->Ibi_Create_Get() && Config->ParseSpeed>=1.0;
        if (Config_Ibi_Create && !IsSub && IbiStream==NULL)
            IbiStream=new ibi::stream;
    #endif //MEDIAINFO_IBIUSAGE
    #if MEDIAINFO_ADVANCED
        if (!IsSub && !Config->TimeCode_Dumps && MediaInfoLib::Config.Inform_Get().MakeLowerCase()==__T("timecodexml"))
        {
            Config->TimeCode_Dumps=new map<string, MediaInfo_Config_MediaInfo::timecode_dump>;
            Config->TimeCode_Dumps_Parsed.clear();
            Config->TimeCode_Dumps_Parsed_Start=0;
            Config->TimeCode_Dumps_Parsed_IsPartial=false;
        }
    #endif //MEDIAINFO_ADVANCED
}

void File__Analyze::Open_Buffer_Init (File__Analyze* Sub)
{
    Open_Buffer_Init(Sub, File_Size == (int64u)-1 ? (int64u)-1 : (File_Size - Element_Offset));
}

void File__Analyze::Open_Buffer_Init (File__Analyze* Sub, int64u File_Size_)
{
    //Integrity
    if (Sub==NULL
        #if MEDIAINFO_EVENTS
                || StreamIDs_Size==0
                || StreamIDs_Size>=sizeof(StreamIDs)/sizeof(*StreamIDs)-1
        #endif
                )
        return;

    //Parsing
    #if MEDIAINFO_TRACE
        Sub->Init(Config, nullptr); //The trace of a sub-parser goes in the trace tree of its parent, only the top level parser writes the trace output
    #else //MEDIAINFO_TRACE
        Sub->Init(Config);
    #endif //MEDIAINFO_TRACE
    #if MEDIAINFO_EVENTS
        Sub->ParserIDs[StreamIDs_Size]=Sub->ParserIDs[0];
        Sub->StreamIDs_Width[StreamIDs_Size]=Sub->StreamIDs_Width[0];
        for (size_t Pos=0; Pos<StreamIDs_Size; Pos++)
        {
            Sub->ParserIDs[Pos]=ParserIDs[Pos];
            Sub->StreamIDs[Pos]=StreamIDs[Pos];
            Sub->StreamIDs_Width[Pos]=StreamIDs_Width[Pos];
        }
        Sub->StreamIDs[StreamIDs_Size-1]=Element_Code;
        Sub->StreamIDs_Size=StreamIDs_Size+1;
    #endif //MEDIAINFO_EVENTS
    Sub->IsSub=true;
    Sub->File_Name_WithoutDemux=IsSub?File_Name_WithoutDemux:File_Name;
    Sub->Open_Buffer_Init(File_Size_);
}

void File__Analyze::Open_Buffer_OutOfBand (File__Analyze* Sub, size_t Size)
{
    if (Sub==NULL)
    {
        Skip_XX(Size,                                           "Unknown");
        return;
    }

    //Sub
    Sub->File_GoTo=(int64u)-1;
    Sub->File_Offset=File_Offset+Buffer_Offset+Element_Offset;
    if (Sub->File_Size!=File_Size)
    {
        for (size_t Pos=0; Pos<=Sub->Element_Level; Pos++)
            if (Sub->Element[Pos].Next==Sub->File_Size)
                Sub->Element[Pos].Next=File_Size;
        Sub->File_Size=File_Size;
    }
    #if MEDIAINFO_TRACE
        Sub->Element_Level_Base=Element_Level_Base+Element_Level;
    #endif

    #if MEDIAINFO_DEMUX
        bool Demux_EventWasSent_Save=Config->Demux_EventWasSent;
        Config->Demux_EventWasSent=false;
    #endif //MEDIAINFO_DEMUX
    Sub->Open_Buffer_OutOfBand(Buffer+Buffer_Offset+(size_t)Element_Offset, Size);
    Element_Offset+=Size;
    #if MEDIAINFO_DEMUX
        if (Demux_EventWasSent_Save)
            Config->Demux_EventWasSent=true;
    #endif //MEDIAINFO_DEMUX

    #if MEDIAINFO_TRACE
        Trace_Details_Handling(Sub, Size!=0);
    #endif // MEDIAINFO_TRACE
}
#if MEDIAINFO_TRACE
void File__Analyze::Trace_Details_Handling(File__Analyze* Sub, bool IsFed)
{
    if (Trace_Activated)
    {
        //Element in which the sub-parser is fed, for its elements ended at finalization
        if (IsFed)
        {
            Sub->Trace_Parent_Level=Element_Level;
            Sub->Trace_Parent_Pos=Element[Element_Level].TraceNode.Pos;
        }

        //Details handling
        if ((!Sub->Element[0].TraceNode.Name_Is_Empty() || Sub->Element[Sub->Element_Level].TraceNode.Children.size()) && !Trace_DoNotSave)
        {
            //From Sub
            if (!Sub->Element[0].TraceNode.Name_Is_Empty())
                while (Sub->Element_Level)
                    Sub->Element_End0();

            //Infos of the top level of Sub, which is not shown, are about this node
            if (Sub->Trace_InfosToParent && !Sub->Element_Level)
            {
                auto& Infos=Sub->Element[0].TraceNode.Infos;
                for (size_t i=0; i<Infos.size(); i++)
                    Element[Element_Level].TraceNode.Infos.emplace_back(std::move(Infos[i]));
                Infos.clear();
            }

            //Add Sub to this node, only the elements already ended, the elements not ended yet are added after a next buffer or at finalization
            if (!Sub->Element[0].TraceNode.Name_Is_Empty() || Sub->Element[0].TraceNode.Children.size())
            {
                Element[Element_Level].TraceNode.Add_Child(&Sub->Element[0].TraceNode);
                Sub->Element[0].TraceNode.Init();
            }
        }
        else if (IsFed)
            Element[Element_Level].TraceNode.NoShow = true; //We don't want to show this item because there is no info in it
    }
}

//---------------------------------------------------------------------------
element_details::Element_Node* File__Analyze::Trace_Node_Find(size_t Level, int64u Pos)
{
    //Element still open
    if (!Level || (Level<=Element_Level && Element[Level].TraceNode.Pos==Pos))
        return &Element[Level].TraceNode;

    //Element ended, searched from the deepest open element begun before it
    size_t Open=Level<=Element_Level?Level:(Element_Level+1);
    do
        Open--;
    while (Open && Element[Open].TraceNode.Pos>Pos);
    element_details::Element_Node* Node=&Element[Open].TraceNode;
    for (; Open<Level; Open++)
    {
        //Last child begun before the position, nodes without name (e.g. from a sub-parser) are skipped as their position is not the one of an element
        size_t i=Node->Children.size();
        while (i && (Node->Children[i-1]->Pos>Pos || Node->Children[i-1]->Name_Is_Empty()))
            i--;
        if (!i)
            return NULL;
        Node=Node->Children[i-1];
    }
    return Node->Pos==Pos?Node:NULL;
}
#endif // MEDIAINFO_TRACE
//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Continue (const int8u* ToAdd, size_t ToAdd_Size)
{
    #if MEDIAINFO_HASH
        if (Hash_Only_Offset!=(int64u)-1 && !Config->IsFinishing)
        {
            //Nothing more to parse, the content is read for the hash only and the parser stays as it is
            if (Hash && Hash_Offset>=Hash_Only_Offset && Hash_Offset-Hash_Only_Offset<ToAdd_Size)
            {
                size_t ToAdd_ToHashSize=ToAdd_Size-(size_t)(Hash_Offset-Hash_Only_Offset);
                Hash->Update(ToAdd+ToAdd_Size-ToAdd_ToHashSize, ToAdd_ToHashSize);
                Hash_Offset+=ToAdd_ToHashSize;
            }
            Hash_Only_Offset+=ToAdd_Size;
            Hash_Fill();
            if (!Hash)
                Hash_Only_Offset=(int64u)-1;
            return;
        }
        Hash_Only_Offset=(int64u)-1;
        const int64u Reader_Offset=File_Offset+Buffer_Size+ToAdd_Size; //Offset of the next data from the reader
    #endif //MEDIAINFO_HASH

    Open_Buffer_Continue_Parse(ToAdd, ToAdd_Size);

    #if MEDIAINFO_HASH
        if (Hash)
        {
            Hash_Fill();
            Hash_ReadUpToFileEnd(Reader_Offset);
        }
    #endif //MEDIAINFO_HASH
}

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Continue_Parse (const int8u* ToAdd, size_t ToAdd_Size)
{
    //Deleyed events
    #if MEDIAINFO_DEMUX
        if (Config->Events_Delayed_CurrentSource)
        {
            File__Analyze* Temp=Config->Events_Delayed_CurrentSource;
            Config->Events_Delayed_CurrentSource=NULL;
            Config->Event_Accepted(Temp);
            if (Config->Events_Delayed_CurrentSource)
                return;
        }
    #endif //MEDIAINFO_DEMUX

    if (ToAdd_Size && IsSub) //A block is a container packet, the reads of a top-level parser are not blocks
    {
        Frame_Count_InThisBlock=0;
        Field_Count_InThisBlock=0;
    }

    //Hash
    #if MEDIAINFO_HASH
        if (ToAdd_Size)
        {
            if (!IsSub && !Buffer_Temp_Size && File_Offset==Config->File_Current_Offset && Hash_Offset<=File_Offset && Config->File_Hash_Get().to_ulong()) //Not when the start of the file is read again, its hash continues or is already done
            {
                delete Hash; Hash=new HashWrapper(Config->File_Hash_Get().to_ulong());
            }
            if (Hash)
            {
                if (File_Offset+Buffer_Size==Hash_Offset)
                {
                    Hash->Update(ToAdd, ToAdd_Size);
                    Hash_Offset+=ToAdd_Size;
                }
                else if (Hash_Offset>File_Offset+Buffer_Size && Hash_Offset<File_Offset+Buffer_Size+ToAdd_Size)
                {
                    size_t ToAdd_ToHashSize=(size_t)(File_Offset+Buffer_Size+ToAdd_Size-Hash_Offset);
                    Hash->Update(ToAdd+ToAdd_Size-ToAdd_ToHashSize, ToAdd_ToHashSize);
                    Hash_Offset+=ToAdd_ToHashSize;
                }
            }
        }
    #endif //MEDIAINFO_HASH

    //AES
    #if MEDIAINFO_AES
        if (ToAdd_Size)
        {
            if (!IsSub && !Buffer_Temp_Size && File_Offset==Config->File_Current_Offset
             && Config->Encryption_Format_Get()==Encryption_Format_Aes
             && Config->Encryption_Key_Get().size()==16
             && Config->Encryption_Method_Get()==Encryption_Method_Segment
             && Config->Encryption_Mode_Get()==Encryption_Mode_Cbc
             && Config->Encryption_Padding_Get()==Encryption_Padding_Pkcs7
             && Config->Encryption_InitializationVector_Get()=="Sequence number")
            {
                delete AES; AES=new AESdecrypt;
                AES->key128((const unsigned char*)Config->Encryption_Key_Get().c_str());
                delete[] AES_IV; AES_IV=new int8u[16];
                int128u2BigEndian(AES_IV, int128u((int64u)Config->File_Names_Pos-1));
            }
            if (AES)
            {
                if (ToAdd_Size%16 || ToAdd_Size>0x7FFFFFFF)
                {
                    Reject();
                    return;
                }
                if (AES_Decrypted_Size<ToAdd_Size)
                {
                    delete [] AES_Decrypted; AES_Decrypted=new int8u[ToAdd_Size];
                    AES_Decrypted_Size=ToAdd_Size;
                }
                if (AES->cbc_decrypt(ToAdd, AES_Decrypted, (int)ToAdd_Size, AES_IV))
                {
                    Reject();
                    return;
                }
                if (File_Offset+Buffer_Size+ToAdd_Size>=Config->File_Current_Size)
                {
                    int8u LastByte=AES_Decrypted[ToAdd_Size-1];
                    bool InvalidPadding=!LastByte || LastByte>16;
                    for (size_t i=0; i<16; i++)
                        InvalidPadding|=(i<LastByte) & (AES_Decrypted[ToAdd_Size-1-i]!=LastByte);
                    if (InvalidPadding || LastByte>Config->File_Current_Size
                     || (Config->File_Names_Pos && Config->File_Names_Pos-1<Config->File_Sizes.size()
                      && LastByte>Config->File_Sizes[Config->File_Names_Pos-1]))
                    {
                        Reject();
                        return;
                    }
                    ToAdd_Size-=LastByte;
                    if (Config->File_Names_Pos && Config->File_Names_Pos-1<Config->File_Sizes.size())
                        Config->File_Sizes[Config->File_Names_Pos-1]-=LastByte;
                    Config->File_Current_Size-=LastByte;
                }
                ToAdd=AES_Decrypted;
            }
        }
    #endif //MEDIAINFO_AES

    //Integrity
    if (Status[IsFinished])
        return;
    //{File F; F.Open(Ztring(__T("d:\\direct"))+Ztring::ToZtring((size_t)this, 16), File::Access_Write_Append); F.Write(ToAdd, ToAdd_Size);}

    //Demand to go elsewhere
    if (File_GoTo!=(int64u)-1)
    {
        if (File_GoTo<File_Offset)
            return; //Seek must be done before
        if (File_GoTo>=File_Offset+ToAdd_Size)
        {
            File_Offset+=ToAdd_Size;
            return; //No need of this piece of data
        }
    }

    if (Buffer_Temp_Size) //There is buffered data from before
    {
        //Allocating new buffer if needed
        if (Buffer_Temp_Size+ToAdd_Size>Buffer_Temp_Size_Max)
        {
            int8u* Old=Buffer_Temp;
            size_t Buffer_Temp_Size_Max_ToAdd=ToAdd_Size>32768?ToAdd_Size:32768;
            if (Buffer_Temp_Size_Max_ToAdd<Buffer_Temp_Size_Max) Buffer_Temp_Size_Max_ToAdd=Buffer_Temp_Size_Max;
            Buffer_Temp_Size_Max+=Buffer_Temp_Size_Max_ToAdd;
            Buffer_Temp=new int8u[Buffer_Temp_Size_Max];
            memcpy_Unaligned_Unaligned(Buffer_Temp, Old, Buffer_Temp_Size);
            delete[] Old; //Old=NULL;
        }

        //Copying buffer
        if (ToAdd_Size>0)
        {
            memcpy_Unaligned_Unaligned(Buffer_Temp+Buffer_Temp_Size, ToAdd, ToAdd_Size);
            Buffer_Temp_Size+=ToAdd_Size;
        }

        //Buffer
        Buffer=Buffer_Temp;
        Buffer_Size=Buffer_Temp_Size;
    }
    else
    {
        Buffer=ToAdd;
        Buffer_Size=ToAdd_Size;
    }
    Buffer_AddedBytes+=ToAdd_Size;

    //Preparing
    Trusted=(Buffer_Size>2*8*1024?Buffer_Size/8/1024:2)*Trusted_Multiplier; //Never less than 2 acceptable errors
    if (!MustSynchronize)
        Element[Element_Level].UnTrusted=false;

    //Demand to go elsewhere
    if (File_GoTo!=(int64u)-1)
    {
        //The needed offset is in the new buffer
        Buffer_Offset+=(size_t)(File_GoTo-File_Offset);
        File_GoTo=(int64u)-1;
    }

    //Parsing
    if (!IsSub)
    {
        if (Config->File_Size && Config->File_Size!=(int64u)-1)
            Config->State_Set(((float)Buffer_TotalBytes)/Config->File_Size);
        else if (Config->File_Names.size()>1)
            Config->State_Set(((float)Config->File_Names_Pos)/Config->File_Names.size());
    }
    if (Buffer_Size>=Buffer_MinimumSize || File_Offset+Buffer_Size==File_Size) //Parsing only if we have enough buffer
    {
        SubStream_IsEnding=SubStream_IsEnding && File_Offset+Buffer_Size>=File_Size;
        while (Open_Buffer_Continue_Loop());
        SubStream_IsEnding=false;
    }

    //Hash
    #if MEDIAINFO_HASH
        Hash_Fill();
    #endif //MEDIAINFO_HASH

    //Should parse again?
    if (((File_GoTo==File_Size && File_Size!=(int64u)-1) || (File_GoTo==(int64u)-1 && File_Offset+Buffer_Offset>=File_Size))
        && !Config->File_IsGrowing
       #if MEDIAINFO_DEMUX
         && !Config->Demux_EventWasSent
        #endif //MEDIAINFO_DEMUX
         )
    {
        BookMark_Get();
        if (File_GoTo==File_Size)
        {
            File_GoTo=(int64u)-1;
            Element[Element_Level].WaitForMoreData=false; //We must finalize the details, as Buffer_Clear() does for a jump elsewhere
            ForceFinish();
        }
    }

    //Demand to go elsewhere
    if (File_GoTo!=(int64u)-1)
    {
        if (Config->File_IsSeekable_Get() || Config->File_IsForwardOnly) //Forward only: the next data is after this buffer, skipped up to a jump forward
        {
            if (File_GoTo>=File_Size)
                File_GoTo=File_Size;
            Buffer_Clear();
        }
        else
            File_Offset+=Buffer_Offset;

        return;
    }
    if (Buffer_Offset>=Buffer_Size)
    {
        if (Buffer_Offset>Buffer_Size)
            File_GoTo=File_Offset+Buffer_Offset;
        bool IsComplete=Element[Element_Level].IsComplete;
        Buffer_Clear();
        if (File_GoTo==(int64u)-1)
            Element[Element_Level].IsComplete=IsComplete; //The data continues in the next buffer, no jump to finalize the details for
        return;
    }

    //A rejected parser does not parse the next data, the data not used is not kept (e.g. a candidate format on a big buffer)
    if (Status[IsFinished] && !Status[IsAccepted])
    {
        Buffer_Clear();
        return;
    }

    //Buffer handling
    if (Buffer_Size && Buffer_Offset<=Buffer_Size) //all is not used
    {
        if (Buffer_Temp_Size==0) //If there was no copy
        {
            #if MEDIAINFO_DEMUX
            if (!IsSub && Config->Demux_EventWasSent && Config->File_Buffer_Repeat_IsSupported && Buffer_Offset==0) //If there was no byte consumed
            {
                Config->File_Buffer_Repeat=true;
            }
            else
            #endif //MEDIAINFO_DEMUX
            {
                if (Buffer_Temp!=NULL && Buffer_Temp_Size_Max<Buffer_Size-Buffer_Offset)
                {
                    delete[] Buffer_Temp; Buffer_Temp=NULL; Buffer_Temp_Size=0; Buffer_Temp_Size_Max=0;
                }
                if (Buffer_Temp==NULL)
                {
                    size_t Buffer_Temp_Size_Max_ToAdd=Buffer_Size-Buffer_Offset>32768?Buffer_Size-Buffer_Offset:32768;
                    if (Buffer_Temp_Size_Max_ToAdd<Buffer_Temp_Size_Max) Buffer_Temp_Size_Max_ToAdd=Buffer_Temp_Size_Max;
                    Buffer_Temp_Size_Max=Buffer_Temp_Size_Max_ToAdd;
                    Buffer_Temp=new int8u[Buffer_Temp_Size_Max];
                }
                Buffer_Temp_Size=Buffer_Size-Buffer_Offset;
                memcpy_Unaligned_Unaligned(Buffer_Temp, Buffer+Buffer_Offset, Buffer_Temp_Size);
            }
        }
        else if (Buffer_Offset) //Already a copy, just moving it
        {
            std::memmove(Buffer_Temp, Buffer_Temp+Buffer_Offset, Buffer_Size-Buffer_Offset);
            Buffer_Temp_Size=Buffer_Size-Buffer_Offset;
        }
    }
    else if (Buffer_Temp_Size)
        Buffer_Temp_Size=0;

    //Reserving unused data
    if ((int64u)-1-Buffer_Offset<File_Offset) //In case of unknown filesize, File_Offset may be (int64u)-1
        Buffer_Offset=(size_t)((int64u)-1-File_Offset);
    if (Buffer_Offset)
    {
        if (Buffer_Offset>=FrameInfo.Buffer_Offset_End && (FrameInfo_Next.DTS!=(int64u)-1 || FrameInfo_Next.PTS!=(int64u)-1))
        {
            if (FrameInfo_Next.DTS==(int64u)-1)
                FrameInfo_Next.DTS=FrameInfo.DTS; //Only PTS from the container, the DTS computed by the parser goes on
            FrameInfo=FrameInfo_Next;
            FrameInfo_Next=frame_info();
        }

        float64 Ratio=1;
        if (OriginalBuffer)
        {
            Ratio=((float64)OriginalBuffer_Size)/Buffer_Size;
            size_t Temp_Size=(size_t)float64_int64s(((float64)Buffer_Offset)*Ratio);

            OriginalBuffer_Size-=Temp_Size;
            memmove(OriginalBuffer, OriginalBuffer+Buffer_Offset, OriginalBuffer_Size);
        }

        Buffer_Size-=Buffer_Offset;
        File_Offset+=Buffer_Offset;
        if (Buffer_Offset_Temp>=Buffer_Offset)
            Buffer_Offset_Temp-=Buffer_Offset;
        if (FrameInfo.Buffer_Offset_End!=(int64u)-1 && FrameInfo.Buffer_Offset_End>=Buffer_Offset)
            FrameInfo.Buffer_Offset_End-=Buffer_Offset;
        if (FrameInfo_Next.Buffer_Offset_End!=(int64u)-1 && FrameInfo_Next.Buffer_Offset_End>=Buffer_Offset)
            FrameInfo_Next.Buffer_Offset_End-=Buffer_Offset;
        if (!Offsets_Buffer.empty())
        {
            if (Offsets_Buffer.size()>=2 && Offsets_Buffer.size()%2==0 && Offsets_Buffer[0]==Offsets_Buffer[1])
            {
                size_t Pos=Offsets_Buffer.size()-2;
                do
                {
                    if (Offsets_Buffer[Pos]>Buffer_Offset)
                    {
                        Offsets_Buffer[Pos]-=Buffer_Offset;
                        Offsets_Buffer[Pos+1]-=Buffer_Offset;
                    }
                    else
                    {
                        Offsets_Stream[Pos]+=float64_int64s(Buffer_Offset*Ratio/2)-Offsets_Buffer[Pos];
                        Offsets_Stream[Pos+1]+=float64_int64s(Buffer_Offset*Ratio/2)-Offsets_Buffer[Pos+1];
                        Offsets_Buffer[Pos]=0;
                        Offsets_Buffer[Pos+1]=0;
                        Offsets_Buffer.erase(Offsets_Buffer.begin(), Offsets_Buffer.begin()+Pos);
                        Offsets_Stream.erase(Offsets_Stream.begin(), Offsets_Stream.begin()+Pos);
                        if (Offsets_Pos!=(size_t)-1 && Pos)
                        {
                            if (Pos<Offsets_Pos)
                                Offsets_Pos-=Pos;
                            else
                                Offsets_Pos=0;
                        }
                        break;
                    }
                    if (Pos==0)
                        break;
                    Pos-=2;
                }
                while (Pos);
            }
            else
            {
                size_t Pos=Offsets_Buffer.size()-1;
                do
                {
                    if (Offsets_Buffer[Pos]>Buffer_Offset*Ratio)
                        Offsets_Buffer[Pos]-=float64_int64s(Buffer_Offset*Ratio);
                    else
                    {
                        Offsets_Stream[Pos]+=float64_int64s(Buffer_Offset*Ratio)-Offsets_Buffer[Pos];
                        Offsets_Buffer[Pos]=0;
                        Offsets_Buffer.erase(Offsets_Buffer.begin(), Offsets_Buffer.begin()+Pos);
                        Offsets_Stream.erase(Offsets_Stream.begin(), Offsets_Stream.begin()+Pos);
                        if (Offsets_Pos!=(size_t)-1 && Pos)
                        {
                            if (Pos<Offsets_Pos)
                                Offsets_Pos-=Pos;
                            else
                                Offsets_Pos=0;
                        }
                        break;
                    }
                    if (Pos==0)
                        break;
                    Pos--;
                }
                while (Pos);
            }
        }

        Buffer_Offset=0;
    }

    //Is it OK?
    if (Buffer_Size>Buffer_MaximumSize)
    {
        ForceFinish();
        return;
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_HASH
void File__Analyze::Hash_Fill ()
{
    if (!Hash || Hash_Offset<Config->File_Current_Size || !Status[IsAccepted])
        return;

    for (size_t Hash_Pos=0; Hash_Pos<HashWrapper::HashFunction_Max; ++Hash_Pos)
    {
        string Hash_Name(HashWrapper::Name((HashWrapper::HashFunction)Hash_Pos));
        Ztring Temp;
        Temp.From_UTF8(Hash->Generate((HashWrapper::HashFunction)Hash_Pos));
        string HashPos=Config->File_Names.size()>1?("Source_List_"+Hash_Name+"_Generated"):(Hash_Name+"_Generated");
        if (Config->File_Names_Pos<=1 && !Retrieve_IsEmpty(Stream_General, 0, HashPos.c_str()) && Retrieve(Stream_General, 0, HashPos.c_str())==Temp)
            Clear(Stream_General, 0, HashPos.c_str());
        Fill(Stream_General, 0, HashPos.c_str(), Temp);
        if (Config->File_Names_Pos<=1)
            Fill_SetOptions(Stream_General, 0, HashPos.c_str(), "N NT");
    }

    delete Hash; Hash=NULL;
}
#endif //MEDIAINFO_HASH

//---------------------------------------------------------------------------
// When the reader has nothing more for the parser (parsing finished, end of the file, jump to the end of the file or after it), the content
// not yet in the hash is read for the hash only, the parser stays as it is; Hash_Only_Offset is the offset of the next data from the reader
#if MEDIAINFO_HASH
void File__Analyze::Hash_ReadUpToFileEnd (int64u Reader_Offset)
{
    if (!Hash || IsSub || Config->IsFinishing || !Status[IsAccepted] || File_Size==(int64u)-1 || Hash_Offset>=File_Size
     || Config->File_IsGrowing
     #if MEDIAINFO_DEMUX
        || Config->Demux_EventWasSent
     #endif //MEDIAINFO_DEMUX
     || Config->File_Names.size()>1) //Sequence of files: only the files parsed are in the list of hashes
        return;

    if (!Status[IsFinished])
    {
        const bool IsSeek=File_GoTo!=(int64u)-1 && Config->File_IsSeekable_Get() && !(File_GoTo>=File_Offset && File_GoTo<File_Offset+0x10000); //Same as in MediaInfo_Internal::Open_Buffer_Continue_GoTo_Get()
        if (IsSeek?(File_GoTo<File_Size):(Reader_Offset<File_Size))
            return; //More data for the parser
    }
    if (Hash_Offset!=Reader_Offset && !Config->File_IsSeekable_Get())
        return; //Content skipped by a jump
    Hash_Only_Offset=Reader_Offset;
}
#endif //MEDIAINFO_HASH

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Continue (File__Analyze* Sub, const int8u* ToAdd, size_t ToAdd_Size, bool IsNewPacket, float64 Ratio)
{
    if (Sub==NULL)
        return;

    //Sub
    Sub->SubStream_IsEnding=!ToAdd_Size && Sub->Buffer_Size && Sub->File_Offset+Sub->Buffer_Size!=File_Offset+Buffer_Offset+Element_Offset;
    const bool Sub_StreamEnds=!ToAdd_Size && Sub!=this && Sub->Buffer_Size && File_Offset+Buffer_Offset+Element_Offset>=File_Size;
    if (Sub_StreamEnds) //The data held by the sub-parser keeps its offset, its end is the end of the stream
    {
        int64u End=Sub->File_Offset+Sub->Buffer_Size;
        for (size_t Pos=0; Pos<=Sub->Element_Level; Pos++)
            if (Sub->Element[Pos].Next==Sub->File_Size)
                Sub->Element[Pos].Next=End;
        Sub->File_Size=End;
        if (!Sub->MustAdaptSubOffsets)
            Sub->File_GoTo=(int64u)-1;
    }
    else
    {
        if (Sub->MustAdaptSubOffsets) {
            auto NewOffset = File_Offset + Buffer_Offset + Element_Offset;
            auto OldOffset = Sub->File_Offset + Sub->Buffer_Size;
            auto DiffOffset = NewOffset - OldOffset;
            for (size_t i = 0; i <= Sub->Element_Level; i++)
                Sub->Element[i].Next += DiffOffset;
            if (Sub->File_GoTo != (int64u)-1)
                Sub->File_GoTo += DiffOffset; //Data skipped after the end of the previous chunk (e.g. an element bigger than the chunk) continues to be skipped in this chunk
        }
        else
            Sub->File_GoTo=(int64u)-1;
        Sub->File_Offset=File_Offset+Buffer_Offset+Element_Offset;
        if (Sub->File_Size!=File_Size)
        {
            for (size_t Pos=0; Pos<=Sub->Element_Level; Pos++)
                if (Sub->Element[Pos].Next==Sub->File_Size)
                    Sub->Element[Pos].Next=File_Size;
            Sub->File_Size=File_Size;
        }
    }
    Sub->Element[0].IsComplete=Element[Element_Level].IsComplete;
    #if MEDIAINFO_TRACE
        Sub->Element_Level_Base=Element_Level_Base+Element_Level;
    #endif

    //{File F; F.Open(Ztring(__T("d:\\direct"))+Ztring::ToZtring((size_t)this, 16), File::Access_Write_Append); F.Write(ToAdd, ToAdd_Size);}

    //Adaptating File_Offset
    if (!Sub_StreamEnds && Sub!=this && Sub->Buffer_Size<=Sub->File_Offset)
        Sub->File_Offset-=Sub->Buffer_Size;

    //Parsing
    Sub->PES_FirstByte_IsAvailable=PES_FirstByte_IsAvailable;
    Sub->PES_FirstByte_Value=PES_FirstByte_Value;
    if (IsNewPacket && ToAdd_Size)
    {
        if (Offsets_Stream.empty())
        {
            Sub->Offsets_Stream.push_back(File_Offset+float64_int64s((Buffer_Offset+Element_Offset)*Ratio));
            Sub->Offsets_Buffer.push_back(Sub->Buffer_Size);
        }
        else
        {
            if (Offsets_Buffer[0]>=Buffer_Offset-Header_Size && (Sub->Offsets_Stream.empty() || Sub->Offsets_Stream[Sub->Offsets_Stream.size()-1]+Sub->Buffer_Size-Sub->Offsets_Buffer[Sub->Offsets_Stream.size()-1]!=Offsets_Stream[0]))
            {
                if ((Buffer_Offset-Header_Size)*Ratio<Offsets_Buffer[0])
                {
                    Sub->Offsets_Stream.push_back(Offsets_Stream[0]);
                    Sub->Offsets_Buffer.push_back((Sub->OriginalBuffer_Size?Sub->OriginalBuffer_Size:Sub->Buffer_Size)+Offsets_Buffer[0]-(Buffer_Offset+Element_Offset));
                }
                else
                {
                    Sub->Offsets_Stream.push_back(Offsets_Stream[0]+Buffer_Offset+Element_Offset-Offsets_Buffer[0]);
                    Sub->Offsets_Buffer.push_back(Sub->OriginalBuffer_Size?Sub->OriginalBuffer_Size:Sub->Buffer_Size);
                }
            }
            for (size_t Pos=1; Pos<Offsets_Stream.size(); Pos++)
                if (Offsets_Buffer[Pos]>=Buffer_Offset+Element_Offset && Offsets_Buffer[Pos]<Buffer_Offset+Element_Size)
                {
                    if ((Buffer_Offset-Header_Size)*Ratio<Offsets_Buffer[Pos])
                    {
                        Sub->Offsets_Stream.push_back(Offsets_Stream[Pos]);
                        Sub->Offsets_Buffer.push_back((Sub->OriginalBuffer_Size?Sub->OriginalBuffer_Size:Sub->Buffer_Size)+Offsets_Buffer[Pos]-(Buffer_Offset+Element_Offset));
                    }
                    else
                    {
                        Sub->Offsets_Stream.push_back(Offsets_Stream[Pos]+Buffer_Offset+Element_Offset-Offsets_Buffer[Pos]);
                        Sub->Offsets_Buffer.push_back(Sub->OriginalBuffer_Size?Sub->OriginalBuffer_Size:Sub->Buffer_Size);
                    }
                }
        }
    }

    if (Ratio!=1)
    {
        if (Sub->OriginalBuffer_Size+Element_Size-Element_Offset>Sub->OriginalBuffer_Capacity)
        {
            int8u* Temp=Sub->OriginalBuffer;
            Sub->OriginalBuffer_Capacity=(size_t)(Sub->OriginalBuffer_Size+Element_Size-Element_Offset);
            Sub->OriginalBuffer=new int8u[Sub->OriginalBuffer_Capacity];
            if (Temp)
            {
                memcpy_Unaligned_Unaligned(Sub->OriginalBuffer, Temp, Sub->OriginalBuffer_Size);
                delete[] Temp;
            }
        }
        memcpy_Unaligned_Unaligned(Sub->OriginalBuffer+Sub->OriginalBuffer_Size, Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)(Element_Size-Element_Offset));
        Sub->OriginalBuffer_Size+=(size_t)(Element_Size-Element_Offset);
    }

    #if MEDIAINFO_ADVANCED2
        if (Frequency_c)
            Sub->Frequency_c=Frequency_c;
    #endif //MEDIAINFO_ADVANCED2
    if (Sub->FrameInfo.DTS!=(int64u)-1 || Sub->FrameInfo.PTS!=(int64u)-1)
        Sub->FrameInfo.Buffer_Offset_End=Sub->Buffer_Offset+Sub->Buffer_Size+ToAdd_Size;
    else if (Sub->FrameInfo_Previous.DTS!=(int64u)-1 || Sub->FrameInfo_Previous.PTS!=(int64u)-1)
        Sub->FrameInfo_Previous.Buffer_Offset_End=Sub->Buffer_Offset+Sub->Buffer_Size+ToAdd_Size;
    if (Sub->FrameInfo_Previous.DTS!=(int64u)-1 || Sub->FrameInfo_Previous.PTS!=(int64u)-1)
    {
        Sub->FrameInfo_Next=Sub->FrameInfo;
        Sub->FrameInfo=Sub->FrameInfo_Previous;
        Sub->FrameInfo_Previous=frame_info();

        Sub->Frame_Count_Previous=Sub->Frame_Count;
        Sub->Field_Count_Previous=Sub->Field_Count;
    }
     if (Frame_Count_NotParsedIncluded!=(int64u)-1)
         Sub->Frame_Count_NotParsedIncluded=Frame_Count_NotParsedIncluded;
    #if MEDIAINFO_DEMUX
        bool Demux_EventWasSent_Save=Config->Demux_EventWasSent;
        Config->Demux_EventWasSent=false;
    #endif //MEDIAINFO_DEMUX
    Sub->Open_Buffer_Continue(ToAdd, ToAdd_Size);
    Sub->SubStream_IsEnding=false;
    #if MEDIAINFO_DEMUX
        if (Demux_EventWasSent_Save)
            Config->Demux_EventWasSent=true;
    #endif //MEDIAINFO_DEMUX
    if (Sub->Buffer_Size)
    {
        Sub->FrameInfo_Previous=Sub->FrameInfo;
        Sub->FrameInfo=Sub->FrameInfo_Next;
        Sub->FrameInfo_Next=frame_info();
    }

    #if MEDIAINFO_TRACE
        Trace_Details_Handling(Sub, ToAdd_Size!=0);
    #endif //MEDIAINFO_TRACE
}

//---------------------------------------------------------------------------
bool File__Analyze::Open_Buffer_Continue_Loop ()
{
    //Header
    if (MustParseTheHeaderFile)
    {
        if (!FileHeader_Manage())
            return false; //Wait for more data
        if (Status[IsFinished] || File_GoTo!=(int64u)-1)
            return false; //Finish
    }

    //Parsing specific
    Element_Offset=0;
    Element_Size=Buffer_Size-Buffer_Offset;
    Element[Element_Level].WaitForMoreData=false;
    Read_Buffer_Continue();
    if (Element_IsWaitingForMoreData())
    {
        Buffer_TotalBytes+=Buffer_Offset;
        return false; //Wait for more data
    }
    if (sizeof(size_t)<sizeof(int64u) && Buffer_Offset+Element_Offset>=(int64u)(size_t)-1)
        GoTo(File_Offset+Buffer_Offset+Element_Offset);
    else
        Buffer_Offset+=(size_t)Element_Offset;
    if ((Status[IsFinished] && !ShouldContinueParsing) || Buffer_Offset>Buffer_Size || File_GoTo!=(int64u)-1)
    {
        Buffer_TotalBytes+=Buffer_Offset;
        return false; //Finish
    }
    #if MEDIAINFO_DEMUX
        if (Config->Demux_EventWasSent)
        {
            Buffer_TotalBytes+=Buffer_Offset;
            return false;
        }
    #endif //MEDIAINFO_DEMUX

    //Parsing;
    while (Buffer_Offset<Buffer_Size)
        if (!Buffer_Parse())
            break;
    Buffer_TotalBytes+=Buffer_Offset;

    //Handling of File_GoTo with already buffered data
    if (File_GoTo!=(int64u)-1 && File_GoTo>=File_Offset && File_GoTo<File_Offset+Buffer_Size)
    {
        if (Buffer_Temp_Size==0) //If there was no copy
        {
            Buffer_Temp_Size=(size_t)(File_Offset+Buffer_Size-File_GoTo);
            if (Buffer_Temp!=NULL && Buffer_Temp_Size_Max<Buffer_Temp_Size)
            {
                delete[] Buffer_Temp; Buffer_Temp=NULL; Buffer_Temp_Size=0; Buffer_Temp_Size_Max=0;
            }
            if (Buffer_Temp==NULL)
            {
                size_t Buffer_Temp_Size_Max_ToAdd=Buffer_Temp_Size>32768?Buffer_Temp_Size:32768;
                if (Buffer_Temp_Size_Max_ToAdd<Buffer_Temp_Size_Max) Buffer_Temp_Size_Max_ToAdd=Buffer_Temp_Size_Max;
                Buffer_Temp_Size_Max=Buffer_Temp_Size_Max_ToAdd;
                Buffer_Temp=new int8u[Buffer_Temp_Size_Max];
            }
            memcpy_Unaligned_Unaligned(Buffer_Temp, Buffer+Buffer_Size-Buffer_Temp_Size, Buffer_Temp_Size);
        }
        else //Already a copy, just moving it
        {
            Buffer_Temp_Size=(size_t)(File_Offset+Buffer_Size-File_GoTo);
            std::memmove(Buffer_Temp, Buffer+Buffer_Size-Buffer_Temp_Size, Buffer_Temp_Size);
        }
        File_Offset+=Buffer_Size-Buffer_Temp_Size;
        Buffer=Buffer_Temp;
        Buffer_Offset=0;
        Buffer_Size=Buffer_Temp_Size;
        File_GoTo=(int64u)-1;

        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent)
                return false;
        #endif //MEDIAINFO_DEMUX

        return true;
    }

    #if MEDIAINFO_DEMUX
        if (Config->Demux_EventWasSent)
            return false;
    #endif //MEDIAINFO_DEMUX

    //Elements ending with this buffer are ended now instead of at the next buffer or at finalization,
    //so the trace of a sub-parser taken by its parent parser after this buffer has them complete
    if (IsSub)
        while (Element_Level>0 && File_Offset+Buffer_Offset>=Element[Element_Level].Next)
            Element_End0();

    //Parsing specific
    Read_Buffer_AfterParsing();

    //Jumping to the end of the file if needed
    if (!IsSub && !EOF_AlreadyDetected && Config->ParseSpeed<1 && Count_Get(Stream_General))
    {
        Element[Element_Level].WaitForMoreData=false;
        Detect_EOF();
        if ((File_GoTo!=(int64u)-1 && File_GoTo>File_Offset+Buffer_Offset) || (Status[IsFinished] && !ShouldContinueParsing))
        {
            EOF_AlreadyDetected=true;
            return false;
        }
    }

    return false;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_SEEK
size_t File__Analyze::Open_Buffer_Seek (size_t Method, int64u Value, int64u ID)
{
    #if MEDIAINFO_DEMUX
        Config->Demux_EventWasSent=false;
    #endif //MEDIAINFO_DEMUX

    size_t ToReturn=Read_Buffer_Seek(Method, Value, ID);

    if (File_GoTo!=(int64u)-1)
        Buffer_Clear();

    return ToReturn;
}
#endif //MEDIAINFO_SEEK

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Position_Set (int64u File_Offset_)
{
    if (File_Offset_==(int64u)-1)
        return;

    #if MEDIAINFO_HASH
        if (Hash_Only_Offset!=(int64u)-1)
        {
            Hash_Only_Offset=File_Offset_; //Seek of the read for the hash only
            return;
        }
    #endif //MEDIAINFO_HASH

    File_Offset=File_Offset_-Buffer_Temp_Size;
    File_GoTo=(int64u)-1;
}

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Size_Set (int64u File_Size_)
{
    if (File_Size!=(int64u)-1 || File_Size_==(int64u)-1)
        return; //Only an unknown size becoming known during the parsing (e.g. end of stdin), without the new initialization of Open_Buffer_Init()

    for (size_t Pos=0; Pos<=Element_Level; Pos++)
        if (Element[Pos].Next==File_Size)
            Element[Pos].Next=File_Size_;
    File_Size=File_Size_;
    if (!IsSub && Count_Get(Stream_General) && Retrieve_IsEmpty(Stream_General, 0, General_FileSize))
    {
        Fill(Stream_General, 0, General_FileSize, File_Size);
        if (Status[IsFinished]) //Size known after the end of the parsing (e.g. stdin read to its end), the values derived from it are filled again
        {
            Streams_Finish_StreamOnly();
            Streams_Finish_InterStreams();
            Streams_Finish_StreamOnly();
            Streams_Finish_HumanReadable_Prepare();
        }
    }
}

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_CheckFileModifications()
{
    Read_Buffer_CheckFileModifications();
}

//---------------------------------------------------------------------------
#if MEDIAINFO_ADVANCED2
void File__Analyze::Open_Buffer_SegmentChange ()
{
    Read_Buffer_SegmentChange();
}
#endif //MEDIAINFO_ADVANCED2

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Unsynch ()
{
    Status[IsFinished]=false;
    Config->IsFinishing=false;
    FrameInfo=frame_info();
    FrameInfo_Previous=frame_info();
    FrameInfo_Next=frame_info();
    Frame_Count_NotParsedIncluded=Unsynch_Frame_Count;
    Unsynch_Frame_Count=(int64u)-1;
    PTS_End=0;
    DTS_End=0;
    #if MEDIAINFO_DEMUX
        Demux_IntermediateItemFound=true;
        Demux_Offset=0;
        Demux_TotalBytes=Buffer_TotalBytes;
        Config->Demux_EventWasSent=false;
    #endif //MEDIAINFO_DEMUX

    //Clearing duration
    if (Synched)
    {
        for (size_t StreamKind=(size_t)Stream_General; StreamKind<(size_t)Stream_Menu; StreamKind++)
        {
            size_t StreamPos_Count=Count_Get((stream_t)StreamKind);
            for (size_t StreamPos=0; StreamPos<StreamPos_Count; StreamPos++)
                Clear((stream_t)StreamKind, StreamPos, Fill_Parameter((stream_t)StreamKind, Generic_Duration));
        }
    }

    //if (Synched)
    if (!MustSynchronize || File_Offset_FirstSynched!=(int64u)-1) //Synched at least once
    {
        Synched=false;
        UnSynched_IsNotJunk=true;
        NextCode_Clear();
        Read_Buffer_Unsynched();
        Ibi_Read_Buffer_Unsynched();
    }
    Buffer_Clear();

    //Some default values
    if (StreamSource==IsStream && File_GoTo==0)
    {
        FrameInfo.DTS=0;
        Frame_Count_NotParsedIncluded=0;
    }

    #if MEDIAINFO_ADVANCED2
    PTSb=NoTs;
    DTSb=NoTs;
    #endif //MEDIAINFO_ADVANCED2
}

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Update ()
{
    if (Status[IsAccepted])
        Streams_Update();

    Status[File__Analyze::IsUpdated]=false;
    for (size_t Pos=File__Analyze::User_16; Pos<File__Analyze::User_16+16; Pos++)
        Status[Pos]=false;
}

//---------------------------------------------------------------------------
void File__Analyze::Open_Buffer_Finalize (bool NoBufferModification)
{
    //Indication to the parser that this is finishing
    if (!NoBufferModification && !Config->IsFinishing)
    {
        Config->IsFinishing=true;
        File_Size_Real=File_Size;
        File_Size=File_Offset+Buffer_Size;
        if (Element[0].Next==(int64u)-1 && !IsSub) //Unknown end of the elements (file size unknown when the parsing started): the end of the data is the end of the elements, as with a known size
            Element[0].Next=File_Size;
        Open_Buffer_Continue((const int8u*)NULL, 0);
        if (File_Size_Real!=(int64u)-1 || IsSub) //Unknown file size: the end of the data is kept as file size for finishing, except for a sub-parser (its container may give only a part of its stream)
            File_Size=File_Size_Real;
        File_Size_Real=(int64u)-1;
        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent)
            {
                Config->IsFinishing=false; // Need to parse again
                return;
            }
        #endif //MEDIAINFO_DEMUX
    }

    //Element must be Finish
    #if MEDIAINFO_TRACE
        //No more data, the data waiting for more data is shown as incomplete, in the elements not ended
        bool Trace_Incomplete=Trace_Activated && !NoBufferModification && !Status[IsFinished] && Element[Element_Level].WaitForMoreData && Buffer_Offset<Buffer_Size;
        if (Trace_Incomplete)
        {
            Element_Offset=0;
            Element_Size=Buffer_Size-Buffer_Offset;
            Skip_XX(Element_Size,                               "(Incomplete)");
        }
    #endif //MEDIAINFO_TRACE
    while (Element_Level>0)
    {
        Element[Element_Level].WaitForMoreData=false; //No more data, the elements not ended are shown with what is parsed in them
        Element_End0();
    }
    #if MEDIAINFO_TRACE
        if (Trace_Incomplete)
        {
            Element_Offset=0;
            Element_Size=0;
        }
    #endif //MEDIAINFO_TRACE

    //Buffer - Global
    Fill();
    if (!NoBufferModification)
    {
        ForceFinish();
        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent)
                return;
        #endif //MEDIAINFO_DEMUX
        Buffer_Clear();
    }

    #if MEDIAINFO_TRACE
    if (Details && Details->empty())
        Element[0].TraceNode.Print(Config_Trace_Format, *Details, Config_LineSeparator.To_UTF8(), File_Size);
    #endif //MEDIAINFO_TRACE

    #if MEDIAINFO_EVENTS
        if (Status[IsAccepted])
        {
            EVENT_BEGIN (General, End, 0)
                if (Event.StreamIDs_Size>=1)
                    Event.StreamIDs[Event.StreamIDs_Size-1]=(int64u)-1;
                Event.PCR=(int64u)-1;
                Event.DTS=(int64u)-1;
                Event.PTS=(int64u)-1;
                Event.DUR=(int64u)-1;
                Event.Stream_Bytes_Analyzed=Buffer_TotalBytes;
                Event.Stream_Size=File_Size;
                Event.Stream_Bytes_Padding=Buffer_PaddingBytes;
                Event.Stream_Bytes_Junk=Buffer_JunkBytes;
                if (!IsSub && MustSynchronize && !Synched && !UnSynched_IsNotJunk)
                    Event.Stream_Bytes_Junk+=Buffer_TotalBytes+Buffer_Offset-Buffer_TotalBytes_LastSynched;
            EVENT_END   ()
        }
    #endif //MEDIAINFO_EVENTS
}

void File__Analyze::Open_Buffer_Finalize (File__Analyze* Sub)
{
    if (Sub==NULL)
        return;

    //Finalize
    if (!Sub->Config)
        Open_Buffer_Init(Sub); //Only if not done before, else the sizes and offsets given at initialization would be overwritten
    const bool IsFinishing=Config->IsFinishing;
    Sub->Open_Buffer_Finalize();
    Config->IsFinishing=IsFinishing; //The end of the data of a sub-parser is not the end of the file, the other parsers must not handle their next data as the last one

    #if MEDIAINFO_TRACE
        //Elements ended by the sub-parser during its finalization, in the element in which the sub-parser was last fed if it is still in the trace
        if (Trace_Activated && !Trace_DoNotSave && !Sub->Element[0].TraceNode.Children.empty())
        {
            element_details::Element_Node* Node=NULL;
            if (Sub->Trace_Parent_Level!=(size_t)-1)
                Node=Trace_Node_Find(Sub->Trace_Parent_Level, Sub->Trace_Parent_Pos);
            if (!Node)
                Node=&Element[Element_Level].TraceNode;
            Node->Add_Child(&Sub->Element[0].TraceNode);
            Sub->Element[0].TraceNode.Init();
        }
    #endif //MEDIAINFO_TRACE
}

//***************************************************************************
// Buffer
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_SEEK
size_t File__Analyze::Read_Buffer_Seek (size_t Method, int64u Value, int64u ID)
{
    #if MEDIAINFO_IBI
        if (!IsSub)
        {
            size_t ReturnValue=Ibi_Read_Buffer_Seek(Method, Value, ID);
            if (ReturnValue!=(size_t)-1) // If IBI file is supported
                return ReturnValue;
        }
    #else //MEDIAINFO_IBI
        (void)ID;
    #endif //MEDIAINFO_IBI

    //Parsing
    switch (Method)
    {
        case 0  :   //Default stream seek (byte offset)
                    GoTo(Value);
                    Open_Buffer_Unsynch();
                    return 1;
        case 1  :   //Default stream seek (percentage)
                    GoTo(File_Size*Value/10000);
                    Open_Buffer_Unsynch();
                    return 1;
        default :
                    return (size_t)-1; //Not supported
    }
}
#endif //MEDIAINFO_SEEK

//---------------------------------------------------------------------------
#if MEDIAINFO_SEEK
size_t File__Analyze::Read_Buffer_Seek_OneFramePerFile (size_t Method, int64u Value, int64u /*ID*/)
{
    //Parsing
    switch (Method)
    {
        case 0  :
                    {
                    if (Value>=Config->File_Size)
                        return 2; //Invalid value
                    int64u Offset=0;
                    for (size_t Pos=0; Pos<Config->File_Sizes.size(); Pos++)
                    {
                        Offset+=Config->File_Sizes[Pos];
                        if (Offset>=Value)
                        {
                            Offset-=Config->File_Sizes[Pos];
                            break;
                        }
                    }
                    GoTo(Offset);
                    Open_Buffer_Unsynch();
                    return 1;
                    }
        case 1  :
                    {
                    if (Value>=10000)
                        return 2; //Invalid value
                    size_t FilePos=(size_t)((((float32)Value)/10000)*Config->File_Sizes.size());
                    int64u Offset=0;
                    for (size_t Pos=0; Pos<FilePos; Pos++)
                        Offset+=Config->File_Sizes[Pos];
                    GoTo(Offset);
                    Open_Buffer_Unsynch();
                    return 1;
                    }
        case 2  :   //Timestamp
                    #if MEDIAINFO_DEMUX
                        if (Config->Demux_Rate_Get()==0)
                            return (size_t)-1; //Not supported
                        Value=float64_int64s(((float64)Value)/1000000000*Config->Demux_Rate_Get());
                        return 1;
                    #else //MEDIAINFO_DEMUX
                        return (size_t)-1; //Not supported
                    #endif //MEDIAINFO_DEMUX
        case 3  :   //FrameNumber
                    {
                    if (Value>=Config->File_Names.size())
                        return 2; //Invalid value
                    int64u Offset=0;
                    if (Config->File_Sizes.size()!=Config->File_Names.size())
                    {
                        Offset=Value; //File_GoTo is the frame offset in that case
                        Config->File_GoTo_IsFrameOffset=true;
                    }
                    else
                        for (size_t Pos=0; Pos<Value; Pos++)
                            Offset+=Config->File_Sizes[Pos];
                    GoTo(Offset);
                    Open_Buffer_Unsynch();
                    return 1;
                    }
        default :   return (size_t)-1; //Not supported
    }
}
#endif //MEDIAINFO_SEEK

//---------------------------------------------------------------------------
void File__Analyze::Read_Buffer_Unsynched_OneFramePerFile()
{
    #if MEDIAINFO_ADVANCED
        if (Config->File_Sizes.size()!=Config->File_Names.size())
        {
            Frame_Count_NotParsedIncluded=File_GoTo;
        }
        else
    #endif //MEDIAINFO_ADVANCED
    {
        int64u GoTo=File_GoTo;
        for (Frame_Count_NotParsedIncluded=0; Frame_Count_NotParsedIncluded<Config->File_Sizes.size(); Frame_Count_NotParsedIncluded++)
        {
            if (GoTo>=Config->File_Sizes[(size_t)Frame_Count_NotParsedIncluded])
                GoTo-=Config->File_Sizes[(size_t)Frame_Count_NotParsedIncluded];
            else
                break;
        }
    }

    #if MEDIAINFO_DEMUX
        if (!IsSub && Config->Demux_Rate_Get()) //TODO: remove !IsSub when time code delay is removed from PTS
        {
            FrameInfo.DTS=float64_int64s(Frame_Count_NotParsedIncluded*((float64)1000000000)/Config->Demux_Rate_Get());
            FrameInfo.PTS=FrameInfo.DTS;
        }
        else
            FrameInfo.PTS=FrameInfo.DTS=(int64u)-1;
    #endif //MEDIAINFO_DEMUX
}

//---------------------------------------------------------------------------
bool File__Analyze::Buffer_Parse()
{
    //End of this level?
    if (File_Offset+Buffer_Offset>=Element[Element_Level].Next)
    {
        //There is no loop handler, so we make the level down here
        while (Element_Level>0 && File_Offset+Buffer_Offset>=Element[Element_Level].Next)
            Element_End0(); //This is a buffer restart, must sync to Element level
        if (File_Offset+Buffer_Offset==File_Size)
            return false; //End of file
        MustUseAlternativeParser=false; //Reset it if we go out of an element
    }

    //Synchro
    if (MustSynchronize)
    {
        size_t Buffer_Offset_Synchro=Buffer_Offset;
        size_t Buffer_Offset_NotSynched=(size_t)-1;
        do
        {
            bool Synchro_Result=Synchro_Manage();
            if (Buffer_Offset!=Buffer_Offset_Synchro)
                Buffer_Offset_Temp=0; //The element waiting for its end (e.g. search of the next start code) is skipped, the search is for another element
            if (!Synchro_Result)
                return false; //Wait for more data
            if (!Synched)
            {
                if (Buffer_Offset==Buffer_Offset_NotSynched)
                    Buffer_Offset++; //The synchronization found here is refused by its test again, searching after it
                Buffer_Offset_NotSynched=Buffer_Offset;
            }
        }
        while (!Synched);
    }
    #if MEDIAINFO_DEMUX
    else if (Demux_TotalBytes<=Buffer_TotalBytes+Buffer_Offset)
    {
        if (Demux_UnpacketizeContainer && !Demux_UnpacketizeContainer_Test())
        {
            Demux_Offset-=Buffer_Offset;
            return false; //Wait for more data
        }
        if (Config->Demux_EventWasSent)
            return false;
    }
    #endif //MEDIAINFO_DEMUX

    //Offsets
    if (Offsets_Pos==(size_t)-1 && !Offsets_Buffer.empty())
        Offsets_Pos=0;
    if (Offsets_Pos!=(size_t)-1)
    {
        while (Offsets_Pos<Offsets_Buffer.size() && Buffer_Offset>Offsets_Buffer[Offsets_Pos])
            Offsets_Pos++;
        if (Offsets_Pos>=Offsets_Buffer.size() || Buffer_Offset!=Offsets_Buffer[Offsets_Pos])
            Offsets_Pos--;
    }

    //Header
    if (!Header_Manage())
        return false; //Wait for more data

    //Data
    if (!Data_Manage())
    {
        if (File_Offset+Buffer_Size>=File_Size)
            Merge_Conformance(); //Items of the element keep their position, the data never comes
        return false; //Wait for more data
    }

    Buffer_TotalBytes_LastSynched=Buffer_TotalBytes+Buffer_Offset;
    Merge_Conformance();

    return true;
}

//---------------------------------------------------------------------------
void File__Analyze::Buffer_Clear()
{
    //Buffer
    BS->Attach(NULL, 0);
    BT->Attach(NULL, 0);
    delete[] Buffer_Temp; Buffer_Temp=NULL;
    if (!Status[IsFinished])
        File_Offset+=Buffer_Size;
    else
    {
        File_Offset=File_Size;
        if (!IsSub && !Config->File_Names.empty())
        {
            if (Config->File_Sizes.size()>=Config->File_Names.size())
                Config->File_Current_Size=Config->File_Sizes[Config->File_Names.size()-1];
            Config->File_Current_Offset=Config->File_Current_Size;
            Config->File_Names_Pos=Config->File_Names.size()-1;
        }
    }
    Buffer_Size=0;
    Buffer_Temp=nullptr;
    Buffer_Temp_Size=0;
    Buffer_Offset=0;
    Buffer_Offset_Temp=0;
    Buffer_MinimumSize=0;
    Element_Offset=0;
    Element_Size=0;

    OriginalBuffer_Size=0;
    Offsets_Stream.clear();
    Offsets_Buffer.clear();
    Offsets_Pos=(size_t)-1;

    //Details
    Element[Element_Level].WaitForMoreData=false; //We must finalize the details
    Element[Element_Level].IsComplete=true; //We must finalize the details

}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Analyze::Synchronize_0x000001(bool NeedFour)
{
    constexpr size_t Sync_Pos = 2;
    constexpr size_t Frame_Size = 3;
    const size_t Required_Size = Frame_Size + NeedFour;
    const size_t Buffer_Offset_Begin = Buffer_Offset;

    // Synchronizing
    while (Buffer_Size - Buffer_Offset >= Required_Size)
    {
        const size_t Candidate_End = Buffer_Size - Frame_Size + 1;
        const size_t Search_Begin = Buffer_Offset + Sync_Pos;
        const int8u* Sync = (const int8u*)memchr(Buffer + Search_Begin, 0x01, Buffer_Size - Search_Begin);
        if (!Sync)
        {
            Buffer_Offset = Candidate_End - NeedFour;
            break;
        }
        Buffer_Offset = (size_t)(Sync - Buffer) - Sync_Pos;

        if (Buffer[Buffer_Offset] == 0x00
            && Buffer[Buffer_Offset + 1] == 0x00)
        {
            if (NeedFour && Buffer_Offset > Buffer_Offset_Begin && Buffer[Buffer_Offset - 1] == 0x00)
                Buffer_Offset--; // Not before the start of the search, else we may come back to an already parsed position and loop forever
            return true;
        }

        Buffer_Offset++;
    }

    return false;
}

//---------------------------------------------------------------------------
// Next 0x000001 at Pos or after with at least MinSize (>=3) bytes from its beginning, e.g. end of the current NAL unit
// Same steps as testing 0x000001 at each 0x00 byte found 2 bytes at a time, so the same position is returned also when there is
// none (position from where the search continues when more data is available), but 0x00 bytes are searched with memchr(),
// zero runs (e.g. padding) are skipped, and the single 0x00 bytes before the next pair of 0x00 bytes are not tested
size_t File__Analyze::Search_0x000001(size_t Pos, size_t MinSize)
{
    while (Pos+MinSize<=Buffer_Size && CC3(Buffer+Pos)!=0x000001)
    {
        if (!Buffer[Pos] && !Buffer[Pos+1] && !Buffer[Pos+2])
        {
            // Zero run, positions are tested one by one up to 2 bytes before its end
            size_t Run_End=Pos+3;
            for (int64u Word; Run_End+8<=Buffer_Size; Run_End+=8)
            {
                memcpy(&Word, Buffer+Run_End, 8);
                if (Word)
                    break;
            }
            while (Run_End<Buffer_Size && !Buffer[Run_End])
                Run_End++;
            size_t Pos_Max=Buffer_Size-MinSize+1; //First position without MinSize bytes from it
            if (Run_End-2>=Pos_Max)
                return Pos_Max;
            Pos=Run_End-2;
            continue;
        }

        // Next pair of 0x00 bytes after Pos, 8 positions at a time: the steps below would only test single 0x00 bytes (they can not
        // begin a start code) before testing the first byte of this pair, whatever their parity. Without pair in the positions
        // tested 8 at a time, the steps continue from the last position before them with the parity of Pos
        {
            const size_t Pos_Max=Buffer_Size-MinSize+1; //First position without MinSize bytes from it
            const int64u Low7=0x7F7F7F7F7F7F7F7FULL;
            size_t Pair=Pos+1;
            while (Pair+8<=Pos_Max) //Pairs beginning at Pair to Pair+7, with MinSize>=3 the 9 bytes are in the buffer
            {
                int64u Word0, Word1;
                memcpy(&Word0, Buffer+Pair, 8);
                memcpy(&Word1, Buffer+Pair+1, 8);
                if (~(((Word0&Low7)+Low7)|Word0|Low7) & ~(((Word1&Low7)+Low7)|Word1|Low7)) //0x80 in each byte which is 0x00 in both words
                    break;
                Pair+=8;
            }
            if (Pair+8<=Pos_Max)
            {
                while (Buffer[Pair] || Buffer[Pair+1])
                    Pair++;
                Pos=Pair;
                continue;
            }
            if (Pair>Pos+1)
                Pos=Pair-2-((Pair-Pos)&1);
        }

        // Next 0x00 at Pos+2 or after, 2 bytes at a time (some steps directly before each memchr(), as 0x00 may be frequent)
        Pos+=2;
        for (;;)
        {
            for (int Step=0; Step<8 && Pos<Buffer_Size && Buffer[Pos]; Step++)
                Pos+=2;
            if (Pos>=Buffer_Size || !Buffer[Pos])
                break;
            const int8u* Zero=(const int8u*)memchr(Buffer+Pos, 0x00, Buffer_Size-Pos);
            if (!Zero)
            {
                Pos+=(Buffer_Size-Pos+1)&~((size_t)1);
                break;
            }
            size_t Zero_Pos=(size_t)(Zero-Buffer);
            if (!((Zero_Pos-Pos)&1))
            {
                Pos=Zero_Pos;
                break;
            }
            Pos=Zero_Pos+1;
        }
        if (Pos>=Buffer_Size || !Buffer[Pos-1])
            Pos--;
    }
    return Pos;
}

//---------------------------------------------------------------------------
bool File__Analyze::FileHeader_Begin_0x000001()
{
    // No need to check if inside a container
    if (IsSub)
    {
        if (!MustSynchronize)
        {
            Synched_Init();
            Buffer_TotalBytes_FirstSynched=0;
            File_Offset_FirstSynched=File_Offset;
        }
        return true;
    }

    //Element_Size
    if (Buffer_Size<192*4+4)
    {
        if (File_Offset+Buffer_Size<File_Size)
            return false; //Not enough buffer for a test
        if (Buffer_Size<16)
        {
            Reject();
            return false;
        }
        //Else this is the whole file, the tests are done on what is available
    }

    //Detecting OldDirac/WAV/SWF/FLV/ELF/DPG/WM/Matroska/PDF/static library files
    int64u Magic8=CC8(Buffer);
    int32u Magic4=Magic8>>32;
    int32u Magic3=Magic4>> 8;
    int16u Magic2=Magic4>>16;
    if (Magic8==0x4B572D4449524143LL || Magic4==0x52494646 || Magic3==0x465753 || Magic3==0x464C56 || Magic4==0x7F454C46 || Magic4==0x44504730 || Magic4==0x3026B275 || Magic2==0x4D5A || Magic4==0x1A45DFA3 || Magic4==0x25504446 || Magic8==0x213C617263683E0ALL)
    {
        Reject();
        return false;
    }

    //GXF
    if (CC5(Buffer)==0x0000000001 && CC2(Buffer+14)==0xE1E2)
    {
        Reject();
        return false;
    }

    //Detecting MPEG-4 files (ftyp/mdat/skip/free)
    Magic4=CC4(Buffer+4);
    switch (Magic4)
    {
        case 0x66747970 : //ftyp
        case 0x6D646174 : //mdat
        case 0x736B6970 : //skip
        case 0x66726565 : //free
                            Reject();
                            return false;
        default         :   break;
    }

    //WTV
    if (Magic8==0xB7D800203749DA11LL && CC8(Buffer+8)==0xA64E0007E95EAD8DLL)
    {
        Reject();
        return false;
    }

    //Detect TS files then BDAV files (4 bytes before each TS packet), and the parser is not enough precise to detect them later
    for (size_t Extra=0; Extra<=4; Extra+=4)
    {
        const size_t PacketSize=188+Extra;
        size_t Sync_Offset=Extra;
        while (Sync_Offset<PacketSize+Extra && Sync_Offset+PacketSize*3<Buffer_Size && Buffer[Sync_Offset]!=0x47) //Look for first Sync word
            Sync_Offset++;
        if (Sync_Offset<PacketSize+Extra && Sync_Offset+PacketSize*3<Buffer_Size && Buffer[Sync_Offset+PacketSize]==0x47 && Buffer[Sync_Offset+PacketSize*2]==0x47 && Buffer[Sync_Offset+PacketSize*3]==0x47)
        {
            Status[IsFinished]=true;
            return false;
        }
    }

    //All should be OK...
    return true;
}

//---------------------------------------------------------------------------
//Beginning of an XML document: "<" after an optional byte order mark and spaces. The parsers of XML documents test it before waiting
//for the whole file, else each of them keeps the data of a file in another format up to Buffer_MaximumSize, when all the parsers test
//the same buffers (data given by buffers, see File__MultipleParsing)
//Returns the offset of "<" (Buffer_Size if there are only spaces up to now), or (size_t)-1 after Reject() if there is something else
size_t File__Analyze::FileHeader_Begin_XML_Start()
{
    size_t Offset=Buffer_Offset_Temp; //Bytes already tested by the previous calls while waiting for more data, else each call tests again all the spaces from the start of the file
    if (!Offset)
    {
        if (Buffer_Size>=3 && CC3(Buffer)==0xEFBBBF)
            Offset=3;
        else if (Buffer_Size>=2 && (CC2(Buffer)==0xFFFE || CC2(Buffer)==0xFEFF))
            Offset=2;
    }
    while (Offset<Buffer_Size && (Buffer[Offset]=='\r' || Buffer[Offset]=='\n' || Buffer[Offset]=='\t' || Buffer[Offset]==' '))
        Offset++;
    if (Offset<Buffer_Size && Buffer[Offset]!='<')
    {
        Reject();
        return (size_t)-1;
    }
    Buffer_Offset_Temp=Offset;
    return Offset;
}

//---------------------------------------------------------------------------
bool File__Analyze::FileHeader_Begin_XML(XMLDocument &Document, bool Reject_IfMalformed)
{
    //Element_Size
    //IMF Composition Playlist documents can be larger than 16 MB
    //Unknown file size (e.g. stdin): the end of the data is waited, limited by Buffer_MaximumSize
    if (!IsSub && File_Size!=(int64u)-1 && File_Size>64*1024*1024)
    {
        Reject();
        return false; //XML files are not expected to be so big
    }

    //XML header
    auto Start=FileHeader_Begin_XML_Start();
    if (Start==(size_t)-1)
        return false;

    //Element_Size
    if (!IsSub && Buffer_Size<File_Size)
    {
        Element_WaitForMoreData();
        return false; //Must wait for more data
    }
    if (Buffer_Size<32 || Start>=Buffer_Size)
    {
        Reject();
        return false; //Too small or only spaces
    }
    Buffer_Offset=Start;

    string DataUTF8;
    auto Buffer_XML = (const char*)Buffer + Buffer_Offset;
    auto Size_XML = Buffer_Size - Buffer_Offset;
    switch (CC2(Buffer)) { //Byte order mark of UTF-16
    case 0xFFFE:
        DataUTF8 = Ztring().From_UTF16LE(Buffer_XML, Size_XML).To_UTF8();
        break;
    case 0xFEFF:
        DataUTF8 = Ztring().From_UTF16BE(Buffer_XML, Size_XML).To_UTF8();
        break;
    default:
        DataUTF8.assign(Buffer_XML, Size_XML);
        break;
    }

    if (Document.Parse(DataUTF8.c_str()))
    {
        if (Reject_IfMalformed)
            Reject();
        return false;
    }

    return true;
}

//***************************************************************************
// Timestamps
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::TS_Clear(ts_type Type)
{
    if (Type&TS_PTS)
        FrameInfo.PTS=(int64u)-1;
    if (Type&TS_DTS)
        FrameInfo.DTS=(int64u)-1;

#if MEDIAINFO_ADVANCED2
    if (Type&TS_PTS)
        FrameInfo.PTSc=NoTs;
    if (Type&TS_DTS)
        FrameInfo.DTSc=NoTs;
#endif //MEDIAINFO_ADVANCED2
}

int64s gcd(int64s a, int64s b)
{
  return b ? gcd(b, a%b) : a;
}

//---------------------------------------------------------------------------
void File__Analyze::TS_Set(int64s Ticks, ts_type Type)
{
    if (StreamSource==IsStream)
    {
        if (!Frequency_b)
            return;

        int64s divisor = gcd(1000000000, Frequency_b);
        if (Type&TS_PTS)
            FrameInfo.PTS=float64_int64s((float64)Ticks*(1000000000/divisor)/(Frequency_b/divisor));
        if (Type&TS_DTS)
            FrameInfo.DTS=float64_int64s((float64)Ticks*(1000000000/divisor)/(Frequency_b/divisor));
    }
    else
    {
        if (!Frequency_c)
            return;

        int64s divisor = gcd(1000000000, Frequency_c);
        if (Type&TS_PTS)
            FrameInfo.PTS=float64_int64s((float64)Ticks*(1000000000/divisor)/(Frequency_c/divisor));
        if (Type&TS_DTS)
            FrameInfo.DTS=float64_int64s((float64)Ticks*(1000000000/divisor)/(Frequency_c/divisor));
    }

#if MEDIAINFO_ADVANCED2
    if (StreamSource==IsStream)
    {
        if (!Frequency_b)
            return;

        if (Type&TS_PTS)
            PTSb=Ticks;
        if (Type&TS_DTS)
            DTSb=Ticks;
        if (Frequency_c)
        {
            if (Type&TS_PTS)
                PTSb*=Frequency_c;
            if (Type&TS_DTS)
                DTSb*=Frequency_c;
        }
    }
    else
    {
        if (!Frequency_c)
            return;

        if (Type&TS_PTS)
            FrameInfo.PTSc=Ticks;
        if (Type&TS_DTS)
            FrameInfo.DTSc=Ticks;
    }

    FrameInfo.Frame_Count_AfterLastTimeStamp=0;
#endif //MEDIAINFO_ADVANCED2
}

//---------------------------------------------------------------------------
void File__Analyze::TS_Set(File__Analyze* Parser, ts_type Type)
{
    if (Type&TS_PTS && FrameInfo.PTS!=(int64u)-1)
        Parser->FrameInfo.PTS=FrameInfo.PTS;
    if (Type&TS_DTS && FrameInfo.DTS!=(int64u)-1)
        Parser->FrameInfo.DTS=FrameInfo.DTS;

#if MEDIAINFO_ADVANCED2
    if (Type&TS_PTS && FrameInfo.PTSc!=NoTs)
        Parser->FrameInfo.PTSc=FrameInfo.PTSc;
    if (Type&TS_DTS && FrameInfo.DTSc!=NoTs)
        Parser->FrameInfo.DTSc=FrameInfo.DTSc;

    if (!FrameInfo.Frame_Count_AfterLastTimeStamp)
        Parser->FrameInfo.Frame_Count_AfterLastTimeStamp=0;
#endif //MEDIAINFO_ADVANCED2
}

//---------------------------------------------------------------------------
void File__Analyze::TS_Ajust(int64s Ticks)
{
#if MEDIAINFO_ADVANCED2
    if (StreamSource==IsStream)
    {
        if (PTSb==NoTs)
        {
            if (FrameInfo.DTSc!=NoTs)
                PTSb=FrameInfo.DTSc*Frequency_b+Ticks*FrameInfo.Frame_Count_AfterLastTimeStamp*(Frequency_c?Frequency_c:1); // Relying on DTS only, ajustment is done by the function itself
            else
                PTSb=-Ticks*FrameInfo.Frame_Count_AfterLastTimeStamp*(Frequency_c?Frequency_c:1);
        }

        if (PTSb!=NoTs)
            PTSb+=Ticks*(Frequency_c?Frequency_c:1);
    }
    else
    {
        if (PTSb!=NoTs)
            PTSb+=Ticks;
    }
#else //MEDIAINFO_ADVANCED2
    (void)Ticks;
#endif //MEDIAINFO_ADVANCED2
}

//---------------------------------------------------------------------------
void File__Analyze::TS_Add(int64s Ticks, ts_type Type)
{
    if (StreamSource==IsStream)
    {
        //Coherency test
        if (!Frequency_b)
        {
            #if MEDIAINFO_ADVANCED2
            FrameInfo.Frame_Count_AfterLastTimeStamp++;
            #endif //MEDIAINFO_ADVANCED2
            return;
        }

        #if MEDIAINFO_ADVANCED2
        //Filling first TS if not set somewhere else
        if (Type&TS_PTS && PTSb==NoTs)
        {
            if (FrameInfo.PTSc!=NoTs)
                PTSb=FrameInfo.PTSc*Frequency_b+Ticks*FrameInfo.Frame_Count_AfterLastTimeStamp*(Frequency_c?Frequency_c:1);
            else
                PTSb=-Ticks*FrameInfo.Frame_Count_AfterLastTimeStamp*(Frequency_c?Frequency_c:1);
        }
        if (Type&TS_DTS && DTSb==NoTs)
        {
            if (FrameInfo.DTSc!=NoTs)
                DTSb=FrameInfo.DTSc*Frequency_b+Ticks*FrameInfo.Frame_Count_AfterLastTimeStamp*(Frequency_c?Frequency_c:1);
            else
                DTSb=-Ticks*FrameInfo.Frame_Count_AfterLastTimeStamp*(Frequency_c?Frequency_c:1);
        }

        //Coherency test
        if (Type&TS_PTS && PTSb!=NoTs && FrameInfo.PTSc!=NoTs)
        {
            if (!FrameInfo.Frame_Count_AfterLastTimeStamp && PTSb != FrameInfo.PTSc*Frequency_b && (FrameInfo.PTSc*Frequency_b-PTSb<=-Frequency_b || FrameInfo.PTSc*Frequency_b-PTSb>=Frequency_b))
            {
                PTSb=FrameInfo.PTSc*Frequency_b;
            }
        }
        if (Type&TS_DTS && DTSb!=NoTs && FrameInfo.DTSc!=NoTs)
        {
            if (!FrameInfo.Frame_Count_AfterLastTimeStamp && DTSb != FrameInfo.DTSc*Frequency_b && (FrameInfo.DTSc*Frequency_b-DTSb<=-Frequency_b || FrameInfo.DTSc*Frequency_b-DTSb>=Frequency_b))
            {
                DTSb=FrameInfo.DTSc*Frequency_b;
            }
        }
        #endif //MEDIAINFO_ADVANCED2
    }
    
    //Trace
    #if MEDIAINFO_ADVANCED2
    Element_Info1(Ztring::ToZtring(Frame_Count));
    Element_Info1C((DTSb!=NoTs && DTSb!=PTSb), __T("DTS ")+Ztring().Duration_From_Milliseconds(float64_int64s(((float64)DTSb)*1000/(Frequency_c?Frequency_c:1)/Frequency_b)));
    Element_Info1C((PTSb!=NoTs), __T("PTS ")+Ztring().Duration_From_Milliseconds(float64_int64s(((float64)PTSb)*1000/(Frequency_c?Frequency_c:1)/Frequency_b)));
    #else //MEDIAINFO_ADVANCED2
    Element_Info1C((FrameInfo.DTS!=(int64u)-1 && FrameInfo.PTS!=(int64u)-1), __T("DTS ")+Ztring().Duration_From_Milliseconds(float64_int64s(((float64)FrameInfo.DTS)/1000000)));
    Element_Info1C((FrameInfo.PTS!=(int64u)-1), __T("PTS ")+Ztring().Duration_From_Milliseconds(float64_int64s(((float64)FrameInfo.PTS)/1000000)));
    Element_Info1(Frame_Count);
    #endif //MEDIAINFO_ADVANCED2

    //Adding timestamp
    FrameInfo.DUR=Ticks*1000000000/Frequency_b;
    if (Type&TS_PTS && FrameInfo.PTS!=(int64u)-1 && Frequency_b)
        FrameInfo.PTS+=FrameInfo.DUR;
    if (Type&TS_DTS && FrameInfo.DTS!=(int64u)-1 && Frequency_b)
        FrameInfo.DTS+=FrameInfo.DUR;
    #if MEDIAINFO_ADVANCED2
    if (StreamSource==IsStream)
    {
        if (Type&TS_PTS && PTSb!=NoTs)
            PTSb+=Ticks*(Frequency_c?Frequency_c:1);
        if (Type&TS_DTS && DTSb!=NoTs)
            DTSb+=Ticks*(Frequency_c?Frequency_c:1);
    }
    else
    {
        if (Type&TS_PTS && PTSb!=NoTs)
            PTSb+=Ticks;
        if (Type&TS_DTS && DTSb!=NoTs)
            DTSb+=Ticks;
    }
    FrameInfo.Frame_Count_AfterLastTimeStamp++;
    #endif //MEDIAINFO_ADVANCED2
    Frame_Count++;
    Frame_Count_InThisBlock++;
    if (Frame_Count_NotParsedIncluded!=(int64u)-1)
        Frame_Count_NotParsedIncluded++;
}

//***************************************************************************
// Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Analyze::Synchro_Manage()
{
    //Testing if synchro is OK
    if (Synched)
    {
        if (!IsSub)
            Buffer_TotalBytes_LastSynched=Buffer_TotalBytes+Buffer_Offset;

        if (!Synchro_Manage_Test())
            return false;
    }

    //Trying to synchronize
    if (!Synched)
    {
        //Buffer_TotalBytes_Fill_Max, the ID3v2 tags at the start are not counted before the first synchronization
        int64u TagSize=File_Offset_FirstSynched==(int64u)-1?FirstSynched_TagEnd:0;
        if (!Status[IsFilled] && Buffer_TotalBytes>=TagSize && Buffer_TotalBytes-TagSize>=Buffer_TotalBytes_Fill_Max)
        {
            Open_Buffer_Unsynch();
            GoToFromEnd(0);
            return false;
        }
        //The ID3v2 tags at the start of the file (e.g. with attached pictures) are not stream data: a top-level parser which does not parse them does not search its first synchronization in them
        if (!IsSub && !Tags_AtStart_AreParsed && File_Offset_FirstSynched==(int64u)-1)
        {
            while (File_Offset+Buffer_Offset<=FirstSynched_TagEnd)
            {
                if (FirstSynched_TagEnd-File_Offset>Buffer_Size)
                {
                    Buffer_Offset=Buffer_Size;
                    return false; //Wait for more data
                }
                Buffer_Offset=(size_t)(FirstSynched_TagEnd-File_Offset);
                if (Buffer_Offset+10>Buffer_Size)
                {
                    if (File_Offset+Buffer_Size<File_Size)
                        return false; //Wait for more data
                    break;
                }
                size_t Tag_Size=FirstSynched_TagEnd && CC3(Buffer+Buffer_Offset)==0x334449?10:Id3v2_SizeFromHeader(Buffer+Buffer_Offset); //"3DI": ID3v2.4 footer
                if (!Tag_Size || FirstSynched_TagEnd+Tag_Size>=File_Size) //Not skipped if no data of the file is after it (e.g. a declared size larger than the file)
                    break;
                FirstSynched_TagEnd+=Tag_Size;
            }
        }
        int64u Synchro_Start=Buffer_TotalBytes+Buffer_Offset;
        bool Synchro_Result=Synchronize();
        if (!Synchro_Result && Status[IsFinished])
            Finish(); //Finish
        //Before the first synchronization, the limit is tested where the search starts: a search started before it may wait for more data after it (e.g. at a candidate), the next search is rejected if it goes further than where it starts; the ID3v2 tags at the start are not counted
        if (!IsSub && !Status[IsAccepted] && (File_Offset_FirstSynched==(int64u)-1?(Synchro_Start>=FirstSynched_TagEnd && Synchro_Start-FirstSynched_TagEnd>=Buffer_TotalBytes_FirstSynched_Max && Buffer_TotalBytes+Buffer_Offset>Synchro_Start):(!Synchro_Result && Buffer_TotalBytes+Buffer_Offset>=Buffer_TotalBytes_FirstSynched_Max)))
        {
            Reject();
            return false;
        }
        if (!Synchro_Result)
            return false; //Wait for more data
        Synched=true;
        if (!IsSub)
        {
            if (!UnSynched_IsNotJunk)
                Buffer_JunkBytes+=Buffer_TotalBytes+Buffer_Offset-Buffer_TotalBytes_LastSynched;
            Buffer_TotalBytes_LastSynched=Buffer_TotalBytes+Buffer_Offset;
            UnSynched_IsNotJunk=false;
        }
        if (File_Offset_FirstSynched==(int64u)-1)
        {
            Synched_Init();
            Buffer_TotalBytes_FirstSynched+=Buffer_TotalBytes+Buffer_Offset;
            File_Offset_FirstSynched=File_Offset+Buffer_Offset;
        }
        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent)
                return false;
        #endif //MEDIAINFO_DEMUX
        if (!Synchro_Manage_Test())
            return false;
    }

    return true;
}

//---------------------------------------------------------------------------
bool File__Analyze::Synchro_Manage_Test()
{
    //Testing if synchro is OK
    if (Synched)
    {
        if (!Synched_Test())
            return false;
        #if MEDIAINFO_DEMUX
            if (Synched && Demux_TotalBytes<=Buffer_TotalBytes+Buffer_Offset)
            {
                if (Demux_UnpacketizeContainer && !Demux_UnpacketizeContainer_Test())
                {
                    Demux_Offset-=Buffer_Offset;
                    return false; //Wait for more data
                }
                if (Config->Demux_EventWasSent)
                    return false;
            }
        #endif //MEDIAINFO_DEMUX
        if (Buffer_Offset>=FrameInfo.Buffer_Offset_End && (FrameInfo_Next.DTS!=(int64u)-1 || FrameInfo_Next.PTS!=(int64u)-1))
        {
            if (FrameInfo_Next.DTS==(int64u)-1)
                FrameInfo_Next.DTS=FrameInfo.DTS; //Only PTS from the container, the DTS computed by the parser goes on
            FrameInfo=FrameInfo_Next;
            FrameInfo_Next=frame_info();
        }
        if (Synched)
        {
            if (!IsSub)
                Buffer_TotalBytes_LastSynched=Buffer_TotalBytes+Buffer_Offset;
        }
        else
        {
            Element[Element_Level].IsComplete=true; //Else the trusting algo will think it
            Trusted_IsNot("Synchronization lost");
            while (Element_Level)
                Element_End();
        }
    }

    //Trying to synchronize
    if (!Synched)
    {
        if (!Synchronize())
        {
            if (Status[IsFinished])
                Finish(); //Finish
            if (!IsSub && File_Offset_FirstSynched==(int64u)-1 && Buffer_TotalBytes+Buffer_Offset>=Buffer_TotalBytes_LastSynched+Buffer_TotalBytes_FirstSynched_Max)
                Reject();
            return false; //Wait for more data
        }
        Synched=true;
        if (!IsSub)
        {
            if (!UnSynched_IsNotJunk)
                Buffer_JunkBytes+=Buffer_TotalBytes+Buffer_Offset-Buffer_TotalBytes_LastSynched;
            Buffer_TotalBytes_LastSynched=Buffer_TotalBytes+Buffer_Offset;
            UnSynched_IsNotJunk=false;
        }
        if (File_Offset_FirstSynched==(int64u)-1)
        {
            Synched_Init();
            Buffer_TotalBytes_FirstSynched+=Buffer_TotalBytes+Buffer_Offset;
            File_Offset_FirstSynched=File_Offset+Buffer_Offset;
        }
        if (!Synched_Test())
            return false;
        #if MEDIAINFO_DEMUX
            if (Synched && Demux_TotalBytes<=Buffer_TotalBytes+Buffer_Offset)
            {
                if (Demux_UnpacketizeContainer && !Demux_UnpacketizeContainer_Test())
                {
                    Demux_Offset-=Buffer_Offset;
                    return false; //Wait for more data
                }
                if (Config->Demux_EventWasSent)
                    return false;
            }
        #endif //MEDIAINFO_DEMUX
    }

    return true;
}

//***************************************************************************
// File Header
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Analyze::FileHeader_Manage()
{
    //From the parser
    if (!Status[IsAccepted] && !FileHeader_Begin())
    {
        if (Status[IsFinished]) //Newest parsers set this bool if there is an error
            Reject();
        if (File_Offset+Buffer_Size>=File_Size)
            Reject();
        return false; //Wait for more data
    }

    //Positionning
    if ((Buffer_Size && Buffer_Offset+Element_Offset>Buffer_Size) || (sizeof(size_t)<sizeof(int64u) && Buffer_Offset+Element_Offset>=(int64u)(size_t)-1))
    {
        GoTo(File_Offset+Buffer_Offset+Element_Offset);
    }
    else
    {
        Buffer_Offset+=(size_t)Element_Offset;
        if (Buffer_Offset>Buffer_Size)
            Buffer_Size=Buffer_Offset;
        Element_Offset=0;
    }

    #if MEDIAINFO_DEMUX
        if (Config->Demux_EventWasSent)
            return false;
    #endif //MEDIAINFO_DEMUX

    //From the parser
    Element_Size=Buffer_Size-Buffer_Offset;
    Element_Begin1("File Header");
    FileHeader_Parse();
    if (Element_Offset==0 && !Status[IsFinished])
        Element_DoNotShow();
    Element_End0();
    if (Status[IsFinished]) //Newest parsers set this bool if there is an error
    {
        Finish();
        return false;
    }

    //Testing the parser result
    if (Element_IsWaitingForMoreData() || Element[Element_Level].UnTrusted) //Wait or problem
    {
        //The header is not complete, need more data
        #if MEDIAINFO_TRACE
        Element[Element_Level].TraceNode.Init();
        #endif //MEDIAINFO_TRACE
        Element_Offset=0;
        return false;
    }

    //Positionning
    if ((Buffer_Size && Buffer_Offset+Element_Offset>Buffer_Size) || (sizeof(size_t)<sizeof(int64u) && Buffer_Offset+Element_Offset>=(int64u)(size_t)-1))
    {
        GoTo(File_Offset+Buffer_Offset+Element_Offset);
    }
    else
    {
        Buffer_Offset+=(size_t)Element_Offset;
        if (File_Offset_FirstSynched==(int64u)-1 && Buffer_TotalBytes_FirstSynched_Max<(int64u)-1-Element_Offset)
            Buffer_TotalBytes_FirstSynched_Max+=Element_Offset; //The limit of the first synchronization does not count the file header, as it does not count the tags
        Element_Offset=0;
    }

    MustParseTheHeaderFile=false;
    return true;
}

//***************************************************************************
// Header
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Analyze::Header_Manage()
{
    //Test
    if (Buffer_Offset>=Buffer_Size)
        return false;

    if (Element_Level_Overflow || Element_Level>=Element.size()-2)
    {
        Trusted_IsNot("Too many nested elements");
        Buffer_Offset=Buffer_Size;
        Element_Offset=0;
        Element_Size=0;
        return false;
    }

    //Header begin
    auto& Elem = Element[Element_Level];
    auto& Elem1 = Element[Element_Level + 1];
    auto& Elem2 = Element[Element_Level + 2];
    Element_Size=Elem.Next-(File_Offset+Buffer_Offset);
    Element_Offset=0;
    if (!Header_Begin())
    {
        //Jumping to the end of the file if needed
        if (!EOF_AlreadyDetected && Config->ParseSpeed<1 && File_GoTo==(int64u)-1)
        {
            Elem.WaitForMoreData=false;
            Detect_EOF();
            if ((File_GoTo!=(int64u)-1 && File_GoTo>File_Offset+Buffer_Offset) || (Status[IsFinished] && !ShouldContinueParsing))
                EOF_AlreadyDetected=true;
        }
        return false; //Wait for more data
    }
    if (Element_Offset) {
        if (Element_Offset >= Buffer_Size - Buffer_Offset) {
            GoTo(File_Offset + Buffer_Offset + Element_Offset);
            return false;
        }
        Buffer_Offset+=(size_t)Element_Offset;
        Element_Offset=0;
    }

    //Going in a lower level
    Element_Size=Elem.Next-(File_Offset+Buffer_Offset+Element_Offset);
    Elem.UnTrusted=false;
    if (Elem.Next<File_Offset+Buffer_Offset+Element_Offset || Buffer_Offset+Element_Size>Buffer_Size) //Also when the data is after the end of this level, see Header_Fill_Size()
    {
        Element_Size=Buffer_Size-Buffer_Offset;
        Elem.IsComplete=false;
    }
    else
        Elem.IsComplete=true;
    if (Element_Size==0)
        return false;
    Element_Begin0(); //Element
    #if MEDIAINFO_TRACE
        Data_Level=Element_Level;
    #endif //MEDIAINFO_TRACE
    Element_Begin1("Header"); //Header

    //Header parsing
    Header_Parse();

    //Testing the parser result
    if (Elem2.UnTrusted && SubStream_IsEnding) //No more data will come, data without a valid header is left as when the container ends the stream without giving it to the parser
    {
        Elem2.UnTrusted=false;
        Elem2.WaitForMoreData=true;
    }
    Header_IsProblem=Elem2.UnTrusted;
    if (Elem2.UnTrusted) //Problem
    {
        Elem2.UnTrusted=false;
        Header_Fill_Code(0, "Problem");
        if (MustSynchronize)
        {
            //Unsynchronizing to the next byte
            Element_Offset=1;
            Header_Fill_Size(1);
            Synched=false;
        }
        else
        {
            //Can not synchronize anymore in this block
            if (FrameIsAlwaysComplete)
                Element_Offset=Buffer_Size-Buffer_Offset;
            else
                Element_Offset=Elem.Next-(File_Offset+Buffer_Offset);
            Header_Fill_Size(Element_Offset);
        }
    }
    if (Element_IsWaitingForMoreData() || ((!FrameIsAlwaysComplete && DataMustAlwaysBeComplete && Elem1.Next>File_Offset+Buffer_Size) || File_GoTo!=(int64u)-1) //Wait or want to have a comple data chunk
        #if MEDIAINFO_DEMUX
            || (Config->Demux_EventWasSent)
        #endif //MEDIAINFO_DEMUX
    )
    {
        //The header is not complete, need more data
        Elem2.WaitForMoreData=true;
        if (File_Offset+Buffer_Size>=File_Size)
            Merge_Conformance(); //Items of the header keep their position, the data never comes
        Element_End0(); //Header
        Element_End0(); //Element
        return false;
    }

    //Filling
    Elem2.WaitForMoreData=false;
    Elem2.IsComplete=true;

    //TraceNode
    #if MEDIAINFO_TRACE
    if (Trace_Activated)
    {
        if (Elem1.TraceNode.Name_Is_Empty())
            Elem1.TraceNode.Set_Name(Trace_String("Unknown", 7));
        Elem2.TraceNode.Size=Element_Offset;
        if (Element_Offset==0)
            Element_DoNotShow();
    }
    #endif //MEDIAINFO_TRACE

    //Integrity
    if (Elem1.Next<(File_Offset+Buffer_Offset+Element_Offset))
        Elem1.Next=File_Offset+Buffer_Offset+Element_Offset; //Size is not good

    //Positionning
    Element_Size=Elem1.Next-(File_Offset+Buffer_Offset+Element_Offset);
    Header_Size=Element_Offset;
    Buffer_Offset+=(size_t)Header_Size;
    Element_Offset=0;
    if (Buffer_Offset+Element_Size>Buffer_Size)
    {
        if (Buffer_Size>Buffer_Offset)
            Element_Size=Buffer_Size-Buffer_Offset;
        else
            Element_Size=0; //There is an error in the parsing
        Elem1.IsComplete=false;
    }

    Element_End0(); //Header
    return true;
}

//---------------------------------------------------------------------------
void File__Analyze::Header_Parse()
{
    //Filling
    Header_Fill_Code(0);
    Header_Fill_Size(Element_Size);
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Header_Fill_Code(int64u Code, const Ztring &Name)
{
    //Filling
    Element[Element_Level-1].Code=Code;

    //TraceNode
    if (Config_Trace_Level!=0)
    {
        Element_Level--;
        Element_Name(Name);
        Element_Level++;
    }
}
void File__Analyze::Header_Fill_Code(int64u Code, const char* Name)
{
    //Filling
    Element[Element_Level-1].Code=Code;

    //TraceNode
    if (Config_Trace_Level)
    {
        Element_Level--;
        Element_Name(Name);
        Element_Level++;
    }
}
#endif //MEDIAINFO_TRACE

void File__Analyze::Header_Fill_Code(int64u Code)
{
    //Filling
    Element[Element_Level-1].Code=Code;
}

//---------------------------------------------------------------------------
void File__Analyze::Header_Fill_Size(int64u Size)
{
    auto& Elem = Element[Element_Level];
    auto& Elem1 = Element[Element_Level - 1];
    if (Size==0)
        Trusted_IsNot("Block can't have a size of 0");
    if (DataMustAlwaysBeComplete && Size>Buffer_MaximumSize)
    {
        Elem.IsComplete=true;
        Elem1.IsComplete=true;
        Trusted_IsNot("Block is too big");
    }

    if (Elem.UnTrusted)
        return;

    //Integrity
    if (Size<Element_Offset)
        Size=Element_Offset; //At least what we read before!!!

    //Filling
    if (Element_Level==1)
        Elem1.Next=File_Offset+Buffer_Offset+Size;
    else if (File_Offset+Buffer_Offset+Size>Element[Element_Level-2].Next
          && File_Offset+Buffer_Offset<Element[Element_Level-2].Next //An end before this element is not a limit (a sub-parser can get more data than the file has up to its end, e.g. merged channels)
          && (Element_Level>2 || Buffer_Offset+Size>Buffer_Size)) //Nor is the end of the file for an element which is completely in the buffer
    {
        if (!Element_IsWaitingForMoreData() && (!IsSub || (File_Offset + Buffer_Size < File_Size && File_Size - (File_Offset + Buffer_Size) >= 0x10000))) { //TODO: good support of end of TS dumps
            Fill_Conformance(conformance::General_ElementSize_MoreThanPermitted, {{"element", CreateElementName()}, {"actual", Size - Element_Offset}, {"expected", Element[Element_Level - 2].Next - (File_Offset + Buffer_Offset + Element_Offset)}});
        }

        Elem1.Next=Element[Element_Level-2].Next;
    }
    else
        Elem1.Next=File_Offset+Buffer_Offset+Size;
    Elem1.IsComplete=true;

    //TraceNode
    #if MEDIAINFO_TRACE
    if (Trace_Activated)
    {
        Elem1.TraceNode.Pos=File_Offset+Buffer_Offset;
        Elem1.TraceNode.Size=Elem1.Next-(File_Offset+Buffer_Offset);
    }
    #endif //MEDIAINFO_TRACE
}

//***************************************************************************
// Data
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Analyze::Data_Manage()
{
    Element_WantNextLevel=false;
    auto& Elem = Element[Element_Level];
    if (!Elem.UnTrusted && !Header_IsProblem && (!Status[IsFinished] || Status[IsAccepted])) //Not for a parser rejected during the parsing of the header, nor for the byte skipped after a header not trusted
    {
        Element_Code=Elem.Code;
        //size_t Element_Level_Save=Element_Level;
        bool Data_Parse_IsRunning_Save=Data_Parse_IsRunning;
        Data_Parse_IsRunning=true;
        Data_Parse();
        Data_Parse_IsRunning=Data_Parse_IsRunning_Save;
        BS->Attach(NULL, 0); //Clear it
        BT->Attach(NULL, 0); //Clear it
        //Element_Level=Element_Level_Save;

        if (Buffer_Offset+(Element_WantNextLevel?Element_Offset:Element_Size)>=FrameInfo.Buffer_Offset_End)
        {
            if (Frame_Count_Previous<Frame_Count)
                Frame_Count_Previous=Frame_Count;
            if (Field_Count_Previous<Field_Count)
                Field_Count_Previous=Field_Count;
        }

        if (Buffer_Offset+(Element_WantNextLevel?Element_Offset:Element_Size)>=FrameInfo.Buffer_Offset_End && (FrameInfo_Next.DTS!=(int64u)-1 || FrameInfo_Next.PTS!=(int64u)-1))
        {
            if (FrameInfo_Next.DTS==(int64u)-1)
                FrameInfo_Next.DTS=FrameInfo.DTS; //Only PTS from the container, the DTS computed by the parser goes on
            FrameInfo=FrameInfo_Next;
            FrameInfo_Next=frame_info();
            Frame_Count_InThisBlock=0;
        }

        //Testing the parser result
        if (Element_IsWaitingForMoreData())
        {
            //The data is not complete, need more data
            Element_End0(); //Element
            Buffer_Offset-=(size_t)Header_Size;
            return false;
        }

        Elem.IsComplete=true;

        if (!Element_WantNextLevel && DataMustAlwaysBeComplete && Element_Offset<Element_Size)
            Element_Offset=Element_Size; //In case the element is not fully parsed, an element with size from the header is assumed
    }

    //If no need of more
    if (File_GoTo!=(int64u)-1 || (Status[IsFinished] && !ShouldContinueParsing))
    {
        if (!Element_WantNextLevel)
            Element_End0(); //Element
        if (Status[IsFinished] && !ShouldContinueParsing)
            while (Element_Level>0)
                Element_End0(); //Levels not ended by ForceFinish() during Data_Parse()
        if (!Element_WantNextLevel && Element_Offset<Element_Size)
            Buffer_Offset+=(size_t)Element_Size;
        else
        {
            if (sizeof(size_t)<sizeof(int64u) && Buffer_Offset+Element_Offset>=(int64u)(size_t)-1)
                GoTo(File_Offset+Buffer_Offset+Element_Offset);
            else
                Buffer_Offset+=(size_t)Element_Offset;
        }
        Header_Size=0;
        Element_Size=0;
        Element_Offset=0;
        return false;
    }

    //Next element
    if (!Element_WantNextLevel
        && Buffer_Size) // If the buffer is cleared after Open_Buffer_Unsynch(), Elem.Next is no more relevant
    {
        if (Elem.Next>=File_Offset && Elem.Next<=File_Offset+Buffer_Size)
        {
            if (Element_Offset<(size_t)(Elem.Next-File_Offset-Buffer_Offset))
                Element_Offset=(size_t)(Elem.Next-File_Offset-Buffer_Offset);
        }
        else if (!Status[IsFinished])
        {
            GoTo(Elem.Next);
            if (!Element_WantNextLevel)
                Element_End0(); //Element
            return false;
        }
    }

    if (!Element_WantNextLevel && Element_Offset<Element_Size)
        Buffer_Offset+=(size_t)Element_Size;
    else
    {
        if (sizeof(size_t)<sizeof(int64u) && Buffer_Offset+Element_Offset>=(int64u)(size_t)-1)
            GoTo(File_Offset+Buffer_Offset+Element_Offset);
        else
            Buffer_Offset+=(size_t)Element_Offset;
    }
    Header_Size=0;
    Element_Size=0;
    Element_Offset=0;

    #if MEDIAINFO_DEMUX
        if (Config->Demux_EventWasSent)
        {
            if (!Element_WantNextLevel)
                Element_End0();
            return false;
        }
    #endif //MEDIAINFO_DEMUX

    #if MEDIAINFO_TRACE
    if (Element_Level>0)
    {
        if (!Elem.TraceNode.NoShow)
            Element[Element_Level-1].TraceNode.NoShow=false; //A shown element needs its upper level shown, a hidden one does not hide it
    }
    else
        Element[0].TraceNode.NoShow=false; //This should never happen, but in case of
    #endif //MEDIAINFO_TRACE
    if (!Element_WantNextLevel)
        Element_End0(); //Element
    Element[Element_Level].UnTrusted=false;

    //Jumping to the end of the file if needed
    if (!EOF_AlreadyDetected && Config->ParseSpeed<1 && File_GoTo==(int64u)-1)
    {
        Element[Element_Level].WaitForMoreData=false;
        Detect_EOF();
        if ((File_GoTo!=(int64u)-1 && File_GoTo>File_Offset+Buffer_Offset) || (Status[IsFinished] && !ShouldContinueParsing))
        {
            EOF_AlreadyDetected=true;
            return false;
        }
    }

    return true;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Data_Info (const Ztring &Parameter)
{
    size_t Element_Level_Temp=Element_Level;
    Element_Level=Data_Level;
    Element_Info(Parameter);
    Element_Level=Element_Level_Temp;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Data_Accept (const char* ParserName)
{
    if (Status[IsAccepted] || Status[IsFinished])
        return;

    Accept(ParserName);
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Data_Finish (const char*)
#else //MEDIAINFO_TRACE
void File__Analyze::Data_Finish ()
#endif //MEDIAINFO_TRACE
{
    if (ShouldContinueParsing)
        return;

    Finish();
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Data_Reject (const char* ParserName)
#else //MEDIAINFO_TRACE
void File__Analyze::Data_Reject ()
#endif //MEDIAINFO_TRACE
{
    Status[IsAccepted]=false;
    Status[IsFinished]=true;
    Clear();

    #if MEDIAINFO_TRACE
        if (ParserName)// && File_Offset+Buffer_Offset+Element_Size<File_Size)
            Info(std::string(ParserName)+", rejected");
    #endif //MEDIAINFO_TRACE
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Data_GoTo (int64u GoTo_, const char* ParserName)
#else //MEDIAINFO_TRACE
void File__Analyze::Data_GoTo (int64u GoTo_)
#endif //MEDIAINFO_TRACE
{
    Element_Show();

    if (ShouldContinueParsing)
    {
        #if MEDIAINFO_TRACE
            if (ParserName)
                Info(std::string(ParserName)+", wants to go to somewhere, but should continue parsing");
        #endif //MEDIAINFO_TRACE
        return;
    }

    if (IsSub)
    {
        #if MEDIAINFO_TRACE
            if (ParserName)
                Info(std::string(ParserName)+", wants to go to somewhere, but is sub, waiting data");
        #endif //MEDIAINFO_TRACE
        return;
    }

    #if MEDIAINFO_TRACE
        if (ParserName)
            Info(std::string(ParserName)+", jumping to offset "+Ztring::ToZtring(GoTo_, 16).To_UTF8());
    #endif //MEDIAINFO_TRACE
    GoTo(GoTo_);
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Data_GoToFromEnd (int64u GoToFromEnd, const char* ParserName)
#else //MEDIAINFO_TRACE
void File__Analyze::Data_GoToFromEnd (int64u GoToFromEnd)
#endif //MEDIAINFO_TRACE
{
    if (IsSub && Config->ParseSpeed>=1)
        return;

    if (GoToFromEnd>File_Size)
    {
        #if MEDIAINFO_TRACE
            if (ParserName)
                Info(std::string(ParserName)+", wants to go to somewhere, but not valid");
        #endif //MEDIAINFO_TRACE
        return;
    }

    #if MEDIAINFO_TRACE
        Data_GoTo(File_Size-GoToFromEnd, ParserName);
    #else //MEDIAINFO_TRACE
        Data_GoTo(File_Size-GoToFromEnd);
    #endif //MEDIAINFO_TRACE
}

//---------------------------------------------------------------------------
void File__Analyze::Loop_CheckValue(int64u& Value, int64u RemainingSize, int64u MinBlockSize, const char* Name)
{
    if (!MinBlockSize)
    {
        Value = 0; // Avoiding loop when there is no data
        return;
    }
    auto MaxSize = RemainingSize / MinBlockSize;
    if (Value > MaxSize) {
        #if MEDIAINFO_TRACE || MEDIAINFO_CONFORMANCE
            conformance::args Args{{"name", Name}, {"actual", Value}, {"expected", MaxSize}};
        #endif //MEDIAINFO_TRACE || MEDIAINFO_CONFORMANCE
        #if MEDIAINFO_TRACE
            Param(Name, conformance::Text_Get(conformance::General_ElementValue_MoreThanPermitted, Args));
        #endif //MEDIAINFO_TRACE
        #if MEDIAINFO_CONFORMANCE
            // Name of the current element and of its parents, without the trace only elements (no code)
            auto Element_Level_Save = Element_Level;
            while (Element_Level && !Element[Element_Level].Code)
                Element_Level--;
            Element_Level++; // CreateElementName() does not include the last level
            auto FullName = CreateElementName();
            Element_Level = Element_Level_Save;

            Args.emplace(Args.begin(), "element", FullName);
            Fill_Conformance(conformance::General_ElementValue_MoreThanPermitted, std::move(Args));
        #else //MEDIAINFO_CONFORMANCE
            (void)Name;
        #endif //MEDIAINFO_CONFORMANCE
        Value = MaxSize;
    }
}


//***************************************************************************
// Element
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::Element_Begin()
{
    if (!Element_Begin_Common())
        return;

    //Level
    auto& Elem1 = Element[Element_Level];
    Element_Level++;
    auto& Elem = Element[Element_Level];

    //Element
    Elem.Code=0;
    Elem.Next=Elem1.Next;
    Elem.WaitForMoreData=Elem1.WaitForMoreData;
    Elem.UnTrusted=Elem1.UnTrusted;
    Elem.IsComplete=Elem1.IsComplete;

    //TraceNode
    #if MEDIAINFO_TRACE
    if (Trace_Activated)
        Element_Begin_TraceNode();
    #endif //MEDIAINFO_TRACE
}

//---------------------------------------------------------------------------
#if !MEDIAINFO_TRACE
void File__Analyze::Element_Begin_Named()
{
    const auto Level=Element_Level;
    Element_Begin();
    if (Element_Level!=Level)
        Element[Element_Level].WaitForMoreData=false; //As Element_Begin(Name) of the build with trace
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Begin(const Ztring &Name)
{
    if (!Element_Begin_Common())
        return;

    //Level
    auto& Elem1 = Element[Element_Level];
    Element_Level++;
    auto& Elem = Element[Element_Level];

    //Element
    Elem.Code=0;
    Elem.Next=Elem1.Next;
    Elem.WaitForMoreData=false;
    Elem.UnTrusted=Elem1.UnTrusted;
    Elem.IsComplete=Elem1.IsComplete;

    //TraceNode
    if (Trace_Activated)
    {
        Element_Begin_TraceNode();
        Element_Name(Name);
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Begin(const char* Name)
{
    if (!Element_Begin_Common())
        return;

    //Level
    auto& Elem1 = Element[Element_Level];
    Element_Level++;
    auto& Elem = Element[Element_Level];

    //Element
    Elem.Code=0;
    Elem.Next=Elem1.Next;
    Elem.WaitForMoreData=false;
    Elem.UnTrusted=Elem1.UnTrusted;
    Elem.IsComplete=Elem1.IsComplete;

    //TraceNode
    if (Trace_Activated)
    {
        Element_Begin_TraceNode();
        Element_Name(Name);
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Name(const Ztring &Name)
{
    //TraceNode
    if (Trace_Activated)
    {
        if (!Name.empty())
        {
            Ztring Name2=Name;
            Name2.FindAndReplace(__T("\r\n"), __T("__"), 0, Ztring_Recursive);
            Name2.FindAndReplace(__T("\r"), __T("_"), 0, Ztring_Recursive);
            Name2.FindAndReplace(__T("\n"), __T("_"), 0, Ztring_Recursive);
            if (Name2[0]==__T(' '))
                Name2[0]=__T('_');
            string Name2_UTF8=Name2.To_UTF8();
            Element[Element_Level].TraceNode.Set_Name(Trace_String(Name2_UTF8.data(), Name2_UTF8.size()));
        }
        else
            Element[Element_Level].TraceNode.Set_Name(Trace_String("(Empty)", 7));
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Name(const char* Name)
{
    //TraceNode
    if (!Trace_Activated)
        return;

    //ASCII names (the usual case) are used without conversion, with the same changes as in the Ztring version
    size_t Size=0;
    bool HasLineBreak=false;
    if (Name)
    {
        for (; Name[Size]; Size++)
        {
            const int8u C=(int8u)Name[Size];
            if (C>=0x80)
            {
                Element_Name(Ztring().From_UTF8(Name));
                return;
            }
            if (C=='\r' || C=='\n')
                HasLineBreak=true;
        }
    }
    auto& TraceNode=Element[Element_Level].TraceNode;
    if (!Size)
        TraceNode.Set_Name(Trace_String("(Empty)", 7));
    else if (!HasLineBreak && Name[0]!=' ')
        TraceNode.Set_Name(Trace_String(Name, Size));
    else
    {
        string Name2(Name, Size);
        for (size_t i=0; i<Size; i++)
            if (Name2[i]=='\r' || Name2[i]=='\n')
                Name2[i]='_';
        if (Name2[0]==' ')
            Name2[0]='_';
        TraceNode.Set_Name(Trace_String(Name2.data(), Size));
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Parser(const char* Parser)
{
    //Needed?
    if (Config_Trace_Level<=0.7)
        return;

    Trace_Info(Element[Element_Level].TraceNode, Parser, "Parser", (int8u)-1);
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Error(const char* Message)
{
    if (Trace_Activated)
        Trace_Info(Element[Element_Level].TraceNode, Message, "Error", (int8u)-1);
}
#endif //MEDIAINFO_TRACE
void File__Analyze::Element_Error(const char* Message, conformance::id Id)
{
    Element_Error(Message);
    Fill_Conformance(Id);
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Param_Error(const char* Message)
{
    if (Trace_Activated)
        Param_Info(Message, "Error");
}
#endif //MEDIAINFO_TRACE
void File__Analyze::Param_Error(const char* Message, conformance::id Id)
{
    Param_Error(Message);
    Fill_Conformance(Id);
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
element_details::Element_Node *File__Analyze::Get_Trace_Node(size_t level)
{
    if (level > Element_Level)
        return NULL;

    return &Element[level].TraceNode;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_End(const Ztring &Name)
{
    if (Element_Level_Overflow)
    {
        Element_End_Common_Flush();
        return;
    }

    //TraceNode
    if (Trace_Activated)
    {
        auto& Elem = Element[Element_Level]; 
        Elem.TraceNode.Size=Elem.Next-Elem.TraceNode.Pos;
        if (!Name.empty())
        {
            string Name_UTF8=Name.To_UTF8();
            Elem.TraceNode.Set_Name(Trace_String(Name_UTF8.data(), Name_UTF8.size()));
        }
    }

    Element_End_Common_Flush();
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_End(const char* Name)
{
    if (Element_Level_Overflow)
    {
        Element_End_Common_Flush();
        return;
    }

    //TraceNode
    if (Trace_Activated)
    {
        //ASCII names (the usual case) are used without conversion
        size_t Size=0;
        if (Name)
        {
            for (; Name[Size]; Size++)
            {
                if ((int8u)Name[Size]>=0x80)
                {
                    Element_End(Ztring().From_UTF8(Name));
                    return;
                }
            }
        }
        auto& Elem = Element[Element_Level];
        Elem.TraceNode.Size=Elem.Next-Elem.TraceNode.Pos;
        if (Size)
            Elem.TraceNode.Set_Name(Trace_String(Name, Size));
    }

    Element_End_Common_Flush();
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
const element_details::Element_Node_String& File__Analyze::Trace_String(const char* Data, size_t Size)
{
    static const element_details::Element_Node_String Empty;
    if (!Size)
        return Empty;

    //One slot per content hash, the same name used in each packet is stored once
    const size_t Trace_Strings_Size=1024;
    if (!Trace_Strings)
        Trace_Strings=new element_details::Element_Node_String[Trace_Strings_Size];
    int32u Hash=0x811C9DC5; //FNV-1a
    for (size_t i=0; i<Size; i++)
        Hash=(Hash^(int8u)Data[i])*0x01000193;
    element_details::Element_Node_String& String=Trace_Strings[Hash%Trace_Strings_Size];
    if (String.size()!=Size || std::memcmp(String.data(), Data, Size))
        String.assign(Data, Size);
    return String;
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Element - Common
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Analyze::Element_Begin_Common()
{
    if (Element_Level_Overflow || Element_Level>=Element.size()-1)
    {
        Element_Level_Overflow++;
        Trusted_IsNot("Too many nested elements");
        return false;
    }

    return true;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Begin_TraceNode()
{
    auto& Elem = Element[Element_Level];
    Elem.TraceNode.Init();
    Elem.TraceNode.Pos=File_Offset+Buffer_Offset+Element_Offset+(BS_BitOffset_Get()>>3); //Byte of the current bit, as for the fields; used in Element_End0()
    Elem.TraceNode.Size=Elem.Next-Elem.TraceNode.Pos;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
void File__Analyze::Element_End_Common_Flush()
{
    if (Element_Level_Overflow)
    {
        Element_Level_Overflow--;
        return;
    }

    auto& Elem1 = Element[Element_Level];

    #if MEDIAINFO_TRACE
    if (Trace_Activated)
    {
        //Size if not filled
        int64u Current=File_Offset+Buffer_Offset+Element_Offset+(BS_BitOffset_Get()+7)/8; //Byte after the last bit, an element ending inside a byte includes this byte
        if (Current<=Elem1.Next && Current>=Elem1.TraceNode.Pos) //Not if the parser read data stored before the element
            Elem1.TraceNode.Size=Current-Elem1.TraceNode.Pos;
    }
    #endif //MEDIAINFO_TRACE

    //Level
    if (Element_Level==0)
        return;

    //Element level
    Element_Level--;
    auto& Elem = Element[Element_Level];

    //Element
    Elem.UnTrusted=Elem1.UnTrusted;
    Elem.WaitForMoreData=Elem1.WaitForMoreData;

    #if MEDIAINFO_TRACE
    if (Trace_Activated)
    {
        Element_End_Common_Flush_Details();
    }
    #endif //MEDIAINFO_TRACE
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
void File__Analyze::Element_End_Common_Flush_Details()
{
    if (Trace_Activated)// && Config_Trace_Level!=0)
    {
        auto& Elem1 = Element[Element_Level + 1];
        auto& Elem = Element[Element_Level];
        if (!Elem1.WaitForMoreData && (Elem1.IsComplete || FrameIsAlwaysComplete || !Elem1.UnTrusted) && !Elem1.TraceNode.NoShow) //An untrusted element of a complete frame is not parsed again
        {
            //Info
            if (!Elem1.TraceNode.Value.empty())
                Elem.TraceNode.Value=Elem1.TraceNode.Value;

            //Element (content is moved)
            Elem.TraceNode.Add_Child(&Elem1.TraceNode);
            Elem1.TraceNode.Init();
        }
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
void File__Analyze::Element_Prepare (int64u Size)
{
    Element_Offset=0;
    Element_Size=Size;
    #if MEDIAINFO_TRACE
    Element[Element_Level].TraceNode.Size=Size;
    #endif //MEDIAINFO_TRACE
}

//***************************************************************************
// Information
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Info(const std::string& Value, size_t /*Element_Level_Minus*/)
{
    if (Config_Trace_Format==MediaInfo_Config::Trace_Format_CSV)
        return; //Do not display info

    //Handling a different level (only Element_Level_Minus to 1 is currently well supported)

    if (Config_Trace_Level==0 || !(Trace_Layers.to_ulong()&Config_Trace_Layers.to_ulong()))
        return;

    element_details::Element_Node node;
    node.Init();
    node.Set_Name(Trace_String(Value.data(), Value.size()));
    node.IsCat = true;
    node.Pos = File_Offset+Buffer_Offset+Element_Offset+BS_BitOffset_Get()/8;
    Element[Element_Level].TraceNode.Add_Child(&node);
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Next code planning
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::NextCode_Add (int64u Code)
{
    NextCode[Code]=true;
}

//---------------------------------------------------------------------------
void File__Analyze::NextCode_Clear ()
{
    NextCode.clear();
}

//---------------------------------------------------------------------------
bool File__Analyze::NextCode_Test ()
{
    if (NextCode.find(Element_Code)==NextCode.end())
    {
        Trusted_IsNot("Frames are not in the right order");
        return false;
    }

    return true;
}

//***************************************************************************
// Element trusting
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Trusted_IsNot (const char* Reason)
#else //MEDIAINFO_TRACE
void File__Analyze::Trusted_IsNot ()
#endif //MEDIAINFO_TRACE
{
    if (!Element[Element_Level].UnTrusted)
    {
        //Enough data?
        if (!FrameIsAlwaysComplete && !Element[Element_Level].IsComplete && (Buffer_Size - (Buffer_Offset + Element_Offset + BS->Offset_Get() + BT->Offset_Get()) < 64))
        {
            Element_WaitForMoreData();
            return;
        }

        #if MEDIAINFO_TRACE
            Param(Reason, 0);
        #endif //MEDIAINFO_TRACE

        Element[Element_Level].UnTrusted=true;
        Synched=false;
        if (!Status[IsFilled] && Trusted>0)
        {
            Trusted--;
            if (Trusted == 0 && !Status[IsAccepted])
                Reject();
        }
    }

    //Also when already not trusted, else a loop on the items of the element may never end
    if (BS && (BS->Offset_Get() || BS->Remain()))
        BS->Skip(BS->Remain());
    else if (BT && (BT->Offset_Get() || BT->Remain()))
        BT->Skip(BT->Remain());
    else
        Element_Offset=Element_Size;
}

//***************************************************************************
// Emulation prevention
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::Skip_EmulationPrevention()
{
    if (!Unescapes.empty() || Element_Offset<2 || Element_Offset>=Element_Size)
        return; //A copy has no emulation_prevention_three_byte
    const int8u* Begin=Buffer+Buffer_Offset+(size_t)Element_Offset;
    if (Begin[0]==0x03 && !Begin[-1] && !Begin[-2])
        Skip_B1(                                                "emulation_prevention_three_byte");
}

//---------------------------------------------------------------------------
int64u File__Analyze::EmulationPrevention_RawSize(int64u RbspSize, int64u &Count)
{
    const int8u* Begin=Buffer+Buffer_Offset+(size_t)Element_Offset;
    const int64u Max=Element_Size-Element_Offset;
    Count=0;
    if (!Unescapes.empty()) //A copy has no emulation_prevention_three_byte
        return RbspSize<=Max?RbspSize:(int64u)-1;
    int Zeros=0; //0x00 bytes before
    if (Element_Offset && !Begin[-1])
        Zeros=(Element_Offset>=2 && !Begin[-2])?2:1;
    int64u Raw=0;
    for (int64u Rbsp=0; Rbsp<RbspSize; Raw++)
    {
        if (Raw>=Max)
            return (int64u)-1;
        const int8u Byte=Begin[(size_t)Raw];
        if (Zeros>=2 && Byte==0x03)
        {
            Count++;
            Zeros=0;
            continue;
        }
        Zeros=Byte?0:(Zeros+1);
        Rbsp++;
    }
    return Raw;
}

//---------------------------------------------------------------------------
void File__Analyze::Element_Unescape_Begin(int64u RawSize, int64u MinSize)
{
    unescape Raw;
    Raw.Buffer=Buffer;
    Raw.Buffer_Offset=Buffer_Offset;
    Raw.Buffer_Size=Buffer_Size;
    Raw.File_Offset=File_Offset;
    Raw.Element_Size=Element_Size;

    //Copy without emulation_prevention_three_byte (none in a copy), completed with 0x00 bytes up to MinSize bytes
    const int8u* Begin=Buffer+Buffer_Offset+(size_t)Element_Offset;
    int8u* Copy=new int8u[(size_t)(RawSize>MinSize?RawSize:MinSize)];
    size_t Size=0;
    if (!Unescapes.empty())
    {
        std::memcpy(Copy, Begin, (size_t)RawSize);
        Size=(size_t)RawSize;
    }
    else
    {
        int Zeros=0; //0x00 bytes before
        if (Element_Offset && !Begin[-1])
            Zeros=(Element_Offset>=2 && !Begin[-2])?2:1;
        for (size_t i=0; i<(size_t)RawSize; i++)
        {
            const int8u Byte=Begin[i];
            if (Zeros>=2 && Byte==0x03)
            {
                Zeros=0;
                continue;
            }
            Zeros=Byte?0:(Zeros+1);
            Copy[Size++]=Byte;
        }
    }
    int64u Padding=0;
    if (Size<MinSize)
    {
        Padding=MinSize-Size;
        std::memset(Copy+Size, 0x00, (size_t)Padding);
        Size=(size_t)MinSize;
    }
    Raw.Element_Offset_End=Element_Offset+RawSize+Padding; //After the 0x00 bytes added, beyond the element if any
    Unescapes.push_back(Raw);
    File_Offset+=Buffer_Offset+Element_Offset;
    Buffer=Copy;
    Buffer_Offset=0;
    Buffer_Size=Size;
    Element_Offset=0;
    Element_Size=Size;
}

//---------------------------------------------------------------------------
void File__Analyze::Element_Unescape_End()
{
    if (Unescapes.empty())
        return;
    const unescape& Raw=Unescapes.back();
    delete[] Buffer;
    Buffer=Raw.Buffer;
    Buffer_Offset=Raw.Buffer_Offset;
    Buffer_Size=Raw.Buffer_Size;
    File_Offset=Raw.File_Offset;
    Element_Offset=Raw.Element_Offset_End;
    Element_Size=Raw.Element_Size;
    Unescapes.pop_back();
}

//***************************************************************************
// Bitstream bookmark
//***************************************************************************

//---------------------------------------------------------------------------
File__Analyze::bs_bookmark File__Analyze::BS_Bookmark(size_t NewSize)
{
    bs_bookmark B;
    auto RemainingSize=Data_BS_Remain();
    #if !MEDIAINFO_TRACE
        size_t BS_Size=(Element_Size-Element_Offset)*8;
    #endif //MEDIAINFO_TRACE
    auto AlreadyParsed=BS_Size-RemainingSize;
    if (NewSize>RemainingSize)
        NewSize=RemainingSize;
    B.BS_Save=*BS;
    B.Element_Offset=Element_Offset;
    B.Element_Size=Element_Size;
    B.Trusted=Trusted;
    B.UnTrusted=Element[Element_Level].UnTrusted;
    B.Synched=Synched;
    B.End=RemainingSize-NewSize;
    B.BitsNotIncluded=B.End%8;
    B.NewSize=NewSize+B.BitsNotIncluded;
    BS->Resize(B.NewSize);
    BS_Size=AlreadyParsed+B.NewSize;
    Element_Size=Element_Offset+(BS_Size+7)/8;
    Trusted=(size_t)-1; //Errors in the part do not count in the trust in the stream
    return B;
}

//---------------------------------------------------------------------------
bool File__Analyze::BS_Bookmark(bs_bookmark& B)
{
    auto BitsRemaining=Data_BS_Remain();
    if (BitsRemaining>B.BitsNotIncluded)
    {
        BitsRemaining-=B.BitsNotIncluded;
        Skip_BS(BitsRemaining,                                  BitsRemaining<8?"Padding":"Unknown");
    }
    else if (BitsRemaining<B.BitsNotIncluded)
        Trusted_IsNot("Too big");
    return BS_Bookmark_Restore(B);
}

//---------------------------------------------------------------------------
bool File__Analyze::BS_Bookmark_Restore(bs_bookmark& B)
{
    bool IsNotValid=!Trusted_Get();
    *BS=B.BS_Save; //Position at the end of the bookmarked part, wherever its parsing stopped
    BS->Skip(BS->Remain()-B.End);
    Element_Offset=B.Element_Offset;
    Element_Size=B.Element_Size;
    #if MEDIAINFO_TRACE
        BS_Size=(Element_Size-Element_Offset)*8;
    #endif //MEDIAINFO_TRACE
    Trusted=B.Trusted;
    Element[Element_Level].UnTrusted=B.UnTrusted;
    Synched=B.Synched;
    return IsNotValid;
}

//***************************************************************************
// Actions
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::Accept (const char* ParserName_Char)
{
    if (Status[IsAccepted] || Status[IsFinished])
        return;

    //In case of buffer interface without filename
    if (!IsSub && !Config->File_FileName_Get().empty())
        File_Name=Config->File_FileName_Get();

    if (ParserName.empty() && ParserName_Char)
        ParserName = ParserName_Char;

    Status[IsAccepted]=true;
    if (Count_Get(Stream_General)==0)
    {
        Stream_Prepare(Stream_General);
        Streams_Accept();
    }

    #if MEDIAINFO_EVENTS
        if (!IsSub)
        {
            EVENT_BEGIN (General, Parser_Selected, 0)
                std::memset(Event.Name, 0, 16);
            if (!ParserName.empty()) {
                MEDIAINFO_MSVC_SUPPRESS(4996, justification: "ensured it is null terminated") //'strncpy': This function or variable may be unsafe.
                strncpy(Event.Name, Ztring().From_UTF8(ParserName).To_Local().c_str(), 15);
                Event.Name[15] = '\0';
            }
            EVENT_END   ()

            #if MEDIAINFO_DEMUX && MEDIAINFO_NEXTPACKET
                if (!Demux_EventWasSent_Accept_Specific && Config->NextPacket_Get())
                    Config->Demux_EventWasSent=true;
            #endif //MEDIAINFO_DEMUX && MEDIAINFO_NEXTPACKET
        }

        Config->Event_Accepted(this);
    #endif //MEDIAINFO_EVENTS
}

void File__Analyze::Accept (File__Analyze* Parser)
{
    if (Parser==NULL)
        return;

    Parser->Accept();
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Update (const char* /*ParserName_Char*/)
#else //MEDIAINFO_TRACE
void File__Analyze::Update ()
#endif //MEDIAINFO_TRACE
{
    if (!Status[IsAccepted])
        return;

    Open_Buffer_Update();
}

void File__Analyze::Update (File__Analyze* Parser)
{
    if (Parser==NULL)
        return;

    Parser->Update();
}

//---------------------------------------------------------------------------
void File__Analyze::Fill (const char* ParserName_Char)
{
    if (!Status[IsAccepted] || Status[IsFilled] || Status[IsFinished])
        return;

    if (ParserName.empty() && ParserName_Char)
        ParserName = ParserName_Char;

    Streams_Fill();
    Status[IsFilled]=true;
    Status[IsUpdated]=true;

    //Instantaneous bitrate at the "fill" level
    if (File_Size==(int64u)-1 && FrameInfo.PTS!=(int64u)-1 && PTS_Begin!=(int64u)-1 && FrameInfo.PTS-PTS_Begin && StreamKind_Last!=Stream_General && StreamKind_Last!=Stream_Max)
    {
        Fill(StreamKind_Last, 0, "BitRate_Instantaneous", Buffer_TotalBytes*8*1000000000/(FrameInfo.PTS-PTS_Begin));
        Fill_SetOptions(StreamKind_Last, 0, "BitRate_Instantaneous", "N NI");
    }
}

void File__Analyze::Fill (File__Analyze* Parser)
{
    if (Parser==NULL)
        return;

    Parser->Fill();
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Finish (const char*)
#else //MEDIAINFO_TRACE
void File__Analyze::Finish ()
#endif //MEDIAINFO_TRACE
{
    if (Status[IsFinished])
        return;

    if (!ShouldContinueParsing && !Status[IsFilled])
        Fill();

    bool MustContinue=ShouldContinueParsing || Config->ParseSpeed>=1;

    //Frame count: Frame_Count_NotParsedIncluded is the count of frames before the position, the ones not parsed included
    //(e.g. after a jump), so the count of frames of the file only at its end. The parsing continues up to the end if the
    //file is less than 4 times the parsed data, else this count is unknown if the position is in the first quarter of the
    //file. After a jump far from the parsed data (e.g. GXF to the middle of the file, MXF at the end of the file after the
    //probe of captions in the middle), the parsing up to the end would read a large part of the file, and the count is the
    //one computed by the parser after the jump. The count of a sub-parser is managed by its container (e.g. the count of
    //frames of the track).
    if (!MustContinue && !IsSub && Frame_Count_NotParsedIncluded!=(int64u)-1)
    {
        if (File_Size!=(int64u)-1 && Buffer_TotalBytes+Buffer_Offset>File_Size/4)
            MustContinue=true;
        else if (File_Size==(int64u)-1 || File_Offset+Buffer_Offset<=File_Size/4)
            Frame_Count_NotParsedIncluded=(int64u)-1;
    }

    if (MustContinue)
        return;

    ForceFinish();
}

void File__Analyze::Finish (File__Analyze* Parser)
{
    ForceFinish(Parser); //The base parser wants, and is prepared to it, so nothing can be cancelled --> ForceFinish() instead of Finish()
}

//---------------------------------------------------------------------------
void File__Analyze::ForceFinish (const char* ParserName_Char)
{
    if (Status[IsFinished])
        return;

    if (Element_Level)
        Merge_Conformance(); //Items of the element being parsed keep their position

    #if MEDIAINFO_ADVANCED
        if (!IsSub && Config->TimeCode_Dumps)
            Config->TimeCode_Dumps_Jump(File_Offset+Buffer_Offset, (int64u)-1);
    #endif //MEDIAINFO_ADVANCED

    //The end of the data is the file size only for parsing the last data, the real file size is used for finishing (e.g. reading stopped by a read error)
    if (File_Size_Real!=(int64u)-1)
        File_Size=File_Size_Real;

    Element_Show(); //If Element_Level is >0, we must show what is in the details buffer
    if (!Data_Parse_IsRunning) //Else the parser continues the element and Data_Manage() ends the levels after it
        while (Element_Level>0)
            Element_End0(); //This is Finish, must flush

    if (ParserName.empty() && ParserName_Char)
        ParserName = ParserName_Char;

    if (Status[IsAccepted])
    {
        //Total file size
        #if MEDIAINFO_ADVANCED
            if (!IsSub && !(!Config->File_IgnoreSequenceFileSize_Get() || Config->File_Names.size()<=1) && Config->ParseSpeed>=1.0 && Config->File_Names.size()>1 && Config->File_Names_Pos+1>=Config->File_Names.size())
            {
                Fill (Stream_General, 0, General_FileSize, Config->File_Current_Size, 10, true);
            }
        #endif //MEDIAINFO_ADVANCED

        Fill();
        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent)
                return;
        #endif //MEDIAINFO_DEMUX
        if (FrameInfo.DTS==(int64u)-1 && FrameInfo_Previous.DTS!=(int64u)-1)
            FrameInfo=FrameInfo_Previous;
        Streams_Finish();
        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent)
                return;
        #endif //MEDIAINFO_DEMUX
        if (Status[IsUpdated])
        {
            Open_Buffer_Update();
            if (IsSub)
                Status[IsUpdated]=true; //We want that container merges the result
            #if MEDIAINFO_DEMUX
                if (Config->Demux_EventWasSent)
                    return;
            #endif //MEDIAINFO_DEMUX
        }
        Streams_Finish_Tags();
        Streams_Finish_Conformance();
        Streams_Finish_Global();
        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent)
                return;
        #endif //MEDIAINFO_DEMUX
        Ibi_Stream_Finish();
    }

    Status[IsFinished]=true;

    //Real stream size
    if (Config->ParseSpeed>=1 && StreamSource==IsStream && !StreamSource_IsShared && Buffer_TotalBytes && (File_Size!=(int64u)-1 || Buffer_TotalBytes<=File_Offset+Buffer_Size)) //With an unknown file size, a skip up to its end is not a size
    {
        //Exception with text streams embedded in video
        if (StreamKind_Last==Stream_Text)
            StreamKind_Last=Stream_Video;

        int64u StreamSize=Buffer_TotalBytes;
        if (Buffer_NotStreamBytes && File_Size!=(int64u)-1 && File_Size>Buffer_NotStreamBytes)
            StreamSize=File_Size-Buffer_NotStreamBytes;
        else if (StreamSize>FirstSynched_TagEnd)
            StreamSize-=FirstSynched_TagEnd; //The ID3v2 tags at the start, skipped before the first synchronization, are not stream data
        Fill(StreamKind_Last, 0, "StreamSize", StreamSize, 10, true);
    }

    //Frame count
    if (Config->ParseSpeed>=1 && StreamSource==IsStream && Frame_Count && Frame_Count!=(int64u)-1 && Retrieve_IsEmpty(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_FrameCount)))
        Fill(StreamKind_Last, 0, Fill_Parameter(StreamKind_Last, Generic_FrameCount), Frame_Count);
}

void File__Analyze::ForceFinish (File__Analyze* Parser)
{
    if (Parser==NULL)
        return;

    if (File_Offset+Buffer_Offset+Element_Size>=File_Size)
    {
        Element_Size=0;
        Parser->Buffer_Offset=(size_t)(Parser->File_Size-Parser->File_Offset);
    }

    Parser->ForceFinish();
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Reject (const char* ParserName)
#else //MEDIAINFO_TRACE
void File__Analyze::Reject ()
#endif //MEDIAINFO_TRACE
{
    if (Status[IsAccepted])
        return; //Do not reject if the stream was already accepted
    Status[IsFinished]=true;
    Clear();

    #if MEDIAINFO_TRACE
        if (ParserName)// && File_Offset+Buffer_Offset+Element_Size<File_Size)
        {
            bool MustElementBegin=Element_Level?true:false;
            if (Element_Level>0)
                Element_End0(); //Element
            Info(std::string(ParserName)+", rejected");
            if (MustElementBegin)
                Element_Level++;
        }
    #endif //MEDIAINFO_TRACE
}

void File__Analyze::Reject (File__Analyze* Parser)
{
    if (Parser==NULL)
        return;

    Parser->Reject();
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::GoTo (int64u GoTo, const char* ParserName)
{
    if (!Status[IsAccepted])
    {
        Reject();
        return;
    }

    Element_Show();

    if (IsSub && Config->ParseSpeed>=1)
        return;

    if (GoTo==File_Size)
    {
        BookMark_Get();
        if (File_GoTo==(int64u)-1)
            ForceFinish();
        return;
    }

    if (ShouldContinueParsing)
    {
        if (ParserName)
        {
            bool MustElementBegin=Element_Level?true:false;
            if (Element_Level>0)
                Element_End0(); //Element
            Info(std::string(ParserName)+", wants to go to somewhere, but should continue parsing");
            if (MustElementBegin)
                Element_Level++;
        }
        return;
    }

    if (IsSub)
    {
        if (ParserName)
        {
            bool MustElementBegin=Element_Level?true:false;
            if (Element_Level>0)
                Element_End0(); //Element
            Info(std::string(ParserName)+", wants to go to somewhere, but is sub, waiting data");
            if (MustElementBegin)
                Element_Level++;
        }
        return;
    }

    if (ParserName)
    {
        bool MustElementBegin=Element_Level?true:false;
        switch (Config_Trace_Format)
        {
            case MediaInfo_Config::Trace_Format_XML         : break;
            case MediaInfo_Config::Trace_Format_MICRO_XML   : break;
            default                                         : //TODO: find a better way to display jumps, both XML and Text
        if (Element_Level>0)
            Element_End0(); //Element
        Info(std::string(ParserName)+", jumping to offset "+Ztring::ToZtring(GoTo, 16).To_UTF8());
        if (MustElementBegin)
            Element_Level++; //Element
        }
    }

    #if MEDIAINFO_ADVANCED
        if (Config->TimeCode_Dumps)
            Config->TimeCode_Dumps_Jump(File_Offset+Buffer_Offset+Element_Offset, GoTo);
    #endif //MEDIAINFO_ADVANCED
    File_GoTo=GoTo;

    #if MEDIAINFO_EVENTS
        EVENT_BEGIN (General, Move_Request, 0)
            Event.StreamOffset=File_GoTo;
        EVENT_END   ()
    #endif //MEDIAINFO_EVENTS
}
#else //MEDIAINFO_TRACE
void File__Analyze::GoTo (int64u GoTo)
{
    if (!Status[IsAccepted])
    {
        Reject();
        return;
    }

    if (IsSub && Config->ParseSpeed>=1)
        return;

    if (GoTo==File_Size)
    {
        BookMark_Get();
        if (File_GoTo==(int64u)-1)
            ForceFinish();
        return;
    }

    if (ShouldContinueParsing)
    {
        return;
    }

    if (IsSub)
    {
        return;
    }

    #if MEDIAINFO_ADVANCED
        if (Config->TimeCode_Dumps)
            Config->TimeCode_Dumps_Jump(File_Offset+Buffer_Offset+Element_Offset, GoTo);
    #endif //MEDIAINFO_ADVANCED
    File_GoTo=GoTo;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::GoToFromEnd (int64u GoToFromEnd, const char* ParserName)
{
    if (GoToFromEnd>File_Size)
    {
        if (ParserName)
        {
            bool MustElementBegin=Element_Level?true:false;
            if (Element_Level>0)
                Element_End0(); //Element
            Info(std::string(ParserName)+", wants to go to somewhere, but not valid");
            if (MustElementBegin)
                Element_Level++;
        }
        return;
    }

    if (File_Size==(int64u)-1 && !IsSub) //A sub-parser does not jump, with a known size too, its container decides
    {
        #if MEDIAINFO_SEEK
            if (
                #if MEDIAINFO_ADVANCED
                Config->File_IgnoreSequenceFileSize_Get() &&
                #endif //MEDIAINFO_ADVANCED
                GoToFromEnd)
            {
                File_GoTo=Config->File_Names.size()-1;
                File_Offset=(int64u)-1;
                Config->File_Current_Offset=(int64u)-1;
                Config->File_GoTo_IsFrameOffset=true;
            }
            else
        #endif //MEDIAINFO_SEEK
                ForceFinish(); //We can not jump
        return;
    }

    GoTo(File_Size-GoToFromEnd, ParserName);
}
#else //MEDIAINFO_TRACE
void File__Analyze::GoToFromEnd (int64u GoToFromEnd)
{
    if (GoToFromEnd>File_Size)
        return;

    if (File_Size==(int64u)-1 && !IsSub) //A sub-parser does not jump, with a known size too, its container decides
    {
        #if MEDIAINFO_SEEK
            if (
                #if MEDIAINFO_ADVANCED
                Config->File_IgnoreSequenceFileSize_Get() &&
                #endif //MEDIAINFO_ADVANCED
                GoToFromEnd)
            {
                File_GoTo=Config->File_Names.size()-1;
                File_Offset=(int64u)-1;
                Config->File_Current_Offset=(int64u)-1;
                Config->File_GoTo_IsFrameOffset=true;
            }
            else
        #endif //MEDIAINFO_SEEK
                ForceFinish(); //We can not jump
        return;
    }

    GoTo(File_Size-GoToFromEnd);
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
int64u File__Analyze::Element_Code_Get (size_t Level)
{
    return Element[Level].Code;
}

//---------------------------------------------------------------------------
int64u File__Analyze::Element_TotalSize_Get (size_t LevelLess)
{
    return Element[Element_Level-LevelLess].Next-(File_Offset+Buffer_Offset);
}

//---------------------------------------------------------------------------
bool File__Analyze::Element_IsComplete_Get ()
{
    return Element[Element_Level].IsComplete;
}

//---------------------------------------------------------------------------
void File__Analyze::Element_ThisIsAList ()
{
    Element_WantNextLevel=true;
}

//---------------------------------------------------------------------------
void File__Analyze::Element_WaitForMoreData ()
{
    //if (File_Offset+Buffer_Size<File_Size)
        Element[Element_Level].WaitForMoreData=true;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_DoNotTrust (const char* Reason)
#else //MEDIAINFO_TRACE
void File__Analyze::Element_DoNotTrust ()
#endif //MEDIAINFO_TRACE
{
    #if MEDIAINFO_TRACE
        Trusted_IsNot(Reason);
    #else //MEDIAINFO_TRACE
        Trusted_IsNot();
    #endif //MEDIAINFO_TRACE
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_DoNotShow ()
{
    Element[Element_Level].TraceNode.NoShow=true;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_DoNotShow_Children ()
{
    auto& Elem = Element[Element_Level];
    const size_t ChildrenCount = Elem.TraceNode.Children.size();
    for (size_t i = 0; i < ChildrenCount; ++i)
    {
        if (!Elem.TraceNode.Children[i])
            continue;
        Elem.TraceNode.Children[i]->NoShow=true;
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Remove_Children_IfNoErrors ()
{
    auto& Elem = Element[Element_Level];
    const size_t ChildrenCount = Elem.TraceNode.Children.size();
    for (size_t i = 0; i < ChildrenCount; ++i)
    {
        if (!Elem.TraceNode.Children[i])
            continue;
        delete Elem.TraceNode.Children[i];
        Elem.TraceNode.Children[i] = NULL;
    }

    Elem.TraceNode.Children.clear();
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Children_IfNoErrors ()
{
    if (Element[Element_Level].TraceNode.HasError)
        return;

    //TODO: option to keep the nodes
    // Element_DoNotShow_Children();
    Element_Remove_Children_IfNoErrors();
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Set_Remove_Children_IfNoErrors ()
{
    Element[Element_Level].TraceNode.RemoveIfNoErrors = true;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Show ()
{
    Element[Element_Level].TraceNode.NoShow=false;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Show_Children ()
{
    auto& Elem = Element[Element_Level];
    const size_t ChildrenCount = Elem.TraceNode.Children.size();
    for (size_t i = 0; i < ChildrenCount; ++i)
    {
        if (!Elem.TraceNode.Children[i])
            continue;
        Elem.TraceNode.Children[i]->NoShow=false;
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
bool File__Analyze::Element_Show_Get ()
{
    return !Element[Element_Level].TraceNode.NoShow;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Element_Show_Add (File__Analyze* node)
{
    if (!node)
        return;

    //From Sub
    Element[Element_Level].TraceNode.Add_Child(&node->Element[0].TraceNode);
    node->Element[0].TraceNode.Init();
}
#endif //MEDIAINFO_TRACE

#if MEDIAINFO_TRACE
void File__Analyze::Trace_Layers_Update(size_t Layer)
{
    if (Layer!=(size_t)-1)
    {
        Trace_Layers.reset();
        Trace_Layers.set(Layer);
    }
    Trace_Activated=(Config_Trace_Level!=0 && (Trace_Layers&Config_Trace_Layers)!=0);
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Status
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Analyze::Element_IsOK ()
{
    if (BS && BS->EmulationPrevention_Get())
    {
        BS->Sync(); //Emulation prevention bytes a skip went over: a skip beyond the readable bits underruns here
        if (BS->BufferUnderRun()) //The size checks count the emulation_prevention_three_byte, a read may underrun after them
            Trusted_IsNot("Size is wrong");
    }

    auto& Elem = Element[Element_Level];
    return !Elem.WaitForMoreData && !Elem.UnTrusted;
}

//---------------------------------------------------------------------------
bool File__Analyze::Element_IsNotFinished ()
{
    if (BS->Remain()>0 || Element_Offset+BS->Offset_Get()<Element_Size)
        return true;
    else
        return false;
}

//---------------------------------------------------------------------------
bool File__Analyze::Element_IsWaitingForMoreData ()
{
    return Element[Element_Level].WaitForMoreData;
}

//***************************************************************************
// BookMarks
//***************************************************************************

//---------------------------------------------------------------------------
void File__Analyze::BookMark_Set (size_t Element_Level_ToSet)
{
    Element_Level_ToSet=Element_Level;
    BookMark_Element_Level=Element_Level_ToSet;
    BookMark_Code.resize(BookMark_Element_Level+1);
    BookMark_Next.resize(BookMark_Element_Level+1);
    for (size_t Pos=0; Pos<=BookMark_Element_Level; Pos++)
    {
        BookMark_Code[Pos]=Element[Pos].Code;
        BookMark_Next[Pos]=Element[Pos].Next;
    }
    BookMark_GoTo=File_Offset+Buffer_Offset+Element_Offset;
}

//---------------------------------------------------------------------------
void File__Analyze::BookMark_Get ()
{
    if (!BookMark_Needed())
        return;

    Element_Show();
    while (Element_Level>0)
        Element_End0();
    while (Element_Level<BookMark_Element_Level)
    {
        Element_Begin1("Restarting parsing...");
        Element_WantNextLevel=true;
    }

    if (!BookMark_Code.empty())
    {
        for (size_t Pos=0; Pos<=BookMark_Element_Level; Pos++)
        {
            Element[Pos].Code=BookMark_Code[Pos];
            Element[Pos].Next=BookMark_Next[Pos];
        }
        BookMark_Code.clear();
        BookMark_Next.clear();
        BookMark_Element_Level=0;
    }
    if (File_GoTo==(int64u)-1)
    {
        File_GoTo=BookMark_GoTo;
    }

    #if MEDIAINFO_TRACE
        Trace_Levels_Restart(File_GoTo);
    #endif //MEDIAINFO_TRACE
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Trace_Levels_Restart(int64u Offset)
{
    //Levels begun for a parsing restarting at Offset start there, not at the current offset
    if (!Trace_Activated || Offset>=File_Size)
        return;
    for (size_t Pos=1; Pos<=Element_Level; Pos++)
    {
        auto& Elem=Element[Pos];
        Elem.TraceNode.Pos=Offset;
        Elem.TraceNode.Size=Elem.Next>Offset?(Elem.Next-Offset):0;
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
void File__Analyze::Details_Clear()
{
    Details->clear();
    Element[0].TraceNode.Init();
}
#endif //MEDIAINFO_TRACE

#if MEDIAINFO_EVENTS
void File__Analyze::Event_Prepare(struct MediaInfo_Event_Generic* Event, int32u Event_Code, size_t Event_Size)
{
    memset(Event, 0x00, Event_Size);
    Event->EventCode=Event_Code;
    Event->EventSize=Event_Size;
    Event->StreamIDs_Size=StreamIDs_Size;
    memcpy_Unaligned_Unaligned_Once1024(Event->StreamIDs, StreamIDs, 128);
    memcpy(Event->StreamIDs_Width, StreamIDs_Width, sizeof(StreamIDs_Width));
    memcpy(Event->ParserIDs, ParserIDs, sizeof(ParserIDs));
    Event->StreamOffset=File_Offset+Buffer_Offset+Element_Offset;
    Event->FrameNumber=Frame_Count_NotParsedIncluded;
    Event->PCR=FrameInfo.PCR;
    Event->DTS=(FrameInfo.DTS==(int64u)-1?FrameInfo.PTS:FrameInfo.DTS);
    Event->PTS=FrameInfo.PTS;
    Event->DUR=FrameInfo.DUR;
    //Event->FrameNumber_PresentationOrder=FrameNumber_PresentationOrder;
}
#endif //MEDIAINFO_EVENTS

//***************************************************************************
// Demux
//***************************************************************************
#if MEDIAINFO_DEMUX
void File__Analyze::Demux (const int8u* Buffer, size_t Buffer_Size, contenttype Content_Type, const int8u* /*xx*/, size_t /*xxx*/)
{
    if (!(Config_Demux&Demux_Level))
        return;

    #if MEDIAINFO_DEMUX && MEDIAINFO_SEEK
        if (Config->Demux_IsSeeking)
            return;
    #endif //MEDIAINFO_SEEK

    #if MEDIAINFO_EVENTS
        //Demux
        if (StreamIDs_Size)
            StreamIDs[StreamIDs_Size-1]=Element_Code;

        EVENT_BEGIN(Global, Demux, 4)
            if (StreamIDs_Size)
                Event.EventCode|=((int32u)ParserIDs[StreamIDs_Size-1]<<24);
            Event.Content_Type=(int8u)Content_Type;
            Event.Content_Size=Buffer_Size;
            Event.Content=Buffer;
            Event.Flags=0;
            if (Demux_random_access)
                Event.Flags|=0x1; //Bit 0
            Event.Offsets_Size=Offsets_Buffer.size();
            std::vector<int64u> Offsets_Stream_Temp;
            std::vector<int64u> Offsets_Buffer_Temp;
            float64 Ratio=1;
            if (OriginalBuffer_Size)
                Ratio=((float64)File__Analyze::OriginalBuffer_Size)/File__Analyze::Buffer_Size;
            if (Offsets_Buffer.empty())
            {
                Event.Offsets_Stream=NULL;
                Event.Offsets_Content=NULL;
            }
            else if (Buffer_Offset+Element_Offset)
            {
                Offsets_Stream_Temp=Offsets_Stream;
                Offsets_Buffer_Temp=Offsets_Buffer;
                size_t Pos=0;
                if (Offsets_Buffer.size()>=2 && Offsets_Buffer.size()%2==0 && Offsets_Buffer[0]==Offsets_Buffer[1])
                {
                    while (Pos+2<Offsets_Buffer_Temp.size() && Offsets_Buffer_Temp[Pos+2]<Buffer_Offset+Element_Offset)
                        Pos+=2;
                    if (Pos)
                    {
                        Offsets_Buffer_Temp.erase(Offsets_Buffer_Temp.begin(), Offsets_Buffer_Temp.begin()+Pos);
                        Offsets_Stream_Temp.erase(Offsets_Stream_Temp.begin(), Offsets_Stream_Temp.begin()+Pos);
                        Event.Offsets_Size-=Pos;
                    }
                    Offsets_Stream_Temp[0]+=(Buffer_Offset+Element_Offset)/2-Offsets_Buffer_Temp[0];
                    Offsets_Stream_Temp[1]+=(Buffer_Offset+Element_Offset)/2-Offsets_Buffer_Temp[1];
                    Offsets_Buffer_Temp[0]=0;
                    Offsets_Buffer_Temp[1]=0;
                    for (size_t Pos=2; Pos<Offsets_Buffer_Temp.size(); Pos+=2)
                    {
                        Offsets_Buffer_Temp[Pos]-=(Buffer_Offset+Element_Offset)/2;
                        Offsets_Buffer_Temp[Pos+1]-=(Buffer_Offset+Element_Offset)/2;
                    }
                }
                else
                {
                    while (Pos+1<Offsets_Buffer_Temp.size() && Offsets_Buffer_Temp[Pos+1]<(Buffer_Offset+Element_Offset)*Ratio)
                        Pos++;
                    if (Pos)
                    {
                        Offsets_Buffer_Temp.erase(Offsets_Buffer_Temp.begin(), Offsets_Buffer_Temp.begin()+Pos);
                        Offsets_Stream_Temp.erase(Offsets_Stream_Temp.begin(), Offsets_Stream_Temp.begin()+Pos);
                        Event.Offsets_Size-=Pos;
                    }
                    Offsets_Stream_Temp[0]+=float64_int64s((Buffer_Offset+Element_Offset)*Ratio)-Offsets_Buffer_Temp[0];
                    Offsets_Buffer_Temp[0]=0;
                    for (size_t Pos=1; Pos<Offsets_Buffer_Temp.size(); Pos++)
                        Offsets_Buffer_Temp[Pos]-=float64_int64s((Buffer_Offset+Element_Offset)*Ratio);
                }
                Event.Offsets_Stream=&Offsets_Stream_Temp.front();
                Event.Offsets_Content=&Offsets_Buffer_Temp.front();
            }
            else
            {
                Event.Offsets_Stream=&Offsets_Stream.front();
                Event.Offsets_Content=&Offsets_Buffer.front();
            }
            Event.OriginalContent_Size=OriginalBuffer_Size?((size_t)float64_int64s(((float64)(Element_Size-Element_Offset))*Ratio)):0;
            Event.OriginalContent=OriginalBuffer_Size?(OriginalBuffer+(size_t)float64_int64s(((float64)(Buffer_Offset+Element_Offset))*Ratio)):NULL;
        EVENT_END()

        if (StreamIDs_Size)
            StreamIDs[StreamIDs_Size-1]=(int64u)-1;
        #if MEDIAINFO_DEMUX && MEDIAINFO_NEXTPACKET
            if (Status[IsAccepted] && Config->NextPacket_Get())
                Config->Demux_EventWasSent=true;
        #endif //MEDIAINFO_DEMUX && MEDIAINFO_NEXTPACKET
        if (StreamIDs_Size)
            StreamIDs[StreamIDs_Size-1]=(int64u)-1;
    #endif //MEDIAINFO_EVENTS
}
#endif //MEDIAINFO_DEMUX

#if MEDIAINFO_DEMUX
void File__Analyze::Demux_UnpacketizeContainer_Demux (bool random_access)
{
    Demux_random_access=random_access;

    if (StreamIDs_Size>=2)
        Element_Code=StreamIDs[StreamIDs_Size-2];
    StreamIDs_Size--;
    Demux(Buffer+Buffer_Offset, Demux_Offset-Buffer_Offset, ContentType_MainStream);
    StreamIDs_Size++;
    if (StreamIDs_Size>=2)
        StreamIDs[StreamIDs_Size-2]=Element_Code;
    Demux_UnpacketizeContainer_Demux_Clear();
}

bool File__Analyze::Demux_UnpacketizeContainer_Test_OneFramePerFile ()
{
    if (!IsSub && Buffer_Size<Config->File_Current_Size-Config->File_Current_Offset)
    {
        size_t* File_Buffer_Size_Hint_Pointer=Config->File_Buffer_Size_Hint_Pointer_Get();
        if (File_Buffer_Size_Hint_Pointer)
            (*File_Buffer_Size_Hint_Pointer) = (size_t)(Config->File_Current_Size - Config->File_Current_Offset - Buffer_Size);
        return false;
    }

    float64 Demux_Rate=Config->Demux_Rate_Get();
    if (!Demux_Rate)
        Demux_Rate=24;
    if (Frame_Count_NotParsedIncluded!=(int64u)-1)
        FrameInfo.DTS=float64_int64s(Frame_Count_NotParsedIncluded*1000000000/Demux_Rate);
    else
        FrameInfo.DTS=(int64u)-1;
    FrameInfo.PTS=FrameInfo.DTS;
    FrameInfo.DUR=float64_int64s(1000000000/Demux_Rate);
    Demux_Offset=Buffer_Size;
    Demux_UnpacketizeContainer_Demux();

    return true;
}

void File__Analyze::Demux_UnpacketizeContainer_Demux_Clear ()
{
    Demux_TotalBytes=Buffer_TotalBytes+Demux_Offset;
    Demux_Offset=0;
    //if (Frame_Count || Field_Count)
    //    Element_End0();
    //Element_Begin1("Frame or Field");
}
#endif //MEDIAINFO_DEMUX

//***************************************************************************
// Decode
//***************************************************************************

#if MEDIAINFO_DECODE

//---------------------------------------------------------------------------
void File__Analyze::Decoded (const int8u* Buffer, size_t Buffer_Size)
{
    if (!Buffer_Size)
        return;

    #if MEDIAINFO_EVENTS
        //Demux
        if (StreamIDs_Size)
            StreamIDs[StreamIDs_Size-1]=Element_Code;

        EVENT_BEGIN(Global, Decoded, 0)
            if (StreamIDs_Size)
                Event.EventCode|=((int32u)ParserIDs[StreamIDs_Size-1]<<24);
            Event.Content_Size=Buffer_Size;
            Event.Content=Buffer;
            Event.Flags=0;
        EVENT_END()
    #else //MEDIAINFO_EVENTS
        (void)Buffer;
    #endif //MEDIAINFO_EVENTS
}

#endif //MEDIAINFO_DECODE

//***************************************************************************
// Conformance
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Fill_Conformance(conformance::id Id, conformance::args Args, bitset8 Flags, stream_t StreamKind, size_t StreamPos, int64u Offset)
{
    if (Offset == Conformance_Offset_Parser) {
        Conformance_Position_Update();
        auto& Data = *(conformance_data*)Conformance_Data;
        Data.SubFramePos = (int64u)-1;
        Conformance_Position_Adjust(Data.Frame_Count, Data.Frame_Count_NotParsedIncluded, Data.SubFramePos);
        Data.Fill_Conformance(Id, std::move(Args), Flags, StreamKind, StreamPos);
        return;
    }

    //Position given by the caller, without frame or time, for this message only; without offset the message is about the whole stream, as its configuration
    Conformance_Data_Init();
    auto& Data = *(conformance_data*)Conformance_Data;
    Data.SubFramePos = (int64u)-1;
    Data.Frame_Count = (int64u)-1;
    Data.Frame_Count_NotParsedIncluded = (int64u)-1;
    Data.PTS = (int64u)-1;
    Data.File_Offset = Offset;
    Data.Fill_Conformance(Id, std::move(Args), Flags, StreamKind, StreamPos);
    Data.Merge_Conformance(Offset == (int64u)-1);
}
void File__Analyze::Conformance_Data_Init()
{
    if (!Conformance_Data) {
        Conformance_Data = new conformance_data(this);
        ((conformance_data*)Conformance_Data)->Warning_Error = MediaInfoLib::Config.WarningError();
    }
}
void File__Analyze::Conformance_Position_Update()
{
    Conformance_Data_Init();
    auto& Data = *(conformance_data*)Conformance_Data;
    Data.Frame_Count = Frame_Count;
    Data.Frame_Count_NotParsedIncluded = Frame_Count_NotParsedIncluded;
    if (IsSub) {
        if (Frame_Count != (int64u)-1) {
            Data.Frame_Count -= Frame_Count_InThisBlock;
        }
        if (Frame_Count_NotParsedIncluded != (int64u)-1) {
            Data.Frame_Count_NotParsedIncluded -= Frame_Count_InThisBlock;
        }
    }
    Data.PTS = FrameInfo.PTS == (int64u)-1 ? FrameInfo.DTS : FrameInfo.PTS;
    if (FrameInfo.PTS != (int64u)-1 && PTS_Begin != (int64u)-1)
        Data.PTS -= PTS_Begin;
    if (Data.PTS != (int64u)-1) {
        if (Frame_Count_InThisBlock) {
            Data.PTS -= FrameInfo.DUR;
        }
    }
    Data.File_Offset = File_Offset + Buffer_Offset + Element_Offset + BS->Offset_Get() + BT->Offset_Get(); //BS or BT, the other one is not attached
}
#endif

//---------------------------------------------------------------------------
bool File__Analyze::conformance_errors::Add(conformance::id Id, conformance::args Args)
{
    #if MEDIAINFO_CONFORMANCE
        //Errors differing only by their actual and expected values are listed once per stream, with the first values
        size_t Key_Size;
        auto Value=conformance::Text_Get(Id, Args, &Key_Size);
        for (const auto& Item : *this)
            if (Item.StreamID==StreamID && Item.Key_Size==Key_Size && !Item.Value.compare(0, Key_Size, Value, 0, Key_Size))
                return StopAtFirst;
        push_back({Id, std::move(Args), std::move(Value), StreamID, Key_Size});
    #else //MEDIAINFO_CONFORMANCE
        //Only the presence of errors is used
        push_back({Id, std::move(Args), string(), StreamID, 0});
    #endif //MEDIAINFO_CONFORMANCE
    return StopAtFirst;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Fill_Conformance(const conformance_errors& Errors, const string& Profile, stream_t StreamKind_Default, size_t StreamPos_Default, const char* Field)
{
    if (Errors.empty())
        return;

    //Name of the specification adding the constraints, as in the text of the messages (e.g. "SMPTE_ST_2067-2" is "SMPTE ST 2067-2")
    auto AdditionalConstraint=Profile;
    if (!AdditionalConstraint.rfind("SMPTE_", 0))
        replace(AdditionalConstraint.begin(), AdditionalConstraint.end(), '_', ' ');

    //Errors are about a whole stream, no offset is provided
    Merge_Conformance(true); //Errors not merged yet keep their position
    const auto File_Offset_Save=File_Offset;
    File_Offset=(int64u)-1-(Buffer_Offset+Element_Offset);
    for (const auto& Error : Errors)
    {
        //Stream with the ID of the error (or with this ID before a dash, e.g. for a sub-stream), else default stream with the ID in the message
        auto StreamKind=StreamKind_Default;
        auto StreamPos=StreamPos_Default;
        auto StreamFound=false;
        if (!Error.StreamID.empty())
        {
            const auto StreamID=Ztring().From_UTF8(Error.StreamID);
            for (size_t StreamKind_Pos=Stream_General+1; StreamKind_Pos<Stream_Max && !StreamFound; StreamKind_Pos++)
                for (size_t StreamPos_Pos=0; StreamPos_Pos<Count_Get((stream_t)StreamKind_Pos); StreamPos_Pos++)
                {
                    const auto& ID=Retrieve((stream_t)StreamKind_Pos, StreamPos_Pos, General_ID);
                    if (ID==StreamID || (ID.size()>StreamID.size() && ID[StreamID.size()]==__T('-') && !ID.compare(0, StreamID.size(), StreamID)))
                    {
                        StreamKind=(stream_t)StreamKind_Pos;
                        StreamPos=StreamPos_Pos;
                        StreamFound=true;
                        break;
                    }
                }
        }
        //Text with the specification adding the constraint, and with the ID if its stream is not found
        auto Value=Error.Value;
        conformance::Text_AdditionalConstraint_Add(Value, AdditionalConstraint);
        const auto StreamID=StreamFound?string():Error.StreamID;
        conformance::Text_StreamID_Add(Value, StreamID);
        Conformance_Position_Update();
        ((conformance_data*)Conformance_Data)->Fill_Conformance(Error.Id, conformance::args(Error.Args), Field?string(Field):conformance::Field_Get(Error.Id, Error.Args), std::move(Value), {}, Conformance_Max, StreamKind, StreamPos, AdditionalConstraint, StreamID);
    }
    Merge_Conformance(true);
    File_Offset=File_Offset_Save;
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Fill_Conformance_Text(stream_t StreamKind, size_t StreamPos, const string& Field, const string& Text, const string& Data, bool ReplaceYes)
{
    //Parent fields, after the "Conformance<Level>" one
    for (auto Space = Field.find(' '); Space != string::npos;) {
        Space = Field.find(' ', Space + 1);
        if (Space == string::npos) {
            break;
        }
        const auto Parent = Field.substr(0, Space);
        if (Retrieve_IsEmpty(StreamKind, StreamPos, Parent.c_str())) {
            Fill(StreamKind, StreamPos, Parent.c_str(), "Yes");
        }
    }

    if (ReplaceYes && Retrieve(StreamKind, StreamPos, Field.c_str()) == __T("Yes")) {
        Clear(StreamKind, StreamPos, Field.c_str());
    }
    const auto IsNew = Retrieve_IsEmpty(StreamKind, StreamPos, Field.c_str());
    Fill(StreamKind, StreamPos, Field.c_str(), Text);
    if (!Data.empty()) {
        Fill_SetConformance(StreamKind, StreamPos, Field.c_str(), Data, IsNew);
    }
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
void File__Analyze::Fill_Conformance_Field(stream_t StreamKind, size_t StreamPos, conformance::id Id, const conformance::args& Args, bool Replace)
{
    const auto& Message = conformance::Message_Get(Id);
    const auto Field = string("Conformance") + Conformance_Type_String[Message.Level] + ' ' + conformance::Field_Get(Id, Args);
    const auto Text = conformance::Text_Get(Id, Args);
    #if MEDIAINFO_CONFORMANCE
        const auto IsNew = Replace || Retrieve_IsEmpty(StreamKind, StreamPos, Field.c_str());
    #endif //MEDIAINFO_CONFORMANCE
    Fill(StreamKind, StreamPos, Field.c_str(), Text, true, Replace);
    #if MEDIAINFO_CONFORMANCE
        conformance::data Data;
        conformance::Data_Set(Data, Id, Args);
        Fill_SetConformance(StreamKind, StreamPos, Field.c_str(), conformance::Data_Serialize(Data), IsNew);
    #endif //MEDIAINFO_CONFORMANCE
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
struct conformance_pending
{
    vector<field_value>             ConformanceErrors[Conformance_Max];
};
std::shared_ptr<void> File__Analyze::Conformance_Pending_Get()
{
    if (!Conformance_Data) {
        return {};
    }
    auto& Data = *(conformance_data*)Conformance_Data;
    bool IsEmpty = true;
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        if (!Data.ConformanceErrors[Level].empty()) {
            IsEmpty = false;
        }
    }
    if (IsEmpty) {
        return {};
    }
    auto Pending = std::make_shared<conformance_pending>();
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        Pending->ConformanceErrors[Level] = Data.ConformanceErrors[Level];
    }
    return Pending;
}
void File__Analyze::Conformance_Pending_Set(const std::shared_ptr<void>& Pending)
{
    if (!Conformance_Data) {
        return;
    }
    auto& Data = *(conformance_data*)Conformance_Data;
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        if (Pending) {
            Data.ConformanceErrors[Level] = ((conformance_pending*)Pending.get())->ConformanceErrors[Level];
        }
        else {
            Data.ConformanceErrors[Level].clear();
        }
    }
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Clear_Conformance()
{
    if (!Conformance_Data) {
        return;
    }
    auto& Data = *(conformance_data*)Conformance_Data;
    Data.Clear_Conformance();
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Merge_Conformance(bool FromConfig)
{
    if (!Conformance_Data) {
        return;
    }
    auto& Data = *(conformance_data*)Conformance_Data;
    Data.Merge_Conformance(FromConfig);
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Merge_Conformance(File__Analyze& Sub)
{
    if (!Sub.Conformance_Data) {
        return;
    }
    auto& Sub_Data = *(conformance_data*)Sub.Conformance_Data;
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        auto& Conformance = Sub_Data.ConformanceErrors[Level];
        for (auto& FieldValue : Conformance) {
            Conformance_Position_Update();
            auto& Items = ((conformance_data*)Conformance_Data)->ConformanceErrors[Level];
            const auto Items_Size = Items.size();
            const auto File_Offset_Min = FieldValue.FramePoss[0].File_Offset_Min;
            ((conformance_data*)Conformance_Data)->SubFramePos = FieldValue.FramePoss[0].SubFramePos_Min;
            ((conformance_data*)Conformance_Data)->Fill_Conformance(FieldValue.Id, std::move(FieldValue.Args), std::move(FieldValue.Field), std::move(FieldValue.Value), FieldValue.Flags, (conformance_type)Level, FieldValue.StreamKind, FieldValue.StreamPos, FieldValue.AdditionalConstraint, FieldValue.StreamID);
            if (Items.size() > Items_Size) {
                Items.back().FramePoss[0].File_Offset_Min = File_Offset_Min; //Position in the sub-parser, frame of this parser
            }
        }
        Conformance.clear();
    }
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::Streams_Finish_Conformance(stream_t StreamKind, size_t StreamPos)
{
    if (!Conformance_Data) {
        return;
    }
    auto& Data = *(conformance_data*)Conformance_Data;
    if (StreamKind != Stream_Max && StreamPos != (size_t)-1)
    {
        Data.StreamKind_Last = StreamKind;
        Data.StreamPos_Last = StreamPos;
    }
    if (IsSub)
    {
        for (size_t StreamKind = Stream_General + 1; StreamKind < Stream_Max; StreamKind++) {
            if (Count_Get((stream_t)StreamKind)) {
                Data.StreamKind_Last = (stream_t)StreamKind;
            }
        }
    }
    Data.Streams_Finish_Conformance();
}

//---------------------------------------------------------------------------
void File__Analyze::Conformance_Stream_Move(stream_t StreamKind, size_t StreamPos, size_t StreamPos_Target)
{
    if (!Conformance_Data) {
        return;
    }
    auto& Data = *(conformance_data*)Conformance_Data;
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        for (auto Items : { &Data.ConformanceErrors_Total[Level], &Data.ConformanceErrors[Level] }) {
            for (auto& Item : *Items) {
                if (Item.StreamKind == StreamKind && Item.StreamPos == StreamPos) {
                    Item.StreamPos = StreamPos_Target;
                }
            }
        }
    }
}

//---------------------------------------------------------------------------
void File__Analyze::Conformance_Stream_Erase(stream_t StreamKind, size_t StreamPos)
{
    if (!Conformance_Data) {
        return;
    }
    auto& Data = *(conformance_data*)Conformance_Data;
    for (size_t Level = 0; Level < Conformance_Max; Level++) {
        for (auto Items : { &Data.ConformanceErrors_Total[Level], &Data.ConformanceErrors[Level] }) {
            for (auto& Item : *Items) {
                if (Item.StreamKind == StreamKind && Item.StreamPos != (size_t)-1 && Item.StreamPos > StreamPos) {
                    Item.StreamPos--;
                }
            }
        }
    }
    if (Data.StreamKind_Last == StreamKind && Data.StreamPos_Last > StreamPos) {
        Data.StreamPos_Last--;
    }
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
string File__Analyze::CreateElementName()
{
    string Result;
    for (size_t i = 1; i < Element_Level; i++) {
        if (!Element[i].Code) {
            continue;
        }
        Result += '0';
        Result += 'x';
        Result += Ztring().From_Number(Element[i].Code, 16).To_UTF8();
        if (Result.back() >= '0' && Result.back() <= '9') {
            Result += '_';
        }
        Result += ' ';
    }
    if (!Result.empty())
        Result.pop_back();
    return Result;
}
#endif

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
// Percentage of num in den, with the count of digits needed for showing a difference with 0 and 100 (without "%")
static string Percent_Get(int64u num, int64u den)
{
    auto Percent = (double)num / den;
    if (Percent >= 1) {
        string Value(16, '9');
        Value[Value.size() - 14] = '.'; // Same as before: 16 digits, the third character replaced by a dot
        return Value;
    }
    Percent *= 100;
    for (auto i = 0; ; i++) {
        auto ActualPercent = fmt::format("{:.{}f}", Percent, i);
        if ((ActualPercent.front() == '0' && (ActualPercent.size() > 1 && ActualPercent[1] == '.' && ActualPercent.find_first_not_of('0', 2) != string::npos)) // Not 0.0...
            || (ActualPercent.front() != '0' && (ActualPercent.size() <= 2 || ActualPercent[2] == '.'))) {
            return ActualPercent;
        }
    }
}
string File__Analyze::Conformance_Prefix(const char* Prefix)
{
    string Result(Prefix ? Prefix : ParserName.c_str());
    if (!Result.empty() && Result.back() >= '0' && Result.back() <= '9') {
        Result += '_';
    }
    return Result;
}
void File__Analyze::IsTruncated(int64u ExpectedSize, bool MoreThan, const char* Prefix)
{
    if (IsSub) {
        return;
    }
    auto Frame_Count_Save = Frame_Count;
    auto Frame_Count_NotParsedIncluded_Save = Frame_Count_NotParsedIncluded;
    Frame_Count = (int64u)-1;
    Frame_Count_NotParsedIncluded = (int64u)-1;
    Fill(Stream_General, 0, "IsTruncated", "Yes", Unlimited, true, true);
    Fill_SetOptions(Stream_General, 0, "IsTruncated", "N NT");
    if (ExpectedSize == (int64u)-1)
        Fill_Conformance(conformance::General_FileSize_LessThanNeeded, {{"prefix", Conformance_Prefix(Prefix)}, {"actual", File_Size}});
    else if (MoreThan)
        Fill_Conformance(conformance::General_FileSize_LessThanMinimum, {{"prefix", Conformance_Prefix(Prefix)}, {"actual", File_Size}, {"expected", ExpectedSize}});
    else
        Fill_Conformance(conformance::General_FileSize_LessThanExpected, {{"prefix", Conformance_Prefix(Prefix)}, {"actual", File_Size}, {"actual_percent", Percent_Get(File_Size, ExpectedSize)}, {"expected", ExpectedSize}});
    Merge_Conformance();
    Frame_Count = Frame_Count_Save;
    Frame_Count_NotParsedIncluded = Frame_Count_NotParsedIncluded_Save;
}

#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::DurationIssue(int64u ActualDuration, int64u ExpectedDuration, bool /*MoreThan*/, const char* Prefix)
{
    auto ExpectedDuration_Min = ExpectedDuration;
    auto ExpectedDurationI = ((int64u)(ExpectedDuration / 1000)) * 1000;
    float64 Multiplier;
    if (ExpectedDuration - ExpectedDurationI == 0) { // If precision is second only, we tolerate +/- 1s
        ExpectedDuration_Min -= 1000;
        Multiplier = 1000;
    }
    else {
        ExpectedDuration_Min += 1;
        Multiplier = 1;
    }
    if (ActualDuration < ExpectedDuration_Min) {
        auto ActualTC = TimeCode((double)ActualDuration / 1000, 999, TimeCode::Timed()).ToString();
        auto ExpectedTC = TimeCode((double)ExpectedDuration / 1000, (Multiplier - 1) ? 0 : 999, TimeCode::Timed()).ToString();
        Fill_Conformance(conformance::General_Duration_LessThanExpected, {{"prefix", Conformance_Prefix(Prefix ? Prefix : "")}, {"actual", ActualTC}, {"actual_percent", Percent_Get(ActualDuration, ExpectedDuration)}, {"expected", ExpectedTC}});
    }
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::RanOutOfData(const char* Prefix)
{
    if (File_Offset + Buffer_Offset + Element_Size >= File_Size) {
        return;
    }
    if (FrameIsAlwaysComplete && !Frame_Count_InThisBlock) {
        Frame_Count++;
        if (Frame_Count_NotParsedIncluded != (int64u)-1)
            Frame_Count_NotParsedIncluded++;
        Frame_Count_InThisBlock++;
    }
    Clear_Conformance();
    Fill_Conformance(conformance::General_Bitstream_Malformed, {{"prefix", Conformance_Prefix(Prefix)}});
    Trusted_IsNot("out of data");
}

#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File__Analyze::SynchLost(const char* Prefix, int64u CountOfBytes, bool AreZero, int64u Offset)
{
    Synched=false;
    conformance::args Args{{"prefix", Conformance_Prefix(Prefix)}};
    auto Id = conformance::General_Synchronization_Lost;
    if (CountOfBytes) {
        const auto AtEnd = File_Offset + Buffer_Offset >= File_Size;
        if (AreZero)
            Id = AtEnd ? conformance::General_Synchronization_LostZeroedBytesAtEnd : conformance::General_Synchronization_LostZeroedBytes;
        else
            Id = AtEnd ? conformance::General_Synchronization_LostAtEnd : conformance::General_Synchronization_LostBytes;
        Args.emplace_back("count", CountOfBytes);
        if (File_Size != (int64u)-1)
            Args.emplace_back("count_percent", Percent_Get(CountOfBytes, File_Size));
    }
    const auto Shift = Offset == (int64u)-1 ? CountOfBytes : File_Offset + Buffer_Offset + Element_Offset - Offset;
    File_Offset-=Shift;
    Fill_Conformance(Id, std::move(Args));
    Trusted_IsNot("Synchronization lost");
    File_Offset+=Shift;
    Merge_Conformance();
}

#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// IBI
//***************************************************************************
#if MEDIAINFO_IBIUSAGE
void File__Analyze::Ibi_Read_Buffer_Unsynched ()
{
    Ibi_SynchronizationOffset_Current=(int64u)-1;

    if (IbiStream==NULL)
        return;

    IbiStream->Unsynch();
    for (size_t Pos=0; Pos<IbiStream->Infos.size(); Pos++)
    {
        if (File_GoTo==IbiStream->Infos[Pos].StreamOffset)
        {
            FrameInfo.DTS=(IbiStream->Infos[Pos].Dts!=(int64u)-1)?float64_int64s((((float64)IbiStream->Infos[Pos].Dts)*1000000000*IbiStream->DtsFrequencyDenominator/IbiStream->DtsFrequencyNumerator)):(int64u)-1;
            Frame_Count_NotParsedIncluded=IbiStream->Infos[Pos].FrameNumber;
            break;
        }
    }
}

#if MEDIAINFO_SEEK
size_t File__Analyze::Ibi_Read_Buffer_Seek (size_t Method, int64u Value, int64u ID)
{
    if (IbiStream==NULL)
        return (size_t)-1;

    //Init
    if (!Seek_Duration_Detected)
    {
        if (!IsSub)
        {
            //External IBI
            std::string IbiFile=Config->Ibi_Get();
            if (!IbiFile.empty())
            {
                IbiStream->Infos.clear(); //TODO: support IBI data from different inputs

                File_Ibi MI;
                Open_Buffer_Init(&MI, IbiFile.size());
                MI.Ibi=new ibi;
                MI.Open_Buffer_Continue((const int8u*)IbiFile.c_str(), IbiFile.size());
                (*IbiStream)=(*MI.Ibi->Streams.begin()->second);
            }
        }

        Seek_Duration_Detected=true;
    }

    //Parsing
    switch (Method)
    {
        case 0  :
                    #if MEDIAINFO_IBI
                    {
                    for (size_t Pos=0; Pos<IbiStream->Infos.size(); Pos++)
                    {
                        if (Value<=IbiStream->Infos[Pos].StreamOffset)
                        {
                            if (Value<IbiStream->Infos[Pos].StreamOffset && Pos)
                                Pos--;

                            //Checking continuity of Ibi
                            if (!IbiStream->Infos[Pos].IsContinuous && Pos+1<IbiStream->Infos.size())
                            {
                                Config->Demux_IsSeeking=true;
                                GoTo((IbiStream->Infos[Pos].StreamOffset+IbiStream->Infos[Pos+1].StreamOffset)/2);
                                Open_Buffer_Unsynch();

                                return 1;
                            }

                            Config->Demux_IsSeeking=false;

                            GoTo(IbiStream->Infos[Pos].StreamOffset);
                            Open_Buffer_Unsynch();

                            return 1;
                        }
                    }

                    if (IbiStream->Infos.empty())
                    {
                        GoTo(0);
                        Open_Buffer_Unsynch();
                    }
                    else if (!IbiStream->Infos[IbiStream->Infos.size()-1].IsContinuous)
                    {
                        GoTo(IbiStream->Infos[IbiStream->Infos.size()-1].StreamOffset);
                        Open_Buffer_Unsynch();
                    }
                    else
                        return 2; //Invalid value
                    return 1;
                    }
                    #else //MEDIAINFO_IBI
                    return (size_t)-2; //Not supported / IBI disabled
                    #endif //MEDIAINFO_IBI
        case 1  :
                    return Ibi_Read_Buffer_Seek(0, File_Size*Value/10000, ID);
        case 2  :   //Timestamp
                    #if MEDIAINFO_IBI
                    {
                    if (!(IbiStream->DtsFrequencyNumerator==1000000000 && IbiStream->DtsFrequencyDenominator==1))
                    {
                        float64 ValueF=(float64)Value;
                        ValueF/=1000000000; //Value is in ns
                        ValueF/=IbiStream->DtsFrequencyDenominator;
                        ValueF*=IbiStream->DtsFrequencyNumerator;
                        Value=float64_int64s(ValueF);
                    }

                    for (size_t Pos=0; Pos<IbiStream->Infos.size(); Pos++)
                    {
                        if (Value<=IbiStream->Infos[Pos].Dts)
                        {
                            if (Value<IbiStream->Infos[Pos].Dts && Pos)
                                Pos--;

                            //Checking continuity of Ibi
                            if (!IbiStream->Infos[Pos].IsContinuous && Pos+1<IbiStream->Infos.size())
                            {
                                Config->Demux_IsSeeking=true;
                                GoTo((IbiStream->Infos[Pos].StreamOffset+IbiStream->Infos[Pos+1].StreamOffset)/2);
                                Open_Buffer_Unsynch();

                                return 1;
                            }

                            Config->Demux_IsSeeking=false;

                            GoTo(IbiStream->Infos[Pos].StreamOffset);
                            Open_Buffer_Unsynch();

                            return 1;
                        }
                    }

                    if (IbiStream->Infos.empty())
                    {
                        GoTo(0);
                        Open_Buffer_Unsynch();
                    }
                    else if (!IbiStream->Infos[IbiStream->Infos.size()-1].IsContinuous)
                    {
                        GoTo(IbiStream->Infos[IbiStream->Infos.size()-1].StreamOffset);
                        Open_Buffer_Unsynch();
                    }
                    else
                        return 2; //Invalid value
                    return 1;
                    }
                    #else //MEDIAINFO_IBI
                    return (size_t)-2; //Not supported / IBI disabled
                    #endif //MEDIAINFO_IBI
        case 3  :   //FrameNumber
                    #if MEDIAINFO_IBI
                    {
                    for (size_t Pos=0; Pos<IbiStream->Infos.size(); Pos++)
                    {
                        if (Value<=IbiStream->Infos[Pos].FrameNumber)
                        {
                            if (Value<IbiStream->Infos[Pos].FrameNumber && Pos)
                                Pos--;

                            //Checking continuity of Ibi
                            if (!IbiStream->Infos[Pos].IsContinuous && Pos+1<IbiStream->Infos.size())
                            {
                                Config->Demux_IsSeeking=true;
                                GoTo((IbiStream->Infos[Pos].StreamOffset+IbiStream->Infos[Pos+1].StreamOffset)/2);
                                Open_Buffer_Unsynch();

                                return 1;
                            }

                            Config->Demux_IsSeeking=false;

                            GoTo(IbiStream->Infos[Pos].StreamOffset);
                            Open_Buffer_Unsynch();

                            return 1;
                        }
                    }

                    if (IbiStream->Infos.empty())
                    {
                        GoTo(0);
                        Open_Buffer_Unsynch();
                    }
                    else if (!IbiStream->Infos[IbiStream->Infos.size()-1].IsContinuous)
                    {
                        GoTo(IbiStream->Infos[IbiStream->Infos.size()-1].StreamOffset);
                        Open_Buffer_Unsynch();
                    }
                    else
                        return 2; //Invalid value
                    return 1;
                    }
                    #else //MEDIAINFO_IBI
                    return (size_t)-2; //Not supported / IBI disabled
                    #endif //MEDIAINFO_IBI
        default :   return (size_t)-1; //Not supported
    }
}
#endif //MEDIAINFO_SEEK
#endif //MEDIAINFO_IBIUSAGE

#if MEDIAINFO_IBIUSAGE
void File__Analyze::Ibi_Stream_Finish ()
{
    if (IsSub)
        return;

    if (!(IbiStream==NULL || IbiStream->Infos.empty()) && File_Offset+Buffer_Size==File_Size)
    {
        ibi::stream::info IbiInfo;
        IbiInfo.StreamOffset=File_Offset+Buffer_Size;
        IbiInfo.FrameNumber=Frame_Count_NotParsedIncluded;
        IbiInfo.Dts=(FrameInfo.DTS!=(int64u)-1)?float64_int64s(((float64)FrameInfo.DTS)/1000000000*IbiStream->DtsFrequencyNumerator/IbiStream->DtsFrequencyDenominator):(int64u)-1;
        IbiInfo.IsContinuous=true;
        IbiStream->Add(IbiInfo);
    }

    if (Config_Ibi_Create)
    {
        if (!(IbiStream==NULL || IbiStream->Infos.empty()))
            Ibi.Streams[(int64u)-1]=new ibi::stream(*IbiStream);

        //Inform_Data
        ZtringListList Content;
        for (size_t StreamKind=Stream_General; StreamKind<Stream_Max; ++StreamKind)
        {
            ZtringListList Source=MediaInfoLib::Config.Info_Get((stream_t)StreamKind);

            for (size_t StreamPos=0; StreamPos<Count_Get((stream_t)StreamKind); ++StreamPos)
            {
                ZtringList KindAndPos;
                KindAndPos.push_back(Get((stream_t)StreamKind, StreamPos, __T("StreamKind")));
                Content.push_back(KindAndPos);

                //Standard
                for (size_t Pos=0; Pos<Source.size(); ++Pos)
                {
                    Ztring &Options=Source[Pos](Info_Options);
                    if (InfoOption_ShowInSupported<Options.size() && Options[InfoOption_ShowInSupported]==__T('Y') && Pos<(*Stream)[StreamKind][StreamPos].size() && !(*Stream)[StreamKind][StreamPos][Pos].empty())
                    {
                        ZtringList Line;
                        Line.push_back(Source[Pos][Info_Name]);
                        Line.push_back((*Stream)[StreamKind][StreamPos][Pos].To_Ztring());
                        Content.push_back(Line);
                    }
                }

                //Additional
                for (size_t Pos=0; Pos<(*Stream_More)[StreamKind][StreamPos].size(); ++Pos)
                {
                    ZtringList Line=Stream_Texts((*Stream_More)[StreamKind][StreamPos][Pos]);
                    Line.resize(Info_Options+1);
                    Content.push_back(Line);
                }

                //Separator
                Content.push_back(Ztring());
            }
        }
        if (!Content.empty())
            Content.resize(Content.size()-1);
        Ibi.Inform_Data=Content.Read();

        //IBI Creation
        File_Ibi_Creation IbiCreation(Ibi);
        Ztring IbiText=IbiCreation.Finish();
        if (!IbiText.empty())
        {
            Fill(Stream_General, 0, "IBI", IbiText);
            Fill_SetOptions(Stream_General, 0, "IBI", "N NT");
        }
    }
}

void File__Analyze::Ibi_Stream_Finish (int64u Numerator, int64u Denominator)
{
    if (IsSub || IbiStream==NULL)
        return;

    if (IbiStream->DtsFrequencyNumerator==1000000000 && IbiStream->DtsFrequencyDenominator==1 && !IbiStream->Infos.empty())
    {
        IbiStream->DtsFrequencyNumerator=Numerator;
        IbiStream->DtsFrequencyDenominator=Denominator;
        for (size_t Pos=0; Pos<IbiStream->Infos.size(); Pos++)
            if (IbiStream->Infos[Pos].Dts!=(int64u)-1)
                IbiStream->Infos[Pos].Dts=float64_int64s(((float64)IbiStream->Infos[Pos].Dts)/1000000000/Denominator*Numerator);
    }
}

void File__Analyze::Ibi_Add ()
{
    if (IbiStream==NULL)
        return;

    ibi::stream::info IbiInfo;
    IbiInfo.StreamOffset=IsSub?Ibi_SynchronizationOffset_Current:(File_Offset+Buffer_Offset);
    IbiInfo.FrameNumber=Frame_Count_NotParsedIncluded;
    IbiInfo.Dts=FrameInfo.DTS;
    IbiStream->Add(IbiInfo);

    if (Frame_Count_NotParsedIncluded==(int64u)-1)
        Frame_Count_NotParsedIncluded=IbiStream->Infos[IbiStream->Infos_Pos-1].FrameNumber;
}

#endif //MEDIAINFO_IBCREATION

} //NameSpace
