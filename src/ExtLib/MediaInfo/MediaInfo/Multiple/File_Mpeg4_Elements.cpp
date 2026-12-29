/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Contributor: Lionel Duchateau, kurtnoise@free.fr
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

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
using namespace std;
//---------------------------------------------------------------------------


//---------------------------------------------------------------------------
#if defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_CAF_YES) || defined(MEDIAINFO_MK_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include <string>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

using namespace ZenLib;

//---------------------------------------------------------------------------
const char* Mpeg4_chan(int16u Ordering)
{
    //Source: http://developer.apple.com/library/mac/#documentation/MusicAudio/Reference/CACoreAudioReference/CoreAudioTypes/CompositePage.html
    //Arbitrary decision (0° = Front):
    //Front = 0°-80°
    //Side = 80°-120°
    //Rear = 120°-180°
    switch(Ordering)
    {
        case 100 : return "Front: C";
        case 101 : return "Front: L R";
        case 102 : return "Front: L R (Headphones)"; //With headphones
        case 103 : return "Front: L R (Matrix)"; //With matrix
        case 104 : return "Front: C S";
        case 105 : return "Front: X Y";
        case 106 : return "Front: L R (Binaural)";
        case 107 : return "Front: W X Y Z";
        case 108 : return "Front: L R, Side: L R";
        case 109 : return "Front: L C R, Back: L R";
        case 110 : return "Front: L C R, Back: L C R";
        case 111 : return "Front: L C R, Wide: L R, Back: L C R";
        case 112 : return "Front: L R, Back: L R, High: L R, HiRear: L R";
        case 113 : return "Front: L C R";
        case 114 : return "Front: L C R";
        case 115 : return "Front: L C R, Back: C";
        case 116 : return "Front: L C R, Back: C";
        case 117 : return "Front: L C R, Side: L R";
        case 118 : return "Front: L C R, Side: L R";
        case 119 : return "Front: L C R, Side: L R";
        case 120 : return "Front: L C R, Side: L R";
        case 121 : return "Front: L C R, Side: L R, LFE";
        case 122 : return "Front: L C R, Side: L R, LFE";
        case 123 : return "Front: L C R, Side: L R, LFE";
        case 124 : return "Front: L C R, Side: L R, LFE";
        case 125 : return "Front: L C R, Side: L R, Back: C, LFE";
        case 126 : return "Front: L Lc C Rc R, Side: L R, LFE";
        case 127 : return "Front: L Lc C Rc R, Side: L R, LFE";
        case 128 : return "Front: L C R, Side: L R, Back: L R, LFE";
        case 129 : return "Front: L Lc C Rc R, Side: L R, LFE";
        case 130 : return "Front: L C R, Side: L R, LFE, Front: L R (Matrix)";
        case 131 : return "Front: L R, Back: C";
        case 132 : return "Front: L R, Side: L R";
        case 133 : return "Front: L R, LFE";
        case 134 : return "Front: L R, Back: C, LFE";
        case 135 : return "Front: L R, Side: L R, LFE";
        case 136 : return "Front: L C R, LFE";
        case 137 : return "Front: L C R, Back: C, LFE";
        case 138 : return "Front: L R, Side: L R, LFE";
        case 139 : return "Front: L C R, Side: L R, Back: C";
        case 140 : return "Front: L C R, Side: L R, Back: L R";
        case 141 : return "Front: L C R, Side: L R, Back: C";
        case 142 : return "Front: L C R, Side: L R, Back: C, LFE";
        case 143 : return "Front: L C R, Side: L R, Back: L R";
        case 144 : return "Front: L C R, Side: L R, Back: L C R";
        case 145 : return "Front: L C R, Side: L R, Wide: L R, Back: C, SurroundDirect: L C R, High: L C R, LFE, LFE2";
        case 146 : return "Front: L Lc C Rc R, Side: L R, Wide: L R, Back: C, SurroundDirect: L C R, High: L C R, LFE, LFE2, HI, VI, Haptic";
        default  : return "";
    }
}

//---------------------------------------------------------------------------
const char* Mpeg4_chan_Layout(int16u Ordering)
{
    //Source: http://developer.apple.com/library/mac/#documentation/MusicAudio/Reference/CACoreAudioReference/CoreAudioTypes/CompositePage.html
    // L - left
    // R - right
    // C - center
    // Ls - left surround
    // Rs - right surround
    // Cs - center surround
    // Rls - rear left surround
    // Rrs - rear right surround
    // Lw - left wide
    // Rw - right wide
    // Lsd - left surround direct
    // Rsd - right surround direct
    // Lc - left center
    // Rc - right center
    // Ts - top surround
    // Vhl - vertical height left
    // Vhc - vertical height center
    // Vhr - vertical height right
    // Lt - left matrix total. for matrix encoded stereo.
    // Rt - right matrix total. for matrix encoded stereo.
    switch(Ordering)
    {
        case 100 : return "C";
        case 101 : return "L R";
        case 102 : return "L R"; //With headphones
        case 103 : return "Lt Rt"; //L R with matrix
        case 104 : return "M S";
        case 105 : return "X Y";
        case 106 : return "L R";
        case 107 : return "W X Y Z";
        case 108 : return "L R Ls Rs";
        case 109 : return "L R Lrs Rrs C";
        case 110 : return "L R Lrs Rrs C Cs";
        case 111 : return "L R Lrs Rrs C Cs Lw Rw";
        case 112 : return "L R Lrs Rrs Vhl Vhr Tbl Tbr";
        case 113 : return "L R C";
        case 114 : return "C L R";
        case 115 : return "L R C Cs";
        case 116 : return "C L R Cs";
        case 117 : return "L R C Ls Rs";
        case 118 : return "L R Ls Rs C";
        case 119 : return "L C R Ls Rs";
        case 120 : return "C L R Ls Rs";
        case 121 : return "L R C LFE Ls Rs";
        case 122 : return "L R Ls Rs C LFE";
        case 123 : return "L C R Ls Rs LFE";
        case 124 : return "C L R Ls Rs LFE";
        case 125 : return "L R C LFE Ls Rs Cs";
        case 126 : return "L R C LFE Ls Rs Lc Rc";
        case 127 : return "C Lc Rc L R Ls Rs LFE";
        case 128 : return "L R C LFE Ls Rs Lrs Rrs";
        case 129 : return "L R Ls Rs C LFE Lc Rc";
        case 130 : return "L R C LFE Ls Rs Lt Rt";
        case 131 : return "L R Cs";
        case 132 : return "L R Ls Rs";
        case 133 : return "L R LFE";
        case 134 : return "L R LFE Cs";
        case 135 : return "L R LFE Ls Rs";
        case 136 : return "L R C LFE";
        case 137 : return "L R C LFE Cs";
        case 138 : return "L R Ls Rs LFE";
        case 139 : return "L R Ls Rs C Cs";
        case 140 : return "L R Ls Rs C Lrs Rrs";
        case 141 : return "C L R Ls Rs Cs ";
        case 142 : return "C L R Ls Rs Cs LFE";
        case 143 : return "C L R Ls Rs Lrs Rrs";
        case 144 : return "C L R Ls Rs Lrs Rrs Cs";
        case 145 : return "L R C Vhc Lsd Rsd Ls Rs Vhl Vhr Lw Rw Csd Cs LFE1 LFE2";
        case 146 : return "L R C Vhc Lsd Rsd Ls Rs Vhl Vhr Lw Rw Csd Cs LFE1 LFE2 Lc Rc HI VI Haptic";
        case 147 : return "";
        default  : return "";
    }
}

//---------------------------------------------------------------------------
const char* File_Mpeg4_sv3d_ProjectionType_Values[] =
{
    "Rectangular",
    "Equirectangular",
    "Cubemap",
    "Mesh",
};
const auto File_Mpeg4_sv3d_ProjectionType_Values_Size = sizeof(File_Mpeg4_sv3d_ProjectionType_Values) / sizeof(*File_Mpeg4_sv3d_ProjectionType_Values);
std::string File_Mpeg4_sv3d_ProjectionType(int8u Value)
{
    if (Value >= File_Mpeg4_sv3d_ProjectionType_Values_Size) {
        return std::to_string(Value);
    }
    return File_Mpeg4_sv3d_ProjectionType_Values[Value];
}

} //NameSpace

//---------------------------------------------------------------------------
#endif //...
//---------------------------------------------------------------------------

//***************************************************************************
//
//***************************************************************************

//---------------------------------------------------------------------------
#ifdef MEDIAINFO_MPEG4_YES
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Mpeg4.h"
#include "MediaInfo/File__MultipleParsing.h"
#include "MediaInfo/Video/File_DolbyVisionMetadata.h"
#include "MediaInfo/Image/File_GainMap.h"
#if defined(MEDIAINFO_DVDIF_YES)
    #include "MediaInfo/Multiple/File_DvDif.h"
#endif
#if defined(MEDIAINFO_MXF_YES)
    #include "MediaInfo/Multiple/File_Mxf.h"
#endif
#if defined(MEDIAINFO_AIC_YES)
    #include "MediaInfo/Video/File_Aic.h"
#endif
#if defined(MEDIAINFO_APV_YES)
    #include "MediaInfo/Video/File_Apv.h"
#endif
#if defined(MEDIAINFO_AV1_YES)
    #include "MediaInfo/Video/File_Av1.h"
#endif
#if defined(MEDIAINFO_AV2_YES)
    #include "MediaInfo/Video/File_Av2.h"
#endif
#if defined(MEDIAINFO_AVC_YES)
    #include "MediaInfo/Video/File_Avc.h"
#endif
#if defined(MEDIAINFO_AVS3V_YES)
    #include "MediaInfo/Video/File_Avs3V.h"
#endif
#if defined(MEDIAINFO_CINEFORM_YES)
    #include "MediaInfo/Video/File_CineForm.h"
#endif
#if defined(MEDIAINFO_DIRAC_YES)
    #include "MediaInfo/Video/File_Dirac.h"
#endif
#if defined(MEDIAINFO_FFV1_YES)
    #include "MediaInfo/Video/File_Ffv1.h"
#endif
#if defined(MEDIAINFO_H263_YES)
    #include "MediaInfo/Video/File_H263.h"
#endif
#if defined(MEDIAINFO_HEVC_YES)
    #include "MediaInfo/Video/File_Hevc.h"
#endif
#if defined(MEDIAINFO_VVC_YES)
    #include "MediaInfo/Video/File_Vvc.h"
#endif
#if defined(MEDIAINFO_MPEGV_YES)
    #include "MediaInfo/Video/File_Mpegv.h"
#endif
#if defined(MEDIAINFO_PNG_YES)
    #include "MediaInfo/Image/File_Png.h"
#endif
#if defined(MEDIAINFO_PRORES_YES)
    #include "MediaInfo/Video/File_ProRes.h"
#endif
#if defined(MEDIAINFO_T35_YES)
    #include "MediaInfo/Multiple/File_T35.h"
#endif
#if defined(MEDIAINFO_VC1_YES)
    #include "MediaInfo/Video/File_Vc1.h"
#endif
#if defined(MEDIAINFO_VC3_YES)
    #include "MediaInfo/Video/File_Vc3.h"
#endif
#if defined(MEDIAINFO_VP9_YES)
    #include "MediaInfo/Video/File_Vp9.h"
#endif
#if defined(MEDIAINFO_AAC_YES)
    #include "MediaInfo/Audio/File_Aac.h"
#endif
#if defined(MEDIAINFO_AC3_YES)
    #include "MediaInfo/Audio/File_Ac3.h"
#endif
#if defined(MEDIAINFO_AC4_YES)
    #include "MediaInfo/Audio/File_Ac4.h"
#endif
#if defined(MEDIAINFO_SMPTEST0337_YES)
    #include "MediaInfo/Audio/File_ChannelGrouping.h"
#endif
#if defined(MEDIAINFO_SMPTEST0337_YES)
    #include "MediaInfo/Audio/File_ChannelSplitting.h"
#endif
#if defined(MEDIAINFO_AMR_YES)
    #include "MediaInfo/Audio/File_Amr.h"
#endif
#if defined(MEDIAINFO_ADPCM_YES)
    #include "MediaInfo/Audio/File_Adpcm.h"
#endif
#if defined(MEDIAINFO_DTS_YES)
    #include "MediaInfo/Audio/File_Dts.h"
#endif
#if defined(MEDIAINFO_FLAC_YES)
    #include "MediaInfo/Audio/File_Flac.h"
#endif
#if defined(MEDIAINFO_IAMF_YES)
    #include "MediaInfo/Audio/File_Iamf.h"
#endif
#if defined(MEDIAINFO_MPEGA_YES)
    #include "MediaInfo/Audio/File_Mpega.h"
#endif
#if defined(MEDIAINFO_MPEGH3DA_YES)
    #include "MediaInfo/Audio/File_Mpegh3da.h"
#endif
#if defined(MEDIAINFO_OPUS_YES)
    #include "MediaInfo/Audio/File_Opus.h"
#endif
#if defined(MEDIAINFO_PCM_YES)
    #include "MediaInfo/Audio/File_Pcm.h"
#endif
#if defined(MEDIAINFO_SMPTEST0337_YES)
    #include "MediaInfo/Audio/File_SmpteSt0337.h"
#endif
#if defined(MEDIAINFO_CDP_YES)
    #include "MediaInfo/Text/File_Cdp.h"
#endif
#if defined(MEDIAINFO_EIA608_YES)
    #include "MediaInfo/Text/File_Eia608.h"
#endif
#if defined(MEDIAINFO_EXIF_YES)
    #include "MediaInfo/Tag/File_Exif.h"
#endif
#if defined(MEDIAINFO_ICC_YES)
    #include "MediaInfo/Tag/File_Icc.h"
#endif
#if defined(MEDIAINFO_SPHERICALVIDEO_YES)
    #include "MediaInfo/Tag/File_SphericalVideo.h"
#endif
#if defined(MEDIAINFO_PROPERTYLIST_YES)
    #include "MediaInfo/Tag/File_PropertyList.h"
#endif
#if defined(MEDIAINFO_TIMEDTEXT_YES)
    #include "MediaInfo/Text/File_TimedText.h"
#endif
#if defined(MEDIAINFO_TTML_YES)
    #include "MediaInfo/Text/File_Ttml.h"
#endif
#if defined(MEDIAINFO_XMP_YES)
    #include "MediaInfo/Tag/File_Xmp.h"
#endif
#if defined(MEDIAINFO_JPEG_YES)
    #include "MediaInfo/Image/File_Jpeg.h"
#endif
#if defined(MEDIAINFO_JPEGXL_YES)
    #include "MediaInfo/Image/File_JpegXL.h"
#endif
#if defined(MEDIAINFO_DTSUHD_YES)
    #include "MediaInfo/Audio/File_DtsUhd.h"
#endif
#if defined(MEDIAINFO_C2PA_YES)
    #include "MediaInfo/Tag/File_C2pa.h"
#endif
#include "MediaInfo/Multiple/File_Mpeg4_TimeCode.h"
#include "ZenLib/FileName.h"
#include "ThirdParty/base64/base64.h"
#include "ThirdParty/tfsxml/tfsxml.h"
#define FMT_UNICODE 0
#include "ThirdParty/fmt/format.h"
#if defined(MEDIAINFO_BROTLI_YES)
    #include <brotli/decode.h>
#endif
#include <zlib.h>
#include <algorithm>
#include <cmath>
#include <cfloat>

//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Mpeg4_Meta_Kind(int32u Kind)
{
    //QuickTime 2014-02-11, Table 3-5, Well-known data types
    switch (Kind)
    {
        case 0x00 : return "Binary";
        case 0x01 : return "UTF8";
        case 0x02 : return "UTF16";
        case 0x03 : return "Mac String";
        case 0x0E : return "Jpeg";
        case 0x15 : return "Signed Integer"; //the size of the integer is derived from the container size
        case 0x16 : return "Unsigned Integer"; //the size of the integer is derived from the container size
        case 0x17 : return "Float 32";
        case 0x18 : return "Float 64";
        default   : return "";
    }
}

//---------------------------------------------------------------------------
static const char* Mpeg4_TypeModifierName(int32u TypeModifierName)
{
    switch (TypeModifierName)
    {
        case 0x01 : return "Matrix";
        case 0x02 : return "Clip";
        case 0x03 : return "Volume";
        case 0x04 : return "Audio balance";
        case 0x05 : return "Graphic mode";
        case 0x06 : return "Matrix object";
        case 0x07 : return "Graphics mode object";
        case 0x76696465 : return "Image type";
        default   : return "";
    }
}

//---------------------------------------------------------------------------
static const char* Mpeg4_sample_depends_on[]=
{
    "",
    "this sample does depend on others (not an I picture)",
    "this sample does not depend on others (I picture)",
    "reserved",
};

//---------------------------------------------------------------------------
static const char* Mpeg4_sample_is_depended_on[]=
{
    "",
    "other samples depend on this one (not disposable)",
    "no other sample depends on this one (disposable)",
    "reserved",
};

//---------------------------------------------------------------------------
static const char* Mpeg4_sample_has_redundancy[]=
{
    "",
    "there is redundant coding in this sample",
    "there is no redundant coding in this sample",
    "reserved",
};
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
static Ztring Mpeg4_Vendor(int32u Vendor)
{
    switch (Vendor)
    {
        case 0x46464D50 : return __T("FFMpeg");
        case 0x4D4F544F : return __T("Motorola");
        case 0x50484C50 : return __T("Philips");
        case 0x6170706C : return __T("Apple");
        case 0x6E6F6B69 : return __T("Nokia");
        case 0x6D6F746F : return __T("Motorola");
        default         : return Ztring().From_CC4(Vendor);
    }
}

//---------------------------------------------------------------------------
// Auro-Cx channel IDs 0..15 (from auro3d-decode / Auro channel mask)
static const char* Mpeg4_AuroCx_ChannelLayout_List[16] =
{
    "L", "R", "C", "LFE", "Ls", "Rs", "Cb", "Lb",
    "Rb", "Tfl", "Tfr", "Tfc", "Tc", "Tbl", "Tbr", "Tbc",
};

static const char* Mpeg4_AuroCx_LayoutName(int16u Layout)
{
    switch (Layout)
    {
        case 0x01BF : return "7.1";
        case 0x663F : return "5.1+4H (9.1)";
        case 0x67BF : return "7.1+4H (11.1)";
        case 0x7FBF : return "7.1+5H+T (13.1)";
        default     : return NULL;
    }
}

static std::string Mpeg4_AuroCx_ChannelLayout(int16u Layout)
{
    std::string Text;
    for (int8u i=0; i<16; i++)
        if (Layout&(1<<i))
        {
            if (!Text.empty())
                Text+=' ';
            Text+=Mpeg4_AuroCx_ChannelLayout_List[i];
        }
    return Text;
}

static std::string Mpeg4_AuroCx_ChannelPositions(int16u Layout)
{
    std::string Text;
    if (Layout&0x0007)
    {
        Text+="Front:";
        if (Layout&0x0001) Text+=" L";
        if (Layout&0x0004) Text+=" C";
        if (Layout&0x0002) Text+=" R";
    }
    if (Layout&0x0030)
    {
        if (!Text.empty()) Text+=", ";
        Text+="Side:";
        if (Layout&0x0010) Text+=" L";
        if (Layout&0x0020) Text+=" R";
    }
    if (Layout&0x01C0)
    {
        if (!Text.empty()) Text+=", ";
        Text+="Back:";
        if (Layout&0x0080) Text+=" L";
        if (Layout&0x0040) Text+=" C";
        if (Layout&0x0100) Text+=" R";
    }
    if (Layout&0x0E00)
    {
        if (!Text.empty()) Text+=", ";
        Text+="High:";
        if (Layout&0x0200) Text+=" L";
        if (Layout&0x0800) Text+=" C";
        if (Layout&0x0400) Text+=" R";
    }
    if (Layout&0x1000)
    {
        if (!Text.empty()) Text+=", ";
        Text+="TopCtrSrrd";
    }
    if (Layout&0xE000)
    {
        if (!Text.empty()) Text+=", ";
        Text+="HiRear:";
        if (Layout&0x2000) Text+=" L";
        if (Layout&0x8000) Text+=" C";
        if (Layout&0x4000) Text+=" R";
    }
    if (Layout&0x0008)
    {
        if (!Text.empty()) Text+=", ";
        Text+="LFE";
    }
    return Text;
}

static std::string Mpeg4_AuroCx_ChannelPositions2(int16u Layout)
{
    int8u Front=0, Side=0, Back=0, LFE=0, Height=0;
    if (Layout&0x0001) Front++;
    if (Layout&0x0002) Front++;
    if (Layout&0x0004) Front++;
    if (Layout&0x0010) Side++;
    if (Layout&0x0020) Side++;
    if (Layout&0x0040) Back++;
    if (Layout&0x0080) Back++;
    if (Layout&0x0100) Back++;
    if (Layout&0x0008) LFE++;
    if (Layout&0x0200) Height++;
    if (Layout&0x0400) Height++;
    if (Layout&0x0800) Height++;
    if (Layout&0x1000) Height++;
    if (Layout&0x2000) Height++;
    if (Layout&0x4000) Height++;
    if (Layout&0x8000) Height++;

    Ztring Text;
    Text+=Ztring::ToZtring(Front);
    Text+=__T('/')+Ztring::ToZtring(Side);
    Text+=__T('/')+Ztring::ToZtring(Back);
    if (LFE || Height)
        Text+=__T('.')+Ztring::ToZtring(LFE);
    if (Height)
        Text+=__T('.')+Ztring::ToZtring(Height);
    return Text.To_UTF8();
}

//---------------------------------------------------------------------------
static bool Mpeg4_chan_Label(int64u ChannelLabels, int8u ChannelLabel)
{
    return ((ChannelLabels>>ChannelLabel)&1)!=0;
}

// Sets of left, center and right channel labels (0 for none)
static void Mpeg4_chan_ChannelDescription_Group (std::string& Text, int64u ChannelLabels, const char* Name, const int8u (*Sets)[3], size_t Sets_Size)
{
    std::string Letters;
    for (size_t i=0; i<Sets_Size; i++)
        for (size_t j=0; j<3; j++)
            if (Sets[i][j] && Mpeg4_chan_Label(ChannelLabels, Sets[i][j]))
            {
                Letters+=' ';
                Letters+="LCR"[j];
            }
    if (Letters.empty())
        return;
    if (!Text.empty())
        Text+=", ";
    Text+=Name;
    Text+=':';
    Text+=Letters;
}

static std::string Mpeg4_chan_ChannelDescription (int64u ChannelLabels)
{
    //The labels 1 to 18 are the speaker positions of WAVEFORMATEXTENSIBLE, in the same order (as in the channel bitmap)
    static const int8u Side[][3]={{10, 0, 11}, {55, 0, 56}}; //Side left and right, side surround
    static const int8u Wide[][3]={{35, 0, 36}}; //Lw Rw
    static const int8u Back[][3]={{5, 9, 6}, {33, 0, 34}}; //Back left, center and right, rear surround
    static const int8u High[][3]={{13, 14, 15}, {46, 47, 48}}; //Vhl Vhc Vhr, top front
    static const int8u HiSide[][3]={{49, 0, 51}, {60, 0, 61}}; //Top middle, top surround
    static const int8u HiRear[][3]={{16, 17, 18}, {52, 53, 54}}; //Top back, top rear
    static const int8u LowFront[][3]={{57, 59, 58}}; //Bottom

    std::string Text;
    if (Mpeg4_chan_Label(ChannelLabels, 1) || Mpeg4_chan_Label(ChannelLabels, 2) || Mpeg4_chan_Label(ChannelLabels, 3) || Mpeg4_chan_Label(ChannelLabels, 7) || Mpeg4_chan_Label(ChannelLabels, 8))
    {
        Text+="Front:";
        if (Mpeg4_chan_Label(ChannelLabels, 1))
            Text+=" L";
        if (Mpeg4_chan_Label(ChannelLabels, 7))
            Text+=" Lc";
        if (Mpeg4_chan_Label(ChannelLabels, 3))
            Text+=" C";
        if (Mpeg4_chan_Label(ChannelLabels, 8))
            Text+=" Rc";
        if (Mpeg4_chan_Label(ChannelLabels, 2))
            Text+=" R";
    }
    Mpeg4_chan_ChannelDescription_Group(Text, ChannelLabels, "Side", Side, sizeof(Side)/sizeof(*Side));
    Mpeg4_chan_ChannelDescription_Group(Text, ChannelLabels, "Wide", Wide, sizeof(Wide)/sizeof(*Wide));
    Mpeg4_chan_ChannelDescription_Group(Text, ChannelLabels, "Back", Back, sizeof(Back)/sizeof(*Back));
    Mpeg4_chan_ChannelDescription_Group(Text, ChannelLabels, "High", High, sizeof(High)/sizeof(*High));
    if (Mpeg4_chan_Label(ChannelLabels, 12) || Mpeg4_chan_Label(ChannelLabels, 50)) //Ts, top center middle
    {
        if (!Text.empty())
            Text+=", ";
        Text+="TopCtrSrrd";
    }
    Mpeg4_chan_ChannelDescription_Group(Text, ChannelLabels, "HiSide", HiSide, sizeof(HiSide)/sizeof(*HiSide));
    Mpeg4_chan_ChannelDescription_Group(Text, ChannelLabels, "HiRear", HiRear, sizeof(HiRear)/sizeof(*HiRear));
    Mpeg4_chan_ChannelDescription_Group(Text, ChannelLabels, "LowFront", LowFront, sizeof(LowFront)/sizeof(*LowFront));
    if (Mpeg4_chan_Label(ChannelLabels, 4))
    {
        if (!Text.empty())
            Text+=", ";
        Text+="LFE";
    }
    if (Mpeg4_chan_Label(ChannelLabels, 37))
    {
        if (!Text.empty())
            Text+=", ";
        Text+="LFE2";
    }
    if (Mpeg4_chan_Label(ChannelLabels, 62))
    {
        if (!Text.empty())
            Text+=", ";
        Text+="LFE3";
    }
    if (Mpeg4_chan_Label(ChannelLabels, 38) || Mpeg4_chan_Label(ChannelLabels, 39))
    {
        if (!Text.empty())
            Text+=", ";
        Text+="Front:";
        if (Mpeg4_chan_Label(ChannelLabels, 38))
            Text+=" L";
        if (Mpeg4_chan_Label(ChannelLabels, 39))
            Text+=" R";
        Text+=" (Matrix)";
    }

    return Text;
}

//---------------------------------------------------------------------------
static string Mpeg4_chan_ChannelDescription_Layout (int32u ChannelLabel)
{
    switch(ChannelLabel)
    {
        case   0 : return "";
        case   1 : return "L";
        case   2 : return "R";
        case   3 : return "C";
        case   4 : return "LFE";
        case   5 : return "Lb";
        case   6 : return "Rb";
        case   7 : return "Lc";
        case   8 : return "Rc";
        case   9 : return "Cs";
        case  10 : return "Ls";
        case  11 : return "Rs";
        case  12 : return "Ts";
        case  13 : return "Vhl";
        case  14 : return "Vhc";
        case  15 : return "Vhr";
        case  16 : return "Tbl";
        case  17 : return "Tbc";
        case  18 : return "Tbr";
        case  33 : return "Lrs";
        case  34 : return "Rrs";
        case  35 : return "Lw";
        case  36 : return "Rw";
        case  37 : return "LFE2";
        case  38 : return "Lt";
        case  39 : return "Rt";
        case  40 : return "HearingImpaired";
        case  41 : return "Narration";
        case  42 : return "M";
        case  43 : return "DialogCentricMix";
        case  44 : return "Csd";
        case  45 : return "Haptic";
        case  46 : return "Tfl";
        case  47 : return "Tfc";
        case  48 : return "Tfr";
        case  49 : return "Tsl";
        case  50 : return "Tc";
        case  51 : return "Tsr";
        case  52 : return "Tbl";
        case  53 : return "Tbc";
        case  54 : return "Tbr";
        case  55 : return "Lss";
        case  56 : return "Rss";
        case  57 : return "Bfl";
        case  58 : return "Bfr";
        case  59 : return "Bfc";
        case  60 : return "Lvs";
        case  61 : return "Rvs";
        case  62 : return "LFE3";
        case  63 : return "Lb";
        case  64 : return "Rb";
        case  65 : return "Lscr";
        case  66 : return "Rscr";
        case 200 : return "W";
        case 201 : return "X";
        case 202 : return "Y";
        case 203 : return "Z";
        case 204 : return "M";
        case 205 : return "S";
        case 206 : return "X";
        case 207 : return "Y";
        case 301 : return "HeadphonesLeft";
        case 302 : return "HeadphonesRight";
        case 304 : return "ClickTrack";
        case 305 : return "ForeignLanguage";
        case 400 : return "Discrete";
        default  : 
                    if ((ChannelLabel>>16)==1) //0x10000 to 0x1FFFF, numbered Discrete
                        return "Discrete-"+Ztring::ToZtring(ChannelLabel&0xFFFF).To_UTF8();
                    return Ztring::ToZtring(ChannelLabel).To_UTF8();
    }
}

//---------------------------------------------------------------------------
static std::string Mpeg4_chan_ChannelBitmap (int32u ChannelBitmap)
{
    return Mpeg4_chan_ChannelDescription(((int64u)(ChannelBitmap&0x3FFFF))<<1); //Bit n is the channel label n+1
}

//---------------------------------------------------------------------------
extern string Aac_ChannelLayout_GetString(int8u ChannelLayout, bool IsMpegh3da=false, bool IsTip=false);
extern string Aac_OutputChannelPosition_GetString(int8u OutputChannelPosition);
#if defined(MEDIAINFO_AV2_YES)
    extern const char* Av2_seq_profile_idc(int8u seq_profile_idc);
    extern const char* Av2_seq_level_idx(int8u seq_level_idx);
#endif //defined(MEDIAINFO_AV2_YES)

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Mpeg4_jp2h_METH(int8u METH)
{
    switch (METH)
    {
        case 0x01 : return "Enumerated colourspace";
        case 0x02 : return "Restricted ICC profile";
        default   : return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
static const char* Mpeg4_jp2h_EnumCS(int32u EnumCS)
{
    switch (EnumCS)
    {
        case 0x10 : return "RGB"; //sRGB
        case 0x11 : return "Y";
        case 0x12 : return "YUV"; //sYUV
        default   : return "";
    }
}

//---------------------------------------------------------------------------
const char* Mpegv_colour_primaries(int8u colour_primaries);
const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
const char* Mpegv_matrix_coefficients_ColorSpace(int8u matrix_coefficients);

//---------------------------------------------------------------------------
// DTS
#if defined(MEDIAINFO_DTS_YES)
    extern const char*  DTS_ChannelPositions[16];
    extern const char*  DTS_ChannelPositions2[16];
    extern std::string DTS_HD_SpeakerActivityMask (int16u SpeakerActivityMask, bool AddCs=false, bool AddLrsRrs=false);
    extern std::string DTS_HD_SpeakerActivityMask2 (int16u SpeakerActivityMask, bool AddCs=false, bool AddLrsRrs=false);
#endif //defined(MEDIAINFO_DTS_YES)

//---------------------------------------------------------------------------
int8u File_Mpeg4_PcmSampleSizeFromCodecID(int32u CodecID)
{
    switch (CodecID)
    {
        case 0x72617720:
            return 8;
        case 0x00000000:
        case 0x4E4F4E45:
        case 0x74776F73:
        case 0x736F7774:
            return 16;
        case 0x696E3234:
            return 24;
        case 0x666C3332:
        case 0x696E3332:
            return 32;
        case 0x666C3634:
        case 0x696E3634:
            return 64;
        default:
            return 0;
    }
}

//---------------------------------------------------------------------------
extern const char* AC3_Mode[];
extern const char* AC3_Mode_String[];

//---------------------------------------------------------------------------
const char* File_Mpeg4_st3d_Layout_Values[] =
{
    "Top-Bottom (left eye first)",
    "Side by Side (left eye first)",
    "Stereo-Custom",
    "Side by Side (right eye first)",
};
const auto File_Mpeg4_st3d_Layout_Values_Size = sizeof(File_Mpeg4_st3d_Layout_Values) / sizeof(*File_Mpeg4_st3d_Layout_Values);
std::string File_Mpeg4_st3d_Layout(int8u Value)
{
    if (!Value) {
        return {};
    }
    if (Value > File_Mpeg4_st3d_Layout_Values_Size) {
        return std::to_string(Value);
    }
    return File_Mpeg4_st3d_Layout_Values[Value - 1];
}

//---------------------------------------------------------------------------
const char* File_Mpeg4_sv3d_Mesh_index_type_Values[] =
{
    "Triangles",
    "Triangle Strip",
    "Triangle Fan",
};
const auto File_Mpeg4_sv3d_Mesh_index_type_Values_Size = sizeof(File_Mpeg4_sv3d_Mesh_index_type_Values) / sizeof(*File_Mpeg4_sv3d_Mesh_index_type_Values);
std::string File_Mpeg4_sv3d_Mesh_index_type(int8u Value)
{
    if (Value >= File_Mpeg4_sv3d_Mesh_index_type_Values_Size) {
        return std::to_string(Value);
    }
    return File_Mpeg4_sv3d_Mesh_index_type_Values[Value];
}

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
namespace Elements
{
    const int64u bloc=0x626C6F63;
    const int64u brob=0x62726F62;
    const int64u cdat=0x63646174;
    const int64u cdt2=0x63647432;
    const int64u Exif=0x45786966;
    const int64u free=0x66726565;
    const int64u ftyp=0x66747970;
    const int64u ftyp_qt=0x71742020;
    const int64u ftyp_cmfc=0x636D6663;
    const int64u ftyp_cmff=0x636D6666;
    const int64u ftyp_cmfl=0x636D666C;
    const int64u ftyp_cmfs=0x636D6673;
    const int64u ftyp_dash=0x64617368;
    const int64u ftyp_mif3=0x6D696633;
    const int64u ftyp_caqv=0x63617176;
    const int64u hrgm=0x6872676D;
    const int64u idat=0x69646174;
    const int64u idsc=0x69647363;
    const int64u jbrd=0x6A627264;
    const int64u jp2c=0x6A703263;
    const int64u jhgm=0x6A68676D;
    const int64u jp2h=0x6A703268;
    const int64u jp2h_colr=0x636F6C72;
    const int64u jp2h_ihdr=0x69686472;
    const int64u jp2h_ricc=0x72696363;
    const int64u JXL_=0x4A584C20;
    const int64u jxlc=0x6A786C63;
    const int64u jxll=0x6A786C6C;
    const int64u jxlp=0x6A786C70;
    const int64u mdat=0x6D646174;
    const int64u meta=0x6D657461;
    const int64u meta_grpl=0x6772706C;
    const int64u meta_hdlr=0x68646C72;
    const int64u meta_idat=0x69646174;
    const int64u meta_iinf=0x69696E66;
    const int64u meta_iinf_infe=0x696E6665;
    const int64u meta_iloc=0x696C6F63;
    const int64u meta_iprp=0x69707270;
    const int64u meta_iprp_ipco=0x6970636F;
    const int64u meta_iprp_ipco_av1C=0x61763143;
    const int64u meta_iprp_ipco_av2C=0x61763243;
    const int64u meta_iprp_ipco_auxC=0x61757843;
    const int64u meta_iprp_ipco_avcC=0x61766343;
    const int64u meta_iprp_ipco_clap=0x636C6170;
    const int64u meta_iprp_ipco_clli=0x636C6C69;
    const int64u meta_iprp_ipco_colr=0x636F6C72;
    const int64u meta_iprp_ipco_hvcC=0x68766343;
    const int64u meta_iprp_ipco_imir=0x696D6972;
    const int64u meta_iprp_ipco_irot=0x69726F74;
    const int64u meta_iprp_ipco_ispe=0x69737065;
    const int64u meta_iprp_ipco_lsel=0x6C73656C;
    const int64u meta_iprp_ipco_vvcC=0x76766343;
    const int64u meta_iprp_ipco_mdcv=0x6D646376;
    const int64u meta_iprp_ipco_pasp=0x70617370;
    const int64u meta_iprp_ipco_pixi=0x70697869;
    const int64u meta_iprp_ipco_rloc=0x726C6F63;
    const int64u meta_iprp_ipma=0x69706D61;
    const int64u meta_iref=0x69726566;
    const int64u meta_pitm=0x7069746D;
    const int64u meta_xml=0x786D6C20;
    const int64u mfra=0x6D667261;
    const int64u mfra_mfro=0x6D66726F;
    const int64u mfra_tfra=0x74667261;
    const int64u mini=0x6D696E69;
    const int64u moof=0x6D6F6F66;
    const int64u moof_mfhd=0x6D666864;
    const int64u moof_traf=0x74726166;
    const int64u moof_traf_csgp=0x63736770;
    const int64u moof_traf_sbgp=0x73626770;
    const int64u moof_traf_sgpd=0x73677064;
    const int64u moof_traf_sdtp=0x73647470;
    const int64u moof_traf_subs=0x73756273;
    const int64u moof_traf_tfdt=0x74666474;
    const int64u moof_traf_tfhd=0x74666864;
    const int64u moof_traf_trun=0x7472756E;
    const int64u moov=0x6D6F6F76;
    const int64u moov_ainf=0x61696E66;
    const int64u moov_cmov=0x636D6F76;
    const int64u moov_cmov_cmvd=0x636D7664;
    const int64u moov_cmov_dcom=0x64636F6D;
    const int64u moov_cmov_dcom_zlib=0x7A6C6962;
    const int64u moov_ctab=0x63746162;
    const int64u moov_iods=0x696F6473;
    const int64u moov_meta=0x6D657461;
    const int64u moov_meta______=0x2D2D2D2D;
    const int64u moov_meta___day=0xA9646179;
    const int64u moov_meta__disk=0x6469736B;
    const int64u moov_meta__trkn=0x74726B6E;
    const int64u moov_meta__covr=0x636F7672;
    const int64u moov_meta__gnre=0x676E7265;
    const int64u moov_meta_bxml=0x62786D6C;
    const int64u moov_meta_hdlr=0x68646C72;
    const int64u moov_meta_hdlr_mdir=0x6D646972;
    const int64u moov_meta_hdlr_mdta=0x6D647461;
    const int64u moov_meta_hdlr_mp7b=0x6D703762;
    const int64u moov_meta_hdlr_mp7t=0x6D703774;
    const int64u moov_meta_hdlr_nrtm=0x6E72746D;
    const int64u moov_meta_keys=0x6B657973;
    const int64u moov_meta_keys_mdta=0x6D647461;
    const int64u moov_meta_ilst=0x696C7374;
    const int64u moov_meta_ilst_xxxx_data=0x64617461;
    const int64u moov_meta_ilst_xxxx_mean=0x6D65616E;
    const int64u moov_meta_ilst_xxxx_name=0x6E616D65;
    const int64u moov_meta_xml=0x786D6C20;
    const int64u moov_mvex=0x6D766578;
    const int64u moov_mvex_mehd=0x6D656864;
    const int64u moov_mvex_trex=0x74726578;
    const int64u moov_mvhd=0x6D766864;
    const int64u moov_trak=0x7472616B;
    const int64u moov_trak_edts=0x65647473;
    const int64u moov_trak_edts_elst=0x656C7374;
    const int64u moov_trak_load=0x6C6F6164;
    const int64u moov_trak_mdia=0x6D646961;
    const int64u moov_trak_mdia_elng=0x656C6E67;
    const int64u moov_trak_mdia_hdlr=0x68646C72;
    const int64u moov_trak_mdia_hdlr_alis=0x616C6973;
    const int64u moov_trak_mdia_hdlr_clcp=0x636C6370;
    const int64u moov_trak_mdia_hdlr_data=0x64617461;
    const int64u moov_trak_mdia_hdlr_hint=0x68696E74;
    const int64u moov_trak_mdia_hdlr_MPEG=0x4D504547;
    const int64u moov_trak_mdia_hdlr_ocsm=0x6F63736D;
    const int64u moov_trak_mdia_hdlr_odsm=0x6F64736D;
    const int64u moov_trak_mdia_hdlr_sbtl=0x7362746C;
    const int64u moov_trak_mdia_hdlr_sdsm=0x7364736D;
    const int64u moov_trak_mdia_hdlr_soun=0x736F756E;
    const int64u moov_trak_mdia_hdlr_subt=0x73756274;
    const int64u moov_trak_mdia_hdlr_subp=0x73756270;
    const int64u moov_trak_mdia_hdlr_text=0x74657874;
    const int64u moov_trak_mdia_hdlr_twen=0x7477656E;
    const int64u moov_trak_mdia_hdlr_tmcd=0x746D6364;
    const int64u moov_trak_mdia_hdlr_vide=0x76696465;
    const int64u moov_trak_mdia_imap=0x696D6170;
    const int64u moov_trak_mdia_imap_sean=0x7365616E;
    const int64u moov_trak_mdia_imap_sean___in=0x0000696E;
    const int64u moov_trak_mdia_imap_sean___in___ty=0x00007479;
    const int64u moov_trak_mdia_imap_sean___in_dtst=0x64747374;
    const int64u moov_trak_mdia_imap_sean___in_obid=0x6F626964;
    const int64u moov_trak_mdia_mdhd=0x6D646864;
    const int64u moov_trak_mdia_minf=0x6D696E66;
    const int64u moov_trak_mdia_minf_code=0x636F6465;
    const int64u moov_trak_mdia_minf_code_sean=0x7365616E;
    const int64u moov_trak_mdia_minf_code_sean_RU_A=0x52552A41;
    const int64u moov_trak_mdia_minf_dinf=0x64696E66;
    const int64u moov_trak_mdia_minf_dinf_url_=0x75726C20;
    const int64u moov_trak_mdia_minf_dinf_urn_=0x75726E20;
    const int64u moov_trak_mdia_minf_dinf_dref=0x64726566;
    const int64u moov_trak_mdia_minf_dinf_dref_alis=0x616C6973;
    const int64u moov_trak_mdia_minf_dinf_dref_rsrc=0x72737263;
    const int64u moov_trak_mdia_minf_gmhd=0x676D6864;
    const int64u moov_trak_mdia_minf_gmhd_gmin=0x676D696E;
    const int64u moov_trak_mdia_minf_gmhd_tmcd=0x746D6364;
    const int64u moov_trak_mdia_minf_gmhd_tmcd_tcmi=0x74636D69;
    const int64u moov_trak_mdia_minf_gmhd_tcmi=0x74636D69;
    const int64u moov_trak_mdia_minf_hint=0x68696E74;
    const int64u moov_trak_mdia_minf_hdlr=0x68646C72;
    const int64u moov_trak_mdia_minf_hmhd=0x686D6864;
    const int64u moov_trak_mdia_minf_nmhd=0x6E6D6864;
    const int64u moov_trak_mdia_minf_smhd=0x736D6864;
    const int64u moov_trak_mdia_minf_stbl=0x7374626C;
    const int64u moov_trak_mdia_minf_stbl_co64=0x636F3634;
    const int64u moov_trak_mdia_minf_stbl_cslg=0x63736C67;
    const int64u moov_trak_mdia_minf_stbl_csgp=0x63736770;
    const int64u moov_trak_mdia_minf_stbl_ctts=0x63747473;
    const int64u moov_trak_mdia_minf_stbl_sbgp=0x73626770;
    const int64u moov_trak_mdia_minf_stbl_sdtp=0x73647470;
    const int64u moov_trak_mdia_minf_stbl_sgpd=0x73677064;
    const int64u moov_trak_mdia_minf_stbl_stco=0x7374636F;
    const int64u moov_trak_mdia_minf_stbl_stdp=0x73746470;
    const int64u moov_trak_mdia_minf_stbl_stps=0x73747073;
    const int64u moov_trak_mdia_minf_stbl_stsc=0x73747363;
    const int64u moov_trak_mdia_minf_stbl_stsd=0x73747364;
    const int64u moov_trak_mdia_minf_stbl_stsd_mebx=0x6D656278;
    const int64u moov_trak_mdia_minf_stbl_stsd_mebx_keys=0x6B657973;
    const int64u moov_trak_mdia_minf_stbl_stsd_mebx_keys_PHDR=0x50484452;
    const int64u moov_trak_mdia_minf_stbl_stsd_mebx_keys_PHDR_keyd=0x6B657964;
    const int64u moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx_keyd=0x6B657964;
    const int64u moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx_dtyp=0x64747970;
    const int64u moov_trak_mdia_minf_stbl_stsd_it35=0x69743335;
    const int64u moov_trak_mdia_minf_stbl_stsd_mett=0x6D657474;
    const int64u moov_trak_mdia_minf_stbl_stsd_mp4a=0x6D703461;
    const int64u moov_trak_mdia_minf_stbl_stsd_mp4s=0x6D703473;
    const int64u moov_trak_mdia_minf_stbl_stsd_mp4v=0x6D703476;
    const int64u moov_trak_mdia_minf_stbl_stsd_rtmd=0x72746D64;
    const int64u moov_trak_mdia_minf_stbl_stsd_stpp=0x73747070;
    const int64u moov_trak_mdia_minf_stbl_stsd_stpp_btrt=0x62747274;
    const int64u moov_trak_mdia_minf_stbl_stsd_text=0x74657874;
    const int64u moov_trak_mdia_minf_stbl_stsd_tmcd=0x746D6364;
    const int64u moov_trak_mdia_minf_stbl_stsd_tmcd_name=0x6E616D65;
    const int64u moov_trak_mdia_minf_stbl_stsd_tx3g=0x74783367;
    const int64u moov_trak_mdia_minf_stbl_stsd_tx3g_ftab=0x66746162;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_alac=0x616C6163;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_AALP=0x41414C50;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_ACLR=0x41434C52;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_amve=0x616D7665;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_APRG=0x41505247;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_apvC=0x61707643;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_ARES=0x41524553;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_AORD=0x414F5244;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_au2C=0x61753243;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_av1C=0x61763143;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_av2C=0x61763243;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_avcC=0x61766343;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_avcE=0x61766345;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_bitr=0x62697472;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_btrt=0x62747274;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_ccst=0x63637374;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_clap=0x636C6170;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_chan=0x6368616E;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_chnl=0x63686E6C;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_acxd=0x61637864;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_clli=0x636C6C69;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_colr=0x636F6C72;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_colr_clcn=0x636C636E;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclc=0x6E636C63;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclx=0x6E636C78;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_colr_prof=0x70726F66;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_colr_rICC=0x72494343;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_cuvv=0x63757676;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_d263=0x64323633;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dac3=0x64616333;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dac4=0x64616334;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_damr=0x64616D72;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dec3=0x64656333;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_ddts=0x64647473;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dfLa=0x64664C61;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dmlp=0x646D6C70;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dOps=0x644F7073;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dvc1=0x64766331;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dvcC=0x64766343;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dvvC=0x64767643;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_dvwC=0x64767743;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_esds=0x65736473;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_fiel=0x6669656C;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_gama=0x67616D61;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_glbl=0x676C626C;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_hvcC=0x68766343;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_hvcE=0x68766345;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_iacb=0x69616362;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_idfm=0x6964666D;
#if MEDIAINFO_TRACE
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_atom=0x61746F6D;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_qtat=0x71746174;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_fxat=0x66786174;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_priv=0x70726976;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_subs=0x73756273;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_cspc=0x63737063;
#endif //MEDIAINFO_TRACE
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_jp2h=0x6A703268;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_jp2h_colr=0x636F6C72;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_jp2h_ihdr=0x69686472;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_lhvC=0x6C687643;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv=0x6D646376;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_mhaC=0x6D686143;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_pasp=0x70617370;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_pcmC=0x70636D43;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_pixi=0x70697869;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_SA3D=0x53413344;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sinf=0x73696E66;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_frma=0x66726D61;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_imif=0x696D6966;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_schi=0x73636869;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_schm=0x7363686D;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_st3d=0x73743364;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d=0x73763364;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_svhd=0x73766864;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj=0x70726F6A;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_prhd=0x70726864;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_cbmp=0x63626D70;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_equi=0x65717569;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_mshp=0x6D736870;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_mshp_mesh=0x6D657368;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_udts=0x75647473;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_vexu=0x76657875;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes=0x65796573;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes_hero=0x6865726F;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes_stri=0x73747269;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_must=0x6D757374;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_vpcC=0x76706343;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_vvcC=0x76766343;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_wave=0x77617665;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_wave_acbf=0x61636266;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_wave_dec3=0x64656333;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_wave_enda=0x656E6461;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_wave_frma=0x66726D61;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_wave_samr=0x73616D72;
    const int64u moov_trak_mdia_minf_stbl_stsd_xxxx_wave_srcq=0x73726371;
    const int64u moov_trak_mdia_minf_stbl_stsh=0x73747368;
    const int64u moov_trak_mdia_minf_stbl_stss=0x73747373;
    const int64u moov_trak_mdia_minf_stbl_stsz=0x7374737A;
    const int64u moov_trak_mdia_minf_stbl_stts=0x73747473;
    const int64u moov_trak_mdia_minf_stbl_subs=0x73756273;
    const int64u moov_trak_mdia_minf_stbl_stz2=0x73747A32;
    const int64u moov_trak_mdia_minf_sthd=0x73746864;
    const int64u moov_trak_mdia_minf_vmhd=0x766D6864;
    //const int64u moov_trak_meta=0x6D657461;
    //const int64u moov_trak_meta______=0x2D2D2D2D;
    //const int64u moov_trak_meta___day=0xA9646179;
    //const int64u moov_trak_meta__disk=0x6469736B;
    //const int64u moov_trak_meta__trkn=0x74726B6E;
    //const int64u moov_trak_meta__trng=0x74726E67;
    //const int64u moov_trak_meta__covr=0x636F7672;
    //const int64u moov_trak_meta__gnre=0x676E7265;
    //const int64u moov_trak_meta_bxml=0x62786D6C;
    //const int64u moov_trak_meta_hdlr=0x68646C72;
    //const int64u moov_trak_meta_hdlr_mdir=0x6D646972;
    //const int64u moov_trak_meta_hdlr_mdta=0x6D647461;
    //const int64u moov_trak_meta_hdlr_mp7b=0x6D703762;
    //const int64u moov_trak_meta_hdlr_mp7t=0x6D703774;
    //const int64u moov_trak_meta_keys=0x6B657973;
    //const int64u moov_trak_meta_keys_mdta=0x6D647461;
    //const int64u moov_trak_meta_ilst=0x696C7374;
    //const int64u moov_trak_meta_ilst_xxxx_data=0x64617461;
    //const int64u moov_trak_meta_ilst_xxxx_mean=0x6D65616E;
    //const int64u moov_trak_meta_ilst_xxxx_name=0x6E616D65;
    //const int64u moov_trak_meta_xml=0x786D6C20;
    const int64u moov_trak_tapt=0x74617074;
    const int64u moov_trak_tapt_clef=0x636C6566;
    const int64u moov_trak_tapt_enof=0x656E6F66;
    const int64u moov_trak_tapt_prof=0x70726F66;
    const int64u moov_trak_tkhd=0x746B6864;
    const int64u moov_trak_txas=0x74786173;
    const int64u moov_trak_tref=0x74726566;
    const int64u moov_trak_tref_dpnd=0x64706E64;
    const int64u moov_trak_tref_chap=0x63686170;
    const int64u moov_trak_tref_cdsc=0x63647363;
    const int64u moov_trak_tref_clcp=0x636C6370;
    const int64u moov_trak_tref_fall=0x66616C6C;
    const int64u moov_trak_tref_folw=0x666F6C77;
    const int64u moov_trak_tref_forc=0x666F7263;
    const int64u moov_trak_tref_hint=0x68696E74;
    const int64u moov_trak_tref_ipir=0x69706972;
    const int64u moov_trak_tref_mpod=0x6D706F64;
    const int64u moov_trak_tref_rndr=0x726E6472;
    const int64u moov_trak_tref_scpt=0x73637074;
    const int64u moov_trak_tref_ssrc=0x73737263;
    const int64u moov_trak_tref_sync=0x73796E63;
    const int64u moov_trak_tref_thmb=0x74686D62;
    const int64u moov_trak_tref_tmcd=0x746D6364;
    const int64u moov_trak_tref_vdep=0x76646570;
    const int64u moov_trak_udta=0x75647461;
    const int64u moov_trak_udta_free=0x66726565;
    const int64u moov_trak_uuid=0x75756964;
    const int64u moov_udta=0x75647461;
    const int64u moov_udta_AllF=0x416C6C46;
    const int64u moov_udta_chpl=0x6368706C;
    const int64u moov_udta_clsf=0x636C7366;
    const int64u moov_udta_date=0x64617465;
    const int64u moov_udta_DcMD=0x44634D44;
    const int64u moov_udta_DcMD_Cmbo=0x436D626F;
    const int64u moov_udta_DcMD_DcME=0x44634D45;
    const int64u moov_udta_DcMD_DcME_Keyw=0x4B657977;
    const int64u moov_udta_DcMD_DcME_Mtmd=0x4D746D64;
    const int64u moov_udta_DcMD_DcME_Rate=0x52617465;
    const int64u moov_udta_FIEL=0x4649454C;
    const int64u moov_udta_free=0x66726565;
    const int64u moov_udta_FXTC=0x46585443;
    const int64u moov_udta_hinf=0x68696E66;
    const int64u moov_udta_hinv=0x68696E76;
    const int64u moov_udta_hnti=0x686E7469;
    const int64u moov_udta_hnti_rtp=0x72747020;
    const int64u moov_udta_ID32=0x49443332;
    const int64u moov_udta_kywd=0x6B797764;
    const int64u moov_udta_loci=0x6C6F6369;
    const int64u moov_udta_LOOP=0x4C4F4F50;
    const int64u moov_udta_MCPS=0x4D435053;
    const int64u moov_udta_meta=0x6D657461;
    const int64u moov_udta_meta_hdlr=0x68646C72;
    const int64u moov_udta_meta_keys=0x6B657973;
    const int64u moov_udta_meta_keys_mdta=0x6D647461;
    const int64u moov_udta_meta_ilst=0x696C7374;
    const int64u moov_udta_meta_ilst_xxxx_data=0x64617461;
    const int64u moov_udta_meta_ilst_xxxx_mean=0x6D65616E;
    const int64u moov_udta_meta_ilst_xxxx_name=0x6E616D65;
    const int64u moov_udta_meta_uuid=0x75756964;
    const int64u moov_udta_ndrm=0x6E64726D;
    const int64u moov_udta_nsav=0x6E736176;
    const int64u moov_udta_PANA=0x50414E41;
    const int64u moov_udta_ptv =0x70747620;
    const int64u moov_udta_rtng=0x72746E67;
    const int64u moov_udta_Sel0=0x53656C30;
    const int64u moov_udta_smta=0x736d7461;
    const int64u moov_udta_smta_mdln=0x6d646c6e;
    const int64u moov_udta_tags=0x74616773;
    const int64u moov_udta_tags_meta=0x6D657461;
    const int64u moov_udta_tags_tseg=0x74736567;
    const int64u moov_udta_tags_tseg_tshd=0x74736864;
    const int64u moov_udta_WLOC=0x574C4F43;
    const int64u moov_udta_thmb=0x74686D62;
    const int64u moov_udta_XMP_=0x584D505F;
    const int64u moov_udta_Xtra=0x58747261;
    const int64u moov_udta_yrrc=0x79727263;
    const int64u pdin=0x7064696E;
    const int64u PICT=0x50494354;
    const int64u pckg=0x70636B67;
    const int64u pnot=0x706E6F74;
    const int64u RDAO=0x5244414F;
    const int64u RDAS=0x52444153;
    const int64u RDVO=0x5244564F;
    const int64u RDVS=0x52445653;
    const int64u RED1=0x52454431;
    const int64u RED2=0x52454432;
    const int64u REDA=0x52454441;
    const int64u REDV=0x52454456;
    const int64u REOB=0x52454F42;
    const int64u skip=0x736B6970;
    const int64u sidx=0x73696478;
    const int64u uuid=0x75756964;
    const int64u wide=0x77696465;
    const int64u xml_=0x786D6C20;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Mpeg4_Description(int32u Description)
{
    switch (Description)
    {
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_atom : return "Classic atom structure";
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_qtat : return "QT atom structure";
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_fxat : return "Effect";
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_priv : return "Private";
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_subs : return "Substitute if main codec not available";
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_idfm_cspc : return "Native pixel format";
        default                                                     : return "";
    }
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Format
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mpeg4::Data_Parse()
{
    #if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4065) // switch statement contains 'default' but no 'case' labels
    #endif

    //mdat
    if (IsParsing_mdat)
    {
        mdat_xxxx();
        return;
    }

    //Padding
    if (!Element_Code && !Element_Size)
        return;

    //Parsing
    DATA_BEGIN
    ATOM(bloc)
    ATOM(brob)
    ATOM(cdat)
    ATOM(cdt2)
    ATOM(Exif)
    LIST_SKIP(free)
    ATOM(ftyp)
    ATOM(hrgm)
    ATOM(idat)
    ATOM(idsc)
    ATOM(jbrd)
    ATOM(jhgm)
    ATOM(jp2c)
    LIST(jp2h)
        ATOM_BEGIN
        ATOM(jp2h_colr)
        ATOM(jp2h_ihdr)
        ATOM(jp2h_ricc)
        ATOM_END
    ATOM(JXL_)
    ATOM(jxlc)
    ATOM(jxll)
    ATOM(jxlp)
    LIST(mdat)
        ATOM_DEFAULT_ALONE(mdat_xxxx)
    LIST(meta)
        ATOM_BEGIN
        LIST(meta_grpl)
            ATOM_DEFAULT_ALONE (meta_grpl_xxxx)
        ATOM(meta_hdlr)
        ATOM(meta_idat)
        LIST(meta_iinf)
            ATOM_BEGIN
            ATOM(meta_iinf_infe)
            ATOM_END
        ATOM(meta_iloc)
        LIST(meta_iprp)
            ATOM_BEGIN
            LIST_COMPLETE(meta_iprp_ipco)
                ATOM_BEGIN
                ATOM(meta_iprp_ipco_av1C)
                ATOM(meta_iprp_ipco_av2C)
                ATOM(meta_iprp_ipco_auxC)
                ATOM(meta_iprp_ipco_avcC)
                ATOM(meta_iprp_ipco_clap)
                ATOM(meta_iprp_ipco_clli)
                ATOM(meta_iprp_ipco_colr)
                ATOM(meta_iprp_ipco_hvcC)
                ATOM(meta_iprp_ipco_vvcC)
                ATOM(meta_iprp_ipco_ispe)
                ATOM(meta_iprp_ipco_imir)
                ATOM(meta_iprp_ipco_irot)
                ATOM(meta_iprp_ipco_lsel)
                ATOM(meta_iprp_ipco_mdcv)
                ATOM(meta_iprp_ipco_pasp)
                ATOM(meta_iprp_ipco_pixi)
                ATOM(meta_iprp_ipco_rloc)
                ATOM_DEFAULT(meta_iprp_ipco_xxxx)
                ATOM_END_DEFAULT
            ATOM(meta_iprp_ipma)
            ATOM_END
        LIST(meta_iref)
            ATOM_DEFAULT_ALONE (meta_iref_xxxx)
        ATOM(meta_pitm)
        ATOM(meta_xml)
        ATOM_END
    LIST(mfra)
        ATOM_BEGIN
        ATOM(mfra_mfro)
        ATOM(mfra_tfra)
        ATOM_END
    ATOM(mini)
    LIST(moof)
        ATOM_BEGIN
        ATOM(moof_mfhd)
        LIST(moof_traf)
            ATOM_BEGIN
            ATOM(moof_traf_csgp)
            ATOM(moof_traf_sbgp)
            ATOM(moof_traf_sgpd)
            ATOM(moof_traf_sdtp)
            ATOM(moof_traf_subs)
            ATOM(moof_traf_tfdt)
            ATOM(moof_traf_tfhd)
            ATOM(moof_traf_trun)
            ATOM_END
        ATOM_END
    LIST(moov)
        ATOM_BEGIN
        ATOM(moov_ainf)
        LIST(moov_cmov)
            ATOM_BEGIN
            ATOM(moov_cmov_dcom)
            ATOM(moov_cmov_cmvd)
            ATOM_END
        ATOM(moov_ctab)
        ATOM(moov_iods)
        LIST(moov_meta)
            ATOM_BEGIN
            ATOM(moov_meta_bxml)
            LIST(moov_meta_keys)
                ATOM_BEGIN
                ATOM(moov_meta_keys_mdta)
                ATOM_END
            ATOM(moov_meta_hdlr)
            LIST(moov_meta_ilst)
                LIST_DEFAULT_ALONE_BEGIN (moov_meta_ilst_xxxx)
                    ATOM_BEGIN
                    ATOM (moov_meta_ilst_xxxx_data)
                    ATOM (moov_meta_ilst_xxxx_mean)
                    ATOM (moov_meta_ilst_xxxx_name)
                    ATOM_END
                LIST_DEFAULT_ALONE_END
            ATOM(moov_meta_xml)
            ATOM_END
        LIST(moov_mvex)
            ATOM_BEGIN
            ATOM(moov_mvex_mehd)
            ATOM(moov_mvex_trex)
            ATOM_END
        ATOM(moov_mvhd)
        LIST(moov_trak)
            ATOM_BEGIN
            LIST(moov_trak_edts)
                ATOM_BEGIN
                ATOM(moov_trak_edts_elst)
                ATOM_END
            ATOM(moov_trak_load)
            LIST(moov_trak_mdia)
                ATOM_BEGIN
                ATOM(moov_trak_mdia_elng)
                ATOM(moov_trak_mdia_hdlr)
                LIST(moov_trak_mdia_imap)
                    ATOM_BEGIN
                    LIST(moov_trak_mdia_imap_sean)
                        ATOM_BEGIN
                        LIST(moov_trak_mdia_imap_sean___in)
                            ATOM_BEGIN
                            ATOM(moov_trak_mdia_imap_sean___in___ty)
                            ATOM(moov_trak_mdia_imap_sean___in_dtst)
                            ATOM(moov_trak_mdia_imap_sean___in_obid)
                            ATOM_END
                        ATOM_END
                    ATOM_END
                ATOM(moov_trak_mdia_mdhd)
                LIST(moov_trak_mdia_minf)
                    ATOM_BEGIN
                    LIST(moov_trak_mdia_minf_code)
                        ATOM_BEGIN
                        LIST(moov_trak_mdia_minf_code_sean)
                            ATOM_BEGIN
                            ATOM(moov_trak_mdia_minf_code_sean_RU_A)
                            ATOM_END
                        ATOM_END
                    LIST(moov_trak_mdia_minf_dinf)
                        ATOM_BEGIN
                        ATOM(moov_trak_mdia_minf_dinf_url_)
                        ATOM(moov_trak_mdia_minf_dinf_urn_)
                        LIST(moov_trak_mdia_minf_dinf_dref)
                            ATOM_BEGIN
                            ATOM(moov_trak_mdia_minf_dinf_dref_alis)
                            ATOM(moov_trak_mdia_minf_dinf_dref_rsrc)
                            ATOM(moov_trak_mdia_minf_dinf_url_)
                            ATOM(moov_trak_mdia_minf_dinf_urn_)
                            ATOM_END
                        ATOM_END
                    ATOM(moov_trak_mdia_minf_hdlr)
                    LIST(moov_trak_mdia_minf_gmhd)
                        ATOM_BEGIN
                        ATOM(moov_trak_mdia_minf_gmhd_gmin)
                        LIST(moov_trak_mdia_minf_gmhd_tmcd)
                            ATOM_BEGIN
                            ATOM(moov_trak_mdia_minf_gmhd_tmcd_tcmi)
                            ATOM_END
                        ATOM(moov_trak_mdia_minf_gmhd_tcmi)
                        ATOM_END
                    ATOM(moov_trak_mdia_minf_hint)
                    ATOM(moov_trak_mdia_minf_hmhd)
                    ATOM(moov_trak_mdia_minf_nmhd)
                    ATOM(moov_trak_mdia_minf_smhd)
                    LIST(moov_trak_mdia_minf_stbl)
                        ATOM_BEGIN
                        ATOM(moov_trak_mdia_minf_stbl_co64)
                        ATOM(moov_trak_mdia_minf_stbl_cslg)
                        ATOM(moov_trak_mdia_minf_stbl_csgp)
                        ATOM(moov_trak_mdia_minf_stbl_ctts)
                        ATOM(moov_trak_mdia_minf_stbl_sgpd)
                        ATOM(moov_trak_mdia_minf_stbl_sdtp)
                        ATOM(moov_trak_mdia_minf_stbl_sbgp)
                        ATOM(moov_trak_mdia_minf_stbl_stco)
                        ATOM(moov_trak_mdia_minf_stbl_stdp)
                        ATOM(moov_trak_mdia_minf_stbl_stps)
                        ATOM(moov_trak_mdia_minf_stbl_stsc)
                        LIST(moov_trak_mdia_minf_stbl_stsd)
                            ATOM_BEGIN
                            LIST_COMPLETE(moov_trak_mdia_minf_stbl_stsd_mebx)
                                ATOM_BEGIN
                                LIST_COMPLETE(moov_trak_mdia_minf_stbl_stsd_mebx_keys)
                                    ATOM_BEGIN
                                    LIST_COMPLETE(moov_trak_mdia_minf_stbl_stsd_mebx_keys_PHDR)
                                        ATOM_BEGIN
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_mebx_keys_PHDR_keyd)
                                        ATOM_END
                                    LIST_DEFAULT_COMPLETE(moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx)
                                        ATOM_BEGIN
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx_keyd)
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx_dtyp)
                                        ATOM_END
                                    ATOM_END_DEFAULT
                                ATOM_END
                            LIST_COMPLETE(moov_trak_mdia_minf_stbl_stsd_stpp)
                                ATOM_BEGIN
                                ATOM(moov_trak_mdia_minf_stbl_stsd_stpp_btrt)
                                ATOM_END
                            ATOM(moov_trak_mdia_minf_stbl_stsd_text)
                            LIST_COMPLETE(moov_trak_mdia_minf_stbl_stsd_tmcd)
                                ATOM_BEGIN
                                ATOM(moov_trak_mdia_minf_stbl_stsd_tmcd_name)
                                ATOM_END
                            LIST_COMPLETE(moov_trak_mdia_minf_stbl_stsd_tx3g)
                                ATOM_BEGIN
                                ATOM(moov_trak_mdia_minf_stbl_stsd_tx3g_ftab)
                                ATOM_END
                            LIST_DEFAULT_COMPLETE(moov_trak_mdia_minf_stbl_stsd_xxxx)
                                ATOM_BEGIN
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_alac)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_AALP)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_ACLR)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_amve)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_APRG)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_apvC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_ARES)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_AORD)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_au2C)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_av1C)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_av2C)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_avcC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_avcE)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_bitr)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_btrt)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_ccst)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_chan)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_chnl)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_acxd)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_clap)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_clli)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_mhaC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_colr)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_cuvv)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_d263)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dac3)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dac4)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_damr)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dec3)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_ddts)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dfLa)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dmlp)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dOps)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dvc1)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dvcC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dvvC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_dvwC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_esds)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_fiel)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_gama)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_glbl)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_hvcC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_hvcE)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_iacb)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_idfm)
                                LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_jp2h)
                                    ATOM_BEGIN
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_jp2h_colr)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_jp2h_ihdr)
                                    ATOM_END
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_lhvC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_pasp)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_pcmC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_pixi)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_SA3D)
                                LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_sinf)
                                    ATOM_BEGIN
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_frma)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_imif)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_schi)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_schm)
                                    ATOM_END
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_st3d)
                                LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d)
                                    ATOM_BEGIN
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_svhd)
                                    LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj)
                                        ATOM_BEGIN
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_prhd)
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_cbmp)
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_equi)
                                        LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_mshp)
                                            ATOM_BEGIN
                                            ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_mshp_mesh)
                                            ATOM_END
                                        ATOM_END
                                    ATOM_END
                                LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_udts)
                                    ATOM_BEGIN
                                    ATOM_END
                                LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_vexu)
                                    ATOM_BEGIN
                                    LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes)
                                        ATOM_BEGIN
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes_hero)
                                        ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes_stri)
                                        ATOM_END
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_must)
                                    ATOM_END
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_vpcC)
                                ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_vvcC)
                                LIST(moov_trak_mdia_minf_stbl_stsd_xxxx_wave)
                                    ATOM_BEGIN
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_esds)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_wave_acbf)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_wave_dec3)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_wave_enda)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_wave_frma)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_wave_samr)
                                    ATOM(moov_trak_mdia_minf_stbl_stsd_xxxx_wave_srcq)
                                    ATOM_DEFAULT(moov_trak_mdia_minf_stbl_stsd_xxxx_wave_xxxx)
                                    ATOM_END_DEFAULT
                                ATOM_END
                            ATOM_END_DEFAULT
                        ATOM(moov_trak_mdia_minf_stbl_stsh)
                        ATOM(moov_trak_mdia_minf_stbl_stss)
                        ATOM(moov_trak_mdia_minf_stbl_stsz)
                        ATOM(moov_trak_mdia_minf_stbl_stts)
                        ATOM(moov_trak_mdia_minf_stbl_subs)
                        ATOM(moov_trak_mdia_minf_stbl_stz2)
                        ATOM_END
                    ATOM(moov_trak_mdia_minf_sthd)
                    ATOM(moov_trak_mdia_minf_vmhd)
                    ATOM_END
                ATOM_END
            /* Need additional tests
            LIST(moov_trak_meta)
                ATOM_BEGIN
                ATOM(moov_trak_meta_bxml)
                LIST(moov_trak_meta_keys)
                    ATOM_BEGIN
                    ATOM(moov_trak_meta_keys_mdta)
                    ATOM_END
                ATOM(moov_trak_meta_hdlr)
                LIST(moov_trak_meta_ilst)
                    ATOM_BEGIN
                    LIST_DEFAULT (moov_trak_meta_ilst_xxxx)
                        ATOM_BEGIN
                        ATOM (moov_trak_meta_ilst_xxxx_data)
                        ATOM (moov_trak_meta_ilst_xxxx_mean)
                        ATOM (moov_trak_meta_ilst_xxxx_name)
                        ATOM_END
                    ATOM_END_DEFAULT
                ATOM(moov_trak_meta_xml)
                ATOM_END
            */
            LIST(moov_trak_tapt)
                ATOM_BEGIN
                ATOM(moov_trak_tapt_clef)
                ATOM(moov_trak_tapt_prof)
                ATOM(moov_trak_tapt_enof)
                ATOM_END
            ATOM(moov_trak_tkhd)
            ATOM(moov_trak_txas)
            LIST(moov_trak_tref)
                ATOM_BEGIN
                ATOM(moov_trak_tref_chap)
                ATOM(moov_trak_tref_cdsc)
                ATOM(moov_trak_tref_clcp)
                ATOM(moov_trak_tref_dpnd)
                ATOM(moov_trak_tref_fall)
                ATOM(moov_trak_tref_folw)
                ATOM(moov_trak_tref_forc)
                ATOM(moov_trak_tref_ipir)
                ATOM(moov_trak_tref_hint)
                ATOM(moov_trak_tref_mpod)
                ATOM(moov_trak_tref_rndr)
                ATOM(moov_trak_tref_scpt)
                ATOM(moov_trak_tref_ssrc)
                ATOM(moov_trak_tref_sync)
                ATOM(moov_trak_tref_thmb)
                ATOM(moov_trak_tref_tmcd)
                ATOM(moov_trak_tref_vdep)
                ATOM_END
            LIST(moov_trak_udta)
                ATOM_BEGIN
                ATOM (moov_trak_udta_free);
                ATOM_DEFAULT (moov_trak_udta_xxxx);
                ATOM_END_DEFAULT
            ATOM(moov_trak_uuid);
            ATOM_END
        LIST(moov_udta)
            ATOM_BEGIN
            ATOM(moov_udta_AllF)
            ATOM(moov_udta_chpl)
            ATOM(moov_udta_clsf)
            ATOM(moov_udta_date)
            LIST(moov_udta_DcMD)
                ATOM_BEGIN
                ATOM(moov_udta_DcMD_Cmbo)
                LIST(moov_udta_DcMD_DcME)
                    ATOM_BEGIN
                    ATOM(moov_udta_DcMD_DcME_Keyw)
                    ATOM(moov_udta_DcMD_DcME_Mtmd)
                    ATOM(moov_udta_DcMD_DcME_Rate)
                    ATOM_END
                ATOM_END
            ATOM(moov_udta_FIEL)
            ATOM(moov_udta_free)
            ATOM(moov_udta_FXTC)
            ATOM(moov_udta_hinf)
            ATOM(moov_udta_hinv)
            LIST(moov_udta_hnti)
                ATOM_BEGIN
                ATOM(moov_udta_hnti_rtp)
                ATOM_END
            ATOM(moov_udta_ID32)
            ATOM(moov_udta_kywd)
            ATOM(moov_udta_loci)
            ATOM(moov_udta_LOOP)
            ATOM(moov_udta_MCPS)
            LIST(moov_udta_meta)
                ATOM_BEGIN
                LIST(moov_udta_meta_keys)
                    ATOM_BEGIN
                    ATOM(moov_udta_meta_keys_mdta)
                    ATOM_END
                ATOM(moov_udta_meta_hdlr)
                LIST(moov_udta_meta_ilst)
                    LIST_DEFAULT_ALONE_BEGIN (moov_udta_meta_ilst_xxxx)
                        ATOM_BEGIN
                        ATOM (moov_udta_meta_ilst_xxxx_data);
                        ATOM (moov_udta_meta_ilst_xxxx_mean);
                        ATOM (moov_udta_meta_ilst_xxxx_name);
                        ATOM_END
                    LIST_DEFAULT_ALONE_END
                ATOM(moov_udta_meta_uuid)
                ATOM_END
            ATOM(moov_udta_ndrm)
            ATOM(moov_udta_nsav)
            ATOM(moov_udta_PANA)
            ATOM(moov_udta_ptv )
            ATOM(moov_udta_rtng)
            ATOM(moov_udta_Sel0)
            LIST(moov_udta_smta)
                ATOM_BEGIN
                ATOM(moov_udta_smta_mdln)
                ATOM_END
            LIST(moov_udta_tags)
                ATOM_BEGIN
                ATOM(moov_udta_tags_meta)
                LIST(moov_udta_tags_tseg)
                    ATOM_BEGIN
                    ATOM(moov_udta_tags_tseg_tshd);
                    ATOM_END
                ATOM_END
            ATOM(moov_udta_WLOC)
            ATOM(moov_udta_thmb)
            LIST_SKIP(moov_udta_XMP_)
            ATOM(moov_udta_Xtra)
            ATOM(moov_udta_yrrc)
            ATOM_DEFAULT (moov_udta_xxxx); //User data
            ATOM_END_DEFAULT
        ATOM_END
    ATOM(pdin)
    ATOM(PICT)
    ATOM(RDAO)
    ATOM(RDAS)
    ATOM(RDVO)
    ATOM(RDVS)
    ATOM(RED1)
    ATOM(RED2)
    ATOM(REDA)
    ATOM(REDV)
    ATOM(REOB)
    ATOM(pckg)
    ATOM(pnot)
    LIST_SKIP(skip)
    ATOM(sidx)
    ATOM(uuid)
    LIST_SKIP(wide)
    ATOM(xml_)
    DATA_END

    #if defined(_MSC_VER)
    #pragma warning(pop)
    #endif
}

//***************************************************************************
// Elements
//***************************************************************************

#define VERSION_FLAG(_VERSION) \
    int32u Flags; \
    int8u Version; \
    Get_B1(Version,                                             "Version"); \
    Get_B3(Flags,                                               "Flags"); \
    if (Version>_VERSION) \
    { \
        Skip_XX(Element_Size-Element_Offset,                    "(Unknown)"); \
        return; \
    } \

#define NAME_VERSION_FLAG(ELEMENT_NAME,_VERSION) \
    Element_Name(ELEMENT_NAME); \
    VERSION_FLAG(_VERSION); \

#define INTEGRITY(TOVALIDATE, ERRORTEXT) \
    if (!(TOVALIDATE)) \
    { \
        Trusted_IsNot(ERRORTEXT); \
        return; \
    } \

#define Get_B4_DEPENDOFVERSION( _VERSION, _INFO, _NAME) \
    { \
        if (Version!=_VERSION) \
        { \
            int16u Info; \
            Get_B2(Info,                                        _NAME); \
            _INFO=Info; \
        } \
        else \
            Get_B4(_INFO,                                       _NAME); \
    } \

#define Get_B_DEPENDOFVERSION(_INFO, _NAME) \
    { \
        if (Version==0) \
        { \
            int32u Info; \
            Get_B4(Info,                                        _NAME); \
            _INFO=Info; \
        } \
        else \
            Get_B8(_INFO,                                       _NAME); \
    } \

// Bigendian signed
#define Get_BS_DEPENDOFVERSION(_INFO, _NAME) \
    { \
        if (Version==0) \
        { \
            int32s Info; \
            Get_B4S(Info,                                        _NAME); \
            _INFO=Info; \
        } \
        else \
            Get_B8S(_INFO,                                       _NAME); \
    } \

#define Get_DATE1904_DEPENDOFVERSION(_INFO, _NAME) \
    { \
        if (Version==0) \
        { \
            int32u Temp; \
            Get_B4(Temp,                                        _NAME); \
            if (Temp) \
                _INFO.Date_From_Seconds_1904(Temp); \
        } \
        else \
        { \
            int64u Temp; \
            Get_B8(Temp,                                        _NAME); \
            if (Temp) \
                _INFO.Date_From_Seconds_1904(Temp); \
        } \
        Param_Info1(_INFO); \
    } \

//-------------------------------------------------------------------------
void File_Mpeg4::bloc()
{
    NAME_VERSION_FLAG("Base Location", 0);

    //Parsing
    Skip_XX(256,                                                "baseLocation");
    Skip_XX(256,                                                "purchaseLocation");
    Skip_XX(512,                                                "Reserved");
}

//-------------------------------------------------------------------------
void File_Mpeg4::brob()
{
    Element_Name("Brotli-compressed box");

    if (Element_Size <= 4) {
        Skip_XX(Element_Size,                                   "(Incomplete)");
        return;
    }
    int32u type;
    Get_C4(type,                                                "payload box type");
    Element_Info1(Ztring::ToZtring_From_CC4(type));

    #if defined(MEDIAINFO_BROTLI_YES)
    // The decompressed size is not stored: the output buffer grows while the decoder needs more room, up to a limit
    const size_t decoded_size_max = 16 * 1024 * 1024;
    const auto encoded_size{ (size_t)(Element_Size - Element_Offset) };
    std::vector<int8u> decoded_buffer;
    size_t decoded_size = 0;
    BrotliDecoderResult br_result = BROTLI_DECODER_RESULT_ERROR;
    if (auto state = BrotliDecoderCreateInstance(nullptr, nullptr, nullptr)) {
        auto available_in{ encoded_size };
        const uint8_t* next_in{ Buffer + Buffer_Offset + (size_t)Element_Offset };
        do {
            auto new_size{ decoded_buffer.empty() ? (encoded_size < decoded_size_max / 6 ? encoded_size * 6 : decoded_size_max) : decoded_buffer.size() * 2 };
            decoded_buffer.resize(new_size < decoded_size_max ? new_size : decoded_size_max);
            auto available_out{ decoded_buffer.size() - decoded_size };
            uint8_t* next_out{ decoded_buffer.data() + decoded_size };
            br_result = BrotliDecoderDecompressStream(state, &available_in, &next_in, &available_out, &next_out, nullptr);
            decoded_size = decoded_buffer.size() - available_out;
        } while (br_result == BROTLI_DECODER_RESULT_NEEDS_MORE_OUTPUT && decoded_buffer.size() < decoded_size_max);
        BrotliDecoderDestroyInstance(state);
    }

    if (br_result != BROTLI_DECODER_RESULT_SUCCESS) {
        Skip_XX(Element_Size - Element_Offset,                  "compressed data");
        return;
    }

    auto buffer_save{ Buffer };
    auto buffer_offset_save{ Buffer_Offset };
    auto buffer_size_save{ Buffer_Size };
    auto element_offset_save{ Element_Offset };
    auto element_size_save{ Element_Size };
    Buffer = decoded_buffer.data();
    Buffer_Offset = 0;
    Buffer_Size = decoded_size;
    Element_Offset = 0;
    Element_Size = decoded_size;

    switch (type) {
    case Elements::Exif: Exif(); break;
    case 0x584D4C20: // XML
    case Elements::xml_: xml_(); break;
    default: Skip_XX(Element_Size,                              "Data"); break;
    }
    Element_Name("Brotli-compressed box"); // restore element name

    Buffer = buffer_save;
    Buffer_Offset = buffer_offset_save;
    Buffer_Size = buffer_size_save;
    Element_Offset = element_offset_save;
    Element_Size = element_size_save;
    #else
    Skip_XX(Element_Size - Element_Offset,                      "compressed data");
    Element_Info1("not decompressed, Brotli not available");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::cdat()
{
    Element_Code=Element_Code==Elements::cdat?1:2;

    if (!Status[IsAccepted])
    {
        Accept("EIA-608");
        Fill(Stream_General, 0, General_Format, "Final Cut EIA-608", Unlimited, true, true);
    }
    #ifdef MEDIAINFO_EIA608_YES
        if (Streams[(int32u)Element_Code].Parsers.empty())
        {
            File_Eia608* Parser=new File_Eia608();
            Open_Buffer_Init(Parser);
            Streams[(int32u)Element_Code].Parsers.push_back(Parser);
        }
    #endif //MEDIAINFO_EIA608_YES

    Element_Name(Element_Code==1?"EIA-608-1":"EIA-608-2");

    #if MEDIAINFO_DEMUX
        Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_MainStream);
        for (size_t Pos=0; Pos<Streams[(int32u)Element_Code].Parsers.size(); Pos++)
        {
            Streams[(int32u)Element_Code].Parsers[Pos]->FrameInfo.DTS=FrameInfo.DTS;
            if (Element_Size>1)
                Streams[(int32u)Element_Code].Parsers[Pos]->FrameInfo.DUR=FrameInfo.DUR/(Element_Size/2);
        }
    #endif //MEDIAINFO_DEMUX
    while (Element_Offset+2<=Element_Size)
    {
        for (size_t Pos=0; Pos<Streams[(int32u)Element_Code].Parsers.size(); Pos++)
            Open_Buffer_Continue(Streams[(int32u)Element_Code].Parsers[Pos], Buffer+Buffer_Offset+(size_t)Element_Offset, 2);
        Element_Offset+=2;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::Exif()
{
    Element_Name("Exif box");

    //Parsing
    #if defined(MEDIAINFO_EXIF_YES)
    File_Exif MI{};
    MI.FromHeif = true;
    MI.IgnoreOrientation = JpegXL_IsPresent; //Orientation in the codestream only
    Open_Buffer_Init(&MI);
    Open_Buffer_Continue(&MI);
    Open_Buffer_Finalize(&MI);
    Merge(MI, Stream_General, 0, 0, false);
    Merge(MI, Stream_Image, 0, 0, false);
    size_t Count = MI.Count_Get(Stream_Image);
    for (size_t i = 1; i < Count; ++i) {
        Merge(MI, Stream_Image, i, StreamPos_Last + 1, false);
    }
    #else
    Skip_UTF8(Element_Size - Element_Offset,                    "EXIF Tags");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::free()
{
    Element_Name("Free space");

    //Parsing
    Skip_XX(Element_TotalSize_Get(),                            "Data");

    //ISM
    if (moof_traf_base_data_offset==(int64u)-1 && !data_offset_present && Stream!=Streams.end())
        Stream->second.stco.push_back(File_Offset+Buffer_Offset);
}

//---------------------------------------------------------------------------
void File_Mpeg4::ftyp()
{
    Element_Name("File Type");

    if (Count_Get(Stream_General))
    {
        Skip_XX(Element_Size,                                   "Duplicate ftyp");
        return;
    }

    //Parsing
    std::vector<int32u> ftyps;
    int32u MajorBrandVersion;
    Get_C4 (MajorBrand,                                         "MajorBrand");
    ftyps.push_back(MajorBrand);
    Get_B4 (MajorBrandVersion,                                  "MajorBrandVersion");
    if (MajorBrand==Elements::ftyp_mif3 && MajorBrandVersion) //Brand of the file after the transformation of the MinimizedImageBox, e.g. avif
    {
        Param_Info1(Ztring().From_CC4(MajorBrandVersion));
        ftyps.push_back(MajorBrandVersion);
    }
    if (ftyp_IsBeyondFileEnd) //The size of the box is wrong, the list of compatible brands has no known end
        Skip_XX(Element_Size-Element_Offset,                    "Unknown");
    while (Element_Offset<Element_Size)
    {
        int32u CompatibleBrand;
        Get_C4 (CompatibleBrand,                                "CompatibleBrand");
        ftyps.push_back(CompatibleBrand);
    }

    FILLING_BEGIN();
        Accept("MPEG-4");

        for (size_t Pos=0; Pos<ftyps.size(); Pos++)
            switch (ftyps[Pos])
            {
                case Elements::ftyp_caqv : Fill(StreamKind_Last, StreamPos_Last, "Encoded_Application", "Casio Digital Camera"); break;
                case Elements::ftyp_cmfc :
                case Elements::ftyp_cmff :
                case Elements::ftyp_cmfl :
                case Elements::ftyp_cmfs :
                                           #if MEDIAINFO_CONFORMANCE
                                               IsCmaf=true;
                                           #endif
                                           [[fallthrough]];
                case Elements::ftyp_dash :
                                           if (Config->File_Names.size()==1)
                                               TestContinuousFileNames(1, __T("m4s"));
                                           [[fallthrough]];
                default : ;
            }
        CodecID_Fill(Ztring().From_CC4(MajorBrand), Stream_General, 0, InfoCodecID_Format_Mpeg4);
        if (Retrieve_IsEmpty(Stream_General, 0, General_Format))
        {
            //Unknown major brand, the format is the one of the first known compatible brand
            for (size_t Pos=1; Pos<ftyps.size(); Pos++)
            {
                const Ztring& Format=MediaInfoLib::Config.CodecID_Get(Stream_General, InfoCodecID_Format_Mpeg4, Ztring().From_CC4(ftyps[Pos]), InfoCodecID_Format);
                if (!Format.empty())
                {
                    Fill(Stream_General, 0, General_Format, Format);
                    break;
                }
            }
        }
        if (Retrieve_IsEmpty(Stream_General, 0, General_Format))
            Fill(Stream_General, 0, General_Format, Ztring().From_CC4(MajorBrand));
        Ztring CodecID_String=Ztring().From_CC4(MajorBrand);
        if (MajorBrand==Elements::ftyp_qt)
        {
            ZtringList Version;
            Version.Separator_Set(0, __T("."));
            Version.push_back(Ztring().From_CC2(MajorBrandVersion>>16));
            Version.push_back(Ztring().From_CC1((int8u)(MajorBrandVersion>>8)));
            if (MajorBrandVersion&0xFF)
                Version.push_back(Ztring().From_CC1((int8u)MajorBrandVersion));
            Fill(Stream_General, 0, General_CodecID_Version, Version.Read());
            CodecID_String += __T(' ');
            CodecID_String += Version.Read();
        }
        if (ftyps.size()>1)
        {
            ZtringList Compat;
            Compat.Separator_Set(0, __T("/"));
            for (size_t i=1; i<ftyps.size(); i++)
                if (ftyps[i])
                    Compat.push_back(Ztring().From_CC4(ftyps[i]));
            Fill(Stream_General, 0, General_CodecID_Compatible, Compat.Read());
            CodecID_String += __T(" (");
            CodecID_String += Compat.Read();
            CodecID_String += __T(')');
        }
        Fill(Stream_General, 0, General_CodecID_String, CodecID_String, true);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::hrgm()
{
    Element_Name("HDR Gain Map");

    //Parsing
    #if defined(MEDIAINFO_JPEGXL_YES)
    if (JpegXL_IsPresent && Element_Size >= 2) {
        int16u signature;
        Peek_B2(signature);
        if (signature == 0xFF0A) { //JPEG XL codestream
            JpegXL_GainMap_Parse();
            return;
        }
    }
    #endif
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::jhgm()
{
    Element_Name("JPEG XL Gain Map");

    //Parsing
    int8u jhgm_version;
    Get_B1 (jhgm_version,                                       "jhgm_version");
    if (jhgm_version) {
        Skip_XX(Element_Size - Element_Offset,                  "Data");
        return;
    }
    int32u alt_icc_size;
    int16u gain_map_metadata_size;
    int8u color_encoding_size;
    Get_B2 (gain_map_metadata_size,                             "gain_map_metadata_size");
    if (Element_Offset + gain_map_metadata_size > Element_Size) {
        Trusted_IsNot("Size is wrong");
        return;
    }
    if (gain_map_metadata_size) {
        Element_Begin1("gain_map_metadata");
        auto MI = new File_GainMap;
        JpegXL_GainMap_Metadata.reset(MI);
        Open_Buffer_Init(MI);
        Open_Buffer_Continue(MI, gain_map_metadata_size);
        Open_Buffer_Finalize(MI);
        Element_End0();
    }
    Get_B1 (color_encoding_size,                                "color_encoding_size");
    Skip_XX(color_encoding_size,                                "color_encoding");
    Get_B4 (alt_icc_size,                                       "alt_icc_size");
    if (Element_Offset + alt_icc_size > Element_Size) {
        Trusted_IsNot("Size is wrong");
        return;
    }
    Skip_XX(alt_icc_size,                                       "alt_icc");
    #if defined(MEDIAINFO_JPEGXL_YES)
        JpegXL_GainMap_Parse();
    #else
        Skip_XX(Element_Size - Element_Offset,                  "gain_map");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::idat()
{
    Element_Name("QTI");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");

    FILLING_BEGIN();
        if (!Status[IsAccepted]) //Else already done, e.g. by idsc
        {
            Accept("QTI");

            Fill(Stream_General, 0, General_Format, "QuickTime");
            CodecID_Fill(__T("QTI"), Stream_General, 0, InfoCodecID_Format_Mpeg4);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::idsc()
{
    Element_Name("QTI");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");

    FILLING_BEGIN();
        if (!Status[IsAccepted]) //Else already done, e.g. by idat
        {
            Accept("QTI");

            Fill(Stream_General, 0, General_Format, "QuickTime");
            CodecID_Fill(__T("QTI"), Stream_General, 0, InfoCodecID_Format_Mpeg4);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::jbrd()
{
    Element_Name("JPEG Bitstream Reconstruction Data box");

    FILLING_BEGIN();
    Fill(Stream_Image, 0, Image_Format_Settings, "Lossless JPEG Reconstruction");
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::jp2c()
{
    Element_Name("JPEG 2000 content");

    #if defined(MEDIAINFO_JPEG_YES)
        //Creating the parser
        File_Jpeg MI;
        if (IsSub)
            MI.StreamKind=Jp2_StreamKind;
        else if (Config->File_Names.size()>1) //Several files, this is a video stream
            MI.StreamKind=Stream_Video;
        Open_Buffer_Init(&MI);

        //Demux
        #if MEDIAINFO_DEMUX
            #if MEDIAINFO_EVENTS
                StreamIDs_Width[0]=0;
            #endif //MEDIAINFO_EVENTS
            if (Frame_Count_NotParsedIncluded==(int64u)-1)
                Frame_Count_NotParsedIncluded=0;
            if (Config->Demux_Rate_Get())
            {
                FrameInfo.DTS=float64_int64s(Frame_Count_NotParsedIncluded*1000000000/Config->Demux_Rate_Get());
                FrameInfo.PTS=FrameInfo.DTS;
                FrameInfo.DUR=float64_int64s(1000000000/Config->Demux_Rate_Get());
            }
            Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_MainStream);
        #endif //MEDIAINFO_DEMUX

        //Parsing
        Open_Buffer_Continue(&MI);

        //Filling
        if (Frame_Count==0)
        {
            Accept("MPEG-4");

            Fill(Stream_General, 0, General_Format, "JPEG 2000", Unlimited, true, true);
            switch (MajorBrand) //RFC 3745 and ISO/IEC 15444-15 media types
            {
                case 0x6A706820 : Fill(Stream_General, 0, General_InternetMediaType, "image/jph", Unlimited, true, true); break; //"jph "
                case 0x6A706D20 : Fill(Stream_General, 0, General_InternetMediaType, "image/jpm", Unlimited, true, true); break; //"jpm "
                case 0x6A707820 : Fill(Stream_General, 0, General_InternetMediaType, "image/jpx", Unlimited, true, true); break; //"jpx "
                default         : ;
            }
            Fill(Stream_General, 0, General_Format_Profile, "MPEG-4");

            Finish(&MI);
            Merge(MI, MI.StreamKind, 0, 0);

            Fill("MPEG-4");
            if (Config->File_Names.size()>1 && File_Size!=(int64u)-1)
            {
                int64u OverHead=Config->File_Sizes[0]-Element_Size;
                Fill(Stream_Video, 0, Video_StreamSize, File_Size-Config->File_Names.size()*OverHead, 10, true);
            }
            if (Config->ParseSpeed<1.0)
                Finish("MPEG-4");
        }
        Frame_Count++;
        if (Frame_Count_NotParsedIncluded!=(int64u)-1)
            Frame_Count_NotParsedIncluded++;
    #endif

}

//---------------------------------------------------------------------------
void File_Mpeg4::jp2h()
{
    Element_Name("JPEG-2000 header");
}

//---------------------------------------------------------------------------
void File_Mpeg4::jp2h_colr()
{
    Element_Name("Color");

    //Parsing
    int8u METH;
    Get_B1 (METH,                                               "METH - Specification method"); Param_Info1(Mpeg4_jp2h_METH(METH));
    Skip_B1(                                                    "PREC - Precedence");
    Skip_B1(                                                    "APPROX - Colourspace approximation");
    switch (METH)
    {
        case 0x01 : {
                    int32u EnumCS;
                    Get_B4 (EnumCS,                             "EnumCS - Enumerated colourspace"); Param_Info1(Mpeg4_jp2h_EnumCS(EnumCS));
                    Fill(StreamKind_Last, 0, "ColorSpace", Mpeg4_jp2h_EnumCS(EnumCS));
                    }
                    break;
        case 0x02 :
                    #if defined(MEDIAINFO_ICC_YES)
                    if (Element_Offset<Element_Size && Element_Size-Element_Offset>=132)
                    {
                        Streams_Accept_jp2();
                        File_Icc ICC_Parser;
                        ICC_Parser.StreamKind=StreamKind_Last;
                        ICC_Parser.IsAdditional=true;
                        Open_Buffer_Init(&ICC_Parser);
                        Open_Buffer_Continue(&ICC_Parser);
                        Open_Buffer_Finalize(&ICC_Parser);
                        if (StreamKind_Last!=Stream_General) // We don't want e.g. ICC version as container version
                            Merge(ICC_Parser, StreamKind_Last, 0, 0);
                    }
                    else
                        Skip_XX(Element_Size-Element_Offset,    "ICC profile");
                    #else
                        Skip_XX(Element_Size-Element_Offset,    "ICC profile");
                    #endif
                    break;
        default   : Skip_XX(Element_Size-Element_Offset,        "Unknown");
                    return;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::jp2h_ihdr()
{
    Element_Name("Header");

    //Parsing
    int32u Height, Width;
    int8u BPC;
    Get_B4 (Height,                                             "Height");
    Get_B4 (Width,                                              "Width");
    Skip_B2(                                                    "NC - Number of components");
    Get_B1 (BPC,                                                "BPC - Bits per component");
    Skip_B1(                                                    "C - Compression type");
    Skip_B1(                                                    "UnkC - Colourspace Unknown");
    Skip_B1(                                                    "IPR - Intellectual Property");

    FILLING_BEGIN()
        Streams_Accept_jp2(true);
        if (Width)
            Fill(StreamKind_Last, StreamPos_Last, "Width", Width, 10, true);
        if (Height)
            Fill(StreamKind_Last, StreamPos_Last, "Height", Height, 10, true);
        BPC++;
        if (BPC)
            Fill(StreamKind_Last, StreamPos_Last, "BitDepth", BPC, 10, true);
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::JXL_()
{
    Element_Name("JPEG XL Signature box");
    int32u signature;
    Get_B4(signature,                                           "Signature");
    FILLING_BEGIN_PRECISE()
        if (signature == 0x0D0A870A) {
            Fill(Stream_General, 0, General_Format, "JPEG XL");
            JpegXL_IsPresent = true;
        }
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::jxlc()
{
    Element_Name("JPEG XL Codestream box");

    //Parsing
    if (JpegXL_Codestream_Parser || !JpegXL_Codestream_Parse(true))
        Skip_XX(Element_Size,                                   "Codestream");
}

//---------------------------------------------------------------------------
void File_Mpeg4::jxll()
{
    Element_Name("JPEG XL Level box");

    //Parsing
    int8u level;
    Get_B1 (level,                                              "level");

    FILLING_BEGIN();
        JpegXL_Level = level;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::jxlp()
{
    Element_Name("JPEG XL Partial Codestream box");

    //Parsing
    int32u index;
    Get_B4 (index,                                              "index");
    Param_Info1C(index >> 31, "Last");

    //The codestream is the concatenation of the partial codestreams
    if (!JpegXL_Codestream_Parse(index >> 31))
        Skip_XX(Element_Size - Element_Offset,                  "Partial codestream");
}

//---------------------------------------------------------------------------
bool File_Mpeg4::JpegXL_Codestream_Parse(bool IsLast)
{
    #if defined(MEDIAINFO_JPEGXL_YES)
        if (!JpegXL_Codestream_Parser) {
            auto MI = new File_JpegXL;
            MI->Codestream_IsPartial = true;
            JpegXL_Codestream_Parser.reset(MI);
            Open_Buffer_Init(MI);
        }
        auto MI = static_cast<File_JpegXL*>(JpegXL_Codestream_Parser.get());
        if (MI->Status[IsFinished])
            return false;
        if (IsLast)
            MI->Codestream_IsPartial = false;
        Open_Buffer_Continue(MI, (size_t)(Element_Size - Element_Offset));
        return true;
    #else
        (void)IsLast;
        return false;
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::JpegXL_GainMap_Parse()
{
    #if defined(MEDIAINFO_JPEGXL_YES)
        Element_Begin1("gain_map");
        auto MI = new File_JpegXL;
        JpegXL_GainMap.reset(MI);
        Open_Buffer_Init(MI);
        Open_Buffer_Continue(MI);
        Open_Buffer_Finalize(MI);
        Element_End0();
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::JpegXL_Finish()
{
    #if defined(MEDIAINFO_JPEGXL_YES)
    if (JpegXL_Codestream_Parser) {
        auto MI = static_cast<File_JpegXL*>(JpegXL_Codestream_Parser.get());
        if (!MI->Status[IsFinished] && MI->Codestream_IsPartial) {
            //Truncated file, last partial codestream missing
            MI->Codestream_IsPartial = false;
            MI->Open_Buffer_Continue((const int8u*)nullptr, 0);
        }
        Open_Buffer_Finalize(MI);
        for (const auto StreamKind : { Stream_Video, Stream_Image })
            for (size_t StreamPos = 0; StreamPos < MI->Count_Get(StreamKind); StreamPos++)
                Merge(*MI, StreamKind, StreamPos, StreamPos);
        JpegXL_Codestream_Parser.reset();
    }
    #endif

    if (JpegXL_Level) {
        for (const auto StreamKind : { Stream_Image, Stream_Video })
            if (Count_Get(StreamKind)) {
                Fill(StreamKind, 0, "Format_Level", JpegXL_Level);
                break;
            }
    }

    //Gain map image after the main image, with its metadata (ISO 21496-1 first, else Adobe XMP)
    if (JpegXL_GainMap && JpegXL_GainMap->Count_Get(Stream_Image)) {
        File__Analyze* Metadata = nullptr;
        if (JpegXL_GainMap_Metadata && JpegXL_GainMap_Metadata->Count_Get(Stream_Image))
            Metadata = JpegXL_GainMap_Metadata.get();
        else if (JpegXL_GainMap_Xmp && JpegXL_GainMap_Xmp->Count_Get(Stream_Image))
            Metadata = JpegXL_GainMap_Xmp.get();
        const auto StreamPos = Count_Get(Stream_Image);
        Merge(*JpegXL_GainMap, Stream_Image, 0, StreamPos);
        Fill(Stream_Image, StreamPos, Image_Type, "Gain map");
        if (Metadata) {
            const auto Main_StreamKind = Count_Get(Stream_Video) ? Stream_Video : Stream_Image;
            if (Main_StreamKind != Stream_Image || StreamPos)
                Fill(Main_StreamKind, 0, "GainMap_Format", Metadata->Retrieve(Stream_Image, 0, "GainMap_Format"));
            Merge(*Metadata, Stream_Image, 0, StreamPos);
        }
    }
    JpegXL_GainMap.reset();
    JpegXL_GainMap_Metadata.reset();
    JpegXL_GainMap_Xmp.reset();
}

//---------------------------------------------------------------------------
void File_Mpeg4::mdat()
{
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(8); //Streams
    #endif //MEDIAINFO_TRACE

    if (!Status[IsAccepted])
    {
        Data_Accept("MPEG-4");

        Fill(Stream_General, 0, General_Format, IsFragmented?"MP4":"QuickTime"); //Movie fragments are not in QuickTime specifications
    }
    Element_Name("Data");

    if (Config->ParseSpeed<=-1 && !Streams.empty())
    {
        if (File_Offset+Buffer_Offset+Element_TotalSize_Get()>File_Size)
            IsTruncated(File_Offset+Buffer_Offset+Element_TotalSize_Get(), true, "MPEG-4");
        Finish();
        return;
    }

    //Sizes
    if (Retrieve_IsEmpty(Stream_General, 0, General_HeaderSize))
    {
        Fill(Stream_General, 0, General_HeaderSize, File_Offset+Buffer_Offset-Header_Size);
        Fill(Stream_General, 0, General_DataSize, Element_TotalSize_Get()+Header_Size);
        if (File_Size!=(int64u)-1 && File_Offset+Buffer_Offset+Element_TotalSize_Get()<=File_Size)
            Fill(Stream_General, 0, General_FooterSize, File_Size-(File_Offset+Buffer_Offset+Element_TotalSize_Get()));
        Fill(Stream_General, 0, General_IsStreamable, FirstMoovPos==(int64u)-1?"No":"Yes");
    }

    //Trace
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(0); //Container1
    #endif //MEDIAINFO_TRACE

    if (IsSecondPass && !mdat_SamplesParsedEarly && !mdat_Pos.empty() && mdat_Pos.begin()->Offset<File_Offset+Buffer_Offset+Element_TotalSize_Get())
    {
        //Next piece of data
        mdat_Pos_Temp=&mdat_Pos[0];
        IsParsing_mdat_Set();
        mdat_StreamJump();

        return; //Only if have something in this mdat
    }

    //In case of mdat is before moov
    if (FirstMdatPos==(int64u)-1)
    {
        Buffer_Offset-=(size_t)Header_Size;
        Element_Level--;
        BookMark_Set(); //Remembering this place, for stream parsing in phase 2
        Element_Level++;
        Buffer_Offset+=(size_t)Header_Size;

        FirstMdatPos=File_Offset+Buffer_Offset-Header_Size;
    }
    if (File_Offset+Buffer_Offset>LastMdatPos)
        LastMdatPos=File_Offset+Buffer_Offset+Element_TotalSize_Get();

    //Parsing
    Skip_XX(Element_TotalSize_Get(),                            "Data");

    //ISM
    if (moof_traf_base_data_offset==(int64u)-1 && !data_offset_present && Stream!=Streams.end())
        Stream->second.stco.push_back(File_Offset+Buffer_Offset);

    //moov is already parsed and all chunks are in this mdat: the samples are parsed now, then the first pass resumes after this mdat, instead of going to the end of the file and coming back
    if (!IsSecondPass && !IsSub && FirstMoovPos!=(int64u)-1 && !IsFragmented && !moov_mvex_IsPresent && mdat_MustParse && !Config->File_IsGrowing && File_Size!=(int64u)-1)
    {
        const auto mdat_Begin=File_Offset+Buffer_Offset;
        const auto mdat_End=mdat_Begin+Element_TotalSize_Get();
        const auto IsInThisMdat=std::all_of(Streams.begin(), Streams.end(), [&](const std::pair<const int32u, stream>& Item) {
            return std::all_of(Item.second.stco.begin(), Item.second.stco.end(), [&](int64u Offset) {
                return Offset>=mdat_Begin && Offset<mdat_End;
            });
        });
        if (IsInThisMdat)
        {
            mdat_SamplesParsedEarly=true;
            mdat_FirstPass_Resume=mdat_End;
            BookMark_Needed();
        }
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::mdat_xxxx()
{
    if (!Element_IsComplete_Get())
    {
        Element_WaitForMoreData();
        return;
    }

    if (!IsSub)
    {
        if (Config->ParseSpeed>=1.0)
            Config->State_Set(((float)Buffer_TotalBytes)/File_Size);
    }

    stream &Stream_Temp=Streams[(int32u)Element_Code];
    if (Stream_Temp.Parsers.empty())
    {
        Skip_XX(Element_Size,                                   "Unknown");
        mdat_StreamJump();
        return;
    }
    Stream_Temp.ParsedEndOffset=File_Offset+Buffer_Offset+Element_Size;

    int64u Element_Size2=Element_Size; //End of the data for the parsers
    if (Stream_Temp.HasAtomStyle)
    {
        while(Element_Offset<Element_Size)
        {
            int32u Size, Type;
            int8u Version;
            Get_B4 (Size,                                       "Size");
            Get_B4 (Type,                                       "Type");
            Get_B1 (Version,                                    "Version");
            Skip_B3(                                            "Flags");
            if (Type==Stream_Temp.HasAtomStyle)
            {
                if (Size<12 || Size>Element_Size-(Element_Offset-12))
                    return; //Problem
                Element_Size2=Element_Offset+Size-12;
                break;
            }
            Skip_XX(Size-12,                                    "Data (unsupported)");
        }
    }

    #if MEDIAINFO_DEMUX
        if (Stream_Temp.StreamKind!=Stream_Other && Stream_Temp.StreamKind!=Stream_Max)
        {
            //DTS
            while (Stream_Temp.stts_FramePos<Stream_Temp.stsz.size() && !Stream_Temp.stsz[(size_t)Stream_Temp.stts_FramePos]) //Zero-size samples are not in mdat_Pos
            {
                Stream_Temp.stts_FramePos++;
                if (Stream_Temp.stts_Durations_Pos<Stream_Temp.stts_Durations.size() && Stream_Temp.stts_FramePos>=Stream_Temp.stts_Durations[Stream_Temp.stts_Durations_Pos].Pos_End)
                    Stream_Temp.stts_Durations_Pos++;
            }
            Frame_Count_NotParsedIncluded=Stream_Temp.stts_FramePos;
            if (Stream_Temp.stts_Durations_Pos<Stream_Temp.stts_Durations.size())
            {
                stream::stts_durations::iterator stts_Duration=Stream_Temp.stts_Durations.begin()+Stream_Temp.stts_Durations_Pos;
                int64u stts_Offset=stts_Duration->DTS_Begin+(((int64u)stts_Duration->SampleDuration)*(Frame_Count_NotParsedIncluded-stts_Duration->Pos_Begin));
                FrameInfo.DTS=Stream_Temp.mdhd_TimeScale?(TimeCode_DtsOffset+stts_Offset*1000000000/Stream_Temp.mdhd_TimeScale):((int64u)-1);
                FrameInfo.DTS_Delay=0;
                if (!Stream_Temp.edts.empty())
                {
                    int64s Delay=0;
                    int64u MediaTime=0;
                    switch (Stream_Temp.edts.size())
                    {
                        case 0 :
                                break;
                        case 1 :
                                if (Stream_Temp.edts_IsWholeTrack(Stream_Temp.edts[0].Duration, IsFragmented) && Stream_Temp.edts[0].Rate==0x00010000 && moov_mvhd_TimeScale)
                                {
                                    Delay=-((int64s)Stream_Temp.edts[0].Delay);
                                    MediaTime=Stream_Temp.edts[0].Delay;
                                }
                                break;
                        case 2 :
                                if (Stream_Temp.edts[0].Delay==-1 && Stream_Temp.edts_IsWholeTrack(Stream_Temp.edts[0].Duration+Stream_Temp.edts[1].Duration, IsFragmented) && Stream_Temp.edts[0].Rate==0x00010000 && Stream_Temp.edts[1].Rate==0x00010000 && moov_mvhd_TimeScale)
                                {
                                    Delay=((int64s)Stream_Temp.edts[0].Duration)*Stream_Temp.mdhd_TimeScale/moov_mvhd_TimeScale-Stream_Temp.edts[1].Delay;
                                    MediaTime=Stream_Temp.edts[1].Delay;
                                }
                                break;
                        default:
                                break; //TODO: handle more complex Edit Lists
                    }

                    if (FrameInfo.DTS!=(int64u)-1 && -Delay<(int64s)stts_Offset) //Delay is in the time scale of the track
                        FrameInfo.DTS+=Delay*1000000000/Stream_Temp.mdhd_TimeScale;
                    else
                        FrameInfo.DTS=TimeCode_DtsOffset;
                    if (!IsFragmented && MediaTime>Stream_Temp.ctts_FirstOffset)
                        MediaTime=Stream_Temp.ctts_FirstOffset; //The first pictures are trimmed, this part is not a delay of the pictures
                    if (Stream_Temp.mdhd_TimeScale)
                        FrameInfo.DTS_Delay=MediaTime*1000000000/Stream_Temp.mdhd_TimeScale;
                }
                FrameInfo.PTS=Stream_Temp.PtsDtsAreSame?FrameInfo.DTS:(int64u)-1;
                FrameInfo.DUR=Stream_Temp.mdhd_TimeScale?(((int64u)stts_Duration->SampleDuration)*1000000000/Stream_Temp.mdhd_TimeScale):((int64u)-1);
                Stream_Temp.stts_FramePos++;
                if (Stream_Temp.stts_FramePos>=stts_Duration->Pos_End)
                    Stream_Temp.stts_Durations_Pos++;
                if (!Stream_Temp.stss.empty())
                {
                    Demux_random_access=false;
                    for (size_t Pos=0; Pos<Stream_Temp.stss.size(); Pos++)
                        if (Stream_Temp.stss[Pos]==Frame_Count_NotParsedIncluded)
                        {
                            Demux_random_access=true;
                            break;
                        }
                }
                else
                    Demux_random_access=true;
            }
            else
            {
                FrameInfo.DTS=(int64u)-1;
                FrameInfo.DUR=(int64u)-1;
                Stream_Temp.stts_FramePos++;
            }

            bool ShouldDemux=true;
            #if defined(MEDIAINFO_AVC_YES)
            if (Stream_Temp.Demux_Level&(1<<7) && Element_Size-Stream_Temp.Demux_Offset)
            {
                if (Stream_Temp.Parsers[0]->Status[IsAccepted])
                    ShouldDemux=false;
                else
                {
                    //Checking if we need to add SPS/PPS
                    size_t CheckMax=Stream_Temp.Demux_Offset+0x10; //SPS uses to be in the first bytes only
                    if (Element_Size<4)
                        CheckMax=0;
                    else if (CheckMax>Element_Size-4)
                        CheckMax=Element_Size-4;
                    ShouldDemux=false;
                    const int8u* Sample=Buffer+Buffer_Offset;
                    for (size_t i=Stream_Temp.Demux_Offset; i<CheckMax; i++)
                        if (Sample[i]==0x00 && Sample[i+1]==0x00 && Sample[i+2]==0x01 && Sample[i+3]==0x67)
                        {
                            Stream_Temp.Demux_Level&=~((1<<7)|(1<<6)); //Remove the flag, SPS/PPS detected
                            ShouldDemux=true;
                            break;
                        }
                }

                if (!ShouldDemux)
                {
                    if (Stream_Temp.CodecID==0x4156696E) //AVin
                    {
                        int32u Width=Retrieve_Value(Stream_Video, Stream_Temp.StreamPos, Video_Width);
                        int32u Height=Retrieve_Value(Stream_Video, Stream_Temp.StreamPos, Video_Height);
                        int32u Fields;
                        if (Retrieve(Stream_Video, Stream_Temp.StreamPos, Video_ScanType)==__T("Progressive"))
                            Fields=1;
                        else if (Retrieve(Stream_Video, Stream_Temp.StreamPos, Video_ScanType)==__T("Interlaced"))
                            Fields=2;
                        else
                            Fields=0;
                        int32u SampleDuration;
                        if (Stream_Temp.stts.size()==1)
                            SampleDuration=Stream_Temp.stts[0].SampleDuration;
                        else
                            SampleDuration=0;
                        Stream_Temp.CodecID=File_Avc::AVC_Intra_CodecID_FromMeta(Width, Height, Fields, SampleDuration, Stream_Temp.mdhd_TimeScale, Stream_Temp.stsz_Sample_Size);
                    }

                    //Stream_Temp.Demux_Level|= (1<<6); //In case of seek, we need to send again SPS/PPS //Deactivated because Hydra does not decode after a seek + 1 SPS/PPS only.
                    //Stream_Temp.Demux_Level&=~(1<<7); //Remove the flag, SPS/PPS sent
                    Demux_Level=Stream_Temp.Demux_Level;
                    File_Avc::avcintra_header AvcIntraHeader=File_Avc::AVC_Intra_Headers_Data(Stream_Temp.CodecID);
                    size_t Buffer_Temp_Size=AvcIntraHeader.Size+(size_t)(Element_Size-Stream_Temp.Demux_Offset);
                    int8u* Buffer_Temp_Data=new int8u[Buffer_Temp_Size];
                    if (AvcIntraHeader.Data)
                        memcpy(Buffer_Temp_Data, AvcIntraHeader.Data, AvcIntraHeader.Size);
                    memcpy(Buffer_Temp_Data+AvcIntraHeader.Size, Buffer+Buffer_Offset+Stream_Temp.Demux_Offset, (size_t)(Element_Size-Stream_Temp.Demux_Offset));
                    Demux(Buffer_Temp_Data, Buffer_Temp_Size, ContentType_MainStream);
                    delete[] Buffer_Temp_Data;
                    Open_Buffer_Continue(Stream_Temp.Parsers[0], AvcIntraHeader.Data, AvcIntraHeader.Size);
                    ShouldDemux = false;
                }
            }
            #endif //defined(MEDIAINFO_AVC_YES)
            if (ShouldDemux)
            {
                Demux_Level=Stream_Temp.Demux_Level;
                Demux(Buffer+Buffer_Offset+Stream_Temp.Demux_Offset, (size_t)(Element_Size-Stream_Temp.Demux_Offset), ContentType_MainStream);
            }
        }
    #endif //MEDIAINFO_DEMUX

    for (size_t Pos=0; Pos<Stream_Temp.Parsers.size(); Pos++)
    {
        #if MEDIAINFO_DEMUX
        Stream_Temp.Parsers[Pos]->FrameInfo=FrameInfo;
        #endif //MEDIAINFO_DEMUX

        Open_Buffer_Continue(Stream_Temp.Parsers[Pos], Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)(Element_Size2-Element_Offset));
        #if MEDIAINFO_DEMUX
            if (Config->Demux_EventWasSent && (Config->Demux_Unpacketize_Get() || Stream_Temp.Demux_Level==4)) //Intermediate, the parser demuxes also without unpacketize option
                Stream_Temp.Demux_EventWasSent=true;
        #endif //MEDIAINFO_DEMUX
        Element_Show();

        if (!Stream_Temp.IsFilled && (Stream_Temp.Parsers[Pos]->Status[IsFilled] || Stream_Temp.Parsers[Pos]->Status[IsFinished]))
        {
            #if MEDIAINFO_DEMUX
                if (Stream_Temp.TimeCode) //If this is a TimeCode track
                {
                    if (((File_Mpeg4_TimeCode*)Stream_Temp.Parsers[Pos])->Pos!=(int32u)-1)
                    {
                        for (std::map<int32u, stream>::iterator StreamTemp=Streams.begin(); StreamTemp!=Streams.end(); ++StreamTemp)
                            if (StreamTemp->second.TimeCode_TrackID==(int32u)Element_Code)
                            {
                                TimeCode_FrameOffset=((File_Mpeg4_TimeCode*)Stream_Temp.Parsers[Pos])->Pos;
                                TimeCode_DtsOffset=float64_int64s(((float64)TimeCode_FrameOffset)*1000000000*Stream_Temp.TimeCode->FrameDuration/Stream_Temp.TimeCode->TimeScale);
                            }
                    }
                }
            #endif //MEDIAINFO_DEMUX

            Stream_Temp.IsFilled=true;

            if (Config->ParseSpeed<1 && !mdat_Pos.empty() && !Stream_Temp.TimeCode)
            {
                bool File_Offset_Next_IsValid;
                int64u File_Offset_Next;
                if (mdat_Pos_Temp!=mdat_Pos_Max)
                {
                    File_Offset_Next=mdat_Pos_Temp->Offset;
                    File_Offset_Next_IsValid=true;
                }
                else
                {
                    File_Offset_Next=(int64u)-1;
                    File_Offset_Next_IsValid=false;
                }
                mdat_pos mdat_Pos_New;
                for (mdat_Pos_Type* mdat_Pos_Item=&mdat_Pos[0]; mdat_Pos_Item<mdat_Pos_Max; ++mdat_Pos_Item)
                    if (mdat_Pos_Item->StreamID!=(int32u)Element_Code)
                        mdat_Pos_New.push_back(*mdat_Pos_Item);
                mdat_Pos=std::move(mdat_Pos_New);
                std::sort(mdat_Pos.begin(), mdat_Pos.end(), &mdat_pos_sort);
                if (mdat_Pos.empty())
                {
                    mdat_Pos_Temp=nullptr;
                    mdat_Pos_Max=nullptr;
                }
                else
                {
                    mdat_Pos_Temp=&mdat_Pos[0];
                    mdat_Pos_Max=mdat_Pos_Temp+mdat_Pos.size();
                }
                if (File_Offset_Next_IsValid)
                    for (; mdat_Pos_Temp<mdat_Pos_Max; ++mdat_Pos_Temp)
                    {
                        if (mdat_Pos_Temp->Offset>=File_Offset_Next)
                            break;
                    }
                else
                    mdat_Pos_Temp=mdat_Pos_Max;
            }
        }

        //Multiple parsers
        if (Stream_Temp.Parsers.size()>1)
        {
            if (!Stream_Temp.Parsers[Pos]->Status[IsAccepted] && Stream_Temp.Parsers[Pos]->Status[IsFinished])
            {
                delete static_cast<MediaInfoLib::File__Analyze*>(*(Stream_Temp.Parsers.begin()+Pos));
                Stream_Temp.Parsers.erase(Stream_Temp.Parsers.begin()+Pos);
                Pos--;
            }
            else if (Stream_Temp.Parsers[Pos]->Status[IsAccepted])
            {
                File__Analyze* Parser=Stream_Temp.Parsers[Pos];
                for (size_t Pos2=0; Pos2<Stream_Temp.Parsers.size(); Pos2++)
                {
                    if (Pos2!=Pos)
                        delete static_cast<MediaInfoLib::File__Analyze*>(*(Stream_Temp.Parsers.begin()+Pos2));
                }
                Stream_Temp.Parsers_Clear();
                Stream_Temp.Parsers.push_back(Parser);
            }
        }
    }
    if (Element_Size2<Element_Size)
    {
        Element_Offset=Element_Size2;
        Skip_XX(Element_Size-Element_Size2,                     "Data (unsupported)");
    }

    //Next piece of data
    Element_Offset=Element_Size;
    Element_Show();
    if (mdat_Pos_NormalParsing && Config->ParseSpeed<1 && !mdat_Pos_Caption.empty() && (mdat_Pos_Temp==mdat_Pos_Max || mdat_Pos_Temp->Offset+mdat_Pos_Temp->Size>File_Size))
        mdat_ProbeCaption(); //Whatever the reason for the end of the first pass, e.g. a stream never filled or a truncated file
    mdat_StreamJump();
}

//---------------------------------------------------------------------------
void File_Mpeg4::mdat_ProbeCaption()
{
    std::map<int32u, int64u> SamplePos_Next;
    for (auto& Item : mdat_Pos_Caption) //Each stream is still in sample order
    {
        const auto& stsz=Streams[Item.StreamID].stsz;
        auto& SamplePos=SamplePos_Next[Item.StreamID];
        while (SamplePos<stsz.size() && !stsz[(size_t)SamplePos]) //Zero-size samples are not in mdat_Pos
            SamplePos++;
        Item.SamplePos=SamplePos++;
    }
    std::sort(mdat_Pos_Caption.begin(), mdat_Pos_Caption.end(), &mdat_pos_sort);
    const auto CanGoBack=!IsSub && Config->File_IsSeekable_Get();
    std::map<int32u, std::pair<int64u, int64u>> ProbeCaption_Windows; //In sample numbers, per stream
    int64u ProbeCaption_OffsetMin=(int64u)-1;
    int64u ProbeCaption_OffsetEnd=0;
    for (auto& Stream : Streams)
    {
        auto HandleAllContent = Stream.second.IsCaption || (!Stream.second.Parsers.empty() && Stream.second.Parsers.front()->MustExtendParsingDuration);
        const auto NextSample = !HandleAllContent ? mdat_Pos_Caption.end() : std::find_if(mdat_Pos_Caption.begin(), mdat_Pos_Caption.end(), [&](const mdat_Pos_Type& Item) { //A stream entirely parsed is not concerned
            return Item.StreamID==Stream.first && Item.Offset>=Stream.second.ParsedEndOffset && Item.Offset+Item.Size<=File_Size;
        });
        if (!Stream.second.Parsers.empty() && NextSample!=mdat_Pos_Caption.end())
        {
            auto IsContinuing=false;
            int64u ProbeCaption_mdatPos=(int64u)-1;
            int64u ProbeCaption_mdatDur=(int64u)-1;
            const auto FrameCount=(Stream.second.stts_Duration && Stream.second.stts_FrameCount)?Stream.second.stts_FrameCount:SamplePos_Next[Stream.first];
            float FrameRate=0; //Unknown without timing information, it is needed only for time values
            if (Stream.second.stts_Duration && Stream.second.stts_FrameCount && Stream.second.mdhd_TimeScale)
                FrameRate=Stream.second.mdhd_TimeScale/((float)Stream.second.stts_Duration/Stream.second.stts_FrameCount);
            auto Probe=Config->File_ProbeCaption_Get(ParserName);
            switch (Probe.Start_Type) {
                case config_probe_none:
                    ProbeCaption_mdatPos=File_Size;
                    break;
                case config_probe_dur:
                    if (FrameRate)
                        ProbeCaption_mdatPos=float64_int64s(Probe.Start*FrameRate, false);
                    break;
                case config_probe_size:
                    ProbeCaption_mdatPos=Probe.Start<File_Size?(int64u)(((float64)Probe.Start)/File_Size*FrameCount):FrameCount; //File pos is not relevant there
                    break;
                case config_probe_percent:
                    ProbeCaption_mdatPos=FrameCount*Probe.Start/100;
                    break;
            }
            switch (Probe.Duration_Type) {
                case config_probe_none:
                    ProbeCaption_mdatDur=0;
                    break;
                case config_probe_dur:
                    if (FrameRate)
                        ProbeCaption_mdatDur=float64_int64s(Probe.Duration*FrameRate, false);
                    break;
                case config_probe_size:
                    ProbeCaption_mdatDur=Probe.Duration<File_Size?(int64u)(((float64)Probe.Duration)/File_Size*FrameCount):FrameCount; //File pos is not relevant there
                    if (!ProbeCaption_mdatDur && Probe.Duration)
                        ProbeCaption_mdatDur=1;
                    break;
                case config_probe_percent:
                    ProbeCaption_mdatDur=FrameCount*Probe.Duration/100;
                    break;
            }
            if (ProbeCaption_mdatPos!=(int64u)-1 && ProbeCaption_mdatDur!=(int64u)-1)
            {
                //Probe window limited to the stream content, whatever its size
                auto ProbeCaption_mdatPosEnd=ProbeCaption_mdatPos+ProbeCaption_mdatDur;
                if (ProbeCaption_Windows.empty()) //Byte range for the streams without window
                    for (const auto& Item : mdat_Pos_Caption)
                        if (Item.StreamID==Stream.first && Item.SamplePos>=ProbeCaption_mdatPos && Item.SamplePos<ProbeCaption_mdatPosEnd)
                        {
                            if (ProbeCaption_OffsetMin>Item.Offset)
                                ProbeCaption_OffsetMin=Item.Offset;
                            if (ProbeCaption_OffsetEnd<=Item.Offset)
                                ProbeCaption_OffsetEnd=Item.Offset+1;
                        }
                ProbeCaption_Windows[Stream.first]={ProbeCaption_mdatPos, ProbeCaption_mdatPosEnd};
                IsContinuing=NextSample->SamplePos>=ProbeCaption_mdatPos && NextSample->SamplePos<ProbeCaption_mdatPosEnd && (CanGoBack || NextSample->Offset>=File_Offset+Buffer_Offset+Element_Size);
            }
            if (!IsContinuing || Stream.second.Parsers.front()->Status[IsFinished]) //Nothing to reset if no sample is skipped, except for a parser which stopped
                Stream.second.Parsers.front()->Open_Buffer_Unsynch();
        }
        if (!HandleAllContent || !CanGoBack)
            Stream.second.ParsedEndOffset=File_Offset+Buffer_Offset+Element_Size; //Going back is only for the samples of the probed streams
    }
    mdat_Pos_Caption.erase(std::remove_if(mdat_Pos_Caption.begin(), mdat_Pos_Caption.end(), [&](const mdat_Pos_Type& Item) { //Each stream continues after its last parsed sample, the streams may have been filled at different places
        const auto& Stream_Item=Streams[Item.StreamID];
        if (Stream_Item.IsPriorityStream || Item.Offset<Stream_Item.ParsedEndOffset)
            return true;
        const auto Window=ProbeCaption_Windows.find(Item.StreamID);
        if (Window==ProbeCaption_Windows.end())
            return Item.Offset<ProbeCaption_OffsetMin || Item.Offset>=ProbeCaption_OffsetEnd; //Without its own window, a stream is parsed in the byte range of the first window
        return Item.SamplePos<Window->second.first || Item.SamplePos>=Window->second.second;
    }), mdat_Pos_Caption.end());
    if (mdat_Pos_Caption.empty() && mdat_Pos_Temp!=mdat_Pos_Max)
        return; //Nothing to probe, the first pass continues with what remains in a truncated file
    mdat_Pos=std::move(mdat_Pos_Caption);
    mdat_Pos_Caption.clear();
    #if MEDIAINFO_DEMUX
        //Frame position of each stream, it counts the parsed samples and must not ignore the ones which are skipped
        for (auto& Stream : Streams)
        {
            const auto First=std::find_if(mdat_Pos.begin(), mdat_Pos.end(), [&](const mdat_Pos_Type& Item) {
                return Item.StreamID==Stream.first;
            });
            if (First!=mdat_Pos.end())
            {
                Stream.second.stts_FramePos=First->SamplePos;
                Stream.second.stts_Durations_Pos=0;
                while (Stream.second.stts_Durations_Pos<Stream.second.stts_Durations.size() && First->SamplePos>=Stream.second.stts_Durations[Stream.second.stts_Durations_Pos].Pos_End)
                    Stream.second.stts_Durations_Pos++;
            }
        }
    #endif //MEDIAINFO_DEMUX
    if (mdat_Pos.empty())
    {
        mdat_Pos_Temp=nullptr;
        mdat_Pos_Max=nullptr;
    }
    else
    {
        mdat_Pos_Temp=&mdat_Pos[0];
        mdat_Pos_Max=mdat_Pos_Temp+mdat_Pos.size();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::mdat_StreamJump()
{
    #if MEDIAINFO_DEMUX
        if (Config->ParseSpeed>=1 && !mdat_Pos.empty() && !StreamOffset_Jump.empty())
        {
            std::map<int64u, int64u>::iterator StreamOffset_Jump_Temp=StreamOffset_Jump.find(File_Offset+Buffer_Offset+Element_Size);
            if (StreamOffset_Jump_Temp!=StreamOffset_Jump.end())
            {
                if (StreamOffset_Jump_Used.insert(StreamOffset_Jump_Temp->first).second)
                {
                    mdat_Pos_Type ToJump_mdat_Pos_Type;
                    ToJump_mdat_Pos_Type.Offset=StreamOffset_Jump_Temp->second;
                    mdat_pos::iterator ToJump_mdat_Pos_Lower=std::lower_bound(mdat_Pos.begin(), mdat_Pos.end(), ToJump_mdat_Pos_Type);
                    mdat_Pos_Temp=(ToJump_mdat_Pos_Lower!=mdat_Pos.end() && ToJump_mdat_Pos_Lower->Offset==ToJump_mdat_Pos_Type.Offset)?&(*ToJump_mdat_Pos_Lower):mdat_Pos_Max;

                    //Hints, no need to read more than the samples up to the next jump
                    if (File_Buffer_Size_Hint_Pointer && mdat_Pos_Temp<mdat_Pos_Max)
                    {
                        auto mdat_Pos_Last=mdat_Pos_Temp;
                        while (mdat_Pos_Last+1<mdat_Pos_Max && mdat_Pos_Last[1].Offset==mdat_Pos_Last->Offset+mdat_Pos_Last->Size && StreamOffset_Jump.find(mdat_Pos_Last[1].Offset)==StreamOffset_Jump.end())
                            mdat_Pos_Last++;
                        size_t Buffer_Size_Target=(size_t)(mdat_Pos_Last->Offset+mdat_Pos_Last->Size-mdat_Pos_Temp->Offset);
                        if (mdat_Pos_Temp->Offset>=File_Offset+Buffer_Size && mdat_Pos_Temp->Offset<File_Offset+Buffer_Size+128*1024)
                            Buffer_Size_Target+=(size_t)(mdat_Pos_Temp->Offset-(File_Offset+Buffer_Size)); //Small jumps are not real seeks, the bytes before are read too
                        if (Buffer_Size_Target<4*1024)
                            Buffer_Size_Target=4*1024;
                        (*File_Buffer_Size_Hint_Pointer)=Buffer_Size_Target;
                    }
                }
                else
                    StreamOffset_Jump.clear(); //Position reached twice: overlapping chunks, the jumps could loop forever
            }
        }
    #endif // MEDIAINFO_DEMUX

    //Finding right file offset
    int64u ToJump=File_Size;
    if (!mdat_Pos_ToParseInPriority_StreamIDs_ToRemove.empty())
    {
        int32u StreamIDNext=mdat_Pos_ToParseInPriority_StreamIDs_ToRemove[mdat_Pos_ToParseInPriority_StreamIDs_ToRemove.size()-1];
        while (mdat_Pos_Temp!=mdat_Pos_Max && mdat_Pos_Temp->StreamID!=StreamIDNext)
            mdat_Pos_Temp++;
    }
    if (!mdat_Pos.empty() && mdat_Pos_Temp!=mdat_Pos_Max)
        ToJump=mdat_Pos_Temp->Offset;
    if (ToJump>File_Size)
        ToJump=File_Size;
    if (ToJump!=File_Offset+Buffer_Offset+Element_Size)
    {
        if (!Status[IsAccepted])
            Data_Accept("MPEG-4");
        Data_GoTo(ToJump, "MPEG-4"); //Not just after
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta()
{
    NAME_VERSION_FLAG("Metadata", 0);

    idat_items.clear();
    meta_idat_Buffer.clear();
    meta_iref_IsParsed=false;
    meta_iprp_SkippedItems.clear();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_idat()
{
    Element_Name("Item data");

    if (idat_items.empty())
    {
        //Item locations are not yet known, parsing is done after iloc
        meta_idat_Buffer.assign(Buffer+Buffer_Offset, Buffer+Buffer_Offset+(size_t)Element_Size);
        Skip_XX(Element_Size,                                   "(Waiting, need iloc atom)");
        return;
    }

    for (const auto& item : idat_items) {
        const auto Stream_Item = Streams.find(item.first);
        if (Stream_Item == Streams.end() || item.second.offset > Element_Size || item.second.length > Element_Size - item.second.offset)
            continue;
        for (auto Parser : Stream_Item->second.Parsers) {
            Element_Begin1(Ztring().From_Number(item.first));
            Element_Offset = item.second.offset;
            Open_Buffer_Continue(Parser, (size_t)item.second.length);
            Open_Buffer_Finalize(Parser);
            Element_End0();
        }
    }

    idat_items.clear();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_grpl()
{
    Element_Name("Groups List");
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_grpl_xxxx()
{
    switch (Element_Code)
    {
        case 0x616C7472: Element_Name("Alternative To Each Other"); break; //altr
        case 0x73746572: Element_Name("Stereo Pair"); break; //ster
    }
    VERSION_FLAG(0);

    //Parsing
    int32u num_entities_in_group;
    Skip_B4(                                                    "group_id");
    Get_B4 (num_entities_in_group,                              "num_entities_in_group");
    Loop_CheckValue(num_entities_in_group, 4, "num_entities_in_group");
    for (int16u i=0; i<num_entities_in_group; i++)
        Skip_B4(                                                "entity_id");
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iinf()
{
    NAME_VERSION_FLAG("Item Information", 1);

    //Parsing
    int32u entry_count;
    if (Version == 0)
    {
        int16u entry_count16;
        Get_B2 (entry_count16,                                  "entry-count");
        entry_count=entry_count16;
    }
    else
        Get_B4 (entry_count,                                    "entry-count");

    FILLING_BEGIN();
        //Items are video streams during parsing, reserving them avoids copies of all the existing streams when a new one is added
        if (entry_count<=0x10000)
        {
            (*File__Base::Stream)[Stream_Video].reserve((*File__Base::Stream)[Stream_Video].size()+entry_count);
            (*File__Base::Stream_More)[Stream_Video].reserve((*File__Base::Stream_More)[Stream_Video].size()+entry_count);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
#define META_CREATESTREAM() \
    stream& Current=Streams[moov_trak_tkhd_TrackID]; \
    if (Current.StreamKind!=Stream_Video) \
        meta_CreateStream(); \
    else \
    { \
        StreamKind_Last=Stream_Video; \
        StreamPos_Last=Current.StreamPos; \
    } \

//---------------------------------------------------------------------------
void File_Mpeg4::meta_CreateStream()
{
    //Item stream, created only when it is needed (e.g. not for the tiles hidden by their grid)
    stream& Current=Streams[moov_trak_tkhd_TrackID];
    Stream_Prepare(Stream_Video);
    Current.StreamKind=Stream_Video;
    Current.StreamPos=StreamPos_Last;
    Current.IsEnabled=(meta_pitm_item_ID==(int32u)-1 || meta_pitm_item_ID==moov_trak_tkhd_TrackID)?true:false;
    Current.IsImage=true;
    Fill(StreamKind_Last, StreamPos_Last, General_ID, moov_trak_tkhd_TrackID, 10, true);
    meta_iinf_infe_Fill();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iinf_infe_Fill()
{
    //Item information in the item stream
    const stream& Current=Streams[moov_trak_tkhd_TrackID];
    if (Current.infe_Format)
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), Current.infe_Format);
    else if (Current.infe_item_type)
        CodecID_Fill(Ztring().From_CC4(Current.infe_item_type), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
    if (Current.infe_IsEncrypted)
        Fill(StreamKind_Last, StreamPos_Last, "Encrypted", "Yes");
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iinf_infe()
{
    NAME_VERSION_FLAG("Item Information Entry", 3);
    if (Version < 2)
        return;

    //Parsing
    int32u item_ID, item_type;
    int16u protection_index;
    string content_type;
    Get_B4_DEPENDOFVERSION(3, item_ID,                          "item_ID"); Element_Info1("item_ID " + std::to_string(item_ID));
    Get_B2 (protection_index,                                   "protection_index");
    Get_C4 (item_type,                                          "item_type"); Element_Info1(Ztring().From_CC4(item_type));
    Skip_NulString(                                             "item_name");
    switch (item_type)
    {
        case 0x6D696D65:    // mime
                            Get_String(SizeUpTo0(), content_type, "content_type");
                            Skip_B1(                            "zero");
                            if (Element_Offset<Element_Size)
                                Skip_NulString(                 "content_encoding");
                            break;
        case 0x75726920:    // uri
                            Skip_NulString(                     "item_uri_type");
                            break;
    }
    
    FILLING_BEGIN();
        moov_trak_tkhd_TrackID=item_ID;
        const char* Format=NULL;
        bool Skip=false;
        switch (item_type)
        {
            case 0x45786966:    // Exif
                                {
                                #if defined(MEDIAINFO_EXIF_YES)
                                auto Parser = new File_Exif();
                                Parser->FromHeif = true;
                                Open_Buffer_Init(Parser);
                                auto& Stream = Streams[item_ID];
                                Stream.Parsers.push_back(Parser);
                                Stream.StreamKind = Stream_General;
                                Stream.StreamPos = 0;
                                Stream.Tags_Format = Tags_Exif;
                                mdat_MustParse = true;
                                #endif
                                Skip = true;
                                break;
                                }
            //case 0x68767431:    // hvt1 --> image tile TODO
            case 0x6D696D65:    // mime
                                #if defined(MEDIAINFO_XMP_YES)
                                if (content_type == "application/rdf+xml") {
                                    auto Parser = new File_Xmp();
                                    Open_Buffer_Init(Parser);
                                    auto& Stream = Streams[item_ID];
                                    Stream.Parsers.push_back(Parser);
                                    Stream.StreamKind = Stream_General;
                                    Stream.StreamPos = 0;
                                    Stream.Tags_Format = Tags_Xmp;
                                    mdat_MustParse = true;
                                    Skip = true;
                                    break;
                                }
                                #endif
                                [[fallthrough]];
            case 0x75726920:    // uri
                                Skip=true; // Currently not supported
                                break;
            case 0x64696D67:    // dimg
                                Format="Derived Image";
                                break;
            case 0x67726964:    // grid
                                Format="Grid";
                                break;
            case 0x6964656E:    // iden
                                Format="Identity";
                                break;
            case 0x696F766C:    // iovl
                                Format="Image Overlay";
                                break;
            case 0x746D6170:    // tmap
                                {
                                Format = "ISO 21496-1 Gain map metadata";
                                auto Parser = new File_GainMap();
                                Parser->fromAvif = true;
                                Parser->StreamKind = Stream_Video; //Item stream kind before its conversion to image
                                Open_Buffer_Init(Parser);
                                Streams[item_ID].Parsers.push_back(Parser); //Data is in idat or in mdat
                                if (idat_items.find(item_ID) == idat_items.end())
                                    mdat_MustParse = true;
                                break;
                                }
            case 0x69743335:    // it35
                                {
                                #if defined(MEDIAINFO_T35_YES)
                                auto Parser=new File_T35(nullptr);
                                Parser->IsMetadataTrackOrItem=true;
                                Open_Buffer_Init(Parser);
                                Streams[item_ID].Parsers.push_back(Parser); //Data is in idat or in mdat
                                if (idat_items.find(item_ID)==idat_items.end())
                                    mdat_MustParse=true;
                                #endif //defined(MEDIAINFO_T35_YES)
                                Streams[item_ID].infe_item_type=item_type; //For the item references
                                Skip=true;
                                break;
                                }
        }
        if (!Skip)
        {
            //The item stream is created when it is needed
            stream& Current=Streams[item_ID];
            Current.IsImage=true;
            Current.infe_item_type=item_type;
            Current.infe_Format=Format;
            Current.infe_IsEncrypted=protection_index?true:false;
            if (Current.StreamKind==Stream_Video) //Already created for an item property
            {
                StreamKind_Last=Stream_Video;
                StreamPos_Last=Current.StreamPos;
                meta_iinf_infe_Fill();
            }
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iloc()
{
    NAME_VERSION_FLAG("Item Location", 1);

    //Parsing
    int16u item_count;
    int8u  offset_size, length_size, base_offset_size, index_size;
    BS_Begin();
    Get_S1 (4, offset_size,                                     "offset_size");
    Get_S1 (4, length_size,                                     "length_size");
    Get_S1 (4, base_offset_size,                                "base_offset_size");
    if (Version)
        Get_S1 (4, index_size,                                  "index_size");
    else
    {
        Skip_S1(4,                                              "reserved");
        index_size=0;
    }
    Get_S2 (16, item_count,                                     "item_count");

    // TODO: Conformance errors?
    // Validate sizes. Specification allows 0, 4 or 8 only.
    if (offset_size > 8) {
        Trusted_IsNot("Invalid offset_size");
        BS_End();
        return;
    }
    if (length_size > 8) {
        Trusted_IsNot("Invalid length_size");
        BS_End();
        return;
    }
    if (base_offset_size > 8) {
        Trusted_IsNot("Invalid base_offset_size");
        BS_End();
        return;
    }
    if (index_size > 8) {
        Trusted_IsNot("Invalid index_size");
        BS_End();
        return;
    }

    offset_size*=8;
    length_size*=8;
    base_offset_size*=8;
    index_size*=8;
    Loop_CheckValue(item_count, 6, "item_count");
    for (int16u i=0; i<item_count; i++)
    {
        Element_Begin1("item");
        int64u base_offset;
        int16u item_ID, extent_count;
        int8u construction_method{};
        Get_S2 (16, item_ID,                                    "item_ID"); Element_Info1("item_ID " + std::to_string(item_ID));
        if (Version)
        {
            Skip_S2(12,                                         "reserved");
            Get_S1 ( 4, construction_method,                    "construction_method");
        }
        Skip_S2(16,                                             "data_reference_index");
        Get_S8 (base_offset_size, base_offset,                  "base_offset");
        Get_S2 (16, extent_count,                               "extent_count");
        Loop_CheckValue_BS(extent_count, index_size + offset_size + length_size, "extent_count");
        for (int16u j=0; j< extent_count; j++)
        {
            Element_Begin1("extent");
            if (index_size)
                Skip_BS(index_size,                             "extent_index");
            if (offset_size)
            {
                int64u extent_offset;
                Get_S8 (offset_size, extent_offset,             "extent_offset");

                FILLING_BEGIN();
                    if (construction_method == 1)
                        idat_items[item_ID].offset = base_offset + extent_offset;
                    else
                        Streams[item_ID].stco.push_back(base_offset + extent_offset);
                FILLING_END();
            }
            if (length_size)
            {
                int64u extent_length;
                Get_S8 (length_size, extent_length,             "extent_length");

                FILLING_BEGIN();
                    if (construction_method == 1)
                        idat_items[item_ID].length = extent_length;

                    Streams[item_ID].stsz_StreamSize+=extent_length;
                    Streams[item_ID].stsz_Sample_Size=extent_length;
                    Streams[item_ID].stsc.push_back({1, 1});
                FILLING_END();
            }
            Element_End0();
        }
        Element_End0();
    }
    BS_End();

    //Item data, if idat was before iloc
    if (!meta_idat_Buffer.empty())
    {
        if (!idat_items.empty())
        {
            const int8u* Buffer_Save=Buffer;
            size_t Buffer_Offset_Save=Buffer_Offset;
            size_t Buffer_Size_Save=Buffer_Size;
            int64u Element_Size_Save=Element_Size;
            Buffer=meta_idat_Buffer.data();
            Buffer_Offset=0;
            Buffer_Size=meta_idat_Buffer.size(); //The bytes after the end of the copy are not readable
            Element_Offset=0;
            Element_Size=meta_idat_Buffer.size();
            Element_Begin0();
            meta_idat();
            Element_End0();
            Buffer=Buffer_Save;
            Buffer_Offset=Buffer_Offset_Save;
            Buffer_Size=Buffer_Size_Save;
            Element_Offset=Element_Size_Save;
            Element_Size=Element_Size_Save;
        }
        meta_idat_Buffer.clear();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp()
{
    Element_Name("Item Property");

    meta_iprp_ipma_Entries.clear();
    meta_iprp_ipma_Items.clear();
    delete[] meta_iprp_ipco_Buffer;
    meta_iprp_ipco_Buffer=NULL;
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco()
{
    Element_Name("Item Property Container");

    if (meta_iprp_ipma_Entries.empty())
    {
        #if MEDIAINFO_TRACE
        meta_iprp_ipco_File_Offset=File_Offset+Buffer_Offset-8;
        #endif
        meta_iprp_ipco_Buffer_Size=(size_t)Element_Size;
        delete[] meta_iprp_ipco_Buffer; //A previous container still waiting
        meta_iprp_ipco_Buffer=new int8u[meta_iprp_ipco_Buffer_Size];
        memcpy(meta_iprp_ipco_Buffer, Buffer+Buffer_Offset, meta_iprp_ipco_Buffer_Size);

        Skip_XX(Element_Size,                                   "(Waiting, need ipma atom)");
    }
    else
        meta_iprp_ipco_Buffer_Size=0; //Used as property index
}

//---------------------------------------------------------------------------
#define FILLING_BEGIN_IPCO() \
    { \
        FILLING_BEGIN(); \
            if (meta_iprp_ipco_Buffer_Size<meta_iprp_ipma_Entries.size()) \
            { \
                std::vector<int32u>& Entry=meta_iprp_ipma_Entries[meta_iprp_ipco_Buffer_Size]; \
                size_t Entry_Size=Entry.size(); \
                int64u Element_Offset_Save=Element_Offset; \
                int64u Element_Code_Save=Element_Code; \
                for (size_t i=0; i<Entry_Size; i++) \
                { \
                    if (meta_iprp_SkippedItems.find(Entry[i])!=meta_iprp_SkippedItems.end()) \
                        continue; \
                    moov_trak_tkhd_TrackID=Entry[i]; \
                    META_CREATESTREAM(); \
                    Element_Offset=Element_Offset_Save; \
                    Element_Code=Element_Code_Save; \

#define FILLING_END_IPCO() \
                } \
            }\
        FILLING_END(); \
        meta_iprp_ipco_Buffer_Size++; \
    } \

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_av1C()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_Pos=0;
        moov_trak_mdia_minf_stbl_stsd_xxxx_av1C();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_av2C()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_Pos=0;
        moov_trak_mdia_minf_stbl_stsd_xxxx_av2C();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
static const char* Mpeg4_auxC_Type(const string& aux_type)
{
    if (aux_type=="urn:mpeg:mpegB:cicp:systems:auxiliary:alpha"
     || aux_type=="urn:mpeg:hevc:2015:auxid:1")
        return "Alpha";
    if (aux_type=="urn:mpeg:mpegB:cicp:systems:auxiliary:depth"
     || aux_type=="urn:mpeg:hevc:2015:auxid:2")
        return "Depth";
    if (aux_type=="urn:com:apple:photo:2020:aux:hdrgainmap")
        return "Gain map";
    return nullptr;
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_auxC()
{
    NAME_VERSION_FLAG("Image Properties for Auxiliary Images", 0);

    //Parsing
    string aux_type;
    if (!Version)
    {
        Get_String(SizeUpTo0(), aux_type,                       "aux_type"); Param_Info1C(Mpeg4_auxC_Type(aux_type), Mpeg4_auxC_Type(aux_type));
        if (Element_Offset<Element_Size)
            Skip_B1(                                            "zero");
        if (Element_Offset<Element_Size)
            Skip_XX(Element_Size-Element_Offset,                "aux_subtype");
    }

    FILLING_BEGIN_IPCO();
        if (!aux_type.empty())
        {
            const char* Type=Mpeg4_auxC_Type(aux_type);
            Streams[moov_trak_tkhd_TrackID].Infos["Type"].From_UTF8(Type?Type:aux_type.c_str());
        }
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_avcC()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_Pos=0;
        moov_trak_mdia_minf_stbl_stsd_xxxx_avcC();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_clap()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_xxxx_clap();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_clli()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_xxxx_clli();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_colr()
{
    #if defined(MEDIAINFO_ICC_YES)
        if (Element_Size>4 && (BigEndian2int32u(Buffer+Buffer_Offset)==Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_prof || BigEndian2int32u(Buffer+Buffer_Offset)==Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_rICC))
        {
            //ICC profile, parsed once for all the items using it
            Element_Name("Color Parameter");
            Skip_C4(                                            "Color parameter type");
            File_Icc ICC_Parser;
            ICC_Parser.StreamKind=Stream_Video;
            ICC_Parser.IsAdditional=true;
            Open_Buffer_Init(&ICC_Parser);
            Open_Buffer_Continue(&ICC_Parser);
            Open_Buffer_Finalize(&ICC_Parser);
            FILLING_BEGIN_IPCO();
                auto& Item=Streams[moov_trak_tkhd_TrackID];
                if (!Item.Icc_IsPresent) //Using only the first one met
                {
                    Item.Icc_IsPresent=true;
                    Item.Icc_Gamma_IsPresent=ICC_Parser.Count_Get(Stream_Video) && !ICC_Parser.Retrieve_IsEmpty(Stream_Video, 0, "Gamma");
                    Merge(ICC_Parser, Stream_Video, 0, StreamPos_Last);
                }
            FILLING_END_IPCO();
            return;
        }
    #endif
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_xxxx_colr();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_hvcC()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_Pos=0;
        moov_trak_mdia_minf_stbl_stsz_Pos=0;
        moov_trak_mdia_minf_stbl_stsd_xxxx_hvcC();
        auto& Parsers=Streams[moov_trak_tkhd_TrackID].Parsers;
        for (auto& Parser : Parsers) {
            Finish(Parser);
        }
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_vvcC()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_Pos=0;
        moov_trak_mdia_minf_stbl_stsd_xxxx_vvcC();
        for (auto& Parser : Streams[moov_trak_tkhd_TrackID].Parsers)
            Finish(Parser);
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
// Transformative properties are applied in their association order
static void meta_iprp_Transform_Add(std::map<size_t, int8u>& Transforms, const std::vector<int16u>& Properties, size_t Property_Pos, int8u Transform)
{
    const auto Position=std::find(Properties.begin(), Properties.end(), Property_Pos+1)-Properties.begin();
    Transforms[(size_t)Position]=Transform;
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_imir()
{
    Element_Name("ImageMirror");

    //Parsing
    bool axis;
    BS_Begin();
    Skip_S1(7,                                                  "reserved");
    Get_SB (axis,                                               "axis");
    BS_End();

    FILLING_BEGIN_IPCO();
        meta_iprp_Transform_Add(Current.Transforms, meta_iprp_ipma_Items[moov_trak_tkhd_TrackID], meta_iprp_ipco_Buffer_Size, axis?4:6); //Left and right exchanged, or top and bottom exchanged (180 degrees then left and right exchanged)
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_irot()
{
    Element_Name("Image Rotation");

    //Parsing
    int8u angle;
    BS_Begin();
    Skip_S1(6,                                                  "reserved");
    Get_S1 (2, angle,                                           "angle");
    BS_End();

    FILLING_BEGIN_IPCO();
        Current.irot_Found=true;
        meta_iprp_Transform_Add(Current.Transforms, meta_iprp_ipma_Items[moov_trak_tkhd_TrackID], meta_iprp_ipco_Buffer_Size, (4-angle)&3); //Anticlockwise to clockwise
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_ispe()
{
    NAME_VERSION_FLAG("Image Spatial Extents", 0);

    //Parsing
    int32u image_width=0, image_height=0;
    if (!Version)
    {
        Get_B4 (image_width,                                    "image_width");
        Get_B4 (image_height,                                   "image_height");
    }

    FILLING_BEGIN_IPCO();
        if (image_width)
            Fill(Stream_Video, StreamPos_Last, Video_Width, image_width, 10, true);
        if (image_height)
            Fill(Stream_Video, StreamPos_Last, Video_Height, image_height, 10, true);
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_lsel()
{
    Element_Name("Layer Selector");

    //Parsing
    Skip_B2(                                                    "layer_id");

    meta_iprp_ipco_Buffer_Size++; //Property index
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_mdcv()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_pasp()
{
    FILLING_BEGIN_IPCO();
        moov_trak_mdia_minf_stbl_stsd_xxxx_pasp();
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
//Common to the item property and to the box of a sample entry, returns the bit depth of all the channels (0 if they differ)
int8u File_Mpeg4::PixelInformation(int32u Flags)
{
    //Parsing
    int8u num_channels;
    Get_B1 (num_channels,                                       "num_channels");

    set<int8u> bits_per_channel_List;
    Loop_CheckValue(num_channels, 1, "num_channels");
    for (int8u Pos=0; Pos<num_channels; Pos++)
    {
        int8u bits_per_channel;
        Get_B1 (bits_per_channel,                               "bits_per_channel");
        bits_per_channel_List.insert(bits_per_channel);
    }
    if (Flags&1) //Description of each channel
    {
        for (int8u Pos=0; Pos<num_channels; Pos++)
        {
            Element_Begin1("channel");
            bool subsampling_flag, channel_label_flag;
            BS_Begin();
            Skip_S1(3,                                          "channel_idc");
            Skip_SB(                                            "reserved");
            Skip_S1(2,                                          "component_format");
            Get_SB (   subsampling_flag,                        "subsampling_flag");
            Get_SB (   channel_label_flag,                      "channel_label_flag");
            if (subsampling_flag)
            {
                Skip_S1(4,                                      "subsampling_type");
                Skip_S1(4,                                      "subsampling_location");
            }
            BS_End();
            if (channel_label_flag)
            {
                Skip_UTF8(SizeUpTo0(),                          "channel_label");
                Skip_B1(                                        "zero");
            }
            Element_End0();
        }
    }

    return bits_per_channel_List.size()==1?*bits_per_channel_List.begin():0;
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_pixi()
{
    NAME_VERSION_FLAG("Pixel Information", 0);

    //Parsing
    auto BitDepth=PixelInformation(Flags);

    FILLING_BEGIN_IPCO();
        if (BitDepth)
        {
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_BitDepth), BitDepth);
            Streams[moov_trak_tkhd_TrackID].pixi_BitDepth=BitDepth;
        }
    FILLING_END_IPCO();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_rloc()
{
    NAME_VERSION_FLAG("Relative Location", 0);

    //Parsing
    if (!Version)
    {
        Skip_B4(                                                "horizontal_offset");
        Skip_B4(                                                "vertical_offset");
    }

    meta_iprp_ipco_Buffer_Size++; //Property index
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipco_xxxx()
{
    //Parsing
    Skip_XX(Element_Size,                                       "Unknown");

    meta_iprp_ipco_Buffer_Size++; //Property index
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iprp_ipma()
{
    NAME_VERSION_FLAG("Item Property Association", 1);

    //Parsing
    int32u entry_count;
    Get_B4 (entry_count,                                        "entry-count");

    Loop_CheckValue(entry_count, 2, "entry-count");
    for (int32u Pos=0; Pos<entry_count; Pos++)
    {
        Element_Begin1("entry");
        int32u item_ID;
        int8u association_count;
        if (Version<1)
        {
            int16u item_ID2;
            Get_B2 (item_ID2,                                  "item_ID");
            item_ID=item_ID2;
        }
        else
            Get_B4 (item_ID,                                    "item_ID");
        Get_B1 (association_count,                              "association_count");
        Loop_CheckValue(association_count, 1 + (Flags & 1), "association_count");
        for (int8u j=0; j<association_count; j++)
        {
            Element_Begin1("association");
            int16u property_index;
            BS_Begin();
            bool essential;
            Get_SB(essential,                                   "essential");
            Get_S2 ((Flags&1)?15:7, property_index,             "property_index");
            BS_End();
            Element_End0();
            if (property_index)
            {
                if ((size_t)property_index-1>=meta_iprp_ipma_Entries.size())
                    meta_iprp_ipma_Entries.resize(property_index);
                std::vector<int32u>& Entry=meta_iprp_ipma_Entries[property_index-1];
                if (find(Entry.begin(), Entry.end(), item_ID)==Entry.end())
                    Entry.push_back(item_ID);
                meta_iprp_ipma_Items[item_ID].push_back(property_index);
            }
        }
        Element_End0();
    }

    FILLING_BEGIN();
        //HEIF tiles hidden by their grid don't need their properties, if the item references and the primary item are already known
        meta_iprp_SkippedItems.clear();
        if (meta_iref_IsParsed && meta_pitm_item_ID!=(int32u)-1)
        {
            grids Grids;
            Streams_Finish_Grid_Prepare(Grids);
            meta_iprp_SkippedItems=std::move(Grids.SkippedTiles);
        }
    FILLING_END();

    if (meta_iprp_ipco_Buffer)
    {
        Element_End0();
        const int8u* Buffer_Save=Buffer;
        size_t Buffer_Offset_Save=Buffer_Offset;
        size_t Buffer_Size_Save=Buffer_Size;
        int8u* Buffer_Temp_Save=Buffer_Temp;
        size_t Buffer_Temp_Size_Save=Buffer_Temp_Size;
        size_t Buffer_Temp_Size_Max_Save=Buffer_Temp_Size_Max;
        int64u File_Offset_Save=File_Offset;
        int64u Element_Size_Save=Element_Size;
        Buffer=meta_iprp_ipco_Buffer;
        Buffer_Offset=0;
        Buffer_Size=meta_iprp_ipco_Buffer_Size;
        Buffer_Temp=nullptr;
        Buffer_Temp_Size=0;
        Buffer_Temp_Size_Max=0;
        File_Offset=0;
        Element_Offset=0;
        Element_Size=Buffer_Size;
        Element_Begin1("Item Property Container (parsing)");
        Element[Element_Level].Code=Elements::meta_iprp_ipco;
        meta_iprp_ipco_Buffer_Size=0;
        Open_Buffer_Continue(Buffer, Buffer_Size);
        Element_End0();
        Buffer=Buffer_Save;
        Buffer_Offset=Buffer_Offset_Save;
        Buffer_Size=Buffer_Size_Save;
        File_Offset=File_Offset_Save;
        Element_Offset=Element_Size_Save;
        Element_Size=Element_Size_Save;
        delete[] Buffer_Temp; //Data kept by the parsing of the properties when a property is bigger than the container
        Buffer_Temp=Buffer_Temp_Save;
        Buffer_Temp_Size=Buffer_Temp_Size_Save;
        Buffer_Temp_Size_Max=Buffer_Temp_Size_Max_Save;
        delete[] meta_iprp_ipco_Buffer; meta_iprp_ipco_Buffer=NULL;
        Element_Begin0();
        Element[Element_Level].Code=Elements::meta_iprp_ipma;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iref()
{
    NAME_VERSION_FLAG("Item Reference", 1);
    Version_Temp=Version;
    meta_iref_IsParsed=true;
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_iref_xxxx()
{
    const char* From;
    const char* To;
    switch (Element_Code)
    {
        case 0x6175786C: Element_Name("Auxiliary"); From="Auxiliary"; To="Auxiliary for"; break; //auxl
        case 0x63647363: Element_Name("Content Describes"); From="Describes"; To="Describes for"; break; //cdsc
        case 0x64696D67: Element_Name("Derived Image"); From="Derived"; To="Derived from"; break; //dimg
        case 0x696C6F63: Element_Name("Item Location"); From="Location"; To="Location for"; break; //iloc
        case 0x74686D62: Element_Name("Thumbnails"); From="Thumbnail"; To="Thumbnail for"; break; //thmb
        default: From="Reference"; To="Reference for"; 
    }

    //Parsing
    int32u Version=Version_Temp;
    int32u from_item_ID;
    int16u ref_count;
    Get_B4_DEPENDOFVERSION(1, from_item_ID,                     "from_item_ID");
    Get_B2 (ref_count,                                          "ref_count");
    Loop_CheckValue(ref_count, Version < 1 ? 2 : 4, "ref_count");
    for (int16u i=0; i<ref_count; i++)
    {
        int32u to_item_ID;
        Get_B4_DEPENDOFVERSION(1, to_item_ID,                   "to_item_ID");
        if (Element_Code==0x63647363 && Streams[from_item_ID].infe_item_type==0x69743335) //cdsc of an ITU-T T.35 metadata item, merged in the item it describes as for the metadata tracks
        {
            Streams[to_item_ID].Meta.push_back(from_item_ID);
            Streams[from_item_ID].MetaFor.push_back(to_item_ID);
            continue;
        }
        Streams[from_item_ID].Infos_List[To].push_back(to_item_ID);
        Streams[to_item_ID].Infos_List[From].push_back(from_item_ID);
        if (Element_Code==0x64696D67) //dimg
            Streams[from_item_ID].iref_dimg.push_back(to_item_ID);
    }

    FILLING_BEGIN();
        if (Element_Code==0x74686D62) //thmb
            Streams[from_item_ID].Infos["Type"].From_UTF8("Thumbnail");
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::meta_pitm()
{
    NAME_VERSION_FLAG("Primary Item Reference", 1);

    //Parsing
    int32u item_ID;
    Get_B4_DEPENDOFVERSION(1, item_ID,                          "item_ID");

    FILLING_BEGIN();
        meta_pitm_item_ID=item_ID;
        for (streams::iterator Temp=Streams.begin(); Temp!=Streams.end(); ++Temp)
            if (Temp->first!=item_ID)
                Temp->second.IsEnabled=false;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::mfra()
{
    Element_Name("Movie Fragment Random Access");
}

//---------------------------------------------------------------------------
void File_Mpeg4::mfra_mfro()
{
    NAME_VERSION_FLAG("Movie Fragment Random Access Offset", 0);

    //Parsing
    Skip_B4(                                                    "size");
}

//---------------------------------------------------------------------------
void File_Mpeg4::mfra_tfra()
{
    NAME_VERSION_FLAG("Track Fragment Random Access", 1);

    //Parsing
    int32u number_of_entry;
    int8u length_size_of_traf_num, length_size_of_trun_num, length_size_of_sample_num;
    Skip_B4(                                                    "track_ID");
    BS_Begin();
    Skip_S4(26,                                                 "reserved");
    Get_S1 (2, length_size_of_traf_num,                         "length_size_of_traf_num");
    Get_S1 (2, length_size_of_trun_num,                         "length_size_of_trun_num");
    Get_S1 (2, length_size_of_sample_num,                       "length_size_of_sample_num");
    BS_End();
    Get_B4(number_of_entry,                                     "number_of_entry");
    Loop_CheckValue(number_of_entry, (Version==1?16:8)+length_size_of_traf_num+length_size_of_trun_num+length_size_of_sample_num+3, "number_of_entry");
    for(int32u Pos=0; Pos<number_of_entry; Pos++)
    {
        Element_Begin1("entry");
        int64u time, moof_offset;
        Get_B_DEPENDOFVERSION(time,                             "time");
        Get_B_DEPENDOFVERSION(moof_offset,                      "moof_offset");
        switch (length_size_of_traf_num)
        {
            case 0 : Skip_B1(                                   "traf_number"); break;
            case 1 : Skip_B2(                                   "traf_number"); break;
            case 2 : Skip_B3(                                   "traf_number"); break;
            case 3 : Skip_B4(                                   "traf_number"); break;
            default: ;
        }
        switch (length_size_of_trun_num)
        {
            case 0 : Skip_B1(                                   "trun_num"); break;
            case 1 : Skip_B2(                                   "trun_num"); break;
            case 2 : Skip_B3(                                   "trun_num"); break;
            case 3 : Skip_B4(                                   "trun_num"); break;
            default: ;
        }
        switch (length_size_of_sample_num)
        {
            case 0 : Skip_B1(                                   "sample_num"); break;
            case 1 : Skip_B2(                                   "sample_num"); break;
            case 2 : Skip_B3(                                   "sample_num"); break;
            case 3 : Skip_B4(                                   "sample_num"); break;
            default: ;
        }
        Element_End0();
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Mpeg4_mini_chroma_subsampling[4]=
{
    "4:0:0",
    "4:2:0",
    "4:2:2",
    "4:4:4",
};
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
template<typename F>
void File_Mpeg4::mini_Chunk(const char* Name, int64u Size, F Parse)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    if (!Size)
        return;

    //Parsing the chunk as a complete element
    Element_Begin1(Name);
    size_t Buffer_Offset_Save=Buffer_Offset;
    int64u Element_Offset_Save=Element_Offset;
    int64u Element_Size_Save=Element_Size;
    Buffer_Offset+=(size_t)Element_Offset;
    Element_Offset=0;
    Element_Size=Size;
    Parse();
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Data");
    Buffer_Offset=Buffer_Offset_Save;
    Element_Offset=Element_Offset_Save+Size;
    Element_Size=Element_Size_Save;
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Mpeg4::mini()
{
    Element_Name("Minimized Image");

    //Parsing
    Ztring MaxCLL, MaxFALL, MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance;
    Ztring tmap_MaxCLL, tmap_MaxFALL, tmap_MasteringDisplay_ColorPrimaries, tmap_MasteringDisplay_Luminance;
    int32u width, height, gainmap_width=0, gainmap_height=0, infe_type=0x61763031, codec_config_type=0x61763143; //av01, av1C
    int32u main_item_codec_config_size, main_item_data_size, alpha_item_codec_config_size=0, alpha_item_data_size=0;
    int32u gainmap_item_codec_config_size=0, gainmap_item_data_size=0, gainmap_metadata_size=0;
    int32u icc_data_size=0, tmap_icc_data_size=0, exif_data_size=0, xmp_data_size=0;
    int8u version, chroma_subsampling, orientation, bit_depth=8, colour_primaries, transfer_characteristics, matrix_coefficients;
    int8u gainmap_matrix_coefficients=2, gainmap_chroma_subsampling=0, gainmap_bit_depth=8;
    int8u tmap_colour_primaries=1, tmap_transfer_characteristics=13, tmap_matrix_coefficients=6; //Values if not explicit
    bool explicit_codec_types_flag, float_flag, full_range_flag, alpha_flag, explicit_cicp_flag, hdr_flag, icc_flag, exif_flag, xmp_flag;
    bool large_dimensions_flag, alpha_is_premultiplied=false, gainmap_flag=false, gainmap_full_range_flag=false;
    bool tmap_icc_flag=false, tmap_explicit_cicp_flag=false, tmap_full_range_flag=true;
    bool large_metadata_flag=false, large_codec_config_flag, large_item_data_flag, exif_xmp_compressed_flag=false;
    BS_Begin();
    Get_S1 (2, version,                                         "version");
    if (version)
    {
        BS_End();
        Skip_XX(Element_Size-Element_Offset,                    "Unknown");
        return;
    }
    Element_Begin1("Flags");
    Get_SB (explicit_codec_types_flag,                          "explicit_codec_types_flag");
    Get_SB (float_flag,                                         "float_flag");
    Get_SB (full_range_flag,                                    "full_range_flag");
    Get_SB (alpha_flag,                                         "alpha_flag");
    Get_SB (explicit_cicp_flag,                                 "explicit_cicp_flag");
    Get_SB (hdr_flag,                                           "hdr_flag");
    Get_SB (icc_flag,                                           "icc_flag");
    Get_SB (exif_flag,                                          "exif_flag");
    Get_SB (xmp_flag,                                           "xmp_flag");
    Get_S1 (2, chroma_subsampling,                              "chroma_subsampling"); Param_Info1(Mpeg4_mini_chroma_subsampling[chroma_subsampling]);
    Get_S1 (3, orientation,                                     "orientation_minus1"); orientation++; Param_Info1(orientation);
    Element_End0();
    Element_Begin1("Spatial extents");
    Get_SB (large_dimensions_flag,                              "large_dimensions_flag");
    Get_S4 (large_dimensions_flag?15:7, width,                  "width_minus1"); width++; Param_Info2(width, " pixels");
    Get_S4 (large_dimensions_flag?15:7, height,                 "height_minus1"); height++; Param_Info2(height, " pixels");
    Element_End0();
    Element_Begin1("Pixel information");
    if (chroma_subsampling==1 || chroma_subsampling==2)
        Skip_SB(                                                "chroma_is_horizontally_centered");
    if (chroma_subsampling==1)
        Skip_SB(                                                "chroma_is_vertically_centered");
    if (float_flag)
    {
        int8u bit_depth_log2_minus4;
        Get_S1 (2, bit_depth_log2_minus4,                       "bit_depth_log2_minus4");
        bit_depth=(int8u)(1<<(bit_depth_log2_minus4+4)); Param_Info2(bit_depth, " bits");
    }
    else
    {
        bool high_bit_depth_flag;
        Get_SB (high_bit_depth_flag,                            "high_bit_depth_flag");
        if (high_bit_depth_flag)
        {
            Get_S1 (3, bit_depth,                               "bit_depth_minus9");
            bit_depth+=9; Param_Info2(bit_depth, " bits");
        }
    }
    if (alpha_flag)
        Get_SB (alpha_is_premultiplied,                         "alpha_is_premultiplied");
    Element_End0();
    if (explicit_cicp_flag)
    {
        Element_Begin1("Colour properties");
        Get_S1 (8, colour_primaries,                            "colour_primaries"); Param_Info1(Mpegv_colour_primaries(colour_primaries));
        Get_S1 (8, transfer_characteristics,                    "transfer_characteristics"); Param_Info1(Mpegv_transfer_characteristics(transfer_characteristics));
        if (chroma_subsampling)
        {
            Get_S1 (8, matrix_coefficients,                     "matrix_coefficients"); Param_Info1(Mpegv_matrix_coefficients(matrix_coefficients));
        }
        else
            matrix_coefficients=2;
        Element_End0();
    }
    else
    {
        colour_primaries=icc_flag?2:1;
        transfer_characteristics=icc_flag?2:13;
        matrix_coefficients=chroma_subsampling?6:2;
    }
    if (explicit_codec_types_flag)
    {
        Get_S4 (32, infe_type,                                  "infe_type"); Param_Info1(Ztring().From_CC4(infe_type));
        Get_S4 (32, codec_config_type,                          "codec_config_type"); Param_Info1(Ztring().From_CC4(codec_config_type));
    }
    if (hdr_flag)
    {
        Element_Begin1("High dynamic range properties");
        Get_SB (gainmap_flag,                                   "gainmap_flag");
        if (gainmap_flag)
        {
            Get_S4 (large_dimensions_flag?15:7, gainmap_width,  "gainmap_width_minus1"); gainmap_width++; Param_Info2(gainmap_width, " pixels");
            Get_S4 (large_dimensions_flag?15:7, gainmap_height, "gainmap_height_minus1"); gainmap_height++; Param_Info2(gainmap_height, " pixels");
            Get_S1 (8, gainmap_matrix_coefficients,             "gainmap_matrix_coefficients"); Param_Info1(Mpegv_matrix_coefficients(gainmap_matrix_coefficients));
            Get_SB (gainmap_full_range_flag,                    "gainmap_full_range_flag");
            Get_S1 (2, gainmap_chroma_subsampling,              "gainmap_chroma_subsampling"); Param_Info1(Mpeg4_mini_chroma_subsampling[gainmap_chroma_subsampling]);
            if (gainmap_chroma_subsampling==1 || gainmap_chroma_subsampling==2)
                Skip_SB(                                        "gainmap_chroma_is_horizontally_centered");
            if (gainmap_chroma_subsampling==1)
                Skip_SB(                                        "gainmap_chroma_is_vertically_centered");
            bool gainmap_float_flag;
            Get_SB (gainmap_float_flag,                         "gainmap_float_flag");
            if (gainmap_float_flag)
            {
                int8u gainmap_bit_depth_log2_minus4;
                Get_S1 (2, gainmap_bit_depth_log2_minus4,       "gainmap_bit_depth_log2_minus4");
                gainmap_bit_depth=(int8u)(1<<(gainmap_bit_depth_log2_minus4+4)); Param_Info2(gainmap_bit_depth, " bits");
            }
            else
            {
                bool gainmap_high_bit_depth_flag;
                Get_SB (gainmap_high_bit_depth_flag,            "gainmap_high_bit_depth_flag");
                if (gainmap_high_bit_depth_flag)
                {
                    Get_S1 (3, gainmap_bit_depth,               "gainmap_bit_depth_minus9");
                    gainmap_bit_depth+=9; Param_Info2(gainmap_bit_depth, " bits");
                }
            }
            Get_SB (tmap_icc_flag,                              "tmap_icc_flag");
            Get_SB (tmap_explicit_cicp_flag,                    "tmap_explicit_cicp_flag");
            if (tmap_explicit_cicp_flag)
            {
                Get_S1 (8, tmap_colour_primaries,               "tmap_colour_primaries"); Param_Info1(Mpegv_colour_primaries(tmap_colour_primaries));
                Get_S1 (8, tmap_transfer_characteristics,       "tmap_transfer_characteristics"); Param_Info1(Mpegv_transfer_characteristics(tmap_transfer_characteristics));
                Get_S1 (8, tmap_matrix_coefficients,            "tmap_matrix_coefficients"); Param_Info1(Mpegv_matrix_coefficients(tmap_matrix_coefficients));
                Get_SB (tmap_full_range_flag,                   "tmap_full_range_flag");
            }
        }
        mini_HdrProperties(MaxCLL, MaxFALL, MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance);
        if (gainmap_flag)
        {
            Element_Begin1("Tone mapped image");
            mini_HdrProperties(tmap_MaxCLL, tmap_MaxFALL, tmap_MasteringDisplay_ColorPrimaries, tmap_MasteringDisplay_Luminance);
            Element_End0();
        }
        Element_End0();
    }
    Element_Begin1("Chunk sizes");
    if (icc_flag || exif_flag || xmp_flag || gainmap_flag)
        Get_SB (large_metadata_flag,                            "large_metadata_flag");
    Get_SB (large_codec_config_flag,                            "large_codec_config_flag");
    Get_SB (large_item_data_flag,                               "large_item_data_flag");
    int8u metadata_size_bits=large_metadata_flag?20:10;
    int8u codec_config_size_bits=large_codec_config_flag?12:3;
    int8u item_data_size_bits=large_item_data_flag?28:15;
    if (icc_flag)
    {
        Get_S4 (metadata_size_bits, icc_data_size,              "icc_data_size_minus1");
        icc_data_size++;
    }
    if (tmap_icc_flag)
    {
        Get_S4 (metadata_size_bits, tmap_icc_data_size,         "tmap_icc_data_size_minus1");
        tmap_icc_data_size++;
    }
    if (gainmap_flag)
    {
        Get_S4 (metadata_size_bits, gainmap_metadata_size,      "gainmap_metadata_size");
        Get_S4 (item_data_size_bits, gainmap_item_data_size,    "gainmap_item_data_size");
        if (gainmap_item_data_size)
            Get_S4 (codec_config_size_bits, gainmap_item_codec_config_size, "gainmap_item_codec_config_size");
    }
    Get_S4 (codec_config_size_bits, main_item_codec_config_size, "main_item_codec_config_size");
    Get_S4 (item_data_size_bits, main_item_data_size,           "main_item_data_size_minus1");
    main_item_data_size++;
    if (alpha_flag)
    {
        Get_S4 (item_data_size_bits, alpha_item_data_size,      "alpha_item_data_size");
        if (alpha_item_data_size)
            Get_S4 (codec_config_size_bits, alpha_item_codec_config_size, "alpha_item_codec_config_size");
    }
    if (exif_flag || xmp_flag)
        Get_SB (exif_xmp_compressed_flag,                       "exif_xmp_compressed_flag");
    if (exif_flag)
    {
        Get_S4 (metadata_size_bits, exif_data_size,             "exif_data_size_minus1");
        exif_data_size++;
    }
    if (xmp_flag)
    {
        Get_S4 (metadata_size_bits, xmp_data_size,              "xmp_data_size_minus1");
        xmp_data_size++;
    }
    Element_End0();
    BS_End();

    //Coherency
    int64u Chunks_Size=(int64u)main_item_codec_config_size+alpha_item_codec_config_size+gainmap_item_codec_config_size
                      +icc_data_size+tmap_icc_data_size+gainmap_metadata_size+alpha_item_data_size+gainmap_item_data_size+main_item_data_size+exif_data_size+xmp_data_size;
    if (Element_Offset+Chunks_Size!=Element_Size)
    {
        Trusted_IsNot("Chunk sizes");
        if (Element_Offset<Element_Size)
            Skip_XX(Element_Size-Element_Offset,                "Unknown");
        return;
    }

    FILLING_BEGIN();
        //Items and properties, with the item IDs of the equivalent MetaBox
        auto Nclc_Fill=[](stream& Item, int8u colour_primaries_, int8u transfer_characteristics_, int8u matrix_coefficients_, bool full_range_flag_)
        {
            if (Item.Nclc)
                return;
            Item.Nclc=new stream::nclc;
            Item.Nclc->colour_primaries=colour_primaries_;
            Item.Nclc->transfer_characteristics=transfer_characteristics_;
            Item.Nclc->matrix_coefficients=matrix_coefficients_;
            Item.Nclc->HasFlags=true;
            Item.Nclc->full_range_flag=full_range_flag_;
        };
        auto Hdr_Fill=[&](const Ztring& MaxCLL_, const Ztring& MaxFALL_, const Ztring& MasteringDisplay_ColorPrimaries_, const Ztring& MasteringDisplay_Luminance_)
        {
            if (!MasteringDisplay_ColorPrimaries_.empty() || !MasteringDisplay_Luminance_.empty())
            {
                Fill(Stream_Video, StreamPos_Last, "HDR_Format", "SMPTE ST 2086");
                Fill(Stream_Video, StreamPos_Last, "HDR_Format_Compatibility", "HDR10");
                Fill(Stream_Video, StreamPos_Last, "MasteringDisplay_ColorPrimaries", MasteringDisplay_ColorPrimaries_);
                Fill(Stream_Video, StreamPos_Last, "MasteringDisplay_Luminance", MasteringDisplay_Luminance_);
            }
            Fill(Stream_Video, StreamPos_Last, "MaxCLL", MaxCLL_);
            Fill(Stream_Video, StreamPos_Last, "MaxFALL", MaxFALL_);
        };
        meta_pitm_item_ID=1;
        {
            moov_trak_tkhd_TrackID=1;
            META_CREATESTREAM();
            Current.infe_item_type=infe_type;
            CodecID_Fill(Ztring().From_CC4(infe_type), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
            Fill(Stream_Video, StreamPos_Last, Video_Width, width, 10, true);
            Fill(Stream_Video, StreamPos_Last, Video_Height, height, 10, true);
            Fill(Stream_Video, StreamPos_Last, Video_BitDepth, bit_depth);
            Nclc_Fill(Current, colour_primaries, transfer_characteristics, matrix_coefficients, full_range_flag);
            if (orientation>1)
                Fill_Orientation(Stream_Video, StreamPos_Last, orientation, false);
            Hdr_Fill(MaxCLL, MaxFALL, MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance);
        }
        if (alpha_flag)
        {
            moov_trak_tkhd_TrackID=2;
            META_CREATESTREAM();
            Current.infe_item_type=infe_type;
            CodecID_Fill(Ztring().From_CC4(infe_type), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
            Fill(Stream_Video, StreamPos_Last, Video_Width, width, 10, true);
            Fill(Stream_Video, StreamPos_Last, Video_Height, height, 10, true);
            Fill(Stream_Video, StreamPos_Last, Video_BitDepth, bit_depth);
            Current.Infos["Type"].From_UTF8("Alpha");
            Current.Infos_List["Auxiliary for"].push_back(1);
            Streams[1].Infos_List["Auxiliary"].push_back(2);
            if (alpha_is_premultiplied)
            {
                Streams[1].Infos_List["Reference for"].push_back(2);
                Current.Infos_List["Reference"].push_back(1);
            }
        }
        if (gainmap_flag)
        {
            moov_trak_tkhd_TrackID=3;
            META_CREATESTREAM();
            Current.infe_item_type=0x746D6170; //tmap
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), "ISO 21496-1 Gain map metadata");
            Fill(Stream_Video, StreamPos_Last, Video_Width, orientation<=4?width:height, 10, true);
            Fill(Stream_Video, StreamPos_Last, Video_Height, orientation<=4?height:width, 10, true);
            if (tmap_explicit_cicp_flag || !tmap_icc_flag)
                Nclc_Fill(Current, tmap_colour_primaries, tmap_transfer_characteristics, tmap_matrix_coefficients, tmap_full_range_flag);
            Hdr_Fill(tmap_MaxCLL, tmap_MaxFALL, tmap_MasteringDisplay_ColorPrimaries, tmap_MasteringDisplay_Luminance);
            for (int32u to_item_ID : {1u, 4u}) //Base image and gain map image
            {
                if (to_item_ID==4 && !gainmap_item_data_size)
                    continue;
                Current.Infos_List["Derived from"].push_back(to_item_ID);
                Streams[to_item_ID].Infos_List["Derived"].push_back(3);
                Current.iref_dimg.push_back(to_item_ID);
            }
            auto Parser=new File_GainMap();
            Parser->StreamKind=Stream_Video; //Item stream kind before its conversion to image
            Open_Buffer_Init(Parser);
            Current.Parsers.push_back(Parser);
        }
        if (gainmap_item_data_size)
        {
            moov_trak_tkhd_TrackID=4;
            META_CREATESTREAM();
            Current.infe_item_type=infe_type;
            CodecID_Fill(Ztring().From_CC4(infe_type), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
            Fill(Stream_Video, StreamPos_Last, Video_Width, gainmap_width, 10, true);
            Fill(Stream_Video, StreamPos_Last, Video_Height, gainmap_height, 10, true);
            Fill(Stream_Video, StreamPos_Last, Video_BitDepth, gainmap_bit_depth);
            Nclc_Fill(Current, 2, 2, gainmap_matrix_coefficients, gainmap_full_range_flag);
        }
        for (int32u item_ID=6; item_ID<=7; item_ID++)
        {
            if (exif_xmp_compressed_flag || !(item_ID==6?exif_flag:xmp_flag))
                continue;
            File__Analyze* Parser;
            if (item_ID==6)
                #if defined(MEDIAINFO_EXIF_YES)
                Parser=new File_Exif();
                #else
                continue;
                #endif
            else
                #if defined(MEDIAINFO_XMP_YES)
                Parser=new File_Xmp();
                #else
                continue;
                #endif
            Open_Buffer_Init(Parser);
            auto& Stream=Streams[item_ID];
            Stream.Parsers.push_back(Parser);
            Stream.StreamKind=Stream_General;
            Stream.StreamPos=0;
            Stream.Tags_Format=item_ID==6?Tags_Exif:Tags_Xmp;
            Stream.Infos_List["Describes for"].push_back(1);
            Streams[1].Infos_List["Describes"].push_back(item_ID);
        }
    FILLING_ELSE();
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    FILLING_END();

    //Parsing - Chunks
    bool mdat_MustParse_Save=mdat_MustParse; //Data is in this box
    mini_Chunk("main_item_codec_config", main_item_codec_config_size, [&]()
    {
        mini_CodecConfiguration(1, codec_config_type);
        if (alpha_item_data_size && !alpha_item_codec_config_size)
            mini_CodecConfiguration(2, codec_config_type);
        if (gainmap_item_data_size && !gainmap_item_codec_config_size)
            mini_CodecConfiguration(4, codec_config_type);
    });
    mini_Chunk("alpha_item_codec_config", alpha_item_codec_config_size, [&]() { mini_CodecConfiguration(2, codec_config_type); });
    mini_Chunk("gainmap_item_codec_config", gainmap_item_codec_config_size, [&]() { mini_CodecConfiguration(4, codec_config_type); });
    mini_Chunk("icc_data", icc_data_size, [&]()
    {
        moov_trak_tkhd_TrackID=1;
        META_CREATESTREAM();
        moov_trak_mdia_minf_stbl_stsd_xxxx_colr_prof();
    });
    mini_Chunk("tmap_icc_data", tmap_icc_data_size, [&]()
    {
        moov_trak_tkhd_TrackID=3;
        META_CREATESTREAM();
        moov_trak_mdia_minf_stbl_stsd_xxxx_colr_prof();
    });
    mini_Chunk("gainmap_metadata", gainmap_metadata_size, [&]() { mini_ItemData(3); });
    mini_Chunk("alpha_item_data", alpha_item_data_size, [&]() { mini_ItemData(2); });
    mini_Chunk("gainmap_item_data", gainmap_item_data_size, [&]() { mini_ItemData(4); });
    mini_Chunk("main_item_data", main_item_data_size, [&]() { mini_ItemData(1); });
    mini_Chunk("exif_data", exif_data_size, [&]() { mini_ItemData(6); });
    mini_Chunk("xmp_data", xmp_data_size, [&]() { mini_ItemData(7); });
    mdat_MustParse=mdat_MustParse_Save;

    FILLING_BEGIN();
        for (int32u item_ID=1; item_ID<=4; item_ID++)
        {
            auto Stream_Item=Streams.find(item_ID);
            if (Stream_Item!=Streams.end())
                Stream_Item->second.stsz_StreamSize+=item_ID==1?main_item_data_size:(item_ID==2?alpha_item_data_size:(item_ID==3?gainmap_metadata_size:gainmap_item_data_size));
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::mini_CodecConfiguration(int32u item_ID, int32u codec_config_type)
{
    //Parsing the codec configuration of an item, as the equivalent property
    Element_Offset=0;
    moov_trak_tkhd_TrackID=item_ID;
    META_CREATESTREAM();
    int64u Element_Code_Save=Element_Code;
    Element_Code=codec_config_type;
    moov_trak_mdia_minf_stbl_stsd_Pos=0;
    switch (codec_config_type)
    {
        case Elements::meta_iprp_ipco_av1C: moov_trak_mdia_minf_stbl_stsd_xxxx_av1C(); break;
        case Elements::meta_iprp_ipco_av2C: moov_trak_mdia_minf_stbl_stsd_xxxx_av2C(); break;
        case Elements::meta_iprp_ipco_avcC: moov_trak_mdia_minf_stbl_stsd_xxxx_avcC(); break;
        case Elements::meta_iprp_ipco_hvcC:
                                            moov_trak_mdia_minf_stbl_stsz_Pos=0;
                                            moov_trak_mdia_minf_stbl_stsd_xxxx_hvcC();
                                            for (auto& Parser : Current.Parsers)
                                                Finish(Parser);
                                            break;
        case Elements::meta_iprp_ipco_vvcC:
                                            moov_trak_mdia_minf_stbl_stsd_xxxx_vvcC();
                                            for (auto& Parser : Current.Parsers)
                                                Finish(Parser);
                                            break;
        default:                            Skip_XX(Element_Size, "Codec configuration");
    }
    Element_Code=Element_Code_Save;
}

//---------------------------------------------------------------------------
void File_Mpeg4::mini_HdrProperties(Ztring& MaxCLL, Ztring& MaxFALL, Ztring& MasteringDisplay_ColorPrimaries, Ztring& MasteringDisplay_Luminance)
{
    //Parsing
    bool clli_flag, mdcv_flag, cclv_flag, amve_flag, reve_flag, ndwt_flag;
    Get_SB (clli_flag,                                          "clli_flag");
    Get_SB (mdcv_flag,                                          "mdcv_flag");
    Get_SB (cclv_flag,                                          "cclv_flag");
    Get_SB (amve_flag,                                          "amve_flag");
    Get_SB (reve_flag,                                          "reve_flag");
    Get_SB (ndwt_flag,                                          "ndwt_flag");
    if (clli_flag)
    {
        int16u max_content_light_level, max_pic_average_light_level;
        Element_Begin1("Content Light Level");
        Get_S2 (16, max_content_light_level,                    "max_content_light_level");
        Get_S2 (16, max_pic_average_light_level,                "max_pic_average_light_level");
        Element_End0();
        if (max_content_light_level)
            MaxCLL=Ztring::ToZtring(max_content_light_level);
        if (max_pic_average_light_level)
            MaxFALL=Ztring::ToZtring(max_pic_average_light_level);
    }
    if (mdcv_flag)
    {
        mastering_metadata_2086 Meta;
        Element_Begin1("Mastering Display Colour Volume");
        for (size_t c=0; c<3; c++)
        {
            Get_S2 (16, Meta.Primaries[c*2  ],                  "display_primaries_x");
            Get_S2 (16, Meta.Primaries[c*2+1],                  "display_primaries_y");
        }
        Get_S2 (16, Meta.Primaries[3*2  ],                      "white_point_x");
        Get_S2 (16, Meta.Primaries[3*2+1],                      "white_point_y");
        Get_S4 (32, Meta.Luminance[1],                          "max_display_mastering_luminance");
        Get_S4 (32, Meta.Luminance[0],                          "min_display_mastering_luminance");
        Element_End0();
        Get_MasteringDisplayColorVolume(MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance, Meta);
    }
    if (cclv_flag)
    {
        bool ccv_primaries_present_flag, ccv_min_luminance_value_present_flag, ccv_max_luminance_value_present_flag, ccv_avg_luminance_value_present_flag;
        Element_Begin1("Content Colour Volume");
        Skip_SB(                                                "reserved"); //ccv_cancel_flag
        Skip_SB(                                                "reserved"); //ccv_persistence_flag
        Get_SB (ccv_primaries_present_flag,                     "ccv_primaries_present_flag");
        Get_SB (ccv_min_luminance_value_present_flag,           "ccv_min_luminance_value_present_flag");
        Get_SB (ccv_max_luminance_value_present_flag,           "ccv_max_luminance_value_present_flag");
        Get_SB (ccv_avg_luminance_value_present_flag,           "ccv_avg_luminance_value_present_flag");
        Skip_S1(2,                                              "reserved");
        if (ccv_primaries_present_flag)
            for (size_t c=0; c<3; c++)
            {
                Skip_S4(32,                                     "ccv_primaries_x");
                Skip_S4(32,                                     "ccv_primaries_y");
            }
        if (ccv_min_luminance_value_present_flag)
            Skip_S4(32,                                         "ccv_min_luminance_value");
        if (ccv_max_luminance_value_present_flag)
            Skip_S4(32,                                         "ccv_max_luminance_value");
        if (ccv_avg_luminance_value_present_flag)
            Skip_S4(32,                                         "ccv_avg_luminance_value");
        Element_End0();
    }
    if (amve_flag)
    {
        Element_Begin1("Ambient Viewing Environment");
        Skip_S4(32,                                             "ambient_illuminance");
        Skip_S2(16,                                             "ambient_light_x");
        Skip_S2(16,                                             "ambient_light_y");
        Element_End0();
    }
    if (reve_flag)
    {
        Element_Begin1("Reference Viewing Environment");
        Skip_S4(32,                                             "surround_luminance");
        Skip_S2(16,                                             "surround_light_x");
        Skip_S2(16,                                             "surround_light_y");
        Skip_S4(32,                                             "periphery_luminance");
        Skip_S2(16,                                             "periphery_light_x");
        Skip_S2(16,                                             "periphery_light_y");
        Element_End0();
    }
    if (ndwt_flag)
    {
        Element_Begin1("Nominal Diffuse White");
        Skip_S4(32,                                             "diffuse_white_luminance");
        Element_End0();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::mini_ItemData(int32u item_ID)
{
    //Parsing the data of an item, as data in idat
    const auto Stream_Item=Streams.find(item_ID);
    if (Stream_Item==Streams.end())
        return;
    for (auto Parser : Stream_Item->second.Parsers)
    {
        if (Parser->Status[IsFinished])
            continue;
        Element_Offset=0;
        Open_Buffer_Continue(Parser, (size_t)Element_Size);
        Open_Buffer_Finalize(Parser);
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moof()
{
    Element_Name("Movie Fragment");

    if (IsSecondPass)
    {
        Skip_XX(Element_TotalSize_Get(),                        "Data");
        return;
    }

    IsFragmented=true;
    moof_base_data_offset=File_Offset+Buffer_Offset-Header_Size;
    data_offset_present=true;
    for (auto& Stream : Streams)
        Stream.second.FramePos_Offset=Stream.second.stts_FrameCount;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moof_mfhd()
{
    NAME_VERSION_FLAG("Movie Fragment Header", 0);

    //Parsing
    Skip_B4(                                                    "sequence_number");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moof_traf()
{
    Element_Name("Track Fragment");

    //Filling
    moof_traf_base_data_offset=(int64u)-1;
    if (Streams.empty())
        Streams[(int32u)-1]; //Creating a virtual track in case there is no track
    Stream=Streams.begin(); //Using first track in case there is no track header
    moof_traf_default_sample_duration=Stream->second.mvex_trex_default_sample_duration;
    moof_traf_default_sample_size=Stream->second.mvex_trex_default_sample_size;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moof_traf_sdtp()
{
    NAME_VERSION_FLAG("Independent and Disposable Samples", 0);

    //Parsing
    //for (int32u Pos=0; Pos<sample_count; Pos++) //sample_count should be taken from stsz or stz2
    while (Element_Offset<Element_Size)
    {
        Element_Begin1("sample");
        BS_Begin();
        Skip_S1(2,                                              "reserved");
        Info_S1(2, sample_depends_on,                           "sample_depends_on"); Param_Info1(Mpeg4_sample_depends_on[sample_depends_on]);
        Info_S1(2, sample_is_depended_on,                       "sample_is_depended_on"); Param_Info1(Mpeg4_sample_is_depended_on[sample_is_depended_on]);
        Info_S1(2, sample_has_redundancy,                       "sample_has_redundancy"); Param_Info1(Mpeg4_sample_has_redundancy[sample_has_redundancy]);
        BS_End();
        Element_End0();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moof_traf_tfdt()
{
    NAME_VERSION_FLAG("Track Fragment Base Media Decode Time", 1);
    if (Version>1)
    {
        Skip_XX(Element_Size-Element_Offset,                   "Data");
        return;
    }

    //Parsing
    int64u baseMediaDecodeTime;
    if (!Version)
    {
        int32u baseMediaDecodeTime32;
        Get_B4 (baseMediaDecodeTime32,                          "baseMediaDecodeTime");
        baseMediaDecodeTime=baseMediaDecodeTime32;
    }
    else
    {
        Get_B8 (baseMediaDecodeTime,                            "baseMediaDecodeTime");
    }

    FILLING_BEGIN();
        if (Stream!=Streams.end() && !Stream->second.stts_FrameCount)
            Stream->second.tfdt_First=baseMediaDecodeTime;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moof_traf_tfhd()
{
    NAME_VERSION_FLAG("Track Fragment Header", 0);

    //Parsing
    bool base_data_offset_present, sample_description_index_present, default_sample_duration_present, default_sample_size_present, default_sample_flags_present;
        Get_Flags (Flags,  0, base_data_offset_present,         "base-data-offset-present");
        Get_Flags (Flags,  1, sample_description_index_present, "sample-description-index-present");
        Get_Flags (Flags,  3, default_sample_duration_present,  "default-sample-duration-present");
        Get_Flags (Flags,  4, default_sample_size_present,      "default-sample-size-present");
        Get_Flags (Flags,  5, default_sample_flags_present,     "default-sample-flags-present");
        Skip_Flags(Flags, 16,                                   "duration-is-empty");
    Get_B4 (moov_trak_tkhd_TrackID,                             "track_ID");
    if (base_data_offset_present)
        Get_B8 (moof_traf_base_data_offset,                     "base_data_offset");
    if (sample_description_index_present)
        Skip_B4(                                                "sample_description_index");
    if (default_sample_duration_present)
        Get_B4 (moof_traf_default_sample_duration,              "default_sample_duration");
    if (default_sample_size_present)
        Get_B4 (moof_traf_default_sample_size,                  "default_sample_size");
    if (default_sample_flags_present)
    {
        Element_Begin1("default_sample_flags");
        bool sample_is_non_sync_sample;
        BS_Begin();
        Skip_S1(4,                                              "reserved");
        Skip_S1(2,                                              "is_leading");
        Skip_S1(2,                                              "sample_depends_on");
        Skip_S1(2,                                              "sample_is_depended_on");
        Skip_S1(2,                                              "sample_has_redundancy");
        Skip_S1(3,                                              "sample_padding_value");
        Get_SB (   sample_is_non_sync_sample,                   "sample_is_non_sync_sample");
        #if MEDIAINFO_CONFORMANCE
            Stream->second.default_sample_is_non_sync_sample_PresenceAndValue=1|(sample_is_non_sync_sample<<1);
        #endif
        BS_End();
        Skip_B2(                                                "sample_degradation_priority");
        Element_End0();
    }

    FILLING_BEGIN();
        Stream=Streams.find(moov_trak_tkhd_TrackID);
        if (Stream==Streams.end())
            Stream=Streams.begin();
        if (!default_sample_duration_present)
            moof_traf_default_sample_duration=Stream->second.mvex_trex_default_sample_duration;
        if (!default_sample_size_present)
            moof_traf_default_sample_size=Stream->second.mvex_trex_default_sample_size;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moof_traf_trun()
{
    NAME_VERSION_FLAG("Track Fragment Run", 1);

    //Parsing
    int32u sample_count;
    bool first_sample_flags_present, sample_duration_present, sample_size_present, sample_flags_present, sample_composition_time_offset_present;
        Get_Flags (Flags,  0, data_offset_present,              "data-offset-present");
        Get_Flags (Flags,  2, first_sample_flags_present,       "first-sample-flags-present");
        Get_Flags (Flags,  8, sample_duration_present,          "sample-duration-present");
        Get_Flags (Flags,  9, sample_size_present,              "sample-size-present");
        Get_Flags (Flags, 10, sample_flags_present,             "sample-flags-present");
        Get_Flags (Flags, 11, sample_composition_time_offset_present, "sample-composition-time-offsets-present");
    Get_B4 (sample_count,                                       "sample_count");
    if (!sample_size_present)
        Loop_CheckValue(sample_count, File_Size, moof_traf_default_sample_size?moof_traf_default_sample_size:1, "sample_count"); //Samples are not in this box, but they are in the file
    int64u data_offset_Final=moof_traf_base_data_offset!=(int64u)-1?moof_traf_base_data_offset:moof_base_data_offset;
    if (data_offset_present)
    {
        int32u data_offset;
        Get_B4 (data_offset,                                    "data_offset");
        data_offset_Final+=data_offset;
    }

    //Filling
    if (moof_traf_base_data_offset!=(int64u)-1 || data_offset_present)
        Stream->second.stco.push_back(data_offset_Final);
    const int64u FirstSamplePos=Stream->second.stts_FrameCount;
    stream::stsc_struct Stsc;
    if (Stream->second.stsc.empty())
        Stsc.FirstChunk=1;
    else
        Stsc.FirstChunk=Stream->second.stsc[Stream->second.stsc.size()-1].FirstChunk+1;
    Stsc.SamplesPerChunk=sample_count;
    Stream->second.stsc.push_back(Stsc);
    FILLING_BEGIN();
        if (!sample_duration_present)
            Stream->second.moov_trak_mdia_minf_stbl_stts_Common(sample_count, moof_traf_default_sample_duration);
    FILLING_END();
    if (!sample_size_present)
        Stream->second.stsz.resize(Stream->second.stsz.size()+sample_count, moof_traf_default_sample_size);

    #if MEDIAINFO_CONFORMANCE
        int8u first_sample_is_non_sync_sample_PresenceAndValue;
    #endif
    if (first_sample_flags_present)
    {
        Element_Begin1("first_sample_flags");
        bool sample_is_non_sync_sample;
        BS_Begin();
        Skip_S1(4,                                              "reserved");
        Skip_S1(2,                                              "is_leading");
        Skip_S1(2,                                              "sample_depends_on");
        Skip_S1(2,                                              "sample_is_depended_on");
        Skip_S1(2,                                              "sample_has_redundancy");
        Skip_S1(3,                                              "sample_padding_value");
        Get_SB (   sample_is_non_sync_sample,                   "sample_is_non_sync_sample");
        #if MEDIAINFO_CONFORMANCE
            first_sample_is_non_sync_sample_PresenceAndValue=1|(sample_is_non_sync_sample<<1);
        #endif
        BS_End();
        Skip_B2(                                                "sample_degradation_priority");
        Element_End0();
    }
    #if MEDIAINFO_CONFORMANCE
        else
            first_sample_is_non_sync_sample_PresenceAndValue=0;
    #endif
    Loop_CheckValue(sample_count, 4 * (sample_duration_present + sample_size_present + sample_flags_present + sample_composition_time_offset_present), "sample_count");
    auto HandleAllContent = Stream->second.TimeCode || Stream->second.IsCaption || (Stream->second.Parsers.empty() && Stream->second.StreamKind == Stream_Video) || (!Stream->second.Parsers.empty() && Stream->second.MayHaveCaption);
    for (int32u Pos=0; Pos<sample_count; Pos++)
    {
        Element_Begin1("sample");
        Element_Info1(Stream->second.FramePos_Offset+Pos);
        if (sample_duration_present)
        {
            int32u sample_duration;
            Get_B4 (sample_duration,                            "sample_duration");

            FILLING_BEGIN(); 
                Stream->second.moov_trak_mdia_minf_stbl_stts_Common(1, sample_duration);
            FILLING_END();
        }
        if (sample_size_present)
        {
            int32u sample_size;
            Get_B4 (sample_size,                                "sample_size");

            //Filling
            Stream->second.stsz_StreamSize+=sample_size;
            Stream->second.stsz_Total.push_back(sample_size);
            if (Stream->second.stsz.size()<FrameCount_MaxPerStream || HandleAllContent)
                Stream->second.stsz.push_back(sample_size);
            if (Stream->second.StreamKind==Stream_Text && sample_size>2)
                Stream->second.stsz_MoreThan2_Count++;
        }
        #if MEDIAINFO_CONFORMANCE
            int8u sample_is_non_sync_sample_PresenceAndValue;
        #endif
        if (sample_flags_present)
        {
            Element_Begin1("sample_flags");
            bool sample_is_non_sync_sample;
            BS_Begin();
            Skip_S1(4,                                          "reserved");
            Skip_S1(2,                                          "is_leading");
            Skip_S1(2,                                          "sample_depends_on");
            Skip_S1(2,                                          "sample_is_depended_on");
            Skip_S1(2,                                          "sample_has_redundancy");
            Skip_S1(3,                                          "sample_padding_value");
            Get_SB (   sample_is_non_sync_sample,               "sample_is_non_sync_sample");
            BS_End();
            Skip_B2(                                            "sample_degradation_priority");
            #if MEDIAINFO_CONFORMANCE
                sample_is_non_sync_sample_PresenceAndValue=1|(sample_is_non_sync_sample<<1);
            #endif
            Element_End0();
        }
        #if MEDIAINFO_CONFORMANCE
            else if (!Pos && first_sample_is_non_sync_sample_PresenceAndValue)
                sample_is_non_sync_sample_PresenceAndValue=first_sample_is_non_sync_sample_PresenceAndValue;
            else
                sample_is_non_sync_sample_PresenceAndValue=Stream->second.default_sample_is_non_sync_sample_PresenceAndValue;
            if (sample_is_non_sync_sample_PresenceAndValue==1) //Present and sync
                Stream->second.stss.push_back(Stream->second.FramePos_Offset+Pos);
            Streams[moov_trak_tkhd_TrackID].stss_IsPresent=true; // Spec does not indicate that but we may consider trun presence as enough for considering that stts is present and empty
        #endif
        int32u sample_composition_time_offset=0;
        if (sample_composition_time_offset_present)
        {
            Get_B4 (sample_composition_time_offset,             "sample_composition_time_offset"); Param_Info1((int32s)sample_composition_time_offset);
        }
        if (FirstSamplePos+Pos==Stream->second.ctts_SampleCount) //Offsets of all the previous samples are known
            Stream->second.ctts_Add(1, (int32s)sample_composition_time_offset); //Negative with version 1
        Element_End0();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov()
{
    if (!Status[IsAccepted])
    {
        Data_Accept("MPEG-4");

        Fill(Stream_General, 0, General_Format, "QuickTime"); //If there is no ftyp atom, this is an old Quictime file
    }
    Element_Name("File header");

    if (IsSecondPass || FirstMoovPos!=(int64u)-1) //Currently, the 1 moov atom is used
    {
        Skip_XX(Element_TotalSize_Get(),                        "Data");
        return;
    }

    if (FirstMoovPos==(int64u)-1)
        FirstMoovPos=File_Offset+Buffer_Offset-Header_Size;
    /*
    else
    {
        //In case of more than 1 moov atom, the last one is used (previous ones are trashed)
        Streams.clear();
        for (size_t StreamKind=Stream_General+1; StreamKind<Stream_Max; StreamKind++)
            while (Count_Get((stream_t)StreamKind))
                Stream_Erase((stream_t)StreamKind, Count_Get((stream_t)StreamKind)-1);
    }
    */
}

//-------------------------------------------------------------------------
void File_Mpeg4::moov_ainf()
{
    NAME_VERSION_FLAG("Asset Information", 0);

    //Parsing
    Skip_C4(                                                    "profile_version");
    Skip_String(Element_Size-Element_Offset,                    "APID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_cmov()
{
    Element_Name("Compressed file header");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_cmov_cmvd()
{
    Element_Name("Data");

    if (moov_cmov_cmvd_IsParsed) //Only the first one is used, and not one inside another, the depth would have no limit
    {
        Skip_XX(Element_Size,                                   "Data");
        return;
    }

    switch (moov_cmov_dcom_Compressor)
    {
        case Elements::moov_cmov_dcom_zlib : moov_cmov_cmvd_zlib(); break;
        default: Skip_XX(Element_Size,                          "Data");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_cmov_cmvd_zlib()
{
    Element_Name("Zlib");

    //Parsing
    int32u Dest_Size32;
    Get_B4(Dest_Size32,                                         "Destination size");

    FILLING_BEGIN();
        //Sizes
        unsigned long Source_Size=(unsigned long)(Element_Size-Element_Offset);
        unsigned long Dest_Size=Dest_Size32;
        if (!Dest_Size || Dest_Size>0x10000000 || Dest_Size/1032>Source_Size) // 1032 is the maximum zlib compression ratio
        {
            Skip_XX(Element_Size-Element_Offset,                "Problem during the decompression");
            return;
        }

        //Uncompressing
        int8u* Dest=new int8u[Dest_Size];
        if (uncompress((Bytef*)Dest, &Dest_Size, (const Bytef*)Buffer+Buffer_Offset+4, Source_Size)<0)
        {
            Skip_XX(Element_Size-Element_Offset,                "Problem during the decompression");
            delete[] Dest; //Dest=NULL;
            return;
        }

        //Exiting this element
        Skip_XX(Element_Size-Element_Offset,                    "Will be parsed");

        //Configuring level
        std::vector<int64u> Element_Sizes_Sav;
        std::vector<int64u> Element_Codes_Sav;
        size_t Element_Level_Sav=Element_Level;
        while(Element_Level)
        {
            Element_Sizes_Sav.push_back(Element_TotalSize_Get());
            Element_Codes_Sav.push_back(Element_Code_Get(Element_Level));
            Element_End0();
        }

        //Configuring buffer
        const int8u* Buffer_Sav=Buffer;
        size_t Buffer_Size_Sav=Buffer_Size;
        int8u* Buffer_Temp_Sav=Buffer_Temp;
        size_t Buffer_Temp_Size_Sav=Buffer_Temp_Size;
        size_t Buffer_Temp_Size_Max_Sav=Buffer_Temp_Size_Max;
        size_t Buffer_Offset_Sav=Buffer_Offset;
        size_t Buffer_Offset_Temp_Sav=Buffer_Offset_Temp;
        Buffer=NULL;
        Buffer_Size=0;
        Buffer_Temp=NULL;
        Buffer_Temp_Size=0;
        Buffer_Temp_Size_Max=0;
        Buffer_Offset=0;
        Buffer_Offset_Temp=0;

        //Configuring file size
        int64u File_Offset_Sav=File_Offset;
        int64u File_Size_Sav=File_Size;
        if (File_Size<File_Offset+Buffer_Offset+Element_Offset+Dest_Size)
            File_Size=File_Offset+Buffer_Offset+Element_Offset+Dest_Size;

        //Configuring element
        const auto Element_Offset_Sav=Element_Offset;
        Element_Offset=0;
        Element_Level++;
        Header_Fill_Size(Dest_Size); //Elements end at the latest with the decompressed data, no wait or jump for more
        Element_Level--;

        //Configuring some status info
        const auto FirstMoovPos_Sav=FirstMoovPos;
        FirstMoovPos=(int64u)-1;
        moov_cmov_cmvd_IsParsed=true;

        //Parsing
        Buffer=Dest;
        Buffer_Size=Dest_Size;
        while (Open_Buffer_Continue_Loop());
        while(Element_Level)
            Element_End0(); //With the positions in the decompressed data, used for the sizes in the trace
        delete[] Dest; //Dest=NULL;

        //Resetting file info
        File_Offset=File_Offset_Sav;
        File_Size=File_Size_Sav;
        File_GoTo=(int64u)-1; //A jump to the end of the decompressed data is not a jump in the file
        FirstMoovPos=FirstMoovPos_Sav; //Position in the file, not in the decompressed data

        //Resetting buffer
        delete[] Buffer_Temp; //Copy of the decompressed data, made by a jump inside it
        Buffer=Buffer_Sav;
        Buffer_Size=Buffer_Size_Sav;
        Buffer_Temp=Buffer_Temp_Sav;
        Buffer_Temp_Size=Buffer_Temp_Size_Sav;
        Buffer_Temp_Size_Max=Buffer_Temp_Size_Max_Sav;
        Buffer_Offset=Buffer_Offset_Sav;
        Buffer_Offset_Temp=Buffer_Offset_Temp_Sav;

        //Configuring level
        Element_Level++;
        Header_Fill_Size(File_Size-(File_Offset+Buffer_Offset));
        Element_Level--;
        while(Element_Level<Element_Level_Sav)
        {
            Element_Begin1(__T("...Continued")); //TODO: better method
            Element_Begin1(__T("...Continued"));
            const auto Pos=Element_Level_Sav+1-Element_Level;
            Header_Fill_Code(Element_Codes_Sav[Pos]);
            Header_Fill_Size(Element_Sizes_Sav[Pos]);
            Element_End0();
        }

        //Resetting element
        Element_Offset=Element_Offset_Sav;

        //Filling
        Fill(Stream_General, 0, General_Format_Settings, "Compressed header");
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_ctab()
{
    Element_Name("Color Table");

    //Parsing
    int16u Size;
    Skip_B4(                                                    "Color table seed");
    Skip_B2(                                                    "Color table flags");
    Get_B2 (Size,                                               "Color table size");
    Loop_CheckValue(Size, 8, "Color_table_size");
    for (int16u Pos=0; Pos<=Size; Pos++)
    {
        Skip_B2(                                                "Zero");
        Skip_B2(                                                "Red");
        Skip_B2(                                                "Green");
        Skip_B2(                                                "Blue");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_cmov_dcom()
{
    Element_Name("Data compressor name");

    //Parsing
    Get_C4 (moov_cmov_dcom_Compressor,                          "Value");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_iods()
{
    NAME_VERSION_FLAG("Initial object descriptor", 0);

    FILLING_BEGIN();
        Descriptors();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta()
{
    Element_Name("Metadata");

    //Version and flags are present only if the first box is a known one, its start is needed
    const auto TotalSize=Element_TotalSize_Get();
    if (TotalSize>=12 && Element_Size<12 && File_Offset+Buffer_Offset+12<=File_Size)
    {
        Element_WaitForMoreData();
        return;
    }
    if (Element_Size>=12 && BigEndian2int32u(Buffer+Buffer_Offset+4)<=TotalSize) {
        switch (BigEndian2int32u(Buffer + Buffer_Offset + 8)) {
        case Elements::moov_udta_meta_keys:
        case Elements::moov_udta_meta_hdlr:
        case Elements::moov_udta_meta_ilst:
        case Elements::moov_udta_meta_uuid:
            VERSION_FLAG(0);
        }
    }

    //Filling
    moov_meta_hdlr_Type=0;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_bxml()
{
    NAME_VERSION_FLAG("Binary XML", 0); //ISO/IEC 14496-12
    INTEGRITY(moov_meta_hdlr_Type==Elements::moov_meta_hdlr_mp7b, "Bad meta type");

    //Parsing
    Skip_XX(Element_Size-Element_Offset,                        "Binary XML dump");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_hdlr()
{
    NAME_VERSION_FLAG("Metadata Header", 0); //ISO/IEC 14496-12 handler

    //Parsing
    Skip_C4(                                                    "Type (Quicktime)"); //Filled if Quicktime
    Get_C4 (moov_meta_hdlr_Type,                                "Metadata type");
    if (Element_Offset+12<=Element_Size)
    {
        Skip_C4(                                                "Manufacturer");
        Skip_B4(                                                "Component reserved flags"); //Filled if Quicktime
        Skip_B4(                                                "Component reserved flags mask"); //Filled if Quicktime
        if (Element_Offset<Element_Size)
            Skip_UTF8(Element_Size-Element_Offset,              "Component type name");
    }
    else if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_keys()
{
    NAME_VERSION_FLAG("Keys", 0);
    INTEGRITY(moov_meta_hdlr_Type==Elements::moov_meta_hdlr_mdta, "Bad meta type");

    //Parsing
    Skip_B4(                                                    "Count");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_keys_mdta()
{
    Element_Name("Name");
    INTEGRITY(moov_meta_hdlr_Type==Elements::moov_meta_hdlr_mdta, "Bad meta type");

    //Parsing
    std::string Value;
    Get_String(Element_Size, Value,                             "Value");

    //Filling
    moov_udta_meta_keys_List.push_back(Value);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_ilst()
{
    Element_Name("List");

    //Filling
    moov_udta_meta_keys_ilst_Pos=0;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_ilst_xxxx()
{
    Element_Name("Element");

    //Filling
    moov_meta_ilst_xxxx_name_Name.clear(); //useful if metadata type = "mdir"
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_ilst_xxxx_data()
{
    Element_Name("Data");

    //Parsing
    int32u Kind, Language;
    Ztring Value;
    Get_B4(Kind,                                                  "Kind"); Param_Info1(Mpeg4_Meta_Kind(Kind));
    Get_B4(Language,                                            "Language");

    //Error detection
    switch (Element_Code_Get(Element_Level-1))
    {
        case Elements::moov_meta__disk :
        case Elements::moov_meta__trkn :
                                         if (Kind)
                                         {
                                             //Not normal
                                             Kind=0x00;
                                         }
                                         [[fallthrough]];
        default                        : ;
    }

    switch (Kind)
    {
        case 0x00 : //Binary
                    switch (Element_Code_Get(Element_Level-1))
                    {
                        case Elements::moov_meta__disk :
                            {
                            //Parsing
                            int16u Position, Total;
                            Skip_B2(                            "Reserved");
                            Get_B2(Position,                    "Position");
                            Get_B2(Total,                       "Total");
                            if (Element_Offset+2<=Element_Size)
                                Skip_B2(                        "Reserved"); //Sometimes there are 2 more bytes, unknown

                            //Filling
                            if (Position)
                                Fill(Stream_General, 0, General_Part_Position, Position, 10, true);
                            if (Total)
                                Fill(Stream_General, 0, General_Part_Position_Total, Total, 10, true);
                            }
                            return;
                        case Elements::moov_meta__trkn :
                            {
                            //Parsing
                            int16u Position, Total;
                            Skip_B2(                            "Reserved");
                            Get_B2(Position,                    "Position");
                            Get_B2(Total,                       "Total");
                            if (Element_Offset+2<=Element_Size)
                                Skip_B2(                        "Reserved"); //Sometimes there are 2 more bytes, unknown

                            //Filling
                            if (Position)
                                Fill(Stream_General, 0, General_Track_Position, Position, 10, true);
                            if (Total)
                                Fill(Stream_General, 0, General_Track_Position_Total, Total, 10, true);
                            }
                            return;
                        case Elements::moov_meta__covr :
                            {
                            //Filling
                            Attachment("moov-meta-covr", {}, "Cover", {}, true);
                            }
                            return;
                        case Elements::moov_meta__gnre :
                            {
                            if (Element_Size-Element_Offset==2)
                            {
                                int16u Genre;
                                Get_B2(Genre,                   "Genre");

                                //Filling
                                if (Genre)
                                    Fill(Stream_General, 0, General_Genre, Genre-1);
                            }
                            else
                                Skip_XX(Element_Size-Element_Offset,"Data");
                            }
                            return;
                        default:
                            if (moov_meta_hdlr_Type==Elements::moov_meta_hdlr_mdta)
                            {
                                int64u keys_Pos=Element_Code_Get(Element_Level-1);
                                if (keys_Pos && keys_Pos<=moov_udta_meta_keys_List.size())
                                {
                                    const std::string& Key=moov_udta_meta_keys_List[keys_Pos-1];
                                    if (Key=="com.apple.proapps.color.asc-cdl"
                                     || Key=="com.arri.camera.look.lut3d"
                                     || Key=="com.arri.camera.look.lut3d_with_cdl"
                                     || Key=="com.arri.camera.look.information"
                                     || Key=="com.arri.camera.look.video_param"
                                     || Key=="com.arri.camera.look.video_param_with_target_colorspace"
                                     || Key=="com.arri.camera.audio.Configuration")
                                    {
                                        moov_meta_ilst_xxxx_data_arri();
                                        return;
                                    }
                                }
                            }
                            Skip_XX(Element_Size-Element_Offset,"To decode!");
                            Value=__T("(Binary)");
                    }
                    break;
        case 0x01 : //UTF-8
                    switch (Element_Code_Get(Element_Level-1))
                    {
                        case Elements::moov_meta___day :
                            {
                            std::string ValueS;
                            Get_String(Element_Size-Element_Offset, ValueS, "Value");
                            Value.Date_From_String(ValueS.c_str(), ValueS.size());
                            }
                            break;
                        default:
                            Get_UTF8(Element_Size-Element_Offset, Value, "Value");
                    }
                     break;
        case 0x02 : //UTF-16
                    Value=__T("UTF-16 encoding not yet supported");
                    break;
        case 0x03 : //Mac String
                    Get_UTF8(Element_Size-Element_Offset, Value, "Value");
                    break;
        case 0x0D : //JPEG
                    switch (Element_Code_Get(Element_Level-1))
                    {
                        case Elements::moov_meta__covr :
                            {
                            //Filling
                            Attachment("moov-meta-covr", {}, "Cover", {}, true);
                            }
                            return;
                        default:
                            Value=__T("(Binary)");
                    }
                    break;
        case 0x0E : //PNG
                    switch (Element_Code_Get(Element_Level-1))
                    {
                        case Elements::moov_meta__covr :
                            {
                            //Filling
                            Attachment("moov-meta-covr", {}, "Cover", {}, true);
                            }
                            return;
                        default:
                            Value=__T("(Binary)");
                    }
                    break;
        case 0x15 : //Signed Integer
                    {
                    switch (Element_Size-Element_Offset)
                    {
                        case 1 : {int8u  ValueI; Get_B1(ValueI, "Value"); Value.From_Number((int8s) ValueI);}; break;
                        case 2 : {int16u ValueI; Get_B2(ValueI, "Value"); Value.From_Number((int16s)ValueI);}; break;
                        case 4 : {int32u ValueI; Get_B4(ValueI, "Value"); Value.From_Number((int32s)ValueI);}; break;
                        case 8 : {int64u ValueI; Get_B8(ValueI, "Value"); Value.From_Number((int64s)ValueI);}; break;
                        default  : Value=__T("Unknown kind of integer value!");
                    }
                    }
                    break;
        case 0x16 : //Unsigned Integer
                    {
                    switch (Element_Size-Element_Offset)
                    {
                        case 1 : {int8u  ValueI; Get_B1(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        case 2 : {int16u ValueI; Get_B2(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        case 4 : {int32u ValueI; Get_B4(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        case 8 : {int64u ValueI; Get_B8(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        default  : Value=__T("Unknown kind of integer value!");
                    }
                    }
                    break;
        case 0x17 : //Float 32
                    {
                    float32 Data;
                    Get_BF4(Data,                               "Data");
                    Value.From_Number(Data);
                    }
                    break;
        case 0x18 : //Float 64
                    {
                    float64 Data;
                    Get_BF8(Data,                               "Data");
                    Value.From_Number(Data);
                    }
                    break;
        case 0x47 : // Blackmagic RAW - 32-bit Float Array
                    {
                        int64u ArrayTotalSize = Element_Size - Element_Offset;
                        int64u ArrayElementCount = ArrayTotalSize / 4;
                        ZtringList ValueList = ZtringList();
                        ValueList.Separator_Set(0, ",");
                        for (int64u ElementIndex = 0; ElementIndex < ArrayElementCount; ElementIndex++) {
                            float32 Element;
                            Get_BF4(Element, "Element");
                            ValueList.push_back(Ztring().From_Number(Element));
                        }
                        Value = ValueList.Read();
                        break;
                    }
        case 0x4C: // Blackmagic RAW - Signed Integer
                    {
                        switch (Element_Size - Element_Offset)
                        {
                        case 1: {int8u  ValueI; Get_B1(ValueI, "Value"); Value.From_Number((int8s)ValueI);}; break;
                        case 2: {int16u ValueI; Get_B2(ValueI, "Value"); Value.From_Number((int16s)ValueI);}; break;
                        case 4: {int32u ValueI; Get_B4(ValueI, "Value"); Value.From_Number((int32s)ValueI);}; break;
                        case 8: {int64u ValueI; Get_B8(ValueI, "Value"); Value.From_Number((int64s)ValueI);}; break;
                        default: Value = __T("Unknown kind of integer value!");
                        }
                    }
                    break;
        case 0x4D: // Blackmagic RAW - Unsigned Integer
                    {
                        switch (Element_Size - Element_Offset)
                        {
                        case 1: {int8u  ValueI; Get_B1(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        case 2: {int16u ValueI; Get_B2(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        case 4: {int32u ValueI; Get_B4(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        case 8: {int64u ValueI; Get_B8(ValueI, "Value"); Value.From_Number(ValueI);}; break;
                        default: Value = __T("Unknown kind of integer value!");
                        }
                    }
        break;
        default: Value=__T("Unknown kind of value!");
   }

    switch (moov_meta_hdlr_Type)
    {
        case Elements::moov_meta_hdlr_mdir :
            {
                FILLING_BEGIN();
                    std::string Parameter;
                    if (Element_Code_Get(Element_Level-1)==Elements::moov_meta______)
                    {
                        if (moov_meta_ilst_xxxx_name_Name=="iTunMOVI" && Element_Size>8)
                        {
                            #if defined(MEDIAINFO_PROPERTYLIST_YES)
                                File_PropertyList MI;
                                Open_Buffer_Init(&MI);
                                Open_Buffer_Continue(&MI, Buffer+Buffer_Offset+8, (size_t)(Element_Size-8));
                                Open_Buffer_Finalize(&MI);
                                Merge(MI, Stream_General, 0, 0);
                            #endif //defined(MEDIAINFO_PROPERTYLIST_YES)
                        }
                        else
                            Metadata_Get(Parameter, moov_meta_ilst_xxxx_name_Name);
                    }
                    else
                        Metadata_Get(Parameter, Element_Code_Get(Element_Level-1));
                    if (Parameter=="Encoded_Application")
                    {
                        if (Value.find(__T("Nero AAC codec"))==0)
                        {
                            ZtringList List; List.Separator_Set(0, __T(" / "));
                            List.Write(Value);
                            Element_Info1(Parameter.c_str());
                            Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name, List(0), true);
                            Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Version, List(1), true);
                            Parameter.clear(); //Set as already filled
                        }
                    }
                    if (Parameter=="cdec")
                    {
                        if (Value.find(__T("ndaudio "))==0)
                        {
                            ZtringList List; List.Separator_Set(0, __T(" / "));
                            List.Write(Value);
                            Element_Info1(Parameter.c_str());
                            Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name, "Nero AAC codec", Unlimited, true, true);
                            Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name, List(0).substr(8, string::npos), true);
                            Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Settings, List(1), true);
                            Parameter.clear(); //Set as already filled
                        }
                    }
                    if (Parameter=="Compilation" || Parameter=="HDVideo" || Parameter=="iTunesU" || Parameter=="Podcast")
                    {
                        if (Value==__T("1"))
                            Value=__T("Yes");
                        else
                            Value.clear(); //This is usually set to 0 even if the user did not explicitely indicated something (default)
                    }
                    if (Parameter=="BPM")
                    {
                        if (Value==__T("0"))
                            Value.clear();
                    }
                    if (Parameter=="ContentType")
                    {
                             if (Value==__T("0"))  Value=__T("Movie");
                        else if (Value==__T("1"))  Value=__T("Music");
                        else if (Value==__T("2"))  Value=__T("Audiobook");
                        else if (Value==__T("5"))  Value=__T("Whacked Bookmark");
                        else if (Value==__T("6"))  Value=__T("Music Video");
                        else if (Value==__T("9"))  Value=__T("Short Film");
                        else if (Value==__T("10")) Value=__T("TV Show");
                        else if (Value==__T("11")) Value=__T("Booklet");
                        else if (Value==__T("14")) Value=__T("Ringtone");
                        else if (Value==__T("21")) Value=__T("Podcast");
                        else Value=__T("Unknown Type");
                        Fill(Stream_General, 0, General_ContentType, Value);
                    }
                    if (Parameter=="AppleStoreAccountType")
                    {
                        if (Value==__T("0"))
                            Value=__T("iTunes");
                        else
                            Value=__T("AOL");
                        Fill(Stream_General, 0, General_ServiceName, Value);
                    }
                    if (Parameter=="Rating")
                    {
                             if (Value==__T("0")) Value=__T("None");
                        else if (Value==__T("2")) Value=__T("Clean");
                        else Value=__T("Explicit");
                    }
                    if (Parameter=="AppleStoreCountry")
                    {
                             if (Value==__T("143441")) Value=__T("United States");
                        else if (Value==__T("143442")) Value=__T("France");
                        else if (Value==__T("143443")) Value=__T("Germany");
                        else if (Value==__T("143444")) Value=__T("United Kingdom");
                        else if (Value==__T("143445")) Value=__T("Austria");
                        else if (Value==__T("143446")) Value=__T("Belgium");
                        else if (Value==__T("143447")) Value=__T("Finland");
                        else if (Value==__T("143448")) Value=__T("Greece");
                        else if (Value==__T("143449")) Value=__T("Ireland");
                        else if (Value==__T("143450")) Value=__T("Italy");
                        else if (Value==__T("143451")) Value=__T("Luxembourg");
                        else if (Value==__T("143452")) Value=__T("Netherlands");
                        else if (Value==__T("143453")) Value=__T("Portugal");
                        else if (Value==__T("143454")) Value=__T("Spain");
                        else if (Value==__T("143455")) Value=__T("Canada");
                        else if (Value==__T("143456")) Value=__T("Sweden");
                        else if (Value==__T("143457")) Value=__T("Norway");
                        else if (Value==__T("143458")) Value=__T("Denmark");
                        else if (Value==__T("143459")) Value=__T("Switzerland");
                        else if (Value==__T("143460")) Value=__T("Australia");
                        else if (Value==__T("143461")) Value=__T("New Zealand");
                        else if (Value==__T("143462")) Value=__T("Japan");
                        else if (Value==__T("143463")) Value=__T("Hong Kong");
                        else if (Value==__T("143464")) Value=__T("Singapore");
                        else if (Value==__T("143466")) Value=__T("South Korea");
                        else if (Value==__T("143467")) Value=__T("India");
                        else if (Value==__T("143468")) Value=__T("Mexico");
                        else if (Value==__T("143469")) Value=__T("Russia");
                        else if (Value==__T("143470")) Value=__T("Taiwan");
                        else if (Value==__T("143471")) Value=__T("Vietnam");
                        else if (Value==__T("143473")) Value=__T("Malaysia");
                        else if (Value==__T("143474")) Value=__T("Philippines");
                        else if (Value==__T("143475")) Value=__T("Thailand");
                        else if (Value==__T("143476")) Value=__T("Indonesia");
                        else if (Value==__T("143479")) Value=__T("Saudi Arabia");
                        else if (Value==__T("143480")) Value=__T("Turkey");
                        else if (Value==__T("143481")) Value=__T("United Arab Emirates");
                        else if (Value==__T("143482")) Value=__T("Hungary");
                        else if (Value==__T("143483")) Value=__T("Chile");
                        else if (Value==__T("143485")) Value=__T("Panama");
                        else if (Value==__T("143487")) Value=__T("Romania");
                        else if (Value==__T("143488")) Value=__T("Maldives");
                        else if (Value==__T("143489")) Value=__T("Czech Republic");
                        else if (Value==__T("143492")) Value=__T("Ukraine");
                        else if (Value==__T("143494")) Value=__T("Croatia");
                        else if (Value==__T("143495")) Value=__T("Costa Rica");
                        else if (Value==__T("143498")) Value=__T("Qatar");
                        else if (Value==__T("143501")) Value=__T("Colombia");
                        else if (Value==__T("143502")) Value=__T("Venezuela");
                        else if (Value==__T("143503")) Value=__T("Brazil");
                        else if (Value==__T("143504")) Value=__T("Guatemala");
                        else if (Value==__T("143505")) Value=__T("Argentina");
                        else if (Value==__T("143506")) Value=__T("El Salvador");
                        else if (Value==__T("143507")) Value=__T("Peru");
                        else if (Value==__T("143508")) Value=__T("Dominican Republic");
                        else if (Value==__T("143509")) Value=__T("Ecuador");
                        else if (Value==__T("143510")) Value=__T("Honduras");
                        else if (Value==__T("143511")) Value=__T("Jamaica");
                        else if (Value==__T("143512")) Value=__T("Nicaragua");
                        else if (Value==__T("143513")) Value=__T("Paraguay");
                        else if (Value==__T("143514")) Value=__T("Uruguay");
                        else if (Value==__T("143516")) Value=__T("Egypt");
                        else if (Value==__T("143520")) Value=__T("Lithuania");
                        else if (Value==__T("143526")) Value=__T("Bulgaria");
                        else if (Value==__T("143529")) Value=__T("Kenya");
                        else if (Value==__T("143539")) Value=__T("The Bahamas");
                        else if (Value==__T("143541")) Value=__T("Barbados");
                        else if (Value==__T("143553")) Value=__T("Guyana");
                        else if (Value==__T("143555")) Value=__T("Belize");
                        else if (Value==__T("143556")) Value=__T("Bolivia");
                        else if (Value==__T("143558")) Value=__T("Iceland");
                        else if (Value==__T("143565")) Value=__T("Belarus");
                        else if (Value==__T("143583")) Value=__T("Fiji Islands");
                        else if (Value==__T("143597")) Value=__T("Papua New Guinea");
                    }
                    if (Parameter=="DISCSUBTITLE")
                    {
                        Fill(Stream_General, 0, General_Part, Value);
                        Parameter.clear(); //Set as already filled
                    }
                    if (!Parameter.empty())
                    {
                        Element_Info1(Parameter.c_str());
                        if (Value!=Retrieve(Stream_General, 0, Parameter.c_str()))
                            Fill(Stream_General, 0, Parameter.c_str(), Value);
                    }
                FILLING_END();
            }
            break;
        case Elements::moov_meta_hdlr_mdta :
            if(!moov_udta_meta_keys_List.empty())
            {
                FILLING_BEGIN();
                    std::string Parameter;
                    int64u keys_Pos=Element_Code_Get(Element_Level-1);
                    if (keys_Pos && keys_Pos<=moov_udta_meta_keys_List.size())
                        Metadata_Get(Parameter, moov_udta_meta_keys_List[keys_Pos-1]);
                    if (Parameter=="Recorded_Date" && Value.size()>=10 && Value[4]==__T(':') && Value[7]==__T(':'))
                    {
                        Value[4]=__T('-');
                        Value[7]=__T('-');
                    }
                    if (Parameter=="com.apple.quicktime.version")
                        Vendor_Version=Value.SubString(__T(""), __T(" "));
                    else if (Parameter=="com.apple.quicktime.player.version")
                        Vendor_Version=Value.SubString(__T(""), __T(" "));
                    else if (Parameter=="com.apple.quicktime.comment")
                        Fill(Stream_General, 0, General_Comment, Value, true);
                    else if (Parameter=="com.apple.quicktime.description")
                        Fill(Stream_General, 0, General_Description, Value, true);
                    else if (Parameter == "com.apple.quicktime.creationdate")
                        Fill(Stream_General, 0, General_Recorded_Date, Value);
                    else if (Parameter == "com.apple.quicktime.location.ISO6709")
                        Fill(Stream_General, 0, General_Recorded_Location, Value);
                    else if (Parameter == "com.apple.quicktime.make")
                        Fill(Stream_General, 0, General_Encoded_Hardware_CompanyName, Value);
                    else if (Parameter == "com.apple.quicktime.model")
                        Fill(Stream_General, 0, General_Encoded_Hardware_Name, Value);
                    else if (Parameter == "com.apple.quicktime.software")
                        Fill(Stream_General, 0, General_Encoded_Application_Name, Value);
                    else if (Parameter=="com.apple.finalcutstudio.media.uuid")
                        Fill(Stream_General, 0, "Media/UUID", Value);
                    else if (Parameter=="com.apple.finalcutstudio.media.history.uuid")
                        Fill(Stream_General, 0, "Media/History/UUID", Value);
                    else if (Parameter=="com.android.capture.fps")
                        FrameRate_Real=Value;
                    else if (Parameter=="com.android.manufacturer")
                        Fill(Stream_General, 0, General_Encoded_Hardware_CompanyName, Value);
                    else if (Parameter=="com.android.model")
                        Fill(Stream_General, 0, General_Encoded_Hardware_Name, Value);
                    else if (Parameter=="com.android.version")
                    {
                        Fill(Stream_General, 0, General_Encoded_OperatingSystem_CompanyName, "Google");
                        Fill(Stream_General, 0, General_Encoded_OperatingSystem_Name, "Android");
                        Fill(Stream_General, 0, General_Encoded_OperatingSystem_Version, Value);
                    }
                    else if (Parameter=="com.universaladid.idregistry")
                    {
                        Fill(Stream_General, 0, "UniversalAdID_Registry", Value);
                        Fill_SetOptions(Stream_General, 0, "UniversalAdID_Registry", "N NTY");
                        if (!Retrieve_IsEmpty(Stream_General, 0, "UniversalAdID_Value"))
                        {
                            Fill(Stream_General, 0, "UniversalAdID/String", Value+__T(" (")+Retrieve(Stream_General, 0, "UniversalAdID_Registry")+__T(")"), true);
                            Fill_SetOptions(Stream_General, 0, "UniversalAdID/String", "Y NTN");
                        }
                    }
                    else if (Parameter=="com.universaladid.idvalue")
                    {
                        Fill(Stream_General, 0, "UniversalAdID_Value", Value);
                        Fill_SetOptions(Stream_General, 0, "UniversalAdID_Value", "N NTY");
                        if (!Retrieve_IsEmpty(Stream_General, 0, "UniversalAdID_Registry"))
                        {
                            Fill(Stream_General, 0, "UniversalAdID/String", Value+__T(" (")+Retrieve(Stream_General, 0, "UniversalAdID_Registry")+__T(")"), true);
                            Fill_SetOptions(Stream_General, 0, "UniversalAdID/String", "Y NTN");
                        }
                    }
                    else if (Parameter == "location")
                        Fill(Stream_General, 0, General_Recorded_Location, Value);
                    else if (Parameter == "location-eng")
                        Fill(Stream_General, 0, General_Recorded_Location, Value);
                    else if (Parameter=="DisplayAspectRatio")
                    {
                        DisplayAspectRatio=Value;
                        size_t i=DisplayAspectRatio.find(':');
                        if (i!=string::npos)
                            DisplayAspectRatio.From_Number(Ztring(DisplayAspectRatio.substr(0, i)).To_float64()/Ztring(DisplayAspectRatio.substr(i+1)).To_float64(), 3);
                    }
                    else if (Parameter=="Encoded_With")
                    {
                        if (Value!=Retrieve(Stream_General, 0, General_Encoded_Application_Name))
                            Fill(Stream_General, 0, General_Encoded_Application_Name, Value);
                    }
                    else if (!Parameter.empty())
                        Fill(Stream_General, 0, Parameter.c_str(), Value, true);
                FILLING_END();
                moov_udta_meta_keys_ilst_Pos++;
            }
            else
                Param2("Keys atom is missing!", 0);
            break;
        case Elements::moov_udta_meta :
            {
                FILLING_BEGIN();
                    std::string Parameter;
                    Metadata_Get(Parameter, (int32u)Element_Code_Get(Element_Level-1));
                    if (!Parameter.empty())
                        Fill(Stream_General, 0, Parameter.c_str(), Value, true);
                FILLING_END();
            }
            break;
        default: ;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_ilst_xxxx_data_arri()
{
    //ARRI ProRes: same layouts as the ARRI MXF binary pack
    const std::string& Key=moov_udta_meta_keys_List[Element_Code_Get(Element_Level-1)-1];

    if (Key=="com.apple.proapps.color.asc-cdl")
    {
        if (Element_Size-Element_Offset!=44)
        {
            Skip_XX(Element_Size-Element_Offset,                "Data");
            return;
        }

        //Parsing
        static const char* Names[]={"CdlSaturation", "CdlSlope_R", "CdlSlope_G", "CdlSlope_B", "CdlOffset_R", "CdlOffset_G", "CdlOffset_B", "CdlPower_R", "CdlPower_G", "CdlPower_B"};
        float32 Values[10];
        Element_Begin1("ASC CDL");
        Skip_B4(                                                "Version");
        for (size_t i=0; i<10; i++)
            Get_BF4(Values[i],                                  Names[i]);
        Element_End0();

        //Filling
        FILLING_BEGIN();
            for (size_t i=0; i<10; i++)
                Fill(Stream_General, 0, (Key+'.'+Names[i]).c_str(), Ztring().From_Number(Values[i], 6), true);
        FILLING_END();
        return;
    }

    if (Key=="com.arri.camera.look.lut3d" || Key=="com.arri.camera.look.lut3d_with_cdl")
    {
        if (Element_Size-Element_Offset<28 || CC4(Buffer+Buffer_Offset+(size_t)Element_Offset+4)!=0x414C4F4B) //"ALOK"
        {
            Skip_XX(Element_Size-Element_Offset,                "Data");
            return;
        }

        //Parsing
        int64u Look_Start=Element_Offset;
        int32u HeaderSize, ScalingFactor;
        int16u MeshPoints=0, TargetColorSpace_Size=0;
        float32 Gain, Offset;
        string TargetColorSpace;
        Element_Begin1("ARRI Look");
        Get_B4 (HeaderSize,                                     "Size");
        Skip_C4(                                                "Signature");
        Skip_B2(                                                "Version");
        Skip_B2(                                                "Unknown");
        Get_B4 (ScalingFactor,                                  "Scaling factor");
        Get_BF4(Gain,                                           "Normalization gain");
        Get_BF4(Offset,                                         "Normalization offset");
        if (HeaderSize>=32 && Look_Start+HeaderSize<=Element_Size)
        {
            Get_B2 (MeshPoints,                                 "Mesh points");
            Get_B2 (TargetColorSpace_Size,                      "Target color space size");
            if (Element_Offset+TargetColorSpace_Size<=Look_Start+HeaderSize)
                Get_String(TargetColorSpace_Size, TargetColorSpace, "Target color space");
        }
        if (Look_Start+HeaderSize>Element_Offset && Look_Start+HeaderSize<=Element_Size)
            Skip_XX(Look_Start+HeaderSize-Element_Offset,       "Unknown");
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        Element_End0();

        //Filling
        FILLING_BEGIN();
            if (MeshPoints)
                Fill(Stream_General, 0, (Key+".MeshPoints").c_str(), MeshPoints, 10, true);
            Fill(Stream_General, 0, (Key+".ScalingFactor").c_str(), ScalingFactor, 10, true);
            Fill(Stream_General, 0, (Key+".Normalization_Gain").c_str(), Ztring().From_Number(Gain, 8), true);
            Fill(Stream_General, 0, (Key+".Normalization_Offset").c_str(), Ztring().From_Number(Offset, 8), true);
            if (!TargetColorSpace.empty())
                Fill(Stream_General, 0, (Key+".TargetColorSpace").c_str(), TargetColorSpace, true, true);
        FILLING_END();
        return;
    }

    if (Key=="com.arri.camera.look.information")
    {
        if (Element_Size-Element_Offset<10)
        {
            Skip_XX(Element_Size-Element_Offset,                "Data");
            return;
        }

        //Parsing
        int16u Name_Size;
        string Name;
        Element_Begin1("ARRI Look information");
        Skip_B4(                                                "Size");
        Skip_B4(                                                "Version");
        Get_B2 (Name_Size,                                      "Name size");
        if (Element_Offset+Name_Size>Element_Size)
            Name_Size=(int16u)(Element_Size-Element_Offset);
        Get_String(Name_Size, Name,                             "Name");
        Skip_XX(Element_Size-Element_Offset,                    "Padding");
        Element_End0();

        //Filling
        FILLING_BEGIN();
            Name.resize(strlen(Name.c_str()));
            if (!Name.empty())
                Fill(Stream_General, 0, Key.c_str(), Name, true, true);
        FILLING_END();
        return;
    }

    if (Key=="com.arri.camera.look.video_param" || Key=="com.arri.camera.look.video_param_with_target_colorspace")
    {
        //Parsing
        static const char* Names[]=
        {
            "Knee",
            "BlackGamma",
            "Gamma",
            "Saturation",
            "SaturationByHue_Red",
            "SaturationByHue_Yellow",
            "SaturationByHue_Green",
            "SaturationByHue_Cyan",
            "SaturationByHue_Blue",
            "SaturationByHue_Magenta",
            "VideoSlope_R",
            "VideoSlope_G",
            "VideoSlope_B",
            "VideoGamma_R",
            "VideoGamma_G",
            "VideoGamma_B",
            "VideoPedestal_R",
            "VideoPedestal_G",
            "VideoPedestal_B",
        };
        bool WithTargetColorSpace=Key.size()>sizeof("com.arri.camera.look.video_param");
        size_t Count=WithTargetColorSpace?19:10;
        if (Element_Size-Element_Offset<(WithTargetColorSpace?8:4)+Count*4)
        {
            Skip_XX(Element_Size-Element_Offset,                "Data");
            return;
        }
        float32 Values[19];
        int16u TargetColorSpace_Size;
        Element_Begin1("ARRI Video look parameters");
        if (WithTargetColorSpace)
            Skip_B4(                                            "Size");
        Skip_B2(                                                "Version");
        Skip_B2(                                                "Flags");
        for (size_t i=0; i<Count; i++)
            Get_BF4(Values[i],                                  Names[i]);
        if (WithTargetColorSpace)
        {
            if (Element_Offset+2<=Element_Size)
            {
                Get_B2 (TargetColorSpace_Size,                  "Target color space size");
                if (Element_Offset+TargetColorSpace_Size<=Element_Size)
                    Skip_String(TargetColorSpace_Size,          "Target color space");
            }
            Skip_XX(Element_Size-Element_Offset,                "Padding");
        }
        Element_End0();

        //Filling
        FILLING_BEGIN();
            for (size_t i=0; i<Count; i++)
                Fill(Stream_General, 0, (Key+'.'+Names[i]).c_str(), Ztring().From_Number(Values[i], 3), true);
        FILLING_END();
        return;
    }

    if (Key=="com.arri.camera.audio.Configuration")
    {
        if (Element_Size-Element_Offset!=4+5*24)
        {
            Skip_XX(Element_Size-Element_Offset,                "Data");
            return;
        }

        //Parsing
        static const char* Inputs[]={"", "A MIC 1", "A MIC 2", "A LINE 1", "A LINE 2", "B MIC", "B LINE", "B AES 1", "B AES 2", "C MIC", "C LINE", "C AES 1", "C AES 2", "Bluetooth"}; //Connector and signal type
        static const char* LevelModes[]={"FIX", "MAN", "MAN+L", "AUTO"}; //Gain control mode
        int8u Enabled;
        Element_Begin1("ARRI Audio configuration");
        Skip_B2(                                                "Version");
        Get_B1 (Enabled,                                        "Enabled");
        Skip_B1(                                                "Reserved");
        FILLING_BEGIN();
            Fill(Stream_General, 0, (Key+".Enabled").c_str(), Enabled?"Yes":"No", Unlimited, true, true);
        FILLING_END();
        for (size_t i=0; i<5; i++) //4 recording channels + talk-back channel
        {
            int16u Gain, HighpassFilter, Mute;
            int8u Input, LevelMode;
            Element_Begin1("Channel");
            Element_Info1(i+1);
            Get_B1 (Input,                                      "Input"); Param_Info1C(Input && Input<14, Inputs[Input]);
            Get_B1 (LevelMode,                                  "Level mode"); Param_Info1C(LevelMode<4, LevelModes[LevelMode]);
            Get_B2 (Gain,                                       "Gain"); Param_Info1(Ztring::ToZtring((int16s)Gain)+__T(" dB"));
            Get_B2 (HighpassFilter,                             "Highpass filter"); Param_Info1C(!HighpassFilter, "Off");
            Get_B2 (Mute,                                       "Mute");
            Skip_XX(16,                                         "Reserved");
            Element_End0();

            //Filling
            FILLING_BEGIN();
                if (!Input || Input>=14)
                    continue;
                string Prefix=Key+".Channel"+std::to_string(i+1)+'_';
                Fill(Stream_General, 0, (Prefix+"Input").c_str(), Inputs[Input], Unlimited, true, true);
                if (LevelMode<4)
                    Fill(Stream_General, 0, (Prefix+"LevelMode").c_str(), LevelModes[LevelMode], Unlimited, true, true);
                Fill(Stream_General, 0, (Prefix+"Gain").c_str(), (int16s)Gain, 10, true);
                if (HighpassFilter)
                    Fill(Stream_General, 0, (Prefix+"HighpassFilter").c_str(), HighpassFilter, 10, true);
                if (Mute)
                    Fill(Stream_General, 0, (Prefix+"Mute").c_str(), "Yes", Unlimited, true, true);
            FILLING_END();
        }
        Element_End0();
        return;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_ilst_xxxx_mean()
{
    Element_Name("Mean");

    //Parsing
    Skip_B4(                                                    "Unknown");
    Skip_UTF8(Element_Size-Element_Offset,                      "Value");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_ilst_xxxx_name()
{
    Element_Name("Name");

    //Parsing
    Skip_B4(                                                    "Unknown");
    Get_String(Element_Size-Element_Offset, moov_meta_ilst_xxxx_name_Name, "Value");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_xml()
{
    NAME_VERSION_FLAG("XML", 0); //ISO/IEC 14496-12
    INTEGRITY(moov_meta_hdlr_Type==Elements::moov_meta_hdlr_mp7t || moov_meta_hdlr_Type==Elements::moov_meta_hdlr_nrtm, "Bad meta type");

    //Parsing
    const char* Xml=(const char*)Buffer+Buffer_Offset+(size_t)Element_Offset;
    size_t Xml_Size=(size_t)(Element_Size-Element_Offset);
    Skip_XX(Element_Size-Element_Offset,                        "XML dump");

    FILLING_BEGIN();
        if (moov_meta_hdlr_Type==Elements::moov_meta_hdlr_nrtm)
            moov_meta_xml_NonRealTimeMeta(Xml, Xml_Size);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_meta_xml_NonRealTimeMeta(const char* Xml, size_t Xml_Size)
{
    //Sony Non-Real Time Metadata, read element by element for keeping what is before the end of a truncated box
    tfsxml_string p, b, n, v;
    if (tfsxml_init(&p, Xml, (unsigned)Xml_Size, 0))
        return;
    bool Root_IsFound=false;
    while (!Root_IsFound && !tfsxml_next(&p, &b))
        Root_IsFound=!tfsxml_strcmp_charp(b, "NonRealTimeMeta");
    if (!Root_IsFound || tfsxml_enter(&p))
        return;

    bool CreationDate_IsParsed=false, Device_IsParsed=false, Lens_IsParsed=false, LtcChangeTable_IsParsed=false;
    while (!tfsxml_next(&p, &b))
    {
        if (!CreationDate_IsParsed && !tfsxml_strcmp_charp(b, "CreationDate"))
        {
            CreationDate_IsParsed=true;
            while (!tfsxml_attr(&p, &n, &v))
                if (!tfsxml_strcmp_charp(n, "value"))
                {
                    Fill(Stream_General, 0, General_Recorded_Date, tfsxml_decode(v), true, true);
                    break;
                }
        }
        else if (!Device_IsParsed && !tfsxml_strcmp_charp(b, "Device"))
        {
            Device_IsParsed=true;
            bool manufacturer_IsFound=false, modelName_IsFound=false, serialNo_IsFound=false;
            string manufacturer, modelName, serialNo;
            while (!tfsxml_attr(&p, &n, &v))
            {
                if (!manufacturer_IsFound && !tfsxml_strcmp_charp(n, "manufacturer"))
                {
                    manufacturer_IsFound=true;
                    manufacturer=tfsxml_decode(v);
                }
                else if (!modelName_IsFound && !tfsxml_strcmp_charp(n, "modelName"))
                {
                    modelName_IsFound=true;
                    modelName=tfsxml_decode(v);
                }
                else if (!serialNo_IsFound && !tfsxml_strcmp_charp(n, "serialNo"))
                {
                    serialNo_IsFound=true;
                    serialNo=tfsxml_decode(v);
                }
            }
            if (manufacturer_IsFound)
            {
                Fill(Stream_General, 0, General_Encoded_Hardware_CompanyName, manufacturer, true, false);
                if (modelName_IsFound)
                    Fill(Stream_General, 0, General_Encoded_Hardware_Model, modelName, true, false);
                if (serialNo_IsFound)
                    Fill(Stream_General, 0, "SerialNumber", serialNo, true, false);
            }
        }
        else if (!Lens_IsParsed && !tfsxml_strcmp_charp(b, "Lens"))
        {
            Lens_IsParsed=true;
            while (!tfsxml_attr(&p, &n, &v))
                if (!tfsxml_strcmp_charp(n, "modelName"))
                {
                    Fill(Stream_General, 0, "LensModel", tfsxml_decode(v), true, true);
                    break;
                }
        }
        else if (!LtcChangeTable_IsParsed && !tfsxml_strcmp_charp(b, "LtcChangeTable"))
        {
            //Drop frame flag of the time code in the value of the first LTC change
            //(SMPTE ST 12-1 time address in hexadecimal, frames byte first, drop frame flag 0x40 of this byte)
            LtcChangeTable_IsParsed=true;
            if (tfsxml_enter(&p))
                break;
            while (!tfsxml_next(&p, &b))
            {
                if (tfsxml_strcmp_charp(b, "LtcChange"))
                    continue;
                while (!tfsxml_attr(&p, &n, &v))
                    if (!tfsxml_strcmp_charp(n, "value"))
                    {
                        if (v.len==8)
                        {
                            int Frames_Tens=v.buf[0];
                            if (Frames_Tens>='0' && Frames_Tens<='9')
                                Frames_Tens-='0';
                            else if (Frames_Tens>='A' && Frames_Tens<='F')
                                Frames_Tens-='A'-10;
                            else if (Frames_Tens>='a' && Frames_Tens<='f')
                                Frames_Tens-='a'-10;
                            else
                                Frames_Tens=-1;
                            if (Frames_Tens>=0)
                                NonRealTimeMeta_DropFrame=(Frames_Tens&0x4)?1:0;
                        }
                        break;
                    }
                break;
            }
            if (tfsxml_leave(&p))
                break;
        }
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_mvex()
{
    Element_Name("Movie Extends");

    moov_mvex_IsPresent=true;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_mvex_mehd()
{
    NAME_VERSION_FLAG("Movie Extends Header", 1);

    //Parsing
    int64u fragment_duration;
    Get_B_DEPENDOFVERSION(fragment_duration,                    "fragment_duration");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_mvex_trex()
{
    NAME_VERSION_FLAG("Movie Extends Defaults", 0);

    //Parsing
    int32u default_sample_duration;
    int32u default_sample_size;
    Get_B4 (moov_trak_tkhd_TrackID,                             "track_ID");
    Skip_B4(                                                    "default_sample_description_index");
    Get_B4 (default_sample_duration,                            "default_sample_duration");
    Get_B4 (default_sample_size,                                "default_sample_size");
    Element_Begin1("default_sample_flags");
        BS_Begin();
        Skip_S1(6,                                              "reserved");
        Skip_S1(2,                                              "sample_depends_on");
        Skip_S1(2,                                              "sample_is_depended_on");
        Skip_S1(2,                                              "sample_has_redundancy");
        Skip_S1(3,                                              "sample_padding_value");
        Skip_SB(                                                "sample_is_difference_sample");
        BS_End();
        Skip_B2(                                                "sample_degradation_priority");
    Element_End0();

    FILLING_BEGIN();
        Streams[moov_trak_tkhd_TrackID].mvex_trex_default_sample_duration=default_sample_duration;
        Streams[moov_trak_tkhd_TrackID].mvex_trex_default_sample_size=default_sample_size;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_mvhd()
{
    NAME_VERSION_FLAG("Movie header", 1);

    //Parsing
    Ztring Date_Created, Date_Modified;
    int64u Duration;
    float32 a, b, u, c, d, v, x, y, w;
    int32u Rate;
    int16u Volume;
    Get_DATE1904_DEPENDOFVERSION(Date_Created,                  "Creation time");
    Get_DATE1904_DEPENDOFVERSION(Date_Modified,                 "Modification time");
    Get_B4(moov_mvhd_TimeScale,                                 "Time scale"); Param_Info1(Ztring::ToZtring(moov_mvhd_TimeScale)+__T(" Hz"));
    Get_B_DEPENDOFVERSION(Duration,                             "Duration"); Param_Info1C(moov_mvhd_TimeScale, Ztring::ToZtring((int64u)Duration*1000/moov_mvhd_TimeScale)+__T(" ms"));
    Get_B4 (Rate,                                               "Preferred rate"); Param_Info1(Ztring::ToZtring(((float32)Rate)/0x10000));
    Get_B2 (Volume,                                             "Preferred volume"); Param_Info1(Ztring::ToZtring(((float32)Volume)/0x100));
    Skip_XX(10,                                                 "Reserved");
    Element_Begin1("Matrix structure");
        Get_BFP4(16, a,                                         "a (width scale)");
        Get_BFP4(16, b,                                         "b (width rotate)");
        Get_BFP4( 2, u,                                         "u (width angle)");
        Get_BFP4(16, c,                                         "c (height rotate)");
        Get_BFP4(16, d,                                         "d (height scale)");
        Get_BFP4( 2, v,                                         "v (height angle)");
        Get_BFP4(16, x,                                         "x (position left)");
        Get_BFP4(16, y,                                         "y (position top)");
        Get_BFP4( 2, w,                                         "w (divider)");
    Element_End0();
    Skip_B4(                                                    "Preview time");
    Skip_B4(                                                    "Preview duration");
    Skip_B4(                                                    "Poster time");
    Skip_B4(                                                    "Selection time");
    Skip_B4(                                                    "Selection duration");
    Skip_B4(                                                    "Current time");
    Skip_B4(                                                    "Next track ID");

    FILLING_BEGIN();
        //if (moov_mvhd_TimeScale)
        //{
            //int32u Duration=(int32u)(((float)Duration)/TimeScale*1000);
            //Fill("Duration", Duration);
        //}
        if (Date_Created.find(__T('\r'))!=std::string::npos)
            Date_Created.resize(Date_Created.find(__T('\r')));
        if (Date_Created.find(__T('\n'))!=std::string::npos)
            Date_Created.resize(Date_Created.find(__T('\n')));
        Fill(Stream_General, 0, "Encoded_Date", Date_Created);
        if (Date_Modified.find(__T('\r'))!=std::string::npos)
            Date_Modified.resize(Date_Modified.find(__T('\r')));
        if (Date_Modified.find(__T('\n'))!=std::string::npos)
            Date_Modified.resize(Date_Modified.find(__T('\n')));
        Fill(Stream_General, 0, "Tagged_Date", Date_Modified);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak()
{
    Element_Name("Track");

    //Looking for a track header located after other boxes of the track, their parsing needs its content
    const auto TotalSize=Element_TotalSize_Get();
    const auto IsInBuffer=[&](int64u End) //Else waits for the data, when it can come and fits in the buffer
    {
        if (End<=Element_Size)
            return true;
        if (End<=Buffer_MaximumSize/2 && File_Offset+Buffer_Offset+End<=File_Size)
            Element_WaitForMoreData();
        return false;
    };
    int64u tkhd_Begin=0, tkhd_End=0;
    for (int64u Pos=0; Pos+8<=TotalSize && IsInBuffer(Pos+8);)
    {
        int64u Size=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Pos);
        const auto Name=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Pos+4);
        int64u Begin=Pos+8;
        if (Size==1)
        {
            Begin+=8;
            if (Begin>TotalSize || !IsInBuffer(Begin))
                break;
            Size=BigEndian2int64u(Buffer+Buffer_Offset+(size_t)Pos+8);
        }
        else if (Size<8)
            Size=TotalSize-Pos; //Up to the end of the track
        if (Size<Begin-Pos || Size>TotalSize-Pos)
            break;
        if (Name==Elements::moov_trak_tkhd)
        {
            const auto ContentSize=Pos+Size-Begin;
            if (Pos && ContentSize>=84 && IsInBuffer(Pos+Size) && (ContentSize>=96 || !Buffer[Buffer_Offset+(size_t)Begin])) //One smaller than the content of its version is left to the parsing in order
            {
                tkhd_Begin=Begin;
                tkhd_End=Pos+Size;
            }
            break;
        }
        Pos+=Size;
    }
    if (Element_IsWaitingForMoreData())
        return;

    Fill_Flush();
    moov_trak_tkhd_TrackID=(int32u)-1;
    moov_trak_tkhd_ParsedFirst_Offset=(int64u)-1;
    moov_trak_tkhd_Width=0;
    moov_trak_tkhd_Height=0;
    moov_trak_tkhd_DisplayAspectRatio=0;
    moov_trak_tkhd_Rotation=0;
    Stream_Prepare(Stream_Max); //clear filling
    const auto Temp=Streams.find((int32u)-1);
    if (Temp!=Streams.end())
    {
        if (Stream==Temp)
            Stream=Streams.end();
        Streams.erase(Temp);
    }
    Fill(StreamKind_Last, StreamPos_Last, General_StreamOrder, StreamOrder);
    ++StreamOrder;

    //Parsing first the track header located after other boxes
    if (tkhd_End)
    {
        #if MEDIAINFO_TRACE
            const auto Trace_Activated_Save=Trace_Activated;
            Trace_Activated=false; //Shown at its place
        #endif //MEDIAINFO_TRACE
        const auto Element_Size_Save=Element_Size;
        Element_Offset=tkhd_Begin;
        Element_Size=tkhd_End;
        Element_Begin0(); //Its element info is not for the track
        moov_trak_tkhd();
        Element_End0();
        Element_Offset=0;
        Element_Size=Element_Size_Save;
        #if MEDIAINFO_TRACE
            Trace_Activated=Trace_Activated_Save;
        #endif //MEDIAINFO_TRACE
        moov_trak_tkhd_ParsedFirst_Offset=File_Offset+Buffer_Offset+tkhd_Begin;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_edts()
{
    Element_Name("Edit");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_edts_elst()
{
    NAME_VERSION_FLAG("Edit List", 1);

    //Parsing
    int32u Count;
    Get_B4 (Count,                                              "Number of entries");
    auto& Stream=Streams[moov_trak_tkhd_TrackID];
    Loop_CheckValue(Count, 8, "entry_count");
    for (int32u Pos=0; Pos<Count; Pos++)
    {
        stream::edts_struct edts;
        Element_Begin1("Entry");
        Get_B_DEPENDOFVERSION(edts.Duration,                    "Track duration"); Param_Info2C(moov_mvhd_TimeScale, (int64u)edts.Duration*1000/moov_mvhd_TimeScale, " ms");
        Get_BS_DEPENDOFVERSION(edts.Delay,                      "Media time"); Param_Info2C(edts.Delay > 0, edts.Delay, " / media header time scale");
        Get_B4 (edts.Rate,                                      "Media rate"); Param_Info1(((float)edts.Rate)/0x10000);
        Element_End0();

        Stream.edts.push_back(edts);
    }

    #if MEDIAINFO_CONFORMANCE
        if (Count)
            Stream.FirstOutputtedDecodedSample=Stream.edts.front().Delay;
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_load()
{
    Element_Name("Preload");

    //Parsing
    Info_B4(PreloadTime,                                        "Preload time"); Param_Info2C(moov_mvhd_TimeScale, PreloadTime*1000/moov_mvhd_TimeScale, " ms");
    Info_B4(PreloadFlags,                                       "Flags");
        Skip_Flags(PreloadFlags, 0,                             "PreloadAlways");
        Skip_Flags(PreloadFlags, 1,                             "TrackEnabledPreload");
    Info_B4(HintFlags,                                          "Hint flags");
        Skip_Flags(HintFlags,  2,                               "KeepInBuffer");
        Skip_Flags(HintFlags,  8,                               "HighQuality");
        Skip_Flags(HintFlags, 20,                               "SingleFieldPlayback");
        Skip_Flags(HintFlags, 26,                               "DeinterlaceFields");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia()
{
    Element_Name("Media");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_elng()
{
    NAME_VERSION_FLAG("Extended language", 0);

    //Parsing
    Ztring Value;
    Get_UTF8 (Element_Size-Element_Offset, Value,               "Value");

    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Language), Value, true);
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_hdlr()
{
    NAME_VERSION_FLAG("Handler Reference", 0);

    //Parsing
    Ztring Title;
    int32u Type, SubType, Manufacturer;
    Get_C4 (Type,                                               "Component type");
    Get_C4 (SubType,                                            "Component subtype");
    Get_C4 (Manufacturer,                                       "Component manufacturer");
    Skip_B4(                                                    "Component flags");
    Skip_B4(                                                    "Component flags mask");
    if (Element_Offset<Element_Size)
    {
        //Found 3 types, whatever is the ftyp:
        //- copy of Type
        //- QuickTime style
        //- ISO style (with or without '\0')
        //With sometimes sub-boxes

        //If it is a copy of Type
        bool NameIsParsed=false;
        if (Element_Offset+4==Element_Size || (Element_Offset+4<Element_Size && Buffer[Buffer_Offset+(size_t)Element_Offset+4]=='\0'))
        {
            int32u SubType2;
            Peek_B4(SubType2);
            if (SubType2==SubType)
            {
                Skip_C4(                                        "Component name");
                NameIsParsed=true;
            }
        }
        //QuickTime style or ISO style
        if (!NameIsParsed)
        {
            //Looking for trailing nul
            size_t Pos=(size_t)Element_Offset;
            while (Pos<Element_Size && Buffer[Buffer_Offset+Pos]!='\0')
                Pos++;

            //Trying to guess if it is QuickTime style, with all invalid "flavors" found in files (lot of zeroes in the name, size includes the size byte...)
            int8u Size;
            Peek_B1(Size);
            bool IsMacStyle;
            if (Size>=0x20 && Size<0x7F && Pos+1==Element_Size && !IsQt())
                IsMacStyle=false; //ISO style fully filling the box, a printable ASCII first character may match the QuickTime style tests by chance
            else if (Size<0x20 || Element_Offset+1+Size==Element_Size || Element_Offset+1+Size==Pos || (Pos+1<Element_Size && Element_Offset+2+Size==Pos))
            {
                IsMacStyle=true;
                if (Element_Offset+Size==Element_Size)
                    Size--;
            }
            else
                IsMacStyle=false;

            //Parsing
            if (IsMacStyle)
            {
                Skip_B1(                                        IsQt()?"Component name size":"Component name size (not in specs)"); // This is an invalid stream if MP4
                if (Element_Offset+Size<=Element_Size)
                    Get_MacRoman(Size, Title,                   "Component name");
                else
                    Skip_XX(Element_Size-Element_Offset,        "Component name decoding issue, skiping");
            }
            else
            {
                Get_UTF8(Pos-Element_Offset, Title,             "Component name");
                if (Element_Offset<Element_Size)
                    Element_Offset++; // Skip trailing nul
            }
        }
        
        if (Title.find(__T("Handler"))!=string::npos || Title.find(__T(" handler"))!=string::npos || Title.find(__T("Gestionnaire "))==0 || Title.find(__T("Module "))==0 || Title.find(__T("Gestor "))==0 || Title.find(__T("Procedura "))==0)
            Title.clear(); //This is not a Title
    }

    FILLING_BEGIN();
        if (!Title.empty() && Retrieve_IsEmpty(Stream_General, 0, General_Title)) Fill(StreamKind_Last, StreamPos_Last, "Title",    Title);

        switch (SubType)
        {
            case Elements::moov_trak_mdia_hdlr_clcp :
                if (StreamKind_Last!=Stream_Text)
                {
                    Stream_Prepare(Stream_Text);
                }
                break;
            case Elements::moov_trak_mdia_hdlr_data :
                if (StreamKind_Last!=Stream_Other)
                {
                    Stream_Prepare(Stream_Other);
                    Fill(Stream_Other, StreamPos_Last, Other_Type, "Data");
                }
                break;
            case Elements::moov_trak_mdia_hdlr_soun :
                if (StreamKind_Last!=Stream_Audio)
                {
                    Stream_Prepare(Stream_Audio);
                }
                break;
            case Elements::moov_trak_mdia_hdlr_vide :
                if (StreamKind_Last!=Stream_Video)
                {
                    Stream_Prepare(Stream_Video);
                }
                break;
            case Elements::moov_trak_mdia_hdlr_text :
            case Elements::moov_trak_mdia_hdlr_sbtl :
                if (StreamKind_Last!=Stream_Text)
                {
                    if (Streams[moov_trak_tkhd_TrackID].IsChapter)
                        Stream_Prepare(Stream_Menu);
                    else
                    {
                        Stream_Prepare(Stream_Text);
                        if (SubType!=Elements::moov_trak_mdia_hdlr_text)
                            Fill(Stream_Text, StreamPos_Last, Text_MuxingMode, Ztring().From_CC4(SubType));
                    }
                }
                break;
            case Elements::moov_trak_mdia_hdlr_twen :
                if (StreamKind_Last!=Stream_Text)
                {
                    Stream_Prepare(Stream_Other);
                    Fill(Stream_Other, StreamPos_Last, Other_Type, "Tween");
                }
                break;
            case Elements::moov_trak_mdia_hdlr_tmcd :
                if (StreamKind_Last!=Stream_Text)
                {
                    Stream_Prepare(Stream_Other);
                    Fill(Stream_Other, StreamPos_Last, Other_Type, "Time code");
                    Fill(Stream_Other, StreamPos_Last, Other_Format, "QuickTime TC");
                }
                break;
            case Elements::moov_trak_mdia_hdlr_subp :
                if (StreamKind_Last!=Stream_Text)
                {
                    Stream_Prepare(Stream_Text);
                    //CodecID_Fill(__T("subp"), Stream_Text, StreamPos_Last, InfoCodecID_Format_Mpeg4); //Prioritizing ObjectTypeIndication over SubType
                    //Fill(StreamKind_Last, StreamPos_Last, Text_Codec, "subp");
                }
                break;
            case Elements::moov_trak_mdia_hdlr_subt :
                if (StreamKind_Last!=Stream_Text)
                {
                    Stream_Prepare(Stream_Text);
                }
                break;
            case Elements::moov_trak_mdia_hdlr_MPEG :
                mdat_MustParse=true; //Data is in MDAT
                break;
            case Elements::moov_trak_mdia_hdlr_alis :
                //Stream_Prepare(Stream_Other);
                //Fill(Stream_Other, StreamPos_Last, Other_Type, "Alias"); //TODO: what is the meaning of such hdlr?
                break;
            case Elements::moov_trak_mdia_hdlr_hint :
                if (StreamKind_Last==Stream_Max) //Note: some files have both vmhd and hmhd, I don't know the meaning of such header, so skipping hmhd for the moment
                {
                    Stream_Prepare(Stream_Other);
                    Fill(Stream_Other, StreamPos_Last, Other_Type, "Hint");
                    Streams[moov_trak_tkhd_TrackID].StreamKind=Stream_Other;
                    Streams[moov_trak_tkhd_TrackID].StreamPos=StreamPos_Last;
                }
                break;
            case Elements::moov_trak_mdia_hdlr_ocsm :
                if (StreamKind_Last!=Stream_Other)
                    Stream_Prepare(Stream_Other);
                Fill(Stream_Other, StreamPos_Last, Other_Type, "Object content information");
                break;
            case Elements::moov_trak_mdia_hdlr_odsm :
                if (StreamKind_Last!=Stream_Other)
                    Stream_Prepare(Stream_Other);
                Fill(Stream_Other, StreamPos_Last, Other_Type, "Object description");
                break;
            case Elements::moov_trak_mdia_hdlr_sdsm :
                if (StreamKind_Last!=Stream_Other)
                    Stream_Prepare(Stream_Other);
                Fill(Stream_Other, StreamPos_Last, Other_Type, "Scene description");
                break;
            default:
                if (!Streams[moov_trak_tkhd_TrackID].hdlr_SubType) //TODO: check what is the best method to detect SubType (moov_trak_mdia_hdlr vs moov_trak_mdia_minf_hdlr)
                {
                    Streams[moov_trak_tkhd_TrackID].hdlr_Type=Type;
                    Streams[moov_trak_tkhd_TrackID].hdlr_SubType=SubType;
                    Streams[moov_trak_tkhd_TrackID].hdlr_Manufacturer=Manufacturer;
                }
        }

        if (StreamKind_Last!=Stream_Max)
        {
            Streams[moov_trak_tkhd_TrackID].StreamKind=StreamKind_Last;
            Streams[moov_trak_tkhd_TrackID].StreamPos=StreamPos_Last;
        }

        if (Manufacturer!=0x00000000)
        {
            if (Vendor==0x00000000)
                Vendor=Manufacturer;
            else if (Vendor!=Manufacturer)
                Vendor=0xFFFFFFFF; //Two names, this is two much
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_imap()
{
    Element_Name("Non-primary source input map");

    //Parsing
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_imap_sean()
{
    //Parsing
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_imap_sean___in()
{
    Element_Name("Input");

    //Parsing
    Skip_B4(                                                    "Atom ID");
    Skip_B2(                                                    "Zero");
    Skip_B2(                                                    "Number of internal atoms");
    Skip_B4(                                                    "Zero");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_imap_sean___in___ty()
{
    Element_Name("Input type");

    //Parsing
    Info_B4(TypeModifierName,                                   "Type modifier name"); Param_Info1(Mpeg4_TypeModifierName(TypeModifierName));
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_imap_sean___in_dtst()
{
    //Parsing
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_C4(                                                    "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_imap_sean___in_obid()
{
    Element_Name("Object ID");

    //Parsing
    Skip_B4(                                                    "Object ID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_mdhd()
{
    NAME_VERSION_FLAG("Media Header", 1);

    //Parsing
    Ztring Date_Created, Date_Modified;
    int64u Duration;
    int32u TimeScale;
    int16u Language;
    Get_DATE1904_DEPENDOFVERSION(Date_Created,                  "Creation time");
    Get_DATE1904_DEPENDOFVERSION(Date_Modified,                 "Modification time");
    Get_B4(TimeScale,                                           "Time scale");
    Get_B_DEPENDOFVERSION(Duration,                             "Duration"); Param_Info2C(TimeScale, Duration*1000/TimeScale, " ms");
    Get_B2 (Language,                                           "Language"); Param_Info1(Language_Get(Language));
    Skip_B2(                                                    "Quality");

    FILLING_BEGIN();
        if (Retrieve_IsEmpty(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Language))) //elng has priority
            Fill(StreamKind_Last, StreamPos_Last, "Language", Language_Get(Language));
        Streams[moov_trak_tkhd_TrackID].mdhd_Duration=Duration;
        Streams[moov_trak_tkhd_TrackID].mdhd_TimeScale=TimeScale;

        //Coherency tests
        if (Streams[moov_trak_tkhd_TrackID].tkhd_Duration*1.01>=Duration*0.99 && Streams[moov_trak_tkhd_TrackID].tkhd_Duration*0.99<=Duration*1.01 && TimeScale && moov_mvhd_TimeScale!=TimeScale && moov_mvhd_TimeScale)
        {
            float64 Ratio=((float64)TimeScale)/((float64)moov_mvhd_TimeScale);
            Streams[moov_trak_tkhd_TrackID].tkhd_Duration=float64_int64s(Streams[moov_trak_tkhd_TrackID].tkhd_Duration/Ratio);
            Clear(StreamKind_Last, StreamPos_Last, "Duration_Source");
            Fill(StreamKind_Last, StreamPos_Last, "Duration", float64_int64s(((float64)Streams[moov_trak_tkhd_TrackID].tkhd_Duration)*1000/((float64)moov_mvhd_TimeScale)), 10, true);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf()
{
    Element_Name("Media Information");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_code()
{
    Element_Name("code (found in Avid?)");

    //Parsing
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_code_sean()
{
    Element_Name("sean (found in Avid?)");

    //Parsing
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_code_sean_RU_A()
{
    Element_Name("RU*A (found in Avid?)");

    //Parsing
    Ztring Path;
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Get_UTF8(Element_Size-Element_Offset, Path,                 "Path?");

    FILLING_BEGIN();
        Streams[moov_trak_tkhd_TrackID].File_Name=Path;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_dinf()
{
    Element_Name("Data Information");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_dinf_url_()
{
    NAME_VERSION_FLAG("Data Location", 0);

    //Parsing
    Skip_UTF8(Element_Size-Element_Offset,                      "location");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_dinf_urn_()
{
    NAME_VERSION_FLAG("Data Name", 0);

    //Parsing
    Skip_UTF8(Element_Size-Element_Offset,                      "name TODO location after null string");
    //Skip_UTF8(Element_Size,                                     location);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_dinf_dref()
{
    NAME_VERSION_FLAG("Data Reference", 0);

    //Parsing
    Skip_B4(                                                    "entry_count");
}

//---------------------------------------------------------------------------
static const size_t MacAlias_Size=16;
static const char* MacAlias[MacAlias_Size]=
{
    "Directory Name",
    "Directory IDs",
    "Absolute Path",
    "AppleShare Zone Name",
    "AppleShare Server Name",
    "AppleShare User Name",
    "Driver Name",
    NULL,
    NULL,
    "Revised AppleShare info",
    "AppleRemoteAccess dialup info",
    NULL,
    NULL,
    NULL,
    "file name (Unicode)?",
    "volume name (Unicode)?",
};
void File_Mpeg4::moov_trak_mdia_minf_dinf_dref_alis()
{
    NAME_VERSION_FLAG("Alias", 0); //bit 0 = external/internal data

    //Often empty
    bool IsInternal;
        Get_Flags (Flags,    0, IsInternal,                     "IsInternal");
    if (IsInternal)
        return; //Internal stream, no alias

    //Parsing
    Ztring file_name_string, volume_name_string, Directory_Name;
    int16u record_size, record_version, alias_kind;
    int8u volume_name_string_length, file_name_string_length;
    Element_Begin1("Mac OS Alias Record");
    Skip_B4(                                                    "user type name/app creator code");
    Get_B2 (record_size,                                        "record size");
    Get_B2 (record_version,                                     "record version");
    if (record_version!=2)
    {
        Skip_XX(Element_Size-Element_Offset,                    "unknown");
        return;
    }
    int64u End=Element_Offset-8+record_size;
    if (End>Element_Size)
        End=Element_Size; //Found one file having record_size = the size of the atom, header included
    Get_B2 (alias_kind,                                         "alias kind"); Param_Info1(alias_kind?"directory":"file");
    Get_B1 (volume_name_string_length,                          "volume name string length");
    if (volume_name_string_length>27)
        volume_name_string_length=27;
    Get_UTF8(volume_name_string_length, volume_name_string,     "volume name string");
    if (volume_name_string_length<27)
        Skip_XX(27-volume_name_string_length,                   "volume name string padding");
    Skip_B4(                                                    "volume created mac local date"); //seconds since beginning 1904 to 2040
    Skip_B2(                                                    "file system type");
    Skip_B2(                                                    "drive type");
    Skip_B4(                                                    "parent directory ID");
    Get_B1 (file_name_string_length,                            "file name string length");
    if (file_name_string_length>99)
        file_name_string_length=99;
    Get_UTF8(file_name_string_length, file_name_string,         "file name string");
    if (file_name_string_length<63)
        Skip_XX(63-file_name_string_length,                     "file name string padding");
    if (file_name_string_length<=63)
        Skip_B4(                                                "file number");
    else if (file_name_string_length<67)
        Skip_XX(67-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=67)
        Skip_B4(                                                "file created mac local date");
    else if (file_name_string_length<71)
        Skip_XX(71-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=71)
        Skip_B4(                                                "file type name");
    else if (file_name_string_length<75)
        Skip_XX(75-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=75)
        Skip_B4(                                                "file creator name");
    else if (file_name_string_length<79)
        Skip_XX(79-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=79)
        Skip_B2(                                                "next level up from alias");
    else if (file_name_string_length<81)
        Skip_XX(81-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=81)
        Skip_B2(                                                "next level down to target");
    else if (file_name_string_length<83)
        Skip_XX(83-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=83)
        Skip_B4(                                                "volume attributes");
    else if (file_name_string_length<87)
        Skip_XX(87-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=87)
        Skip_B2(                                                "volume file system ID");
    else if (file_name_string_length<89)
        Skip_XX(89-file_name_string_length,                     "file name string padding (hack)");
    if (file_name_string_length<=89)
        Skip_XX(10,                                             "Reserved");
    else if (file_name_string_length<99)
        Skip_XX(99-file_name_string_length,                     "file name string padding (hack)");
    while(Element_Offset<End)
    {
        Element_Begin0();
        Trusted++;
        int16u type, size;
        Get_B2 (type,                                           "type");
        if (type==0xFFFF)
        {
            Skip_XX(End-Element_Offset,                         "Padding");
            break;
        }
        if (type<MacAlias_Size && MacAlias[type])
        {
            Param_Info1(MacAlias[type]);
            Element_Info1(MacAlias[type]);
        }
        else
            Element_Info1(Ztring::ToZtring(type));
        Get_B2 (size,                                           "size");
        switch (type)
        {
            case 0x0000 :
                        Get_UTF8(size, Directory_Name,          "Data");
                        break;
            case 0x000E :
                        {
                        int16u size2;
                        Peek_B2(size2);
                        if (2+size2*2==size)
                        {
                            Skip_B2(                            "size2");
                            Get_UTF16B (size2*2, file_name_string, "Data");
                        }
                        else
                        {
                            Info_UTF8(size, Data,               "Data"); //We try, for info...
                            Element_Info1(Data);
                        }
                        }
                        break;
            case 0x000F :
                        {
                        int16u size2;
                        Peek_B2(size2);
                        if (2+size2*2==size)
                        {
                            Skip_B2(                            "size2");
                            Skip_UTF16B(size2*2,                "Data");
                        }
                        else
                        {
                            Info_UTF8(size, Data,               "Data"); //We try, for info...
                            Element_Info1(Data);
                        }
                        }
                        break;
            default     :
                        {
                        Info_UTF8(size, Data,                   "Data"); //We try, for info...
                        Element_Info1(Data);
                        }
        }
        if (size%2)
            Skip_B1(                                            "Padding");
        Element_End0();
    }
    Element_End0();

    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Padding");

    FILLING_BEGIN();
        if (Streams[moov_trak_tkhd_TrackID].File_Name.empty()) //Priority to "code" version
        {
            if (!Directory_Name.empty())
            {
                Streams[moov_trak_tkhd_TrackID].File_Name+=Directory_Name;
                Streams[moov_trak_tkhd_TrackID].File_Name+=__T('/'); //"/" on every platform, as Source
            }
            Streams[moov_trak_tkhd_TrackID].File_Name+=file_name_string;
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_dinf_dref_rsrc()
{
    Element_Name("Resource alias");

    //Parsing
    Skip_B4(                                                    "Flags"); //bit 0 = external/internal data
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_gmhd()
{
    Element_Name("Generic Media Header");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_gmhd_gmin()
{
    NAME_VERSION_FLAG("Generic Media Info", 0);

    //Parsing
    Skip_B2(                                                    "Graphics mode");
    Skip_B2(                                                    "Opcolor (red)");
    Skip_B2(                                                    "Opcolor (green)");
    Skip_B2(                                                    "Opcolor (blue)");
    Skip_B2(                                                    "Balance");
    Skip_B2(                                                    "Reserved");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_gmhd_tmcd()
{
    Element_Name("TimeCode");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_gmhd_tcmi()
{
    moov_trak_mdia_minf_gmhd_tmcd_tcmi();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_gmhd_tmcd_tcmi()
{
    NAME_VERSION_FLAG("TimeCode Media Information", 0);

    //Parsing
    int8u FontNameSize;
    bool IsVisual;
        Get_Flags (Flags,    0, IsVisual,                       "IsVisual");
    Skip_B2(                                                    "Text font");
    Info_B2(TextFace,                                           "Text face");
        Skip_Flags(TextFace, 0,                                 "Bold");
        Skip_Flags(TextFace, 1,                                 "Italic");
        Skip_Flags(TextFace, 2,                                 "Underline");
        Skip_Flags(TextFace, 3,                                 "Outline");
        Skip_Flags(TextFace, 4,                                 "Shadow");
        Skip_Flags(TextFace, 5,                                 "Condense");
        Skip_Flags(TextFace, 6,                                 "Extend");
    if (Element_Size>=25 && 25+(int64u)Buffer[Buffer_Offset+24]==Element_Size)
        Skip_BFP4(16,                                           "Text size"); //Non-Standard, but found in several files
    else
        Skip_B2(                                                "Text size");
    Skip_B2(                                                    "Text color (red)");
    Skip_B2(                                                    "Text color (green)");
    Skip_B2(                                                    "Text color (blue)");
    Skip_B2(                                                    "Background color (red)");
    Skip_B2(                                                    "Background color (green)");
    Skip_B2(                                                    "Background color (blue)");
    Get_B1 (FontNameSize,                                       "Font name size");
    Skip_UTF8(FontNameSize,                                     "Font name");

    FILLING_BEGIN();
        Streams[moov_trak_tkhd_TrackID].TimeCode_IsVisual=IsVisual;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_hint()
{
    NAME_VERSION_FLAG("Hint", 0);

    //Parsing
    Skip_B2(                                                    "Maximum packet delivery unit");
    Skip_B2(                                                    "Average packet delivery unit");
    Skip_B4(                                                    "Maximum bit rate");
    Skip_B4(                                                    "Average bit rate");
    Skip_B4(                                                    "Reserved");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_hdlr()
{
    moov_trak_mdia_hdlr();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_hmhd()
{
    if (StreamKind_Last == Stream_Max) //Note: some files have both vmhd and hmhd, I don't know the meaning of such header, so skipping hmhd for the moment
    {
        Stream_Prepare(Stream_Other);
        Fill(Stream_Other, StreamPos_Last, Other_Type, "Hint");
        Streams[moov_trak_tkhd_TrackID].StreamKind = Stream_Other;
        Streams[moov_trak_tkhd_TrackID].StreamPos = StreamPos_Last;
    }

    NAME_VERSION_FLAG("Hint Media Header", 0);

    //Parsing
    Skip_B2(                                                    "maxPDUsize");
    Skip_B2(                                                    "avgPDUsize");
    Skip_B4(                                                    "maxbitrate");
    Skip_B4(                                                    "avgbitrate");
    Skip_B4(                                                    "reserved");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_nmhd()
{
    NAME_VERSION_FLAG("Null Media Header", 0);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_smhd()
{
    if (StreamKind_Last != Stream_Audio) {
        Stream_Prepare(Stream_Audio);
        Streams[moov_trak_tkhd_TrackID].StreamKind = Stream_Audio;
        Streams[moov_trak_tkhd_TrackID].StreamPos = StreamPos_Last;
    }

    NAME_VERSION_FLAG("Sound Media Header", 0);

    //Parsing
    Skip_B2(                                                    "Audio balance");
    Skip_B2(                                                    "Reserved");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_vmhd()
{
    if (StreamKind_Last != Stream_Video) {
        Stream_Prepare(Stream_Video);
        Streams[moov_trak_tkhd_TrackID].StreamKind = Stream_Video;
        Streams[moov_trak_tkhd_TrackID].StreamPos = StreamPos_Last;
    }

    NAME_VERSION_FLAG("Video Media Header", 0)

    //Parsing
    Skip_B2(                                                    "Graphic mode");
    Skip_B2(                                                    "Graphic mode color R");
    Skip_B2(                                                    "Graphic mode color G");
    Skip_B2(                                                    "Graphic mode color B");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_sthd()
{
    if (StreamKind_Last != Stream_Text) {
        Stream_Prepare(Stream_Text);
        Streams[moov_trak_tkhd_TrackID].StreamKind = Stream_Text;
        Streams[moov_trak_tkhd_TrackID].StreamPos = StreamPos_Last;
    }

    NAME_VERSION_FLAG("Subtitle Media Header", 0)
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl()
{
    Element_Name("Sample Table");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_co64()
{
    NAME_VERSION_FLAG("Chunk offset", 0);

    int64u Offset;
    int32u Count;
    Get_B4 (Count,                                              "Number of entries");

    Loop_CheckValue(Count, 8, "entry_count");
    if (Count==0)
        return;

    auto& Stream=Streams[moov_trak_tkhd_TrackID];
    std::vector<int64u> &stco=Stream.stco;
    auto HandleAllContent = Stream.TimeCode || Stream.IsCaption || (Stream.Parsers.empty() && Stream.StreamKind == Stream_Video) || (!Stream.Parsers.empty() && Stream.MayHaveCaption);
    stco.resize((Count<FrameCount_MaxPerStream || HandleAllContent)?Count:FrameCount_MaxPerStream);
    int64u* stco_Data=&stco[0];

    for (int32u Pos=0; Pos<Count; Pos++)
    {
        //Too much slow
        /*
        Get_B8 (Offset,                                     "Offset");
        */

        //Faster
        if (Element_Offset+8>Element_Size)
            break; //Problem
        Offset=BigEndian2int64u(Buffer+Buffer_Offset+(size_t)Element_Offset);
        Element_Offset+=8;

        if (Pos<FrameCount_MaxPerStream || HandleAllContent)
        {
            (*stco_Data)=Offset;
            stco_Data++;
        }
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_cslg()
{
    Element_Name("Composition Shift Least Greatest");

    //Parsing
    Skip_XX(Element_Size,                                       "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_ctts()
{
    NAME_VERSION_FLAG("Composition Time To Sample", 1);

    //Parsing
    int32u entry_count;
    Get_B4 (entry_count,                                        "entry_count");

    //Used for the presentation times of the samples
    auto& Stream_Temp=Streams[moov_trak_tkhd_TrackID];
    Stream_Temp.ctts.clear();
    Stream_Temp.ctts_SampleCount=0;
    Stream_Temp.ctts_HasOffset=false;
    Loop_CheckValue(entry_count, 8, "entry_count");
    Stream_Temp.ctts.reserve(entry_count);
    for (int32u Pos=0; Pos<entry_count; Pos++)
    {
        //Faster than Get_B4, as for stsz
        int32u sample_count=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset);
        int32u sample_offset=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset+4);
        Element_Offset+=8;
        Stream_Temp.ctts_Add(sample_count, (int32s)sample_offset); //Negative with version 1
    }
    #if MEDIAINFO_DEMUX
        if (!Stream_Temp.ctts.empty() && Stream_Temp.ctts[0].SampleOffset>=0)
            Stream_Temp.ctts_FirstOffset=Stream_Temp.ctts[0].SampleOffset;
    #endif //MEDIAINFO_DEMUX

    //Other entries are currently not used
    //for (int32u Pos=0; Pos<entry_count; Pos++)
    {
        //int32u sample_count, sample_offset;

        //Too much slow
        /*
        Get_B4 (sample_count,                                   "sample_count");
        Get_B4 (sample_offset,                                  "sample_offset");
        */

        //Faster
        /*
        if (Element_Offset+8>Element_Size)
            break; //Problem
        sample_count =BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset  );
        sample_offset=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset+4);
        Element_Offset+=8;
        */
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_csgp()
{
    NAME_VERSION_FLAG("Compact Sample to Group", 0);

    //Parsing
    static const int8u FieldSizes[4]={4, 8, 16, 32};
    bool index_msb_indicates_fragment_local_description, grouping_type_parameter_present;
    int8u pattern_size_code, count_size_code, index_size_code;
    Get_Flags (Flags,    7, index_msb_indicates_fragment_local_description, "index_msb_indicates_fragment_local_description");
    Get_Flags (Flags,    6, grouping_type_parameter_present,    "grouping_type_parameter_present");
    Get_FlagsM((Flags>>4)&0x3, pattern_size_code,               "pattern_size_code");
    Get_FlagsM((Flags>>2)&0x3, count_size_code,                 "count_size_code");
    Get_FlagsM( Flags    &0x3, index_size_code,                 "index_size_code");
    auto pattern_size=FieldSizes[pattern_size_code];
    auto count_size=FieldSizes[count_size_code];
    auto index_size=FieldSizes[index_size_code];
    int32u grouping_type, pattern_count;
    Get_C4 (grouping_type,                                      "grouping_type");
    if (grouping_type_parameter_present)
        Skip_C4(                                                "grouping_type_parameter");
    Get_B4 (pattern_count,                                      "pattern_count");
    auto& Stream=Streams[moov_trak_tkhd_TrackID];
    #if MEDIAINFO_CONFORMANCE
        auto IsProl=grouping_type==0x70726F6C; //prol
        auto IsRoll=grouping_type==0x726F6C6C; //roll
        if (IsProl)
            Stream.sbgp_IsPresent=true;
        auto& sbgp=Stream.sbgp;
    #else
        (void)Stream;
        (void)grouping_type;
    #endif
    BS_Begin();
    Loop_CheckValue_BS(pattern_count, pattern_size+count_size, "pattern_count");
    struct pattern
    {
        int32u                  pattern_length;
        int32u                  sample_count;
    };
    std::vector<pattern> Patterns;
    Patterns.reserve(pattern_count);
    int64u totalPatternLength=0;
    for (int32u Pos=0; Pos<pattern_count; Pos++)
    {
        Element_Begin1("pattern");
        int32u pattern_length, sample_count;
        Get_S4 (pattern_size, pattern_length,                   "pattern_length"); Element_Info1(pattern_length);
        Get_S4 (count_size, sample_count,                       "sample_count"); Element_Info1(sample_count);
        Patterns.push_back({pattern_length, sample_count});
        totalPatternLength+=pattern_length;
        Element_End0();
    }
    if (totalPatternLength>Data_BS_Remain()/index_size)
    {
        BS_End();
        Trusted_IsNot("pattern_length");
        return;
    }
    int64u Total=0;
    for (const auto& Pattern : Patterns)
    {
        Element_Begin1("sample_group_description_indexes");
        Element_Info1(Total);
        #if MEDIAINFO_CONFORMANCE
            int64u RunStart=0;
            int32u RunIndex=0;
        #endif
        for (int64u Pos=0; Pos<=Pattern.pattern_length; Pos++)
        {
            int32u sample_group_description_index=0;
            if (Pos<Pattern.pattern_length)
            {
                Get_S4 (index_size, sample_group_description_index, "sample_group_description_index");
                if (index_msb_indicates_fragment_local_description)
                    sample_group_description_index&=~(((int32u)1)<<(index_size-1));
            }
            #if MEDIAINFO_CONFORMANCE
                if (sample_group_description_index==RunIndex)
                    continue;
                if (RunIndex && RunStart<Pattern.sample_count) //A run of samples in the group ends here, 0 means that the samples are not in a group of this type
                {
                    if (IsProl)
                        sbgp.push_back({Stream.FramePos_Offset+Total+RunStart, Stream.FramePos_Offset+Total+Pattern.sample_count, RunIndex, Pattern.pattern_length, (int32u)(Pos-RunStart), true});
                    if (IsRoll)
                        Stream.sbgp_roll_IsPresent=true;
                }
                RunStart=Pos;
                RunIndex=sample_group_description_index;
            #endif
        }
        Total+=Pattern.sample_count;
        Element_End0();
    }
    BS_End();
    Element_Info2(Total, " samples");
    #if !MEDIAINFO_TRACE && !MEDIAINFO_CONFORMANCE
        (void)Total;
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_sbgp()
{
    NAME_VERSION_FLAG("Sample to Group", 1);

    //Parsing
    int64u Total=0;
    int32u grouping_type, Count;
    Get_C4 (grouping_type,                                      "grouping_type");
    if (Version==1)
        Skip_C4(                                                "grouping_type_parameter");
    Get_B4 (Count,                                              "entry_count");
    auto& Stream=Streams[moov_trak_tkhd_TrackID];
    #if MEDIAINFO_CONFORMANCE
        auto IsProl=grouping_type==0x70726F6C; //prol
        auto IsRoll=grouping_type==0x726F6C6C; //roll
        if (IsProl)
            Stream.sbgp_IsPresent=true;
        auto& sbgp=Stream.sbgp;
    #else
        (void)Stream;
        (void)grouping_type;
    #endif
    Loop_CheckValue(Count, 8, "entry_count");
    for (int32u Pos=0; Pos<Count; Pos++)
    {
        Element_Begin1("sample");
        Element_Info1(Total);
        int32u sample_count, group_description_index;
        Get_B4 (sample_count,                                   "sample_count"); Element_Info1(sample_count);
        Get_B4 (group_description_index,                        "group_description_index"); Element_Info1(group_description_index);
        #if MEDIAINFO_CONFORMANCE
            if (IsProl && group_description_index&0xFFFF)
                sbgp.push_back({Stream.FramePos_Offset+Total, Stream.FramePos_Offset+Total+sample_count, group_description_index&0xFFFF, 0, 0, false});
            if (IsRoll && sample_count && group_description_index&0xFFFF) //0 means that the samples are not in a group of this type
                Stream.sbgp_roll_IsPresent=true;
        #endif
        Total+=sample_count;
        Element_End0();
    }
    Element_Info2(Total, " samples");
    #if !MEDIAINFO_TRACE && !MEDIAINFO_CONFORMANCE
        (void)Total;
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_sgpd()
{
    NAME_VERSION_FLAG("Sample Group Description", 2);

    //Parsing
    int32u grouping_type, Count, default_length{};
    Get_C4 (grouping_type,                                      "grouping_type");
    if (Version==1)
        Get_B4 (default_length,                                 "default_length");
    if (Version>=2)
        Skip_B4(                                                "default_sample_description_index");
    Get_B4 (Count,                                              "entry_count");
    if (Version!=1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Unknown");
        return;
    }
    Loop_CheckValue(Count, 1, "entry_count");
    for (int32u Pos=0; Pos<Count; Pos++)
    {
        int32u description_length;
        if (!default_length)
            Get_B4 (description_length,                         "description_length");
        else
            description_length=default_length;
        switch (description_length)
        {
            case 1: Skip_B1(                                    "SampleGroupEntry"); break;
            case 2: 
                switch (grouping_type)
                {
                    case 0x70726F6C: //prol
                    case 0x726F6C6C: //roll
                        {
                        int16u roll_distance;
                        Get_B2 (roll_distance,                  "roll_distance");
                        if (roll_distance>=0x8000)
                            Param_Info1((int16s)roll_distance);
                        #if MEDIAINFO_CONFORMANCE
                            if (grouping_type==0x70726F6C) //prol
                                Streams[moov_trak_tkhd_TrackID].sgpd_prol.push_back({(int16s)roll_distance});
                        #endif
                        break;
                        }
                    default:
                        Skip_B2(                                "SampleGroupEntry");
                }
                break;
            case 4: Skip_B4(                                    "SampleGroupEntry"); break;
            default: Skip_XX(description_length,                "SampleGroupEntry"); break;
        }
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_sdtp()
{
    Element_Name("Sample Dependency");

    //Parsing
    Skip_XX(Element_Size,                                       "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stco()
{
    NAME_VERSION_FLAG("Chunk offset", 0);

    int32u Count, Offset;
    Get_B4 (Count,                                              "Number of entries");
    Loop_CheckValue(Count, 4, "entry_count");
    auto& Stream = Streams[moov_trak_tkhd_TrackID];
    auto HandleAllContent = Stream.TimeCode || Stream.IsCaption || (Stream.Parsers.empty() && Stream.StreamKind == Stream_Video) || (!Stream.Parsers.empty() && Stream.MayHaveCaption);
    for (int32u Pos=0; Pos<Count; Pos++)
    {
        //Too much slow
        /*
        Get_B4 (Offset,                                     "Offset");
        */

        //Faster
        if (Element_Offset+4>Element_Size)
            break; //Problem
        Offset=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset);
        Element_Offset+=4;

        if (Pos<FrameCount_MaxPerStream || HandleAllContent)
            Stream.stco.push_back(Offset);
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stdp()
{
    Element_Name("Degradation Priority");

    //Parsing
    int32u sample_count;
    Get_B4 (sample_count,                                       "sample-count");

    Loop_CheckValue(sample_count, 2, "sample-count");
    for (int32u Pos=0; Pos<sample_count; Pos++)
    {
        Skip_B2(                                                "priority");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stps()
{
    NAME_VERSION_FLAG("Partial Sync Sample", 0);

    //Parsing
    int32u sample_count;
    Get_B4 (sample_count,                                       "sample-count");

    int32u Offset=1; //By default, begin at 1
    bool stss_PreviouslyEmpty=Streams[moov_trak_tkhd_TrackID].stss.empty();
    Loop_CheckValue(sample_count, 4, "sample-count");
    for (int32u Pos=0; Pos<sample_count; Pos++)
    {
        int32u sample_number;

        //Too much slow
        /*
        Get_B4 (sample_number,                                  "sample-number");
        */

        //Faster
        if (Element_Offset+4>Element_Size)
            break; //Problem
        sample_number=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset);
        Element_Offset+=4;

        //Coherency testing (first frame is 0 or 1)
        if (sample_number==0 && Offset)
        {
            for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].stss.size(); Pos++)
                Streams[moov_trak_tkhd_TrackID].stss[Pos]--;
            Offset=0;
        }

        Streams[moov_trak_tkhd_TrackID].stss.push_back(sample_number-Offset);
    }
    if (!stss_PreviouslyEmpty)
        std::sort(Streams[moov_trak_tkhd_TrackID].stss.begin(), Streams[moov_trak_tkhd_TrackID].stss.end());
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsc()
{
    NAME_VERSION_FLAG("Sample To Chunk", 0);

    //Parsing
    int32u Count;
    Get_B4 (Count,                                              "Number of entries");
    Loop_CheckValue(Count, 12, "entry_count");
    Stream=Streams.find(moov_trak_tkhd_TrackID);
    if (Stream==Streams.end())
        Stream=Streams.emplace(moov_trak_tkhd_TrackID, stream()).first; //No previous box created the stream (malformed file)
    auto HandleAllContent = Stream->second.TimeCode || Stream->second.IsCaption || (Stream->second.Parsers.empty() && Stream->second.StreamKind == Stream_Video) || (!Stream->second.Parsers.empty() && Stream->second.MayHaveCaption);
    for (int32u Pos=0; Pos<Count; Pos++)
    {
        //Too much slow
        /*
        Element_Begin1("Entry", 12);
        int32u SampleDescriptionId;
        Get_B4 (Stsc.FirstChunk,                                "First chunk");
        Get_B4 (Stsc.SamplesPerChunk,                           "Samples per chunk");
        Get_B4 (SampleDescriptionId,                            "Sample description ID");
        Element_Info1(Stsc.FirstChunk);
        Element_Info1(Stsc.SamplesPerChunk);
        Element_Info1(SampleDescriptionId);
        Element_End0();
        Streams[moov_trak_tkhd_TrackID].stsc.push_back(Stsc);
        */

        //Faster
        if (Pos<FrameCount_MaxPerStream || HandleAllContent)
        {
            if (Element_Offset+12>Element_Size)
                break; //Problem
            stream::stsc_struct Stsc;
            Stsc.FirstChunk     =BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset  );
            Stsc.SamplesPerChunk=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset+4);
            Element_Offset+=12;

            Streams[moov_trak_tkhd_TrackID].stsc.push_back(Stsc);
        }
        else
            Element_Offset=Element_Size; //No need
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd()
{
    NAME_VERSION_FLAG("Sample Description", 1);

    //Parsing
    Skip_B4(                                                    "Count");

    //Filling
    moov_trak_mdia_minf_stbl_stsd_Pos=0;
    Version_Temp=Version;
}

//---------------------------------------------------------------------------
bool File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_TimeCode_Mix(bool IsTimeCode)
{
    //The time code parser is expected to be the only parser of a time code track
    const auto& Stream=Streams[moov_trak_tkhd_TrackID];
    if (IsTimeCode?(Stream.Parsers.empty() || Stream.TimeCode):!Stream.TimeCode)
        return false;
    Skip_XX(Element_TotalSize_Get(),                            "Data (time code with other sample descriptions in the same track is not supported)");
    return true;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_mebx()
{
    if (moov_trak_mdia_minf_stbl_stsd_TimeCode_Mix(false))
        return;
    if (StreamKind_Last != Stream_Other)
    {
        Stream_Prepare(Stream_Other);
        Streams[moov_trak_tkhd_TrackID].StreamKind = StreamKind_Last;
        Streams[moov_trak_tkhd_TrackID].StreamPos = StreamPos_Last;
    }
    CodecID_Fill(Ztring().From_CC4((int32u)Element_Code), Stream_Other, StreamPos_Last, InfoCodecID_Format_Mpeg4);

    Element_Name("Timed Metadata Sample");
    
    //Parsing
    Skip_B6(                                                    "Reserved");
    Skip_B2(                                                    "Data reference index");

    Element_ThisIsAList();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_mebx_keys()
{
    Element_Name("Metadata Key Table");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_mebx_keys_PHDR()
{
    Element_Name("Production HDR");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_mebx_keys_PHDR_keyd()
{
    //Parsing
    int32u key_namespace;
    string key_value;
    Get_C4(key_namespace,                                       "key_namespace");
    Get_String(Element_Size-Element_Offset, key_value,          "key_value");

    {
        File_DolbyVisionMetadata* Parser=new File_DolbyVisionMetadata;
        int64u Elemen_Code_Save=Element_Code;
        Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
        Open_Buffer_Init(Parser);
        Element_Code=Elemen_Code_Save;
        Streams[moov_trak_tkhd_TrackID].HasAtomStyle=Elements::moov_trak_mdia_minf_stbl_stsd_mebx_keys_PHDR;
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse=true; //Data is in MDAT
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx() {

}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx_keyd() {
    //Parsing
    string key_value;
    Skip_C4(                                                    "key_namespace");
    Get_String(Element_Size - Element_Offset, key_value,        "key_value");

    FILLING_BEGIN();
    Fill(StreamKind_Last, StreamPos_Last, "Key", key_value);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_mebx_keys_xxxx_dtyp() {

    #if MEDIAINFO_TRACE
    auto getTypeName = [](int32u code) -> const char* {
        switch (code) {
        case 0:  return "reserved";
        case 1:  return "UTF-8";
        case 2:  return "UTF-16";
        case 3:  return "S/JIS";
        case 4:  return "UTF-8 sort";
        case 5:  return "UTF-16 sort";
        case 13: return "JPEG";
        case 14: return "PNG";
        case 21: return "BE Signed Integer";
        case 22: return "BE Unsigned Integer";
        case 23: return "BE Float32";
        case 24: return "BE Float64";
        case 27: return "BMP";
        case 28: return "QuickTime Metadata atom";
        case 65: return "8-bit Signed Integer";
        case 66: return "BE 16-bit Signed Integer";
        case 67: return "BE 32-bit Signed Integer";
        case 70: return "BE PointF32";
        case 71: return "BE DimensionsF32";
        case 72: return "BE RectF32";
        case 74: return "BE 64-bit Signed Integer";
        case 75: return "8-bit Unsigned Integer";
        case 76: return "BE 16-bit Unsigned Integer";
        case 77: return "BE 32-bit Unsigned Integer";
        case 78: return "BE 64-bit Unsigned Integer";
        case 79: return "AffineTransformF64";
        default: return "";
        }
    };
    #endif //MEDIAINFO_TRACE

    //Parsing
    int32u datatype_namespace, datatype_array_1;
    Get_B4(datatype_namespace,                                  "datatype_namespace");
    if (datatype_namespace == 0) {
        Get_B4(datatype_array_1,                                "datatype_array"); Param_Info1(getTypeName(datatype_array_1));
    }
    else if (datatype_namespace == 1) {
        Skip_UTF8(Element_Size - Element_Offset,                "datatype_array");
    }
    else
        Skip_XX(Element_Size - Element_Offset,                  "datatype_array");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_stpp()
{
    if (moov_trak_mdia_minf_stbl_stsd_TimeCode_Mix(false))
        return;
    Element_Name("Subtitle (stpp)");

    //Parsing
    string NameSpace;
    Skip_B4(                                                    "Reserved");
    Skip_B2(                                                    "Reserved");
    Skip_B2(                                                    "Data reference index");
    Get_String(SizeUpTo0(), NameSpace,                          "namespace");
    Skip_B1(                                                    "zero");
    Skip_UTF8(SizeUpTo0(),                                      "schema_location");
    Skip_B1(                                                    "zero");
    Skip_UTF8(SizeUpTo0(),                                      "image_mime_type");
    Skip_B1(                                                    "zero");

    FILLING_BEGIN();
        CodecID_Fill(__T("stpp"), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Codec), "stpp", Unlimited, true, true);
        if (NameSpace.find("smpte-tt")!=string::npos)
        {
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), "TTML", Unlimited, true, true);

            #ifdef MEDIAINFO_TTML_YES
                File_Ttml* Parser=new File_Ttml;
                int64u Elemen_Code_Save=Element_Code;
                Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
                Open_Buffer_Init(Parser);
                Element_Code=Elemen_Code_Save;
                Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                mdat_MustParse=true; //Data is in MDAT
            #endif //MEDIAINFO_TIMEDTEXT_YES
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_text()
{
    if (moov_trak_mdia_minf_stbl_stsd_TimeCode_Mix(false))
        return;
    Element_Name("Text (Apple)");

    //Parsing
    int8u TextName_Size;
    Skip_B4(                                                    "Reserved");
    Skip_B2(                                                    "Reserved");
    Skip_B2(                                                    "Data reference index");
    Info_B4(Flags,                                              "Display flags");
        Skip_Flags(Flags,  1,                                   "Don't auto scale");
        Skip_Flags(Flags,  3,                                   "Use movie background color");
        Skip_Flags(Flags,  5,                                   "Scroll in");
        Skip_Flags(Flags,  6,                                   "Scroll out");
        Skip_Flags(Flags,  7,                                   "Horizontal scroll");
        Skip_Flags(Flags,  8,                                   "Reverse scroll");
        Skip_Flags(Flags,  9,                                   "Continuous scroll");
        Skip_Flags(Flags, 12,                                   "Drop shadow");
        Skip_Flags(Flags, 13,                                   "Anti-alias");
        Skip_Flags(Flags, 14,                                   "Key text");
    Skip_B4(                                                    "Text justification");
    Skip_B2(                                                    "Background color (Red)");
    Skip_B2(                                                    "Background color (Green)");
    Skip_B2(                                                    "Background color (Blue)");
    Element_Begin1("Default text box");
        Skip_B2(                                                "top");
        Skip_B2(                                                "left");
        Skip_B2(                                                "bottom");
        Skip_B2(                                                "right");
    Element_End0();
    Skip_B8(                                                    "Reserved");
    Skip_B2(                                                    "Font number");
    Info_B2(FontFace,                                           "Font face");
        Skip_Flags(FontFace, 0,                                 "Bold");
        Skip_Flags(FontFace, 1,                                 "Italic");
        Skip_Flags(FontFace, 2,                                 "Underline");
        Skip_Flags(FontFace, 3,                                 "Outline");
        Skip_Flags(FontFace, 4,                                 "Shadow");
        Skip_Flags(FontFace, 5,                                 "Condense");
        Skip_Flags(FontFace, 6,                                 "Extend");
    Skip_B1(                                                    "Reserved");
    Skip_B1(                                                    "Reserved"); //Specs say 16-bits, but not in coherency with my test sample
    Skip_B2(                                                    "Foreground color (Red)");
    Skip_B2(                                                    "Foreground color (Green)");
    Skip_B2(                                                    "Foreground color (Blue)");
    Get_B1 (TextName_Size,                                      "Text name size");
    Skip_UTF8(TextName_Size,                                    "Text name");

    FILLING_BEGIN();
        CodecID_Fill(__T("text"), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Codec), "text", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), "Timed Text", Unlimited, true, true);

        #ifdef MEDIAINFO_TIMEDTEXT_YES
            File_TimedText* Parser=new File_TimedText;
            int64u Elemen_Code_Save=Element_Code;
            Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
            Open_Buffer_Init(Parser);
            Element_Code=Elemen_Code_Save;
            Parser->IsChapter=Streams[moov_trak_tkhd_TrackID].IsChapter;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT
        #endif //MEDIAINFO_TIMEDTEXT_YES
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_tmcd()
{
    if (moov_trak_mdia_minf_stbl_stsd_TimeCode_Mix(true))
        return;
    if (StreamKind_Last != Stream_Other)
    {
        Stream_Prepare(Stream_Other);
        Fill(Stream_Other, StreamPos_Last, Other_Type, "Time code");
        Fill(Stream_Other, StreamPos_Last, Other_Format, "QuickTime TC");
        Streams[moov_trak_tkhd_TrackID].StreamKind = Stream_Other;
        Streams[moov_trak_tkhd_TrackID].StreamPos = StreamPos_Last;
    }

    Element_Name("TimeCode");

    //Parsing
    stream::timecode *tc=new stream::timecode();
    int32u TimeCodeFlags;
    int8u   NumberOfFrames;
    Skip_B4(                                                    "Reserved");
    Skip_B2(                                                    "Reserved");
    Skip_B2(                                                    "Data reference index");
    Skip_B4(                                                    "Reserved");
    Get_B4 (TimeCodeFlags,                                      "Flags (timecode)");
        Get_Flags (TimeCodeFlags, 0, tc->DropFrame,             "Drop frame");
        Get_Flags (TimeCodeFlags, 1, tc->H24,                   "24 hour max ");
        Get_Flags (TimeCodeFlags, 2, tc->NegativeTimes,         "Negative times OK");
        Skip_Flags(TimeCodeFlags, 3,                            "Counter");
    Get_B4 (tc->TimeScale,                                      "Time scale");
    Get_B4 (tc->FrameDuration,                                  "Frame duration");
    Get_B1 (NumberOfFrames,                                     "Number of frames");
    if (Element_Size==Element_Offset+3 || (Element_Size>=Element_Offset+7 && Element_Size>=Element_Offset+7+BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset+3)))
        Skip_B3(                                                "Reserved");
    else
        Skip_B1(                                                "Reserved"); //Non-standard but several files are like that

    FILLING_BEGIN();
        //Bug in one file
        if (tc->TimeScale==25 && tc->FrameDuration==100)
            tc->TimeScale=2500;

        //Next time code sample descriptions of the track (e.g. one per reel), the samples are not dispatched per sample description so the time code parser of the first one gets all samples
        if (const auto First_TimeCode=Streams[moov_trak_tkhd_TrackID].TimeCode)
        {
            if (tc->FrameDuration && (tc->TimeScale!=First_TimeCode->TimeScale || tc->FrameDuration!=First_TimeCode->FrameDuration))
                Fill(Stream_Other, StreamPos_Last, Other_FrameRate, ((float64)tc->TimeScale)/tc->FrameDuration);
            delete tc; //tc=NULL;
            return;
        }

        if (tc->FrameDuration)
            Fill(Stream_Other, StreamPos_Last, Other_FrameRate, ((float64)tc->TimeScale)/tc->FrameDuration);

        //Filling
        Streams[moov_trak_tkhd_TrackID].TimeCode=tc;

        //Preparing TimeCode parser
        File_Mpeg4_TimeCode* Parser=new File_Mpeg4_TimeCode;
        Open_Buffer_Init(Parser);
        mdat_Pos_ToParseInPriority_StreamIDs.push_back(moov_trak_tkhd_TrackID);
        Streams[moov_trak_tkhd_TrackID].IsPriorityStream=true;
        Parser->NumberOfFrames=NumberOfFrames; //tc->FrameDuration?(((float64)tc->TimeScale)/tc->FrameDuration):0;
        if (tc->FrameDuration && NumberOfFrames)
            Parser->FrameMultiplier=((int64u)tc->TimeScale+tc->FrameDuration/2)/tc->FrameDuration/NumberOfFrames;
        Parser->DropFrame=tc->DropFrame;
        Parser->NegativeTimes=tc->NegativeTimes;
        Parser->tkhd_Duration=Streams[moov_trak_tkhd_TrackID].tkhd_Duration;
        Parser->mvhd_Duration_TimeScale=moov_mvhd_TimeScale;
        Parser->mdhd_Duration=Streams[moov_trak_tkhd_TrackID].mdhd_Duration;
        Parser->mdhd_Duration_TimeScale=Streams[moov_trak_tkhd_TrackID].mdhd_TimeScale;
        Parser->tmcd_Duration = tc->FrameDuration;
        Parser->tmcd_Duration_TimeScale = tc->TimeScale;
        Parser->DurationsPerFrame=&Streams[moov_trak_tkhd_TrackID].stts;

        //Get delay from timecode track's edit list
        int64s FrameDurationInMediaUnits = tc->FrameDuration * Streams[moov_trak_tkhd_TrackID].mdhd_TimeScale;
        if (FrameDurationInMediaUnits > 0)
        {
            for (size_t i = 0; i < Streams[moov_trak_tkhd_TrackID].edts.size(); ++i)
            {
                const stream::edts_struct& Edit = Streams[moov_trak_tkhd_TrackID].edts[i];
                if (Edit.Delay != -1)
                {
                    //Inform parser of offset (in TC frames) due to edit list
                    const float64 Limit = (float64)(1LL << 62); //Above, the offset added to a position is not in the range of 64-bit frame counts
                    const float64 DelayInTimeCodeUnits = (float64)Edit.Delay * tc->TimeScale;
                    if (DelayInTimeCodeUnits > -Limit && DelayInTimeCodeUnits < Limit)
                        Parser->FirstEditOffset = Edit.Delay * tc->TimeScale / FrameDurationInMediaUnits;
                    Parser->FirstEditDuration = Edit.Duration * tc->TimeScale / FrameDurationInMediaUnits;
                    break;
                }
            }
        }
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse=true; //Data is in MDAT
    FILLING_ELSE();
        delete tc; //tc=NULL;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_tmcd_name()
{
    Element_Name("Name (TimeCode)");

    //Parsing
    Ztring Value;
    int16u Size, Language;
    Get_B2(Size,                                                "Size");
    Get_B2(Language,                                            "Language"); Param_Info1(Language_Get(Language));
    if (Size)
    {
        int8u Junk;
        Peek_B1(Junk);
        if (Junk<0x20)
        {
            Skip_B1(                                                "Junk");
            Size--;
        }
    }
    Get_UTF8(Size, Value,                                       "Value");

    FILLING_BEGIN();
        Fill(Stream_Other, StreamPos_Last, "Title", Value);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_tx3g()
{
    if (moov_trak_mdia_minf_stbl_stsd_TimeCode_Mix(false))
        return;
    Element_Name("Text");

    //Parsing
    bool tx3gallforced, tx3ghasforced;
    int32u Flags;
    Skip_B4(                                                    "Reserved");
    Skip_B2(                                                    "Reserved");
    Skip_B2(                                                    "Data reference index");
    Get_B4(Flags,                                               "displayFlags");
        Skip_Flags(Flags,  5,                                   "Scroll in");
        Skip_Flags(Flags,  6,                                   "Scroll out");
        Skip_Flags(Flags,  7,                                   "Horizontal scroll");
        Skip_Flags(Flags,  8,                                   "Reverse scroll");
        Skip_Flags(Flags, 10,                                   "Continuous karaoke");
        Skip_Flags(Flags, 17,                                   "write text vertically");
        Skip_Flags(Flags, 18,                                   "fill text region");
        Skip_Flags(Flags, 29,                                   "vertical placement");
        Get_Flags(Flags, 30, tx3ghasforced,                     "some samples are forced");
        Get_Flags(Flags, 31, tx3gallforced,                     "all samples are forced");
    Skip_B1(                                                    "horizontal-justification");
    Skip_B1(                                                    "vertical-justification");
    Skip_B1(                                                    "background-color-rgba (red)");
    Skip_B1(                                                    "background-color-rgba (green)");
    Skip_B1(                                                    "background-color-rgba (blue)");
    Skip_B1(                                                    "background-color-rgba (alpha)");
    Element_Begin1("default-text-box");
        if (Element_Size>42 && CC4(Buffer+Buffer_Offset+38)==Elements::moov_trak_mdia_minf_stbl_stsd_tx3g_ftab)
        {
            Skip_B1(                                            "top"); //Specs say 16-bits, but not in coherency with a test sample
            Skip_B1(                                            "left"); //Specs say 16-bits, but not in coherency with a test sample
            Skip_B1(                                            "bottom"); //Specs say 16-bits, but not in coherency with a test sample
            Skip_B1(                                            "right"); //Specs say 16-bits, but not in coherency with a test sample
        }
        else
        {
            Skip_B2(                                            "top");
            Skip_B2(                                            "left");
            Skip_B2(                                            "bottom");
            Skip_B2(                                            "right");
        }
    Element_End0();
    Element_Begin1("default-style");
        Skip_B2(                                                "startChar");
        Skip_B2(                                                "endChar");
        Skip_B2(                                                "font-ID");
        Skip_B1(                                                "face-style-flags");
        Skip_B1(                                                "font-size");
        Skip_B1(                                                "text-color-rgba (red)");
        Skip_B1(                                                "text-color-rgba (green)");
        Skip_B1(                                                "text-color-rgba (blue)");
        Skip_B1(                                                "text-color-rgba (alpha)");
    Element_End0();

    FILLING_BEGIN();
        CodecID_Fill(__T("tx3g"), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
        Streams[moov_trak_tkhd_TrackID].HasForcedSamples = tx3ghasforced;
        Streams[moov_trak_tkhd_TrackID].AllForcedSamples = tx3gallforced;
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Codec), "tx3g", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), "Timed Text", Unlimited, true, true);

        #ifdef MEDIAINFO_TIMEDTEXT_YES
            File_TimedText* Parser=new File_TimedText;
            int64u Elemen_Code_Save=Element_Code;
            Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
            Open_Buffer_Init(Parser);
            Element_Code=Elemen_Code_Save;
            Parser->IsChapter=Streams[moov_trak_tkhd_TrackID].IsChapter;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT
        #endif //MEDIAINFO_TIMEDTEXT_YES
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_tx3g_ftab()
{
    Element_Name("Font table");

    //Found strange data in one file, but no specs about this
    if (Element_Size==0x17-8 && (BigEndian2int16u(Buffer+Buffer_Offset)!=1 || BigEndian2int16u(Buffer+Buffer_Offset+4)!=0x17-8-5))
    {
        Skip_XX(Element_Size,                                   "Unknown");
        return;
    }

    //Parsing
    int16u entry_count;
    Get_B2 (entry_count,                                        "entry-count");

    Loop_CheckValue(entry_count, 3, "entry_count");
    for (int16u Pos=0; Pos<entry_count; Pos++)
    {
        int8u FontName_Length;
        Skip_B2(                                                "font-ID");
        Get_B1 (FontName_Length,                                "font-name-length");
        Skip_UTF8(FontName_Length,                              "font-name");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx()
{
    if (moov_trak_mdia_minf_stbl_stsd_TimeCode_Mix(false))
        return;
    //Parsing
    string CodecIDAddition;
    if (StreamKind_Last==Stream_Max)
    {
        switch (Element_Code)
        {
        case Elements::moov_trak_mdia_minf_stbl_stsd_mett:
        {
            Element_Name("Metadata");
            Skip_B6(                                            "Reserved");
            Skip_B2(                                            "Data reference index");
            Skip_String(SizeUpTo0(),                            "content_encoding");
            Skip_B1(                                            "zero");
            Get_String(SizeUpTo0(), CodecIDAddition,            "mime_format");
            Skip_B1(                                            "zero");
            break;
        }
        default:
        {
            auto NotAscii=false;
            if (Element_Size>=6)
            {
                for (auto Current=Buffer+Buffer_Offset, End=Current+6; Current<End; Current++)
                {
                    if (!IsAsciiLower(*Current) && !IsAsciiUpper(*Current))
                        NotAscii=true;
                }
            }
            if (Element_Size<6 || !NotAscii)
            {
                Skip_XX(Element_Size,                           "(Unknown)");
            }
        }
        }
    }
    if (!Element_Offset)
    {
        Skip_B6(                                                "Reserved");
        Skip_B2(                                                "Data reference index");
    }

    //Test of buggy files
    if (StreamKind_Last==Stream_Other && Element_Code==0x61766331) //"avc1"
    {
        //Seen 1 file with "avc1" CodecID but with hdlr atom having "hint" subtype, quick and dirty hack
        //TODO: something more generic for handling wrong hdlr atom
        Stream_Erase(Stream_Other, StreamPos_Last);
        Stream_Prepare(Stream_Video);
        Streams[moov_trak_tkhd_TrackID].StreamKind=StreamKind_Last;
        Streams[moov_trak_tkhd_TrackID].StreamPos=StreamPos_Last;
        Fill(Stream_Video, StreamPos_Last, "WrongSubType", "Yes");
    }

    //Test of VBI
    if (StreamKind_Last == Stream_Video && Element_Code == 0x4F766269) //"Ovbi"
    {
        Stream_Erase(Stream_Video, StreamPos_Last);
        Stream_Prepare(Stream_Other);
        Streams[moov_trak_tkhd_TrackID].StreamKind = StreamKind_Last;
        Streams[moov_trak_tkhd_TrackID].StreamPos = StreamPos_Last;
    }

    FILLING_BEGIN()
        if (StreamKind_Last==Stream_Max)
        {
            switch (Element_Code)
            {
                case Elements::moov_trak_mdia_minf_stbl_stsd_mp4a : Stream_Prepare(Stream_Audio); break;
                case Elements::moov_trak_mdia_minf_stbl_stsd_mp4v : Stream_Prepare(Stream_Video); break;
                default                                           : Stream_Prepare(Stream_Other); break;
            }

            Streams[moov_trak_tkhd_TrackID].StreamKind=StreamKind_Last;
            Streams[moov_trak_tkhd_TrackID].StreamPos=StreamPos_Last;
        }

        switch (StreamKind_Last)
        {
            case Stream_Video : moov_trak_mdia_minf_stbl_stsd_xxxxVideo(); break;
            case Stream_Audio : moov_trak_mdia_minf_stbl_stsd_xxxxSound(); break;
            case Stream_Text  : moov_trak_mdia_minf_stbl_stsd_xxxxText (); break;
            default           : moov_trak_mdia_minf_stbl_stsd_xxxxOthers(CodecIDAddition);
        }

        if (Element_IsWaitingForMoreData())
            return;

        if (Streams[moov_trak_tkhd_TrackID].Parsers.size()==1 && !Retrieve_IsEmpty(StreamKind_Last, StreamPos_Last, "Encryption"))
        {
            Finish(Streams[moov_trak_tkhd_TrackID].Parsers[0]);
        }
        moov_trak_mdia_minf_stbl_stsd_Pos++;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxxSound()
{
    Element_Name("Audio");

    int64s SampleRate=0;
    int32u Channels=0, SampleSize=0, Flags=0;
    int16u Version=0, ID;
    Peek_B2(Version);
    if (!IsQt() && (Version_Temp || !Version)) // like ISO MP4, and some buggy files have Qt style but at the same time entry_version=1 is forbidden is stst version is not 1
    {
        if (Version_Temp>1)
        {
            Skip_XX(Element_Size-Element_Offset,                "Unknown");
            return;
        }
        int16u Channels16, SampleSize16, SampleRate16;
        if (Version_Temp==1)
        {
            Skip_B2(                                            "entry_version (1)");
            Skip_B2(                                            "reserved (0)");
        }
        else
            Skip_B4(                                            "reserved (0)");
        Skip_B4(                                                "reserved (0)");
        Get_B2 (Channels16,                                     Version_Temp==1?"channelcount":"channelcount (2)");
        Get_B2 (SampleSize16,                                   "samplesize (16)");
        Skip_B2(                                                "pre_defined (0)");
        Skip_B2(                                                "reserved (0)");
        Get_B2 (SampleRate16,                                   "samplerate");
        Skip_B2(                                                "samplerate (0)");
        if (Version_Temp == 1 ||
            MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format) == __T("PCM") ||
            MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format) == __T("Auro-Cx"))
        {
            channelcount=Channels16;
            Channels=Channels16;
            SampleSize=SampleSize16;

            //The sample size of the sample entry may be 16 whatever is the real one (e.g. FFmpeg), the one of the PCM configuration box is needed before the parsers are created
            for (int64u Pos=Element_Offset; Pos+14<=Element_Size && Buffer_Offset+Pos+14<=Buffer_Size;)
            {
                const int8u* Box=Buffer+Buffer_Offset+(size_t)Pos;
                if (BigEndian2int32u(Box+4)==Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_pcmC)
                {
                    SampleSize=Box[13];
                    break;
                }
                const int32u Box_Size=BigEndian2int32u(Box);
                if (Box_Size<8)
                    break;
                Pos+=Box_Size;
            }
        }
        else
            channelcount=0;
        SampleRate=SampleRate16;
    }
    else
    {
    Skip_B2(                                                    "Version");
    Skip_B2(                                                    "Revision level");
    Skip_C4(                                                    "Vendor");
    if (Version<2) // Version 0 or 1
    {
        int16u Channels16, SampleSize16, SampleRate16;
        Get_B2 (Channels16,                                     "Number of channels");
        Get_B2 (SampleSize16,                                   "Sample size");
        Get_B2 (ID,                                             "Compression ID");
        Skip_B2(                                                "Packet size");
        Get_B2 (SampleRate16,                                   "Sample rate"); Param_Info2(SampleRate16, " Hz");
        Skip_B2(                                                "Reserved");
        if (Version>=1)
        {
            int32u SamplesPerPacket, BytesPerPacket, BytesPerFrame, BytesPerSample;
            Get_B4 (SamplesPerPacket,                           "Samples per packet");
            Get_B4 (BytesPerPacket,                             "Bytes per packet");
            Get_B4 (BytesPerFrame,                              "Bytes per frame");
            Get_B4 (BytesPerSample,                             "Bytes per sample");
            if (SampleSize16==16)
            {
                //Sample size may be hard coded 16, we need to compute sample size from elsewhere
                if (BytesPerFrame && Channels16 && MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("PCM"))
                {
                    SampleSize=BytesPerFrame*8/Channels16;
                    if (SampleSize%8==0 && SampleSize/8!=BytesPerSample)
                        SampleSize=0; // It is maybe not PCM, ignoring
                }
            }
            else
                SampleSize=SampleSize16;
        }
        else
            SampleSize=SampleSize16;
        Channels=Channels16;
        SampleRate=SampleRate16;
    }
    else if (Version==2)
    {
        float64 SampleRateF64;
        Skip_B2(                                                "Reserved (0x0003)");
        Skip_B2(                                                "Reserved (0x0010)");
        Skip_B2(                                                "Reserved (0xFFFE)");
        Skip_B2(                                                "Reserved (0x0000)");
        Skip_B4(                                                "Reserved (0x00010000)");
        Skip_B4(                                                "Size of Struct");
        Get_BF8(SampleRateF64,                                  "Sample rate");
        Get_B4 (Channels,                                       "Number of channels");
        Skip_B4(                                                "Reserved (0x7F000000)");
        Get_B4 (SampleSize,                                     "Sample size");
        Get_B4 (Flags,                                          "Flags");
        Skip_B4(                                                "Bytes per packet");
        Skip_B4(                                                "Frames per packet");

        SampleRate=float64_int64s(SampleRateF64);
    }
    else
    {
        Skip_XX(Element_Size,                                   "Unknown");
        return;
    }
    }

    if (SampleSize==0 && MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("PCM"))
        SampleSize=File_Mpeg4_PcmSampleSizeFromCodecID((int32u)Element_Code);
    
    if (moov_trak_mdia_minf_stbl_stsd_Pos)
        return; //Handling only the first description

    FILLING_BEGIN();
        //samr bug viewed in some files: channels and Sampling rate are wrong
        if (Element_Code==0x73616D72) //"samr"
        {
            SampleRate=8000;
            Channels=1;
        }

        //lpcm puts "1" in the SampleRate field  and Timescale is the real sample size
        if (Element_Code==0x6C70636D && SampleRate==1) //"lpcm"
        {
            SampleRate=Streams[moov_trak_tkhd_TrackID].mdhd_TimeScale;
        }

        Ztring Codec;
        if ((Element_Code&0xFFFF0000)!=0x6D730000) //Not starting with "ms", Normal
        {
            Codec.From_CC4((int32u)Element_Code);
            //if (Codec!="mp4a") //mp4a is for Mpeg4 system
                CodecID_Fill(Codec, Stream_Audio, StreamPos_Last, InfoCodecID_Format_Mpeg4);
            if (Codec!=__T("raw "))
                Fill(Stream_Audio, StreamPos_Last, Audio_Codec, Codec);
            else
                Fill(Stream_Audio, StreamPos_Last, Audio_Codec, "PCM", Unlimited, true, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec_CC, Codec, true);
            if (Codec==__T("drms"))
                Fill(Stream_Audio, StreamPos_Last, Audio_Encryption, "iTunes");
            if (Codec==__T("enca"))
                Fill(Stream_Audio, StreamPos_Last, Audio_Encryption, "Encrypted");
        }
        else //Microsoft 2CC
        {
            int64u CodecI= ((Element_Code&0x0000FF00ULL)>> 8)
                         + ((Element_Code&0x000000FFULL)>> 0); //FormatTag
            Codec.From_Number(CodecI, 16);
            CodecID_Fill(Codec, Stream_Audio, StreamPos_Last, InfoCodecID_Format_Riff);
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec, Codec, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec_CC, Codec, true);
        }
        #if defined(MEDIAINFO_AAC_YES)
        if ((Version == 1 || Version == 2) && Element_Code == Elements::moov_trak_mdia_minf_stbl_stsd_mp4a) //This is not normal, but I don't know where is audioObjectType, default to 2 (AAC LC)
        {
            File_Aac* Parser=new File_Aac;
            Parser->AudioSpecificConfig_OutOfBand(SampleRate, 2);
            Parser->Mode=File_Aac::Mode_payload;
            Parser->FrameIsAlwaysComplete=true;
            #if MEDIAINFO_CONFORMANCE
                const auto& Stream=Streams[moov_trak_tkhd_TrackID];
                Parser->Immediate_FramePos=&Stream.stss;
                Parser->Immediate_FramePos_IsPresent=&Stream.stss_IsPresent;
                Parser->IsCmaf=&IsCmaf;
                Parser->outputFrameLength=&Stream.stts;
                Parser->FirstOutputtedDecodedSample=&Stream.FirstOutputtedDecodedSample;
                Parser->roll_distance_Values=&Stream.sgpd_prol;
                Parser->roll_distance_FramePos=&Stream.sbgp;
                Parser->roll_distance_FramePos_IsPresent=&Stream.sbgp_IsPresent;
                Parser->sbgp_roll_IsPresent=&Stream.sbgp_roll_IsPresent;
            #endif
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        }
        #endif
        #if defined(MEDIAINFO_AMR_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("AMR"))
        {
            //Creating the parser
            File_Amr MI;
            MI.Codec=Codec;
            Open_Buffer_Init(&MI);

            //Parsing
            Open_Buffer_Continue(&MI, 0);

            //Filling
            Finish(&MI);
            Merge(MI, StreamKind_Last, 0, StreamPos_Last);
        }
        #endif
        #if defined(MEDIAINFO_ADPCM_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("ADPCM"))
        {
            //Creating the parser
            File_Adpcm MI;
            MI.Codec=Codec;
            Open_Buffer_Init(&MI);

            //Parsing
            Open_Buffer_Continue(&MI, 0);

            //Filling
            Finish(&MI);
            Merge(MI, StreamKind_Last, 0, StreamPos_Last);

            Streams[moov_trak_tkhd_TrackID].IsPcm=true;
        }
        #endif
        #if defined(MEDIAINFO_PCM_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("PCM"))
        {
            //Info of stream size
            Streams[moov_trak_tkhd_TrackID].stsz_Sample_Multiplier=Channels*(int64u)SampleSize/8;
            #if MEDIAINFO_DEMUX
                Streams[moov_trak_tkhd_TrackID].PtsDtsAreSame=true;
            #endif // MEDIAINFO_DEMUX

            //Creating the parser
            #if defined(MEDIAINFO_SMPTEST0337_YES)
                if ((Channels==1 && (StreamPos_Last%2)==0)
             || (Streams.find(moov_trak_tkhd_TrackID-1)!=Streams.end() && Streams[moov_trak_tkhd_TrackID-1].IsPcmMono))
            {
                File_ChannelGrouping* Parser=new File_ChannelGrouping;
                if (StreamPos_Last%2 && !Streams[moov_trak_tkhd_TrackID-1].Parsers.empty())
                {
                    Parser->Channel_Pos=1;
                    Parser->Common=((File_ChannelGrouping*)Streams[moov_trak_tkhd_TrackID-1].Parsers[0])->Common;
                    Parser->StreamID=moov_trak_tkhd_TrackID-1;
                    Element_Code=moov_trak_tkhd_TrackID-1;
                }
                else
                {
                    Parser->Channel_Pos=0;
                    Streams[moov_trak_tkhd_TrackID].IsPcmMono=Streams[moov_trak_tkhd_TrackID].Parsers.empty(); //The next track uses the first parser
                }
                Parser->Channel_Total=2;
                Parser->SamplingRate=(int16u)SampleRate;
                Parser->BitDepth=(int8u)SampleSize;

                Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            }
            if (Channels==2 && SampleSize<=32 && SampleRate==48000) //Some SMPTE ST 337 streams are hidden in PCM stream
            {
                File_SmpteSt0337* Parser=new File_SmpteSt0337;
                Parser->BitDepth=(int8u)SampleSize;
                if (Version==2)
                    Parser->Endianness=(Flags&0x02)?'B':'L';
                Parser->ShouldContinueParsing=true;
                #if MEDIAINFO_DEMUX
                    if (Config->Demux_Unpacketize_Get())
                    {
                        Parser->Demux_Level=2; //Container
                        Parser->Demux_UnpacketizeContainer=true;
                    }
                #endif //MEDIAINFO_DEMUX
                Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            }
            if (Channels>=2 && SampleSize<=32 && SampleRate==48000) //Some SMPTE ST 337 streams are hidden in PCM stream
            {
                File_ChannelSplitting* Parser=new File_ChannelSplitting;
                Parser->BitDepth=(int8u)SampleSize;
                Parser->Sign='S'; //Default is "Signed" with QuickTime (to be confirmed), may be changed by flags
                if (Version==2)
                {
                    Parser->Endianness=(Flags&0x02)?'B':'L';
                    Parser->Sign=(Flags&0x01)?'F':((Flags&0x04)?'S':'U');
                }
                Parser->Codec=Codec;
                Parser->Channel_Total=(int8u)Channels;
                Parser->SamplingRate=(int16u)SampleRate;
                Parser->ShouldContinueParsing=true;
                #if MEDIAINFO_DEMUX
                    if (Config->Demux_Unpacketize_Get())
                    {
                        Parser->Demux_Level=2; //Container
                        Parser->Demux_UnpacketizeContainer=true;
                    }
                #endif //MEDIAINFO_DEMUX
                Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            }
            #endif

            //PCM parser
            File_Pcm* Parser=new File_Pcm;
            Parser->Channels=(int8u)Channels;
            Parser->SamplingRate=(int32u)SampleRate;
            Parser->BitDepth=(int8u)SampleSize;
            Parser->Sign='S'; //Default is "Signed" with QuickTime (to be confirmed), may be changed by flags
            #if MEDIAINFO_DEMUX
                if (Config->Demux_Unpacketize_Get())
                {
                    Parser->Demux_Level=2; //Container
                    Parser->Demux_UnpacketizeContainer=true;
                }
            #endif //MEDIAINFO_DEMUX
            if (Version==2)
            {
                Parser->Endianness=(Flags&0x02)?'B':'L';
                Parser->Sign=(Flags&0x01)?'F':((Flags&0x04)?'S':'U');
            }
            Parser->Codec=Codec;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser); //Warning: PCM parser must be the last one (for detection "by default" and this property is used when e.g. "Demux_SplitAudioBlocks" is used)
            Streams[moov_trak_tkhd_TrackID].IsPcm=true;

            #if MEDIAINFO_DEMUX
                Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
            #endif //MEDIAINFO_DEMUX
        }
        #endif
        #if defined(MEDIAINFO_DTS_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("DTS"))
        {
            //Creating the parser
            File_Dts* Parser=new File_Dts;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        }
        #endif
        #if defined(MEDIAINFO_FLAC_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("FLAC"))
        {
            //Creating the parser
            File_Flac* Parser=new File_Flac;
            Parser->NoFileHeader=true;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        }
        #endif
        #if defined(MEDIAINFO_MPEGA_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("MPEG Audio"))
        {
            //Creating the parser
            File_Mpega* Parser=new File_Mpega;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        }
        #endif
        #if defined(MEDIAINFO_MPEGH3DA_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("MPEG-H 3D Audio"))
        {
            //Creating the parser
            File_Mpegh3da* Parser=new File_Mpegh3da;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        }
        #endif
        if (Element_Code==0x6F776D61) //"owma"
        {
            //Parsing
            int32u SamplingRate, BytesPerSec;
            int16u CodecID, Channels, Data_Size, Resolution;
            Get_L2 (CodecID,                                            "Codec ID");
            Get_L2 (Channels,                                           "Number of Channels");
            Get_L4 (SamplingRate,                                       "Samples Per Second");
            Get_L4 (BytesPerSec,                                        "Average Number of Bytes Per Second");
            Skip_L2(                                                    "Block Alignment");
            Get_L2 (Resolution,                                         "Bits / Sample");
            Get_L2 (Data_Size,                                          "Codec Specific Data Size");

            //Filling
            Ztring Codec; Codec.From_Number(CodecID, 16);
            Codec.MakeUpperCase();
            CodecID_Fill(Codec, Stream_Audio, StreamPos_Last, InfoCodecID_Format_Riff);
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec, Codec); //May be replaced by codec parser
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec_CC, Codec);
            Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, Channels, 10, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_SamplingRate, SamplingRate, 10, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_BitRate, BytesPerSec*8, 10, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_BitDepth, Resolution, 10, true);

            FILLING_BEGIN();
                //Creating the parser
                     if (0);
                #if defined(MEDIAINFO_MPEGA_YES)
                else if (MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Riff, Ztring::ToZtring(CodecID, 16))==__T("MPEG Audio"))
                {
                    File_Mpega* Parser=new File_Mpega;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
                #endif
            FILLING_END();

            //Parsing
            if (Data_Size>0)
            {
                Element_Begin1("Codec Specific Data");
                switch (CodecID)
                {
                    case 0x0161 :
                                    //Parsing
                                    Skip_L4(                            "SamplesPerBlock");
                                    Skip_L2(                            "EncodeOptions");
                                    Skip_L4(                            "SuperBlockAlign");
                                    break;
                    default     : Skip_XX(Data_Size,                    "Unknown");
                }
                Element_End0();
            }

            //Demux
            #if MEDIAINFO_DEMUX
                if (!((MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("AVC") && Config->Demux_Avc_Transcode_Iso14496_15_to_Iso14496_10_Get())
                   || (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("HEVC") && Config->Demux_Hevc_Transcode_Iso14496_15_to_AnnexB_Get())))
                    switch (Config->Demux_InitData_Get())
                    {
                        case 0 :    //In demux event
                                    Demux_Level=2; //Container
                                    Demux(Buffer+Buffer_Offset+Element_Offset-(18+Data_Size), (size_t)(18+Data_Size), ContentType_Header);
                                    break;
                        case 1 :    //In field
                                    {
                                    std::string Data_Raw((const char*)(Buffer+Buffer_Offset+Element_Offset-(18+Data_Size)), (size_t)(18+Data_Size));
                                    std::string Data_Base64(Base64::encode(Data_Raw));
                                    Fill(Stream_Audio, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                                    Fill_SetOptions(Stream_Audio, StreamPos_Last, "Demux_InitBytes", "N NT");
                                    }
                                    break;
                        default :   ;
                    }
            #endif //MEDIAINFO_DEMUX
        }

        #if MEDIAINFO_DEMUX
            if (Streams[moov_trak_tkhd_TrackID].Parsers.empty() && Config_Demux)
            {
                File__Analyze* Parser=new File__Analyze; //Only for activating Demux
                Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            }
        #endif //MEDIAINFO_DEMUX
        for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++)
        {
            int64u Elemen_Code_Save=Element_Code;
            Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
            Open_Buffer_Init(Streams[moov_trak_tkhd_TrackID].Parsers[Pos]);
            Element_Code=Elemen_Code_Save;
            mdat_MustParse=true; //Data is in MDAT
        }

        if (Channels)
            Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, Channels, 10, true);
        if (SampleSize!=0 && Element_Code!=0x6D703461 && (Element_Code&0xFFFF0000)!=0x6D730000 && Retrieve_IsEmpty(Stream_Audio, StreamPos_Last, Audio_BitDepth)) //if not mp4a, and not ms*
            Fill(Stream_Audio, StreamPos_Last, Audio_BitDepth, SampleSize, 10, true);
        if (SampleRate)
            Fill(Stream_Audio, StreamPos_Last, Audio_SamplingRate, SampleRate, 10, true);

        //Sometimes, more Atoms in this atoms
        if (Element_Offset+8<Element_Size)
            Element_ThisIsAList();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxxText()
{
    Element_Name("Text");

    if (moov_trak_mdia_minf_stbl_stsd_Pos)
        return; //Handling only the first description

    FILLING_BEGIN();
        Ztring CodecID; CodecID.From_CC4((int32u)Element_Code);
        CodecID_Fill(CodecID, Stream_Text, StreamPos_Last, InfoCodecID_Format_Mpeg4);

        if (MediaInfoLib::Config.CodecID_Get(Stream_Text, InfoCodecID_Format_Mpeg4, CodecID, InfoCodecID_Format)==__T("EIA-608"))
        {
            //Creating the parser
            File_Mpeg4* Parser=new File_Mpeg4;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            Streams[moov_trak_tkhd_TrackID].IsCaption=true;
        }
        #if defined(MEDIAINFO_CDP_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Text, InfoCodecID_Format_Mpeg4, CodecID, InfoCodecID_Format)==__T("EIA-708"))
        {
            //Creating the parser
            File_Cdp* Parser=new File_Cdp;
            Parser->WithAppleHeader=true;
            Parser->AspectRatio=((float)16)/9; //TODO: this is hardcoded, must adapt it to the real video aspect ratio
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            Streams[moov_trak_tkhd_TrackID].IsCaption=true;
        }
        #endif
        #if defined(MEDIAINFO_TTML_YES)
        if (MediaInfoLib::Config.CodecID_Get(Stream_Text, InfoCodecID_Format_Mpeg4, CodecID, InfoCodecID_Format)==__T("TTML"))
        {
            //Creating the parser
            File_Ttml* Parser=new File_Ttml;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        }
        #endif
        #if MEDIAINFO_DEMUX
            if (Streams[moov_trak_tkhd_TrackID].Parsers.empty() && Config_Demux)
            {
                File__Analyze* Parser=new File__Analyze; //Only for activating Demux
                Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            }
        #endif //MEDIAINFO_DEMUX
        for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++)
        {
            int64u Elemen_Code_Save=Element_Code;
            Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
            Open_Buffer_Init(Streams[moov_trak_tkhd_TrackID].Parsers[Pos]);
            Element_Code=Elemen_Code_Save;
            mdat_MustParse=true; //Data is in MDAT
        }

        //Sometimes, more Atoms in this atoms
        if (Element_Offset+8<Element_Size)
            Element_ThisIsAList();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxxVideo()
{
    Element_Name("Video");

    int16u Width, Height, Depth, ColorTableID;
    int8u  CompressorName_Size;
    Ztring  CompressorName;
    bool   IsGreyscale;
    Skip_B2(                                                    "Version");
    Skip_B2(                                                    "Revision level");
    Skip_C4(                                                    "Vendor");
    Skip_B4(                                                    "Temporal quality");
    Skip_B4(                                                    "Spatial quality");
    Get_B2 (Width,                                              "Width");
    Get_B2 (Height,                                             "Height");
    Skip_B4(                                                    "Horizontal resolution");
    Skip_B4(                                                    "Vertical resolution");
    Skip_B4(                                                    "Data size");
    Skip_B2(                                                    "Frame count");
    Peek_B1(CompressorName_Size);
    if (CompressorName_Size<32)
    {
        //This is pascal string
        int8u CompressorName_Size2;
        Skip_B1(                                                "Compressor name size");
        Peek_B1(CompressorName_Size2);
        auto Duplicate = CompressorName_Size == CompressorName_Size2;
        if (Duplicate)
            Skip_B1(                                            "Compressor name size (duplicate)");
        Get_UTF8(CompressorName_Size, CompressorName,           "Compressor name");
        Skip_XX(32-1- Duplicate-CompressorName_Size,            "Padding");
    }
    else
        //this is hard-coded 32-byte string
        Get_UTF8(32, CompressorName,                            "Compressor name");
    Get_B2 (Depth,                                              "Depth");
    if (Depth>0x20 && Depth<0x40)
    {
        Depth-=0x20;
        IsGreyscale=true;
    }
    else if (Depth==1)
        IsGreyscale=true;
    else
        IsGreyscale=false;
    Get_B2 (ColorTableID,                                       "Color table ID");
    if (!IsGreyscale && (Depth>1 && Depth<=8) && !ColorTableID)
    {
        int32u ColorStart;
        int16u ColorEnd;
        Get_B4 (ColorStart,                                     "Color Start");
        Skip_B2(                                                "Color Count");
        Get_B2 (ColorEnd,                                       "Color End");
        int16u Count = 0;
        if (ColorStart <= ColorEnd)
            Count = ((int32u)ColorEnd) - ColorStart + 1;
        Loop_CheckValue(Count, 8, "Color_End");
        for (int32u Color=ColorStart; Color<=ColorEnd; Color++)
        {
            Skip_B2(                                            "Alpha");
            Skip_B2(                                            "Red");
            Skip_B2(                                            "Green");
            Skip_B2(                                            "Blue");
        }
    }

    if (moov_trak_mdia_minf_stbl_stsd_Pos)
        return; //Handling only the first description

    FILLING_BEGIN();
        Ztring Codec;
        Codec.From_CC4((int32u)Element_Code);
        //if (Codec!="mp4v") //mp4v is for Mpeg4 system
            CodecID_Fill(Codec, Stream_Video, StreamPos_Last, InfoCodecID_Format_Mpeg4);
        Fill(Stream_Video, StreamPos_Last, Video_Codec, Codec, true);
        Fill(Stream_Video, StreamPos_Last, Video_Codec_CC, Codec, true);
        Fill(Stream_Video, StreamPos_Last, Video_Encoded_Library, CompressorName);
        if (Codec==__T("drms"))
            Fill(Stream_Video, StreamPos_Last, Video_Encryption, "iTunes");
        if (Codec==__T("encv"))
            Fill(Stream_Video, StreamPos_Last, Video_Encryption, "Encrypted");
        if (Width)
            Fill(Stream_Video, StreamPos_Last, Video_Width, Width, 10, true);
        if (Height)
            Fill(Stream_Video, StreamPos_Last, Video_Height, Height, 10, true);
        if (moov_trak_tkhd_DisplayAspectRatio && Height && fabs(moov_trak_tkhd_DisplayAspectRatio-((float32)Width)/Height)>=FLT_EPSILON)
        {
            Fill(Stream_Video, StreamPos_Last, Video_DisplayAspectRatio, moov_trak_tkhd_DisplayAspectRatio, 3, true);
            Fill(Stream_Video, StreamPos_Last, Video_PixelAspectRatio, moov_trak_tkhd_DisplayAspectRatio/Width*Height, 3, true);
        }
        Fill(Stream_Video, StreamPos_Last, Video_Rotation, moov_trak_tkhd_Rotation, 3);
        Ztring Rotation_String=Ztring::ToZtring(moov_trak_tkhd_Rotation, 3);
        Rotation_String.TrimRight(__T('0'));
        Rotation_String.TrimRight(__T('.'));
        if (Rotation_String!=__T("0"))
            Fill(Stream_Video, StreamPos_Last, Video_Rotation_String, Rotation_String+__T("\xB0")); //degree sign

        //Specific cases
        if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            #if defined(MEDIAINFO_DVDIF_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("DV"))
                {
                    File_DvDif* Parser=new File_DvDif;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    #ifdef MEDIAINFO_DVDIF_ANALYZE_YES
                        Streams[moov_trak_tkhd_TrackID].IsDvDif=Streams[moov_trak_tkhd_TrackID].Parsers.size()==1;
                    #endif //MEDIAINFO_DVDIF_ANALYZE_YES
                }
            #endif
            #if defined(MEDIAINFO_MXF_YES)
                if (Element_Code==0x6D78336E || Element_Code==0x6D783370 || Element_Code==0x6D78356E || Element_Code==0x6D783570) //mx3n, mx3p, mx5n, mx5p
                {
                    File_Mxf* Parser=new File_Mxf;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser); // Note: MXF parser is set first but MPEG Video parser is still active because some IMX files have no MXF header

                    #if MEDIAINFO_DEMUX
                        Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                    #endif //MEDIAINFO_DEMUX
               }
            #endif
            #if defined(MEDIAINFO_AIC_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("AIC"))
                {
                    File_Aic* Parser=new File_Aic;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_AV1_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("AV1"))
                {
                    File_Av1* Parser=new File_Av1;
                    Parser->FrameIsAlwaysComplete=true;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_AV2_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("AV2"))
                {
                    File_Av2* Parser=new File_Av2;
                    Parser->FrameIsAlwaysComplete=true;
                    Parser->IsAnnexB=true;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    Streams[moov_trak_tkhd_TrackID].IsAv2=Streams[moov_trak_tkhd_TrackID].Parsers.size()==1;
                }
            #endif
            #if defined(MEDIAINFO_AVC_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("AVC"))
                {
                    File_Avc* Parser=new File_Avc;
                    Parser->FrameIsAlwaysComplete=true;
                    Parser->SizedBlocks_Probe=true; //Used if there is no usable configuration record
                    #if MEDIAINFO_DEMUX
                        switch ((int32u)Element_Code)
                        {
                            case  0x61693132: //ai12
                            case  0x61693232: //ai22
                            case  0x61693133: //ai13
                            case  0x61693233: //ai23
                            case  0x61693135: //ai15
                            case  0x61693235: //ai25
                            case  0x61693236: //ai26
                            case  0x61693136: //ai16
                            case  0x61693270: //ai2p
                            case  0x61693170: //ai1p
                            case  0x61693171: //ai1q
                            case  0x61693271: //ai2q
                            case  0x61693532: //ai52
                            case  0x61693533: //ai53
                            case  0x61693535: //ai55
                            case  0x61693536: //ai56
                            case  0x61693570: //ai5p
                            case  0x61693571: //ai5q
                            case  0x4156696E: //AVin
                                                Streams[moov_trak_tkhd_TrackID].Demux_Level|=(1<<7); //Add the flag, SPS/PPS must be sent
                                                Streams[moov_trak_tkhd_TrackID].CodecID=((int32u)Element_Code);
                                                switch ((Element_Code>>8)&0xF)
                                                {
                                                    case 1 : Fill(Stream_Video, StreamPos_Last, Video_Format_Commercial_IfAny, "AVC-Intra 100"); break;
                                                    case 2 : Fill(Stream_Video, StreamPos_Last, Video_Format_Commercial_IfAny, "AVC-Intra 200"); break;
                                                    case 5 : Fill(Stream_Video, StreamPos_Last, Video_Format_Commercial_IfAny, "AVC-Intra 50"); break;
                                                    default: Fill(Stream_Video, StreamPos_Last, Video_Format_Commercial_IfAny, "AVC-Intra"); break;
                                                }
                                                break;
                            default       :
                                                if (Config->Demux_Avc_Transcode_Iso14496_15_to_Iso14496_10_Get())
                                                {
                                                    Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                                                    Parser->Demux_Level=2; //Container
                                                    Parser->Demux_UnpacketizeContainer=true;
                                                }
                        }
                    #endif //MEDIAINFO_DEMUX
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    Streams[moov_trak_tkhd_TrackID].MayHaveCaption=true;
                }
            #endif
            #if defined(MEDIAINFO_AVS3V_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("AVS3 Video"))
                {
                    auto Parser=new File_Avs3V;
                    Parser->FrameIsAlwaysComplete=true;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_DIRAC_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("Dirac"))
                {
                    File_Dirac* Parser=new File_Dirac;
                    Parser->FrameIsAlwaysComplete=true;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_FFV1_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("FFV1"))
                {
                    File_Ffv1* Parser=new File_Ffv1;
                    Parser->Width=moov_trak_tkhd_Width>0?(int32u)moov_trak_tkhd_Width:0;
                    Parser->Height=moov_trak_tkhd_Height>0?(int32u)moov_trak_tkhd_Height:0;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_H263_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("H.263"))
                {
                    File_H263* Parser=new File_H263;
                    Parser->FrameIsAlwaysComplete=true;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_HEVC_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("HEVC"))
                {
                    File_Hevc* Parser=new File_Hevc;
                    Parser->FrameIsAlwaysComplete=true;
                    Parser->SizedBlocks_Probe=true; //Used if there is no usable configuration record
                    #if MEDIAINFO_DEMUX
                        if (Config->Demux_Hevc_Transcode_Iso14496_15_to_AnnexB_Get())
                        {
                            Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                            Parser->Demux_Level=2; //Container
                            Parser->Demux_UnpacketizeContainer=true;
                        }
                    #endif //MEDIAINFO_DEMUX
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    Streams[moov_trak_tkhd_TrackID].IsHevc=Streams[moov_trak_tkhd_TrackID].Parsers.size()==1;
                    Streams[moov_trak_tkhd_TrackID].MayHaveCaption=true;
                }
            #endif
            #if defined(MEDIAINFO_VVC_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("VVC"))
                {
                    File_Vvc* Parser=new File_Vvc;
                    Parser->FrameIsAlwaysComplete=true;
                    Parser->SizedBlocks_Probe=true; //Used if there is no usable configuration record
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_MPEGV_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("MPEG Video"))
                {
                    File_Mpegv* Parser=new File_Mpegv;
                    Parser->FrameIsAlwaysComplete=true;
                    #if MEDIAINFO_ADVANCED
                        Parser->InitDataNotRepeated_Optional=true;
                    #endif // MEDIAINFO_ADVANCED
                    #if MEDIAINFO_DEMUX
                        if (Streams[moov_trak_tkhd_TrackID].Demux_Level==4) //Intermediate
                        {
                            Parser->Demux_Level=2; //Container
                            Parser->Demux_UnpacketizeContainer=true;
                        }
                    #endif //MEDIAINFO_DEMUX
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    Streams[moov_trak_tkhd_TrackID].MayHaveCaption=true;
                }
            #endif
            #if defined(MEDIAINFO_PRORES_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("ProRes"))
                {
                    File_ProRes* Parser=new File_ProRes;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_VC1_YES)
                if (Element_Code!=0x76632D31 && MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("VC-1")) // If "vc-1" CodecID, there is a dvc1 atom, not using the hack with Sequence Header direct search
                {
                    File_Vc1* Parser=new File_Vc1;
                    Parser->FrameIsAlwaysComplete=true;
                    Open_Buffer_Init(Parser);
                    Open_Buffer_Continue(Parser);
                    Element_Offset=Element_Size;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    mdat_MustParse=true; //Data is in MDAT
                }
            #endif
            #if defined(MEDIAINFO_VC3_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("VC-3"))
                {
                    File_Vc3* Parser=new File_Vc3;
                    #if MEDIAINFO_DEMUX
                        if (Config->Demux_Unpacketize_Get())
                        {
                            Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                            Parser->Demux_Level=2; //Container
                            Parser->Demux_UnpacketizeContainer=true;
                        }
                    #endif //MEDIAINFO_DEMUX
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_VP9_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Ztring().From_CC4((int32u)Element_Code), InfoCodecID_Format)==__T("VP9"))
                {
                    File_Vp9* Parser=new File_Vp9;
                    Parser->fromMP4 = true;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_JPEG_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("JPEG"))
                {
                    File_Jpeg* Parser=new File_Jpeg;
                    Parser->StreamKind=Stream_Video;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    Streams[moov_trak_tkhd_TrackID].IsJpeg=Streams[moov_trak_tkhd_TrackID].Parsers.size()==1;
                }
            #endif
            #if defined(MEDIAINFO_MPEG4_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("JPEG 2000"))
                {
                    File_Mpeg4* Parser=new File_Mpeg4;
                    Parser->Jp2_StreamKind=Stream_Video;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);

                    #if MEDIAINFO_DEMUX
                        Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                    #endif //MEDIAINFO_DEMUX
                }
            #endif
            #if defined(MEDIAINFO_PNG_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("PNG"))
                {
                    File_Png* Parser=new File_Png;
                    Parser->StreamKind=Stream_Video;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif
            #if defined(MEDIAINFO_CINEFORM_YES)
                if (MediaInfoLib::Config.CodecID_Get(Stream_Video, InfoCodecID_Format_Mpeg4, Codec, InfoCodecID_Format)==__T("CineForm"))
                {
                    File_CineForm* Parser=new File_CineForm;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif

            #if MEDIAINFO_DEMUX
                if (Streams[moov_trak_tkhd_TrackID].Parsers.empty() && Config_Demux)
                {
                    File__Analyze* Parser=new File__Analyze; //Only for activating Demux
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                }
            #endif //MEDIAINFO_DEMUX
            for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++)
                if (!Streams[moov_trak_tkhd_TrackID].Parsers[Pos]->Status[IsAccepted])
                {
                    int64u Elemen_Code_Save=Element_Code;
                    Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
                    Open_Buffer_Init(Streams[moov_trak_tkhd_TrackID].Parsers[Pos]);
                    Element_Code=Elemen_Code_Save;
                    mdat_MustParse=true; //Data is in MDAT
                }
        }

        //RGB(Vertices_String)
        if (Codec==__T("raw ") || Codec==__T("rle "))
        {
            if (IsGreyscale)
            {
                Fill(Stream_Video, StreamPos_Last, Video_ColorSpace, "Y", Unlimited, true, true);
                Fill(Stream_Video, StreamPos_Last, Video_BitDepth, Depth);
            }
            else if (Depth==32)
            {
                Fill(Stream_Video, StreamPos_Last, Video_ColorSpace, "RGBA", Unlimited, true, true);
                Fill(Stream_Video, StreamPos_Last, Video_BitDepth, Depth/4);
            }
            else
                Fill(Stream_Video, StreamPos_Last, Video_BitDepth, Depth/3);
        }
        else if (Codec==__T("AVrp"))
            Fill(Stream_Video, StreamPos_Last, Video_BitDepth, 10);

        //Descriptors or a list (we can see both!)
        if (Element_Offset+8<=Element_Size
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)<='9'))
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)<='9'))
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)<='9'))
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)<='9')))
                Element_ThisIsAList();
        else if (Element_Offset<Element_Size)
            Descriptors();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxxOthers(const string& CodecIDAddition)
{
    switch (Element_Code)
    {
        case Elements::moov_trak_mdia_minf_stbl_stsd_it35: Element_Name("ITU-T T.35 metadata"); break;
        case Elements::moov_trak_mdia_minf_stbl_stsd_mp4s: Element_Name("Stream"); break; //Defined in ISO-IEC 14496-14
    }

    if (moov_trak_mdia_minf_stbl_stsd_Pos)
        return; //Handling only the first description

    if (Element_Code)
    {
        CodecID_Fill(Ztring().From_CC4((int32u)Element_Code), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
        if (!CodecIDAddition.empty())
        {
            auto CodecID=Retrieve(Stream_Other, StreamPos_Last, Other_CodecID).To_UTF8();
            Fill(Stream_Other, StreamPos_Last, Other_CodecID, CodecID+'-'+CodecIDAddition, true, true);
        }
    }

    //ITU-T T.35 timed metadata
    if (Element_Code==Elements::moov_trak_mdia_minf_stbl_stsd_it35)
    {
        moov_trak_mdia_minf_stbl_stsd_xxxx_it35();
        return;
    }

    FILLING_BEGIN();
        //Specific cases
        if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            #if defined(MEDIAINFO_MXF_YES)
                if (Element_Code==Elements::moov_trak_mdia_minf_stbl_stsd_rtmd) //rtmd
                {
                    File_Mxf* Parser=new File_Mxf;
                    Parser->IsRtmd=true;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);

                    #if MEDIAINFO_DEMUX
                        Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                    #endif //MEDIAINFO_DEMUX
               }
            #endif
            for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++)
                if (!Streams[moov_trak_tkhd_TrackID].Parsers[Pos]->Status[IsAccepted])
                {
                    int64u Elemen_Code_Save=Element_Code;
                    Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
                    Open_Buffer_Init(Streams[moov_trak_tkhd_TrackID].Parsers[Pos]);
                    Element_Code=Elemen_Code_Save;
                    mdat_MustParse=true; //Data is in MDAT
                }
        }

        //Descriptors or a list
        if (Element_Offset+8<=Element_Size
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+0)<='9'))
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+1)<='9'))
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+2)<='9'))
             && ((CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)>='A' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)<='z') || (CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)>='0' && CC1(Buffer+Buffer_Offset+(size_t)Element_Offset+4+3)<='9')))
                Element_ThisIsAList();
        else if (Element_Offset<Element_Size)
            Descriptors();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_it35()
{
    //Parsing
    int8u it35_identifier_length;
    Get_B1 (it35_identifier_length,                             "it35_identifier_length");
    if (it35_identifier_length>Element_Size-Element_Offset)
    {
        Trusted_IsNot("it35_identifier_length not valid");
        return;
    }
    #if defined(MEDIAINFO_T35_YES)
        std::string it35_identifier((const char*)Buffer+Buffer_Offset+(size_t)Element_Offset, it35_identifier_length);
    #endif //defined(MEDIAINFO_T35_YES)
    Skip_XX(it35_identifier_length,                             "it35_identifier");
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "(Unknown)");

    FILLING_BEGIN();
        #if defined(MEDIAINFO_T35_YES)
            auto& Stream=Streams[moov_trak_tkhd_TrackID];
            if (Stream.Parsers.empty())
            {
                //The ITU-T T.35 parser provides the format of the track and the content of the first sample as a video stream, merged in the video track that the metadata track refers to
                File_T35* Parser=new File_T35(nullptr);
                Parser->Identifier=it35_identifier;
                Parser->IsMetadataTrackOrItem=true;
                int64u Elemen_Code_Save=Element_Code;
                Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
                Open_Buffer_Init(Parser);
                Element_Code=Elemen_Code_Save;
                Stream.Parsers.push_back(Parser);
                mdat_MustParse=true; //Data is in MDAT
            }
        #endif //defined(MEDIAINFO_T35_YES)
    FILLING_END();
}

//---------------------------------------------------------------------------
// Source: http://wiki.multimedia.cx/index.php?title=Apple_Lossless_Audio_Coding
//         https://github.com/macosforge/alac
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_alac()
{
    NAME_VERSION_FLAG("ALAC", 0);

    //Parsing
    int32u  bitrate, samplerate;
    int8u   bitdepth, channels;
    Skip_B4(                                                    "frameLength (max sample per frame)");
    Skip_B1(                                                    "compatibleVersion (0)");
    Get_B1 (bitdepth,                                           "bitDepth");
    Skip_B1(                                                    "pb (rice history mult)");
    Skip_B1(                                                    "mb (rice initial history)");
    Skip_B1(                                                    "kb (rice kmodifier)");
    Get_B1 (channels,                                           "numChannels");
    Skip_B2(                                                    "maxRun");
    Skip_B4(                                                    "maxFrameBytes (max coded frame size)");
    Get_B4 (bitrate,                                            "avgBitRate");
    Get_B4 (samplerate,                                         "sampleRate");

    FILLING_BEGIN_PRECISE();
        if (bitdepth)
            Fill(Stream_Audio, StreamPos_Last, Audio_BitDepth, bitdepth, 10, true);
        if (channels)
            Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, channels, 10, true);
        if (bitrate)
            Fill(Stream_Audio, StreamPos_Last, Audio_BitRate_Nominal, bitrate, 10, true);
        if (samplerate)
            Fill(Stream_Audio, StreamPos_Last, Audio_SamplingRate, samplerate, 10, true);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_amve()
{
    Element_Name("Ambient Viewing Environment");

    //Parsing
    float64 ambient_viewing_environment_illuminance;
    Ztring ambient_viewing_environment_illuminance_string, ambient_viewing_environment_chromaticity;
    Get_AmbientViewingEnvironment(ambient_viewing_environment_illuminance, ambient_viewing_environment_illuminance_string, ambient_viewing_environment_chromaticity);

    //Filling
    if (ambient_viewing_environment_illuminance && !ambient_viewing_environment_illuminance_string.empty()) {
        Fill(Stream_Video, 0, "AmbientViewingEnvironment_Illuminance", ambient_viewing_environment_illuminance);
        Fill_SetOptions(Stream_Video, 0, "AmbientViewingEnvironment_Illuminance", "N NF");
        Fill(Stream_Video, 0, "AmbientViewingEnvironment_Illuminance/String", ambient_viewing_environment_illuminance_string);
    }
    if (!ambient_viewing_environment_chromaticity.empty()) {
        Fill(Stream_Video, 0, "AmbientViewingEnvironment_Chromaticity", ambient_viewing_environment_chromaticity);
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_AALP()
{
    Element_Name("Avid Alpha Coding Type");

    //Parsing
    int32u NumberOfTypes;
    Skip_C4(                                                    "Tag");
    Skip_C4(                                                    "Version");
    Get_B4 (NumberOfTypes,                                      "Number of types");
    Loop_CheckValue(NumberOfTypes, 4, "Number_of_types");
    for (int32u i=0; i<NumberOfTypes; i++)
        Skip_C4(                                                "Encoding type");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_ACLR()
{
    Element_Name("Avid Color Sampling Type");

    //Parsing
    Skip_C4(                                                    "Tag");
    Skip_C4(                                                    "Version");
    Skip_B4(                                                    "YUV range"); // 1 = In CCIR; 2 = In Full Range; 3 = In 709 (what is it?)
    Skip_B4(                                                    "Reserved"); // Must be 0
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_APRG()
{
    Element_Name("Avid Progressive Type");

    //Parsing
    int32u ScanType;
    Skip_C4("Tag");
    Skip_C4(                                                    "Version");
    Get_B4 (ScanType,                                           "Number of fields"); Param_Info1(ScanType==1?"Progressive":ScanType==2?"Interlaced":"");
    Skip_B4(                                                    "Reserved"); // Must be 0
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_apvC()
{
    NAME_VERSION_FLAG("APVDecoderConfigurationBox", 0);
    AddCodecConfigurationBoxInfo();
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data not analyzed");
        return; //Handling only the first description
    }

    //Parsing
        #ifdef MEDIAINFO_APV_YES
        for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++) //Removing any previous parser (in case of multiple streams in one track, or dummy parser for demux)
            delete Streams[moov_trak_tkhd_TrackID].Parsers[Pos];
        Streams[moov_trak_tkhd_TrackID].Parsers_Clear();

        File_Apv* Parser=new File_Apv;
        Parser->FrameIsAlwaysComplete=true;
        #if MEDIAINFO_DEMUX
            Element_Code=moov_trak_tkhd_TrackID;
        #endif //MEDIAINFO_DEMUX
        Open_Buffer_Init(Parser);
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse=true; //Data is in MDAT

        //Parsing
        Open_Buffer_OutOfBand(Parser);
    #else
        Skip_XX(Element_Size,                                   "APV Data");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_ARES()
{
    Element_Name("Avid Resolution Coding Type");

    //Parsing
    //Source: http://lists.apple.com/archives/quicktime-api/2012/Mar/msg00039.html
    int32u x1;
    Skip_C4(                                                    "Tag");
    Skip_C4(                                                    "Version");
    Skip_B4(                                                    "Compression ID"); //Compression ID, From inspection this is 160 for MPEG 50, 161 for MPEG 40 and 162 for MPEG 30. 171 for raw?
    Skip_B4(                                                    "Field width");
    Skip_B4(                                                    "Field height");
    Get_B4 (x1,                                                 "Number of fields"); Param_Info1(x1==1?"Progressive":x1==2?"Interlaced":"");
    Skip_B4(                                                    "Number of black lines");
    Skip_B4(                                                    "Video format"); // 1 = NTSC, 2 = PAL, 3 = Custom, 4 = 1080i, 5 = 1080p, 6 = 720p
    Skip_B4(                                                    "Compression table ID");
    Skip_B4(                                                    "Render min scale factor (part 1)");
    Skip_B4(                                                    "Render min scale factor (part 2)");
    Skip_B4(                                                    "Render min scale factor (part 3)");
    Skip_String(32,                                             "Name");
    Skip_String(32,                                             "Format");

    switch (x1)
    {
        case 0x01 : Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Progressive", Unlimited, true, true); break;
        case 0x02 : Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Interlaced", Unlimited, true, true); break;
        default   : ;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_AORD()
{
    Element_Name("Avid Ordering Type");

    //Parsing
    Skip_C4(                                                    "Tag");
    Skip_C4(                                                    "Version");
    Skip_B4(                                                    "Field structure ordering"); // 1 = Split fields, 2 = Interlaced fields
    Skip_B4(                                                    "Field time ordering"); // 1 = First field in buffer is odd (timecode 1), 2 = First field in buffer is even (timecode 2)
    Skip_B4(                                                    "Field display ordering"); // 1 = First field in time display first line, 2 = First field in time display second line, 
    Skip_B4(                                                    "Byte ordering"); // 1 = YCbCr, 2 = CbYCrY
    Skip_B4(                                                    "Reserved"); // Must be 0
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_av1C()
{
    Element_Name("AV1CodecConfigurationRecord");
    AddCodecConfigurationBoxInfo();
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data not analyzed");
        return; //Handling only the first description
    }

    //Parsing
    #ifdef MEDIAINFO_AV1_YES
        for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++) //Removing any previous parser (in case of multiple streams in one track, or dummy parser for demux)
            delete Streams[moov_trak_tkhd_TrackID].Parsers[Pos];
        Streams[moov_trak_tkhd_TrackID].Parsers_Clear();

        File_Av1* Parser=new File_Av1;
        Parser->FrameIsAlwaysComplete=true;
        #if MEDIAINFO_DEMUX
            Element_Code=moov_trak_tkhd_TrackID;
        #endif //MEDIAINFO_DEMUX
        Open_Buffer_Init(Parser);
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse=true; //Data is in MDAT

        //Demux
        #if MEDIAINFO_DEMUX
            switch (Config->Demux_InitData_Get())
            {
                case 0 :    //In demux event
                            Demux_Level=2; //Container
                            Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_Header);
                            break;
                case 1 :    //In field
                            {
                            std::string Data_Raw((const char*)(Buffer+Buffer_Offset), (size_t)Element_Size);
                            std::string Data_Base64(Base64::encode(Data_Raw));
                            Fill(Stream_Video, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                            Fill_SetOptions(Stream_Video, StreamPos_Last, "Demux_InitBytes", "N NT");
                            }
                            break;
                default :   ;
            }
        #endif //MEDIAINFO_DEMUX

        //Parsing
        Open_Buffer_OutOfBand(Parser);
    #else
        Skip_XX(Element_Size,                                   "AV1 Data");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_av2C()
{
    Element_Name(Element_Offset<Element_Size && !(Buffer[Buffer_Offset+(size_t)Element_Offset]&0x80)?"OutOfBandAV2CodecConfigurationBox":"AV2CodecConfigurationRecord"); //Without marker bit, from the AV2 ISOBMFF binding
    AddCodecConfigurationBoxInfo();
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data not analyzed");
        return; //Handling only the first description
    }

    //Parsing
    #ifdef MEDIAINFO_AV2_YES
        for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++) //Removing any previous parser (in case of multiple streams in one track, or dummy parser for demux)
            delete Streams[moov_trak_tkhd_TrackID].Parsers[Pos];
        Streams[moov_trak_tkhd_TrackID].Parsers_Clear();

        File_Av2* Parser=new File_Av2;
        Parser->FrameIsAlwaysComplete=true;
        Parser->IsAnnexB=true;
        #if MEDIAINFO_DEMUX
            Element_Code=moov_trak_tkhd_TrackID;
        #endif //MEDIAINFO_DEMUX
        Open_Buffer_Init(Parser);
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        Streams[moov_trak_tkhd_TrackID].IsAv2=true;
        mdat_MustParse=true; //Data is in MDAT

        //Parsing
        Open_Buffer_OutOfBand(Parser);
    #else
        Skip_XX(Element_Size,                                   "AV2 Data");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_au2C()
{
    Element_Name("InBandAV2CodecConfigurationBox");
    AddCodecConfigurationBoxInfo();

    //Parsing
    int8u max_profile_idc, max_level_idx;
    bool max_tier;
    BS_Begin();
    Skip_S1(3,                                                  "reserved1");
    Info_S1(2, max_num_streams_minus1,                          "max_num_streams_minus1"); Param_Info2(max_num_streams_minus1+1, " streams");
    Get_S1 (5, max_profile_idc,                                 "max_profile_idc");
    #if defined(MEDIAINFO_AV2_YES)
        Param_Info1(Av2_seq_profile_idc(max_profile_idc));
    #endif //defined(MEDIAINFO_AV2_YES)
    Get_S1 (5, max_level_idx,                                   "max_level_idx");
    #if defined(MEDIAINFO_AV2_YES)
        Param_Info1(Av2_seq_level_idx(max_level_idx));
    #endif //defined(MEDIAINFO_AV2_YES)
    Get_SB (   max_tier,                                        "max_tier");
    BS_End();

    #if defined(MEDIAINFO_AV2_YES)
    FILLING_BEGIN();
        if (moov_trak_mdia_minf_stbl_stsd_Pos<=1) //Handling only the first description
        {
            //Profile and level of the stream if its sequence header is not parsed
            string Format_Profile=Av2_seq_profile_idc(max_profile_idc);
            Format_Profile+='@';
            Format_Profile+=Av2_seq_level_idx(max_level_idx);
            Fill(Stream_Video, StreamPos_Last, Video_Format_Profile, Format_Profile);

            //Maximums checked with each sequence header
            auto& Stream_Temp=Streams[moov_trak_tkhd_TrackID];
            if (Stream_Temp.IsAv2)
            {
                auto Parser=(File_Av2*)Stream_Temp.Parsers[0];
                Parser->InBand_max_profile_idc=max_profile_idc;
                Parser->InBand_max_level_idx=max_level_idx;
                Parser->InBand_max_tier=max_tier;
            }
        }
    FILLING_END();
    #endif //defined(MEDIAINFO_AV2_YES)
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_avcC()
{
    Element_Name("AVC decode");
    AddCodecConfigurationBoxInfo();

    //Parsing
    int8u Version;
    Get_B1 (Version,                                            "Version");
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data not analyzed");
        return; //Handling only the first description
    }
    else if (Version==1)
    {
        #ifdef MEDIAINFO_AVC_YES
            for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++) //Removing any previous parser (in case of multiple streams in one track, or dummy parser for demux)
                delete Streams[moov_trak_tkhd_TrackID].Parsers[Pos];
            Streams[moov_trak_tkhd_TrackID].Parsers_Clear();

            File_Avc* Parser=new File_Avc;
            Parser->FrameIsAlwaysComplete=true;
            #if MEDIAINFO_DEMUX
                Element_Code=moov_trak_tkhd_TrackID;
                if (Config->Demux_Avc_Transcode_Iso14496_15_to_Iso14496_10_Get())
                {
                    Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                    Parser->Demux_Level=2; //Container
                    Parser->Demux_UnpacketizeContainer=true;
                }
            #endif //MEDIAINFO_DEMUX
            Open_Buffer_Init(Parser);
            Parser->MustParse_SPS_PPS=true;
            Parser->MustSynchronize=false;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT

            //Demux
            #if MEDIAINFO_DEMUX
                if (!Config->Demux_Avc_Transcode_Iso14496_15_to_Iso14496_10_Get())
                    switch (Config->Demux_InitData_Get())
                    {
                        case 0 :    //In demux event
                                    Demux_Level=2; //Container
                                    Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_Header);
                                    break;
                        case 1 :    //In field
                                    {
                                    std::string Data_Raw((const char*)(Buffer+Buffer_Offset), (size_t)Element_Size);
                                    std::string Data_Base64(Base64::encode(Data_Raw));
                                    Fill(Stream_Video, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                                    Fill_SetOptions(Stream_Video, StreamPos_Last, "Demux_InitBytes", "N NT");
                                    }
                                    break;
                        default :   ;
                    }
            #endif //MEDIAINFO_DEMUX

            //Parsing
            Open_Buffer_Continue(Parser);

            Parser->MustParse_SPS_PPS=false;
            Parser->SizedBlocks=true;  //Now this is SizeBlocks
        #else
            Skip_XX(Element_Size-Element_Offset,                "AVC Data");
        #endif
    }
    else
        Skip_XX(Element_Size-Element_Offset,                    "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_avcE()
{
    Element_Name("Dolby Vision EL AVC");
    AddCodecConfigurationBoxInfo();

    //Parsing
    Skip_XX(Element_Size,                                       "AVCDecoderConfigurationRecord"); //enhancement-layer configuration information required to initialize the Dolby Vision decoder for the enhancement - layer substream
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_bitr()
{
    Element_Name("BitRate");

    //Parsing
    int32u Avg_Bitrate, Max_Bitrate;
    Get_B4 (Avg_Bitrate,                                        "Avg_Bitrate");
    Get_B4 (Max_Bitrate,                                        "Max_Bitrate");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        if (Avg_Bitrate)
            Fill(StreamKind_Last, StreamPos_Last, "BitRate", Avg_Bitrate);
        if (Max_Bitrate)
            Fill(StreamKind_Last, StreamPos_Last, "BitRate_Maximum", Max_Bitrate);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_btrt()
{
    Element_Name("BitRate");

    //Parsing
    int32u maxBitrate, avgBitrate;
    Skip_B4(                                                    "bufferSizeDB");
    Get_B4 (maxBitrate,                                         "maxBitrate");
    Get_B4 (avgBitrate,                                         "avgBitrate");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        //if (avgBitrate)
        //    Fill(StreamKind_Last, StreamPos_Last, "BitRate",         avgBitrate); //Not trustable enough, and we have precise bitrate from stream size with
        if (maxBitrate)
        {
            const Ztring& PreviousMaxBitRate=Retrieve(StreamKind_Last, StreamPos_Last, "BitRate_Maximum");
            if (PreviousMaxBitRate.empty() || PreviousMaxBitRate.To_int64u()!= maxBitrate) //TODO: a more generic test about duplicated values
                Fill(StreamKind_Last, StreamPos_Last, "BitRate_Maximum", maxBitrate);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_ccst()
{
    NAME_VERSION_FLAG("Coding Constraints", 0);

    //Parsing
    BS_Begin();
    Skip_SB(                                                    "all_ref_pics_intra");
    Skip_SB(                                                    "intra_pred_used");
    Skip_S1(4,                                                  "max_ref_pic_used");
    Skip_BS(26,                                                 "reserved");
    BS_End();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_chan()
{
    NAME_VERSION_FLAG("Channels", 0);

    //Parsing
    //From http://developer.apple.com/mac/library/documentation/MusicAudio/Reference/CAFSpec/CAF_spec/CAF_spec.html
    std::string ChannelDescription_Layout;
    int64u ChannelLabels=0;
    int32u ChannelLayoutTag, ChannelBitmap, NumberChannelDescriptions;
    bool ChannelLabels_Valid=true;
    Get_B4 (ChannelLayoutTag,                                   "ChannelLayoutTag");
    Get_B4 (ChannelBitmap,                                      "ChannelBitmap");
    Get_B4 (NumberChannelDescriptions,                          "NumberChannelDescriptions");
    //if (ChannelLayoutTag==0) //UseChannelDescriptions
    {
        Loop_CheckValue(NumberChannelDescriptions, 20, "NumberChannelDescriptions");
        for (int32u Pos=0; Pos<NumberChannelDescriptions; Pos++)
        {
            Element_Begin1("ChannelDescription");
            int32u ChannelLabel;
            Get_B4 (ChannelLabel,                                   "ChannelLabel");
            string ChannelLayout=Mpeg4_chan_ChannelDescription_Layout(ChannelLabel);
            Param_Info1(ChannelLayout);
            Element_Info1(ChannelLayout);
            if (ChannelLabel<64)
                ChannelLabels|=(((int64u)1)<<ChannelLabel);
            else
                ChannelLabels_Valid=false;
            ChannelDescription_Layout+=ChannelLayout;
            ChannelDescription_Layout+=__T(' ');
            Skip_B4(                                                "ChannelFlags");
            Skip_BF4(                                               "Coordinates (0)");
            Skip_BF4(                                               "Coordinates (1)");
            Skip_BF4(                                               "Coordinates (2)");
            Element_End0();
        }
        if (!ChannelDescription_Layout.empty())
            ChannelDescription_Layout.resize(ChannelDescription_Layout.size()-1);
    }

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        if (ChannelLayoutTag==0x10000) //UseChannelBitmap
        {
            int8u Channels=0;
            for (size_t Bit=0; Bit<18; Bit++)
                if (ChannelBitmap&(1<<Bit))
                {
                    Channels++;
                    ChannelDescription_Layout+=Mpeg4_chan_ChannelDescription_Layout((int32u)(Bit+1));
                    ChannelDescription_Layout+=__T(' ');
                }
            if (Channels)
            {
                //Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, Channels, 10, true); //Channel count from this atom should not be used as a primary source, it may be wrong
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, Mpeg4_chan_ChannelBitmap(ChannelBitmap), true, true);
                if (!ChannelDescription_Layout.empty())
                {
                    ChannelDescription_Layout.resize(ChannelDescription_Layout.size()-1);
                    Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, ChannelDescription_Layout.c_str(), Unlimited, true, true);
                }
            }
        }
        else if (ChannelLayoutTag>0x10000)
        {
            //int16u Channels=ChannelLayoutTag&0x0000FFFF;
            int16u Ordering=(ChannelLayoutTag&0xFFFF0000)>>16;
            //Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, Channels, 10, true); //Channel count from this atom should not be used as a primary source, it may be wrong
            if (Ordering==100 && ChannelDescription_Layout=="M")
            {
                // ChannelDescription_Layout is more precise, it does the difference between C and Mono
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, "Mono", Unlimited, true, true);
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, "M", Unlimited, true, true);
            }
            else
            {
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, Mpeg4_chan(Ordering), Unlimited, true, true);
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, Mpeg4_chan_Layout(Ordering), Unlimited, true, true);
            }
        }
        if (!ChannelDescription_Layout.empty()) //UseChannelDescriptions
        {
            Ztring ChannelLayout_Previous=Retrieve(Stream_Audio, StreamPos_Last, Audio_ChannelLayout);
            ChannelLayout_Previous.FindAndReplace(__T("Rls"), __T("Lrs"), 0, Ztring_Recursive); //TODO: there is a mix of "Rls" and "Lrs", should use "Rls" everywhere in MOV due to specs
            if (ChannelLayout_Previous.To_UTF8()!=ChannelDescription_Layout)
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, ChannelDescription_Layout.c_str());
            if (ChannelLabels_Valid)
            {
                Ztring ChannelPositions_Previous=Retrieve(Stream_Audio, StreamPos_Last, Audio_ChannelPositions);
                ChannelPositions_Previous.FindAndReplace(__T("Rear:"), __T("Back:"), 0, Ztring_Recursive); //TODO: there is a mix of "Rear" and "Back", should use "Rear" everywhere
                string ChannelDescription=Mpeg4_chan_ChannelDescription(ChannelLabels);
                if (ChannelPositions_Previous.To_UTF8()!=ChannelDescription)
                    Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, ChannelDescription);
            }
            else
            {
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, ChannelDescription_Layout);
            }
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_chnl()
{
    NAME_VERSION_FLAG("Channel layout", 0);

    // Parsing
    int8u stream_structure, definedLayout=0;
    string speaker_positions;
    Get_B1 (stream_structure,                                   "stream_structure");
    if (stream_structure & 1) // channelStructured
    {
        Get_B1 (definedLayout,                                  "definedLayout"); Param_Info1C(!definedLayout, Aac_ChannelLayout_GetString(definedLayout));
        if (!definedLayout)
        {
            Loop_CheckValue(channelcount, 1, "channelcount");
            for (int16u i=0; i<channelcount; i++)
            {
                int8u speaker_position;
                Get_B1 (speaker_position,                       "speaker_position"); Param_Info1(Aac_OutputChannelPosition_GetString(speaker_position));
                if (speaker_position==126) // explicit position
                {
                    Info_B2(azimuth,                            "azimuth"); Param_Info1((int16s)azimuth);
                    Info_B1(elevation,                          "elevation"); Param_Info1((int8s)elevation);
                }
                speaker_positions+=Aac_OutputChannelPosition_GetString(speaker_position);
                speaker_positions+=' ';
            }
        }
        else
        {
            Skip_B8(                                            "omittedChannelsMap");
        }
    }
    if (stream_structure & 2) // objectStructured
    {
        int8u object_count;
        Get_B1 (object_count,                                   "object_count");
    }

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        if (StreamKind_Last!=Stream_Audio)
            return;
        if (definedLayout)
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, Aac_ChannelLayout_GetString(definedLayout), true, true);
        else if (!speaker_positions.empty())
        {
            if (speaker_positions.find("126 ")==string::npos)
            {
                speaker_positions.pop_back();
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, speaker_positions, true, true);
            }
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_acxd()
{
    Element_Name("Auro-Cx Decoder Config");

    //Parsing
    // Declared layout is a BE16 Auro channel-id bit mask near the end of acxd
    // (offset 36 for the common 39-byte config; Element_Size-3 for longer boxes).
    int16u Layout=0;
    if (Element_Size>=39)
    {
        Skip_XX(Element_Size-3,                                 "Decoder config");
        Get_B2 (Layout,                                         "channel_layout"); Param_Info1(Ztring::ToZtring(Layout, 16));
        #if MEDIAINFO_TRACE
            if (const char* Name=Mpeg4_AuroCx_LayoutName(Layout))
                Param_Info1(Name);
        #endif //MEDIAINFO_TRACE
        Skip_B1(                                                "reserved");
    }
    else if (Element_Size>=38)
    {
        Skip_XX(36,                                             "Decoder config");
        Get_B2 (Layout,                                         "channel_layout"); Param_Info1(Ztring::ToZtring(Layout, 16));
        #if MEDIAINFO_TRACE
            if (const char* Name=Mpeg4_AuroCx_LayoutName(Layout))
                Param_Info1(Name);
        #endif //MEDIAINFO_TRACE
        Skip_XX(Element_Size-Element_Offset,                    "reserved");
    }
    else
    {
        Skip_XX(Element_Size,                                   "Decoder config");
        return;
    }

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        if (StreamKind_Last==Stream_Audio && Layout)
        {
            int8u ChannelCount=0;
            for (int8u i=0; i<16; i++)
                if (Layout&(1<<i))
                    ChannelCount++;
            if (ChannelCount)
                Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, ChannelCount, 10, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, Mpeg4_AuroCx_ChannelLayout(Layout), true, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, Mpeg4_AuroCx_ChannelPositions(Layout), true, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions_String2, Mpeg4_AuroCx_ChannelPositions2(Layout), true, true);
            if (const char* Name=Mpeg4_AuroCx_LayoutName(Layout))
                Fill(Stream_Audio, StreamPos_Last, Audio_Format_Settings, Name);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_clap()
{
    Element_Name("Clean Aperture");

    //Parsing
    int32u apertureWidth_N, apertureWidth_D, apertureHeight_N, apertureHeight_D;
    Get_B4 (apertureWidth_N,                                    "apertureWidth_N");
    Get_B4 (apertureWidth_D,                                    "apertureWidth_D");
    Get_B4 (apertureHeight_N,                                   "apertureHeight_N");
    Get_B4 (apertureHeight_D,                                   "apertureHeight_D");
    Skip_B4(                                                    "horizOff_N");
    Skip_B4(                                                    "horizOff_D");
    Skip_B4(                                                    "vertOff_N");
    Skip_B4(                                                    "vertOff_D");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        if (apertureWidth_N && apertureWidth_D && apertureHeight_N && apertureHeight_D)
        {
            Streams[moov_trak_tkhd_TrackID].CleanAperture_Width=((float)apertureWidth_N)/apertureWidth_D;
            Streams[moov_trak_tkhd_TrackID].CleanAperture_Height=((float)apertureHeight_N)/apertureHeight_D;
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_clli()
{
    Element_Name("Content Light Level Info");

    Ztring MaxCLL, MaxFALL;

    Get_LightLevel(MaxCLL, MaxFALL);

    FILLING_BEGIN();
        Fill(Stream_Video, StreamPos_Last, "MaxCLL", MaxCLL);
        Fill(Stream_Video, StreamPos_Last, "MaxFALL", MaxFALL);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_colr()
{
    Element_Name("Color Parameter");

    //Parsing
    int32u ColorParameterType;
    Get_C4 (ColorParameterType,                                 "Color parameter type");
    switch (ColorParameterType)
    {
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_clcn: moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclc(true); break;
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclc: moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclc(); break;
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclx: moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclc(false, true); break;
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_prof:
        case Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_rICC: moov_trak_mdia_minf_stbl_stsd_xxxx_colr_prof(); break;
        default                                                    : Skip_XX(Element_Size-Element_Offset, "Unknown");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_nclc(bool LittleEndian, bool HasFlags)
{
    //Parsing
    int16u  colour_primaries, transfer_characteristics, matrix_coefficients;
    bool full_range_flag;
    if (LittleEndian)
        Get_L2 (colour_primaries,                               "Primaries index");
    else
        Get_B2 (colour_primaries,                               "Primaries index");
    Param_Info1(Mpegv_colour_primaries((int8u)colour_primaries));
    if (LittleEndian)
        Get_L2 (transfer_characteristics,                       "Transfer function index");
    else
        Get_B2 (transfer_characteristics,                       "Transfer function index");
    Param_Info1(Mpegv_transfer_characteristics((int8u)transfer_characteristics));
    if (LittleEndian)
        Get_L2 (matrix_coefficients,                            "Matrix index");
    else
        Get_B2 (matrix_coefficients,                            "Matrix index");
    Param_Info1(Mpegv_matrix_coefficients((int8u)matrix_coefficients));
    if (HasFlags)
    {
        BS_Begin();
        Get_SB (full_range_flag,                                "full_range_flag");
        BS_End();
    }

    FILLING_BEGIN();
        auto& Nclc=Streams[moov_trak_tkhd_TrackID].Nclc;
        if (!Nclc) //Using only the first one met
        {
            Nclc=new stream::nclc;
            Nclc->colour_primaries=(colour_primaries>>8)?2:(int8u)colour_primaries;
            Nclc->transfer_characteristics=(transfer_characteristics>>8)?2:(int8u)transfer_characteristics;
            Nclc->matrix_coefficients=(matrix_coefficients>>8)?2:(int8u)matrix_coefficients;
            Nclc->HasFlags=HasFlags;
            Nclc->full_range_flag=HasFlags?full_range_flag:false;
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_colr_prof()
{
    //Parsing
    #if defined(MEDIAINFO_ICC_YES)
        File_Icc ICC_Parser;
        ICC_Parser.StreamKind=StreamKind_Last;
        ICC_Parser.IsAdditional=true;
        Open_Buffer_Init(&ICC_Parser);
        Open_Buffer_Continue(&ICC_Parser);
        Open_Buffer_Finalize(&ICC_Parser);
        auto& Item=Streams[moov_trak_tkhd_TrackID];
        if (!Item.Icc_IsPresent) //Using only the first one met
        {
            Item.Icc_IsPresent=true;
            Item.Icc_Gamma_IsPresent=ICC_Parser.Count_Get(StreamKind_Last) && !ICC_Parser.Retrieve_IsEmpty(StreamKind_Last, 0, "Gamma");
            Merge(ICC_Parser, StreamKind_Last, 0, StreamPos_Last);
        }
    #else
        Skip_XX(Element_Size-Element_Offset,                    "ICC profile");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_cuvv()
{
    Element_Name("CUVVConfigurationBox");

    //Parsing
    int16u cuva_version_map;
    Get_B2 (cuva_version_map,                                   "cuva_version_map");
    Skip_B2(                                                    "terminal_provide_code");
    Skip_B2(                                                    "terminal_provide_oriented_code");
    for (int i=0; i<4; i++)
        Skip_B4(                                                "reserved");

    FILLING_BEGIN();
        Fill(Stream_Video, StreamPos_Last, Video_HDR_Format, "HDR Vivid");
        for (int i=15; i>=0; i--)
            if (cuva_version_map>>i)
            {
                Fill(Stream_Video, StreamPos_Last, Video_HDR_Format_Version, i+1);
                break;
            }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_d263()
{
    Element_Name("H263SpecificBox");

    //Parsing
    int32u Vendor;
    int8u  Version, H263_Level, H263_Profile;
    Get_C4 (Vendor,                                             "Encoder vendor");
    Get_B1 (Version,                                            "Encoder version");
    Get_B1 (H263_Level,                                         "H263_Level");
    Get_B1 (H263_Profile,                                       "H263_Profile");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    Ztring ProfileLevel;
    switch (H263_Profile)
    {
        case 0x00 : ProfileLevel=__T("BaseLine"); break;
        default   : ProfileLevel.From_Number(H263_Profile);
    }
    ProfileLevel+=__T('@');
    ProfileLevel+=Ztring::ToZtring(((float32)H263_Level)/10, 1);
    Fill(Stream_Video, StreamPos_Last, Video_Format_Profile, ProfileLevel);
    Fill(Stream_Video, StreamPos_Last, Video_Encoded_Library_Name, Mpeg4_Vendor(Vendor));
    Fill(Stream_Video, StreamPos_Last, Video_Encoded_Library_Version, Version);
    Fill(Stream_Video, StreamPos_Last, Video_Encoded_Library, Retrieve(Stream_Video, StreamPos_Last, Video_Encoded_Library_Name)+__T(' ')+Ztring::ToZtring(Version));
    Ztring Encoded_Library_String=Retrieve(Stream_Video, StreamPos_Last, Video_Encoded_Library_Name)+(Version?(__T(" Revision ")+Ztring::ToZtring(Version)):Ztring());
    Fill(Stream_Video, StreamPos_Last, Video_Encoded_Library_String, Encoded_Library_String, true);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dac3()
{
    Element_Name("AC3SpecificBox");
    Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, "", Unlimited, true, true); //Remove the value (is always wrong in the stsd atom)

    //Parsing
    if (Retrieve(Stream_Audio, StreamPos_Last, Audio_CodecID)==__T("sac3"))
    {
        Element_Info1("Nero specific");
        int8u Version;
        Get_B1 (Version,                                        "Version");
        if (Version==1)
        {
            int8u bsid;
            Get_B1 (bsid,                                       "bsid");
            Skip_XX(Element_Size-Element_Offset,                "unknown");
            #ifdef MEDIAINFO_AC3_YES
                if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
                {
                    File_Ac3* Parser=new File_Ac3;
                    Open_Buffer_Init(Parser);
                    Parser->Frame_Count_Valid=2;
                    Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                    mdat_MustParse=true; //Data is in MDAT
                }
            #else
                if (bsid<=0x08)
                    Fill(Stream_Audio, StreamKind_Last, Audio_Format, "AC-3");
                if (bsid>0x0A && bsid<=0x10)
                    Fill(Stream_Audio, StreamKind_Last, Audio_Format,  "E-AC-3");
            #endif
            return;
        }
        else
        {
            Skip_XX(Element_Size,                               "Data");
            return;
        }
    }

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    #ifdef MEDIAINFO_AC3_YES
        if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            File_Ac3* Parser=new File_Ac3;
            Open_Buffer_Init(Parser);
            Parser->MustParse_dac3=true;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT

            //Parsing
            Open_Buffer_Continue(Parser);
        }
    #else
        Skip_XX(Element_Size,                                   "AC-3 Data");

        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "AC-3");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dac4()
{
    Element_Name("AC4SpecificBox");
    Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, "", Unlimited, true, true); //Remove the value (is always wrong in the stsd atom)

    //Parsing
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    #ifdef MEDIAINFO_AC4_YES
        if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            File_Ac4* Parser=new File_Ac4;
            Open_Buffer_Init(Parser);
            Parser->MustParse_dac4=true;
            Parser->MustSynchronize=false;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT

            //Parsing
            Open_Buffer_Continue(Parser);
        }
    #else
        Skip_XX(Element_Size,                                   "AC-4 Data");

        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "AC-4");
    #endif
}
//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_damr()
{
    Element_Name("AMR decode config");

    //Parsing
    int32u Vendor;
    int8u  Version;
    Get_C4 (Vendor,                                             "Encoder vendor");
    Get_B1 (Version,                                            "Encoder version");
    Skip_B2(                                                    "Packet modes");
    Skip_B1(                                                    "Number of packet mode changes");
    Skip_B1(                                                    "Samples per packet");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name, Mpeg4_Vendor(Vendor));
    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Version, Version);
    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library, Retrieve(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name)+__T(' ')+Ztring::ToZtring(Version));
    Ztring Encoded_Library_String=Retrieve(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name)+(Version?(__T(" Revision ")+Ztring::ToZtring(Version)):Ztring());
    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_String, Encoded_Library_String, true);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dec3()
{
    Element_Name("EAC3SpecificBox");
    Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, "", Unlimited, true, true); //Remove the value (is always wrong in the stsd atom)

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
    #ifdef MEDIAINFO_AC3_YES
            Skip_XX(Element_Size,                               "Data not analyzed");
    #endif
            return; //Handling only the first description
        }

    #ifdef MEDIAINFO_AC3_YES
        if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            File_Ac3* Parser=new File_Ac3;
            Open_Buffer_Init(Parser);
            Parser->MustParse_dec3=true;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT

            //Parsing
            Open_Buffer_Continue(Parser);
        }
    #else
        Skip_XX(Element_Size,                                   "E-AC-3 Data");

        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "E-AC-3");
        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "", Unlimited, true, true); //Remove the value (is always wrong in the stsd atom)
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_ddts()
{
    Element_Name("DTSSpecificBox");
    Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, "", Unlimited, true, true); //Remove the value (is always wrong in the stsd atom)

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        return; //Handling only the first description
    }

    //Comments about the new CodecIDs having this atom:
    //dtsc: DTS Core only
    //dtse: DTS Express, not having DTS Core
    //dtsh: DTS Core + DTS Lossless (MA), mixed
    //dtsl: DTS Lossless (MA), not having DTS Core

    int32u  DTSSamplingFrequency, maxBitrate, avgBitrate;
    int16u  ChannelLayout;
    int8u   CoreLayout;
    bool    CoreLFEPresent;

    //Parsing
    Get_B4 (DTSSamplingFrequency,                               "DTSSamplingFrequency");
    Get_B4 (maxBitrate,                                         "maxBitrate");
    Get_B4 (avgBitrate,                                         "avgBitrate");
    Skip_B1(                                                    "pcmSampleDepth"); // 16 or 24 bits
    BS_Begin();
        Skip_S1(2,                                              "FrameDuration");  // 0 = 512, 1 = 1024, 2 = 2048, 3 = 4096
        Skip_S1(5,                                              "StreamConstruction");
        Get_SB (    CoreLFEPresent,                             "CoreLFEPresent"); // 0 = none, 1 = LFE exists
        Get_S1 (6,  CoreLayout,                                 "CoreLayout");
        Skip_S2(14,                                             "CoreSize");
        Skip_SB(                                                "StereoDownmix"); // 0 = none, 1 = downmix present
        Skip_S1 (3,                                             "RepresentationType");
        Get_S2 (16, ChannelLayout,                              "ChannelLayout");
        Skip_SB(                                                "MultiAssetFlag"); // 0 = none, 1 = multiple asset
        Skip_SB(                                                "LBRDurationMod"); // 0 = ignore, 1 = Special LBR duration modifier
        Skip_S1(6,                                              "reserved");
    BS_End();

    FILLING_BEGIN();
        if (DTSSamplingFrequency)
            Fill(StreamKind_Last, StreamPos_Last, Audio_SamplingRate, DTSSamplingFrequency, 10, true); //This is the maximum sampling frequency
        if (avgBitrate)
            Fill(StreamKind_Last, StreamPos_Last, Audio_BitRate, avgBitrate);
        if (maxBitrate)
            Fill(StreamKind_Last, StreamPos_Last, Audio_BitRate_Maximum, maxBitrate);
        #if defined(MEDIAINFO_DTS_YES)
        if (ChannelLayout)
        {
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, DTS_HD_SpeakerActivityMask(ChannelLayout).c_str());
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions_String2, DTS_HD_SpeakerActivityMask2(ChannelLayout).c_str());
        }
        else if (CoreLayout && CoreLayout<16)
        {
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, (string(DTS_ChannelPositions[CoreLayout])+(CoreLFEPresent?", LFE":"")).c_str());
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions_String2, (string(DTS_ChannelPositions2[CoreLayout])+(CoreLFEPresent?".1":"")).c_str());
        }
        #endif //defined(MEDIAINFO_DTS_YES)
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dfLa()
{
    NAME_VERSION_FLAG("FLAC Specific Box", 0);

    //Parsing
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    #ifdef MEDIAINFO_FLAC_YES
        if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            File_Flac* Parser=new File_Flac;
            Open_Buffer_Init(Parser);
            Parser->NoFileHeader=true;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT
        }

        //Parsing
        Open_Buffer_Continue(Streams[moov_trak_tkhd_TrackID].Parsers[0]);
    #else
        Skip_XX(Element_Size,                                   "FLAC Data");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dmlp()
{
    Element_Name("MLPSpecificBox");
    Clear(Stream_Audio, StreamPos_Last, Audio_Channel_s_); //Remove the value (is always wrong in the stsd atom)

    //Parsing
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    #ifdef MEDIAINFO_AC3_YES
        if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            File_Ac3* Parser=new File_Ac3;
            Open_Buffer_Init(Parser);
            Parser->MustParse_dmlp=true;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
            mdat_MustParse=true; //Data is in MDAT

            //Parsing
            Open_Buffer_OutOfBand(Parser);
        }
    #else
        Skip_XX(Element_Size,                                   "TrueHD Data");

        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "TrueHD");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dOps()
{
    Element_Name("OpusSpecificBox");

    //Parsing
    #ifdef MEDIAINFO_OPUS_YES
    if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
    {
        File_Opus* Parser = new File_Opus;
        Open_Buffer_Init(Parser);
        Parser->FromMP4 = true;
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse = true; //Data is in MDAT

        //Parsing
        Open_Buffer_OutOfBand(Parser);
    }
    #else
        Skip_XX(Element_Size,                                   "Opus Data");

        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "Opus");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dvc1()
{
    Element_Name("VC1SpecificBox");

    // Parsing
    int32u hrd_buffer, hrd_rate, framerate=0;
    int8u profile, level, frmrtq_pp, bitrtq_pp, dquant, vtransform, overlap, syncmarker, rangered, maxbframes, quantizer, finterpflag, no_interlace, no_multiple_seq, no_multiple_entry, no_slice_code, no_bframe;
    bool cbr, loopfilter, multires, fastuvmc,  extended_mv;

    BS_Begin();
        Get_S1 (4, profile,                                     "Profile");
        Get_S1 (3, level,                                       "Level");
        Skip_SB(                                                "reserved");
    BS_End();

    switch(profile)
    {
        case 0 : // Simple Profile
        case 4 : // Main Profile
                BS_Begin();
                    Get_S1 (3, level,                           "Level");      // should be the same as above
                    Get_SB (cbr,                                "CBR");        // should be equal to 1 if CBR Mode, 0 otherwhise
                    Skip_S1(4,                                  "Reserved");   // should be set to 0
                BS_End();
                Get_B3 (hrd_buffer,                             "HRD_Buffer"); // Buffer Size of Hypothetical Reference Decoder in ms
                Get_B4 (hrd_rate,                               "HRD_Rate");   // Peak Transmisson Rate of the Hypothetical Reference Decoder in bps
                Get_B4 (framerate,                              "FrameRate");  // Rounded FPS of the track
                BS_Begin();
                    Get_S1 (4, profile,                         "Profile");    // should be the same as above
                    Get_S1 (3, frmrtq_pp,                       "Frmrtq_postproc");
                    Get_S1 (5, bitrtq_pp,                       "Bitrtq_postproc");
                    Get_SB (loopfilter,                         "Loopfilter");
                    Skip_SB(                                    "Reserved");   // should be set to 0
                    Get_SB (multires,                           "MultiRes");
                    Skip_SB(                                    "Reserved");   // should be set to 1
                    Get_SB (fastuvmc,                           "Fastuvmc");
                    Get_SB (extended_mv,                        "Extended_mv");
                    Get_S1 (2, dquant,                          "Dquant");
                    Get_S1 (1, vtransform,                      "Vtransform");
                    Skip_SB(                                    "Reserved");   // should be set to 0
                    Get_S1 (1, overlap,                         "Overlap");
                    Get_S1 (1, syncmarker,                      "Syncmarker");
                    Get_S1 (1, rangered,                        "Rangered");
                    Get_S1 (3, maxbframes,                      "MaxBFrames"); // should be equal to 0 with SP
                    Get_S1 (2, quantizer,                       "Quantizer");
                    Get_S1 (1, finterpflag,                     "Finterpflag");
                    Skip_SB(                                    "Reserved");   // should be set to 1
                BS_End();
        break;
        case 12 : // Advanced Profile
                BS_Begin();
                    Get_S1 (3, level,                           "Level");      // should be the same as above
                    Get_SB (cbr,                                "CBR");        // should be equal to 1 if CBR Mode, 0 otherwhise
                    Skip_S1(6,                                  "Reserved");   // should be set to 0
                    Get_S1 (1, no_interlace,                    "No Interlace"); // should be set to 0 for Interlaced Content
                    Get_S1 (1, no_multiple_seq,                 "No Multiple Sequence");
                    Get_S1 (1, no_multiple_entry,               "No Multiple Entry");
                    Get_S1 (1, no_slice_code,                   "No Slice Code");
                    Get_S1 (1, no_bframe,                       "No BFrame");
                    Skip_SB(                                    "Reserved");
                BS_End();
                Get_B4 (framerate,                              "FrameRate");
                Element_Begin1("Sequence HDR");
                    #if defined(MEDIAINFO_VC1_YES)
                        File_Vc1* Parser=new File_Vc1;
                        Parser->FrameIsAlwaysComplete=true;
                        Open_Buffer_Init(Parser);
                        Open_Buffer_Continue(Parser);
                        Element_Offset=Element_Size;
                        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                        mdat_MustParse=true; //Data is in MDAT*/
                    #else //defined(MEDIAINFO_VC1_YES)
                        Skip_XX(Element_Size - Element_Offset,  "VC-1 data");
                    #endif //defined(MEDIAINFO_VC1_YES)
                Element_End0();
        break;
    }

    FILLING_BEGIN();
        #if defined(MEDIAINFO_VC1_YES)
            Ztring Profile, Level;

            switch (profile)
            {
                case 0  : Profile=__T("Simple"); break;
                case 4  : Profile=__T("Main"); break;
                case 12 : Profile=__T("Advanced"); break;
                default : Profile=__T("");
            }
            Profile+=__T("@");

            if (profile == 0) // Simple Profile
            {
                switch (level)
                {
                    case 0  : Level=__T("Low"); break;
                    case 2  : Level=__T("Medium"); break;
                    default : Level=__T("");
                }
            }
            else if (profile == 4) // Main Profile
            {
                switch (level)
                {
                    case 0  : Level=__T("Low"); break;
                    case 2  : Level=__T("Medium"); break;
                    case 4  : Level=__T("High"); break;
                    default : Level=__T("");
                }
            }
            else if (profile == 12) // Advanced Profile
            {
                switch (level)
                {
                    case 0  : Level=__T("L0"); break;
                    case 1  : Level=__T("L1"); break;
                    case 2  : Level=__T("L2"); break;
                    case 3  : Level=__T("L3"); break;
                    case 4  : Level=__T("L4"); break;
                    default : Level=__T("");
                }
            }
            Profile+=Level;
            Fill(Stream_Video, StreamPos_Last, Video_Format_Profile, Profile);
            Fill(Stream_Video, StreamPos_Last, Video_Codec_Profile, Profile);
        #endif //defined(MEDIAINFO_VC1_YES)
        if (framerate && framerate!=(int32u)-1)
            Fill(StreamKind_Last, StreamPos_Last, Video_FrameRate, framerate, 3);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_dvcC()
{
    Element_Name("Dolby Vision Configuration");
    AddCodecConfigurationBoxInfo();

    //Parsing
    dvcC();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_esds()
{
    NAME_VERSION_FLAG("ES Descriptor", 0);

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        Descriptors();
        if (Streams[moov_trak_tkhd_TrackID].Parsers.size()==1 && !Retrieve_IsEmpty(StreamKind_Last, StreamPos_Last, "Encryption"))
        {
            Finish(Streams[moov_trak_tkhd_TrackID].Parsers[0]);
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_fiel()
{
    //Source: http://developer.apple.com/quicktime/icefloe/dispatch019.html#fiel
    //Source: QuickTimeFileFormat2011.pdf:
    // 1 – T is displayed earliest, T is stored first in the file.
    // 6 – B is displayed earliest, B is stored first in the file.
    // 9 – B is displayed earliest, T is stored first in the file.
    //14 – T is displayed earliest, B is stored first in the file.
    Element_Name("Field handling");

    //Parsing
    int8u  fields, detail;
    Get_B1 (fields,                                             "fields");
    Get_B1 (detail,                                             "detail");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        switch(fields)
        {
            case 0x01 : Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Progressive", Unlimited, true, true); break;
            case 0x02 : Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Interlaced", Unlimited, true, true);
                        switch(detail)
                        {
                            case  1  :  // T is displayed earliest, T is stored first in the file.
                            case  9 :   // B is displayed earliest, T is stored first in the file.
                                        Fill(Stream_Video, StreamPos_Last, Video_ScanOrder, "TFF", Unlimited, true, true);
                                        break;
                            case  6  :  // B is displayed earliest, B is stored first in the file.
                            case 14 :   // T is displayed earliest, B is stored first in the file.
                                        Fill(Stream_Video, StreamPos_Last, Video_ScanOrder, "BFF", Unlimited, true, true);
                                        break;
                            default  :  ;
                        }
                        // Priorizing https://developer.apple.com/library/mac/technotes/tn2162/_index.html#//apple_ref/doc/uid/DTS40013070-CH1-TNTAG10-THE__FIEL__IMAGEDESCRIPTION_EXTENSION__FIELD_FRAME_INFORMATION
                        /*
                        switch(detail)
                        {
                            case  9 :   // B is displayed earliest, T is stored first in the file.
                            case 14 :   // T is displayed earliest, B is stored first in the file.
                                        Streams[moov_trak_tkhd_TrackID].ScanOrder_StoredDisplayedInverted=true;
                                        break;
                            default  :  ;
                        }
                        */
                        switch (detail)
                        {
                            case  1  :  // Separated fields, TFF
                            case  6 :   // Separated fields, BFF
                                        Fill(Stream_Video, StreamPos_Last, Video_ScanType_StoreMethod_FieldsPerBlock, 2, 10, true);
                                        Fill(Stream_Video, StreamPos_Last, Video_ScanType_StoreMethod, "SeparatedFields", Unlimited, true, true);
                                        break;
                            case  9  :  // Interleaved fields, TFF
                            case 14 :   // Interleaved fields, BFF
                                        Fill(Stream_Video, StreamPos_Last, Video_ScanType_StoreMethod, "InterleavedFields", Unlimited, true, true);
                                        break;
                            default  :  ;
                        }

                        #ifdef MEDIAINFO_JPEG_YES
                            if (Streams[moov_trak_tkhd_TrackID].IsJpeg && Streams[moov_trak_tkhd_TrackID].Parsers.size()==1)
                                ((File_Jpeg*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Interlaced=true;
                        #endif //MEDIAINFO_JPEG_YES
                        break;
            default   : ;
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_gama()
{
    float32 Data;
    Get_BFP4 (16, Data,                                          "Data");

    FILLING_BEGIN();
        if (Data)
            Fill(Stream_Video, StreamPos_Last, "Gamma", Data);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_glbl()
{
    Element_Name("Global");
    AddCodecConfigurationBoxInfo();

    if (Retrieve(Stream_Video, StreamPos_Last, Video_MuxingMode)==__T("MXF"))
    {
        Clear(Stream_Video, StreamPos_Last, Video_MuxingMode);
        #if defined(MEDIAINFO_MPEGV_YES)
            File_Mpegv* Parser=new File_Mpegv;
            Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);

            //Re-init
            int64u Elemen_Code_Save=Element_Code;
            Element_Code=moov_trak_tkhd_TrackID; //Element_Code is use for stream identifier
            Open_Buffer_Init(Parser);
            Element_Code=Elemen_Code_Save;
            mdat_MustParse=true; //Data is in MDAT

            Open_Buffer_Continue(Parser);
        #endif //defined(MEDIAINFO_MPEGV_YES)

        //TODO: demux is not done in this case (2 possibilities: MXF wrapped and it is useless, not MXF wrapped and we may need it but up to now we saw only data in this atom redundant with the raw stream data)
        return;
    }

    //Demux
    #if MEDIAINFO_DEMUX
        Demux_Level=2; //Container
        Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_MainStream);
    #endif //MEDIAINFO_DEMUX

    //Parsing
    for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++)
    {
        auto& Sub = Streams[moov_trak_tkhd_TrackID].Parsers[Pos];
        Open_Buffer_OutOfBand(Sub);
        if (Sub->Status[IsFinished])
        {
            Streams[moov_trak_tkhd_TrackID].Parsers_Erase(Pos);
            Pos--;
        }
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_hvcC()
{
    Element_Name("HEVCDecoderConfigurationRecord");
    AddCodecConfigurationBoxInfo();
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data not analyzed");
        return; //Handling only the first description
    }
    if (Element_Size<23)
    {
        Skip_XX(Element_Size,                                   "Data");
        return; //Too small for a configuration record, the parser of the sample entry finds the framing of the samples
    }

    //Parsing
    #ifdef MEDIAINFO_HEVC_YES
        for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++) //Removing any previous parser (in case of multiple streams in one track, or dummy parser for demux)
            delete Streams[moov_trak_tkhd_TrackID].Parsers[Pos];
        Streams[moov_trak_tkhd_TrackID].Parsers_Clear();

        File_Hevc* Parser=new File_Hevc;
        Parser->FrameIsAlwaysComplete=true;
        #if MEDIAINFO_DEMUX
            Element_Code=moov_trak_tkhd_TrackID;
            if (Config->Demux_Hevc_Transcode_Iso14496_15_to_AnnexB_Get())
            {
                Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                Parser->Demux_Level=2; //Container
                Parser->Demux_UnpacketizeContainer=true;
            }
        #endif //MEDIAINFO_DEMUX
        Open_Buffer_Init(Parser);
        Parser->MustParse_VPS_SPS_PPS=true;
        Parser->MustSynchronize=false;
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        Streams[moov_trak_tkhd_TrackID].IsHevc=true;
        mdat_MustParse=true; //Data is in MDAT

        //Demux
        #if MEDIAINFO_DEMUX
            if (!Config->Demux_Hevc_Transcode_Iso14496_15_to_AnnexB_Get())
                switch (Config->Demux_InitData_Get())
                {
                    case 0 :    //In demux event
                                Demux_Level=2; //Container
                                Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_Header);
                                break;
                    case 1 :    //In field
                                {
                                std::string Data_Raw((const char*)(Buffer+Buffer_Offset), (size_t)Element_Size);
                                std::string Data_Base64(Base64::encode(Data_Raw));
                                Fill(Stream_Video, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                                Fill_SetOptions(Stream_Video, StreamPos_Last, "Demux_InitBytes", "N NT");
                                }
                                break;
                    default :   ;
                }
        #endif //MEDIAINFO_DEMUX

        //Parsing
        Open_Buffer_Continue(Parser);

        Parser->SizedBlocks=true;  //Now this is SizeBlocks
    #else
        Skip_XX(Element_Size,                                   "HEVC Data");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_iacb()
{
    Element_Name("IAConfigurationBox");
    AddCodecConfigurationBoxInfo();

    //Parsing
    #ifdef MEDIAINFO_IAMF_YES
    if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
    {
        File_Iamf* Parser = new File_Iamf;
        Open_Buffer_Init(Parser);
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);

        //Parsing
        Open_Buffer_OutOfBand(Parser);
        mdat_MustParse = true; //Data is in MDAT
    }
    #else
        Skip_XX(Element_Size,                                   "IAMF Data");

        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "IAMF");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_lhvC()
{
    Element_Name("LHEVCDecoderConfigurationRecord");
    AddCodecConfigurationBoxInfo();
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data not analyzed");
        return; //Handling only the first description
    }

    //Parsing
    #ifdef MEDIAINFO_HEVC_YES
        auto& Stream_Temp=Streams[moov_trak_tkhd_TrackID];
        if (!Stream_Temp.IsHevc)
        {
            if (!Stream_Temp.Parsers.empty())
            {
                Skip_XX(Element_Size,                           "Data not analyzed");
                return; //The parser of the track is for another format
            }
            Stream_Temp.Parsers.push_back(new File_Hevc); //No HEVC parser from the sample entry or hvcC, e.g. lhv1 or lhe1 sample entry
            Stream_Temp.IsHevc=true;
        }
        File_Hevc* Parser=(File_Hevc*)Stream_Temp.Parsers[0];
        Parser->FrameIsAlwaysComplete=true;
        #if MEDIAINFO_DEMUX
            Element_Code=moov_trak_tkhd_TrackID;
            if (Config->Demux_Hevc_Transcode_Iso14496_15_to_AnnexB_Get())
            {
                Streams[moov_trak_tkhd_TrackID].Demux_Level=4; //Intermediate
                Parser->Demux_Level=2; //Container
                Parser->Demux_UnpacketizeContainer=true;
            }
        #endif //MEDIAINFO_DEMUX
        Open_Buffer_Init(Parser);
        Parser->MustParse_VPS_SPS_PPS=true;
        Parser->MustParse_VPS_SPS_PPS_FromLhvc=true;
        Parser->MustSynchronize=false;
        //Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse=true; //Data is in MDAT

        //Demux
        #if MEDIAINFO_DEMUX
            if (!Config->Demux_Hevc_Transcode_Iso14496_15_to_AnnexB_Get())
                switch (Config->Demux_InitData_Get())
                {
                    case 0 :    //In demux event
                                Demux_Level=2; //Container
                                Demux(Buffer+Buffer_Offset, (size_t)Element_Size, ContentType_Header);
                                break;
                    case 1 :    //In field
                                {
                                std::string Data_Raw((const char*)(Buffer+Buffer_Offset), (size_t)Element_Size);
                                std::string Data_Base64(Base64::encode(Data_Raw));
                                Fill(Stream_Video, StreamPos_Last, "Demux_InitBytes", Data_Base64);
                                Fill_SetOptions(Stream_Video, StreamPos_Last, "Demux_InitBytes", "N NT");
                                }
                                break;
                    default :   ;
                }
        #endif //MEDIAINFO_DEMUX

        //Parsing
        Open_Buffer_Continue(Parser);

        Parser->SizedBlocks=true;  //Now this is SizeBlocks
    #else
        Skip_XX(Element_Size,                                   "HEVC Data");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_hvcE()
{
    Element_Name("Dolby Vision EL HEVC");
    AddCodecConfigurationBoxInfo();

    //Parsing
    Skip_XX(Element_Size,                                       "HEVCDecoderConfigurationRecord"); //enhancement-layer configuration information required to initialize the Dolby Vision decoder for the enhancement - layer substream
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_idfm()
{
    Element_Name("Description");

    Info_C4(Description,                                        "Description"); Param_Info1(Mpeg4_Description(Description));
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv()
{
    Element_Name("Mastering Display Color Volume");

    Ztring MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance;

    Get_MasteringDisplayColorVolume(MasteringDisplay_ColorPrimaries, MasteringDisplay_Luminance);

    FILLING_BEGIN();
        Fill(StreamKind_Last, StreamPos_Last, "HDR_Format", "SMPTE ST 2086");
        Fill(StreamKind_Last, StreamPos_Last, "HDR_Format_Compatibility", "HDR10");
        Fill(StreamKind_Last, StreamPos_Last, "MasteringDisplay_ColorPrimaries", MasteringDisplay_ColorPrimaries);
        Fill(StreamKind_Last, StreamPos_Last, "MasteringDisplay_Luminance", MasteringDisplay_Luminance);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_mhaC()
{
    Element_Name("MHAConfigurationBox");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1 || StreamKind_Last!=Stream_Audio)
    {
        Skip_XX(Element_Size,                                   "Data not analyzed");
        return; //Handling only the first description, of an audio track
    }

    AddCodecConfigurationBoxInfo();
    #ifdef MEDIAINFO_MPEGH3DA_YES
        if (!Streams[moov_trak_tkhd_TrackID].Parsers.empty())
        {
            for (size_t i=0; i<Streams[moov_trak_tkhd_TrackID].Parsers.size(); i++)
                delete Streams[moov_trak_tkhd_TrackID].Parsers[i];
            Streams[moov_trak_tkhd_TrackID].Parsers_Clear();
        }

        File_Mpegh3da* Parser=new File_Mpegh3da;
        Open_Buffer_Init(Parser);
        Parser->MustParse_mhaC=true;
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse=true; //Data is in MDAT

        //Parsing
        Open_Buffer_Continue(Parser);
    #else
        Skip_XX(Element_Size,                                   "MPEG-H 3D Audio Data");

        Fill(Stream_Audio, StreamKind_Last, Audio_Format, "MPEG-H 3D Audio");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_pasp()
{
    Element_Name("Pixel Aspect Ratio");

    //Parsing
    int32u hSpacing, vSpacing;
    Get_B4 (hSpacing,                                           "hSpacing");
    Get_B4 (vSpacing,                                           "vSpacing");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        if (vSpacing)
        {
            float32 PixelAspectRatio=(float32)hSpacing/vSpacing;
            Clear(Stream_Video, StreamPos_Last, Video_DisplayAspectRatio);
            Fill(Stream_Video, StreamPos_Last, Video_PixelAspectRatio, PixelAspectRatio, 3, true);
            const auto Width=Retrieve_Value(Stream_Video, StreamPos_Last, Video_Width).To_float32();
            const auto Height=Retrieve_Value(Stream_Video, StreamPos_Last, Video_Height).To_float32();
            if (Width && Height && Retrieve_Value(Stream_Video, StreamPos_Last, Video_PixelAspectRatio).To_float32())
                Fill(Stream_Video, StreamPos_Last, Video_DisplayAspectRatio, Width*PixelAspectRatio/Height, 3, true); //More precise than from the rounded PAR
            Streams[moov_trak_tkhd_TrackID].CleanAperture_PixelAspectRatio=PixelAspectRatio; //This is the PAR of the clean aperture
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
// ISO ISO/IEC 23003-5:2020
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_pcmC()
{
    NAME_VERSION_FLAG("PCM decode", 0);

    //Parsing
    int8u format_flags, bit_depth;
    Get_B1 (format_flags,                                       "format_flags");
    Get_B1 (bit_depth,                                          "sample_size");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        #if defined(MEDIAINFO_PCM_YES)
            if (Streams[moov_trak_tkhd_TrackID].IsPcm)
            {
                char EndiannessC=(format_flags&1)?'L':'B';
                const std::vector<File__Analyze*>& Parsers=Streams[moov_trak_tkhd_TrackID].Parsers;
                for (size_t i=0; i< Parsers.size(); i++)
                {
                    ((File_Pcm_Base*)Parsers[i])->Endianness=EndiannessC;
                    ((File_Pcm_Base*)Parsers[i])->BitDepth=bit_depth;
                    Fill(Stream_Audio, StreamPos_Last, Audio_BitDepth, bit_depth, 10, true);
                }
            }
        #endif //defined(MEDIAINFO_PCM_YES)
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_pixi()
{
    NAME_VERSION_FLAG("Pixel Information", 0);

    //Parsing
    auto BitDepth=PixelInformation(Flags);

    FILLING_BEGIN();
        if (BitDepth && moov_trak_mdia_minf_stbl_stsd_Pos<=1) //Handling only the first description
        {
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_BitDepth), BitDepth);
            Streams[moov_trak_tkhd_TrackID].pixi_BitDepth=BitDepth;
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_SA3D()
{
    Element_Name("Spatial Audio Metadata");

    //Parsing
    int32u num_channels;
    int8u version, ambisonic_type;
    Get_B1 (version,                                            "version");
    if (version)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    }
    Get_B1 (ambisonic_type,                                     "ambisonic_type");
    Skip_B4(                                                    "ambisonic_order");
    Skip_B1(                                                    "ambisonic_channel_ordering");
    Skip_B1(                                                    "ambisonic_normalization");
    Get_B4 (num_channels,                                       "num_channels");
    Loop_CheckValue(num_channels, 1, "num_channels");
    for (int32u i=0; i<num_channels; i++)
    {
        Skip_B1(                                                "channel_map");
    }

    FILLING_BEGIN();
        if (StreamKind_Last==Stream_Audio)
        {
            Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, num_channels);
            if (ambisonic_type==0x00 && num_channels==4)
            {
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, "Ambisonics (W X Y Z)");
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, "Ambisonics (W X Y Z)");
            }
            if (ambisonic_type==0x80 && num_channels==6)
            {
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, "Front: L R, Ambisonics (W X Y Z)");
                Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, "L, R, Ambisonics (W X Y Z)");
            }
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sinf()
{
    Element_Name("Protection scheme information box");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_frma()
{
    Element_Name("Original format box");

    //Parsing
    int32u Codec;
    Get_C4 (Codec,                                              "data_format");

    FILLING_BEGIN();
        CodecID_Fill(Ztring().From_CC4(Codec), StreamKind_Last, StreamPos_Last, InfoCodecID_Format_Mpeg4);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_imif()
{
    NAME_VERSION_FLAG("IPMP Information box", 0);

    //Parsing
    Descriptors();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_schi()
{
    Element_Name("scheme information box");

    //Parsing
    Skip_XX(Element_Size,                                       "scheme_specific_data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sinf_schm()
{
    NAME_VERSION_FLAG("scheme type box", 0);

    //Parsing
    Skip_C4(                                                    "scheme_type");
    Skip_B4(                                                    "scheme_version");
    if (Flags&0x000001)
        Skip_UTF8(Element_Size-Element_Offset,                  "scheme_uri");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_st3d()
{
    NAME_VERSION_FLAG("Stereoscopic 3D Video", 0);

    //Parsing
    int8u stereo_mode;
    Get_B1 (stereo_mode,                                        "stereo_mode");
    
    FILLING_BEGIN()
        if (StreamKind_Last == Stream_Video) {
            if (stereo_mode) {
                Fill(Stream_Video, StreamPos_Last, Video_MultiView_Count, 2);
            }
            Fill(Stream_Video, StreamPos_Last, Video_MultiView_Layout, File_Mpeg4_st3d_Layout(stereo_mode));
        }
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d()
{
    Element_Name("Spherical Video");

    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, "Spatial", "Yes");
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Format", "Spherical Video 2");
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_svhd()
{
    NAME_VERSION_FLAG("Spherical Video Header", 0);

    //Parsing
    Skip_String(Element_Size - Element_Offset,                  "metadata_source");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj()
{
    Element_Name("Projection");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_prhd()
{
    NAME_VERSION_FLAG("Projection Header", 0);

    //Parsing
    float32 pose_yaw_degrees, pose_pitch_degrees, pose_roll_degrees;
    Get_BFP4(16, pose_yaw_degrees,                              "pose_yaw_degrees");
    Get_BFP4(16, pose_pitch_degrees,                            "pose_pitch_degrees");
    Get_BFP4(16, pose_roll_degrees,                             "pose_roll_degrees");

    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, "Spatial PoseYaw", pose_yaw_degrees);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial PosePitch", pose_pitch_degrees);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial PoseRoll", pose_roll_degrees);
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_cbmp()
{
    NAME_VERSION_FLAG("Cubemap Projection", 0);

    //Parsing
    int32u layout, padding;
    Get_B4 (layout,                                             "layout");
    Get_B4 (padding,                                            "padding");

    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, "Spatial", "Yes", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial ProjectionType", File_Mpeg4_sv3d_ProjectionType(2));
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Cubemap", "Yes", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Cubemap Layout", layout);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Cubemap Padding", padding);
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_equi()
{
    NAME_VERSION_FLAG("Equirectangular Projection", 0);

    //Parsing
    float32 projection_bounds_top, projection_bounds_bottom, projection_bounds_left, projection_bounds_right;
    Get_BFP4(0, projection_bounds_top,                          "projection_bounds_top");
    Get_BFP4(0, projection_bounds_bottom,                       "projection_bounds_bottom");
    Get_BFP4(0, projection_bounds_left,                         "projection_bounds_left");
    Get_BFP4(0, projection_bounds_right,                        "projection_bounds_right");

    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, "Spatial", "Yes", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial ProjectionType", File_Mpeg4_sv3d_ProjectionType(1));
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Equirectangular", "Yes", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Equirectangular bounds_top", projection_bounds_top);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Equirectangular bounds_bottom", projection_bounds_bottom);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Equirectangular bounds_left", projection_bounds_left);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Equirectangular bounds_right", projection_bounds_right);
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_mshp()
{
    NAME_VERSION_FLAG("Mesh Projection", 0);

    //Parsing
    int32u encoding_four_cc;
    Skip_B4(                                                    "crc");
    Get_C4 (encoding_four_cc,                                   "encoding_four_cc");
    
    FILLING_BEGIN()
        Fill(StreamKind_Last, StreamPos_Last, "Spatial", "Yes", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial ProjectionType", File_Mpeg4_sv3d_ProjectionType(3));
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh", "Yes", Unlimited, true, true);
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Encoding", Ztring().From_CC4(encoding_four_cc));
        switch (encoding_four_cc) {
        case 0x72617720: // "raw "
            break;
        case 0x64666C38: { // "dfl8"
            z_stream strm{};
            strm.next_in = (Bytef*)Buffer + Buffer_Offset + (size_t)Element_Offset;
            strm.avail_in = (uInt)(Element_Size - Element_Offset);

            if (inflateInit2(&strm, -15) == Z_OK) { // windowBits = -15 means raw deflate (no zlib/gzip header)
                size_t Data_Size = 0x10000;
                std::unique_ptr<Bytef[]> Data(new Bytef[Data_Size]);
                size_t Processed = 0;
                for (;;) {
                    strm.next_out = Data.get() + Processed;
                    strm.avail_out = (uInt)(Data_Size - Processed);
                    auto Result = inflate(&strm, Z_NO_FLUSH);
                    Processed = strm.next_out - Data.get();
                    if (Result == Z_STREAM_END) {
                        break;
                    }
                    if (Result != Z_OK || Data_Size >= 0x10000000) {
                        Data.reset();
                        break;
                    }
                    Data_Size *= 2;
                    std::unique_ptr<Bytef[]> New_Data(new Bytef[Data_Size]);
                    memcpy(New_Data.get(), Data.get(), Processed);
                    Data = std::move(New_Data);
                }
                inflateEnd(&strm);
                if (Data) {
                    Skip_XX(Element_Size - Element_Offset,      "Will be parsed");
                    File_Mpeg4 MI;
                    Open_Buffer_Init(&MI, Processed);
                    MI.Accept();
                    MI.Stream_Prepare(StreamKind_Last);
                    for (size_t i = 0; i < Element_Level; ++i) {
                        MI.Element_Begin0();
                        MI.Element[i].Code = Element[i].Code;
                    }
                    MI.Element[Element_Level].Code = Element[Element_Level].Code;
                    MI.Element[Element_Level].Next = (int64u)-1;
                    Open_Buffer_Continue(&MI, Data.get(), Processed);
                    Open_Buffer_Finalize(&MI);
                    Merge(MI, StreamKind_Last, 0, StreamPos_Last, false);
                }
            }
            break;
        }
        default:
            Skip_XX(Element_Size - Element_Offset,              "(Unsupported)");
        }
    FILLING_END()
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_sv3d_proj_mshp_mesh()
{
    Element_Name("Mesh");

    //Parsing
    int32u coordinate_count, vertex_count, vertex_list_count;
    Get_B4 (coordinate_count,                                   "coordinate_count");
    coordinate_count &= 0x7FFFFFFF;
    if (coordinate_count > Element_Size) {
        return;
    }
    Element_Begin1("coordinates");
    std::unique_ptr<float32[]> coordinates(new float32[coordinate_count]);
    auto coordinates_Cur = coordinates.get();
    for (int32u i = 0; i < coordinate_count; ++i) {
        Get_BF4(*coordinates_Cur++,                             "coordinate");
    }
    Element_End0();
    Get_B4 (vertex_count,                                       "vertex_count");
    vertex_count &= 0x7FFFFFFF;
    if (vertex_count > Element_Size) {
        return;
    }
    auto ccsb = (int8u)std::ceil(std::log2(coordinate_count * 2));
    Element_Begin1("index_deltas");
    BS_Begin();
    #if MEDIAINFO_ADVANCED
    string Vertices_String;
    int32u indexes[6]{};
    const auto Vertex_Data = true; // MediaInfoLib::Config.Flags1_Get(Flags_Enable_Mesh_Vertex_Data);
    constexpr static const char* const Vertices_String_Digits = " {:#.6g} "; // the digit here must be same as the one below (last digit of the formula)
    vector<size_t> Vertices_String_OffsetPerItem;
    Vertices_String_OffsetPerItem.resize(vertex_count);
    #endif //MEDIAINFO_ADVANCED
    for (int32u i = 0; i < vertex_count; ++i) {
        Element_Begin1("index_delta");
        auto index_delta = [&](size_t i, const char* Name) {
            #if !MEDIAINFO_TRACE
            (void)Name;
            #endif //MEDIAINFO_TRACE
            #if MEDIAINFO_ADVANCED
            int32u index_delta_zigzag;
            Get_S4 (ccsb, index_delta_zigzag,                   Name);
            auto& Index = indexes[i];
            if (!Vertex_Data || Index == (int32u)-1) {
                return;
            }
            int32s index_delta = index_delta_zigzag & 1 ? (-int32s((index_delta_zigzag + 1) >> 1)) : (index_delta_zigzag >> 1);
            if (index_delta >= (int32s)(coordinate_count - Index) || -index_delta > (int32s)Index) {
                Index = (int32u)-1;
                return;
            }
            Index += index_delta;
            auto coordinate = coordinates.get()[Index];
            Vertices_String += static_cast<char>('u' + i);
            Vertices_String += fmt::format(Vertices_String_Digits, coordinate);
            #else //MEDIAINFO_ADVANCED
            (void)i;
            Skip_S4(ccsb,                                       Name);
            #endif //MEDIAINFO_ADVANCED
        };
        index_delta(3,                                          "x_index_delta");
        index_delta(4,                                          "y_index_delta");
        index_delta(5,                                          "z_index_delta");
        index_delta(0,                                          "u_index_delta");
        index_delta(1,                                          "v_index_delta");
        #if MEDIAINFO_ADVANCED
        Vertices_String_OffsetPerItem[i] = Vertices_String.size();
        #endif //MEDIAINFO_ADVANCED
        Element_End0();
    }
    Fill(StreamKind_Last, StreamPos_Last, "Spatial", "Yes", Unlimited, true, true);
    Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh", "Yes", Unlimited, true, true);
    Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Vertex_Count", vertex_count);
    #if MEDIAINFO_ADVANCED
    if (!Vertices_String.empty()) {
        Vertices_String.pop_back();
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Vertex_Values", Vertices_String);
        Vertices_String += ' ';
    }
    #endif //MEDIAINFO_ADVANCED
    Element_End0();
    Skip_S1(Data_BS_Remain() % 8,                               "padding");
    BS_End();
    Get_B4 (vertex_list_count,                                  "vertex_list_count");
    vertex_list_count &= 0x7FFFFFFF;
    if (vertex_list_count > Element_Size) {
        return;
    }
    auto vcsb = (int8u)std::ceil(std::log2(vertex_count * 2));
    Element_Begin1("vertex_list");
    Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Vertex_List_Count", vertex_list_count);
    for (int32u i = 0; i < vertex_list_count; ++i) {
        Element_Begin1("vertex");
        int32u index_count;
        int8u index_type;
        Skip_B1(                                                "texture_id");
        Get_B1 (index_type,                                     "index_type"); Param_Info1(File_Mpeg4_sv3d_Mesh_index_type(index_type));
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Vertex_List_IndexType", File_Mpeg4_sv3d_Mesh_index_type(index_type));
        Get_B4 (index_count,                                    "index_count");
        Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Vertex_List_IndexCount", index_count);
        index_count &= 0x7FFFFFFF;
        if (index_count > Element_Size) {
            Element_End0();
            Element_End0();
            return;
        }
        Element_Begin1("indexes");
        BS_Begin();
        #if MEDIAINFO_ADVANCED
        string Vertices_Indices_String;
        string Vertices_List_String;
        int32u Index{};
        #endif //MEDIAINFO_ADVANCED
        for (int32u i = 0; i < index_count; ++i) {
            auto index_delta = [&](const char* Name) {
                #if !MEDIAINFO_TRACE
                (void)Name;
                #endif //MEDIAINFO_TRACE
                #if MEDIAINFO_ADVANCED
                int32u index_delta_zigzag;
                Get_S4 (vcsb, index_delta_zigzag,               Name);
                if (!Vertex_Data || Index == (int32u)-1) {
                    return;
                }
                int32s index_delta = index_delta_zigzag & 1 ? (-int32s((index_delta_zigzag + 1) >> 1)) : (index_delta_zigzag >> 1);
                if (index_delta >= (int32s)(vertex_count - Index) || -index_delta > (int32s)Index) {
                    Index = (int32u)-1;
                    return;
                }
                Index += index_delta;
                Vertices_Indices_String += fmt::format("{} ", Index);
                const auto Offset = Index ? Vertices_String_OffsetPerItem[Index - 1] : 0;
                const auto Size = Vertices_String_OffsetPerItem[Index] - Offset;
                Vertices_List_String += Vertices_String.substr(Offset, Size);
                #else //MEDIAINFO_ADVANCED
                Skip_S4(vcsb,                                   Name);
                #endif //MEDIAINFO_ADVANCED
            };
            index_delta(                                        "index_as_delta");
        }
        #if MEDIAINFO_ADVANCED
        if (!Vertices_List_String.empty()) {
            Vertices_Indices_String.pop_back();
            Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Vertex_List_Indices", Vertices_Indices_String);
            Vertices_List_String.pop_back();
            Fill(StreamKind_Last, StreamPos_Last, "Spatial Mesh Vertex_List_Values", Vertices_List_String);
        }
        #endif //MEDIAINFO_ADVANCED
        Element_End0();
        Skip_S1(Data_BS_Remain() % 8,                           "padding");
        BS_End();
        Element_End0();
    }
    Element_End0();
}

//---------------------------------------------------------------------------
// ETSI TS 103 491 V1.2.1 (2019-05) B.2.2.3 DTSUHDSpecificBox
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_udts()
{
    Element_Name("DTSUHDSpecificBox");
    Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, "", Unlimited, true, true); //Remove the value (is always wrong in the stsd atom)

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        return; //Handling only the first description
    }

    //Parsing
    int32u ChannelMask;
    int8u DecoderProfileCode, FrameDurationCode, MaxPayloadCode, NumPresentationsCode;
    int8u BaseSamplingFrequencyCode, SampleRateMod, RepresentationType, StreamIndex;
    bool ExpansionBoxPresent;
    size_t IDTagPresent_TotalPresent = 0;
    vector<bool> IDTagPresents;
    BS_Begin();
    Get_S1 ( 6, DecoderProfileCode,                             "DecoderProfileCode"); Param_Info1(DecoderProfileCode + 2);
    Get_S1 ( 2, FrameDurationCode,                              "FrameDurationCode"); Param_Info2(512 << FrameDurationCode, " samples");
    Get_S1 ( 3, MaxPayloadCode,                                 "MaxPayloadCode"); Param_Info2(2048 << MaxPayloadCode, " bytes");
    Get_S1 ( 5, NumPresentationsCode,                           "NumPresentationsCode"); Param_Info1(NumPresentationsCode + 1);
    Get_S4 (32, ChannelMask,                                    "ChannelMask");
    Get_S1 ( 1, BaseSamplingFrequencyCode,                      "BaseSamplingFrequencyCode");
        #if defined(MEDIAINFO_DTSUHD_YES)
        Param_Info2(FrequencyCodeTable[BaseSamplingFrequencyCode], " Hz");
        #endif
    Get_S1 ( 2, SampleRateMod,                                  "SampleRateMod"); Param_Info1(1 << SampleRateMod);
        #if defined(MEDIAINFO_DTSUHD_YES)
        Param_Info2(FrequencyCodeTable[BaseSamplingFrequencyCode] << SampleRateMod, " Hz");
        #endif
    Get_S1 ( 3, RepresentationType,                             "RepresentationType");
        #if defined(MEDIAINFO_DTSUHD_YES)
        Param_Info1(RepresentationTypeTable[RepresentationType]);
        #endif
    Get_S1 ( 3, StreamIndex,                                    "StreamIndex");
    Get_SB (    ExpansionBoxPresent,                            "ExpansionBoxPresent");
    Element_Begin1("IDTagPresent[NumPresentations]");
        Loop_CheckValue_BS(NumPresentationsCode, 1, "NumPresentationsCode");
        for (size_t i = 0; i <= NumPresentationsCode; i++)
        {
            bool IDTagPresent;
            Get_SB(IDTagPresent,                                "IDTagPresent");
            IDTagPresents.push_back(IDTagPresent);
            IDTagPresent_TotalPresent += IDTagPresent;
        }
    Element_End0();
    auto ByteAlign = (int8u)(Data_BS_Remain() & 7);
    if (ByteAlign)
        Skip_S1(ByteAlign,                                      "ByteAlign");
    BS_End();
    if (IDTagPresent_TotalPresent)
    {
        Element_Begin1("PresentationIDTags");
        for (size_t i = 0; i <= NumPresentationsCode; i++)
            if (IDTagPresents[i])
                Skip_B2(                                        "PresentationIDTag");
        Element_End0();
    }
    if (ExpansionBoxPresent)
        Element_ThisIsAList(); // this box can have embedded boxes from there
    else if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Size,                      "Unknown");

    int16u FrameDuration = 512 << FrameDurationCode;
    #if defined(MEDIAINFO_DTSUHD_YES)
    int32u MaxPayload = 2048 << MaxPayloadCode;
    DTSUHD_ChannelMaskInfo ChannelMaskInfo = DTSUHD_DecodeChannelMask(ChannelMask);
    int32u SampleRate = FrequencyCodeTable[BaseSamplingFrequencyCode] << SampleRateMod;
    float32 BitRate_Max = (float32)MaxPayload * 8 * FrequencyCodeTable[BaseSamplingFrequencyCode] / FrameDuration; //FrameDuration is in periods of the base sampling frequency
    #endif

    FILLING_BEGIN();
        Fill(Stream_Audio, StreamPos_Last, Audio_Format, "DTS-UHD", Unlimited, true, true);
        Fill(Stream_Audio, StreamPos_Last, Audio_BitRate_Mode, "VBR", Unlimited, true, true);
        Fill(Stream_Audio, StreamPos_Last, Audio_Format_Profile, DecoderProfileCode + 2, 10, true);
        #if defined(MEDIAINFO_DTSUHD_YES)
        Fill(Stream_Audio, StreamPos_Last, Audio_Format_Settings, RepresentationTypeTable[RepresentationType]);
        #endif
        if (!DecoderProfileCode)
            Fill(Stream_Audio, StreamPos_Last, Audio_Format_Commercial_IfAny, "DTS:X P2");
        Fill(Stream_Audio, StreamPos_Last, Audio_FrameRate, "Not Indicated");
        #if defined(MEDIAINFO_DTSUHD_YES)
        Fill(Stream_Audio, StreamPos_Last, Audio_SamplingRate, SampleRate, 10, true); //This is the maximum sampling frequency
        #endif
        Fill(Stream_Audio, StreamPos_Last, Audio_SamplesPerFrame, FrameDuration);
        #if defined(MEDIAINFO_DTSUHD_YES)
        Fill(Stream_Audio, StreamPos_Last, Audio_BitRate_Maximum, BitRate_Max, 0, true);
        if (ChannelMask)
        {
            Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, ChannelMaskInfo.ChannelCount);
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, ChannelMaskInfo.ChannelLayoutText);
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, ChannelMaskInfo.ChannelPositionsText);
            Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions_String2, ChannelMaskInfo.ChannelPositions2Text);
        }
        #endif
        #ifdef MEDIAINFO_DTSUHD_YES
            if (Streams[moov_trak_tkhd_TrackID].Parsers.empty())
            {
                auto Parser=new File_DtsUhd;
                Open_Buffer_Init(Parser);
                Parser->Frame_Count_Valid=2;
                Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
                mdat_MustParse=true; //Data is in MDAT
            }
        #endif
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_vexu()
{
    Element_Name("VideoExtendedUsage");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes()
{
    Element_Name("VideoStereo");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes_hero()
{
    NAME_VERSION_FLAG("HeroStereoEyeDescription", 0);

    //Parsing
    int8u hero_eye_indicator;
    Get_B1 (hero_eye_indicator,                                 "hero_eye_indicator");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_eyes_stri()
{
    NAME_VERSION_FLAG("StereoViewInformation", 0);

    //Parsing
    BS_Begin();
    bool eye_views_reversed, has_additional_views, has_right_eye_view, has_left_eye_view;
    Skip_S1(4,                                                  "reserved");
    Get_SB (   eye_views_reversed,                              "eye_views_reversed");
    Get_SB (   has_additional_views,                            "has_additional_views");
    Get_SB (   has_right_eye_view,                              "has_right_eye_view");
    Get_SB (   has_left_eye_view,                               "has_left_eye_view");
    BS_End();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_vexu_must()
{
    Element_Name("RequiredBoxTypes");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "required_box_type");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_vpcC()
{
    NAME_VERSION_FLAG("VPCodecConfigurationBox", 1);
    AddCodecConfigurationBoxInfo();
    
    //Parsing
    #ifdef MEDIAINFO_VP9_YES
    if (Streams[moov_trak_tkhd_TrackID].Parsers.size() == 1)
    {
        Open_Buffer_Init(Streams[moov_trak_tkhd_TrackID].Parsers.front());

        //Parsing
        Open_Buffer_OutOfBand(Streams[moov_trak_tkhd_TrackID].Parsers.front());
        mdat_MustParse = true; //Data is in MDAT
    }
    else
    #endif
        Skip_XX(Element_Size - Element_Offset,                  "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_vvcC()
{
    NAME_VERSION_FLAG("VvcConfigurationBox", 0);
    AddCodecConfigurationBoxInfo();
    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data not analyzed");
        return; //Handling only the first description
    }
    if (Element_Size-Element_Offset<2)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return; //Too small for a configuration record, the parser of the sample entry finds the framing of the samples
    }

    //Parsing
    #ifdef MEDIAINFO_VVC_YES
        for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].Parsers.size(); Pos++) //Removing any previous parser (in case of multiple streams in one track, or dummy parser for demux)
            delete Streams[moov_trak_tkhd_TrackID].Parsers[Pos];
        Streams[moov_trak_tkhd_TrackID].Parsers_Clear();

        File_Vvc* Parser=new File_Vvc;
        Parser->FrameIsAlwaysComplete=true;
        Open_Buffer_Init(Parser);
        Parser->MustParse_VPS_SPS_PPS=true;
        Parser->MustSynchronize=false;
        Streams[moov_trak_tkhd_TrackID].Parsers.push_back(Parser);
        mdat_MustParse=true; //Data is in MDAT

        //Parsing
        Open_Buffer_Continue(Parser);

        Parser->SizedBlocks=true;  //Now this is SizeBlocks
    #else
        Skip_XX(Element_Size-Element_Offset,                    "VVC Data");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_wave()
{
    Element_Name("Wave");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_wave_acbf()
{
    Element_Name("Audio Bitrate Control Mode");

    //Parsing
    Skip_B4(                                                    "Bit Rate Control Mode");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_wave_enda()
{
    //Parsing
    int16u Endianness;
    Get_B2 (Endianness,                                          "Endianness");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    FILLING_BEGIN();
        #if defined(MEDIAINFO_PCM_YES)
            if (Streams[moov_trak_tkhd_TrackID].IsPcm)
            {
                char EndiannessC=(Endianness&0xFF)==1?'L':'B'; //Only the low byte is tested by Apple software
                const std::vector<File__Analyze*>& Parsers=Streams[moov_trak_tkhd_TrackID].Parsers;
                for (size_t i=0; i< Parsers.size(); i++)
                    ((File_Pcm_Base*)Parsers[i])->Endianness=EndiannessC;
            }
        #endif //defined(MEDIAINFO_PCM_YES)
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_wave_frma()
{
    Element_Name("Data format");

    //Parsing
    int16u Codec_Peek;
    Peek_B2(Codec_Peek);
    if (Codec_Peek==0x6D73) //"ms", Microsoft 2CC
    {
        int16u CodecMS;
        Skip_C2(                                                "Codec_MS");
        Get_B2 (CodecMS,                                        "CC2");

        if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
            return; //Handling only the first description

        FILLING_BEGIN();
            Ztring OldFormat=Retrieve(Stream_Audio, StreamPos_Last, Audio_CodecID);
            Ztring NewFormat=Ztring::ToZtring(CodecMS, 16);
            if (OldFormat!=NewFormat)
            {
                Clear(Stream_Audio, StreamPos_Last, Audio_CodecID);
                CodecID_Fill(NewFormat, Stream_Audio, StreamPos_Last, InfoCodecID_Format_Riff);
            }
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec, CodecMS, 16, true);
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec_CC, CodecMS, 16, true);
        FILLING_END();
    }
    else
    {
        int32u Codec;
        Get_C4(Codec,                                           "Codec");

        if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
            return; //Handling only the first description

        FILLING_BEGIN();
            if (Codec!=0x6D703461) //"mp4a"
            {
                Ztring OldFormat=Retrieve(Stream_Audio, StreamPos_Last, Audio_CodecID);
                Ztring NewFormat=Ztring().From_CC4(Codec);
                if (OldFormat!=NewFormat)
                {
                    Clear(Stream_Audio, StreamPos_Last, Audio_CodecID);
                    CodecID_Fill(NewFormat, Stream_Audio, StreamPos_Last, InfoCodecID_Format_Mpeg4);
                }
            }
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec, Ztring().From_CC4(Codec), true);
            Fill(Stream_Audio, StreamPos_Last, Audio_Codec_CC, Ztring().From_CC4(Codec), true);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_wave_samr()
{
    Element_Name("AMR decode config");

    //Parsing
    int32u Vendor;
    int8u  Version;
    Get_C4 (Vendor,                                             "Encoder vendor");
    Get_B1 (Version,                                            "Encoder version");
    Skip_XX(Element_Size-Element_Offset,                        "Unknown");

    if (moov_trak_mdia_minf_stbl_stsd_Pos>1)
        return; //Handling only the first description

    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name, Mpeg4_Vendor(Vendor));
    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Version, Version);
    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library, Retrieve(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name)+__T(' ')+Ztring::ToZtring(Version));
    Ztring Encoded_Library_String=Retrieve(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_Name)+(Version?(__T("Revision")+Ztring::ToZtring(Version)):Ztring());
    Fill(Stream_Audio, StreamPos_Last, Audio_Encoded_Library_String, Encoded_Library_String, true);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_wave_srcq()
{
    Element_Name("Source Quality");

    //Parsing
    Skip_B4(                                                    "Source Quality");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsd_xxxx_wave_xxxx()
{
    if ((Element_Code&0x6D730000)!=0x6D730000)
        return; //Only msxx format is known

    Element_Name("Microsoft Audio");

    //Parsing
    int32u SamplesPerSec, AvgBytesPerSec;
    int16u FormatTag, Channels, BitsPerSample;
    Get_L2 (FormatTag,                                          "FormatTag");
    Get_L2 (Channels,                                           "Channels");
    Get_L4 (SamplesPerSec,                                      "SamplesPerSec");
    Get_L4 (AvgBytesPerSec,                                     "AvgBytesPerSec");
    Skip_L2(                                                    "BlockAlign");
    Get_L2 (BitsPerSample,                                      "BitsPerSample");

    FILLING_BEGIN();
        Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, Channels!=5?Channels:6, 10, true);
        Fill(Stream_Audio, StreamPos_Last, Audio_SamplingRate, SamplesPerSec, 10, true);
        Fill(Stream_Audio, StreamPos_Last, Audio_BitRate_Nominal, AvgBytesPerSec*8, 10, true);
    FILLING_END();

    //Options
    if (Element_Offset+2>Element_Size)
        return; //No options

    //Parsing
    int16u Option_Size;
    Get_L2 (Option_Size,                                        "cbSize");

    //Filling
    if (Option_Size>0)
    {
        Skip_XX(Option_Size,                                    "Unknown");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsh()
{
    Element_Name("Shadow Sync Sample");

    //Parsing
    int32u entry_count;
    Get_B4 (entry_count,                                        "entry-count");

    Loop_CheckValue(entry_count, 8, "entry_count");
    for (int32u Pos=0; Pos<entry_count; Pos++)
    {
        Skip_B4(                                                "shadowed-sample-number");
        Skip_B4(                                                "sync-sample-number");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stss()
{
    NAME_VERSION_FLAG("Sync Sample", 0);

    #if MEDIAINFO_CONFORMANCE
        Streams[moov_trak_tkhd_TrackID].stss_IsPresent=true;
    #endif
    Streams[moov_trak_tkhd_TrackID].stss.clear();

    //Parsing
    int32u entry_count;
    Get_B4 (entry_count,                                        "entry-count");

    int32u Offset=1; //By default, begin at 1
    bool stss_PreviouslyEmpty=Streams[moov_trak_tkhd_TrackID].stss.empty();
    Loop_CheckValue(entry_count, 4, "entry-count");
    for (int32u Pos=0; Pos<entry_count; Pos++)
    {
        int32u sample_number;

        //Too much slow
        /*
        Get_B4 (sample_number,                                  "sample-number");
        */

        //Faster
        if (Element_Offset+4>Element_Size)
            break; //Problem
        sample_number=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset);
        Element_Offset+=4;

        //Coherency testing (first frame is 0 or 1)
        if (sample_number==0 && Offset)
        {
            for (size_t Pos=0; Pos<Streams[moov_trak_tkhd_TrackID].stss.size(); Pos++)
                Streams[moov_trak_tkhd_TrackID].stss[Pos]--;
            Offset=0;
        }

        Streams[moov_trak_tkhd_TrackID].stss.push_back(sample_number-Offset);
    }
    if (!stss_PreviouslyEmpty)
        std::sort(Streams[moov_trak_tkhd_TrackID].stss.begin(), Streams[moov_trak_tkhd_TrackID].stss.end());
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stsz()
{
    NAME_VERSION_FLAG("Sample Size", 0)

    Stream=Streams.find(moov_trak_tkhd_TrackID);
    if (Stream==Streams.end())
        Stream=Streams.emplace(moov_trak_tkhd_TrackID, stream()).first; //No previous box created the stream (malformed file)
    int32u Sample_Size, Sample_Count;
    int8u  FieldSize;
    if (Element_Code==Elements::moov_trak_mdia_minf_stbl_stsz)
    {
        Get_B4 (Sample_Size,                                    "Sample Size");
        FieldSize=32;
    }
    else
    {
        Skip_B3(                                                "Reserved");
        Get_B1 (FieldSize,                                      "Field size");
        Sample_Size=0;
    }
    Get_B4 (Sample_Count,                                       "Number of entries");

    bool IsTimedText=(StreamKind_Last==Stream_Text) && Retrieve(Stream_Text, StreamPos_Last, Text_Format)==__T("Timed Text");

    if (Sample_Size>0)
    {
        //Detecting wrong stream size with some PCM streams
        if (StreamKind_Last==Stream_Audio)
        {
            const Ztring &Codec=Retrieve(Stream_Audio, StreamPos_Last, Audio_CodecID);
            if (Codec==__T("raw ")
             || MediaInfoLib::Config.CodecID_Get(Stream_Audio, InfoCodecID_Format_Mpeg4, Codec).find(__T("PCM"))==0
             || MediaInfoLib::Config.Codec_Get(Codec, InfoCodec_KindofCodec).find(__T("PCM"))==0)
             {
                int64u Duration=Retrieve_Value(StreamKind_Last, StreamPos_Last, Audio_Duration);
                int64u Resolution=Retrieve_Value(StreamKind_Last, StreamPos_Last, Audio_BitDepth);
                int64u SamplingRate=Retrieve_Value(StreamKind_Last, StreamPos_Last, Audio_SamplingRate);
                int64u Channels=Retrieve_Value(StreamKind_Last, StreamPos_Last, Audio_Channel_s_);
                int64u Stream_Size_Theory=Duration*Resolution*SamplingRate*Channels/8/1000;
                int64u Stream_Size_Real=Sample_Size; Stream_Size_Real*=Sample_Count;
                for (int64u Multiplier=1; Multiplier<=32; Multiplier++)
                    if (Stream_Size_Real*Multiplier>Stream_Size_Theory*0.995 && Stream_Size_Real*Multiplier<Stream_Size_Theory*1.005)
                    {
                        Streams[moov_trak_tkhd_TrackID].stsz_Sample_Multiplier=Multiplier;
                        break;
                    }
             }
        }

        //Count events
        if (IsTimedText)
            Fill(Stream_Text, StreamPos_Last, Text_Events_Total, Sample_Size>2?Sample_Count:0);

        Stream->second.stsz_StreamSize=Sample_Size; Stream->second.stsz_StreamSize*=Sample_Count;
        if (Sample_Size==1)
            Stream->second.stsz_StreamSize*=Streams[moov_trak_tkhd_TrackID].stsz_Sample_Multiplier;
        else
            Stream->second.stsz_Sample_Multiplier=1; //Sampe_Size is correct, no need of stsz_Sample_Multiplier

        Stream->second.stsz_Sample_Size=Sample_Size;
        Stream->second.stsz_Sample_Count=Sample_Count;

        if (Sample_Count>1 && Retrieve_IsEmpty(StreamKind_Last, StreamPos_Last, "BitRate_Mode"))
            Fill(StreamKind_Last, StreamPos_Last, "BitRate_Mode", "CBR");

    }
    else
    {
        int32u TimedText_Count=0;
        int32u Size;
        /*
        if (FieldSize==4)
            BS_Begin(); //Too much slow
        */
        auto FieldSize_Count=FieldSize/8;
        auto FieldSize_Rest=FieldSize%8;
        if (FieldSize_Rest)
        {
            BS_Begin();
            Loop_CheckValue_BS(Sample_Count, FieldSize, "entry_count");
            BS_End();
        }
        else
        {
            Loop_CheckValue(Sample_Count, FieldSize_Count, "entry_count");
        }
        auto HandleAllContent = Stream->second.TimeCode || Stream->second.IsCaption || (Stream->second.Parsers.empty() && Stream->second.StreamKind == Stream_Video) || (!Stream->second.Parsers.empty() && Stream->second.MayHaveCaption);
        for (int32u Pos=0; Pos<Sample_Count; Pos++)
        {
            //Too much slow
            /*
            switch(FieldSize)
            {
                case  4 :                Get_S4 (4, Size,       "Size"); break;
                case  8 : {int8u  Size1; Get_B1 (Size1,         "Size"); Size=Size1;} break;
                case 16 : {int16u Size2; Get_B2 (Size2,         "Size"); Size=Size2;} break;
                case 32 : {int32u Size4; Get_B4 (Size4,         "Size"); Size=Size4;} break;
                default : return;
            }
            */

            //Faster
            switch(FieldSize)
            {
                case  4 : if (Pos%2)
                          {
                            Size=Buffer[Buffer_Offset+(size_t)Element_Offset]&0x0F;
                            Element_Offset++;
                          }
                          else
                            Size=Buffer[Buffer_Offset+(size_t)Element_Offset]>>4;
                          break;
                case  8 : Size=BigEndian2int8u (Buffer+Buffer_Offset+(size_t)Element_Offset); Element_Offset++; break;
                case 16 : Size=BigEndian2int16u(Buffer+Buffer_Offset+(size_t)Element_Offset); Element_Offset+=2; break;
                case 32 : Size=BigEndian2int32u(Buffer+Buffer_Offset+(size_t)Element_Offset); Element_Offset+=4; break;
                default : return;
            }

            Stream->second.stsz_StreamSize+=Size;
            Stream->second.stsz_Total.push_back(Size);
            if (Pos<FrameCount_MaxPerStream || HandleAllContent)
                Stream->second.stsz.push_back(Size);
            if (IsTimedText && Size>2)
                TimedText_Count++;
        }
        /*
        if (FieldSize==4)
            BS_End(); //Too much slow
        */
        if (IsTimedText)
            Fill(Stream_Text, StreamPos_Last, Text_Events_Total, TimedText_Count);
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_stts()
{
    NAME_VERSION_FLAG("Time to Sample", 0);

    //Parsing
    int32u NumberOfEntries;
    Get_B4(NumberOfEntries,                                     "Number of entries");

    Stream=Streams.find(moov_trak_tkhd_TrackID);
    if (Stream==Streams.end())
        Stream=Streams.emplace(moov_trak_tkhd_TrackID, stream()).first; //No previous box created the stream (malformed file)
    Stream->second.stts_Min=(int32u)-1;
    Stream->second.stts_Max=0;
    Stream->second.stts_FrameCount=0;
    #ifdef MEDIAINFO_DVDIF_ANALYZE_YES
        std::map<int32u, int64u> Duration_FrameCount; //key is duration
        int64u Duration_FrameCount_Max=0;
        int32u Duration_FrameCount_Max_Duration=0;
        if (Streams[moov_trak_tkhd_TrackID].IsDvDif && ((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts==NULL)
            ((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts=new File_DvDif::stts;
    #endif //MEDIAINFO_DVDIF_ANALYZE_YES

    #if MEDIAINFO_DEMUX
        Streams[moov_trak_tkhd_TrackID].stts_Durations.clear();
    #endif //MEDIAINFO_DEMUX

    Loop_CheckValue(NumberOfEntries, 8, "entry_count");
    for (int32u Pos=0; Pos<NumberOfEntries; Pos++)
    {
        int32u SampleCount, SampleDuration;
        Get_B4(SampleCount,                                     "Sample Count");
        Get_B4(SampleDuration,                                  "Sample Duration");

        FILLING_BEGIN();
            Streams[moov_trak_tkhd_TrackID].moov_trak_mdia_minf_stbl_stts_Common(SampleCount, SampleDuration, Pos, NumberOfEntries);
        FILLING_END();

        #ifdef MEDIAINFO_DVDIF_ANALYZE_YES
            if (Streams[moov_trak_tkhd_TrackID].IsDvDif)
            {
                File_DvDif::stts_part DV_stts_Part;
                DV_stts_Part.Pos_Begin=Stream->second.stts_FrameCount-SampleCount;
                DV_stts_Part.Pos_End=Stream->second.stts_FrameCount;
                DV_stts_Part.Duration=SampleDuration;
                ((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts->push_back(DV_stts_Part);

                Duration_FrameCount[SampleDuration]+=Stream->second.stts_FrameCount;
                if (Duration_FrameCount_Max<=Duration_FrameCount[SampleDuration])
                {
                    Duration_FrameCount_Max=Duration_FrameCount[SampleDuration];
                    Duration_FrameCount_Max_Duration=SampleDuration;
                }
            }
        #endif //MEDIAINFO_DVDIF_ANALYZE_YES
    }

    FILLING_BEGIN();
        if (StreamKind_Last==Stream_Video || StreamKind_Last==Stream_Text)
        {
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_FrameCount), Stream->second.stts_FrameCount);
            if (NumberOfEntries==1 && Stream->second.mdhd_Duration && Stream->second.mdhd_TimeScale)
            {
                auto FrameRate=(((float64)Stream->second.mdhd_Duration)/Stream->second.mdhd_TimeScale);
                if (FrameRate)
                    Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_FrameRate), Stream->second.stts_FrameCount/FrameRate);
            }

            #ifdef MEDIAINFO_DVDIF_ANALYZE_YES
                if (Streams[moov_trak_tkhd_TrackID].IsDvDif)
                {
                    //Clean up the "normal" value
                    for (size_t Pos=0; Pos<((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts->size(); Pos++)
                    {
                        if (((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts->at(Pos).Duration==Duration_FrameCount_Max_Duration)
                        {
                            ((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts->erase(((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts->begin()+Pos);
                            Pos--;
                        }
                    }

                    if (((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts->empty())
                        {delete ((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts; ((File_DvDif*)Streams[moov_trak_tkhd_TrackID].Parsers[0])->Mpeg4_stts=NULL;}
                }
            #endif //MEDIAINFO_DVDIF_ANALYZE_YES
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_subs()
{
    //In moof, the stream is set by traf
    Stream=Streams.find(moov_trak_tkhd_TrackID);
    if (Stream==Streams.end())
        Stream=Streams.emplace(moov_trak_tkhd_TrackID, stream()).first; //No previous box created the stream (malformed file)

    moov_trak_mdia_minf_stbl_subs_Common();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_mdia_minf_stbl_subs_Common()
{
    NAME_VERSION_FLAG("Sub-Sample Information", 1);

    //Parsing
    int32u entry_count;
    Get_B4(entry_count,                                         "entry_count");

    Loop_CheckValue(entry_count, 6, "entry_count");
    for (int32u i=0; i<entry_count; i++)
    {
        int32u sample_delta;
        int16u subsample_count;
        Get_B4(sample_delta,                                    "sample_delta");
        Get_B2(subsample_count,                                 "subsample_count");
        Loop_CheckValue(subsample_count, 6 + (Version < 1 ? 2 : 4), "subsample_count");
        for (int32u j=0; j<subsample_count; j++)
        {
            Element_Begin1("subsample");
            int32u subsample_size;
            if (Version)
                Get_B4 (subsample_size,                         "subsample_size");
            else
            {
                int16u subsample_size16;
                Get_B2 (subsample_size16,                       "subsample_size");
                subsample_size=subsample_size16;
            }
            Element_Info1(subsample_size);
            if (!j && sample_delta)
            {
                auto stsz_Pos=moov_trak_mdia_minf_stbl_stsz_Pos+sample_delta-1;;
                if (stsz_Pos<Stream->second.stsz.size())
                {
                    Stream->second.stsz_FirstSubSampleSize.resize(stsz_Pos);
                    Stream->second.stsz_FirstSubSampleSize.push_back(subsample_size);
                }
            }
            Skip_B1 (                                           "subsample_priority");
            Skip_B1 (                                           "discardable");
            Skip_B4 (                                           "codec_specific_parameters");
            Element_End0();
        }
    }
}

void File_Mpeg4::stream::ctts_Add(int32u SampleCount, int32s SampleOffset)
{
    if (!ctts.empty() && ctts.back().SampleOffset==SampleOffset && ctts.back().SampleCount<=((int32u)-1)-SampleCount)
        ctts.back().SampleCount+=SampleCount;
    else
        ctts.push_back({SampleCount, SampleOffset});
    ctts_SampleCount+=SampleCount;
    if (SampleOffset)
        ctts_HasOffset=true;
}

//---------------------------------------------------------------------------
void File_Mpeg4::stream::PresentationTimes(int64u File_Size, int64s& First, int64u& Duration_Min, int64u& Duration_Max, int64u& Duplicates) const
{
    //Presentation time of each sample from the decoding times and the composition offsets, in the media time scale
    First=INT64_MAX;
    Duration_Min=(int64u)-1;
    Duration_Max=0;
    Duplicates=0;
    if (stts.empty() || ctts.empty())
        return;
    int64u SampleCount_Max=std::max(stsz_Total.size(), stsz.size());
    if (!SampleCount_Max)
        SampleCount_Max=stsz_Sample_Size?std::min(stsz_Sample_Count, File_Size/stsz_Sample_Size):0; //Not more samples than the file can hold
    SampleCount_Max=std::min(SampleCount_Max, std::min(stts_FrameCount, ctts_SampleCount));
    std::vector<int64s> Times;
    Times.reserve((size_t)SampleCount_Max);
    int64s DecodingTime=(int64s)tfdt_First;
    auto Ctts=ctts.begin();
    auto Stts=stts.begin();
    int32u Ctts_Remaining=Ctts->SampleCount;
    int32u Stts_Remaining=Stts->SampleCount;
    while (Times.size()<SampleCount_Max)
    {
        while (!Ctts_Remaining && ++Ctts!=ctts.end())
            Ctts_Remaining=Ctts->SampleCount;
        while (!Stts_Remaining && ++Stts!=stts.end())
            Stts_Remaining=Stts->SampleCount;
        if (Ctts==ctts.end() || Stts==stts.end())
            break;
        Times.push_back(DecodingTime+Ctts->SampleOffset);
        DecodingTime+=(int32s)Stts->SampleDuration; //Negative if 0x80000000 or more
        Ctts_Remaining--;
        Stts_Remaining--;
    }
    if (Times.empty())
        return;

    //Earliest time and durations between consecutive presentation times
    std::sort(Times.begin(), Times.end());
    First=Times.front();
    for (size_t Pos=1; Pos<Times.size(); Pos++)
    {
        int64u Duration=(int64u)(Times[Pos]-Times[Pos-1]);
        if (!Duration)
        {
            Duplicates++; //Same presentation time as the previous sample, not a frame duration
            continue;
        }
        if (Duration_Min>Duration)
            Duration_Min=Duration;
        if (Duration_Max<Duration)
            Duration_Max=Duration;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::stream::moov_trak_mdia_minf_stbl_stts_Common(int32u SampleCount, int32u SampleDuration, int32u Pos, int32u NumberOfEntries)
{
    stts_struct Stts;
    Stts.SampleCount=SampleCount;
    Stts.SampleDuration=SampleDuration;
    stts.push_back(Stts);
    if (Pos==1 && NumberOfEntries>=2 && NumberOfEntries<=3 && stts_FrameCount==1 && Stts.SampleDuration!=stts_Max && mdhd_TimeScale)
    {
        stts_Duration_FirstFrame=stts[0].SampleDuration;
        stts_Min=Stts.SampleDuration;
        stts_Max=Stts.SampleDuration;
    }
    if (NumberOfEntries>=2 && NumberOfEntries<=3 && Pos+1==NumberOfEntries && Stts.SampleCount==1 && stts_Min==stts_Max && Stts.SampleDuration!=stts_Max && mdhd_TimeScale)
    {
        stts_Duration_LastFrame=Stts.SampleDuration;
    }
    else
    {
        if (Stts.SampleDuration<stts_Min) stts_Min=Stts.SampleDuration;
        if (Stts.SampleDuration>stts_Max) stts_Max=Stts.SampleDuration;
    }
    stts_FrameCount+=Stts.SampleCount;
    if (Stts.SampleDuration<0x80000000)
        stts_Duration+=Stts.SampleCount*Stts.SampleDuration;
    else
        stts_Duration-=Stts.SampleCount*(((int32u)-1)-Stts.SampleDuration+1); //Negative value

    #if MEDIAINFO_DEMUX
        stream::stts_duration stts_Duration_Item;
        stts_Duration_Item.Pos_Begin=stts_FrameCount-Stts.SampleCount;
        stts_Duration_Item.Pos_End=stts_FrameCount;
        stts_Duration_Item.SampleDuration=Stts.SampleDuration;
        if (stts_Durations.empty())
            stts_Duration_Item.DTS_Begin=0;
        else
        {
            stream::stts_durations::iterator Previous=stts_Durations.end(); --Previous;
            stts_Duration_Item.DTS_Begin=Previous->DTS_End;
        }
        stts_Duration_Item.DTS_End= stts_Duration_Item.DTS_Begin+Stts.SampleCount*Stts.SampleDuration;
        stts_Durations.push_back(stts_Duration_Item);
    #endif //MEDIAINFO_DEMUX
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tapt()
{
    Element_Name("Aperture Mode Dimensions");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tapt_clef()
{
    NAME_VERSION_FLAG("Clean Aperture Dimensions", 0);

    //Parsing
    Skip_BFP4(16,                                               "cleanApertureWidth");
    Skip_BFP4(16,                                               "cleanApertureHeight");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tapt_prof()
{
    NAME_VERSION_FLAG("Production Aperture Dimensions", 0);

    //Parsing
    Skip_BFP4(16,                                               "productionApertureWidth");
    Skip_BFP4(16,                                               "productionApertureHeight");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tapt_enof()
{
    NAME_VERSION_FLAG("Encoded Pixels Dimensions", 0);

    //Parsing
    Skip_BFP4(16,                                               "encodedApertureWidth");
    Skip_BFP4(16,                                               "encodedApertureHeight");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tkhd()
{
    NAME_VERSION_FLAG("Track Header", 1)

    //Parsing
    const auto IsParsedFirst=File_Offset+Buffer_Offset==moov_trak_tkhd_ParsedFirst_Offset; //Already parsed, before the other boxes of the track, and now only shown
    if (moov_trak_tkhd_TrackID!=(int32u)-1 && !IsParsedFirst)
    {
        Skip_XX(Element_Size-Element_Offset,                    "(Not parsed)");
        Element_Info1("(Duplicate, skipping)");
        return;
    }
    Ztring Date_Created, Date_Modified;
    float32 a, b, u, c, d, v, x, y, w, Width, Height;
    int64u Duration;
    int32u TrackID;
    int16u Volume, Alternate_Group;
    bool Enabled;
        Get_Flags(Flags, 0, Enabled,                            "Track Enabled");
        Skip_Flags(Flags, 1,                                    "Track in Movie");
        Skip_Flags(Flags, 2,                                    "Track in Preview");
        Skip_Flags(Flags, 3,                                    "Track in Poster");
    Get_DATE1904_DEPENDOFVERSION(Date_Created,                  "Creation time");
    Get_DATE1904_DEPENDOFVERSION(Date_Modified,                 "Modification time");
    Get_B4 (TrackID,                                            "Track ID"); Element_Info1(TrackID);
    Skip_B4(                                                    "Reserved");
    Get_B_DEPENDOFVERSION(Duration,                             "Duration"); if (moov_mvhd_TimeScale && Duration!=((Version==0)?(int32u)-1:(int64u)-1)) {Param_Info2(Duration*1000/moov_mvhd_TimeScale, " ms"); Element_Info2(Duration*1000/moov_mvhd_TimeScale, " ms");}
    Skip_B4(                                                    "Reserved");
    Skip_B4(                                                    "Reserved");
    Skip_B2(                                                    "Layer");
    Get_B2(Alternate_Group,                                     "Alternate group");
    Get_B2 (Volume,                                             "Volume"); Param_Info1(Ztring::ToZtring(((float)Volume)/256));
    Skip_B2(                                                    "Reserved");
    Element_Begin1("Matrix structure");
        Get_BFP4(16, a,                                         "a (width scale)");
        Get_BFP4(16, b,                                         "b (width rotate)");
        Get_BFP4( 2, u,                                         "u (width angle)");
        Get_BFP4(16, c,                                         "c (height rotate)");
        Get_BFP4(16, d,                                         "d (height scale)");
        Get_BFP4( 2, v,                                         "v (height angle)");
        Get_BFP4(16, x,                                         "x (position left)");
        Get_BFP4(16, y,                                         "y (position top)");
        Get_BFP4( 2, w,                                         "w (divider)");
    Element_End0();
    Get_BFP4(16, Width,                                         "Track width");
    Get_BFP4(16, Height,                                        "Track height");
    if (IsParsedFirst)
        return;
    moov_trak_tkhd_TrackID=TrackID;
    moov_trak_tkhd_Width=Width;
    moov_trak_tkhd_Height=Height;

    FILLING_BEGIN();
        //Handle tracks with same ID than a previous track
        std::map<int32u, stream>::iterator PreviousTrack=Streams.find(moov_trak_tkhd_TrackID);
        if (PreviousTrack!=Streams.end() && PreviousTrack->second.tkhd_Found)
        {
            auto TrackID_Temp=((int32u)-1)/2+1;
            for (; TrackID_Temp<(int32u)-1; TrackID_Temp++)
            {
                std::map<int32u, stream>::iterator PreviousTrack=Streams.find(TrackID_Temp);
                if (PreviousTrack==Streams.end())
                    break;
            }
            Streams[TrackID_Temp].TrackID=moov_trak_tkhd_TrackID;
            moov_trak_tkhd_TrackID=TrackID_Temp;
        }
        else
            Streams[moov_trak_tkhd_TrackID].TrackID=moov_trak_tkhd_TrackID;
        Streams[moov_trak_tkhd_TrackID].tkhd_Found=true;
        //Case of header is after main part
        std::map<int32u, stream>::iterator Temp=Streams.find((int32u)-1);
        if (Temp!=Streams.end() && moov_trak_tkhd_TrackID!=(int32u)-1)
        {
            auto New=Streams.find(moov_trak_tkhd_TrackID);
            Temp->second.TrackID=New->second.TrackID;
            Temp->second.tkhd_Found=true;
            const auto IsCurrentStream=Stream==Temp || Stream==New;
            Streams.erase(New);
            New=Streams.emplace(moov_trak_tkhd_TrackID, Temp->second).first; //A copy, the items sub-parsers have pointers to are shared with it
            Temp->second.Parsers_Clear(); //They are a copy, we don't want that the destructor deletes them
            Temp->second.MI=nullptr;
            Temp->second.TimeCode=nullptr;
            Temp->second.Nclc=nullptr;
            Streams.erase(Temp);
            if (IsCurrentStream)
                Stream=New;
        }
        Streams[moov_trak_tkhd_TrackID].IsEnabled = Enabled;
        if (Alternate_Group) Fill(StreamKind_Last, StreamPos_Last, "AlternateGroup", Alternate_Group);
        if (moov_mvhd_TimeScale && Duration!=((Version==0)?(int32u)-1:(int64u)-1))
            Fill(StreamKind_Last, StreamPos_Last, "Duration", float64_int64s(((float64)Duration)*1000/moov_mvhd_TimeScale));
        if (!Date_Created.empty())
        {
            Date_Created.FindAndReplace(__T("UTC "), Ztring());
            Date_Created+=__T(" UTC");
            Fill(StreamKind_Last, StreamPos_Last, "Encoded_Date", Date_Created);
        }
        if (!Date_Modified.empty())
        {
            Date_Modified.FindAndReplace(__T("UTC "), Ztring());
            Date_Modified+=__T(" UTC");
            Fill(StreamKind_Last, StreamPos_Last, "Tagged_Date", Date_Modified);
        }
        Fill(StreamKind_Last, StreamPos_Last, General_ID, moov_trak_tkhd_TrackID, 10, true);
        Streams[moov_trak_tkhd_TrackID].tkhd_Duration=Duration;
        if (moov_trak_tkhd_Height*d!=0)
            moov_trak_tkhd_DisplayAspectRatio=(moov_trak_tkhd_Width*a)/(moov_trak_tkhd_Height*d);
        moov_trak_tkhd_Rotation=(float32)(std::atan2(b, a)*180.0/3.141592653589793);

        #if MEDIAINFO_EVENTS
            if (StreamIDs_Size>1 && Config->File_ID_OnlyRoot_Get())
                StreamIDs_Width[StreamIDs_Size-1]=Streams.size()<=1?0:8; //If referenced file and more than 1 stream, referenced ID is discarded, else referenced ID is used
        #endif //MEDIAINFO_EVENTS
    FILLING_END();
}
void File_Mpeg4::moov_trak_txas()
{
    Element_Name("Track Exclude");

    FILLING_BEGIN();
        Streams[moov_trak_tkhd_TrackID].IsExcluded=true;
    FILLING_END();
}
//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref()
{
    Element_Name("Track Reference");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_chap()
{
    Element_Name("Chapters List");

    //Parsing
    int32u TrackID;

    while (Element_Offset<Element_Size)
    {
        Get_B4(TrackID,                                         "track-ID");

        FILLING_BEGIN();
            Streams[TrackID].IsChapter=true;
            Streams[TrackID].ChaptersFor.push_back(moov_trak_tkhd_TrackID);
            Streams[moov_trak_tkhd_TrackID].Chapters.push_back(TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_cdsc()
{
    Element_Name("Content Describes");

    //Parsing
    while (Element_Offset<Element_Size)
    {
        int32u TrackID;
        Get_B4(TrackID,                                         "track-ID");

        FILLING_BEGIN();
            Streams[TrackID].Meta.push_back(moov_trak_tkhd_TrackID);
            Streams[moov_trak_tkhd_TrackID].MetaFor.push_back(TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_clcp()
{
    Element_Name("Closed Caption Track");
    int32u TrackID;
    //Parsing
    while (Element_Offset<Element_Size)
    {
        Get_B4(TrackID,                                         "track-ID");
        FILLING_BEGIN();
            Streams[moov_trak_tkhd_TrackID].CC.push_back(TrackID);
            Streams[TrackID].CCFor.push_back(moov_trak_tkhd_TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_dpnd()
{
    Element_Name("MPEG-4 dependency");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "track-ID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_fall()
{
    Element_Name("Audio Track Reference");
    int32u TrackID;
    //Parsing
    while (Element_Offset<Element_Size)
    {
        Get_B4(TrackID,                                        "track-ID");
        FILLING_BEGIN();
            Streams[moov_trak_tkhd_TrackID].FallBackTo.push_back(TrackID);
            Streams[TrackID].FallBackFrom.push_back(moov_trak_tkhd_TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_folw()
{
    Element_Name("Default Track");
    int32u TrackID;
    //Parsing
    while (Element_Offset<Element_Size)
    {
        Get_B4(TrackID,                                        "track-ID");
        FILLING_BEGIN();
            Streams[moov_trak_tkhd_TrackID].Subtitle.push_back(TrackID);
            Streams[TrackID].SubtitleFor.push_back(moov_trak_tkhd_TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_forc()
{
    Element_Name("Forced Subtitle Track");
    int32u TrackID;
    //Parsing
    while (Element_Offset<Element_Size)
    {
        Get_B4(TrackID,                                        "track-ID");
        FILLING_BEGIN();
            Streams[moov_trak_tkhd_TrackID].Forced.push_back(TrackID);
            Streams[TrackID].ForcedFor.push_back(moov_trak_tkhd_TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_hint()
{
    Element_Name("original media");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "track-ID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_ipir()
{
    Element_Name("IPI declarations");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "track-ID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_mpod()
{
    Element_Name("included elementary stream");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "track-ID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_rndr()
{
    Element_Name("Rendering Metadata");

    //Parsing
    while (Element_Offset<Element_Size)
    {
        int32u TrackID;
        Get_B4(TrackID,                                         "track-ID");

        FILLING_BEGIN();
            Streams[TrackID].Meta.push_back(moov_trak_tkhd_TrackID);
            Streams[moov_trak_tkhd_TrackID].MetaFor.push_back(TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_scpt()
{
    Element_Name("transcript");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "track-ID");
}


//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_ssrc()
{
    Element_Name("non-primary source (used in other track)");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "track-ID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_sync()
{
    Element_Name("synchronization source");

    //Parsing
    while (Element_Offset<Element_Size)
        Skip_B4(                                                "track-ID");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_thmb()
{
    Element_Name("Thumbnail Reference");
    int32u TrackID;

    //Parsing
    while (Element_Offset<Element_Size)
    {
        Get_B4(TrackID,                                        "track-ID");
        FILLING_BEGIN();
            Streams[moov_trak_tkhd_TrackID].Infos_List["Thumbnail for"].push_back(TrackID);
            Streams[TrackID].Infos_List["Thumbnail"].push_back(moov_trak_tkhd_TrackID);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_tmcd()
{
    Element_Name("TimeCode");

    //Parsing
    int32u TrackID;
    Get_B4(TrackID,                                             "track-ID");

    FILLING_BEGIN();
        Streams[moov_trak_tkhd_TrackID].TimeCode_TrackID=TrackID;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_tref_vdep()
{
    Element_Name("Video Dependancy"); //Dolby Vision

    //Parsing
    int32u TrackID;
    Get_B4(TrackID,                                             "track-ID");

    FILLING_BEGIN();
        Streams[moov_trak_tkhd_TrackID].vdep_TrackID=TrackID;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_udta()
{
    Element_Name("User Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_udta_xxxx()
{
    moov_udta_xxxx();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_uuid()
{
    if (Name_UUID.hi == 0xFFCC8263F8554A93LL && Name_UUID.lo == 0x8814587A02521FDDLL) {
        moov_trak_uuid_SphericalVideo();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_trak_uuid_SphericalVideo()
{
    #if defined(MEDIAINFO_SPHERICALVIDEO_YES)
        File_SphericalVideo MI;
        Open_Buffer_Init(&MI);
        Open_Buffer_Continue(&MI);
        Open_Buffer_Finalize(&MI);
        Merge(MI, Stream_Video, StreamPos_Last, 0);
    #else
        Skip_XX(Element_Size,                                   "(Not parsed)");
    #endif
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta()
{
    Element_Name("User Data");

    moov_trak_tkhd_TrackID=(int32u)-1;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_AllF()
{
    Element_Name("AllF");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_chpl()
{
    Stream_Prepare(Stream_Menu);

    NAME_VERSION_FLAG("Chapters", 1);

    //Parsing
    Ztring Value;
    std::string ValueS;
    int64u Time;
    int8u Size;
    Skip_B4(                                                    "(Unknown)");
    Skip_B1(                                                    "Chapter Count");
    Fill(Stream_Menu, StreamPos_Last, Menu_Chapters_Pos_Begin, Count_Get(Stream_Menu, StreamPos_Last), 10, true);
    while (Element_Offset<Element_Size)
    {
        Get_B_DEPENDOFVERSION(Time,                             "Time");
        Get_B1 (Size,                                           "Text size");
        Get_String(Size, ValueS,                                "Value");
        Value.From_UTF8(ValueS.c_str());
        if (Value.empty())
            Value.From_ISO_8859_1(ValueS.c_str()); //Trying ISO 8859-1...

        FILLING_BEGIN();
            Ztring Start=Ztring().Duration_From_Milliseconds(Time/10000);
            Fill(Stream_Menu, StreamPos_Last, Start.To_UTF8().c_str(), Value.empty()?Start:Value);
        FILLING_END();
    }
    Fill(Stream_Menu, StreamPos_Last, Menu_Chapters_Pos_End, Count_Get(Stream_Menu, StreamPos_Last), 10, true);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_clsf()
{
    NAME_VERSION_FLAG("Classification", 0); //3GP

    //Parsing
    Ztring ClassificationInfo;
    int32u ClassificationEntity;
    int16u Language, ClassificationTable;
    Get_C4(ClassificationEntity,                                "ClassificationEntity");
    Get_C2(ClassificationTable,                                 "ClassificationTable");
    Get_B2(Language,                                            "Language");
    bool Utf8=true;
    if (Element_Offset+2<=Element_Size)
    {
        int16u Utf16;
        Peek_B2(Utf16);
        if (Utf16==0xFEFF)
            Utf8=false;
    }
    if (Utf8)
        Get_UTF8(Element_Size-Element_Offset, ClassificationInfo, "ClassificationInfo");
    else
        Get_UTF16(Element_Size-Element_Offset, ClassificationInfo, "ClassificationInfo");

    FILLING_BEGIN();
        Fill(Stream_General, 0, "Classification", Ztring().From_CC4(ClassificationTable));
        Fill(Stream_General, 0, "Classification_Reason", ClassificationInfo);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_date()
{
    Element_Name("First recording date");

    //Parsing
    string Date;
    Get_String (Element_Size-Element_Offset, Date,              "Date");

    FILLING_BEGIN();
        Fill(Stream_General, 0, General_Recorded_Date, Date);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_DcMD()
{
    Element_Name("Kodak MetaData");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_DcMD_Cmbo()
{
    Element_Name("Camera byte order");

    //Parsing
    Skip_C2(                                                    "EXIF byte order");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_DcMD_DcME()
{
    Element_Name("DcME?");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_DcMD_DcME_Keyw()
{
    Element_Name("Keywords?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_DcMD_DcME_Mtmd()
{
    Element_Name("Metadata?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_DcMD_DcME_Rate()
{
    Element_Name("Rate?");

    //Parsing
    Skip_B2(                                                    "Zero");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_FIEL()
{
    Element_Name("FIEL?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_FXTC()
{
    Element_Name("Adobe After Effects?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_hinf()
{
    Element_Name("Hint Format");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_hinv()
{
    Element_Name("Hint Version");

    //Parsing
    Skip_UTF8(Element_Size,                                     "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_hnti()
{
    Element_Name("Hint Info");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_hnti_rtp()
{
    Element_Name("Real Time");

    //Parsing
    Skip_UTF8(Element_Size,                                     "Value");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_ID32()
{
    NAME_VERSION_FLAG("ID3v2", 0); //3GP

    //Parsing
    int16u Language;
    Get_B2(Language,                                            "Language");
    Skip_XX(Element_Size-Element_Offset,                        "ID3v2data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_kywd()
{
    // Autodetect style
    bool Is3Gpp=false;
    if (Element_Size>3)
    {
        size_t Offset=2;
        int8u KeywordCnt=Buffer[Buffer_Offset+Offset];
        int8u Pos=0;
        for (; Pos<KeywordCnt; Pos++)
        {
            if (Offset==Element_Size)
                break;
            auto Size=Buffer[Buffer_Offset+Offset];
            Offset++;
            if (Element_Size-Offset<Size)
                break;
            Offset+=Size;
        }
        if (Pos==KeywordCnt)
            Is3Gpp=true;
    }

    if (!Is3Gpp)
    {
        Element_Name("Keywords"); //ISO
        Ztring KeywordInfo;
        Get_UTF8(Element_Size, KeywordInfo,                     "Data");
        Fill(Stream_General, 0, "Keywords", KeywordInfo);
        return;
    }

    NAME_VERSION_FLAG("Keywords", 0); //3GP

    //Parsing
    int16u Language;
    int8u KeywordCnt;
    Get_B2(Language,                                            "Language");
    Get_B1(KeywordCnt,                                          "KeywordCnt");
    for (int8u Pos=0; Pos<KeywordCnt; Pos++)
    {
        Ztring KeywordInfo;
        int8u  KeywordSize;
        Get_B1(KeywordSize,                                     "KeywordSize");
        bool Utf8=true;
        if (Element_Offset+2<=Element_Size)
        {
            int16u Utf16;
            Peek_B2(Utf16);
            if (Utf16==0xFEFF)
                Utf8=false;
        }
        if (Utf8)
            Get_UTF8(KeywordSize, KeywordInfo, "KeywordInfo");
        else
            Get_UTF16(KeywordSize, KeywordInfo, "KeywordInfo");

        FILLING_BEGIN();
            Fill(Stream_General, 0, "Keywords", KeywordInfo);
        FILLING_END();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_loci()
{
    NAME_VERSION_FLAG("Location Information", 0); //3GP

    // Helper functions
    // Skip variable-length null-terminated string
    auto SkipString = [this](const char* name) -> void {
        bool Utf8 = true;
        if (Element_Offset + 2 <= Element_Size)
        {
            int16u Utf16;
            Peek_B2(Utf16);
            if (Utf16 == 0xFEFF)
                Utf8 = false;
        }
        if (Utf8) {
            int8u peek = -1;
            int64u size = 0;
            while (peek != 0) {
                Peek_B1(peek);
                ++Element_Offset;
                ++size;
            }
            Element_Offset -= size;
            Skip_UTF8(size, name);
        }
        else {
            int16u peek = -1;
            int64u size = 0;
            while (peek != 0) {
                Peek_B2(peek);
                Element_Offset += 2;
                size += 2;
            }
            Element_Offset -= size;
            Skip_UTF16B(size, name);
        }
    };

    // Parsing
    // 2-bytes language code
    Skip_B2(                                                    "Language");
    // Variable-length null-terminated string for 'Location'
    SkipString(                                                 "LocationString");
    // 1-byte role where 0:shooting, 1:real, 2:fictional and 3:reserved
    Skip_B1(                                                    "Role");
    // 3x 4-byte fixed-point numbers for coordinates
    float32 lat, lon, alt;
    Get_BFP4(16, lon,                                           "Longitude");
    Get_BFP4(16, lat,                                           "Latitude");
    Get_BFP4(16, alt,                                           "Altitude");
    // Variable-length null-terminated string for 'Body'
    SkipString(                                                 "Body");
    // Variable-length null-terminated string for 'Notes'
    SkipString(                                                 "Notes");

    // Format coordinates as ISO-6709 string
    auto ISO6709 = fmt::format("{:+010.6f}{:+011.6f}{:+.3f}/", lat, lon, alt);

    // Filling
    FILLING_BEGIN();
        Fill(Stream_General, 0, "Recorded_Location", ISO6709);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_LOOP()
{
    Element_Name("LOOP");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_MCPS()
{
    Element_Name("Mechanical Copyright Protection Society?");

    //Parsing
    Ztring Encoder;
    Get_UTF8(Element_Size, Encoder,                             "Value");

    //Filling
    //Fill(Stream_General, 0, General_Encoded_Library, Encoder);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta()
{
    moov_meta();

    //Filling
    moov_meta_hdlr_Type=Elements::moov_udta_meta;
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_keys()
{
    moov_meta_keys();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_keys_mdta()
{
    moov_meta_keys_mdta();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_hdlr()
{
    moov_meta_hdlr();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_ilst()
{
    moov_meta_ilst();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_ilst_xxxx()
{
    moov_meta_ilst_xxxx();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_ilst_xxxx_data()
{
    moov_meta_ilst_xxxx_data();
}
//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_ilst_xxxx_mean()
{
    moov_meta_ilst_xxxx_mean();
}
//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_ilst_xxxx_name()
{
    moov_meta_ilst_xxxx_name();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_meta_uuid()
{
    if (Name_UUID.hi == 0x7C92A0DB249B5CA3LL && Name_UUID.lo == 0x900807802D903119LL) // AtomicParsley imdb
    {
        int32u FourCC;
        Get_B4(FourCC,                                          "4CC");
        if (FourCC == 0x696D6462) // "imdb"
        {
            int32u Type;
            Get_B4(Type,                                        "Type");
            if (Type == 1) // UTF-8 text?
            {
                if (Element_Offset+4<=Element_Size)
                {
                    Peek_B4(Type);
                    if (!Type)
                        Skip_B4(                                "Zeroes?");
                }

                Ztring Value;
                Get_UTF8(Element_Size-Element_Offset, Value,    "Value");

                Fill(Stream_General, 0, "IMDb", Value);
            }
            else
                Skip_XX(Element_Size-Element_Offset,            "Unknown");
        }
        else
            Skip_XX(Element_Size-Element_Offset,                "Unknown");
    }
    else
        Skip_XX(Element_Size-Element_Offset,                    "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_ndrm()
{
    //Parsing
    Skip_XX(Element_Size,                                       "Unknown");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_nsav()
{
    Element_Name("No Save");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_PANA()
{
    Element_Name("Panasonic");

    //Parsing
    Skip_XX(Element_Size,                                       "Data"); //TODO: parse Panasonic metadata
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_ptv()
{
    Element_Name("Print To Video");

    //Parsing
    Skip_B2(                                                    "Display size");
    Skip_B2(                                                    "Reserved");
    Skip_B2(                                                    "Reserved");
    Skip_B1(                                                    "Slide show");
    Skip_B1(                                                    "Play on open");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_rtng()
{
    NAME_VERSION_FLAG("Rating", 0); //3GP

    //Parsing
    Ztring RatingInfo;
    int32u RatingEntity, RatingCriteria;
    int16u Language;
    Get_C4(RatingEntity,                                        "RatingEntity");
    Get_C4(RatingCriteria,                                      "RatingCriteria");
    Get_B2(Language,                                            "Language");
    bool Utf8=true;
    if (Element_Offset+2<=Element_Size)
    {
        int16u Utf16;
        Peek_B2(Utf16);
        if (Utf16==0xFEFF)
            Utf8=false;
    }
    if (Utf8)
        Get_UTF8(Element_Size-Element_Offset, RatingInfo, "RatingInfo");
    else
        Get_UTF16(Element_Size-Element_Offset, RatingInfo, "RatingInfo");

    FILLING_BEGIN();
        Fill(Stream_General, 0, General_LawRating, Ztring().From_CC4(RatingCriteria));
        Fill(Stream_General, 0, General_LawRating_Reason, RatingInfo);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_Sel0()
{
    Element_Name("Sel0");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_smta()
{
    NAME_VERSION_FLAG("Samsung Metadata", 0);
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_smta_mdln()
{
    Element_Name("Model Number");

    //Parsing
    string SamsungModelNumber;
    Get_String(Element_Size, SamsungModelNumber, "Value");

    //Filling
    FILLING_BEGIN();
        Fill(Stream_General, 0, General_Encoded_Hardware_CompanyName, "Samsung");
        Fill(Stream_General, 0, General_Encoded_Hardware_Model, SamsungModelNumber);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_tags()
{
    Element_Name("Tags");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_tags_meta()
{
    Element_Name("Metadata");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_tags_tseg()
{
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_tags_tseg_tshd()
{
    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_WLOC()
{
    Element_Name("WLOC");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_thmb()
{
    NAME_VERSION_FLAG("Thumbnail", 0);

    //Parsing
    int32u Format;
    Get_C4 (Format,                                             "Format");
    Attachment("moov-udta-thmb", {}, "Thumbnail");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_XMP_()
{
    Element_Name("eXtensible Metadata Platform");

    //Parsing
    #if defined(MEDIAINFO_XMP_YES)
        const int64u TotalSize=Element_TotalSize_Get();
        if (Element_Size<TotalSize && TotalSize<=Buffer_MaximumSize/2)
        {
            Element_WaitForMoreData(); //Parsed when it is complete in the buffer, a bigger one is not parsed
            return;
        }
        if (Element_Size>=TotalSize)
        {
            File_Xmp MI;
            Open_Buffer_Init(&MI);
            Open_Buffer_Continue(&MI);
            Finish(&MI); //Not Open_Buffer_Finalize(), which would set the whole file as finishing and stop the reading
            Merge_Tags(MI, Tags_Xmp);
            return;
        }
    #endif //defined(MEDIAINFO_XMP_YES)
    Skip_XX(Element_TotalSize_Get(),                            "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_Xtra()
{
    Element_Name("Microsoft Xtra");
    // Hints: https://leo-van-stee.github.io/

    //Parsing
    Skip_XX(Element_Size,                                       "Data"); //TODO
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_yrrc()
{
    NAME_VERSION_FLAG("Recording Year", 0); //3GP

    //Parsing
    int16u RecordingYear;
    Get_B2 (RecordingYear,                                       "RecordingYear");

    FILLING_BEGIN();
        Fill(Stream_General, 0, General_Released_Date, RecordingYear);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::moov_udta_xxxx()
{
    //Getting the method
    std::string Parameter;
    method Method=Metadata_Get(Parameter, Element_Code);
    Element_Info1(Parameter.c_str());

    if (moov_trak_tkhd_TrackID!=(int32u)-1)
        switch (Method)
        {
            case Method_String:
            case Method_String2:
                                Method=Method_String3; break;
            default: ;
        }

    switch (Method)
    {
        case Method_None :
            {
                Element_Name("Unknown");
            }
            break;
        case Method_Binary :
            {
                if (Parameter=="ServiceKind")
                {
                    string name_space, value;
                    NAME_VERSION_FLAG("Text", 0);
                    Get_String(SizeUpTo0(), name_space,             "namespace");
                    if (Element_Offset<Element_Size)
                        Skip_B1(                                    "zero");
                    Get_String(SizeUpTo0(), value,                  "value");
                    if (Element_Offset<Element_Size)
                        Skip_B1(                                    "zero");

                    FILLING_BEGIN()
                        string FinalValue, FinalValue_String;
                        if (name_space=="urn:mpeg:dash:role:2011")
                        {
                                 if (value=="alternate")
                            {
                                FinalValue_String=FinalValue="Alternate";
                            }
                            else if (value=="caption")
                            {
                                FinalValue=AC3_Mode[3];
                                FinalValue_String=AC3_Mode_String[3];
                            }
                            else if (value=="commentary")
                            {
                                FinalValue=AC3_Mode[5];
                                FinalValue_String=AC3_Mode_String[5];
                            }
                            else if (value=="description")
                            {
                                FinalValue=AC3_Mode[2];
                                FinalValue_String=AC3_Mode_String[2];
                            }
                            else if (value=="dub")
                            {
                                FinalValue_String=FinalValue="Dubbed";
                            }
                            else if (value=="forced-subtitle")
                            {
                                if (Retrieve(StreamKind_Last, StreamPos_Last, "Forced")!=__T("Yes"))
                                    Fill(StreamKind_Last, StreamPos_Last, "Forced", "Yes");
                            }
                            else if (value=="subtitle")
                            {
                                 FinalValue_String=FinalValue="Translation";
                            }
                            else if (value=="supplementary")
                            {
                                FinalValue_String=FinalValue="Supplementary";
                            }
                            else
                                FinalValue_String=FinalValue=name_space+':'+value;
                        }
                        else
                            FinalValue_String=FinalValue=name_space+':'+value;
                        if (!FinalValue.empty())
                        {
                            Fill(StreamKind_Last, StreamPos_Last, "ServiceKind", FinalValue);
                            Fill(StreamKind_Last, StreamPos_Last, "ServiceKind/String", FinalValue_String);
                        }
                        FILLING_END()
                }
                else
                    Element_Name("Binary");
                Skip_XX(Element_Size-Element_Offset,            "Unknown");
                return;
            }
            break;
        case Method_String :
            {
                Element_Name("Text");

                //Parsing
                Ztring Value;
                int32u Size32=0;
                int16u Size16=0;
                bool IsText=true;
                if (Element_Size-Element_Offset<4)
                    IsText=false;
                else
                {
                    int64u MaxSize=Element_Size-(Element_Offset+4);
                    Peek_B4(Size32);
                    if (!Size32 || Size32>MaxSize)
                    {
                        Size32=0;
                        Peek_B2(Size16);
                        if (!Size16 || Size16>MaxSize)
                            IsText=false;
                    }
                }
                if (!IsText)
                {
                    Skip_XX(Element_Size,                       "Unknown");
                    return;
                }

                size_t Count=0;
                while (Element_Size-Element_Offset>4)
                {
                    std::string ValueS;
                    if (Size32)
                    {
                        Get_B4 (Size32,                         "Size");
                        Get_String(Size32, ValueS,              "Value");
                    }
                    else
                    {
                        Get_B2 (Size16,                         "Size");
                        if (!Size16)
                        {
                            Skip_XX(Element_Size-Element_Offset,"Unknown");
                            return;
                        }
                        Info_B2(Language,                       "Language"); Param_Info1(Language_Get(Language));
                        Get_String(Size16, ValueS,              "Value");
                    }
                    
                    // Store the first content
                    if (Value.empty() && !ValueS.empty())
                    {
                        // Note: we do not trust the mandatory presence of BOM as well as Language >=0x400, not always the case
                        if (ValueS.size()>1 && (BigEndian2int16u((int8u*)ValueS.c_str())==0xFEFF || !ValueS[0]))
                            Value.From_UTF16BE(ValueS.c_str(), ValueS.size()); //Trying UTF-16 BE
                        if (Value.empty())
                            Value.From_UTF8(ValueS.c_str(), ValueS.size());
                        if (Value.empty())
                            Value.From_ISO_8859_1(ValueS.c_str(), ValueS.size()); //Trying ISO 8859-1 by default...

                        // Check incoherent chars
                        while (!Value.empty() && !Value.back())
                            Value.pop_back(); // Some muxers put the trailing, or more, NULL even if specs say not to do it
                        for (size_t i=0; i< Value.size(); i++)
                            if ((unsigned char)Value[i]<0x20 && ValueS[i]!='\t' && ValueS[i]!='\r' && ValueS[i]!='\n')
                            {
                                Skip_XX(Element_Size-Element_Offset,"Unknown");
                                return;
                            }
                    }

                    // Check zero padding
                    auto Buffer_Current=Buffer+Buffer_Offset+Element_Offset;
                    auto Buffer_End=Buffer+Buffer_Offset+Element_Size;
                    if (Buffer_End-Buffer_Current>=0x100)
                        Buffer_End=Buffer_Current+0x100; // Limiting padding check
                    while (Buffer_Current<Buffer_End && !*Buffer_Current)
                        Buffer_Current++;
                    if (Buffer_Current>=Buffer_End)
                    {
                        auto SizePadding=Element_Size-Element_Offset;
                        if (SizePadding>=0x100)
                        {
                            Skip_XX(Element_Size-Element_Offset,    "Unknown");
                            return;
                        }
                        Skip_XX(SizePadding,                        "Padding");
                    }
                    Count++;
                    if (Count>0x100) // Many values, likely not really strings
                    {
                        Skip_XX(Element_Size-Element_Offset,        "Unknown");
                        return;
                    }
                }

                FILLING_BEGIN_PRECISE();
                    if (!Value.empty())
                    {
                        if (moov_trak_tkhd_TrackID==(int32u)-1)
                        {
                            if (Retrieve_IsEmpty(Stream_General, 0, Parameter.c_str()))
                                Fill(Stream_General, 0, Parameter.c_str(), Value);
                        }
                        else
                        {
                            Streams[moov_trak_tkhd_TrackID].Infos[Parameter]=Value;
                        }
                    }
                FILLING_END();
            }
            break;
        case Method_String2 :
            {
                NAME_VERSION_FLAG("Text", 0);

                //Parsing
                Ztring Value;
                int16u Language;
                while(Element_Offset<Element_Size)
                {
                    Get_B2(Language,                            "Language"); Param_Info1(Language_Get(Language));
                    bool Utf8=true;
                    if (Element_Offset+2<=Element_Size)
                    {
                        int16u Utf16;
                        Peek_B2(Utf16);
                        if (Utf16==0xFEFF)
                            Utf8=false;
                    }
                    if (Utf8)
                        Get_UTF8(Element_Size-Element_Offset, Value, "Value");
                    else
                        Get_UTF16(Element_Size-Element_Offset, Value, "Value");

                    FILLING_BEGIN();
                        if (moov_trak_tkhd_TrackID==(int32u)-1)
                        {
                            if (Retrieve_IsEmpty(Stream_General, 0, Parameter.c_str()))
                                Fill(Stream_General, 0, Parameter.c_str(), Value);
                        }
                        else
                        {
                            Streams[moov_trak_tkhd_TrackID].Infos[Parameter]=Value;
                        }
                    FILLING_END();
                }
            }
            break;
        case Method_String3 :
            {
                if (moov_trak_tkhd_TrackID==(int32u)-1)
                {
                    NAME_VERSION_FLAG("Text", 0);
                }

                //Parsing
                Ztring Value;
                while(Element_Offset<Element_Size)
                {
                    Get_UTF8(Element_Size-Element_Offset, Value,"Value");

                    FILLING_BEGIN();
                        if (moov_trak_tkhd_TrackID==(int32u)-1)
                        {
                            if (Retrieve_IsEmpty(Stream_General, 0, Parameter.c_str()))
                                Fill(Stream_General, 0, Parameter.c_str(), Value);
                        }
                        else if (Value.empty())
                        {
                        }
                        else if (Parameter=="ServiceKind")
                        {
                            auto& Field=Streams[moov_trak_tkhd_TrackID].Infos["ServiceKind"];
                            auto& Field_String=Streams[moov_trak_tkhd_TrackID].Infos["ServiceKind/String"];
                            if (Field.To_UTF8()=="Supplementary")
                            {
                                Field.clear();
                                Field_String.clear();
                            }
                            string FinalValue, FinalValue_String;
                            auto value=Value.To_UTF8();
                                 if (false) {}
                            else if (value=="public.auxiliary-content")
                            {
                                if (Field.empty())
                                    FinalValue_String=FinalValue="Supplementary";
                            }
                            else if (value=="public.accessibility.describes-music-and-sound")
                            {
                                FinalValue=string(AC3_Mode[StreamKind_Last==Stream_Audio?2:3])+'-'+AC3_Mode[1];
                                FinalValue_String=string(AC3_Mode_String[StreamKind_Last==Stream_Audio?2:3])+" - "+AC3_Mode_String[1];
                            }
                            else if (value=="public.accessibility.describes-video")
                            {
                                FinalValue=AC3_Mode[2];
                                FinalValue_String=AC3_Mode_String[2];
                            }
                            else if (value=="public.easy-to-read")
                            {
                                FinalValue="EasyReader";
                                FinalValue_String="Easy reader";
                            }
                            else if (value=="public.subtitles.forced-only")
                            {
                                if (Retrieve(StreamKind_Last, StreamPos_Last, "Forced")!=__T("Yes"))
                                    Fill(StreamKind_Last, StreamPos_Last, "Forced", "Yes");
                            }
                            else if (value=="public.accessibility.transcribes-spoken-dialog")
                            {
                                FinalValue=string(AC3_Mode[StreamKind_Last==Stream_Audio?2:3])+'-'+AC3_Mode[4];
                                FinalValue_String=string(AC3_Mode_String[StreamKind_Last==Stream_Audio?2:3])+" - "+AC3_Mode_String[4];
                            }
                            else if (value=="public.main-program-content")
                            {
                                FinalValue=AC3_Mode[0];
                                FinalValue_String=AC3_Mode_String[0];
                            }
                            else if (value=="public.translation")
                            {
                                FinalValue_String=FinalValue=StreamKind_Last==Stream_Audio?"Dubbed":"Translation";
                            }
                            else
                                FinalValue_String=FinalValue=value;
                            if (!FinalValue.empty())
                            {
                                if (!Field.empty())
                                {
                                    Field+=__T(" / ");
                                    Field_String+=__T(" / ");
                                }
                                Field+=Ztring().From_UTF8(FinalValue);
                                Field_String+=Ztring().From_UTF8(FinalValue_String);
                            }
                            if (MediaInfoLib::Config.Verbosity_Get()>=(float32)1.0)
                            {
                                auto Field= (Ztring().From_CC4((int32u)Element[Element_Level-1].Code).To_UTF8()+'_'+ Ztring().From_CC4((int32u)Element[Element_Level].Code).To_UTF8()+'_'+value);
                                Fill(StreamKind_Last, StreamPos_Last, Field.c_str(), "Yes");
                                Fill_SetOptions(StreamKind_Last, StreamPos_Last, Field.c_str(), "N NTY");
                            }
                        }
                        else
                        {
                            if (Parameter!="Omud" // Some complex data is in Omud, but nothing interessant found
                             && Parameter!="_SGI" // Found "_SGIxV4" with DM_IMAGE_PIXEL_ASPECT, in RLE, ignoring it for the moment
                             && Parameter!="hway") // Unknown
                            {
                                auto& Field=Streams[moov_trak_tkhd_TrackID].Infos[Parameter];
                                if (!Field.empty())
                                    Field+=__T(" / ");
                                Field+=Value;
                            }
                        }
                    FILLING_END();
                }
            }
            break;
        case Method_Integer :
            {
                Element_Name("Integer");

                //Parsing
                Skip_XX(4,                                      "Value");
            }
            break;
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::pdin()
{
    NAME_VERSION_FLAG("Progressive Download Information", 0);

    //Parsing
    while (Element_Offset<Element_Size)
    {
        Skip_B4(                                                "Rate");
        Skip_B4(                                                "Initial Delay");
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::PICT()
{
    Element_Name("QuickDraw picture");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::pckg()
{
    Element_Name("QTCA");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");

    FILLING_BEGIN();
        Accept("QTCA");

        Fill(Stream_General, 0, General_Format, "QuickTime");
        CodecID_Fill(__T("QTCA"), Stream_General, 0, InfoCodecID_Format_Mpeg4);
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::pnot()
{
    Element_Name("Preview");

    //Parsing
    Info_B4(Date_Modified,                                      "Modification date"); Param_Info1(Ztring().Date_From_Seconds_1904(Date_Modified));
    Skip_B2(                                                    "Version number");
    Skip_C4(                                                    "Atom type");
    Skip_B2(                                                    "Atom index");
}

//---------------------------------------------------------------------------
void File_Mpeg4::RDAO()
{
    Element_Name("Audio O?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::RDAS()
{
    Element_Name("Audio S?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::RDVO()
{
    Element_Name("Video O?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::RDVS()
{
    Element_Name("Video S?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::RED1()
{
    Element_Name("RED Header");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");

    FILLING_BEGIN();
        Accept("R3D");

        Fill(Stream_General, 0, General_Format, "R3D");
        Fill(Stream_General, 0, General_Format_Version, Element_Code==Elements::RED1?"Version 1":"Version 2");
        //Source: http://peter.schlaile.de/redcode/

        Finish();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mpeg4::REDA()
{
    Element_Name("RED Audio");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");

    Finish();
}

//---------------------------------------------------------------------------
void File_Mpeg4::REDV()
{
    Element_Name("RED Video");

    //Parsing
    /*
    if (Streams[1].Parser==0)
    {
        Streams[1].Parser=new File_Mpeg4();
        Open_Buffer_Init(Streams[1].Parser);
    }
    */

    //Parsing
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_B4(                                                    "Unknown");
    Skip_C4(                                                    "CodecID");
    Skip_B4(                                                    "Unknown");
    //Open_Buffer_Continue(Streams[1].Parser);
    Skip_XX(Element_Size-Element_Offset,                        "Data");

    Finish();
}

//---------------------------------------------------------------------------
void File_Mpeg4::REOB()
{
    Element_Name("OB?");

    //Parsing
    Skip_XX(Element_Size,                                       "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::skip()
{
    Element_Name("Skip");

    //Parsing
    Skip_XX(Element_TotalSize_Get(),                            "Data");
}

//---------------------------------------------------------------------------
void File_Mpeg4::sidx()
{
    NAME_VERSION_FLAG("Segment Index", 1);

    //Parsing
    Skip_B4(                                                    "reference_ID");
    Skip_B4(                                                    "timescale");
    if (!Version)
    {
        Skip_B4(                                                "earliest_presentation_time");
        Skip_B4(                                                "first_offset");
    }
    else
    {
        Skip_B8(                                                "earliest_presentation_time");
        Skip_B8(                                                "first_offset");
    }
    Skip_B2(                                                    "reserved");
    int16u reference_counts;
    Get_B2 (reference_counts,                                   "reference_counts");
    Loop_CheckValue(reference_counts, 12, "reference_counts");
    BS_Begin();
    for (int32u Pos=0; Pos<reference_counts; Pos++)
    {
        Element_Begin1("reference");
        Skip_SB(                                                "reference_type");
        Skip_S4(31,                                             "referenced_size");
        Skip_S4(32,                                             "subsegment_duration");
        Skip_SB(                                                "starts_with_SAP");
        Skip_S4( 3,                                             "SAP_type");
        Skip_S4(28,                                             "SAP_delta_time");
        Element_End0();
    }
    BS_End();
}

//---------------------------------------------------------------------------
void File_Mpeg4::uuid()
{
    if (Name_UUID.hi == 0xD8FEC3D61B0E483CLL && Name_UUID.lo == 0x92975828877EC481LL) {
        uuid_C2PA();
    }
}

//---------------------------------------------------------------------------
void File_Mpeg4::uuid_C2PA()
{
    //Parsing
    NAME_VERSION_FLAG("C2PA", 0);
    #if defined(MEDIAINFO_C2PA_YES)
        string box_purpose;
        Get_String(SizeUpTo0(), box_purpose,                    "box_purpose");
        if (box_purpose != "manifest")
            return;
        Skip_B1(                                                "zero");
        Skip_B8(                                                "first_auxiliary_offset");
        File_C2pa MI;
        Open_Buffer_Init(&MI);
        Open_Buffer_Continue(&MI);
        Open_Buffer_Finalize(&MI);
        Merge(MI, Stream_General, 0, 0, false);
        Merge(MI);
    #else
        Skip_XX(Element_Size,                                   "(Not parsed)");
    #endif
}
//---------------------------------------------------------------------------
void File_Mpeg4::wide()
{
    Element_Name("Wide");

    //Parsing
    Skip_XX(Element_TotalSize_Get(),                            "Free");
}

//---------------------------------------------------------------------------
void File_Mpeg4::xml_()
{
    Element_Name("XML box");

    //Parsing
    #if defined(MEDIAINFO_XMP_YES)
    std::unique_ptr<File_Xmp> MI_Pointer(new File_Xmp);
    auto& MI = *MI_Pointer;
    if (JpegXL_IsPresent)
        MI.GainMap_StreamKind = Stream_Image; //Adobe gain map metadata
    Open_Buffer_Init(&MI);
    auto Element_Offset_Sav = Element_Offset;
    Open_Buffer_Continue(&MI);
    Element_Offset = Element_Offset_Sav;
    Open_Buffer_Finalize(&MI);
    Element_Show(); //TODO: why is it needed?
    Merge(MI, Stream_General, 0, 0, false);
    if (JpegXL_IsPresent && MI.Count_Get(Stream_Image))
        JpegXL_GainMap_Xmp.reset(MI_Pointer.release()); //Merged in the gain map image when the file is finished
    #endif
    Skip_UTF8(Element_Size - Element_Offset,                    "XMP metadata");
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_MPEG4_YES
