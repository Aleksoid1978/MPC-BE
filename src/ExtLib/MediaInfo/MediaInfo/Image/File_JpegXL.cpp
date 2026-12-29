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
#if defined(MEDIAINFO_JPEGXL_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_JpegXL.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if defined(MEDIAINFO_ICC_YES)
    #include "MediaInfo/Tag/File_Icc.h"
#endif
#include <algorithm>
#include <cstring>
#include <cmath>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
const char* Mpegv_colour_primaries(int8u colour_primaries);
const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
Ztring MasteringDisplayColorVolume_Values_Compute(int16u Values[8]);

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
static const char* JpegXL_ColourSpace(int32u colour_space)
{
    switch (colour_space) {
    case 0: return "RGB";
    case 1: return "Y";
    case 2: return "XYB";
    default: return "";
    }
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
static const char* JpegXL_ExtraChannelType(int32u type)
{
    switch (type) {
    case  0: return "Alpha";
    case  1: return "Depth";
    case  2: return "Spot color";
    case  3: return "Selection mask";
    case  4: return "Black";
    case  5: return "CFA";
    case  6: return "Thermal";
    case 15: return "Unknown";
    case 16: return "Optional";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_WhitePoint(int32u white_point)
{
    switch (white_point) {
    case  1: return "D65";
    case  2: return "Custom";
    case 10: return "E";
    case 11: return "DCI";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_Primaries(int32u primaries)
{
    switch (primaries) {
    case  1: return "sRGB";
    case  2: return "Custom";
    case  9: return "BT.2100";
    case 11: return "P3";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_RenderingIntent(int32u rendering_intent)
{
    switch (rendering_intent) {
    case 0: return "Perceptual";
    case 1: return "Relative";
    case 2: return "Saturation";
    case 3: return "Absolute";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_FrameType(int32u frame_type)
{
    switch (frame_type) {
    case 0: return "Regular";
    case 1: return "LF";
    case 2: return "Reference only";
    case 3: return "Skip progressive";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* JpegXL_BlendMode(int32u mode)
{
    switch (mode) {
    case 0: return "Replace";
    case 1: return "Add";
    case 2: return "Blend";
    case 3: return "Alpha weighted add";
    case 4: return "Multiply";
    default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
// Chromaticities in millionths, red, green, blue then white point
static bool JpegXL_Chromaticities(int32u primaries, int32u white_point, int32s Values[8])
{
    switch (primaries) {
    case  1: { static const int32s V[6] = { 640000, 330000, 300000, 600000, 150000,  60000 }; std::copy(V, V + 6, Values); break; } //sRGB
    case  2: break; //Custom, already in Values
    case  9: { static const int32s V[6] = { 708000, 292000, 170000, 797000, 131000,  46000 }; std::copy(V, V + 6, Values); break; } //BT.2100
    case 11: { static const int32s V[6] = { 680000, 320000, 265000, 690000, 150000,  60000 }; std::copy(V, V + 6, Values); break; } //P3
    default: return false;
    }
    switch (white_point) {
    case  1: Values[6] = 312700; Values[7] = 329000; break; //D65
    case  2: break; //Custom, already in Values
    case 10: Values[6] = 333333; Values[7] = 333333; break; //E
    case 11: Values[6] = 314000; Values[7] = 351000; break; //DCI
    default: return false;
    }
    return true;
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
static float32 JpegXL_F16(int16u Value)
{
    const auto Mantissa = Value & 0x3FF;
    const auto Exponent = (Value >> 10) & 0x1F;
    float32 ToReturn;
    if (!Exponent)
        ToReturn = std::ldexp((float32)Mantissa, -24);
    else
        ToReturn = std::ldexp((float32)(Mantissa | 0x400), Exponent - 25);
    return (Value & 0x8000) ? -ToReturn : ToReturn;
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Entropy decoding (ISO/IEC 18181-1 Annex C), for the ICC profile and the TOC permutation
//***************************************************************************

#if MEDIAINFO_ADVANCED
namespace
{

//---------------------------------------------------------------------------
// Bit reader, least significant bit first
class jxl_bitreader
{
public:
    jxl_bitreader(const int8u* Data_, size_t Size_, size_t Pos_) : Data(Data_), Size(Size_), Pos(Pos_) {}

    int32u Get(int8u Bits)
    {
        int32u Value = 0;
        for (int8u i = 0; i < Bits; i++, Pos++) {
            if ((Pos >> 3) >= Size) {
                Overflow = true;
                continue;
            }
            Value |= (int32u)((Data[Pos >> 3] >> (Pos & 7)) & 1) << i;
        }
        return Value;
    }

    int32u Peek(int8u Bits)
    {
        const auto Pos_Save = Pos;
        const auto Overflow_Save = Overflow;
        const auto Value = Get(Bits);
        Pos = Pos_Save;
        Overflow = Overflow_Save;
        return Value;
    }

    int32u U32(const int32u Bits[4], const int32u Offsets[4])
    {
        const auto Selector = Get(2);
        return Get((int8u)Bits[Selector]) + Offsets[Selector];
    }

    int64u U64()
    {
        switch (Get(2)) {
        case 0: return 0;
        case 1: return 1 + Get(4);
        case 2: return 17 + Get(8);
        default: {
            int64u Value = Get(12);
            for (int Shift = 12; Get(1); Shift += 8) {
                if (Shift == 60) {
                    Value |= (int64u)Get(4) << Shift;
                    break;
                }
                Value |= (int64u)Get(8) << Shift;
            }
            return Value;
        }
        }
    }

    const int8u* Data;
    size_t Size;
    size_t Pos;
    bool Overflow{};
};

//---------------------------------------------------------------------------
static int8u CeilLog2(int32u Value)
{
    int8u Result = 0;
    while ((1u << Result) < Value)
        Result++;
    return Result;
}

//---------------------------------------------------------------------------
struct jxl_hybrid_uint
{
    int8u split_exponent{};
    int8u msb_in_token{};
    int8u lsb_in_token{};

    bool Read(jxl_bitreader& BR, int8u log_alpha_size)
    {
        split_exponent = (int8u)BR.Get(CeilLog2(log_alpha_size + 1));
        msb_in_token = 0;
        lsb_in_token = 0;
        if (split_exponent != log_alpha_size) {
            msb_in_token = (int8u)BR.Get(CeilLog2(split_exponent + 1));
            if (msb_in_token > split_exponent)
                return false;
            lsb_in_token = (int8u)BR.Get(CeilLog2(split_exponent - msb_in_token + 1));
        }
        return split_exponent <= log_alpha_size && msb_in_token + lsb_in_token <= split_exponent;
    }
};

//---------------------------------------------------------------------------
// Prefix code (same as Brotli, RFC 7932 section 3)
struct jxl_prefix_code
{
    std::vector<int16u> Counts; //Count of codes per length
    std::vector<int16u> Symbols; //Symbols sorted by code length then value
    int16u Single_Symbol{};
    bool Single{};

    bool Build(const std::vector<int8u>& Lengths)
    {
        Counts.assign(16, 0);
        Symbols.clear();
        size_t Count = 0;
        for (size_t i = 0; i < Lengths.size(); i++)
            if (Lengths[i]) {
                Counts[Lengths[i]]++;
                Count++;
                Single_Symbol = (int16u)i;
            }
        if (Count == 1) {
            Single = true; //Only one symbol, no bits
            return true;
        }
        Single = false;
        for (int8u Length = 1; Length < 16; Length++)
            for (size_t i = 0; i < Lengths.size(); i++)
                if (Lengths[i] == Length)
                    Symbols.push_back((int16u)i);
        return Count != 0;
    }

    int32u Decode(jxl_bitreader& BR) const
    {
        if (Single)
            return Single_Symbol;
        int32u Code = 0, First = 0, Index = 0;
        for (int8u Length = 1; Length < 16; Length++) {
            Code |= BR.Get(1);
            const int32u Count = Counts[Length];
            if (Code - First < Count)
                return Symbols[Index + Code - First];
            Index += Count;
            First += Count;
            First <<= 1;
            Code <<= 1;
            if (BR.Overflow)
                break;
        }
        BR.Overflow = true;
        return 0;
    }

    bool Read(jxl_bitreader& BR, size_t Alphabet_Size)
    {
        std::vector<int8u> Lengths(Alphabet_Size);
        const auto Simple = BR.Get(2);
        if (Simple == 1) {
            const auto Max_Bits = CeilLog2((int32u)Alphabet_Size);
            const auto Num_Symbols = BR.Get(2) + 1;
            int16u Values[4];
            for (int32u i = 0; i < Num_Symbols; i++) {
                Values[i] = (int16u)BR.Get(Max_Bits);
                if (Values[i] >= Alphabet_Size)
                    return false;
                for (int32u j = 0; j < i; j++)
                    if (Values[i] == Values[j])
                        return false;
            }
            switch (Num_Symbols) {
            case 1:
                Single = true;
                Single_Symbol = Values[0];
                return true;
            case 2:
                Lengths[Values[0]] = 1;
                Lengths[Values[1]] = 1;
                break;
            case 3:
                Lengths[Values[0]] = 1;
                Lengths[Values[1]] = 2;
                Lengths[Values[2]] = 2;
                break;
            default:
                if (BR.Get(1)) {
                    Lengths[Values[0]] = 1;
                    Lengths[Values[1]] = 2;
                    Lengths[Values[2]] = 3;
                    Lengths[Values[3]] = 3;
                }
                else {
                    for (int i = 0; i < 4; i++)
                        Lengths[Values[i]] = 2;
                }
            }
            return Build(Lengths);
        }

        //Code length code lengths, with a static prefix code
        static const int8u Order[18] = { 1, 2, 3, 4, 0, 5, 17, 6, 16, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
        static const int8u Static_Bits[16] = { 2, 2, 2, 3, 2, 2, 2, 4, 2, 2, 2, 3, 2, 2, 2, 4 };
        static const int8u Static_Values[16] = { 0, 4, 3, 2, 0, 4, 3, 1, 0, 4, 3, 2, 0, 4, 3, 5 };
        std::vector<int8u> CodeLength_Lengths(18);
        int32s Space = 32;
        int Num_Codes = 0;
        for (size_t i = Simple; i < 18 && Space > 0; i++) {
            const auto p = BR.Peek(4);
            BR.Get(Static_Bits[p]);
            const auto v = Static_Values[p];
            CodeLength_Lengths[Order[i]] = v;
            if (v) {
                Space -= 32 >> v;
                Num_Codes++;
            }
        }
        if (Num_Codes != 1 && Space)
            return false;
        jxl_prefix_code CodeLength_Code;
        if (!CodeLength_Code.Build(CodeLength_Lengths))
            return false;

        //Code lengths
        size_t Symbol = 0;
        int8u Previous_Length = 8;
        int32u Repeat = 0;
        int8u Repeat_Length = 0;
        Space = 32768;
        while (Symbol < Alphabet_Size && Space > 0) {
            const auto Length = (int8u)CodeLength_Code.Decode(BR);
            if (BR.Overflow)
                return false;
            if (Length < 16) {
                Repeat = 0;
                Lengths[Symbol++] = Length;
                if (Length) {
                    Previous_Length = Length;
                    Space -= 32768 >> Length;
                }
            }
            else {
                const int8u Extra_Bits = Length - 14;
                const int8u New_Length = Length == 16 ? Previous_Length : 0;
                if (Repeat_Length != New_Length) {
                    Repeat = 0;
                    Repeat_Length = New_Length;
                }
                const auto Old_Repeat = Repeat;
                if (Repeat) {
                    Repeat -= 2;
                    Repeat <<= Extra_Bits;
                }
                Repeat += BR.Get(Extra_Bits) + 3;
                const auto Repeat_Delta = Repeat - Old_Repeat;
                if (Symbol + Repeat_Delta > Alphabet_Size)
                    return false;
                for (int32u i = 0; i < Repeat_Delta; i++)
                    Lengths[Symbol++] = Repeat_Length;
                if (Repeat_Length)
                    Space -= Repeat_Delta << (15 - Repeat_Length);
            }
        }
        if (Space)
            return false;
        return Build(Lengths);
    }
};

//---------------------------------------------------------------------------
// ANS distribution with its alias table
struct jxl_alias_entry
{
    int16u cutoff;
    int16u right_value;
    int16u offsets1;
    int16u freq0;
    int16u freq1;
};
static const int32u ANS_LOG_TAB_SIZE = 12;
static const int32u ANS_TAB_SIZE = 1 << ANS_LOG_TAB_SIZE;

//---------------------------------------------------------------------------
static int32u DecodeVarLenUint8(jxl_bitreader& BR)
{
    if (BR.Get(1)) {
        const auto nbits = (int8u)BR.Get(3);
        if (!nbits)
            return 1;
        return BR.Get(nbits) + (1 << nbits);
    }
    return 0;
}

//---------------------------------------------------------------------------
static int32u DecodeVarLenUint16(jxl_bitreader& BR)
{
    if (BR.Get(1)) {
        const auto nbits = (int8u)BR.Get(4);
        if (!nbits)
            return 1;
        return BR.Get(nbits) + (1 << nbits);
    }
    return 0;
}

//---------------------------------------------------------------------------
static bool ReadHistogram(jxl_bitreader& BR, std::vector<int32s>& Counts)
{
    if (BR.Get(1)) { //Simple
        const auto Num_Symbols = BR.Get(1) + 1;
        int32u Symbols[2]{};
        int32u Max_Symbol = 0;
        for (int32u i = 0; i < Num_Symbols; i++) {
            Symbols[i] = DecodeVarLenUint8(BR);
            Max_Symbol = std::max(Max_Symbol, Symbols[i]);
        }
        Counts.assign(Max_Symbol + 1, 0);
        if (Num_Symbols == 1)
            Counts[Symbols[0]] = ANS_TAB_SIZE;
        else {
            if (Symbols[0] == Symbols[1])
                return false;
            Counts[Symbols[0]] = BR.Get(ANS_LOG_TAB_SIZE);
            Counts[Symbols[1]] = ANS_TAB_SIZE - Counts[Symbols[0]];
        }
        return true;
    }

    if (BR.Get(1)) { //Flat
        const auto Alphabet_Size = DecodeVarLenUint8(BR) + 1;
        Counts.assign(Alphabet_Size, ANS_TAB_SIZE / Alphabet_Size);
        for (int32u i = 0; i < ANS_TAB_SIZE % Alphabet_Size; i++)
            Counts[i]++;
        return true;
    }

    int8u Log = 0;
    for (; Log < 3; Log++) //FloorLog2(ANS_LOG_TAB_SIZE + 1)
        if (!BR.Get(1))
            break;
    const auto Shift = (BR.Get(Log) | (1 << Log)) - 1;
    if (Shift > ANS_LOG_TAB_SIZE + 1)
        return false;
    const auto Length = DecodeVarLenUint8(BR) + 3;
    Counts.assign(Length, 0);
    std::vector<int32s> LogCounts(Length);
    std::vector<int32u> Same(Length);
    int32s Omit_Log = -1;
    int32s Omit_Pos = -1;
    for (int32u i = 0; i < Length; i++) {
        //Static prefix code of the logarithm of the count
        const auto p = BR.Peek(7);
        int8u Bits, Value;
        switch (p & 7) {
        case 0: Bits = 3; Value = 10; break;
        case 2: Bits = 3; Value = 7; break;
        case 4: Bits = 3; Value = 6; break;
        case 5: Bits = 3; Value = 8; break;
        case 6: Bits = 3; Value = 9; break;
        default:
            switch (p & 15) {
            case  3: Bits = 4; Value = 3; break;
            case  7: Bits = 4; Value = 5; break;
            case  9: Bits = 4; Value = 4; break;
            case 11: Bits = 4; Value = 1; break;
            case 15: Bits = 4; Value = 2; break;
            default:
                if ((p & 31) == 17) {
                    Bits = 5; Value = 0;
                }
                else if ((p & 63) == 33) {
                    Bits = 6; Value = 11;
                }
                else {
                    Bits = 7; Value = (p & 127) == 1 ? 12 : 13;
                }
            }
        }
        BR.Get(Bits);
        LogCounts[i] = Value;
        if (Value == ANS_LOG_TAB_SIZE + 1) { //Run length
            const auto RLE_Length = DecodeVarLenUint8(BR);
            Same[i] = RLE_Length + 5;
            i += RLE_Length + 3;
            continue;
        }
        if (Value > Omit_Log) {
            Omit_Log = Value;
            Omit_Pos = i;
        }
    }
    if (Omit_Pos < 0)
        return false;
    int32s Total = 0;
    int32s Previous = 0;
    int32u NumSame = 0;
    for (int32u i = 0; i < Length; i++) {
        if (Same[i]) {
            NumSame = Same[i] - 1;
            Previous = i ? Counts[i - 1] : 0;
        }
        if (NumSame) {
            Counts[i] = Previous;
            NumSame--;
        }
        else {
            const auto Code = LogCounts[i];
            if ((int32s)i == Omit_Pos || !Code)
                continue;
            if (Code == 1)
                Counts[i] = 1;
            else {
                auto BitCount = std::min<int32s>(Code - 1, (int32s)Shift - (int32s)((ANS_LOG_TAB_SIZE - (Code - 1)) >> 1));
                if (BitCount < 0)
                    BitCount = 0;
                Counts[i] = (1 << (Code - 1)) + (BR.Get((int8u)BitCount) << (Code - 1 - BitCount));
            }
        }
        Total += Counts[i];
    }
    Counts[Omit_Pos] = ANS_TAB_SIZE - Total;
    return Counts[Omit_Pos] > 0;
}

//---------------------------------------------------------------------------
static bool InitAliasTable(std::vector<int32s> Distribution, int8u Log_Alpha_Size, std::vector<jxl_alias_entry>& Table)
{
    while (!Distribution.empty() && !Distribution.back())
        Distribution.pop_back();
    if (Distribution.empty())
        Distribution.push_back(ANS_TAB_SIZE);
    const size_t Table_Size = (size_t)1 << Log_Alpha_Size;
    if (Distribution.size() > Table_Size)
        return false;
    const int32u Entry_Size = ANS_TAB_SIZE >> Log_Alpha_Size;
    Table.assign(Table_Size, jxl_alias_entry{});
    int32s Single_Symbol = -1;
    int32s Sum = 0;
    for (size_t i = 0; i < Distribution.size(); i++) {
        if (Distribution[i] < 0)
            return false;
        Sum += Distribution[i];
        if (Distribution[i] == (int32s)ANS_TAB_SIZE)
            Single_Symbol = (int32s)i;
    }
    if (Sum != (int32s)ANS_TAB_SIZE)
        return false;
    if (Single_Symbol >= 0) {
        for (size_t i = 0; i < Table_Size; i++) {
            Table[i].right_value = (int16u)Single_Symbol;
            Table[i].cutoff = 0;
            Table[i].offsets1 = (int16u)(Entry_Size * i);
            Table[i].freq0 = 0;
            Table[i].freq1 = ANS_TAB_SIZE;
        }
        return true;
    }
    std::vector<int32u> Underfull, Overfull;
    std::vector<int32u> Cutoffs(Table_Size);
    for (size_t i = 0; i < Table_Size; i++) {
        Cutoffs[i] = i < Distribution.size() ? Distribution[i] : 0;
        if (Cutoffs[i] > Entry_Size)
            Overfull.push_back((int32u)i);
        else if (Cutoffs[i] < Entry_Size)
            Underfull.push_back((int32u)i);
    }
    while (!Overfull.empty()) {
        const auto Over = Overfull.back();
        Overfull.pop_back();
        if (Underfull.empty())
            return false;
        const auto Under = Underfull.back();
        Underfull.pop_back();
        Cutoffs[Over] -= Entry_Size - Cutoffs[Under];
        Table[Under].right_value = (int16u)Over;
        Table[Under].offsets1 = (int16u)Cutoffs[Over];
        if (Cutoffs[Over] < Entry_Size)
            Underfull.push_back(Over);
        else if (Cutoffs[Over] > Entry_Size)
            Overfull.push_back(Over);
    }
    for (size_t i = 0; i < Table_Size; i++) {
        if (Cutoffs[i] == Entry_Size) {
            Table[i].right_value = (int16u)i;
            Table[i].offsets1 = 0;
            Table[i].cutoff = 0;
        }
        else {
            Table[i].offsets1 -= (int16u)Cutoffs[i];
            Table[i].cutoff = (int16u)Cutoffs[i];
        }
        Table[i].freq0 = (int16u)(i < Distribution.size() ? Distribution[i] : 0);
        const size_t Right = Table[i].right_value;
        Table[i].freq1 = (int16u)(Right < Distribution.size() ? Distribution[Right] : 0);
    }
    return true;
}

//---------------------------------------------------------------------------
// Distributions of a set of contexts
struct jxl_code
{
    std::vector<int8u> Context_Map;
    std::vector<jxl_hybrid_uint> Configs;
    std::vector<jxl_prefix_code> Prefix_Codes;
    std::vector<std::vector<jxl_alias_entry> > Alias_Tables;
    jxl_hybrid_uint LZ77_Length_Config;
    int32u LZ77_Min_Symbol{};
    int32u LZ77_Min_Length{};
    int8u Log_Alpha_Size{};
    bool LZ77_Enabled{};
    bool Use_Prefix_Code{};

    bool Read(jxl_bitreader& BR, size_t Num_Contexts, bool Disallow_LZ77 = false);
};

//---------------------------------------------------------------------------
class jxl_symbol_reader
{
public:
    jxl_symbol_reader(const jxl_code& Code_, jxl_bitreader& BR_) : Code(Code_), BR(BR_)
    {
        State = Code.Use_Prefix_Code ? (0x13 << 16) : BR.Get(32);
        if (Code.LZ77_Enabled)
            Window.resize(1 << 20);
    }

    int32u ReadHybridUint(size_t Context)
    {
        if (Context >= Code.Context_Map.size())
            return 0;
        const size_t Histogram = Code.Context_Map[Context];
        if (NumToCopy) {
            const auto Value = Window[(CopyPos++) & WindowMask];
            NumToCopy--;
            Window[(NumDecoded++) & WindowMask] = Value;
            return Value;
        }
        auto Token = ReadSymbol(Histogram);
        if (Code.LZ77_Enabled && Token >= Code.LZ77_Min_Symbol) {
            NumToCopy = ReadConfig(Code.LZ77_Length_Config, Token - Code.LZ77_Min_Symbol) + Code.LZ77_Min_Length;
            const size_t Distance_Histogram = Code.Context_Map.back();
            const auto Distance_Token = ReadSymbol(Distance_Histogram);
            int64u Distance = (int64u)ReadConfig(Code.Configs[Distance_Histogram], Distance_Token) + 1;
            if (Distance > NumDecoded)
                Distance = NumDecoded;
            if (Distance > Window.size())
                Distance = Window.size();
            CopyPos = NumDecoded - Distance;
            if (!Distance)
                std::fill(Window.begin(), Window.begin() + std::min<size_t>(NumToCopy, Window.size()), 0);
            if (NumToCopy < Code.LZ77_Min_Length) {
                BR.Overflow = true;
                return 0;
            }
            const auto Value = Window[(CopyPos++) & WindowMask];
            NumToCopy--;
            Window[(NumDecoded++) & WindowMask] = Value;
            return Value;
        }
        const auto Value = ReadConfig(Code.Configs[Histogram], Token);
        if (Code.LZ77_Enabled)
            Window[(NumDecoded++) & WindowMask] = Value;
        return Value;
    }

    bool CheckFinalState() const
    {
        return State == (0x13 << 16);
    }

private:
    int32u ReadSymbol(size_t Histogram)
    {
        if (Histogram >= Code.Configs.size()) {
            BR.Overflow = true;
            return 0;
        }
        if (Code.Use_Prefix_Code)
            return Code.Prefix_Codes[Histogram].Decode(BR);
        const auto Log_Entry_Size = ANS_LOG_TAB_SIZE - Code.Log_Alpha_Size;
        const auto Res = State & (ANS_TAB_SIZE - 1);
        const auto& Entry = Code.Alias_Tables[Histogram][Res >> Log_Entry_Size];
        const auto Pos = Res & ((1 << Log_Entry_Size) - 1);
        const bool Greater = Pos >= Entry.cutoff;
        const int32u Symbol = Greater ? Entry.right_value : (Res >> Log_Entry_Size);
        const int32u Offset = Greater ? Entry.offsets1 + Pos : Pos;
        const int32u Freq = Greater ? Entry.freq1 : Entry.freq0;
        State = Freq * (State >> ANS_LOG_TAB_SIZE) + Offset;
        if (State < (1 << 16))
            State = (State << 16) | BR.Get(16);
        return Symbol;
    }

    int32u ReadConfig(const jxl_hybrid_uint& Config, int32u Token)
    {
        const int32u Split_Token = 1 << Config.split_exponent;
        if (Token < Split_Token)
            return Token;
        int32u nbits = Config.split_exponent - (Config.msb_in_token + Config.lsb_in_token) + ((Token - Split_Token) >> (Config.msb_in_token + Config.lsb_in_token));
        nbits &= 31;
        const int32u Low = Token & ((1 << Config.lsb_in_token) - 1);
        Token >>= Config.lsb_in_token;
        Token &= (1 << Config.msb_in_token) - 1;
        Token |= 1 << Config.msb_in_token;
        return (((Token << nbits) | BR.Get((int8u)nbits)) << Config.lsb_in_token) | Low;
    }

    static const size_t WindowMask = (1 << 20) - 1;
    const jxl_code& Code;
    jxl_bitreader& BR;
    std::vector<int32u> Window;
    int64u NumDecoded{};
    int64u CopyPos{};
    int32u NumToCopy{};
    int32u State;
};

//---------------------------------------------------------------------------
static bool DecodeContextMap(jxl_bitreader& BR, std::vector<int8u>& Context_Map, size_t& Num_Histograms)
{
    if (BR.Get(1)) { //Simple
        const auto Bits_Per_Entry = (int8u)BR.Get(2);
        for (auto& Item : Context_Map)
            Item = (int8u)BR.Get(Bits_Per_Entry);
    }
    else {
        const bool Use_MTF = BR.Get(1);
        jxl_code Nested;
        if (!Nested.Read(BR, 1, Context_Map.size() <= 2))
            return false;
        jxl_symbol_reader Reader(Nested, BR);
        for (auto& Item : Context_Map) {
            const auto Value = Reader.ReadHybridUint(0);
            if (Value >= 256)
                return false;
            Item = (int8u)Value;
        }
        if (!Reader.CheckFinalState())
            return false;
        if (Use_MTF) {
            int8u MTF[256];
            for (int i = 0; i < 256; i++)
                MTF[i] = (int8u)i;
            for (auto& Item : Context_Map) {
                const auto Index = Item;
                const auto Value = MTF[Index];
                Item = Value;
                for (int i = Index; i > 0; i--)
                    MTF[i] = MTF[i - 1];
                MTF[0] = Value;
            }
        }
    }
    Num_Histograms = (size_t)*std::max_element(Context_Map.begin(), Context_Map.end()) + 1;
    return !BR.Overflow;
}

//---------------------------------------------------------------------------
bool jxl_code::Read(jxl_bitreader& BR, size_t Num_Contexts, bool Disallow_LZ77)
{
    LZ77_Enabled = BR.Get(1);
    if (LZ77_Enabled) {
        if (Disallow_LZ77)
            return false;
        static const int32u Min_Symbol_Bits[4] = { 0, 0, 0, 15 };
        static const int32u Min_Symbol_Offsets[4] = { 224, 512, 4096, 8 };
        static const int32u Min_Length_Bits[4] = { 0, 0, 2, 8 };
        static const int32u Min_Length_Offsets[4] = { 3, 4, 5, 9 };
        LZ77_Min_Symbol = BR.U32(Min_Symbol_Bits, Min_Symbol_Offsets);
        LZ77_Min_Length = BR.U32(Min_Length_Bits, Min_Length_Offsets);
        Num_Contexts++;
        if (!LZ77_Length_Config.Read(BR, 8))
            return false;
    }
    Context_Map.assign(Num_Contexts, 0);
    size_t Num_Histograms = 1;
    if (Num_Contexts > 1 && !DecodeContextMap(BR, Context_Map, Num_Histograms))
        return false;
    Use_Prefix_Code = BR.Get(1);
    Log_Alpha_Size = Use_Prefix_Code ? 15 : (int8u)(5 + BR.Get(2));
    Configs.resize(Num_Histograms);
    for (auto& Config : Configs)
        if (!Config.Read(BR, Log_Alpha_Size))
            return false;
    if (Use_Prefix_Code) {
        std::vector<int32u> Alphabet_Sizes(Num_Histograms);
        for (auto& Alphabet_Size : Alphabet_Sizes) {
            Alphabet_Size = DecodeVarLenUint16(BR) + 1;
            if (Alphabet_Size > (1 << 15))
                return false;
        }
        Prefix_Codes.resize(Num_Histograms);
        for (size_t i = 0; i < Num_Histograms; i++) {
            if (Alphabet_Sizes[i] > 1) {
                if (!Prefix_Codes[i].Read(BR, Alphabet_Sizes[i]))
                    return false;
            }
            else {
                Prefix_Codes[i].Single = true;
                Prefix_Codes[i].Single_Symbol = 0;
            }
            if (BR.Overflow)
                return false;
        }
    }
    else {
        Alias_Tables.resize(Num_Histograms);
        for (size_t i = 0; i < Num_Histograms; i++) {
            std::vector<int32s> Counts;
            if (!ReadHistogram(BR, Counts) || Counts.size() > ((size_t)1 << Log_Alpha_Size))
                return false;
            if (!InitAliasTable(Counts, Log_Alpha_Size, Alias_Tables[i]))
                return false;
            if (BR.Overflow)
                return false;
        }
    }
    return !BR.Overflow;
}

//---------------------------------------------------------------------------
// ICC profile (ISO/IEC 18181-1 Annex E)
static int8u ICC_ByteKind1(int8u b)
{
    if ((b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z'))
        return 0;
    if ((b >= '0' && b <= '9') || b == '.' || b == ',')
        return 1;
    if (b == 0)
        return 2;
    if (b == 1)
        return 3;
    if (b < 16)
        return 4;
    if (b == 255)
        return 6;
    if (b > 240)
        return 5;
    return 7;
}

//---------------------------------------------------------------------------
static int8u ICC_ByteKind2(int8u b)
{
    if ((b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z'))
        return 0;
    if ((b >= '0' && b <= '9') || b == '.' || b == ',')
        return 1;
    if (b < 16)
        return 2;
    if (b > 240)
        return 3;
    return 4;
}

//---------------------------------------------------------------------------
static int64u ICC_VarInt(const std::vector<int8u>& Data, size_t& Pos)
{
    int64u Value = 0;
    for (size_t i = 0; Pos < Data.size() && i < 10; i++) {
        const auto Byte = Data[Pos++];
        Value |= (int64u)(Byte & 127) << (7 * i);
        if (!(Byte & 128))
            break;
    }
    return Value;
}

//---------------------------------------------------------------------------
static void ICC_Append32(std::vector<int8u>& Data, int64u Value)
{
    for (int i = 24; i >= 0; i -= 8)
        Data.push_back((int8u)(Value >> i));
}

//---------------------------------------------------------------------------
static void ICC_AppendTag(std::vector<int8u>& Data, const char* Tag)
{
    Data.insert(Data.end(), Tag, Tag + 4);
}

//---------------------------------------------------------------------------
static void ICC_Shuffle(int8u* Data, size_t Size, size_t Width)
{
    const size_t Height = (Size + Width - 1) / Width;
    std::vector<int8u> Result(Size);
    size_t s = 0, j = 0;
    for (size_t i = 0; i < Size; i++) {
        Result[i] = Data[j];
        j += Height;
        if (j >= Size)
            j = ++s;
    }
    std::copy(Result.begin(), Result.end(), Data);
}

//---------------------------------------------------------------------------
template<typename T>
static T ICC_PredictValue(T p1, T p2, T p3, int Order)
{
    switch (Order) {
    case 0: return p1;
    case 1: return 2 * p1 - p2;
    case 2: return 3 * p1 - 3 * p2 + p3;
    default: return 0;
    }
}

//---------------------------------------------------------------------------
static int32u ICC_Read32(const std::vector<int8u>& Data, size_t Pos)
{
    return ((int32u)Data[Pos] << 24) | ((int32u)Data[Pos + 1] << 16) | ((int32u)Data[Pos + 2] << 8) | Data[Pos + 3];
}

//---------------------------------------------------------------------------
static bool ICC_Unpredict(const std::vector<int8u>& Enc, std::vector<int8u>& Result)
{
    static const char* const Tag_Strings[17] = { "cprt", "wtpt", "bkpt", "rXYZ", "gXYZ", "bXYZ", "kXYZ", "rTRC", "gTRC", "bTRC", "kTRC", "chad", "desc", "chrm", "dmnd", "dmdd", "lumi" };
    static const char* const Type_Strings[8] = { "XYZ ", "desc", "text", "mluc", "para", "curv", "sf32", "gbd " };
    const size_t Size = Enc.size();
    size_t Pos = 0;
    const auto OSize = ICC_VarInt(Enc, Pos);
    if (OSize > 0xFFFFFFFF || Pos >= Size)
        return false;
    const auto CSize = ICC_VarInt(Enc, Pos);
    if (CSize > Size - Pos)
        return false;
    size_t CPos = Pos;
    const size_t Commands_End = CPos + (size_t)CSize;
    Pos = Commands_End;

    //Header
    int8u Header[128]{};
    for (int i = 0; i < 4; i++)
        Header[i] = (int8u)(OSize >> (24 - 8 * i));
    Header[8] = 4;
    std::memcpy(Header + 12, "mntr", 4);
    std::memcpy(Header + 16, "RGB ", 4);
    std::memcpy(Header + 20, "XYZ ", 4);
    std::memcpy(Header + 36, "acsp", 4);
    Header[70] = 246;
    Header[71] = 214;
    Header[73] = 1;
    Header[78] = 211;
    Header[79] = 45;
    for (size_t i = 0; i <= 128; i++) {
        if (Result.size() == OSize)
            return CPos == Commands_End && Pos == Size;
        if (i == 128)
            break;
        if (i == 8 && Result.size() >= 8)
            std::copy(Result.begin() + 4, Result.begin() + 8, Header + 80);
        if (i == 41 && Result.size() >= 41) {
            if (Result[40] == 'A')
                std::memcpy(Header + 41, "PPL", 3);
            if (Result[40] == 'M')
                std::memcpy(Header + 41, "SFT", 3);
        }
        if (i == 42 && Result.size() >= 42) {
            if (Result[40] == 'S' && Result[41] == 'G')
                std::memcpy(Header + 42, "I ", 2);
            if (Result[40] == 'S' && Result[41] == 'U')
                std::memcpy(Header + 42, "NW", 2);
        }
        if (Pos >= Size)
            return false;
        Result.push_back((int8u)(Enc[Pos++] + Header[i]));
    }
    if (CPos >= Commands_End)
        return false;

    //Tag list
    auto NumTags = ICC_VarInt(Enc, CPos);
    if (NumTags) {
        NumTags--;
        if (NumTags > 0xFFFFFFFF)
            return false;
        ICC_Append32(Result, NumTags);
        int64u PrevTagStart = 128 + NumTags * 12;
        int64u PrevTagSize = 0;
        for (;;) {
            if (Result.size() > OSize || CPos > Commands_End)
                return false;
            if (CPos == Commands_End)
                break;
            const auto Command = Enc[CPos++];
            const auto TagCode = Command & 63;
            std::string Tag;
            if (!TagCode)
                break;
            if (TagCode == 1) {
                if (Pos + 4 > Size)
                    return false;
                Tag.assign((const char*)&Enc[Pos], 4);
                Pos += 4;
            }
            else if (TagCode == 2)
                Tag = "rTRC";
            else if (TagCode == 3)
                Tag = "rXYZ";
            else if (TagCode - 4 < 17)
                Tag = Tag_Strings[TagCode - 4];
            else
                return false;
            ICC_AppendTag(Result, Tag.c_str());
            int64u TagSize = PrevTagSize;
            if (Tag == "rXYZ" || Tag == "gXYZ" || Tag == "bXYZ" || Tag == "kXYZ" || Tag == "wtpt" || Tag == "bkpt" || Tag == "lumi")
                TagSize = 20;
            int64u TagStart;
            if (Command & 64) {
                if (CPos >= Commands_End)
                    return false;
                TagStart = ICC_VarInt(Enc, CPos);
            }
            else
                TagStart = PrevTagStart + PrevTagSize;
            if (TagStart > 0xFFFFFFFF)
                return false;
            ICC_Append32(Result, TagStart);
            if (Command & 128) {
                if (CPos >= Commands_End)
                    return false;
                TagSize = ICC_VarInt(Enc, CPos);
            }
            if (TagSize > 0xFFFFFFFF)
                return false;
            ICC_Append32(Result, TagSize);
            PrevTagStart = TagStart;
            PrevTagSize = TagSize;
            if (TagCode == 2) {
                ICC_AppendTag(Result, "gTRC");
                ICC_Append32(Result, TagStart);
                ICC_Append32(Result, TagSize);
                ICC_AppendTag(Result, "bTRC");
                ICC_Append32(Result, TagStart);
                ICC_Append32(Result, TagSize);
            }
            if (TagCode == 3) {
                if (TagStart + TagSize * 2 > 0xFFFFFFFF)
                    return false;
                ICC_AppendTag(Result, "gXYZ");
                ICC_Append32(Result, TagStart + TagSize);
                ICC_Append32(Result, TagSize);
                ICC_AppendTag(Result, "bXYZ");
                ICC_Append32(Result, TagStart + TagSize * 2);
                ICC_Append32(Result, TagSize);
            }
        }
    }

    //Main content
    for (;;) {
        if (Result.size() > OSize || CPos > Commands_End)
            return false;
        if (CPos == Commands_End)
            break;
        const auto Command = Enc[CPos++];
        if (Command == 1 || Command == 2 || Command == 3) { //Insert, Shuffle2, Shuffle4
            if (CPos >= Commands_End)
                return false;
            const auto Num = ICC_VarInt(Enc, CPos);
            if (Num > Size - Pos)
                return false;
            std::vector<int8u> Shuffled(Enc.begin() + Pos, Enc.begin() + Pos + (size_t)Num);
            if (Command != 1 && !Shuffled.empty())
                ICC_Shuffle(Shuffled.data(), Shuffled.size(), Command == 2 ? 2 : 4);
            Result.insert(Result.end(), Shuffled.begin(), Shuffled.end());
            Pos += (size_t)Num;
        }
        else if (Command == 4) { //Predict
            if (CPos + 2 > Commands_End)
                return false;
            const auto Flags = Enc[CPos++];
            const size_t Width = (Flags & 3) + 1;
            const int Order = (Flags & 12) >> 2;
            if (Width == 3 || Order == 3)
                return false;
            int64u Stride = Width;
            if (Flags & 16) {
                if (CPos >= Commands_End)
                    return false;
                Stride = ICC_VarInt(Enc, CPos);
                if (Stride < Width)
                    return false;
            }
            if (Result.empty() || ((Result.size() - 1) >> 2) < Stride)
                return false;
            if (CPos >= Commands_End)
                return false;
            const auto Num = ICC_VarInt(Enc, CPos);
            if (Num > Size - Pos)
                return false;
            std::vector<int8u> Shuffled(Enc.begin() + Pos, Enc.begin() + Pos + (size_t)Num);
            if (Width > 1 && !Shuffled.empty())
                ICC_Shuffle(Shuffled.data(), Shuffled.size(), Width);
            const size_t Start = Result.size();
            const auto S = (size_t)Stride;
            for (size_t i = 0; i < Shuffled.size(); i++) {
                int8u Predicted;
                if (Width == 1) {
                    const size_t p = Start + i;
                    Predicted = ICC_PredictValue<int8u>(Result[p - S], Result[p - S * 2], Result[p - S * 3], Order);
                }
                else if (Width == 2) {
                    const size_t p = Start + (i & ~(size_t)1);
                    const auto p1 = (int16u)((Result[p - S] << 8) + Result[p - S + 1]);
                    const auto p2 = (int16u)((Result[p - S * 2] << 8) + Result[p - S * 2 + 1]);
                    const auto p3 = (int16u)((Result[p - S * 3] << 8) + Result[p - S * 3 + 1]);
                    const auto Pred = ICC_PredictValue<int16u>(p1, p2, p3, Order);
                    Predicted = (int8u)((i & 1) ? (Pred & 255) : ((Pred >> 8) & 255));
                }
                else {
                    const size_t p = Start + (i & ~(size_t)3);
                    const auto Pred = ICC_PredictValue<int32u>(ICC_Read32(Result, p - S), ICC_Read32(Result, p - S * 2), ICC_Read32(Result, p - S * 3), Order);
                    Predicted = (int8u)(Pred >> ((3 - (i & 3)) * 8));
                }
                Result.push_back((int8u)(Predicted + Shuffled[i]));
            }
            Pos += (size_t)Num;
        }
        else if (Command == 10) { //XYZ
            ICC_AppendTag(Result, "XYZ ");
            Result.insert(Result.end(), 4, 0);
            if (Pos + 12 > Size)
                return false;
            Result.insert(Result.end(), Enc.begin() + Pos, Enc.begin() + Pos + 12);
            Pos += 12;
        }
        else if (Command >= 16 && Command < 16 + 8) { //Type
            ICC_AppendTag(Result, Type_Strings[Command - 16]);
            Result.insert(Result.end(), 4, 0);
        }
        else
            return false;
    }
    return Pos == Size && Result.size() == OSize;
}

//---------------------------------------------------------------------------
static bool ICC_Decode(jxl_bitreader& BR, std::vector<int8u>& ICC)
{
    const auto Enc_Size = BR.U64();
    if (Enc_Size > (1 << 24) || BR.Overflow) //Real profiles are far smaller, limit for malformed streams
        return false;
    jxl_code Code;
    if (!Code.Read(BR, 41))
        return false;
    jxl_symbol_reader Reader(Code, BR);
    std::vector<int8u> Enc;
    Enc.reserve((size_t)std::min<int64u>(Enc_Size, 0x10000));
    for (size_t i = 0; i < Enc_Size; i++) {
        size_t Context = 0;
        if (i > 128)
            Context = 1 + ICC_ByteKind1(Enc[i - 1]) + ICC_ByteKind2(Enc[i - 2]) * 8;
        Enc.push_back((int8u)Reader.ReadHybridUint(Context));
        if (BR.Overflow)
            return false;
    }
    if (!Reader.CheckFinalState())
        return false;
    return ICC_Unpredict(Enc, ICC);
}

//---------------------------------------------------------------------------
// TOC permutation, only decoded for skipping it
static bool Permutation_Skip(jxl_bitreader& BR, int32u Size)
{
    jxl_code Code;
    if (!Code.Read(BR, 8))
        return false;
    jxl_symbol_reader Reader(Code, BR);
    auto Context = [](int32u Value) -> size_t {
        size_t Token = 0;
        while (Value) {
            Token++;
            Value >>= 1;
        }
        return std::min<size_t>(Token, 7);
    };
    const auto End = Reader.ReadHybridUint(Context(Size));
    if (End > Size)
        return false;
    int32u Previous = 0;
    for (int32u i = 0; i < End; i++) {
        Previous = Reader.ReadHybridUint(Context(Previous));
        if (Previous >= Size - i || BR.Overflow)
            return false;
    }
    return Reader.CheckFinalState() && !BR.Overflow;
}

} //Namespace
#endif //MEDIAINFO_ADVANCED

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_JpegXL::File_JpegXL()
{
    //Configuration
    DataMustAlwaysBeComplete = false;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_JpegXL::Streams_Finish()
{
    if (!Have_Animation || !IsLast || !Count_Get(Stream_Video))
        return;
    Fill(Stream_Video, 0, Video_FrameCount, Frame_Count_Displayed);
    if (!IsSub && File_Size != (int64u)-1)
        Fill(Stream_Video, 0, Video_StreamSize, File_Size);
    if (Tps_Numerator && Tps_Denominator) {
        Fill(Stream_Video, 0, Video_Duration, ((float64)Duration_Ticks) * 1000 * Tps_Denominator / Tps_Numerator, 3);
        if (Duration_Min == Duration_Max && Duration_Min) {
            Fill(Stream_Video, 0, Video_FrameRate_Mode, "CFR");
            Fill(Stream_Video, 0, Video_FrameRate, ((float64)Tps_Numerator) / Tps_Denominator / Duration_Min, 3);
        }
        else if (Duration_Min < Duration_Max)
            Fill(Stream_Video, 0, Video_FrameRate_Mode, "VFR");
    }
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_JpegXL::FileHeader_Begin()
{
    if (Buffer_Size < 2)
        return false; //Must wait for more data
    if (Buffer[0] != 0xFF || Buffer[1] != 0x0A) {
        Reject();
        return false;
    }

    //The image header must be in the buffer
    if (Buffer_Size < 0x10000 && MoreData())
        return false; //Must wait for more data
    return true;
}

//---------------------------------------------------------------------------
void File_JpegXL::FileHeader_Parse()
{
    Skip_B2(                                                        "signature");
    #if MEDIAINFO_ADVANCED
        const auto BT_Data = Buffer + Buffer_Offset + (size_t)Element_Offset;
        const auto BT_Size = (size_t)(Element_Size - Element_Offset);
    #endif //MEDIAINFO_ADVANCED
    BS_Begin_LE();
    Element_Begin1("size");
    SizeHeader(Width, Height);
    Element_End0();
    Element_Begin1("metadata");
    bool all_default, extra_fields{}, have_preview{}, float_sample{};
    bool colour_all_default{ true }, want_icc{}, have_gamma{};
    int8u orientation{ 1 };
    int32u bits_per_sample{ 8 }, alpha_count{};
    int32u colour_space{ 0 }, white_point{ 1 }, primaries{ 1 }, transfer_function{ 13 }, gamma{};
    int32s Chromaticities[8]{};
    Get_TB(all_default,                                             "all_default");
    if (!all_default) {
        Get_TB(extra_fields,                                        "extra_fields");
        if (extra_fields) {
            Get_T1(3, orientation,                                  "orientation");
            orientation += 1;
            Param_Info1(orientation);
            bool have_intr_size;
            Get_TB(have_intr_size,                                  "have_intr_size");
            if (have_intr_size) {
                Element_Begin1("intrinsic_size");
                int32u intrinsic_width, intrinsic_height;
                SizeHeader(intrinsic_width, intrinsic_height);
                Element_End0();
            }
            Get_TB(have_preview,                                    "have_preview");
            if (have_preview) {
                Element_Begin1("preview");
                PreviewHeader(Preview_Width, Preview_Height);
                Element_End0();
            }
            Get_TB(Have_Animation,                                  "have_animation");
            if (Have_Animation) {
                Element_Begin1("animation");
                Get_Jxl(V(100), V(1000), B(10, 1), B(30, 1), Tps_Numerator, "tps_numerator");
                Get_Jxl(V(1), V(1001), B(8, 1), B(10, 1), Tps_Denominator, "tps_denominator");
                Info_Jxl(V(0), B(3), B(16), B(32), num_loops,       "num_loops");
                Get_TB(Have_Timecodes,                              "have_timecodes");
                Element_End0();
            }
        }
        BitDepth(float_sample, bits_per_sample);
        Skip_TB(                                                    "modular_16bit_buffers");
        int32u num_extra;
        Get_Jxl(V(0), V(1), B(4, 2), B(12, 1), num_extra,           "num_extra");
        for (int32u i = 0; i < num_extra && Element_IsOK(); ++i) {
            Element_Begin1("ex_info");
            bool d_alpha;
            int32u dim_shift = 0;
            Get_TB(d_alpha,                                         "d_alpha");
            if (d_alpha) {
                Element_Info1("Alpha");
                alpha_count++;
            }
            else {
                int32u type, name_len;
                bool float_sample_i;
                int32u bits_per_sample_i;
                Get_JxlEnum(type,                                   "type"); Param_Info1(JpegXL_ExtraChannelType(type));
                Element_Info1(JpegXL_ExtraChannelType(type));
                BitDepth(float_sample_i, bits_per_sample_i);
                Get_Jxl(V(0), V(3), V(4), B(3, 1), dim_shift,       "dim_shift");
                Get_Jxl(V(0), B(4), B(5, 16), B(10, 48), name_len,  "name_len");
                Skip_BT(static_cast<size_t>(name_len) * 8,          "name");
                switch (type) {
                case 0:
                    Skip_TB(                                        "alpha_associated");
                    alpha_count++;
                    break;
                case 2:
                    Skip_JxlF16(                                    "red");
                    Skip_JxlF16(                                    "green");
                    Skip_JxlF16(                                    "blue");
                    Skip_JxlF16(                                    "solidity");
                    break;
                case 5:
                    Info_Jxl(V(1), B(2), B(4, 3), B(8, 19), cfa_channel, "cfa_channel");
                    break;
                }
            }
            ExtraChannels_DimShift.push_back(dim_shift);
            Element_End0();
        }
        Get_TB(Xyb_Encoded,                                         "xyb_encoded");
        Element_Begin1("colour_encoding");
        Get_TB(colour_all_default,                                  "all_default");
        if (!colour_all_default) {
            Get_TB(want_icc,                                        "want_icc");
            Get_JxlEnum(colour_space,                               "colour_space"); Param_Info1(JpegXL_ColourSpace(colour_space));
            if (!want_icc) {
                if (colour_space != 2) {
                    Get_JxlEnum(white_point,                        "white_point"); Param_Info1(JpegXL_WhitePoint(white_point));
                    if (white_point == 2)
                        CustomXY(Chromaticities[6], Chromaticities[7], "white");
                }
                if (colour_space != 1 && colour_space != 2) {
                    Get_JxlEnum(primaries,                          "primaries"); Param_Info1(JpegXL_Primaries(primaries));
                    if (primaries == 2) {
                        CustomXY(Chromaticities[0], Chromaticities[1], "red");
                        CustomXY(Chromaticities[2], Chromaticities[3], "green");
                        CustomXY(Chromaticities[4], Chromaticities[5], "blue");
                    }
                }
                if (colour_space != 2) {
                    Get_TB(have_gamma,                              "have_gamma");
                    if (have_gamma) {
                        Get_T4(24, gamma,                           "gamma"); Param_Info1((float32)gamma / 10000000);
                    }
                    else {
                        Get_JxlEnum(transfer_function,              "transfer_function"); Param_Info1(Mpegv_transfer_characteristics((int8u)transfer_function));
                    }
                }
                Info_JxlEnum(rendering_intent,                      "rendering_intent"); Param_Info1(JpegXL_RenderingIntent(rendering_intent));
            }
        }
        Element_End0();
        if (extra_fields) {
            Element_Begin1("tone_mapping");
            bool tone_mapping_all_default;
            Get_TB(tone_mapping_all_default,                        "all_default");
            if (!tone_mapping_all_default) {
                int16u intensity_target;
                Get_T2(16, intensity_target,                        "intensity_target"); Param_Info2(JpegXL_F16(intensity_target), " cd/m2");
                Skip_JxlF16(                                        "min_nits");
                Skip_TB(                                            "relative_to_max_display");
                Skip_JxlF16(                                        "linear_below");
            }
            Element_End0();
        }
        Extensions();
    }
    Element_End0();
    Element_Begin1("transform_data");
    bool transform_all_default;
    Get_TB(transform_all_default,                                   "all_default");
    if (!transform_all_default) {
        if (Xyb_Encoded) {
            Element_Begin1("opsin_inverse_matrix");
            bool opsin_all_default;
            Get_TB(opsin_all_default,                               "all_default");
            if (!opsin_all_default)
                Skip_BT(16 * 16,                                    "values");
            Element_End0();
        }
        int8u custom_weights_mask;
        Get_T1(3, custom_weights_mask,                              "custom_weights_mask");
        if (custom_weights_mask & 1)
            Skip_BT(16 * 15,                                        "upsampling2_weights");
        if (custom_weights_mask & 2)
            Skip_BT(16 * 55,                                        "upsampling4_weights");
        if (custom_weights_mask & 4)
            Skip_BT(16 * 210,                                       "upsampling8_weights");
    }
    Element_End0();
    #if MEDIAINFO_ADVANCED
    std::vector<int8u> ICC;
    if (want_icc && Element_IsOK()) {
        jxl_bitreader BR(BT_Data, BT_Size, BT->Offset_Get() * 8 + BT->BitOffset_Get());
        const auto Start = BR.Pos;
        if (ICC_Decode(BR, ICC)) {
            Skip_BT(BR.Pos - Start,                                 "icc"); Param_Info2(ICC.size(), " bytes");
        }
        else if (BR.Overflow && MoreData() && Buffer_Size < 0x1000000) {
            BS_End_LE();
            Element_WaitForMoreData();
            return;
        }
        else {
            ICC.clear();
            Have_Animation_Frames = false; //Position of the frames is unknown
            Param_Info1("ICC profile is not valid");
        }
    }
    #else //MEDIAINFO_ADVANCED
    if (want_icc)
        Have_Animation_Frames = false; //ICC profile is entropy coded, its size and then the position of the frames are unknown
    #endif //MEDIAINFO_ADVANCED
    BS_End_LE();

    FILLING_BEGIN();
    Accept();
    const auto StreamKind = Have_Animation ? Stream_Video : Stream_Image;
    Stream_Prepare(StreamKind);
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_Format), "JPEG XL");
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_Width), Width);
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_Height), Height);
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_BitDepth), bits_per_sample);
    std::string ColorSpace = Xyb_Encoded ? "XYB" : JpegXL_ColourSpace(colour_space);
    if (!ColorSpace.empty() && alpha_count)
        ColorSpace += 'A';
    Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_ColorSpace), ColorSpace);
    if (!want_icc && colour_space != 2) {
        Ztring colour_primaries;
        if (colour_space != 1 && JpegXL_Chromaticities(primaries, white_point, Chromaticities)) {
            int16u Values[8]; //Green, blue, red, white, in 1/50000
            static const int8u Order[8] = { 2, 3, 4, 5, 0, 1, 6, 7 };
            for (int8u i = 0; i < 8; i++)
                Values[i] = (int16u)std::min(std::max((Chromaticities[Order[i]] + 10) / 20, 0), 0xFFFF);
            colour_primaries = MasteringDisplayColorVolume_Values_Compute(Values);
        }
        const auto transfer_characteristics = have_gamma ? "" : Mpegv_transfer_characteristics((int8u)transfer_function);
        if (!colour_primaries.empty() || *transfer_characteristics) {
            Fill(StreamKind, 0, "colour_description_present", "Yes");
            if (!colour_primaries.empty())
                Fill(StreamKind, 0, "colour_primaries", colour_primaries);
            if (*transfer_characteristics)
                Fill(StreamKind, 0, "transfer_characteristics", transfer_characteristics);
        }
        if (have_gamma)
            Fill(StreamKind, 0, "Gamma", gamma / 10000000.0);
    }
    #if MEDIAINFO_ADVANCED && defined(MEDIAINFO_ICC_YES)
    if (!ICC.empty()) {
        File_Icc ICC_Parser;
        ICC_Parser.StreamKind = StreamKind;
        ICC_Parser.IsAdditional = true;
        Open_Buffer_Init(&ICC_Parser);
        Open_Buffer_Continue(&ICC_Parser, ICC.data(), ICC.size());
        Open_Buffer_Finalize(&ICC_Parser);
        Merge(ICC_Parser, StreamKind, 0, 0);
        const auto ColorSpace_ICC = Retrieve(StreamKind, 0, "ColorSpace_ICC").To_UTF8();
        if (!Xyb_Encoded && !ColorSpace_ICC.empty() && (ColorSpace.empty() || !ColorSpace.rfind(ColorSpace_ICC, 0))) {
            if (ColorSpace.empty()) { //Unknown in the image header
                ColorSpace = ColorSpace_ICC;
                if (alpha_count)
                    ColorSpace += 'A';
                Fill(StreamKind, 0, Fill_Parameter(StreamKind, Generic_ColorSpace), ColorSpace);
            }
            Clear(StreamKind, 0, "ColorSpace_ICC"); //Same as the color space
        }
    }
    #endif
    if (orientation != 1)
        Fill_Orientation(StreamKind, 0, orientation);
    if (have_preview) {
        Stream_Prepare(Stream_Image);
        Fill(Stream_Image, StreamPos_Last, Image_Type, "Thumbnail");
        Fill(Stream_Image, StreamPos_Last, Image_Format, "JPEG XL");
        Fill(Stream_Image, StreamPos_Last, Image_Width, Preview_Width);
        Fill(Stream_Image, StreamPos_Last, Image_Height, Preview_Height);
    }

    //Frames are parsed only for the count and the duration of animations
    if (!Have_Animation || !Have_Animation_Frames)
        Finish();
    Preview_IsPending = have_preview;
    FILLING_END();
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
bool File_JpegXL::Header_Begin()
{
    //Frame data
    if (Skip_Bytes) {
        const size_t Available = Buffer_Size - Buffer_Offset;
        if (Skip_Bytes <= Available) {
            Buffer_Offset += (size_t)Skip_Bytes;
            Skip_Bytes = 0;
        }
        else if (IsSub) {
            Skip_Bytes -= Available;
            Buffer_Offset = Buffer_Size;
            return false;
        }
        else {
            GoTo(File_Offset + Buffer_Offset + Skip_Bytes);
            Skip_Bytes = 0;
            return false;
        }
    }
    if (IsLast) {
        Finish();
        return false;
    }
    if (Buffer_Offset >= Buffer_Size)
        return false;

    //The frame header and the TOC must be in the buffer
    if (Buffer_Size - Buffer_Offset < 0x10000 && MoreData())
        return false; //Must wait for more data
    return true;
}

//---------------------------------------------------------------------------
void File_JpegXL::Header_Parse()
{
    const bool is_preview = Preview_IsPending;
    const auto Default_Width = is_preview ? Preview_Width : Width;
    const auto Default_Height = is_preview ? Preview_Height : Height;
    int64u flags = 0;
    int32u frame_type = 0, upsampling = 1, group_size_shift = 1, num_passes = 1, lf_level = 0, duration = 0, blend_mode = 0, save_as_reference = 0;
    int32u frame_width = Default_Width, frame_height = Default_Height;
    int8u hshift = 0, vshift = 0;
    bool all_default, is_modular = false, do_YCbCr = false, is_last = true, is_partial = false;
    #if MEDIAINFO_ADVANCED
        const auto BT_Data = Buffer + Buffer_Offset + (size_t)Element_Offset;
        const auto BT_Size = (size_t)(Element_Size - Element_Offset);
    #endif //MEDIAINFO_ADVANCED
    BS_Begin_LE();
    Element_Begin1("frame_header");
    Get_TB(all_default,                                             "all_default");
    if (!all_default) {
        Get_T4(2, frame_type,                                       "frame_type"); Param_Info1(JpegXL_FrameType(frame_type));
        Get_TB(is_modular,                                          "encoding"); Param_Info1(is_modular ? "Modular" : "VarDCT");
        flags = Get_JxlU64(                                         "flags");
        if (!Xyb_Encoded)
            Get_TB(do_YCbCr,                                        "do_YCbCr");
        if (do_YCbCr && !(flags & 32)) {
            for (int i = 0; i < 3; i++) {
                int8u jpeg_upsampling;
                Get_T1(2, jpeg_upsampling,                          "jpeg_upsampling");
                if (jpeg_upsampling == 1 || jpeg_upsampling == 2)
                    hshift = 1;
                if (jpeg_upsampling == 1 || jpeg_upsampling == 3)
                    vshift = 1;
            }
        }
        if (!(flags & 32)) {
            Get_Jxl(V(1), V(2), V(4), V(8), upsampling,             "upsampling");
            for (size_t i = 0; i < ExtraChannels_DimShift.size(); i++) {
                Info_Jxl(V(1), V(2), V(4), V(8), ec_upsampling,     "ec_upsampling");
            }
        }
        if (is_modular)
            Get_T4(2, group_size_shift,                             "group_size_shift");
        if (!is_modular && Xyb_Encoded) {
            Skip_T1(3,                                              "x_qm_scale");
            Skip_T1(3,                                              "b_qm_scale");
        }
        if (frame_type != 2) {
            Element_Begin1("passes");
            Get_Jxl(V(1), V(2), V(3), B(3, 4), num_passes,          "num_passes");
            if (num_passes != 1) {
                int32u num_ds;
                Get_Jxl(V(0), V(1), V(2), B(1, 3), num_ds,          "num_ds");
                for (int32u i = 0; i + 1 < num_passes && Element_IsOK(); i++)
                    Skip_T1(2,                                      "shift");
                for (int32u i = 0; i < num_ds && Element_IsOK(); i++) {
                    Info_Jxl(V(1), V(2), V(4), V(8), downsample,    "downsample");
                }
                for (int32u i = 0; i < num_ds && Element_IsOK(); i++) {
                    Info_Jxl(V(0), V(1), V(2), B(3), last_pass,     "last_pass");
                }
            }
            Element_End0();
        }
        if (frame_type == 1)
            Get_Jxl(V(1), V(2), V(3), V(4), lf_level,               "lf_level");
        if (frame_type != 1) {
            bool custom_size_or_origin;
            Get_TB(custom_size_or_origin,                           "custom_size_or_origin");
            if (custom_size_or_origin) {
                int32s x0 = 0, y0 = 0;
                if (frame_type == 0 || frame_type == 3) {
                    int32u ux0, uy0;
                    Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), ux0, "x0");
                    Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), uy0, "y0");
                    x0 = (ux0 & 1) ? -(int32s)((ux0 + 1) >> 1) : (int32s)(ux0 >> 1);
                    y0 = (uy0 & 1) ? -(int32s)((uy0 + 1) >> 1) : (int32s)(uy0 >> 1);
                }
                Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), frame_width, "width");
                Get_Jxl(B(8), B(11, 256), B(14, 2304), B(30, 18688), frame_height, "height");
                is_partial = x0 > 0 || y0 > 0 || (int64s)x0 + frame_width < Default_Width || (int64s)y0 + frame_height < Default_Height;
            }
        }
        if (frame_type == 0 || frame_type == 3) {
            blend_mode = BlendingInfo(is_partial);
            for (size_t i = 0; i < ExtraChannels_DimShift.size() && Element_IsOK(); i++)
                BlendingInfo(is_partial);
            if (Have_Animation) {
                Get_Jxl(V(0), V(1), B(8), B(32), duration,          "duration");
                if (Have_Timecodes)
                    Skip_T4(32,                                     "timecode");
            }
            Get_TB(is_last,                                         "is_last");
        }
        else
            is_last = false;
        if (frame_type != 1 && !is_last)
            Get_T4(2, save_as_reference,                            "save_as_reference");
        if (frame_type != 1) {
            const bool can_be_referenced = !is_last && (!duration || save_as_reference);
            if ((can_be_referenced && !blend_mode && !is_partial && (frame_type == 0 || frame_type == 3)) || frame_type == 2)
                Skip_TB(                                            "save_before_ct");
        }
        int32u name_len;
        Get_Jxl(V(0), B(4), B(5, 16), B(10, 48), name_len,          "name_len");
        Skip_BT(static_cast<size_t>(name_len) * 8,                  "name");
        RestorationFilter(is_modular);
        Extensions();
    }
    Element_End0();

    //TOC
    int64u Data_Size = 0;
    if (Element_IsOK()) {
        Element_Begin1("toc");
        if (lf_level) {
            frame_width = (int32u)(((int64u)frame_width + ((int64u)1 << (3 * lf_level)) - 1) >> (3 * lf_level));
            frame_height = (int32u)(((int64u)frame_height + ((int64u)1 << (3 * lf_level)) - 1) >> (3 * lf_level));
        }
        const int64u Group_Dim = 128 << group_size_shift;
        const int64u xsize = ((int64u)frame_width + upsampling - 1) / upsampling;
        const int64u ysize = ((int64u)frame_height + upsampling - 1) / upsampling;
        const int64u xsize_blocks = ((xsize + (8 << hshift) - 1) / (8 << hshift)) << hshift;
        const int64u ysize_blocks = ((ysize + (8 << vshift) - 1) / (8 << vshift)) << vshift;
        const int64u num_groups = ((xsize + Group_Dim - 1) / Group_Dim) * ((ysize + Group_Dim - 1) / Group_Dim);
        const int64u num_dc_groups = ((xsize_blocks + Group_Dim - 1) / Group_Dim) * ((ysize_blocks + Group_Dim - 1) / Group_Dim);
        const int64u Entries = (num_groups == 1 && num_passes == 1) ? 1 : (2 + num_dc_groups + num_groups * num_passes);
        if (Entries > 65536)
            Trusted_IsNot("Too many TOC entries");
        else {
            bool permuted;
            Get_TB(permuted,                                        "permuted");
            if (permuted && Element_IsOK()) {
                #if MEDIAINFO_ADVANCED
                jxl_bitreader BR(BT_Data, BT_Size, BT->Offset_Get() * 8 + BT->BitOffset_Get());
                const auto Start = BR.Pos;
                if (Permutation_Skip(BR, (int32u)Entries))
                    Skip_BT(BR.Pos - Start,                         "permutation");
                else
                #endif //MEDIAINFO_ADVANCED
                    Is_Permuted = true; //Not decoded, the size of the TOC is unknown
            }
            if (!Is_Permuted && BT->BitOffset_Get())
                Skip_BT(8 - BT->BitOffset_Get(),                    "padding");
            for (int64u i = 0; i < Entries && Element_IsOK() && !Is_Permuted; i++) {
                int32u Entry;
                Get_Jxl_(B(10), B(14, 1024), B(22, 17408), B(30, 4211712), Entry);
                Data_Size += Entry;
            }
            Param_Info2(Entries, " entries");
            Element_Info2(Data_Size, " bytes");
        }
        Element_End0();
    }
    BS_End_LE();

    Header_Fill_Code(0, is_preview ? "Preview frame" : "Frame");
    Header_Fill_Size(Element_Offset);
    if (Is_Permuted) {
        Finish(); //Next frames are not reachable
        return;
    }

    FILLING_BEGIN();
    Skip_Bytes = Data_Size;
    if (is_preview)
        Preview_IsPending = false;
    else {
        if ((frame_type == 0 || frame_type == 3) && (duration || is_last)) {
            Frame_Count_Displayed++;
            Duration_Ticks += duration;
            if (duration) {
                Duration_Min = std::min(Duration_Min, duration);
                Duration_Max = std::max(Duration_Max, duration);
            }
        }
        if (is_last)
            IsLast = true;
    }
    FILLING_ELSE();
    Finish();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_JpegXL::Data_Parse()
{
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
int8u File_JpegXL::Get_Jxl_(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info)
{
    Info = 0;
    U32Dist dist[]{ d0, d1, d2, d3 };
    if (2 > BT->Remain())
    {
        Trusted_IsNot("Size is wrong");
        return 0;
    }
    int8u distribution = BT->Get(2);
    if (dist[distribution].bits > BT->Remain())
    {
        Trusted_IsNot("Size is wrong");
        return 0;
    }
    Info = BT->Get4(dist[distribution].bits);
    Info += dist[distribution].offset;
    return dist[distribution].bits + 2;
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
void File_JpegXL::Get_Jxl(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info, const char* Name)
{
    auto Bits = Get_Jxl_(d0, d1, d2, d3, Info);
    if (Bits && Trace_Activated)
    {
        Param(Name, Info, Bits);
        Param_Info(__T("(") + Ztring::ToZtring(Bits) + __T(" bits)"));
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
int64u File_JpegXL::Get_JxlU64(const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    Element_Begin1(Name);
    int64u Value = 0;
    int8u selector, value8;
    Get_T1(2, selector,                                             "selector");
    switch (selector) {
    case 1: Get_T1(4, value8,                                       "value"); Value = 1 + value8; break;
    case 2: Get_T1(8, value8,                                       "value"); Value = 17 + value8; break;
    case 3: {
        int16u value12;
        Get_T2(12, value12,                                         "value");
        Value = value12;
        for (int shift = 12; shift < 64 && Element_IsOK(); shift += 8) {
            bool more;
            Get_TB(more,                                            "more");
            if (!more)
                break;
            if (shift == 60) {
                Get_T1(4, value8,                                   "value");
                Value |= (int64u)value8 << shift;
                break;
            }
            Get_T1(8, value8,                                       "value");
            Value |= (int64u)value8 << shift;
        }
        break;
    }
    }
    Element_Info1(Value);
    Element_End0();
    return Value;
}

//---------------------------------------------------------------------------
void File_JpegXL::Skip_JxlF16(const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    int16u Value;
    Get_T2(16, Value,                                               Name); Param_Info1(JpegXL_F16(Value));
}

//---------------------------------------------------------------------------
void File_JpegXL::SizeHeader(int32u& width, int32u& height)
{
    width = 0;
    height = 0;
    bool div8;
    Get_TB(div8,                                                    "div8");
    if (div8) {
        int8u h_div8;
        Get_T1(5, h_div8,                                           "h_div8");
        height = (h_div8 + 1) * 8;
    }
    else {
        Get_Jxl(B(9, 1), B(13, 1), B(18, 1), B(30, 1), height,      "height");
    }
    int8u ratio;
    Get_T1(3, ratio,                                                "ratio");
    switch (ratio) {
    case 0:
        if (div8) {
            int8u w_div8;
            Get_T1(5, w_div8,                                       "w_div8");
            width = (w_div8 + 1) * 8;
        }
        else {
            Get_Jxl(B(9, 1), B(13, 1), B(18, 1), B(30, 1), width,   "width");
        }
        break;
    case 1: width = height; break;
    case 2: width = (int32u)((int64u)height * 12 / 10); break;
    case 3: width = (int32u)((int64u)height * 4 / 3); break;
    case 4: width = (int32u)((int64u)height * 3 / 2); break;
    case 5: width = (int32u)((int64u)height * 16 / 9); break;
    case 6: width = (int32u)((int64u)height * 5 / 4); break;
    case 7: width = (int32u)((int64u)height * 2); break;
    }
    Element_Info1(Ztring::ToZtring(width) + __T('x') + Ztring::ToZtring(height));
}

//---------------------------------------------------------------------------
void File_JpegXL::PreviewHeader(int32u& width, int32u& height)
{
    width = 0;
    height = 0;
    bool div8;
    Get_TB(div8,                                                    "div8");
    if (div8) {
        int32u h_div8;
        Get_Jxl(V(16), V(32), B(5, 1), B(9, 33), h_div8,            "h_div8");
        height = h_div8 * 8;
    }
    else {
        Get_Jxl(B(6, 1), B(8, 65), B(10, 321), B(12, 1345), height, "height");
    }
    int8u ratio;
    Get_T1(3, ratio,                                                "ratio");
    switch (ratio) {
    case 0:
        if (div8) {
            int32u w_div8;
            Get_Jxl(V(16), V(32), B(5, 1), B(9, 33), w_div8,        "w_div8");
            width = w_div8 * 8;
        }
        else {
            Get_Jxl(B(6, 1), B(8, 65), B(10, 321), B(12, 1345), width, "width");
        }
        break;
    case 1: width = height; break;
    case 2: width = (int32u)((int64u)height * 12 / 10); break;
    case 3: width = (int32u)((int64u)height * 4 / 3); break;
    case 4: width = (int32u)((int64u)height * 3 / 2); break;
    case 5: width = (int32u)((int64u)height * 16 / 9); break;
    case 6: width = (int32u)((int64u)height * 5 / 4); break;
    case 7: width = (int32u)((int64u)height * 2); break;
    }
    Element_Info1(Ztring::ToZtring(width) + __T('x') + Ztring::ToZtring(height));
}

//---------------------------------------------------------------------------
void File_JpegXL::BitDepth(bool& float_sample, int32u& bits_per_sample)
{
    Element_Begin1("bit_depth");
    Get_TB(float_sample,                                            "float_sample");
    if (!float_sample) {
        Get_Jxl(V(8), V(10), V(12), B(6, 1), bits_per_sample,       "bits_per_sample");
    }
    else {
        Get_Jxl(V(32), V(16), V(24), B(6, 1), bits_per_sample,      "bits_per_sample");
        Skip_T1(4,                                                  "exp_bits");
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_JpegXL::CustomXY(int32s& x, int32s& y, const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    Element_Begin1(Name);
    int32u x_Packed, y_Packed;
    Get_Jxl(B(19), B(19, 524288), B(20, 1048576), B(21, 2097152), x_Packed, "x");
    x = (x_Packed & 1) ? -(int32s)((x_Packed + 1) >> 1) : (int32s)(x_Packed >> 1);
    Param_Info1(x / 1000000.0);
    Get_Jxl(B(19), B(19, 524288), B(20, 1048576), B(21, 2097152), y_Packed, "y");
    y = (y_Packed & 1) ? -(int32s)((y_Packed + 1) >> 1) : (int32s)(y_Packed >> 1);
    Param_Info1(y / 1000000.0);
    Element_End0();
}

//---------------------------------------------------------------------------
void File_JpegXL::Extensions()
{
    const auto extensions = Get_JxlU64(                             "extensions");
    if (!extensions)
        return;
    int64u Size = 0;
    for (int i = 0; i < 64 && Element_IsOK(); i++)
        if ((extensions >> i) & 1)
            Size += Get_JxlU64(                                     "extension_bits");
    if (Size > BT->Remain()) {
        Trusted_IsNot("Size is wrong");
        return;
    }
    Skip_BT((size_t)Size,                                           "extension_data");
}

//---------------------------------------------------------------------------
int32u File_JpegXL::BlendingInfo(bool is_partial)
{
    Element_Begin1("blending_info");
    int32u mode;
    Get_Jxl(V(0), V(1), V(2), B(2, 3), mode,                        "mode"); Param_Info1(JpegXL_BlendMode(mode));
    const bool uses_alpha = !ExtraChannels_DimShift.empty() && (mode == 2 || mode == 3);
    if (uses_alpha) {
        Info_Jxl(V(0), V(1), V(2), B(3, 3), alpha_channel,          "alpha_channel");
    }
    if (uses_alpha || mode == 4)
        Skip_TB(                                                    "clamp");
    if (mode || is_partial) {
        Info_Jxl(V(0), V(1), V(2), V(3), source,                    "source");
    }
    Element_End0();
    return mode;
}

//---------------------------------------------------------------------------
void File_JpegXL::RestorationFilter(bool is_modular)
{
    Element_Begin1("restoration_filter");
    bool all_default;
    Get_TB(all_default,                                             "all_default");
    if (!all_default) {
        bool gab, epf_sharp_custom = false, epf_weight_custom, epf_sigma_custom;
        int8u epf_iters;
        Get_TB(gab,                                                 "gab");
        if (gab) {
            bool gab_custom;
            Get_TB(gab_custom,                                      "gab_custom");
            if (gab_custom)
                Skip_BT(16 * 6,                                     "gab_weights");
        }
        Get_T1(2, epf_iters,                                        "epf_iters");
        if (epf_iters) {
            if (!is_modular) {
                Get_TB(epf_sharp_custom,                            "epf_sharp_custom");
                if (epf_sharp_custom)
                    Skip_BT(16 * 8,                                 "epf_sharp_lut");
            }
            Get_TB(epf_weight_custom,                               "epf_weight_custom");
            if (epf_weight_custom)
                Skip_BT(16 * 3 + 32,                                "epf_channel_scale");
            Get_TB(epf_sigma_custom,                                "epf_sigma_custom");
            if (epf_sigma_custom) {
                if (!is_modular)
                    Skip_T2(16,                                     "epf_quant_mul");
                Skip_BT(16 * 3,                                     "epf_sigma_scales");
            }
            if (is_modular)
                Skip_T2(16,                                         "epf_sigma_for_modular");
        }
        Extensions();
    }
    Element_End0();
}

//---------------------------------------------------------------------------
bool File_JpegXL::MoreData()
{
    if (IsSub)
        return Codestream_IsPartial;
    return File_Offset + Buffer_Size < File_Size;
}

} //NameSpace

#endif
