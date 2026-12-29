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
#if defined(MEDIAINFO_ICC_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Tag/File_Icc.h"
#if defined(MEDIAINFO_SMPTEST209450_YES)
    #include "MediaInfo/Video/File_SmpteSt209450.h"
#endif //defined(MEDIAINFO_SMPTEST209450_YES)
#include <queue>
#include <cmath>
#include <cstring>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
const char* Mpegv_colour_primaries(int8u colour_primaries);
const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
const char* Mpegv_matrix_coefficients_ColorSpace(int8u matrix_coefficients);
const char* Mk_Video_Colour_Range(int8u range);
Ztring MasteringDisplayColorVolume_Values_Compute(int16u Values[8]);

//---------------------------------------------------------------------------
namespace Elements
{
    const int32u GRAY=0x47524159;
    const int32u HAGC=0x48414743;
    const int32u RGB =0x52474220;
    const int32u XYZ =0x58595A20;
    const int32u bTRC=0x62545243;
    const int32u bXYZ=0x6258595A;
    const int32u bkpt=0x626B7074;
    const int32u chad=0x63686164;
    const int32u cicp=0x63696370;
    const int32u curv=0x63757276;
    const int32u cprt=0x63707274;
    const int32u desc=0x64657363;
    const int32u dmdd=0x646D6464;
    const int32u dmnd=0x646D6E64;
    const int32u gTRC=0x67545243;
    const int32u gXYZ=0x6758595A;
    const int32u hagc=0x68616763;
    const int32u kTRC=0x6B545243;
    const int32u kXYZ=0x6B58595A;
    const int32u mluc=0x6D6C7563;
    const int32u para=0x70617261;
    const int32u rTRC=0x72545243;
    const int32u rXYZ=0x7258595A;
    const int32u sRGB=0x73524742;
    const int32u sf32=0x73663332;
    const int32u text=0x74657874;
    const int32u vued=0x76756564;
    const int32u wtpt=0x77747074;
}

//---------------------------------------------------------------------------
string Icc_Tag(int32u Signature)
{
    switch (Signature)
    {
        case Elements::HAGC: return "headroomAdaptiveGainCurve (SMPTE ST 2094-50 metadata)";
        case Elements::bTRC: return "blueTRC (Blue channel tone reproduction curve)";
        case Elements::bXYZ: return "blueMatrixColumn (Blue colorant stimulus)";
        case Elements::bkpt: return "mediaBlackPoint (Media black-point stimulus)";
        case Elements::chad: return "chromaticAdaptation (Chromatic adaptation)";
        case Elements::cicp: return "cicp (Coding-independent code points)";
        case Elements::cprt: return "copyright (Profile copyright)";
        case Elements::desc: return "description (Profile name for display)";
        case Elements::dmdd: return "deviceModelDesc (Device model description)";
        case Elements::dmnd: return "deviceMfgDesc (Device manufacturer description)";
        case Elements::gTRC: return "greenTRC (Green channel tone reproduction curven)";
        case Elements::gXYZ: return "greenMatrixColumn (Green colorant stimulus)";
        case Elements::kTRC: return "grayTRC (Gray channel tone reproduction curve)";
        case Elements::kXYZ: return "grayMatrixColumn (Gray colorant stimulus)";
        case Elements::rTRC: return "redTRC (Red channel tone reproduction curve)";
        case Elements::rXYZ: return "redMatrixColumn (Red colorant stimulus)";
        case Elements::vued: return "viewingCondDesc (Viewing conditions description)";
        case Elements::wtpt: return "mediaWhitePoint (Media white-point stimulus)";
        default            : return Ztring().From_CC4(Signature).To_UTF8();
    }
}

//---------------------------------------------------------------------------
string Icc_ColorSpace(int32u ColorSpace)
{
    switch (ColorSpace)
    {
        case 0x434D5920: return "CMY";
        case 0x434D594B: return "CMYK";
        case 0x47524159: return "Y";
        case 0x484C5320: return "HLS";
        case 0x48535620: return "HSV";
        case 0x4C616220: return "Lab";
        case 0x4C757620: return "Luv";
        case 0x52474220: return "RGB";
        case 0x58595A20: return "XYZ";
        case 0x59436272: return "YCbCr";
        case 0x59787920: return "xyY";
        default        : return Ztring().From_CC4(ColorSpace).To_UTF8();
    }
}

//***************************************************************************
// Private
//***************************************************************************

//---------------------------------------------------------------------------
struct tag
{
    int32u Signature;
    int32u Offset;
    int32u Size;
};

