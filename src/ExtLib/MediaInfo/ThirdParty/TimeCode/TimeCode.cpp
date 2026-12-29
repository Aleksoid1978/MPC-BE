/* MIT License
Copyright MediaArea.net SARL
Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/

//---------------------------------------------------------------------------
#include "TimeCode.h"
#include <limits>
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
using namespace std;
//---------------------------------------------------------------------------

namespace ZenLib
{

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
TimeCode::TimeCode()
{
    memset((char*)this, 0, sizeof(TimeCode));
}

//---------------------------------------------------------------------------
TimeCode::TimeCode(uint32_t Hours, uint8_t Minutes, uint8_t Seconds, uint32_t Frames, uint32_t FramesMax, flags Flags)
    : Frames_(Frames)
    , FramesMax_(FramesMax)
    , Hours_(Hours)
    , Minutes_(Minutes)
    , Seconds_(Seconds)
    , Flags_(Flags.SetValid())
{
    if (GetMinutes() >= 60 || GetSeconds() >= 60 || GetFrames() > GetFramesMax() || (IsDropFrame() && !GetSeconds() && GetFrames() < ((1 + GetFramesMax() / 30) << 1) && (GetMinutes() % 10)))
    {
        *this = TimeCode();
        return;
    }

    if (GetHours() > 24 && IsWrapped24Hours())
        SetHours(GetHours() % 24);
}

//---------------------------------------------------------------------------
TimeCode::TimeCode(uint64_t FrameCount, uint32_t FramesMax, flags Flags)
    : FramesMax_(FramesMax)
    , Flags_(Flags.SetValid())
{
    FromFrames(FrameCount);
}

//---------------------------------------------------------------------------
TimeCode::TimeCode(int64_t FrameCount, uint32_t FramesMax, flags Flags)
    : FramesMax_(FramesMax)
    , Flags_(Flags.SetValid())
{
    FromFrames(FrameCount);
}

//---------------------------------------------------------------------------
TimeCode::TimeCode(double GetSeconds, uint32_t FramesMax, flags Flags, bool Truncate, bool TimeIsDropFrame)
    : FramesMax_(FramesMax)
    , Flags_(Flags.SetValid())
{
    FromSeconds(GetSeconds, Truncate, TimeIsDropFrame);
}

//---------------------------------------------------------------------------
TimeCode::TimeCode(double GetSeconds, uint32_t FramesMax, flags Flags, rounding Rounding, bool TimeIsDropFrame)
    : FramesMax_(FramesMax)
    , Flags_(Flags.SetValid())
{
    FromSeconds(GetSeconds, Rounding, TimeIsDropFrame);
}

//---------------------------------------------------------------------------
TimeCode::TimeCode(const string_view& Value, uint32_t FramesMax, flags Flags, bool Ignore1001FromDropFrame)
    : FramesMax_(FramesMax)
    , Flags_(Flags.SetValid())
{
    FromString(Value, Ignore1001FromDropFrame);
}

//***************************************************************************
// Operators
//***************************************************************************

//---------------------------------------------------------------------------
static int64_t gcd_compute(int64_t a, int64_t b)
{
    while (b)
    {
        int64_t t = b;
        b = a % b;
        a = t;
    }
    return a;
}

//---------------------------------------------------------------------------
// Frame rate of the result of 2 time codes with different frame rates, with the 1.001 flag of the first one,
// and multipliers of their frame counts for this frame rate
static void Mix_FrameRates(int64_t FrameRate1, bool Is1001fps1, int64_t FrameRate2, bool Is1001fps2, int64_t& FrameRate, int64_t& Multiplier1, int64_t& Multiplier2)
{
    // A frame lasts Factor/(1000*FrameRate) seconds, the frames of the second time code are a whole number of frames
    // of the first one at the frame rate FrameRate2_Unit1
    int64_t Factor1 = 1000 + Is1001fps1;
    int64_t Factor2 = 1000 + Is1001fps2;
    int64_t Unit2 = Factor1 * FrameRate2;
    int64_t Gcd2 = gcd_compute(Factor2, Unit2);
    int64_t FrameRate2_Unit1 = Unit2 / Gcd2;
    FrameRate = FrameRate1 / gcd_compute(FrameRate1, FrameRate2_Unit1) * FrameRate2_Unit1;
    Multiplier1 = FrameRate / FrameRate1;
    Multiplier2 = Factor2 / Gcd2 * (FrameRate / FrameRate2_Unit1);
}

//---------------------------------------------------------------------------
TimeCode& TimeCode::operator +=(const TimeCode& b)
{
    if (!b.IsSet())
        return *this;
    if (!IsSet())
    {
        *this = b; // Unset value plus b is b, with its frame rate and flags
        return *this;
    }
    int64_t FrameRate1 = GetFramesMax();
    int64_t FrameRate2 = b.GetFramesMax();
    if (FrameRate1 == FrameRate2 && Is1001fps() == b.Is1001fps())
    {
        *this += b.ToFrames();
        if (b.IsTimed())
            SetTimed();
        return *this;
    }
    FrameRate1++;
    FrameRate2++;
    int64_t FrameRate, Multiplier1, Multiplier2;
    Mix_FrameRates(FrameRate1, Is1001fps(), FrameRate2, b.Is1001fps(), FrameRate, Multiplier1, Multiplier2);
    int64_t Result = ToFrames() * Multiplier1 + b.ToFrames() * Multiplier2;
    SetFramesMax(FrameRate - 1);
    FromFrames(Result);
    if (b.IsTimed() && FrameRate1 - 1 != GetFramesMax())
        SetTimed();
    return *this;
}

//---------------------------------------------------------------------------
TimeCode& TimeCode::operator -=(const TimeCode& b)
{
    if (!b.IsSet())
        return *this;
    if (!IsSet())
    {
        *this = b; // Unset value minus b is -b, with its frame rate and flags
        FromFrames(-b.ToFrames());
        return *this;
    }
    int64_t FrameRate1 = GetFramesMax();
    int64_t FrameRate2 = b.GetFramesMax();
    if (FrameRate1 == FrameRate2 && Is1001fps() == b.Is1001fps())
    {
        *this -= b.ToFrames();
        if (b.IsTimed())
            SetTimed();
        return *this;
    }
    FrameRate1++;
    FrameRate2++;
    int64_t FrameRate, Multiplier1, Multiplier2;
    Mix_FrameRates(FrameRate1, Is1001fps(), FrameRate2, b.Is1001fps(), FrameRate, Multiplier1, Multiplier2);
    int64_t Result = ToFrames() * Multiplier1 - b.ToFrames() * Multiplier2;
    SetFramesMax(FrameRate - 1);
    FromFrames(Result);
    if (b.IsTimed() && FrameRate1 - 1 != GetFramesMax())
        SetTimed();
    return *this;
}

//---------------------------------------------------------------------------
int TimeCode::Compare(const TimeCode& b) const
{
    if (!IsSet() || !b.IsSet())
        return (int)IsSet() - (int)b.IsSet();

    // Absolute values
    auto Seconds1 = (uint64_t)GetHours() * 3600 + GetMinutes() * 60 + GetSeconds();
    auto Seconds2 = (uint64_t)b.GetHours() * 3600 + b.GetMinutes() * 60 + b.GetSeconds();
    auto Frames1 = GetFrames() * ((uint64_t)b.GetFramesMax() + 1);
    auto Frames2 = b.GetFrames() * ((uint64_t)GetFramesMax() + 1);
    auto Result = Seconds1 != Seconds2 ? (Seconds1 < Seconds2 ? -1 : 1) : (Frames1 != Frames2 ? (Frames1 < Frames2 ? -1 : 1) : 0);

    // Sign
    if (IsNegative() == b.IsNegative())
        return IsNegative() ? -Result : Result;
    if (!Seconds1 && !Frames1 && !Seconds2 && !Frames2)
        return 0; // 0 and -0
    return IsNegative() ? -1 : 1;
}

//---------------------------------------------------------------------------
TimeCode& TimeCode::operator +=(const int64_t FrameCount)
{
    // Fast path if the result is in the same minute, only with values in their normal range
    if (IsSet() && !IsNegative() && FrameCount > -0x10000000 && FrameCount < 0x10000000 && GetFramesMax() < 0x100000
     && GetFrames() <= GetFramesMax() && GetSeconds() < 60 && GetMinutes() < 60 && (GetHours() < 24 || !IsWrapped24Hours()))
    {
        int32_t FrameRate = (int32_t)GetFramesMax() + 1;
        int32_t Frames = (int32_t)GetFrames() + (int32_t)FrameCount;
        int32_t Seconds = GetSeconds();
        if (Frames < 0 || Frames >= FrameRate)
        {
            Frames += Seconds * FrameRate;
            Seconds = Frames >= 0 && Frames < 60 * FrameRate ? Frames / FrameRate : -1;
            Frames -= Seconds * FrameRate;
        }
        if (Seconds > 0 || (!Seconds && !IsDropFrame())) // First second of a minute may have dropped frame numbers
        {
            SetSeconds((uint8_t)Seconds);
            SetFrames(Frames);
            return *this;
        }
    }
    FromFrames(ToFrames() + FrameCount);
    return *this;
}

//---------------------------------------------------------------------------
void TimeCode::PlusOne()
{
    if (!IsSet())
        return;

    SetFrames(GetFrames() + 1);
    if (GetFrames() > GetFramesMax() || !GetFrames())
    {
        SetSeconds(GetSeconds() + 1);
        SetFrames(0);
        if (GetSeconds() >= 60)
        {
            SetSeconds(0);
            SetMinutes(GetMinutes() + 1);

            if (IsDropFrame() && GetMinutes() % 10)
                SetFrames((1 + (uint64_t)GetFramesMax() / 30) << 1); //frames 0 and 1 (at 30 fps) are dropped for every minutes except 00 10 20 30 40 50

            if (GetMinutes() >= 60)
            {
                SetMinutes(0);
                SetHours(GetHours() + 1);
                if (IsWrapped24Hours() && GetHours() >= 24)
                    SetHours(0);
            }
        }
    }
}

//---------------------------------------------------------------------------
void TimeCode::MinusOne()
{
    if (!IsSet())
        return;

    uint32_t Temp = 0;
    if (IsDropFrame() && GetMinutes() % 10 && !GetSeconds())
        Temp = (1 + GetFramesMax() / 30) << 1; // First frame number of the minute, the previous ones are dropped
    if (GetFrames() != Temp)
    {
        SetFrames(GetFrames() - 1);
        if (IsNegative() && !GetFrames() && !GetSeconds() && !GetMinutes() && !GetHours())
            SetNegative(false);
        return;
    }

    SetFrames(GetFramesMax());
    if (!GetSeconds())
    {
        SetSeconds(59);
        if (!GetMinutes())
        {
            SetMinutes(59);
            if (!GetHours())
            {
                if (IsWrapped24Hours())
                    SetHours(23);
                else
                    FromFrames((int64_t)-1);
            }
            else
                SetHours(GetHours() - 1);
        }
        else
            SetMinutes(GetMinutes() - 1);
    }
    else
        SetSeconds(GetSeconds() - 1);
}

//---------------------------------------------------------------------------
static const uint32_t PowersOf10[] =
{
    10,
    100,
    1000,
    10000,
    100000,
    1000000,
    10000000,
    100000000,
    1000000000,
};
static const int PowersOf10_Size = sizeof(PowersOf10) / sizeof(int32_t);

//---------------------------------------------------------------------------
static bool Is_Digits2(const char* Value)
{
    return ((unsigned char)(Value[0] - '0') <= 9) & ((unsigned char)(Value[1] - '0') <= 9);
}

//---------------------------------------------------------------------------
// Check the 8 characters of hh:mm:ss in one time
static bool Is_HhMmSs(const char* Value)
{
    uint64_t Digits;
    memcpy(&Digits, Value, 8);
    Digits ^= 0x30303A30303A3030ULL; // "00:00:00", same in both directions so for all byte orders. Digits are now 0 to 9 and separators 0
    return !(((Digits + 0x76767F76767F7676ULL) | Digits) & 0x8080808080808080ULL); // The high bit is set if more than 9 (digits) or 0 (separators)
}

//---------------------------------------------------------------------------
int TimeCode::FromString(const string_view& V, bool Ignore1001FromDropFrame)
{
    const char* Value = V.data();
    size_t Length = V.size();

    // Nothing is kept from the previous value
    SetUndefined(false);
    SetNegative(false);

    // Handled undefined
    if (Length >= 8 && !memcmp(Value, "--:--:--", 8))
    {
        bool Caught = false;
        if (Length == 8)
            Caught = true;
        else if (Value[8] == ':' || Value[8] == ';')
        {
            Caught = true;
            for (size_t i = 9; i < Length; i++)
                if (Value[i] != '-')
                    Caught = false;
        }
        if (Caught)
        {
            SetUndefined();
            if (Length > 8 && Value[8] == ';' && Ignore1001FromDropFrame)
                SetDropFrame();
            SetValid();
            return 0;
        }
    }

    // Handle negative values
    if (Length && *Value == '-')
    {
        SetNegative();
        Value++;
        Length--;
    }

    //hh:mm:ss;ff or hh:mm:ss.zzzzzzzzzSfffffffff formats
    if (Length > 7 && Is_HhMmSs(Value))
    {
        if (Length > 8)
        {
            //hh:mm:ss.zzzzzzzzzSfffffffff format
            unsigned char c = (unsigned char)Value[8];
            if (c == '.' || c == ',')
            {
                if (Length == 9)
                {
                    *this = TimeCode();
                    return 1;
                }
                size_t i = 9;
                int32_t S = 0;
                size_t TheoriticalMax = i + PowersOf10_Size;
                size_t MaxLength = Length > TheoriticalMax ? TheoriticalMax : Length;
                while (i < MaxLength)
                {
                    c = (unsigned char)Value[i];
                    c -= '0';
                    if (c > 9)
                        break;
                    S *= 10;
                    S += c;
                    i++;
                }
                const size_t Digits_End = i;
                while (i < Length && Value[i] >= '0' && Value[i] <= '9')
                    i++; //Precision after 1 ns dropped
                if (i == Length)
                    SetFramesMax(PowersOf10[Digits_End - 10] - 1);
                else
                {
                    c = (unsigned char)Value[i];
                    if (i != Digits_End || (c != 'S' && c != '/'))
                    {
                        *this = TimeCode();
                        return 1;
                    }
                    i++;
                    TheoriticalMax = i + PowersOf10_Size;
                    MaxLength = Length > TheoriticalMax ? TheoriticalMax : Length;
                    uint32_t Multiplier = 0;
                    while (i < Length)
                    {
                        c = (unsigned char)Value[i];
                        c -= '0';
                        if (c > 9)
                            break;
                        Multiplier *= 10;
                        Multiplier += c;
                        i++;
                    }
                    if (i == MaxLength && i < Length && Value[i] == '0' && Multiplier == 100000000)
                    {
                        Multiplier = 1000000000;
                        i++;
                    }
                    if (i < Length)
                    {
                        *this = TimeCode();
                        return 1;
                    }
                    SetFramesMax(Multiplier - 1);
                }
                SetFrames(S);
                SetDropFrame(false);
                Set1001fps(false);
                SetField(false);
                SetTimed();
            }
            //hh:mm:ss;ff format
            else if ((Length == 11 || Length == 12)
                && (Value[8] == ':' || Value[8] == ';')
                && Is_Digits2(Value + 9)
                && (Length == 11 || (Value[11] >= '0' && Value[11] <= '9')))
            {
                SetFrames(((Value[9] - '0') * 10) + (Value[10] - '0'));
                if (Length == 12)
                    SetFrames(GetFrames() * 10 + (Value[11] - '0'));
                if (Value[8] == ';')
                {
                    SetDropFrame();
                    if (!Ignore1001FromDropFrame)
                        Set1001fps();
                }
                SetTimed(false);
            }
            else
            {
                *this = TimeCode();
                {
                    *this = TimeCode();
                    return 1;
                }
            }
        }
        else
        {
            SetFrames(0);
            SetFramesMax(0);
            SetTimed(false);
        }
        SetHours(((Value[0] - '0') * 10) + (Value[1] - '0'));
        SetMinutes(((Value[3] - '0') * 10) + (Value[4] - '0'));
        SetSeconds(((Value[6] - '0') * 10) + (Value[7] - '0'));
        if (GetMinutes() >= 60 || GetSeconds() >= 60 || GetFrames() > GetFramesMax())
        {
            *this = TimeCode();
            return 1;
        }
        if (IsDropFrame() && GetSeconds() == 0 && (GetFrames() == 0 || GetFrames() == 1) && (GetMinutes() % 10) != 0)
        {
            *this = TimeCode();
            return 1;
        }
        SetValid();
        return 0;
    }

    //Get unit
    if (!Length)
    {
        *this = TimeCode();
        return 1;
    }
    char Unit = Value[Length - 1];
    Length--; //Remove the unit from the string

    switch (Unit)
    {
        //X.X format based on time
    case 's':
    case 'm':
    case 'h':
    {
        if (Unit == 's' && Length && Value[Length - 1] == 'm')
        {
            Length--; //Remove the unit from the string
            Unit = 'n'; //Magic value for ms
        }
        unsigned char c;
        size_t i = 0;
        unsigned S = 0;
        size_t TheoriticalMax = i + PowersOf10_Size;
        size_t MaxLength = Length > TheoriticalMax ? TheoriticalMax : Length;
        while (i < MaxLength)
        {
            c = (unsigned char)Value[i];
            c -= '0';
            if (c > 9)
                break;
            S *= 10;
            S += c;
            i++;
        }
        c = (unsigned char)Value[i];
        if (i == Length ? !i : (c != '.' && c != ','))
        {
            *this = TimeCode();
            return 1;
        }
        switch (Unit)
        {
        case 'n':
            SetHours(S / 3600000);
            SetMinutes((S % 3600000) / 60000);
            SetSeconds((S % 60000) / 1000);
            S %= 1000;
            break;
        case 's':
            SetHours(S / 3600);
            SetMinutes((S % 3600) / 60);
            SetSeconds(S % 60);
            break;
        case 'm':
            SetHours(S / 60);
            SetMinutes(S % 60);
            SetSeconds(0);
            break;
        case 'h':
            SetHours(S);
            SetMinutes(0);
            SetSeconds(0);
            break;
        }
        bool IsSigned = IsNegative();
        Flags_.reset();
        SetNegative(IsSigned);
        SetTimed();
        SetValid();
        if (i != Length)
        {
            i++;
            if (i == Length)
            {
                *this = TimeCode();
                return 1;
            }
            size_t i_Start = i;
            uint64_t T = 0;
            TheoriticalMax = i + PowersOf10_Size;
            MaxLength = Length > TheoriticalMax ? TheoriticalMax : Length;
            while (i < MaxLength)
            {
                c = (unsigned char)Value[i];
                c -= '0';
                if (c > 9)
                    break;
                T *= 10;
                T += c;
                i++;
            }
            if (i != Length)
            {
                *this = TimeCode();
                return 1;
            }
            int FramesRate_Index = i - 1 - i_Start;
            if (FramesRate_Index < 0) {
                *this = TimeCode();
                return 1;
            }
            uint64_t FramesRate = PowersOf10[FramesRate_Index];
            SetFramesMax((uint32_t)FramesRate - 1);
            switch (Unit)
            {
            case 'h':
            {
                T *= 3600;
                uint64_t T_Divider = PowersOf10[0];
                T = (T + T_Divider / 2) / T_Divider;
                FramesRate /= T_Divider;
                uint64_t Temp2 = T / FramesRate;
                SetMinutes(Temp2 / 60);
                if (GetMinutes() >= 60)
                {
                    SetMinutes(0);
                    SetHours(GetHours() + 1);
                }
                SetSeconds(Temp2 % 60);
                T %= FramesRate;
                SetFramesMax((uint32_t)FramesRate - 1);
                break;
            }
            case 'm':
            {
                T *= 60;
                uint64_t T_Divider = PowersOf10[0];
                T = (T + T_Divider / 2) / T_Divider;
                FramesRate /= T_Divider;
                SetSeconds(T / FramesRate);
                if (GetSeconds() >= 60)
                {
                    SetSeconds(0);
                    SetMinutes(GetMinutes() + 1);
                    if (GetMinutes() >= 60)
                    {
                        SetHours(GetHours() + 1);
                        SetMinutes(0);
                    }
                }
                T %= FramesRate;
                SetFramesMax((uint32_t)FramesRate - 1);
                break;
            }
            case 'n':
            {
                FramesRate *= 1000;
                T += ((uint64_t)S) * FramesRate;
                if (FramesRate_Index > 5)
                {
                    uint64_t T_Divider = PowersOf10[8 - FramesRate_Index];
                    T = (T + T_Divider / 2) / T_Divider;
                    FramesRate = PowersOf10[8];
                }
                SetFramesMax((uint32_t)FramesRate - 1);
                break;
            }
            }
            SetFrames(T);
        }
        else if (Unit == 'n')
        {
            SetFrames(S);
            SetFramesMax(999);
        }
        else
        {
            SetFrames(0);
            SetFramesMax(0);
        }
        SetValid();
        return 0;
    }
    break;

    //X format based on rate
    case 'f':
    case 't':
    {
        unsigned char c;
        size_t i = 0;
        unsigned S = 0;
        size_t TheoriticalMax = i + PowersOf10_Size;
        size_t MaxLength = Length > TheoriticalMax ? TheoriticalMax : Length;
        while (i < MaxLength)
        {
            c = (unsigned char)Value[i];
            c -= '0';
            if (c > 9)
                break;
            S *= 10;
            S += c;
            i++;
        }
        if (!i || i != Length)
        {
            *this = TimeCode();
            return 1;
        }
        SetTimed(Unit == 't');
        if (IsTimed())
        {
            Set1001fps(false);
            SetDropFrame(false);
            SetField(false);
        }
        return FromFrames(IsNegative() ? -(int64_t)S : (int64_t)S);
    }
    break;
    }

    *this = TimeCode();
    return 1;
}

//---------------------------------------------------------------------------
// Split a frame count in seconds (return value) and frames, taking care of the dropped frame numbers
template<typename T>
static T Split_Frames(T& Frames, T FrameRate, T Dropped)
{
    if (Dropped)
    {
        // The first minute of 10 has all its frame numbers, the 9 other ones have dropped ones
        T Dropped2 = Dropped * 2;
        T Dropped18 = Dropped * 18;
        T Minutes_Tens_Frames = 600 * FrameRate - Dropped18;
        T Minutes_Tens = Frames / Minutes_Tens_Frames; //Count of 10 minutes
        T Remain = Frames - Minutes_Tens * Minutes_Tens_Frames;
        T Minutes_Units = (Remain < Dropped2 ? 0 : (Remain - Dropped2)) / (60 * FrameRate - Dropped2);
        Frames += Dropped18 * Minutes_Tens + Dropped2 * Minutes_Units;
    }

    T Seconds = Frames / FrameRate;
    Frames -= Seconds * FrameRate;
    return Seconds;
}

//---------------------------------------------------------------------------
// Same with a constant frame rate, the compiler replaces divisions by multiplications
template<uint32_t FrameRate>
static uint32_t Split_Frames(uint32_t& Frames, bool IsDropFrame)
{
    return IsDropFrame ? Split_Frames<uint32_t>(Frames, FrameRate, 1 + (FrameRate - 1) / 30) : Split_Frames<uint32_t>(Frames, FrameRate, 0);
}

//---------------------------------------------------------------------------
int TimeCode::FromFrames(uint64_t Frames)
{
    uint32_t Dropped = IsDropFrame() && GetFramesMax() ? (1 + GetFramesMax() / 30) : 0;
    uint64_t TotalSeconds;
    if (Frames < 0x80000000 && GetFramesMax() < 0x100000) // No overflow with 32-bit values, their division is faster
    {
        uint32_t Frames32 = (uint32_t)Frames;
        switch (GetFramesMax())
        {
        case 23: TotalSeconds = Split_Frames<24>(Frames32, IsDropFrame()); break;
        case 24: TotalSeconds = Split_Frames<25>(Frames32, IsDropFrame()); break;
        case 29: TotalSeconds = Split_Frames<30>(Frames32, IsDropFrame()); break;
        case 49: TotalSeconds = Split_Frames<50>(Frames32, IsDropFrame()); break;
        case 59: TotalSeconds = Split_Frames<60>(Frames32, IsDropFrame()); break;
        default: TotalSeconds = Split_Frames<uint32_t>(Frames32, GetFramesMax() + 1, Dropped);
        }
        Frames = Frames32;
    }
    else
        TotalSeconds = Split_Frames<uint64_t>(Frames, (uint64_t)GetFramesMax() + 1, Dropped);

    uint64_t Hours = TotalSeconds / 3600;
    uint32_t Seconds = (uint32_t)(TotalSeconds - Hours * 3600);
    if (Hours >= 24 && IsWrapped24Hours())
        Hours %= 24;
    else if (Hours > numeric_limits<uint32_t>::max())
    {
        *this = TimeCode();
        return 1;
    }
    SetHours((int32_t)Hours);
    SetMinutes((uint8_t)(Seconds / 60));
    SetSeconds((uint8_t)(Seconds % 60));
    SetFrames((int32_t)Frames);
    SetUndefined(false);
    SetNegative(false);
    SetValid();

    return 0;
}

//---------------------------------------------------------------------------
int TimeCode::FromFrames(int64_t Frames)
{
    auto IsSigned = Frames < 0;
    if (IsSigned)
        Frames = -Frames;
    if (auto Result = FromFrames((uint64_t)Frames))
        return Result;
    SetNegative(IsSigned);
    return 0;
}

//---------------------------------------------------------------------------
int TimeCode::FromSeconds(double Seconds, bool Truncate, bool TimeIsDropFrame)
{
    return FromSeconds_Direction(Seconds, Truncate ? -1 : 0, TimeIsDropFrame);
}

//---------------------------------------------------------------------------
int TimeCode::FromSeconds(double Seconds, rounding Rounding, bool TimeIsDropFrame)
{
    if (Rounding == Nearest)
        return FromSeconds_Direction(Seconds, 0, TimeIsDropFrame);

    // The direction is on the absolute value, so it depends on the sign:
    // a time just before 0 is in frame -1, so Floor is away from 0 before 0 and toward 0 after 0, Ceil is the opposite
    return FromSeconds_Direction(Seconds, (Rounding == Floor) == (Seconds < 0) ? 1 : -1, TimeIsDropFrame);
}

//---------------------------------------------------------------------------
int TimeCode::FromSeconds_Direction(double Seconds, int Direction, bool TimeIsDropFrame)
{
    // Sign
    auto IsSigned = Seconds < 0;
    if (IsSigned)
        Seconds = -Seconds;

    // Seconds to frames
    double FrameCountF = Seconds * ((int64_t)GetFramesMax() + 1) / ((!TimeIsDropFrame && Is1001fps()) ? 1.001 : 1) + (Direction ? 0.0 : 0.5);
    if (!(FrameCountF < (double)numeric_limits<int64_t>::max()))
    {
        *this = TimeCode();
        return 1;
    }
    int64_t FrameCountI = (int64_t)FrameCountF;

    // Manage rounding errors, that makes FromSeconds(ToSeconds()) neutral (symetry)
    if (FrameCountF / (FrameCountI + 1) > (double)0.999999999999999)
        FrameCountI++;
    else if (Direction > 0 && FrameCountF - FrameCountI > FrameCountF * 0.000000000000001)
        FrameCountI++;

    // Compute time code from frames, managing the need to consider time with also drop frames
    auto IsNominal = TimeIsDropFrame && IsDropFrame();
    if (IsNominal)
        SetDropFrame(false);
    if (auto Result = FromFrames(IsSigned ? -FrameCountI : FrameCountI))
        return Result;
    if (IsNominal)
    {
        SetDropFrame();
        auto Dropped = (1 + GetFramesMax() / 30) << 1;
        if (GetMinutes() % 10 && !GetSeconds() && GetFrames() < Dropped)
        {
            // This time code does not exist, using the previous or next one
            if (Direction < 0)
            {
                SetMinutes(GetMinutes() - 1);
                SetSeconds(59);
                SetFrames(GetFramesMax());
            }
            else
                SetFrames(Dropped);
        }
    }

    return 0;
}

//---------------------------------------------------------------------------
TimeCode TimeCode::ToRescaled(uint32_t FramesMax, flags Flags, rounding Rounding) const
{
    if (!IsSet())
    {
        TimeCode Result;
        if (IsUndefined())
        {
            Result.SetFramesMax(FramesMax);
            Result.Flags_ = Flags;
            Result.SetUndefined();
            Result.SetValid();
        }
        return Result;
    }

    auto Frames = ToFrames();
    auto FrameRate = (int64_t)GetFramesMax() + 1;
    if (Is1001fps() != Flags.Is1001fps())
    {
        Frames *= 1000 + (int64_t)Is1001fps();
        FrameRate *= 1000 + (int64_t)Flags.Is1001fps();
    }
    Frames *= (int64_t)FramesMax + 1;
    auto Result = Frames / FrameRate; // Toward 0
    auto Remain = Frames % FrameRate; // Same sign as Frames
    switch (Rounding)
    {
    case Nearest: // Half is away from 0, as in FromSeconds()
        if ((Remain < 0 ? -Remain : Remain) * 2 >= FrameRate)
            Result += Remain < 0 ? -1 : 1;
        break;
    case Floor:
        if (Remain < 0)
            Result--;
        break;
    case Ceil:
        if (Remain > 0)
            Result++;
        break;
    }
    return TimeCode(Result, FramesMax, Flags);
}

//---------------------------------------------------------------------------
static size_t Digits_Count(uint64_t Value)
{
    size_t Count = 1;
    while (Count <= (size_t)PowersOf10_Size && Value >= PowersOf10[Count - 1])
        Count++;
    return Count;
}

//---------------------------------------------------------------------------
// Write the last digits of a value, with leading zeros
static char* Digits_Write(char* Out, uint64_t Value, size_t Count)
{
    for (size_t i = Count; i;)
    {
        Out[--i] = (char)('0' + Value % 10);
        Value /= 10;
    }
    return Out + Count;
}

//---------------------------------------------------------------------------
static char* Digits_Write2(char* Out, uint32_t Value)
{
    Out[0] = (char)('0' + Value / 10);
    Out[1] = (char)('0' + Value % 10);
    return Out + 2;
}

//---------------------------------------------------------------------------
string TimeCode::ToString() const
{
    if (!IsValid())
        return {};
    size_t FrameMax_Length = GetFramesMax() < 100 ? 2 : Digits_Count(GetFramesMax());
    auto t = IsTimed();
    char Separator = t ? '.' : (IsDropFrame() ? ';' : ':');
    if (!IsSet())
    {
        string TC("--:--:--");
        TC += Separator;
        TC.append(FrameMax_Length, '-');
        return TC;
    }

    char Buffer[48]; // Up to 39 characters: sign, 10 digits for hours, minutes, seconds, 10 digits for frames, 'S', 10 digits for frame rate
    char* Out = Buffer;
    if (IsNegative())
        *Out++ = '-';
    if (GetHours() < 100)
        Out = Digits_Write2(Out, GetHours());
    else
        Out = Digits_Write(Out, GetHours(), Digits_Count(GetHours()));
    *Out++ = ':';
    Out = Digits_Write2(Out, GetMinutes());
    *Out++ = ':';
    Out = Digits_Write2(Out, GetSeconds());
    if (!GetFramesMax())
        return string(Buffer, Out - Buffer);

    *Out++ = Separator;
    auto Frames = GetFrames();
    if (t)
    {
        uint64_t FrameRate = (uint64_t)GetFramesMax() + 1;
        size_t FrameRate_Length = Digits_Count(FrameRate);
        if (FrameRate_Length > 1 && FrameRate == PowersOf10[FrameRate_Length - 2])
            return string(Buffer, Digits_Write(Out, Frames, FrameRate_Length - 1) - Buffer);
        Frames >>= (int)IsField();
        size_t Frames_Length = Digits_Count(Frames);
        Out = Digits_Write(Out, Frames, Frames_Length < FrameMax_Length ? FrameMax_Length : Frames_Length);
        *Out++ = 'S';
        Out = Digits_Write(Out, FrameRate, FrameRate_Length);
    }
    else
    {
        Frames >>= (int)IsField();
        if (Frames < 100 && FrameMax_Length == 2)
            Out = Digits_Write2(Out, Frames);
        else
        {
            size_t Frames_Length = Digits_Count(Frames);
            Out = Digits_Write(Out, Frames, Frames_Length < FrameMax_Length ? FrameMax_Length : Frames_Length);
        }
        if (IsField())
        {
            *Out++ = '.';
            *Out++ = (char)('0' + (GetFrames() & 1));
        }
    }

    return string(Buffer, Out - Buffer);
}

//---------------------------------------------------------------------------
int64_t TimeCode::ToFrames() const
{
    if (!IsSet())
        return 0;

    int64_t TC = (int64_t(GetHours()) * 3600
        + int64_t(GetMinutes()) * 60
        + int64_t(GetSeconds())) * ((int64_t)GetFramesMax() + 1);

    if (IsDropFrame() && GetFramesMax())
    {
        int64_t Dropped = 1 + (int64_t)(GetFramesMax() / 30);

        TC -= int64_t(GetHours()) * 108 * Dropped
            + (int64_t(GetMinutes()) / 10) * 18 * Dropped
            + (int64_t(GetMinutes()) % 10) * 2 * Dropped;
    }
    TC += GetFrames();
    if (IsNegative())
        TC = -TC;

    return TC;
}

//---------------------------------------------------------------------------
int64_t TimeCode::ToMilliseconds() const
{
    if (!IsSet())
        return 0;

    int64_t Den = (uint64_t)GetFramesMax() + 1;
    auto Frames = ToFrames();
    if (IsNegative())
        Frames = -Frames; // ToFrames() is signed, the rounding and the sign are applied below
    int64_t MS = (Frames * 1000 * (Is1001fps() ? 1.001 : 1.000) + Den / 2) / Den;
    if (IsNegative())
        MS = -MS;

    return MS;
}

//---------------------------------------------------------------------------
double TimeCode::ToSeconds(bool TimeIsDropFrame) const
{
    if (!IsSet())
        return 0;

    const auto FrameRate = (int64_t)GetFramesMax() + 1;
    double Result;
    if (TimeIsDropFrame)
    {
        auto SecondsTotal = GetHours() * 3600
            + GetMinutes() * 60
            + GetSeconds();
        const auto Frames = SecondsTotal * FrameRate + GetFrames();
        Result = ((double)Frames) / FrameRate;
    }
    else
    {
        auto Frames = ToFrames();
        if (IsNegative())
            Frames = -Frames; // ToFrames() is signed, the sign is applied below
        Result = ((double)Frames) / FrameRate;
        if (Is1001fps())
            Result *= 1.001;
    }
    if (IsNegative())
        Result = -Result;

    return Result;
}

//***************************************************************************
//
//***************************************************************************

//---------------------------------------------------------------------------
//Modified Julian Date
std::string Date_MJD(uint16_t Date_)
{
    //Calculating
    double Date = Date_;
    if ((Date_ & 0x8000) == 0) 
        Date += 0x10000;    // adjust the MJD to support dates beyond the 16 bit rollover in 2038
    int Y2 = (int)((Date - 15078.2) / 365.25);
    int M2 = (int)(((Date - 14956.1) - ((int)(Y2 * 365.25))) / 30.6001);
    int D = (int)(Date - 14956 - ((int)(Y2 * 365.25)) - ((int)(M2 * 30.6001)));
    int K = 0;
    if (M2 == 14 || M2 == 15)
        K = 1;
    int Y = Y2 + K;
    int M = M2 - 1 - K * 12;

    //Formatting
    return               to_string(1900 + Y) + '-'
        + (M < 10 ? "0" : "") + to_string(M) + '-'
        + (D < 10 ? "0" : "") + to_string(D);
}

//---------------------------------------------------------------------------
//Form: HHMMSS, BCD
std::string Time_BCD(uint32_t Time)
{
    string V("00:00:00");
    V[0] += (uint8_t)(Time >> 20) & 0x0F;
    V[1] += (uint8_t)(Time >> 16) & 0x0F;
    V[3] += (uint8_t)(Time >> 12) & 0x0F;
    V[4] += (uint8_t)(Time >> 8) & 0x0F;
    V[6] += (uint8_t)(Time >> 4) & 0x0F;
    V[7] += (uint8_t)(Time) & 0x0F;
    return V;
}

} //NameSpace