//---------------------------------------------------------------------------
enum icc_pos
{
    Pos_R,
    Pos_G,
    Pos_B,
    Pos_W, // White point for colorants, gray for curves
    Pos_Max,
    Pos_K=Pos_W,
};

//---------------------------------------------------------------------------
struct icc_curve
{
    vector<float64> Table;      // curv with more than 1 value, 0 to 1
    vector<float64> Parameters; // para (function type then parameters), curv with 0 or 1 value as a gamma function
};

//---------------------------------------------------------------------------
class File_Icc_Private
{
public:
    queue<tag> Tags;
    int32u ColorSpace=0;
    float64 Colorants[Pos_Max][3]{};
    bool Colorants_IsPresent[Pos_Max]{};
    float64 Chad[9]{};
    bool Chad_IsPresent=false;
    icc_curve Curves[Pos_Max];
};

//---------------------------------------------------------------------------
// Transfer functions, from non-linear to linear values
static float64 Icc_Linear(float64 x)
{
    return x;
}
static float64 Icc_sRGB(float64 x)
{
    return x<=0.04045?x/12.92:pow((x+0.055)/1.055, 2.4);
}
static float64 Icc_BT709(float64 x)
{
    return x<0.081?x/4.5:pow((x+0.099)/1.099, 1/0.45);
}
static float64 Icc_Pow(float64 x, float64 g)
{
    return x>0?pow(x, g):0;
}
static float64 Icc_Para(const vector<float64>& P, float64 x)
{
    // ICC parametricCurveType, P[0] is the function type
    const auto g=P[1];
    switch ((int)P[0])
    {
        case 0 : return Icc_Pow(x, g);
        case 1 : return x>=-P[3]/P[2]?Icc_Pow(P[2]*x+P[3], g):0;
        case 2 : return x>=-P[3]/P[2]?Icc_Pow(P[2]*x+P[3], g)+P[4]:P[4];
        case 3 : return x>=P[5]?Icc_Pow(P[2]*x+P[3], g):P[4]*x;
        default: return x>=P[5]?Icc_Pow(P[2]*x+P[3], g)+P[6]:P[4]*x+P[7];
    }
}

//---------------------------------------------------------------------------
static bool Icc_Curve_Is(const icc_curve& Curve, float64 (*Function)(float64))
{
    const float64 Tolerance=0.001;
    if (!Curve.Table.empty())
    {
        // Table values are compared at their positions, without interpolation
        const auto Count=Curve.Table.size();
        for (size_t i=0; i<Count; i++)
            if (fabs(Curve.Table[i]-Function(((float64)i)/(Count-1)))>Tolerance)
                return false;
        return true;
    }
    if (!Curve.Parameters.empty())
    {
        for (int i=0; i<=64; i++)
        {
            const auto x=((float64)i)/64;
            if (fabs(Icc_Para(Curve.Parameters, x)-Function(x))>Tolerance)
                return false;
        }
        return true;
    }
    return false;
}

//---------------------------------------------------------------------------
// Returns the transfer_characteristics code, or 0 with Gamma set for a pure gamma function
static int8u Icc_Curve_Code(const icc_curve& Curve, float64& Gamma)
{
    Gamma=0;
    if (Curve.Parameters.size()>=2 && !Curve.Parameters[0])
    {
        if (fabs(Curve.Parameters[1]-1)<0.002)
            return 8; // Linear
        Gamma=Curve.Parameters[1];
        return 0;
    }
    if (Icc_Curve_Is(Curve, Icc_sRGB))
        return 13;
    if (Icc_Curve_Is(Curve, Icc_BT709))
        return 1;
    if (Icc_Curve_Is(Curve, Icc_Linear))
        return 8;
    return 0;
}

//---------------------------------------------------------------------------
static bool Icc_Invert(const float64 M[9], float64 Inv[9])
{
    const auto Det=M[0]*(M[4]*M[8]-M[5]*M[7])-M[1]*(M[3]*M[8]-M[5]*M[6])+M[2]*(M[3]*M[7]-M[4]*M[6]);
    if (fabs(Det)<1e-12)
        return false;
    Inv[0]=(M[4]*M[8]-M[5]*M[7])/Det;
    Inv[1]=(M[2]*M[7]-M[1]*M[8])/Det;
    Inv[2]=(M[1]*M[5]-M[2]*M[4])/Det;
    Inv[3]=(M[5]*M[6]-M[3]*M[8])/Det;
    Inv[4]=(M[0]*M[8]-M[2]*M[6])/Det;
    Inv[5]=(M[2]*M[3]-M[0]*M[5])/Det;
    Inv[6]=(M[3]*M[7]-M[4]*M[6])/Det;
    Inv[7]=(M[1]*M[6]-M[0]*M[7])/Det;
    Inv[8]=(M[0]*M[4]-M[1]*M[3])/Det;
    return true;
}
static void Icc_Apply(const float64 M[9], const float64 In[3], float64 Out[3])
{
    for (int i=0; i<3; i++)
        Out[i]=M[i*3]*In[0]+M[i*3+1]*In[1]+M[i*3+2]*In[2];
}
static void Icc_Multiply(const float64 A[9], const float64 B[9], float64 Out[9])
{
    for (int i=0; i<3; i++)
        for (int j=0; j<3; j++)
            Out[i*3+j]=A[i*3]*B[j]+A[i*3+1]*B[3+j]+A[i*3+2]*B[6+j];
}

//---------------------------------------------------------------------------
// Bradford chromatic adaptation from a white point to another one
static bool Icc_Bradford(const float64 From[3], const float64 To[3], float64 M[9])
{
    static const float64 Bradford[9]={ 0.8951, 0.2664, -0.1614, -0.7502, 1.7135, 0.0367, 0.0389, -0.0685, 1.0296 };
    float64 Bradford_Inv[9], From_Cone[3], To_Cone[3];
    if (!Icc_Invert(Bradford, Bradford_Inv))
        return false;
    Icc_Apply(Bradford, From, From_Cone);
    Icc_Apply(Bradford, To, To_Cone);
    if (!From_Cone[0] || !From_Cone[1] || !From_Cone[2])
        return false;
    float64 Scale[9]={ To_Cone[0]/From_Cone[0], 0, 0, 0, To_Cone[1]/From_Cone[1], 0, 0, 0, To_Cone[2]/From_Cone[2] };
    float64 Temp[9];
    Icc_Multiply(Scale, Bradford, Temp);
    Icc_Multiply(Bradford_Inv, Temp, M);
    return true;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Icc::~File_Icc()
{
    delete P;
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
void File_Icc::FileHeader_Parse()
{
    if (Frame_Count_Max)
    {
        Frame_Count++;
        if (Frame_Count<Frame_Count_Max)
        {
            Element_WaitForMoreData();
            return;
        }
    }

    if (Buffer_Size<132)
    {
        Element_WaitForMoreData();
        return;
    }

    //Parsing
    int32u Size, ColorSpace, acsp, DeviceModel;
    int8u Version_M, Version_m;
    Get_B4 (Size,                                               "Profile size");
    if ((IsSub && Size<Buffer_Size) || (!IsSub && File_Size!=(int64u)-1 && (Size<File_Size || Size>=0x01000000)))
    {
        Reject();
        return;
    }
    Skip_C4(                                                    "Preferred CMM type");
    Element_Begin1("Profile version");
        Get_B1(Version_M,                                       "Major");
        BS_Begin();
        Get_S1 (4, Version_m,                                   "Minor");
        Info_S1(4, Version_f,                                   "Fix");
        BS_End();
        Skip_B2(                                                "Reserved");
        Element_Info1(Ztring().From_Number(Version_M)+__T('.')+Ztring().From_Number(Version_m)+__T('.')+Ztring().From_Number(Version_f));
    Element_End0();
    Skip_C4(                                                    "Profile/Device class");
    Get_C4 (ColorSpace,                                         "Colour space of data");
    Skip_C4(                                                    "PCS");
    Element_Begin1("Date/Time");
        int16u YY, MM, DD, hh, mm, ss;
        Get_B2 (YY,                                             "Year");
        Get_B2 (MM,                                             "Month");
        Get_B2 (DD,                                             "Day");
        Get_B2 (hh,                                             "Hour");
        Get_B2 (mm,                                             "Minute");
        Get_B2 (ss,                                             "Second");
        if (!IsSub && (YY || MM || DD || hh || mm || ss) && (YY<=1970 || MM>12 || DD>31 || hh>=24 || mm>=60 || ss>=60))
        {
            Element_End0();
            Reject();
            return;
        }
        #if MEDIAINFO_TRACE
            string DateTime;
            DateTime+='0'+YY/1000;
            DateTime+='0'+(YY%1000)/100;
            DateTime+='0'+(YY%100)/10;
            DateTime+='0'+(YY%10);
            DateTime+='-';
            DateTime+='0'+MM/10;
            DateTime+='0'+(MM%10);
            DateTime+='-';
            DateTime+='0'+DD/10;
            DateTime+='0'+(DD%10);
            DateTime+=' ';
            DateTime+='0'+hh/10;
            DateTime+='0'+(hh%10);
            DateTime+=':';
            DateTime+='0'+mm/10;
            DateTime+='0'+(mm%10);
            DateTime+=':';
            DateTime+='0'+ss/10;
            DateTime+='0'+(ss%10);
            Element_Info1(DateTime.c_str());
        #endif //MEDIAINFO_TRACE
    Element_End0();
    Get_C4 (acsp,                                               "'acsp' profile file signature");
    if (acsp!=0x61637370)
    {
        Reject();
        return;
    }
    Skip_C4(                                                    "Primary platform signature");
    Skip_B4(                                                    "Flags");
    Skip_C4(                                                    "Device manufacturer");
    Get_C4 (DeviceModel,                                        "Device model");
    Skip_B4(                                                    "Device attributes");
    Skip_B4(                                                    "Device attributes");
    Skip_B4(                                                    "Rendering Intent");
    Skip_XYZ(12,                                                "Illuminant of the PCS");
    Skip_C4(                                                    "Profile creator signature");
    Skip_B4(                                                    "Profile ID");
    Skip_B4(                                                    "Profile ID");
    Skip_B4(                                                    "Profile ID");
    Skip_B4(                                                    "Profile ID");
    Skip_XX(128-Element_Offset,                                 "Reserved");

    if (P)
        return;

    Accept("ICC");
    Fill(Stream_General, 0, General_Format, "ICC");
    if ((IsSub && Size>Buffer_Size) || (!IsSub && File_Size!=(int64u)-1 && Size>File_Size))
        Fill(Stream_General, 0, "Truncated", "Yes");
    Fill(Stream_General, 0, General_Format_Version, __T("Version ")+Ztring::ToZtring(Version_M)+__T('.')+Ztring::ToZtring(Version_m));
    if (Version_M!=2 && Version_M!=4)
    {
        ForceFinish(); //Tags are not parsed for other versions, nothing else to do (Finish() continues parsing if ParseSpeed>=1)
        return;
    }
    Stream_Prepare(StreamKind);
    switch (DeviceModel)
    {
        case Elements::sRGB:
            Fill(StreamKind_Last, 0, "colour_description_present", "Yes", Unlimited, true, true);
            Fill(StreamKind_Last, 0, "colour_primaries", Mpegv_colour_primaries(1), Unlimited, true, true);
            Fill(StreamKind_Last, 0, "transfer_characteristics", Mpegv_transfer_characteristics(13), Unlimited, true, true);
            Fill(StreamKind_Last, 0, "matrix_coefficients", Mpegv_matrix_coefficients(0), Unlimited, true, true);
            if (!IsAdditional)
                Fill(StreamKind_Last, 0, "ColorSpace", Mpegv_matrix_coefficients_ColorSpace(0), Unlimited, true, true);
            Fill(StreamKind_Last, 0, "colour_range", Mk_Video_Colour_Range(2), Unlimited, true, true);
            break;
    }
    Fill(StreamKind, 0, "ColorSpace_ICC", Icc_ColorSpace(ColorSpace));
    if (!IsAdditional)
    {
        Fill(StreamKind, 0, "ColorSpace", Icc_ColorSpace(ColorSpace), true, true);
        Fill_SetOptions(StreamKind, 0, "ColorSpace_ICC", "N YTY");
    }
    P = new File_Icc_Private;
    P->ColorSpace=ColorSpace;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Icc::Streams_Finish()
{
    if (!P || !Count_Get(StreamKind))
        return;

    //Color primaries from the colorants, if not provided by a cicp tag or the device model
    if (P->ColorSpace==Elements::RGB && P->Colorants_IsPresent[Pos_R] && P->Colorants_IsPresent[Pos_G] && P->Colorants_IsPresent[Pos_B] && Retrieve_IsEmpty(StreamKind, 0, "colour_primaries"))
    {
        //Colorants are adapted to the PCS illuminant, the adaptation is undone
        float64 White[3];
        for (int i=0; i<3; i++)
            White[i]=P->Colorants[Pos_R][i]+P->Colorants[Pos_G][i]+P->Colorants[Pos_B][i];
        float64 Adaptation[9];
        bool IsOk, IsAssumed=false;
        if (P->Chad_IsPresent)
            IsOk=Icc_Invert(P->Chad, Adaptation);
        else
        {
            //Without chromatic adaptation tag, the white point is the media white point if it is not D50, else D65 is tried
            static const float64 D65[3]={ 0.95047, 1.0, 1.08883 };
            const float64* Source=D65;
            if (P->Colorants_IsPresent[Pos_W])
            {
                const auto& W=P->Colorants[Pos_W];
                const auto Sum=W[0]+W[1]+W[2];
                if (Sum>0 && (fabs(W[0]/Sum-0.3457)>0.002 || fabs(W[1]/Sum-0.3585)>0.002))
                    Source=W;
            }
            IsAssumed=Source==D65;
            IsOk=Icc_Bradford(White, Source, Adaptation);
        }
        for (int Try=0; IsOk && Try<2; Try++)
        {
            int16u Values[8]; // G, B, R, W
            static const size_t Order[3]={ Pos_G, Pos_B, Pos_R };
            for (int i=0; i<4; i++)
            {
                float64 XYZ[3];
                Icc_Apply(Adaptation, i<3?P->Colorants[Order[i]]:White, XYZ);
                const auto Sum=XYZ[0]+XYZ[1]+XYZ[2];
                if (Sum<=0)
                {
                    IsOk=false;
                    break;
                }
                for (int j=0; j<2; j++)
                {
                    auto Value=XYZ[j]/Sum*50000+0.5;
                    Values[i*2+j]=(int16u)(Value<0?0:(Value>50000?50000:Value));
                }
            }
            if (!IsOk)
                break;
            Ztring colour_primaries=MasteringDisplayColorVolume_Values_Compute(Values);
            if (IsAssumed && !colour_primaries.rfind(__T("R: "), 0))
            {
                //Not a known set with D65, the values of the profile are used
                static const float64 Identity[9]={ 1, 0, 0, 0, 1, 0, 0, 0, 1 };
                memcpy(Adaptation, Identity, sizeof(Adaptation));
                IsAssumed=false;
                continue;
            }
            Fill(StreamKind, 0, "colour_description_present", "Yes", Unlimited, true, true);
            Fill(StreamKind, 0, "colour_primaries", colour_primaries);
            break;
        }
    }

    //Transfer characteristics from the curves, if not provided by a cicp tag or the device model
    if ((P->ColorSpace==Elements::RGB || P->ColorSpace==Elements::GRAY) && Retrieve_IsEmpty(StreamKind, 0, "transfer_characteristics"))
    {
        float64 Gamma;
        int8u Code;
        if (P->ColorSpace==Elements::GRAY)
            Code=Icc_Curve_Code(P->Curves[Pos_K], Gamma);
        else
        {
            Code=Icc_Curve_Code(P->Curves[Pos_R], Gamma);
            for (size_t i=Pos_G; i<=Pos_B; i++)
            {
                float64 Gamma2;
                if (Icc_Curve_Code(P->Curves[i], Gamma2)!=Code || fabs(Gamma2-Gamma)>0.002)
                {
                    Code=0;
                    Gamma=0;
                }
            }
        }
        if (Code)
        {
            Fill(StreamKind, 0, "colour_description_present", "Yes", Unlimited, true, true);
            Fill(StreamKind, 0, "transfer_characteristics", Mpegv_transfer_characteristics(Code));
        }
        else if (Gamma>0)
            Fill(StreamKind, 0, "Gamma", 1/Gamma); // As PNG gAMA, the encoding gamma
    }

    //Profile description, if the same as the color primaries
    const auto& Description=Retrieve(StreamKind, 0, "colour_primaries_ICC_Description");
    if (!Description.empty() && Description==Retrieve(StreamKind, 0, "colour_primaries"))
        Clear(StreamKind, 0, "colour_primaries_ICC_Description");
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Icc::Read_Buffer_Continue()
{
    if (P->Tags.empty())
    {
        if (Element_Size<4)
        {
            Element_WaitForMoreData();
            return;
        }
        int32u TagCount;
        Peek_B4(TagCount);
        if (Buffer_Size<132+12*(size_t)TagCount)
        {
            Element_WaitForMoreData();
            return;
        }
        Element_Begin1("Tag table");
        Skip_B4(                                                "TagCount");
        for (int32u i=0; i<TagCount; i++)
        {
            Element_Begin1("Tag");
            int32u Signature, Offset, Size;
            Get_B4 (Signature,                                  "Signature"); Param_Info1(Icc_Tag(Signature).c_str());
            Get_B4 (Offset,                                     "Offset");
            Get_B4 (Size,                                       "Size");
            Element_Info1(Ztring().From_CC4(Signature));
            P->Tags.emplace(tag{ Signature, Offset, Size });
            Element_End0();
        }
        Element_End0();
    }

    while (!P->Tags.empty())
    {
        const auto& Tag=P->Tags.front();
        auto Offset_Begin=(IsSub?0:File_Offset)+Buffer_Offset;
        auto Offset_Current=Offset_Begin+Element_Offset;
        auto Offset_End=File_Offset+Buffer_Size;
        auto Offset_Next=Tag.Offset;
        if (Offset_Current!=Offset_Next)
        {
            if (Offset_Next>Offset_Current)
            {
                Skip_XX(Offset_Next-Offset_Current,             "Padding");
                Offset_Current=Offset_Next;
            }
            if (Offset_Next<Offset_Begin || Offset_Next>=Offset_End)
            {
                GoTo(Offset_Next);
                return;
            }
            Element_Offset=Offset_Next-Offset_Begin;
        }
        auto Signature=Tag.Signature;
        auto Size=Tag.Size;
        if (Offset_End-Offset_Next<Size)
        {
            Buffer_Offset+=Element_Offset;
            Element_WaitForMoreData();
            return;
        }
        Element_Begin1(Icc_Tag(Signature).c_str());
        auto End=Element_Offset+Size;
        if (Size>8)
        {
            Size-=8;
            int32u Format;
            Get_C4 (Format,                                     "Signature");
            Skip_B4(                                            "Reserved");
            switch (Signature)
            {
                case Elements::HAGC: HAGC(Format, Size); break;
                case Elements::bTRC: xTRC(Format, Size, Pos_B); break;
                case Elements::bXYZ: xXYZ(Format, Size, Pos_B); break;
                case Elements::bkpt: xxpt(Format, Size); break;
                case Elements::chad: chad(Format, Size); break;
                case Elements::cicp: cicp(Format, Size); break;
                case Elements::cprt: cprt(Format, Size); break;
                case Elements::desc: desc(Format, Size); break;
                case Elements::dmdd: dmdd(Format, Size); break;
                case Elements::dmnd: dmnd(Format, Size); break;
                case Elements::gTRC: xTRC(Format, Size, Pos_G); break;
                case Elements::gXYZ: xXYZ(Format, Size, Pos_G); break;
                case Elements::kTRC: xTRC(Format, Size, Pos_K); break;
                case Elements::kXYZ: xxpt(Format, Size); break;
                case Elements::rTRC: xTRC(Format, Size, Pos_R); break;
                case Elements::rXYZ: xXYZ(Format, Size, Pos_R); break;
                case Elements::vued: vued(Format, Size); break;
                case Elements::wtpt: xXYZ(Format, Size, Pos_W); break;
                default: Skip_XX(Size,                          "Data");
            }
        }
        if (End>Element_Offset)
        {
            Skip_XX(End-Element_Offset,                         "Unknown");
        }
        Element_End0();
        P->Tags.pop();
    }

    ForceFinish(); //All tags are parsed, nothing else to do (Finish() continues parsing if ParseSpeed>=1)
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Icc::HAGC(int32u Format, int32u Size)
{
    if (Format!=Elements::hagc || Size<4)
        return;

    //Parsing
    int32u Metadata_Size;
    Get_B4 (Metadata_Size,                                      "Size of the SMPTE ST 2094-50 metadata");
    if (Metadata_Size>Size-4)
    {
        Trusted_IsNot("Size of the SMPTE ST 2094-50 metadata is more than the tag size");
        return;
    }
    #if defined(MEDIAINFO_SMPTEST209450_YES)
        File_SmpteSt209450 MI;
        Open_Buffer_Init(&MI);
        Open_Buffer_Continue(&MI, Metadata_Size);

        FILLING_BEGIN();
            if (Fill_HDR_Format(StreamKind_Last, StreamPos_Last, MI.HDR))
                for (const auto& Info : MI.Infos)
                    Fill(StreamKind_Last, StreamPos_Last, Info.first.c_str(), Info.second);
        FILLING_END();
    #else //defined(MEDIAINFO_SMPTEST209450_YES)
        Skip_XX(Metadata_Size,                                  "SMPTE ST 2094-50 metadata");
    #endif //defined(MEDIAINFO_SMPTEST209450_YES)
}

//---------------------------------------------------------------------------
void File_Icc::xTRC(int32u Format, int32u Size, size_t Pos)
{
    switch (Format)
    {
        case Elements::curv: Get_curv(Size, Pos); break;
        case Elements::para: Get_para(Size, Pos); break;
        default:;
    }
}

//---------------------------------------------------------------------------
void File_Icc::xXYZ(int32u Format, int32u Size, size_t Pos)
{
    switch (Format)
    {
        case Elements::XYZ: Get_XYZ(Size, "Value", Pos); break;
        default:;
    }
}

//---------------------------------------------------------------------------
void File_Icc::chad(int32u Format, int32u Size)
{
    if (Format!=Elements::sf32 || Size!=36)
        return;

    //Parsing
    float64 Values[9];
    for (int i=0; i<9; i++)
        Get_s15Fixed16Number(Values[i], "Value");

    FILLING_BEGIN();
        memcpy(P->Chad, Values, sizeof(Values));
        P->Chad_IsPresent=true;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Icc::cicp(int32u Format, int32u Size)
{
    if (Format!=Elements::cicp || Size!=4)
        return;

    //Parsing
    int8u ColourPrimaries, TransferFunction, MatrixCoefficients, VideoFullRangeFlag;
    Get_B1 (ColourPrimaries,                                    "Colour Primaries"); Param_Info1(Mpegv_colour_primaries(ColourPrimaries));
    Get_B1 (TransferFunction,                                   "Transfer Function"); Param_Info1(Mpegv_transfer_characteristics(TransferFunction));
    Get_B1 (MatrixCoefficients,                                 "Matrix Coefficients"); Param_Info1(Mpegv_matrix_coefficients(MatrixCoefficients));
    Get_B1 (VideoFullRangeFlag,                                 "Video Full Range Flag"); Param_Info1(Mk_Video_Colour_Range(VideoFullRangeFlag+1));

    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, "colour_description_present", "Yes");
        auto colour_primaries=Mpegv_colour_primaries(ColourPrimaries);
        Fill(StreamKind_Last, StreamPos_Last, "colour_primaries", (*colour_primaries)?colour_primaries:std::to_string(ColourPrimaries).c_str());
        auto transfer_characteristics=Mpegv_transfer_characteristics(TransferFunction);
        Fill(StreamKind_Last, StreamPos_Last, "transfer_characteristics", (*transfer_characteristics)?transfer_characteristics:std::to_string(TransferFunction).c_str());
        auto matrix_coefficients=Mpegv_matrix_coefficients(MatrixCoefficients);
        Fill(StreamKind_Last, StreamPos_Last, "matrix_coefficients", (*matrix_coefficients)?matrix_coefficients:std::to_string(MatrixCoefficients).c_str());
        Ztring ColorSpace=Mpegv_matrix_coefficients_ColorSpace(MatrixCoefficients);
        if (!IsAdditional && !ColorSpace.empty() && ColorSpace!=Retrieve(StreamKind_Last, StreamPos_Last, "ColorSpace"))
            Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", Mpegv_matrix_coefficients_ColorSpace(MatrixCoefficients));
        Fill(StreamKind_Last, StreamPos_Last, "colour_range", Mk_Video_Colour_Range(VideoFullRangeFlag+1));
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Icc::cprt(int32u Format, int32u Size)
{
    Ztring Description;
    switch (Format)
    {
        case Elements::text: Skip_text(Size); break;
        case Elements::mluc: Get_mluc(Size, Description); break;
        default:;
    }
}

//---------------------------------------------------------------------------
void File_Icc::desc(int32u Format, int32u Size)
{
    //Parsing
    Ztring Description;
    switch (Format)
    {
        case Elements::desc: Get_desc(Size, Description); break;
        case Elements::mluc: Get_mluc(Size, Description); break;
        default:;
    }

    //Filling
    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, "colour_primaries_ICC_Description", Description);
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Icc::dmdd(int32u Format, int32u Size)
{
    //Parsing
    Ztring Description;
    switch (Format)
    {
        case Elements::desc: Get_desc(Size, Description); break;
        case Elements::mluc: Get_mluc(Size, Description); break;
        default:;
    }
}

//---------------------------------------------------------------------------
void File_Icc::dmnd(int32u Format, int32u Size)
{
    //Parsing
    Ztring Description;
    switch (Format)
    {
        case Elements::desc: Get_desc(Size, Description); break;
        case Elements::mluc: Get_mluc(Size, Description); break;
        default:;
    }
}

//---------------------------------------------------------------------------
void File_Icc::vued(int32u Format, int32u Size)
{
    //Parsing
    Ztring Description;
    switch (Format)
    {
        case Elements::desc: Get_desc(Size, Description); break;
        case Elements::mluc: Get_mluc(Size, Description); break;
        default:;
    }
}

//---------------------------------------------------------------------------
void File_Icc::xxpt(int32u Format, int32u Size)
{
    switch (Format)
    {
        case Elements::XYZ: Skip_XYZ(Size, "Value"); break;
        default:;
    }
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
void File_Icc::Get_curv(int32u Size, size_t Pos)
{
    int32u Count;
    Get_B4 (Count,                                              "Count");
    if (4+4*(((int64u)Count+1)/2)!=Size)
        return;
    Loop_CheckValue(Count, 2, "Count");
    auto& Curve=P->Curves[Pos];
    Curve=icc_curve();
    if (Count==1)
    {
        int16u Gamma;
        Get_B2 (Gamma,                                          "Gamma"); Param_Info1(Ztring::ToZtring(((float64)Gamma)/256, 3));
        Curve.Parameters={ 0, ((float64)Gamma)/256 };
    }
    else if (!Count)
        Curve.Parameters={ 0, 1 };
    else
    {
        Curve.Table.reserve(Count);
        for (int32u i=0; i<Count; i++)
        {
            int16u Value;
            Get_B2 (Value,                                      "Value");
            Curve.Table.push_back(((float64)Value)/65535);
        }
    }
    if (Count%2)
        Skip_B2(                                                "Padding");
}

//---------------------------------------------------------------------------
void File_Icc::Get_para(int32u Size, size_t Pos)
{
    static const int8u Para_Count[5]={ 1, 3, 4, 5, 7 };
    if (Size<4)
        return;
    int16u FunctionType;
    Get_B2 (FunctionType,                                       "Function type");
    Skip_B2(                                                    "Reserved");
    if (FunctionType>=5 || Size<4+4*(int32u)Para_Count[FunctionType])
        return;
    auto& Curve=P->Curves[Pos];
    Curve=icc_curve();
    Curve.Parameters.push_back(FunctionType);
    for (int8u i=0; i<Para_Count[FunctionType]; i++)
    {
        float64 Value;
        Get_s15Fixed16Number(Value, "Parameter");
        Curve.Parameters.push_back(Value);
    }
}

//---------------------------------------------------------------------------
void File_Icc::Get_desc(int32u Size, Ztring& Value)
{
    if (Size<4)
        return;
    int32u Length;
    Get_B4 (Length,                                             "Length");
    if (Size<4+Length)
        return;
    Get_UTF8 (Length, Value,                                    "Value");
}

//---------------------------------------------------------------------------
void File_Icc::Get_mluc(int32u Size, Ztring& Value)
{
    if (Size<8)
        return;
    int32u Count, RecordSize;
    Get_B4 (Count,                                              "Number of records");
    Get_B4 (RecordSize,                                         "Record size");
    if (RecordSize!=12 || Size<8+((int64u)Count)*RecordSize)
        return;
    vector<int32u> Lengths;
    for (int32u i=0; i<Count; i++)
    {
        Element_Begin1("Length");
        int32u Length;
        Skip_C2(                                                "Language code");
        Skip_C2(                                                "Country code");
        Get_B4 (Length,                                         "Length");
        Skip_B4(                                                "Offset");
        Lengths.push_back(Length);
        Element_End0();
    }
    Ztring Desc;
    for (int32u i=0; i<Count; i++)
    {
        Get_UTF16B (Lengths[i], Desc,                           "Description");
        if (!i)
            Value=Desc;
    }
}

//---------------------------------------------------------------------------
void File_Icc::Skip_text(int32u Size)
{
    Skip_UTF8(Size,                                             "Value");
}

//---------------------------------------------------------------------------
void File_Icc::Skip_XYZ(int32u Size, const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    if (Size!=12)
        return;
    #if MEDIAINFO_TRACE
        Element_Begin1(Name);
        Skip_s15Fixed16Number("X");
        Skip_s15Fixed16Number("Y");
        Skip_s15Fixed16Number("Z");
        Element_End0();
    #else //MEDIAINFO_TRACE
        Skip_XX(12,                                             Name);
    #endif //MEDIAINFO_TRACE
}

//---------------------------------------------------------------------------
void File_Icc::Get_XYZ(int32u Size, const char* Name, size_t Pos)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    if (Size!=12)
        return;
    Element_Begin1(Name);
    float64 Values[3];
    Get_s15Fixed16Number(Values[0], "X");
    Get_s15Fixed16Number(Values[1], "Y");
    Get_s15Fixed16Number(Values[2], "Z");
    Element_End0();
    memcpy(P->Colorants[Pos], Values, sizeof(Values));
    P->Colorants_IsPresent[Pos]=true;
}

//---------------------------------------------------------------------------
void File_Icc::Get_s15Fixed16Number(float64& Value, const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    int32u Raw;
    Get_B4 (Raw, Name);
    Value=((float64)(int32s)Raw)/0x10000;
    Param_Info1(Ztring().From_Number(Value, 6));
}

//---------------------------------------------------------------------------
void File_Icc::Skip_s15Fixed16Number(const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    Info_B4(Value, Name); Param_Info1(Ztring().From_Number(((float64)Value) / 0x10000, 6));
}

} //NameSpace

#endif //MEDIAINFO_ICC_YES
