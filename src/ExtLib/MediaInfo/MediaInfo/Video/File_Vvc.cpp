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
using namespace ZenLib;
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_VVC_YES)
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern const char* Vvc_tier_flag(bool tier_flag)
{
    return tier_flag ? "High" : "Main";
}

} //NameSpace

//---------------------------------------------------------------------------
#endif //...
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_VVC_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Video/File_Vvc.h"
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Info
//***************************************************************************

//---------------------------------------------------------------------------
static const int8u Vvc_profile_idc_Values[] =
{
    1,
    2,
    10,
    17,
    33,
    34,
    35,
    42,
    43,
    49,
    65,
    66,
    97,
    98,
    99,
};
static const char* const Vvc_profile_idc_Names[] =
{
    "Main 10",
    "Main 12",
    "Main 12 Intra",
    "Multilayer Main 10",
    "Main 10 4:4:4",
    "Main 12 4:4:4",
    "Main 16 4:4:4",
    "Main 12 4:4:4 Intra",
    "Main 16 4:4:4 Intra",
    "Multilayer Main 10 4:4:4",
    "Main 10 Still Picture",
    "Main 12 Still Picture",
    "Main 10 4:4:4 Still Picture",
    "Main 12 4:4:4 Still Picture",
    "Main 16 4:4:4 Still Picture",
};
static_assert(sizeof(Vvc_profile_idc_Values)/sizeof(Vvc_profile_idc_Values[0])==sizeof(Vvc_profile_idc_Names)/sizeof(Vvc_profile_idc_Names[0]), "");
string Vvc_profile_idc(int8u profile_idc)
{
    for (size_t i=0; i<sizeof(Vvc_profile_idc_Values)/sizeof(Vvc_profile_idc_Values[0]); i++)
        if (Vvc_profile_idc_Values[i]==profile_idc)
            return Vvc_profile_idc_Names[i];
    return to_string(profile_idc);
}

//---------------------------------------------------------------------------
string Vvc_level_idc(int8u level_idc)
{
    return to_string(level_idc>>4)+'.'+to_string((level_idc&0xF)/3);
}

//---------------------------------------------------------------------------
string Vvc_profile_level_tier_string(int8u profile_idc, int8u level_idc, bool tier_flag)
{
    string Result;
    if (profile_idc && profile_idc!=(int8u)-1)
        Result=Vvc_profile_idc(profile_idc);
    if (level_idc && level_idc!=(int8u)-1)
    {
        if (profile_idc && profile_idc!=(int8u)-1)
            Result+='@';
        Result+='L';
        Result+=Vvc_level_idc(level_idc);
        Result+='@';
        Result+=Vvc_tier_flag(tier_flag);
    }
    return Result;
}

} //NameSpace

#endif //...

//***************************************************************************
//
//***************************************************************************

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_VVC_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if MEDIAINFO_EVENTS
    #include "MediaInfo/MediaInfo_Events.h"
#endif //MEDIAINFO_EVENTS
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Info
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Vvc_aud_pic_type(int8u aud_pic_type)
{
    switch (aud_pic_type)
    {
        case 0 : return "I";
        case 1 : return "P, I";
        case 2 : return "B, P, I";
        default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Vvc_aps_params_type(int8u aps_params_type)
{
    switch (aps_params_type)
    {
        case 0 : return "ALF";
        case 1 : return "LMCS";
        case 2 : return "Scaling list";
        default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Vvc_source_scan_type(int8u source_scan_type)
{
    switch (source_scan_type)
    {
        case 0 : return "Interlaced";
        case 1 : return "Progressive";
        case 2 : return "Unknown";
        default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
static int8u Vvc_CeilLog2(int32u Value)
{
    int8u Bits=0;
    while (Bits<32 && ((int64u)1<<Bits)<Value)
        Bits++;
    return Bits;
}

//---------------------------------------------------------------------------
extern const char* Mpegv_colour_primaries(int8u colour_primaries);
extern const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
extern const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
const char* Mpegv_matrix_coefficients_ColorSpace(int8u matrix_coefficients);

//---------------------------------------------------------------------------
struct par
{
    int8u w;
    int8u h;
};
extern const par Avc_PixelAspectRatio[];
extern const size_t Avc_PixelAspectRatio_Size;
extern const char* Avc_video_full_range[];

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Vvc::File_Vvc()
:File__Nalu(NaluHeader_Vvc, "VVC")
{
    //Config
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_Vvc;
        StreamIDs_Width[0]=0;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(8); //Stream
    #endif //MEDIAINFO_TRACE
    MustSynchronize=true;
    PTS_DTS_Needed=true;
    StreamSource=IsStream;
    Frame_Count_NotParsedIncluded=0;

    //In
    FrameIsAlwaysComplete=false;
    MustParse_VPS_SPS_PPS=false;
}

//---------------------------------------------------------------------------
File_Vvc::~File_Vvc()
{
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Vvc::Streams_Fill()
{
    #if defined(MEDIAINFO_T35_YES)
        T35_Pictures_Fill();
    #endif //defined(MEDIAINFO_T35_YES)

    if (Count_Get(Stream_Video)==0)
        Stream_Prepare(Stream_Video);
    Fill(Stream_Video, 0, Video_Format, "VVC");
    Fill(Stream_Video, 0, Video_Codec, "VVC");

    //Sequence parameter sets of the highest layer
    int8u nuh_layer_id_Max=0;
    for (const auto& seq_parameter_set_Item : seq_parameter_sets)
        if (seq_parameter_set_Item && seq_parameter_set_Item->nuh_layer_id>nuh_layer_id_Max)
            nuh_layer_id_Max=seq_parameter_set_Item->nuh_layer_id;
    for (const auto& seq_parameter_set_Item : seq_parameter_sets)
        if (seq_parameter_set_Item && seq_parameter_set_Item->nuh_layer_id==nuh_layer_id_Max)
        {
            //A value of a set only repeating the value of the sets before it (e.g. the same set with another ID) is not added
            const auto Video_Before=(*Stream)[Stream_Video];
            const auto Video_More_Before=(*Stream_More)[Stream_Video];
            Streams_Fill(*seq_parameter_set_Item);
            Streams_RemoveRepetitions(Video_Before, Video_More_Before, (*Stream)[Stream_Video], (*Stream_More)[Stream_Video]);
        }

    Streams_Fill_Encoded_Library();
    Streams_Fill_HDR();
    Streams_Fill_AmbientViewingEnvironment();
}

//---------------------------------------------------------------------------
void File_Vvc::Streams_Fill_Profile(const profile_tier_level_struct& p)
{
    bool LegacyStreamDisplay=MediaInfoLib::Config.LegacyStreamDisplay_Get();
    if (!LegacyStreamDisplay && !Retrieve_IsEmpty(Stream_Video, 0, Video_Format_Profile))
        return;

    const auto Profile=Vvc_profile_level_tier_string(p.profile_idc, p.level_idc, p.tier_flag);
    Fill(Stream_Video, 0, Video_Format_Profile, Profile);
    Fill(Stream_Video, 0, Video_Codec_Profile, Profile);
}

//---------------------------------------------------------------------------
void File_Vvc::Streams_Fill(const seq_parameter_set_struct& seq_parameter_set_Item)
{
    int32u Width =seq_parameter_set_Item.pic_width_max_in_luma_samples;
    int32u Height=seq_parameter_set_Item.pic_height_max_in_luma_samples;
    const int32u CropUnitX=Nalu_SubWidthC [seq_parameter_set_Item.chroma_format_idc];
    const int32u CropUnitY=Nalu_SubHeightC[seq_parameter_set_Item.chroma_format_idc];
    Width -=(seq_parameter_set_Item.conf_win_left_offset+seq_parameter_set_Item.conf_win_right_offset)*CropUnitX;
    Height-=(seq_parameter_set_Item.conf_win_top_offset +seq_parameter_set_Item.conf_win_bottom_offset)*CropUnitY;
    if (seq_parameter_set_Item.field_seq_flag)
        Height*=2; //The coded picture is a single field; the displayed frame is twice as high

    //Profile, tier and level, from the video parameter set if the sequence parameter set has none
    if (seq_parameter_set_Item.ptl_dpb_hrd_params_present_flag)
        Streams_Fill_Profile(seq_parameter_set_Item.profile_tier_level);
    else if (seq_parameter_set_Item.video_parameter_set_id<video_parameter_sets.size() && video_parameter_sets[seq_parameter_set_Item.video_parameter_set_id])
    {
        //The one of the first output layer set which outputs the layer
        const auto& video_parameter_set_Item=*video_parameter_sets[seq_parameter_set_Item.video_parameter_set_id];
        const int8u LayerId=Pictures_LayerId!=(int8u)-1 && Pictures_LayerId>seq_parameter_set_Item.nuh_layer_id?Pictures_LayerId:seq_parameter_set_Item.nuh_layer_id;
        for (size_t i=0; i<video_parameter_set_Item.layer_ids.size(); i++)
            if (video_parameter_set_Item.layer_ids[i]==LayerId && video_parameter_set_Item.layer_ptl_idx[i]<video_parameter_set_Item.profile_tier_levels.size())
            {
                Streams_Fill_Profile(video_parameter_set_Item.profile_tier_levels[video_parameter_set_Item.layer_ptl_idx[i]]);
                break;
            }
    }

    Fill(Stream_Video, 0, Video_Width, Width);
    Fill(Stream_Video, 0, Video_Height, Height);
    if (seq_parameter_set_Item.conf_win_left_offset || seq_parameter_set_Item.conf_win_right_offset)
        Fill(Stream_Video, 0, Video_Stored_Width, seq_parameter_set_Item.pic_width_max_in_luma_samples);
    if (seq_parameter_set_Item.conf_win_top_offset || seq_parameter_set_Item.conf_win_bottom_offset)
        Fill(Stream_Video, 0, Video_Stored_Height, seq_parameter_set_Item.pic_height_max_in_luma_samples*(seq_parameter_set_Item.field_seq_flag?2:1)); //Both fields of the frame are stored

    //Scan type and field order, from the coding of fields, the frame-field information SEI then the source flags of the VUI
    const auto& vui_parameters_Item=seq_parameter_set_Item.vui_parameters;
    if (seq_parameter_set_Item.field_seq_flag)
    {
        Fill(Stream_Video, 0, Video_ScanType, "Interlaced");
        Fill(Stream_Video, 0, Video_ScanType_StoreMethod, "SeparatedFields");
        //The field a field is paired with tells which one is displayed first, else an IRAP field leads its pair
        int8u TopFieldFirst=(int8u)-1;
        if (FrameFieldInfo_First.IsSet && FrameFieldInfo_First.field_pic_flag && FrameFieldInfo_First.pairing_indicated_flag)
            TopFieldFirst=FrameFieldInfo_First.paired_with_next_field_flag!=FrameFieldInfo_First.bottom_field_flag;
        else if (FrameFieldInfo_FirstRandomAccess.IsSet && FrameFieldInfo_FirstRandomAccess.field_pic_flag)
            TopFieldFirst=!FrameFieldInfo_FirstRandomAccess.bottom_field_flag;
        switch (TopFieldFirst)
        {
            case 0 :
                        Fill(Stream_Video, 0, Video_ScanOrder, "BFF");
                        Fill(Stream_Video, 0, Video_Interlacement, "BFF");
                        break;
            case 1 :
                        Fill(Stream_Video, 0, Video_ScanOrder, "TFF");
                        Fill(Stream_Video, 0, Video_Interlacement, "TFF");
                        break;
            default:    //The field order is not known
                        Fill(Stream_Video, 0, Video_Interlacement, "Interlaced");
        }
    }
    else if (FrameFieldInfo_First.IsSet && FrameFieldInfo_First.display_fields_from_frame_flag)
    {
        Fill(Stream_Video, 0, Video_ScanType, "Interlaced");
        Fill(Stream_Video, 0, Video_ScanOrder, FrameFieldInfo_First.top_field_first_flag?"TFF":"BFF");
        Fill(Stream_Video, 0, Video_Interlacement, FrameFieldInfo_First.top_field_first_flag?"TFF":"BFF");
        Fill(Stream_Video, 0, Video_Format_Settings_PictureStructure, "Frame");
        Fill(Stream_Video, 0, Video_ScanType_StoreMethod, "InterleavedFields");
    }
    else
    {
        bool IsInterlaced=false, IsProgressive=false;
        if (FrameFieldInfo_First.IsSet && FrameFieldInfo_First.source_scan_type<2)
        {
            IsInterlaced=!FrameFieldInfo_First.source_scan_type;
            IsProgressive=!IsInterlaced;
        }
        else if (seq_parameter_set_Item.vui_parameters_present_flag)
        {
            IsInterlaced=!vui_parameters_Item.progressive_source_flag && vui_parameters_Item.interlaced_source_flag;
            IsProgressive=vui_parameters_Item.progressive_source_flag && !vui_parameters_Item.interlaced_source_flag;
        }
        if (IsInterlaced)
        {
            Fill(Stream_Video, 0, Video_ScanType, "Interlaced");
            Fill(Stream_Video, 0, Video_Interlacement, "Interlaced");
        }
        else if (IsProgressive)
        {
            Fill(Stream_Video, 0, Video_ScanType, "Progressive");
            Fill(Stream_Video, 0, Video_Interlacement, "PPF");
        }
    }

    Fill(Stream_Video, 0, Video_ColorSpace, Nalu_chroma_format_idc_ColorSpace(seq_parameter_set_Item.chroma_format_idc));
    Fill(Stream_Video, 0, Video_ChromaSubsampling, Nalu_chroma_format_idc(seq_parameter_set_Item.chroma_format_idc));
    Fill(Stream_Video, 0, Video_BitDepth, seq_parameter_set_Item.bitdepth_minus8+8);
    if (MaxSlicesCount>1)
        Fill(Stream_Video, 0, Video_Format_Settings_SliceCount, MaxSlicesCount);

    Streams_Fill_PreferredTransferCharacteristics();

    if (seq_parameter_set_Item.vui_parameters_present_flag)
    {
        if (vui_parameters_Item.sar_width && vui_parameters_Item.sar_height)
        {
            auto PixelAspectRatio=((float32)vui_parameters_Item.sar_width)/vui_parameters_Item.sar_height;
            Fill(Stream_Video, 0, Video_PixelAspectRatio, PixelAspectRatio, 3, true);
            if (Width && Height)
                Fill(Stream_Video, 0, Video_DisplayAspectRatio, Width*PixelAspectRatio/Height, 3, true); //More precise
        }

        if (vui_parameters_Item.colour_description_present_flag)
        {
            Fill(Stream_Video, 0, Video_colour_range, Avc_video_full_range[vui_parameters_Item.full_range_flag]);
            Streams_Fill_ColourDescription(vui_parameters_Item.colour_primaries, vui_parameters_Item.transfer_characteristics, vui_parameters_Item.matrix_coeffs);
        }

        //Chroma sample location, 6 is unspecified
        if (vui_parameters_Item.chroma_sample_loc_type_frame<6)
            Fill(Stream_Video, 0, "ChromaSubsampling_Position", __T("Type ")+Ztring::ToZtring(vui_parameters_Item.chroma_sample_loc_type_frame));
        else if (vui_parameters_Item.chroma_sample_loc_type_top_field<6)
        {
            Fill(Stream_Video, 0, "ChromaSubsampling_Position", __T("Type ")+Ztring::ToZtring(vui_parameters_Item.chroma_sample_loc_type_top_field));
            if (vui_parameters_Item.chroma_sample_loc_type_bottom_field<6 && vui_parameters_Item.chroma_sample_loc_type_bottom_field!=vui_parameters_Item.chroma_sample_loc_type_top_field)
                Fill(Stream_Video, 0, "ChromaSubsampling_Position", __T("Type ")+Ztring::ToZtring(vui_parameters_Item.chroma_sample_loc_type_bottom_field));
        }
    }

    if (seq_parameter_set_Item.timing_hrd_params_present_flag)
    {
        const auto& hrd_parameters_Item=seq_parameter_set_Item.hrd_parameters;
        if (hrd_parameters_Item.num_units_in_tick && hrd_parameters_Item.time_scale)
        {
            float64 FrameRate=(float64)hrd_parameters_Item.time_scale/hrd_parameters_Item.num_units_in_tick;
            if (hrd_parameters_Item.fixed_pic_rate_within_cvs_flag)
                FrameRate/=hrd_parameters_Item.elemental_duration_in_tc_minus1+1;
            if (seq_parameter_set_Item.field_seq_flag)
                FrameRate/=2; //The duration is per coded picture, so for separated fields it is the field rate
            Fill(Stream_Video, 0, Video_FrameRate, FrameRate);
        }

        //hrd_parameters
        int64u bit_rate_value=(int64u)-1;
        bool   bit_rate_value_IsValid=true;
        bool   cbr_flag=false;
        bool   cbr_flag_IsSet=false;
        bool   cbr_flag_IsValid=true;
        for (const auto SchedSels : {&hrd_parameters_Item.NAL, &hrd_parameters_Item.VCL})
            for (const auto& SchedSel : *SchedSels)
            {
                Fill(Stream_Video, 0, Video_BufferSize, SchedSel.cpb_size_value);
                if (bit_rate_value!=(int64u)-1 && bit_rate_value!=SchedSel.bit_rate_value)
                    bit_rate_value_IsValid=false;
                if (bit_rate_value==(int64u)-1)
                    bit_rate_value=SchedSel.bit_rate_value;
                if (cbr_flag_IsSet && cbr_flag!=SchedSel.cbr_flag)
                    cbr_flag_IsValid=false;
                if (!cbr_flag_IsSet)
                {
                    cbr_flag=SchedSel.cbr_flag;
                    cbr_flag_IsSet=true;
                }
            }
        Fill_BitRate_Mode(this, cbr_flag, cbr_flag_IsSet, cbr_flag_IsValid, bit_rate_value, bit_rate_value_IsValid);
    }
}

//---------------------------------------------------------------------------
void File_Vvc::Streams_Finish()
{
    //ITU-T T.35, captions
    #if defined(MEDIAINFO_T35_YES)
        T35_Pictures_Fill();
        if (T35_Parser)
            T35_Parser->GA94_03_Streams_Finish(this, "SCTE 128");
    #endif //defined(MEDIAINFO_T35_YES)
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
void File_Vvc::Synched_Init()
{
    if (!Frame_Count_Valid)
        Frame_Count_Valid=Config->ParseSpeed>=0.3?16:(IsSub?1:2);

    //FrameInfo
    PTS_End=0;
    if (!IsSub)
        FrameInfo.DTS=0; //No DTS in container
    DTS_Begin=FrameInfo.DTS;
    DTS_End=FrameInfo.DTS;

    //Status
    IFrame_Count=0;

    //Temp
    preferred_transfer_characteristics=2;

    //Default values
    Streams.resize(0x20);
    Streams[12].Searching_Payload=true; //operating_point_information
    Streams[13].Searching_Payload=true; //decoding_capability_information
    Streams[14].Searching_Payload=true; //video_parameter_set
    Streams[15].Searching_Payload=true; //seq_parameter_set, a stream with one layer may have no video_parameter_set
    Streams[20].Searching_Payload=true; //access_unit_delimiter
    Streams[23].Searching_Payload=true; //sei
    for (int8u Pos=28; Pos<0x20; Pos++)
        Streams[Pos].Searching_Payload=true; //unspecified
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Vvc::NaluFraming_Probe_ConfigurationRecord()
{
    if (!MustParse_VPS_SPS_PPS)
        return true;
    if ((Buffer[Buffer_Offset]&0xF8)==0xF8)
        return false; //Reserved bits of a configuration record, NAL units start with a zero byte of their length or start code
    MustParse_VPS_SPS_PPS=false; //No configuration record before the frames, or it was not usable
    return true;
}

//---------------------------------------------------------------------------
void File_Vvc::Read_Buffer_Unsynched()
{
    //Impossible to know TimeStamps now
    PTS_End=0;
    DTS_End=0;

    //Temp
    Slices_CountInThisFrame=0;
    PictureHeader_IsPending=false;
    PictureHeader_IsValid=false;
    FrameFieldInfo_Pending=frame_field_info_struct();
    #if defined(MEDIAINFO_T35_YES)
        T35_Pictures_Fill();
        Pictures_Waiting.clear();
        prevPicOrderCntLsb=(int32u)-1;
        Pictures_Decoded_PTS=(int64u)-1;
        Pictures_Output_Count=(int64u)-1;
        Pictures_Output_PTS=(int64u)-1;
        if (T35_Parser)
            T35_Parser->Open_Buffer_Unsynch();
    #endif //defined(MEDIAINFO_T35_YES)
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Vvc::Header_Parse()
{
    //Specific case
    if (MustParse_VPS_SPS_PPS)
    {
        Header_Fill_Size(Element_Size);
        Header_Fill_Code((int64u)-1, "Specific");
        return;
    }

    //Parsing
    int8u nal_unit_type;
    if (!SizedBlocks)
    {
        Header_Parse_StartCode();
        nal_unit_header(nal_unit_type);
        if (!Trusted_Get() && !Status[IsFilled] && Trusted)
        {
            //The data of the NAL unit is not parsed, its error is also counted, else the search of start codes in the files of other formats goes on far longer
            Trusted--;
            if (!Trusted && !Status[IsAccepted])
                Reject("VVC");
        }
        if (!Header_Parser_Fill_Size())
        {
            Element_WaitForMoreData();
            return;
        }
    }
    else
    {
        int32u Size;
        if (!Header_Parse_Size(Size))
            return;
        Header_Fill_Size(Element_Offset+Size);
        nal_unit_header(nal_unit_type);
    }

    //Filling
    #if MEDIAINFO_TRACE
        if (Trace_Activated)
            Header_Fill_Code(nal_unit_type, Ztring().From_CC1(nal_unit_type));
        else
    #endif //MEDIAINFO_TRACE
            Header_Fill_Code(nal_unit_type);
}

//---------------------------------------------------------------------------
bool File_Vvc::Header_Parser_QuickSearch_IsSearched(const int8u* Header)
{
    const auto nal_unit_type=Header[1]>>3;
    if (Streams[nal_unit_type].Searching_Payload)
        return true;

    #if defined(MEDIAINFO_T35_YES)
        if (nal_unit_type<12 && T35_Parser && T35_Parser->Picture_Decoded)
        {
            //Picture not parsed (e.g. before the first picture parameter set), the content of the messages of its access unit is not for the next picture parsed
            T35_Parser->Picture_Fill(*T35_Parser->Picture_Decoded);
            T35_Parser->Picture_Decoded.reset();
        }
    #endif //defined(MEDIAINFO_T35_YES)
    return false;
}

//---------------------------------------------------------------------------
void File_Vvc::Data_Parse()
{
    //Specific case
    if (Element_Code==(int64u)-1)
    {
        VPS_SPS_PPS();
        return;
    }

    //NAL unit of a future version, to be ignored
    if (nuh_reserved_zero_bit)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    }

    //Trailing zeroes
    int64u Element_Size_SaveBeforeZeroes=Element_Size;
    while (Element_Size && Buffer[Buffer_Offset+(size_t)Element_Size-1]==0)
        Element_Size--;

    //Parsing
    switch (Element_Code)
    {
        case  0 :
        case  1 :
        case  2 :
        case  3 :
        case  7 :
        case  8 :
        case  9 :
        case 10 :
                  slice_layer(); break;
        case 12 : operating_point_information(); break;
        case 13 : decoding_capability_information(); break;
        case 14 : video_parameter_set(); break;
        case 15 : seq_parameter_set(); break;
        case 16 : pic_parameter_set(); break;
        case 17 :
        case 18 :
                  adaptation_parameter_set(); break;
        case 19 : picture_header(); break;
        case 20 : access_unit_delimiter(); break;
        case 21 : end_of_seq(); break;
        case 22 : end_of_bitstream(); break;
        case 23 :
        case 24 :
                  sei(); break;
        case 25 : filler_data(); break;
        default :
                  Skip_XX(Element_Size-Element_Offset,          "Data");
                  if (Element_Code>=28)
                      Trusted_IsNot("Unspecified");
    }

    //Trailing zeroes
    Element_Size=Element_Size_SaveBeforeZeroes;
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Vvc::nal_unit_header(int8u& nal_unit_type)
{
    BS_Begin();
    Mark_0 ();
    Get_SB (   nuh_reserved_zero_bit,                           "nuh_reserved_zero_bit");
    Get_S1 (6, nuh_layer_id,                                    "nuh_layer_id");
    Get_S1 (5, nal_unit_type,                                   "nal_unit_type");
    Get_S1 (3, nuh_temporal_id_plus1,                           "nuh_temporal_id_plus1");
    if (!nuh_temporal_id_plus1)
        Trusted_IsNot("nuh_temporal_id_plus1 is invalid");
    BS_End();
}

//---------------------------------------------------------------------------
// Packets "0" to "3" and "7" to "10"
void File_Vvc::slice_layer()
{
    #if MEDIAINFO_TRACE
        Element_Name("slice_layer");
        switch (Element_Code)
        {
            case  0 : Element_Info1("TRAIL"); break;
            case  1 : Element_Info1("STSA"); break;
            case  2 : Element_Info1("RADL"); break;
            case  3 : Element_Info1("RASL"); break;
            case  7 :
            case  8 : Element_Info1("IDR"); break;
            case  9 : Element_Info1("CRA"); break;
            case 10 : Element_Info1("GDR"); break;
            default : ;
        }
    #endif //MEDIAINFO_TRACE

    //Parsing
    bool sh_picture_header_in_slice_header_flag;
    BS_Begin_EmulationPrevention();
    Element_Begin1("slice_header");
    Get_SB (   sh_picture_header_in_slice_header_flag,          "sh_picture_header_in_slice_header_flag");
    if (sh_picture_header_in_slice_header_flag)
        PictureHeader_IsValid=picture_header_structure();
    Element_End0();
    BS_End();
    Skip_XX(Element_Size-Element_Offset,                        "(Not parsed)");

    FILLING_BEGIN();
        const bool IsFirstSlice=sh_picture_header_in_slice_header_flag || PictureHeader_IsPending;
        PictureHeader_IsPending=false;
        if (PictureHeader_IsValid)
        {
            //Pictures of the highest layer
            bool IsHigherLayer=false;
            if (Pictures_LayerId==(int8u)-1)
                Pictures_LayerId=nuh_layer_id;
            else if (nuh_layer_id>Pictures_LayerId)
            {
                //The slices and the frame-field information of the lower layer are not the ones of this layer
                Pictures_LayerId=nuh_layer_id;
                Slices_CountInThisFrame=0;
                MaxSlicesCount=0;
                FrameFieldInfo_First=frame_field_info_struct();
                FrameFieldInfo_FirstRandomAccess=frame_field_info_struct();
                IsHigherLayer=true;
            }
            if (nuh_layer_id==Pictures_LayerId)
            {
                //Count of slices
                if (IsFirstSlice && Slices_CountInThisFrame)
                {
                    if (MaxSlicesCount<Slices_CountInThisFrame)
                        MaxSlicesCount=Slices_CountInThisFrame;
                    Slices_CountInThisFrame=0;
                }
                Slices_CountInThisFrame++;

                if (IsFirstSlice || IsHigherLayer)
                    Picture_Begin(IsHigherLayer);
            }
        }
    FILLING_END();
    FrameFieldInfo_Pending=frame_field_info_struct(); //Belongs to this access unit only
}

//---------------------------------------------------------------------------
// Packet "12"
void File_Vvc::operating_point_information()
{
    Element_Name("operating_point_information");

    //Parsing
    bool opi_ols_info_present_flag, opi_htid_info_present_flag;
    BS_Begin_EmulationPrevention();
    Get_SB (   opi_ols_info_present_flag,                       "opi_ols_info_present_flag");
    Get_SB (   opi_htid_info_present_flag,                      "opi_htid_info_present_flag");
    if (opi_ols_info_present_flag)
        Skip_UE(                                                "opi_ols_idx");
    if (opi_htid_info_present_flag)
        Skip_S1(3,                                              "opi_htid_plus1");
    TESTELSE_SB_SKIP(                                           "opi_extension_flag");
        Skip_BS(Data_BS_Remain(),                               "opi_extension_data");
    TESTELSE_SB_ELSE(                                           "opi_extension_flag");
        rbsp_trailing_bits();
    TESTELSE_SB_END();
    BS_End();
}

//---------------------------------------------------------------------------
// Packet "13"
void File_Vvc::decoding_capability_information()
{
    Element_Name("decoding_capability_information");

    //Parsing
    int8u dci_num_ptls_minus1;
    BS_Begin_EmulationPrevention();
    Skip_S1(4,                                                  "dci_reserved_zero_4bits");
    Get_S1 (4, dci_num_ptls_minus1,                             "dci_num_ptls_minus1");
    for (int8u Pos=0; Pos<=dci_num_ptls_minus1; Pos++)
    {
        profile_tier_level_struct p;
        profile_tier_level(p, true, 0);
    }
    TESTELSE_SB_SKIP(                                           "dci_extension_flag");
        Skip_BS(Data_BS_Remain(),                               "dci_extension_data");
    TESTELSE_SB_ELSE(                                           "dci_extension_flag");
        rbsp_trailing_bits();
    TESTELSE_SB_END();
    BS_End();
}

//---------------------------------------------------------------------------
// Packet "14"
void File_Vvc::video_parameter_set()
{
    Element_Name("video_parameter_set");

    //Parsing
    std::vector<profile_tier_level_struct> profile_tier_levels;
    std::vector<int8u> layer_ids, layer_ptl_idx;
    std::vector<int32u> layer_ols; //Per layer, the first output layer set which outputs it
    int32u TotalNumOlss=1;
    int8u  vps_video_parameter_set_id, vps_max_layers_minus1, vps_max_sublayers_minus1, vps_num_ptls_minus1=0;
    bool   vps_default_ptl_dpb_hrd_max_tid_flag=true, vps_all_independent_layers_flag=true, vps_each_layer_is_an_ols_flag=true;
    BS_Begin_EmulationPrevention();
    Get_S1 (4, vps_video_parameter_set_id,                      "vps_video_parameter_set_id");
    Get_S1 (6, vps_max_layers_minus1,                           "vps_max_layers_minus1");
    Get_S1 (3, vps_max_sublayers_minus1,                        "vps_max_sublayers_minus1");
    if (!vps_video_parameter_set_id || vps_max_sublayers_minus1>6)
    {
        Trusted_IsNot(vps_video_parameter_set_id?"vps_max_sublayers_minus1 not valid":"vps_video_parameter_set_id not valid");
        RiskCalculationN++;
        RiskCalculationD++;
        BS_End();
        return; //Problem, not valid
    }
    if (vps_max_layers_minus1 && vps_max_sublayers_minus1)
        Get_SB (vps_default_ptl_dpb_hrd_max_tid_flag,           "vps_default_ptl_dpb_hrd_max_tid_flag");
    if (vps_max_layers_minus1)
        Get_SB (vps_all_independent_layers_flag,                "vps_all_independent_layers_flag");
    for (int8u i=0; i<=vps_max_layers_minus1; i++)
    {
        Element_Begin1("Layer");
        int8u vps_layer_id;
        Get_S1 (6, vps_layer_id,                                "vps_layer_id");
        layer_ids.push_back(vps_layer_id);
        layer_ols.push_back(i); //With the other modes, the output layer set i is the first one which outputs the layer i
        if (i && !vps_all_independent_layers_flag)
        {
            TESTELSE_SB_SKIP(                                   "vps_independent_layer_flag");
            TESTELSE_SB_ELSE(                                   "vps_independent_layer_flag");
                bool vps_max_tid_ref_present_flag;
                Get_SB (vps_max_tid_ref_present_flag,           "vps_max_tid_ref_present_flag");
                for (int8u j=0; j<i; j++)
                {
                    bool vps_direct_ref_layer_flag;
                    Get_SB (vps_direct_ref_layer_flag,          "vps_direct_ref_layer_flag");
                    if (vps_max_tid_ref_present_flag && vps_direct_ref_layer_flag)
                        Skip_S1(3,                              "vps_max_tid_il_ref_pics_plus1");
                }
            TESTELSE_SB_END();
        }
        Element_End0();
    }
    if (vps_max_layers_minus1)
    {
        int8u vps_ols_mode_idc=4;
        if (vps_all_independent_layers_flag)
            Get_SB (vps_each_layer_is_an_ols_flag,              "vps_each_layer_is_an_ols_flag");
        else
            vps_each_layer_is_an_ols_flag=false;
        TotalNumOlss=(int32u)vps_max_layers_minus1+1;
        if (!vps_each_layer_is_an_ols_flag)
        {
            vps_ols_mode_idc=2;
            if (!vps_all_independent_layers_flag)
                Get_S1 (2, vps_ols_mode_idc,                    "vps_ols_mode_idc");
            if (vps_ols_mode_idc==2)
            {
                int8u vps_num_output_layer_sets_minus2;
                Get_S1 (8, vps_num_output_layer_sets_minus2,    "vps_num_output_layer_sets_minus2");
                TotalNumOlss=(int32u)vps_num_output_layer_sets_minus2+2;
                for (int8u j=1; j<=vps_max_layers_minus1; j++)
                    layer_ols[j]=(int32u)-1;
                for (int32u i=1; i<TotalNumOlss; i++)
                    for (int8u j=0; j<=vps_max_layers_minus1; j++)
                    {
                        bool vps_ols_output_layer_flag;
                        Get_SB (vps_ols_output_layer_flag,      "vps_ols_output_layer_flag");
                        if (vps_ols_output_layer_flag && layer_ols[j]==(int32u)-1)
                            layer_ols[j]=i;
                    }
            }
        }
        Get_S1 (8, vps_num_ptls_minus1,                         "vps_num_ptls_minus1");
    }
    std::vector<bool>  vps_pt_present_flags;
    std::vector<int8u> vps_ptl_max_tids;
    for (int32u i=0; i<=vps_num_ptls_minus1; i++)
    {
        bool  vps_pt_present_flag=true;
        int8u vps_ptl_max_tid=vps_max_sublayers_minus1;
        if (i)
            Get_SB (vps_pt_present_flag,                        "vps_pt_present_flag");
        if (!vps_default_ptl_dpb_hrd_max_tid_flag)
            Get_S1 (3, vps_ptl_max_tid,                         "vps_ptl_max_tid");
        vps_pt_present_flags.push_back(vps_pt_present_flag);
        vps_ptl_max_tids.push_back(vps_ptl_max_tid);
    }
    while (Data_BS_Remain_Exact()%8)
        Mark_0();
    for (int32u i=0; i<=vps_num_ptls_minus1 && Element_IsOK(); i++)
    {
        profile_tier_level_struct p;
        if (!vps_pt_present_flags[i] && !profile_tier_levels.empty())
        {
            //Profile and tier are the ones of the previous structure
            p.profile_idc=profile_tier_levels.back().profile_idc;
            p.tier_flag=profile_tier_levels.back().tier_flag;
        }
        profile_tier_level(p, vps_pt_present_flags[i], vps_ptl_max_tids[i]);
        profile_tier_levels.push_back(p);
    }
    std::vector<int8u> ols_ptl_idx(TotalNumOlss); //0 with a single profile_tier_level
    if (vps_num_ptls_minus1 && (int32u)vps_num_ptls_minus1+1!=TotalNumOlss)
        for (int32u i=0; i<TotalNumOlss; i++)
            Get_S1 (8, ols_ptl_idx[i],                          "vps_ols_ptl_idx");
    else if (vps_num_ptls_minus1)
        for (int32u i=0; i<TotalNumOlss; i++)
            ols_ptl_idx[i]=(int8u)i;
    for (const auto layer_ols_Item : layer_ols)
        layer_ptl_idx.push_back(layer_ols_Item<TotalNumOlss?ols_ptl_idx[layer_ols_Item]:(int8u)-1);
    if (vps_each_layer_is_an_ols_flag)
    {
        TESTELSE_SB_SKIP(                                       "vps_extension_flag");
            Skip_BS(Data_BS_Remain(),                           "vps_extension_data");
        TESTELSE_SB_ELSE(                                       "vps_extension_flag");
            rbsp_trailing_bits();
        TESTELSE_SB_END();
    }
    else
        Skip_BS(Data_BS_Remain(),                               "(Not parsed)"); //Decoded picture buffer and HRD parameters of the output layer sets with several layers
    BS_End();

    FILLING_BEGIN_PRECISE();
        //Creating Data
        if (vps_video_parameter_set_id>=video_parameter_sets.size())
            video_parameter_sets.resize(vps_video_parameter_set_id+1);
        auto& Data_Item=video_parameter_sets[vps_video_parameter_set_id];
        Data_Item.reset(new video_parameter_set_struct);
        Data_Item->profile_tier_levels=std::move(profile_tier_levels);
        Data_Item->layer_ids=std::move(layer_ids);
        Data_Item->layer_ptl_idx=std::move(layer_ptl_idx);
        Data_Item->max_layers_minus1=vps_max_layers_minus1;

        //NextCode
        NextCode_Clear();
        NextCode_Add(15);
    FILLING_END();
}

//---------------------------------------------------------------------------
// Packet "15"
void File_Vvc::seq_parameter_set()
{
    Element_Name("seq_parameter_set");

    //Parsing
    std::unique_ptr<seq_parameter_set_struct> Data_Item_New(new seq_parameter_set_struct);
    auto& s=*Data_Item_New;
    int32u sps_num_subpics_minus1=0, sps_poc_msb_cycle_len_minus1=0, sps_six_minus_max_num_merge_cand;
    int8u  sps_seq_parameter_set_id, sps_max_sublayers_minus1, sps_log2_ctu_size_minus5, sps_num_extra_ph_bytes, sps_num_extra_sh_bytes, sps_extension_7bits=0;
    bool   sps_res_change_in_clvs_allowed_flag=false, sps_poc_msb_cycle_flag, sps_qtbtt_dual_tree_intra_flag=false, sps_max_luma_transform_size_64_flag=false, sps_transform_skip_enabled_flag, sps_lfnst_enabled_flag, sps_alf_enabled_flag, sps_weighted_pred_flag, sps_weighted_bipred_flag, sps_long_term_ref_pics_flag, sps_inter_layer_prediction_enabled_flag=false, sps_rpl1_same_as_rpl0_flag, sps_amvr_enabled_flag, sps_palette_enabled_flag, sps_act_enabled_flag=false, sps_explicit_scaling_list_enabled_flag;
    BS_Begin_EmulationPrevention();
    Get_S1 (4, sps_seq_parameter_set_id,                        "sps_seq_parameter_set_id");
    Get_S1 (4, s.video_parameter_set_id,                        "sps_video_parameter_set_id");
    if (s.video_parameter_set_id && (s.video_parameter_set_id>=video_parameter_sets.size() || !video_parameter_sets[s.video_parameter_set_id]))
    {
        //Not yet present
        Skip_BS(Data_BS_Remain(),                               "Data (video_parameter_set is missing)");
        BS_End();
        RiskCalculationN++;
        RiskCalculationD++;
        return;
    }
    Get_S1 (3, sps_max_sublayers_minus1,                        "sps_max_sublayers_minus1");
    if (sps_max_sublayers_minus1>6)
    {
        Trusted_IsNot("sps_max_sublayers_minus1 not valid");
        RiskCalculationN++;
        RiskCalculationD++;
        BS_End();
        return; //Problem, not valid
    }
    Get_S1 (2, s.chroma_format_idc,                             "sps_chroma_format_idc"); Param_Info1(Nalu_chroma_format_idc(s.chroma_format_idc));
    Get_S1 (2, sps_log2_ctu_size_minus5,                        "sps_log2_ctu_size_minus5");
    const int8u  CtbLog2SizeY=sps_log2_ctu_size_minus5+5;
    const int32u CtbSizeY=(int32u)1<<CtbLog2SizeY;
    TEST_SB_GET (s.ptl_dpb_hrd_params_present_flag,             "sps_ptl_dpb_hrd_params_present_flag");
        profile_tier_level(s.profile_tier_level, true, sps_max_sublayers_minus1);
    TEST_SB_END();
    Skip_SB(                                                    "sps_gdr_enabled_flag");
    TEST_SB_SKIP(                                               "sps_ref_pic_resampling_enabled_flag");
        Get_SB (sps_res_change_in_clvs_allowed_flag,            "sps_res_change_in_clvs_allowed_flag");
    TEST_SB_END();
    Get_UE (s.pic_width_max_in_luma_samples,                    "sps_pic_width_max_in_luma_samples");
    Get_UE (s.pic_height_max_in_luma_samples,                   "sps_pic_height_max_in_luma_samples");
    TEST_SB_SKIP(                                               "sps_conformance_window_flag");
        Get_UE (s.conf_win_left_offset,                         "sps_conf_win_left_offset");
        Get_UE (s.conf_win_right_offset,                        "sps_conf_win_right_offset");
        Get_UE (s.conf_win_top_offset,                          "sps_conf_win_top_offset");
        Get_UE (s.conf_win_bottom_offset,                       "sps_conf_win_bottom_offset");
    TEST_SB_END();
    if (!s.pic_width_max_in_luma_samples || !s.pic_height_max_in_luma_samples
     || ((int64u)s.conf_win_left_offset+s.conf_win_right_offset)*Nalu_SubWidthC [s.chroma_format_idc]>=s.pic_width_max_in_luma_samples
     || ((int64u)s.conf_win_top_offset +s.conf_win_bottom_offset)*Nalu_SubHeightC[s.chroma_format_idc]>=s.pic_height_max_in_luma_samples)
    {
        Trusted_IsNot("Picture size not valid");
        RiskCalculationN++;
        RiskCalculationD++;
        BS_End();
        return; //Problem, not valid
    }
    TEST_SB_SKIP(                                               "sps_subpic_info_present_flag");
        bool sps_independent_subpics_flag=true, sps_subpic_same_size_flag=false;
        int32u sps_subpic_id_len_minus1;
        Get_UE (sps_num_subpics_minus1,                         "sps_num_subpics_minus1");
        if (sps_num_subpics_minus1>=600)
        {
            Trusted_IsNot("sps_num_subpics_minus1 not valid");
            RiskCalculationN++;
            RiskCalculationD++;
            BS_End();
            return; //Problem, not valid
        }
        if (sps_num_subpics_minus1)
        {
            Get_SB (sps_independent_subpics_flag,               "sps_independent_subpics_flag");
            Get_SB (sps_subpic_same_size_flag,                  "sps_subpic_same_size_flag");
            const bool  HasX=s.pic_width_max_in_luma_samples>CtbSizeY;
            const bool  HasY=s.pic_height_max_in_luma_samples>CtbSizeY;
            const int8u BitsX=Vvc_CeilLog2((int32u)(((int64u)s.pic_width_max_in_luma_samples +CtbSizeY-1)>>CtbLog2SizeY));
            const int8u BitsY=Vvc_CeilLog2((int32u)(((int64u)s.pic_height_max_in_luma_samples+CtbSizeY-1)>>CtbLog2SizeY));
            for (int32u i=0; i<=sps_num_subpics_minus1; i++)
            {
                Element_Begin1("Subpicture");
                if (!sps_subpic_same_size_flag || !i)
                {
                    if (i && HasX)
                        Skip_BS(BitsX,                          "sps_subpic_ctu_top_left_x");
                    if (i && HasY)
                        Skip_BS(BitsY,                          "sps_subpic_ctu_top_left_y");
                    if (i<sps_num_subpics_minus1 && HasX)
                        Skip_BS(BitsX,                          "sps_subpic_width_minus1");
                    if (i<sps_num_subpics_minus1 && HasY)
                        Skip_BS(BitsY,                          "sps_subpic_height_minus1");
                }
                if (!sps_independent_subpics_flag)
                {
                    Skip_SB(                                    "sps_subpic_treated_as_pic_flag");
                    Skip_SB(                                    "sps_loop_filter_across_subpic_enabled_flag");
                }
                Element_End0();
            }
        }
        Get_UE (sps_subpic_id_len_minus1,                       "sps_subpic_id_len_minus1");
        if (sps_subpic_id_len_minus1>15)
        {
            Trusted_IsNot("sps_subpic_id_len_minus1 not valid");
            RiskCalculationN++;
            RiskCalculationD++;
            BS_End();
            return; //Problem, not valid
        }
        TEST_SB_SKIP(                                           "sps_subpic_id_mapping_explicitly_signalled_flag");
            TEST_SB_SKIP(                                       "sps_subpic_id_mapping_present_flag");
                for (int32u i=0; i<=sps_num_subpics_minus1; i++)
                    Skip_BS(sps_subpic_id_len_minus1+1,         "sps_subpic_id");
            TEST_SB_END();
        TEST_SB_END();
    TEST_SB_END();
    int32u sps_bitdepth_minus8;
    Get_UE (sps_bitdepth_minus8,                                "sps_bitdepth_minus8");
    if (sps_bitdepth_minus8>8)
    {
        Trusted_IsNot("sps_bitdepth_minus8 not valid");
        RiskCalculationN++;
        RiskCalculationD++;
        BS_End();
        return; //Problem, not valid
    }
    s.bitdepth_minus8=(int8u)sps_bitdepth_minus8;
    Skip_SB(                                                    "sps_entropy_coding_sync_enabled_flag");
    Skip_SB(                                                    "sps_entry_point_offsets_present_flag");
    Get_S1 (4, s.log2_max_pic_order_cnt_lsb_minus4,             "sps_log2_max_pic_order_cnt_lsb_minus4");
    if (s.log2_max_pic_order_cnt_lsb_minus4>12)
    {
        Trusted_IsNot("sps_log2_max_pic_order_cnt_lsb_minus4 not valid");
        RiskCalculationN++;
        RiskCalculationD++;
        BS_End();
        return; //Problem, not valid
    }
    TEST_SB_GET (sps_poc_msb_cycle_flag,                        "sps_poc_msb_cycle_flag");
        Get_UE (sps_poc_msb_cycle_len_minus1,                   "sps_poc_msb_cycle_len_minus1");
    TEST_SB_END();
    if (sps_poc_msb_cycle_len_minus1>(int32u)(27-s.log2_max_pic_order_cnt_lsb_minus4))
    {
        Trusted_IsNot("sps_poc_msb_cycle_len_minus1 not valid");
        RiskCalculationN++;
        RiskCalculationD++;
        BS_End();
        return; //Problem, not valid
    }
    if (sps_poc_msb_cycle_flag)
        s.poc_msb_cycle_len=(int8u)(sps_poc_msb_cycle_len_minus1+1);
    Get_S1 (2, sps_num_extra_ph_bytes,                          "sps_num_extra_ph_bytes");
    for (int8u i=0; i<sps_num_extra_ph_bytes*8; i++)
    {
        bool sps_extra_ph_bit_present_flag;
        Get_SB (sps_extra_ph_bit_present_flag,                  "sps_extra_ph_bit_present_flag");
        if (sps_extra_ph_bit_present_flag)
            s.NumExtraPhBits++;
    }
    Get_S1 (2, sps_num_extra_sh_bytes,                          "sps_num_extra_sh_bytes");
    for (int8u i=0; i<sps_num_extra_sh_bytes*8; i++)
        Skip_SB(                                                "sps_extra_sh_bit_present_flag");
    if (s.ptl_dpb_hrd_params_present_flag)
    {
        bool sps_sublayer_dpb_params_flag=false;
        if (sps_max_sublayers_minus1)
            Get_SB (sps_sublayer_dpb_params_flag,               "sps_sublayer_dpb_params_flag");
        s.dpb_max_num_reorder_pics=dpb_parameters(sps_max_sublayers_minus1, sps_sublayer_dpb_params_flag);
    }
    Skip_UE(                                                    "sps_log2_min_luma_coding_block_size_minus2");
    Skip_SB(                                                    "sps_partition_constraints_override_enabled_flag");
    Skip_UE(                                                    "sps_log2_diff_min_qt_min_cb_intra_slice_luma");
    int32u sps_max_mtt_hierarchy_depth;
    Get_UE (sps_max_mtt_hierarchy_depth,                        "sps_max_mtt_hierarchy_depth_intra_slice_luma");
    if (sps_max_mtt_hierarchy_depth)
    {
        Skip_UE(                                                "sps_log2_diff_max_bt_min_qt_intra_slice_luma");
        Skip_UE(                                                "sps_log2_diff_max_tt_min_qt_intra_slice_luma");
    }
    if (s.chroma_format_idc)
        Get_SB (sps_qtbtt_dual_tree_intra_flag,                 "sps_qtbtt_dual_tree_intra_flag");
    if (sps_qtbtt_dual_tree_intra_flag)
    {
        Skip_UE(                                                "sps_log2_diff_min_qt_min_cb_intra_slice_chroma");
        Get_UE (sps_max_mtt_hierarchy_depth,                    "sps_max_mtt_hierarchy_depth_intra_slice_chroma");
        if (sps_max_mtt_hierarchy_depth)
        {
            Skip_UE(                                            "sps_log2_diff_max_bt_min_qt_intra_slice_chroma");
            Skip_UE(                                            "sps_log2_diff_max_tt_min_qt_intra_slice_chroma");
        }
    }
    Skip_UE(                                                    "sps_log2_diff_min_qt_min_cb_inter_slice");
    Get_UE (sps_max_mtt_hierarchy_depth,                        "sps_max_mtt_hierarchy_depth_inter_slice");
    if (sps_max_mtt_hierarchy_depth)
    {
        Skip_UE(                                                "sps_log2_diff_max_bt_min_qt_inter_slice");
        Skip_UE(                                                "sps_log2_diff_max_tt_min_qt_inter_slice");
    }
    if (CtbSizeY>32)
        Get_SB (sps_max_luma_transform_size_64_flag,            "sps_max_luma_transform_size_64_flag");
    TEST_SB_GET (sps_transform_skip_enabled_flag,               "sps_transform_skip_enabled_flag");
        Skip_UE(                                                "sps_log2_transform_skip_max_size_minus2");
        Skip_SB(                                                "sps_bdpcm_enabled_flag");
    TEST_SB_END();
    TEST_SB_SKIP(                                               "sps_mts_enabled_flag");
        Skip_SB(                                                "sps_explicit_mts_intra_enabled_flag");
        Skip_SB(                                                "sps_explicit_mts_inter_enabled_flag");
    TEST_SB_END();
    Get_SB (sps_lfnst_enabled_flag,                             "sps_lfnst_enabled_flag");
    if (s.chroma_format_idc)
    {
        bool sps_joint_cbcr_enabled_flag, sps_same_qp_table_for_chroma_flag;
        Get_SB (sps_joint_cbcr_enabled_flag,                    "sps_joint_cbcr_enabled_flag");
        Get_SB (sps_same_qp_table_for_chroma_flag,              "sps_same_qp_table_for_chroma_flag");
        const int8u numQpTables=sps_same_qp_table_for_chroma_flag?1:(sps_joint_cbcr_enabled_flag?3:2);
        for (int8u i=0; i<numQpTables; i++)
        {
            Element_Begin1("QP table");
            int32u sps_num_points_in_qp_table_minus1;
            Skip_SE(                                            "sps_qp_table_start_minus26");
            Get_UE (sps_num_points_in_qp_table_minus1,          "sps_num_points_in_qp_table_minus1");
            Loop_CheckValue_BS(sps_num_points_in_qp_table_minus1, 2, "sps_num_points_in_qp_table_minus1");
            for (int32u j=0; j<=sps_num_points_in_qp_table_minus1; j++)
            {
                Skip_UE(                                        "sps_delta_qp_in_val_minus1");
                Skip_UE(                                        "sps_delta_qp_diff_val");
            }
            Element_End0();
        }
    }
    Skip_SB(                                                    "sps_sao_enabled_flag");
    Get_SB (sps_alf_enabled_flag,                               "sps_alf_enabled_flag");
    if (sps_alf_enabled_flag && s.chroma_format_idc)
        Skip_SB(                                                "sps_ccalf_enabled_flag");
    Skip_SB(                                                    "sps_lmcs_enabled_flag");
    Get_SB (sps_weighted_pred_flag,                             "sps_weighted_pred_flag");
    Get_SB (sps_weighted_bipred_flag,                           "sps_weighted_bipred_flag");
    Get_SB (sps_long_term_ref_pics_flag,                        "sps_long_term_ref_pics_flag");
    if (s.video_parameter_set_id)
        Get_SB (sps_inter_layer_prediction_enabled_flag,        "sps_inter_layer_prediction_enabled_flag");
    Skip_SB(                                                    "sps_idr_rpl_present_flag");
    Get_SB (sps_rpl1_same_as_rpl0_flag,                         "sps_rpl1_same_as_rpl0_flag");
    for (int8u i=0; i<(sps_rpl1_same_as_rpl0_flag?1:2); i++)
    {
        int32u sps_num_ref_pic_lists;
        Get_UE (sps_num_ref_pic_lists,                          "sps_num_ref_pic_lists");
        Loop_CheckValue_BS(sps_num_ref_pic_lists, 1, "sps_num_ref_pic_lists");
        for (int32u j=0; j<sps_num_ref_pic_lists; j++)
            ref_pic_list_struct(sps_long_term_ref_pics_flag, sps_inter_layer_prediction_enabled_flag, sps_weighted_pred_flag || sps_weighted_bipred_flag, s.log2_max_pic_order_cnt_lsb_minus4+4);
    }
    Skip_SB(                                                    "sps_ref_wraparound_enabled_flag");
    TEST_SB_SKIP(                                               "sps_temporal_mvp_enabled_flag");
        Skip_SB(                                                "sps_sbtmvp_enabled_flag");
    TEST_SB_END();
    Get_SB (sps_amvr_enabled_flag,                              "sps_amvr_enabled_flag");
    TEST_SB_SKIP(                                               "sps_bdof_enabled_flag");
        Skip_SB(                                                "sps_bdof_control_present_in_ph_flag");
    TEST_SB_END();
    Skip_SB(                                                    "sps_smvd_enabled_flag");
    TEST_SB_SKIP(                                               "sps_dmvr_enabled_flag");
        Skip_SB(                                                "sps_dmvr_control_present_in_ph_flag");
    TEST_SB_END();
    TEST_SB_SKIP(                                               "sps_mmvd_enabled_flag");
        Skip_SB(                                                "sps_mmvd_fullpel_only_enabled_flag");
    TEST_SB_END();
    Get_UE (sps_six_minus_max_num_merge_cand,                   "sps_six_minus_max_num_merge_cand");
    if (sps_six_minus_max_num_merge_cand>5)
    {
        Trusted_IsNot("sps_six_minus_max_num_merge_cand not valid");
        RiskCalculationN++;
        RiskCalculationD++;
        BS_End();
        return; //Problem, not valid
    }
    const int32u MaxNumMergeCand=6-sps_six_minus_max_num_merge_cand;
    Skip_SB(                                                    "sps_sbt_enabled_flag");
    TEST_SB_SKIP(                                               "sps_affine_enabled_flag");
        Skip_UE(                                                "sps_five_minus_max_num_subblock_merge_cand");
        Skip_SB(                                                "sps_6param_affine_enabled_flag");
        if (sps_amvr_enabled_flag)
            Skip_SB(                                            "sps_affine_amvr_enabled_flag");
        TEST_SB_SKIP(                                           "sps_affine_prof_enabled_flag");
            Skip_SB(                                            "sps_prof_control_present_in_ph_flag");
        TEST_SB_END();
    TEST_SB_END();
    Skip_SB(                                                    "sps_bcw_enabled_flag");
    Skip_SB(                                                    "sps_ciip_enabled_flag");
    if (MaxNumMergeCand>=2)
    {
        TEST_SB_SKIP(                                           "sps_gpm_enabled_flag");
            if (MaxNumMergeCand>=3)
                Skip_UE(                                        "sps_max_num_merge_cand_minus_max_num_gpm_cand");
        TEST_SB_END();
    }
    Skip_UE(                                                    "sps_log2_parallel_merge_level_minus2");
    Skip_SB(                                                    "sps_isp_enabled_flag");
    Skip_SB(                                                    "sps_mrl_enabled_flag");
    Skip_SB(                                                    "sps_mip_enabled_flag");
    if (s.chroma_format_idc)
        Skip_SB(                                                "sps_cclm_enabled_flag");
    if (s.chroma_format_idc==1)
    {
        Skip_SB(                                                "sps_chroma_horizontal_collocated_flag");
        Skip_SB(                                                "sps_chroma_vertical_collocated_flag");
    }
    Get_SB (sps_palette_enabled_flag,                           "sps_palette_enabled_flag");
    if (s.chroma_format_idc==3 && !sps_max_luma_transform_size_64_flag)
        Get_SB (sps_act_enabled_flag,                           "sps_act_enabled_flag");
    if (sps_transform_skip_enabled_flag || sps_palette_enabled_flag)
        Skip_UE(                                                "sps_min_qp_prime_ts");
    TEST_SB_SKIP(                                               "sps_ibc_enabled_flag");
        Skip_UE(                                                "sps_six_minus_max_num_ibc_merge_cand");
    TEST_SB_END();
    TEST_SB_SKIP(                                               "sps_ladf_enabled_flag");
        int8u sps_num_ladf_intervals_minus2;
        Get_S1 (2, sps_num_ladf_intervals_minus2,               "sps_num_ladf_intervals_minus2");
        Skip_SE(                                                "sps_ladf_lowest_interval_qp_offset");
        for (int8u i=0; i<sps_num_ladf_intervals_minus2+1; i++)
        {
            Skip_SE(                                            "sps_ladf_qp_offset");
            Skip_UE(                                            "sps_ladf_delta_threshold_minus1");
        }
    TEST_SB_END();
    Get_SB (sps_explicit_scaling_list_enabled_flag,             "sps_explicit_scaling_list_enabled_flag");
    if (sps_lfnst_enabled_flag && sps_explicit_scaling_list_enabled_flag)
        Skip_SB(                                                "sps_scaling_matrix_for_lfnst_disabled_flag");
    if (sps_act_enabled_flag && sps_explicit_scaling_list_enabled_flag)
    {
        TEST_SB_SKIP(                                           "sps_scaling_matrix_for_alternative_colour_space_disabled_flag");
            Skip_SB(                                            "sps_scaling_matrix_designated_colour_space_flag");
        TEST_SB_END();
    }
    Skip_SB(                                                    "sps_dep_quant_enabled_flag");
    Skip_SB(                                                    "sps_sign_data_hiding_enabled_flag");
    TEST_SB_SKIP(                                               "sps_virtual_boundaries_enabled_flag");
        TEST_SB_SKIP(                                           "sps_virtual_boundaries_present_flag");
            int32u sps_num_virtual_boundaries;
            Get_UE (sps_num_virtual_boundaries,                 "sps_num_ver_virtual_boundaries");
            Loop_CheckValue_BS(sps_num_virtual_boundaries, 1, "sps_num_ver_virtual_boundaries");
            for (int32u i=0; i<sps_num_virtual_boundaries; i++)
                Skip_UE(                                        "sps_virtual_boundary_pos_x_minus1");
            Get_UE (sps_num_virtual_boundaries,                 "sps_num_hor_virtual_boundaries");
            Loop_CheckValue_BS(sps_num_virtual_boundaries, 1, "sps_num_hor_virtual_boundaries");
            for (int32u i=0; i<sps_num_virtual_boundaries; i++)
                Skip_UE(                                        "sps_virtual_boundary_pos_y_minus1");
        TEST_SB_END();
    TEST_SB_END();
    if (s.ptl_dpb_hrd_params_present_flag)
    {
        TEST_SB_GET (s.timing_hrd_params_present_flag,          "sps_timing_hrd_params_present_flag");
            bool sps_sublayer_cpb_params_present_flag=false;
            general_timing_hrd_parameters(s.hrd_parameters);
            if (sps_max_sublayers_minus1)
                Get_SB (sps_sublayer_cpb_params_present_flag,   "sps_sublayer_cpb_params_present_flag");
            ols_timing_hrd_parameters(s.hrd_parameters, sps_sublayer_cpb_params_present_flag?0:sps_max_sublayers_minus1, sps_max_sublayers_minus1);
        TEST_SB_END();
    }
    Get_SB (s.field_seq_flag,                                   "sps_field_seq_flag");
    TEST_SB_GET (s.vui_parameters_present_flag,                 "sps_vui_parameters_present_flag");
        int32u sps_vui_payload_size_minus1;
        Get_UE (sps_vui_payload_size_minus1,                    "sps_vui_payload_size_minus1");
        while (Data_BS_Remain_Exact()%8)
            Mark_0();
        if (sps_vui_payload_size_minus1>=1024)
            Trusted_IsNot("sps_vui_payload_size_minus1 not valid");
        else
            vui_parameters(s.vui_parameters, sps_vui_payload_size_minus1+1);
    TEST_SB_END();
    TEST_SB_SKIP(                                               "sps_extension_flag");
        bool sps_range_extension_flag;
        Get_SB (sps_range_extension_flag,                       "sps_range_extension_flag");
        Get_S1 (7, sps_extension_7bits,                         "sps_extension_7bits");
        if (sps_range_extension_flag)
        {
            Element_Begin1("sps_range_extension");
            Skip_SB(                                            "sps_extended_precision_flag");
            if (sps_transform_skip_enabled_flag)
                Skip_SB(                                        "sps_ts_residual_coding_rice_present_in_sh_flag");
            Skip_SB(                                            "sps_rrc_rice_extension_flag");
            Skip_SB(                                            "sps_persistent_rice_adaptation_enabled_flag");
            Skip_SB(                                            "sps_reverse_last_sig_coeff_enabled_flag");
            Element_End0();
        }
    TEST_SB_END();
    if (sps_extension_7bits)
        Skip_BS(Data_BS_Remain(),                               "sps_extension_data");
    else
        rbsp_trailing_bits();
    BS_End();

    FILLING_BEGIN_PRECISE();
        //Creating Data
        s.nuh_layer_id=nuh_layer_id;
        if (sps_seq_parameter_set_id>=seq_parameter_sets.size())
            seq_parameter_sets.resize(sps_seq_parameter_set_id+1);
        seq_parameter_sets[sps_seq_parameter_set_id]=std::move(Data_Item_New);

        //NextCode
        NextCode_Clear();
        NextCode_Add(16);

        //Autorisation of other streams
        Streams[16].Searching_Payload=true; //pic_parameter_set
        Streams[17].Searching_Payload=true; //adaptation_parameter_set
        Streams[18].Searching_Payload=true; //adaptation_parameter_set
        Streams[21].Searching_Payload=true; //end_of_seq
        Streams[22].Searching_Payload=true; //end_of_bitstream
        Streams[25].Searching_Payload=true; //filler_data
    FILLING_END();
}

//---------------------------------------------------------------------------
// Packet "16"
void File_Vvc::pic_parameter_set()
{
    Element_Name("pic_parameter_set");

    //Parsing
    std::unique_ptr<pic_parameter_set_struct> Data_Item_New(new pic_parameter_set_struct);
    auto& p=*Data_Item_New;
    int8u pps_pic_parameter_set_id;
    BS_Begin_EmulationPrevention();
    Get_S1 (6, pps_pic_parameter_set_id,                        "pps_pic_parameter_set_id");
    Get_S1 (4, p.seq_parameter_set_id,                          "pps_seq_parameter_set_id");
    if (p.seq_parameter_set_id>=seq_parameter_sets.size() || !seq_parameter_sets[p.seq_parameter_set_id])
    {
        //Not yet present
        Skip_BS(Data_BS_Remain(),                               "Data (seq_parameter_set is missing)");
        BS_End();
        RiskCalculationN++;
        RiskCalculationD++;
        return;
    }
    Skip_SB(                                                    "pps_mixed_nalu_types_in_pic_flag");
    Get_UE (p.pic_width_in_luma_samples,                        "pps_pic_width_in_luma_samples");
    Get_UE (p.pic_height_in_luma_samples,                       "pps_pic_height_in_luma_samples");
    const auto& s=*seq_parameter_sets[p.seq_parameter_set_id];
    if (!p.pic_width_in_luma_samples || p.pic_width_in_luma_samples>s.pic_width_max_in_luma_samples
     || !p.pic_height_in_luma_samples || p.pic_height_in_luma_samples>s.pic_height_max_in_luma_samples)
        Trusted_IsNot("Picture size not valid");
    TEST_SB_SKIP(                                               "pps_conformance_window_flag");
        Skip_UE(                                                "pps_conf_win_left_offset");
        Skip_UE(                                                "pps_conf_win_right_offset");
        Skip_UE(                                                "pps_conf_win_top_offset");
        Skip_UE(                                                "pps_conf_win_bottom_offset");
    TEST_SB_END();
    BS_End();
    Skip_XX(Element_Size-Element_Offset,                        "(Not parsed)");

    FILLING_BEGIN_PRECISE();
        //Creating Data
        if (pps_pic_parameter_set_id>=pic_parameter_sets.size())
            pic_parameter_sets.resize(pps_pic_parameter_set_id+1);
        pic_parameter_sets[pps_pic_parameter_set_id]=std::move(Data_Item_New);

        //NextCode
        NextCode_Clear();

        //Autorisation of other streams
        Streams[ 0].Searching_Payload=true; //slice_layer
        Streams[ 1].Searching_Payload=true; //slice_layer
        Streams[ 2].Searching_Payload=true; //slice_layer
        Streams[ 3].Searching_Payload=true; //slice_layer
        Streams[ 7].Searching_Payload=true; //slice_layer
        Streams[ 8].Searching_Payload=true; //slice_layer
        Streams[ 9].Searching_Payload=true; //slice_layer
        Streams[10].Searching_Payload=true; //slice_layer
        Streams[19].Searching_Payload=true; //picture_header
        Streams[24].Searching_Payload=true; //sei
    FILLING_ELSE();
        RiskCalculationN++;
    FILLING_END();
    RiskCalculationD++;
}

//---------------------------------------------------------------------------
// Packets "17" and "18"
void File_Vvc::adaptation_parameter_set()
{
    Element_Name("adaptation_parameter_set");

    //Parsing
    BS_Begin_EmulationPrevention();
    Info_S1(3, aps_params_type,                                 "aps_params_type"); Param_Info1(Vvc_aps_params_type(aps_params_type));
    Skip_S1(5,                                                  "aps_adaptation_parameter_set_id");
    Skip_SB(                                                    "aps_chroma_present_flag");
    BS_End();
    Skip_XX(Element_Size-Element_Offset,                        "(Not parsed)");
}

//---------------------------------------------------------------------------
// Packet "19"
void File_Vvc::picture_header()
{
    Element_Name("picture_header");

    //Parsing
    BS_Begin_EmulationPrevention();
    PictureHeader_IsValid=picture_header_structure();
    BS_End();
    Skip_XX(Element_Size-Element_Offset,                        "(Not parsed)");

    FILLING_BEGIN();
        PictureHeader_IsPending=true;
    FILLING_END();
}

//---------------------------------------------------------------------------
// Packet "20"
void File_Vvc::access_unit_delimiter()
{
    Element_Name("access_unit_delimiter");

    //Parsing
    BS_Begin_EmulationPrevention();
    Skip_SB(                                                    "aud_irap_or_gdr_flag");
    Info_S1(3, aud_pic_type,                                    "aud_pic_type"); Param_Info1(Vvc_aud_pic_type(aud_pic_type));
    rbsp_trailing_bits();
    BS_End();
}

//---------------------------------------------------------------------------
// Packet "21"
void File_Vvc::end_of_seq()
{
    Element_Name("end_of_seq");

    #if defined(MEDIAINFO_T35_YES)
        prevPicOrderCntLsb=(int32u)-1;
    #endif //defined(MEDIAINFO_T35_YES)
}

//---------------------------------------------------------------------------
// Packet "22"
void File_Vvc::end_of_bitstream()
{
    Element_Name("end_of_bitstream");

    #if defined(MEDIAINFO_T35_YES)
        prevPicOrderCntLsb=(int32u)-1;
    #endif //defined(MEDIAINFO_T35_YES)
}

//---------------------------------------------------------------------------
// Packets "23" and "24"
void File_Vvc::sei()
{
    Element_Name("sei");

    //Parsing
    for (;;)
    {
        Skip_EmulationPrevention(); //Not counted in the RBSP bytes, e.g. after the last payload
        if (Element_Offset+1>=Element_Size)
            break;
        Element_Begin1("sei message");
            sei_message();
        Element_End0();
    }
    BS_Begin_EmulationPrevention();
    rbsp_trailing_bits();
    BS_End();

    FILLING_BEGIN_PRECISE();
    FILLING_ELSE();
        RiskCalculationN++;
    FILLING_END();
    RiskCalculationD++;
}

//---------------------------------------------------------------------------
void File_Vvc::sei_message()
{
    //Parsing
    int32u payloadType, payloadSize;
    sei_message_header(payloadType, payloadSize);

    //Payload in the raw bytes, emulation_prevention_three_byte included
    int64u EmulationPrevention_Count;
    int64u RawSize=EmulationPrevention_RawSize(payloadSize, EmulationPrevention_Count);
    if (RawSize==(int64u)-1)
    {
        Trusted_IsNot("Wrong size");
        Skip_XX(Element_Size-Element_Offset,                    "unknown");
        return;
    }
    int64u Element_Offset_Save=Element_Offset+RawSize;
    int64u Element_Size_Save=Element_Size;
    Element_Size=Element_Offset_Save;

    //Payloads read as bytes (and given to other parsers) are parsed from a copy without emulation_prevention_three_byte, if they contain some
    bool Unescape=false;
    if (EmulationPrevention_Count)
        switch (payloadType)
        {
            case   4 :
            case   5 :
            case 137 :
            case 144 :
            case 147 :
            case 148 :   Unescape=true; break;
            default  :   ; //Read with BS_Begin_EmulationPrevention(), or skipped
        }
    if (Unescape)
        Element_Unescape_Begin(RawSize);
    switch (payloadType)
    {
        case   4 :   sei_message_user_data_registered_itu_t_t35(); break;
        case   5 :   sei_message_user_data_unregistered(payloadSize); break;
        case 137 :   sei_message_mastering_display_colour_volume(); break;
        case 144 :   sei_message_light_level(); break;
        case 147 :   sei_alternative_transfer_characteristics(); break;
        case 148 :   sei_ambient_viewing_environment(); break;
        case 168 :   sei_message_frame_field_information(); break;
        default :
                    Element_Info1("unknown");
                    Skip_XX(Element_Size-Element_Offset,        "data");
    }
    if (Unescape)
        Element_Unescape_End();
    else
        Element_Offset=Element_Offset_Save; //Positionning in the right place.
    Element_Size=Element_Size_Save; //Positionning in the right place.
}

//---------------------------------------------------------------------------
// SEI - 4
void File_Vvc::sei_message_user_data_registered_itu_t_t35()
{
    Element_Info1("user_data_registered_itu_t_t35");

    #if defined(MEDIAINFO_T35_YES)
        //Aspect ratio, for the Active Format Description
        int8u aspect_ratio_FromContainer=(int8u)-1;
        const auto DAR=DisplayAspectRatio();
        if (DAR>=4.0/3.0*0.95 && DAR<4.0/3.0*1.05) aspect_ratio_FromContainer=0; //4/3
        if (DAR>=16.0/9.0*0.95 && DAR<16.0/9.0*1.05) aspect_ratio_FromContainer=1; //16/9

        //Parsing
        T35_Parser_Init();
        T35_Parser->aspect_ratio_FromContainer=aspect_ratio_FromContainer;
        Open_Buffer_Continue(T35_Parser);
        Merge_Conformance(*T35_Parser);
        #if defined(MEDIAINFO_DTVCCTRANSPORT_YES)
            if (T35_Parser->GA94_03_IsPresent)
            {
                GA94_03_IsPresent=true;
                MustExtendParsingDuration=true;
                Buffer_TotalBytes_Fill_Max=(int64u)-1; //Disabling this feature for this format, this is done in the parser
                if (Config->ParseSpeed>=0.3 && Frame_Count_Valid<512)
                    Frame_Count_Valid=512; //Captions may start later, same count of frames as for AVC
            }
        #endif //defined(MEDIAINFO_DTVCCTRANSPORT_YES)
    #else //defined(MEDIAINFO_T35_YES)
        Skip_XX(Element_Size-Element_Offset,                    "data");
    #endif //defined(MEDIAINFO_T35_YES)
}

//---------------------------------------------------------------------------
// SEI - 5
void File_Vvc::sei_message_user_data_unregistered(int32u payloadSize)
{
    Element_Info1("user_data_unregistered");

    //Parsing
    if (payloadSize<16)
    {
        Trusted_IsNot("Wrong size");
        Skip_XX(Element_Size-Element_Offset,                    "data");
        return;
    }
    Skip_UUID(                                                  "uuid_iso_iec_11578");
    Skip_XX(payloadSize-16,                                     "data");
}

//---------------------------------------------------------------------------
// SEI - 168
void File_Vvc::sei_message_frame_field_information()
{
    Element_Info1("frame_field_information");

    //Parsing
    frame_field_info_struct f;
    BS_Begin_EmulationPrevention();
    TESTELSE_SB_GET (f.field_pic_flag,                          "ffi_field_pic_flag");
        Get_SB (f.bottom_field_flag,                            "ffi_bottom_field_flag");
        TEST_SB_GET (f.pairing_indicated_flag,                  "ffi_pairing_indicated_flag");
            Get_SB (f.paired_with_next_field_flag,              "ffi_paired_with_next_field_flag");
        TEST_SB_END();
    TESTELSE_SB_ELSE(                                           "ffi_field_pic_flag");
        TEST_SB_GET (f.display_fields_from_frame_flag,          "ffi_display_fields_from_frame_flag");
            Get_SB (f.top_field_first_flag,                     "ffi_top_field_first_flag");
        TEST_SB_END();
        Skip_S1(8,                                              "ffi_display_elemental_periods_minus1");
    TESTELSE_SB_END();
    Get_S1 (2, f.source_scan_type,                              "ffi_source_scan_type"); Param_Info1(Vvc_source_scan_type(f.source_scan_type));
    Skip_SB(                                                    "ffi_duplicate_flag");
    BS_End();

    FILLING_BEGIN();
        f.IsSet=true;
        FrameFieldInfo_Pending=f;
    FILLING_END();
}

//---------------------------------------------------------------------------
// Packet "25"
void File_Vvc::filler_data()
{
    Element_Name("filler_data");

    //Parsing
    Skip_XX(Element_Size,                                       "ff_bytes");
}

//***************************************************************************
// SubElements
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Vvc::picture_header_structure()
{
    Element_Begin1("picture_header_structure");

    //Parsing
    int32u ph_pic_parameter_set_id;
    bool   ph_gdr_or_irap_pic_flag, ph_gdr_pic_flag=false;
    PictureHeader=picture_header_struct();
    Get_SB (   ph_gdr_or_irap_pic_flag,                         "ph_gdr_or_irap_pic_flag");
    Get_SB (   PictureHeader.non_ref_pic_flag,                  "ph_non_ref_pic_flag");
    if (ph_gdr_or_irap_pic_flag)
        Get_SB (ph_gdr_pic_flag,                                "ph_gdr_pic_flag");
    TEST_SB_SKIP(                                               "ph_inter_slice_allowed_flag");
        Skip_SB(                                                "ph_intra_slice_allowed_flag");
    TEST_SB_END();
    Get_UE (   ph_pic_parameter_set_id,                         "ph_pic_parameter_set_id");
    const pic_parameter_set_struct* pic_parameter_set_Item=ph_pic_parameter_set_id<pic_parameter_sets.size()?pic_parameter_sets[ph_pic_parameter_set_id].get():nullptr;
    const seq_parameter_set_struct* seq_parameter_set_Item=pic_parameter_set_Item && pic_parameter_set_Item->seq_parameter_set_id<seq_parameter_sets.size()?seq_parameter_sets[pic_parameter_set_Item->seq_parameter_set_id].get():nullptr;
    if (!seq_parameter_set_Item)
    {
        //Not yet present
        RiskCalculationN++;
        RiskCalculationD++;
        Skip_BS(Data_BS_Remain(),                               "Data (pic_parameter_set is missing)");
        Element_End0();
        return false;
    }
    PictureHeader.seq_parameter_set_id=pic_parameter_set_Item->seq_parameter_set_id;
    Get_S4 (seq_parameter_set_Item->log2_max_pic_order_cnt_lsb_minus4+4, PictureHeader.pic_order_cnt_lsb, "ph_pic_order_cnt_lsb");
    if (ph_gdr_pic_flag)
        Skip_UE(                                                "ph_recovery_poc_cnt");
    for (int8u i=0; i<seq_parameter_set_Item->NumExtraPhBits; i++)
        Skip_SB(                                                "ph_extra_bit");
    if (seq_parameter_set_Item->poc_msb_cycle_len)
    {
        TEST_SB_GET (PictureHeader.poc_msb_cycle_present_flag,  "ph_poc_msb_cycle_present_flag");
            Get_S4 (seq_parameter_set_Item->poc_msb_cycle_len, PictureHeader.poc_msb_cycle_val, "ph_poc_msb_cycle_val");
        TEST_SB_END();
    }

    Element_End0();
    return true;
}

//---------------------------------------------------------------------------
void File_Vvc::profile_tier_level(profile_tier_level_struct& p, bool profileTierPresentFlag, int8u MaxNumSubLayersMinus1)
{
    Element_Begin1("profile_tier_level");

    //Parsing
    std::vector<bool> ptl_sublayer_level_present_flags;
    if (profileTierPresentFlag)
    {
        Get_S1 (7, p.profile_idc,                               "general_profile_idc"); Param_Info1(Vvc_profile_idc(p.profile_idc));
        Get_SB (   p.tier_flag,                                 "general_tier_flag"); Param_Info1(Vvc_tier_flag(p.tier_flag));
    }
    Get_S1 (8, p.level_idc,                                     "general_level_idc"); Param_Info1(Vvc_level_idc(p.level_idc));
    Get_SB (   p.frame_only_constraint_flag,                    "ptl_frame_only_constraint_flag");
    Get_SB (   p.multilayer_enabled_flag,                       "ptl_multilayer_enabled_flag");
    if (profileTierPresentFlag)
        general_constraints_info();
    for (int8u i=0; i<MaxNumSubLayersMinus1; i++)
    {
        bool ptl_sublayer_level_present_flag;
        Get_SB (ptl_sublayer_level_present_flag,                "ptl_sublayer_level_present_flag");
        ptl_sublayer_level_present_flags.push_back(ptl_sublayer_level_present_flag);
    }
    while (Data_BS_Remain_Exact()%8)
        Skip_SB(                                                "ptl_reserved_zero_bit");
    for (const auto ptl_sublayer_level_present_flag : ptl_sublayer_level_present_flags)
        if (ptl_sublayer_level_present_flag)
            Skip_S1(8,                                          "sublayer_level_idc");
    if (profileTierPresentFlag)
    {
        int8u ptl_num_sub_profiles;
        Get_S1 (8, ptl_num_sub_profiles,                        "ptl_num_sub_profiles");
        Loop_CheckValue_BS(ptl_num_sub_profiles, 32, "ptl_num_sub_profiles");
        for (int8u i=0; i<ptl_num_sub_profiles; i++)
            Skip_S4(32,                                         "general_sub_profile_idc");
    }

    Element_End0();
}

//---------------------------------------------------------------------------
void File_Vvc::general_constraints_info()
{
    Element_Begin1("general_constraints_info");

    //Parsing
    TEST_SB_SKIP(                                               "gci_present_flag");
        int8u gci_num_additional_bits;
        Skip_SB(                                                "gci_intra_only_constraint_flag");
        Skip_SB(                                                "gci_all_layers_independent_constraint_flag");
        Skip_SB(                                                "gci_one_au_only_constraint_flag");
        Skip_S1(4,                                              "gci_sixteen_minus_max_bitdepth_constraint_idc");
        Skip_S1(2,                                              "gci_three_minus_max_chroma_format_constraint_idc");
        Skip_SB(                                                "gci_no_mixed_nalu_types_in_pic_constraint_flag");
        Skip_SB(                                                "gci_no_trail_constraint_flag");
        Skip_SB(                                                "gci_no_stsa_constraint_flag");
        Skip_SB(                                                "gci_no_rasl_constraint_flag");
        Skip_SB(                                                "gci_no_radl_constraint_flag");
        Skip_SB(                                                "gci_no_idr_constraint_flag");
        Skip_SB(                                                "gci_no_cra_constraint_flag");
        Skip_SB(                                                "gci_no_gdr_constraint_flag");
        Skip_SB(                                                "gci_no_aps_constraint_flag");
        Skip_SB(                                                "gci_no_idr_rpl_constraint_flag");
        Skip_SB(                                                "gci_one_tile_per_pic_constraint_flag");
        Skip_SB(                                                "gci_pic_header_in_slice_header_constraint_flag");
        Skip_SB(                                                "gci_one_slice_per_pic_constraint_flag");
        Skip_SB(                                                "gci_no_rectangular_slice_constraint_flag");
        Skip_SB(                                                "gci_one_slice_per_subpic_constraint_flag");
        Skip_SB(                                                "gci_no_subpic_info_constraint_flag");
        Skip_S1(2,                                              "gci_three_minus_max_log2_ctu_size_constraint_idc");
        Skip_SB(                                                "gci_no_partition_constraints_override_constraint_flag");
        Skip_SB(                                                "gci_no_mtt_constraint_flag");
        Skip_SB(                                                "gci_no_qtbtt_dual_tree_intra_constraint_flag");
        Skip_SB(                                                "gci_no_palette_constraint_flag");
        Skip_SB(                                                "gci_no_ibc_constraint_flag");
        Skip_SB(                                                "gci_no_isp_constraint_flag");
        Skip_SB(                                                "gci_no_mrl_constraint_flag");
        Skip_SB(                                                "gci_no_mip_constraint_flag");
        Skip_SB(                                                "gci_no_cclm_constraint_flag");
        Skip_SB(                                                "gci_no_ref_pic_resampling_constraint_flag");
        Skip_SB(                                                "gci_no_res_change_in_clvs_constraint_flag");
        Skip_SB(                                                "gci_no_weighted_prediction_constraint_flag");
        Skip_SB(                                                "gci_no_ref_wraparound_constraint_flag");
        Skip_SB(                                                "gci_no_temporal_mvp_constraint_flag");
        Skip_SB(                                                "gci_no_sbtmvp_constraint_flag");
        Skip_SB(                                                "gci_no_amvr_constraint_flag");
        Skip_SB(                                                "gci_no_bdof_constraint_flag");
        Skip_SB(                                                "gci_no_smvd_constraint_flag");
        Skip_SB(                                                "gci_no_dmvr_constraint_flag");
        Skip_SB(                                                "gci_no_mmvd_constraint_flag");
        Skip_SB(                                                "gci_no_affine_motion_constraint_flag");
        Skip_SB(                                                "gci_no_prof_constraint_flag");
        Skip_SB(                                                "gci_no_bcw_constraint_flag");
        Skip_SB(                                                "gci_no_ciip_constraint_flag");
        Skip_SB(                                                "gci_no_gpm_constraint_flag");
        Skip_SB(                                                "gci_no_luma_transform_size_64_constraint_flag");
        Skip_SB(                                                "gci_no_transform_skip_constraint_flag");
        Skip_SB(                                                "gci_no_bdpcm_constraint_flag");
        Skip_SB(                                                "gci_no_mts_constraint_flag");
        Skip_SB(                                                "gci_no_lfnst_constraint_flag");
        Skip_SB(                                                "gci_no_joint_cbcr_constraint_flag");
        Skip_SB(                                                "gci_no_sbt_constraint_flag");
        Skip_SB(                                                "gci_no_act_constraint_flag");
        Skip_SB(                                                "gci_no_explicit_scaling_list_constraint_flag");
        Skip_SB(                                                "gci_no_dep_quant_constraint_flag");
        Skip_SB(                                                "gci_no_sign_data_hiding_constraint_flag");
        Skip_SB(                                                "gci_no_cu_qp_delta_constraint_flag");
        Skip_SB(                                                "gci_no_chroma_qp_offset_constraint_flag");
        Skip_SB(                                                "gci_no_sao_constraint_flag");
        Skip_SB(                                                "gci_no_alf_constraint_flag");
        Skip_SB(                                                "gci_no_ccalf_constraint_flag");
        Skip_SB(                                                "gci_no_lmcs_constraint_flag");
        Skip_SB(                                                "gci_no_ladf_constraint_flag");
        Skip_SB(                                                "gci_no_virtual_boundaries_constraint_flag");
        Get_S1 (8, gci_num_additional_bits,                     "gci_num_additional_bits");
        if (gci_num_additional_bits>5)
        {
            Skip_SB(                                            "gci_all_rap_pictures_constraint_flag");
            Skip_SB(                                            "gci_no_extended_precision_processing_constraint_flag");
            Skip_SB(                                            "gci_no_ts_residual_coding_rice_constraint_flag");
            Skip_SB(                                            "gci_no_rrc_rice_extension_constraint_flag");
            Skip_SB(                                            "gci_no_persistent_rice_adaptation_constraint_flag");
            Skip_SB(                                            "gci_no_reverse_last_sig_coeff_constraint_flag");
            gci_num_additional_bits-=6;
        }
        if (gci_num_additional_bits)
            Skip_BS(gci_num_additional_bits,                    "gci_reserved_bit");
    TEST_SB_END();
    while (Data_BS_Remain_Exact()%8)
        Mark_0();

    Element_End0();
}

//---------------------------------------------------------------------------
// Returns dpb_max_num_reorder_pics of the highest sub-layer
int32u File_Vvc::dpb_parameters(int8u MaxSubLayersMinus1, bool subLayerInfoFlag)
{
    Element_Begin1("dpb_parameters");

    //Parsing
    int32u dpb_max_num_reorder_pics=0;
    for (int8u i=(subLayerInfoFlag?0:MaxSubLayersMinus1); i<=MaxSubLayersMinus1; i++)
    {
        Element_Begin1("SubLayer");
        Skip_UE(                                                "dpb_max_dec_pic_buffering_minus1");
        Get_UE (dpb_max_num_reorder_pics,                       "dpb_max_num_reorder_pics");
        Skip_UE(                                                "dpb_max_latency_increase_plus1");
        Element_End0();
    }

    Element_End0();
    return dpb_max_num_reorder_pics;
}

//---------------------------------------------------------------------------
void File_Vvc::ref_pic_list_struct(bool long_term_ref_pics_flag, bool inter_layer_prediction_enabled_flag, bool weighted_pred_flag, int8u log2_max_pic_order_cnt_lsb)
{
    Element_Begin1("ref_pic_list_struct");

    //Parsing
    int32u num_ref_entries;
    bool   ltrp_in_header_flag=false;
    Get_UE (num_ref_entries,                                    "num_ref_entries");
    if (long_term_ref_pics_flag && num_ref_entries)
        Get_SB (ltrp_in_header_flag,                            "ltrp_in_header_flag");
    Loop_CheckValue_BS(num_ref_entries, 1, "num_ref_entries");
    for (int32u i=0; i<num_ref_entries; i++)
    {
        bool inter_layer_ref_pic_flag=false;
        if (inter_layer_prediction_enabled_flag)
            Get_SB (inter_layer_ref_pic_flag,                   "inter_layer_ref_pic_flag");
        if (inter_layer_ref_pic_flag)
        {
            Skip_UE(                                            "ilrp_idx");
            continue;
        }
        bool st_ref_pic_flag=true;
        if (long_term_ref_pics_flag)
            Get_SB (st_ref_pic_flag,                            "st_ref_pic_flag");
        if (st_ref_pic_flag)
        {
            int32u abs_delta_poc_st;
            Get_UE (abs_delta_poc_st,                           "abs_delta_poc_st");
            if (abs_delta_poc_st || !weighted_pred_flag || !i) //AbsDeltaPocSt is not 0
                Skip_SB(                                        "strp_entry_sign_flag");
        }
        else if (!ltrp_in_header_flag)
            Skip_BS(log2_max_pic_order_cnt_lsb,                 "rpls_poc_lsb_lt");
    }

    Element_End0();
}

//---------------------------------------------------------------------------
void File_Vvc::general_timing_hrd_parameters(hrd_parameters_struct& hrd)
{
    Element_Begin1("general_timing_hrd_parameters");

    //Parsing
    Get_S4 (32, hrd.num_units_in_tick,                          "num_units_in_tick");
    Get_S4 (32, hrd.time_scale,                                 "time_scale");
    Get_SB (    hrd.general_nal_hrd_params_present_flag,        "general_nal_hrd_params_present_flag");
    Get_SB (    hrd.general_vcl_hrd_params_present_flag,        "general_vcl_hrd_params_present_flag");
    if (hrd.general_nal_hrd_params_present_flag || hrd.general_vcl_hrd_params_present_flag)
    {
        Skip_SB(                                                "general_same_pic_timing_in_all_ols_flag");
        Get_SB (    hrd.general_du_hrd_params_present_flag,     "general_du_hrd_params_present_flag");
        if (hrd.general_du_hrd_params_present_flag)
            Skip_S1(8,                                          "tick_divisor_minus2");
        Get_S1 (4,  hrd.bit_rate_scale,                         "bit_rate_scale");
        Get_S1 (4,  hrd.cpb_size_scale,                         "cpb_size_scale");
        if (hrd.general_du_hrd_params_present_flag)
            Skip_S1(4,                                          "cpb_size_du_scale");
        Get_UE (    hrd.hrd_cpb_cnt_minus1,                     "hrd_cpb_cnt_minus1");
        if (hrd.hrd_cpb_cnt_minus1>31)
        {
            Trusted_IsNot("hrd_cpb_cnt_minus1 not valid");
            hrd.hrd_cpb_cnt_minus1=0;
        }
    }

    Element_End0();
}

//---------------------------------------------------------------------------
void File_Vvc::ols_timing_hrd_parameters(hrd_parameters_struct& hrd, int8u firstSubLayer, int8u MaxSubLayersVal)
{
    Element_Begin1("ols_timing_hrd_parameters");

    //Parsing
    for (int8u i=firstSubLayer; i<=MaxSubLayersVal && Element_IsOK(); i++)
    {
        Element_Begin1("SubLayer");
        bool fixed_pic_rate_general_flag;
        hrd.fixed_pic_rate_within_cvs_flag=true;
        Get_SB (fixed_pic_rate_general_flag,                    "fixed_pic_rate_general_flag");
        if (!fixed_pic_rate_general_flag)
            Get_SB (hrd.fixed_pic_rate_within_cvs_flag,         "fixed_pic_rate_within_cvs_flag");
        if (hrd.fixed_pic_rate_within_cvs_flag)
        {
            Get_UE (hrd.elemental_duration_in_tc_minus1,        "elemental_duration_in_tc_minus1");
            if (hrd.elemental_duration_in_tc_minus1>2047)
            {
                Trusted_IsNot("elemental_duration_in_tc_minus1 not valid");
                hrd.elemental_duration_in_tc_minus1=0;
            }
        }
        else if ((hrd.general_nal_hrd_params_present_flag || hrd.general_vcl_hrd_params_present_flag) && !hrd.hrd_cpb_cnt_minus1)
            Skip_SB(                                            "low_delay_hrd_flag");
        if (hrd.general_nal_hrd_params_present_flag)
            sublayer_hrd_parameters(hrd, hrd.NAL);
        if (hrd.general_vcl_hrd_params_present_flag)
            sublayer_hrd_parameters(hrd, hrd.VCL);
        Element_End0();
    }

    Element_End0();
}

//---------------------------------------------------------------------------
void File_Vvc::sublayer_hrd_parameters(const hrd_parameters_struct& hrd, std::vector<hrd_parameters_struct::sched_sel>& SchedSel)
{
    Element_Begin1("sublayer_hrd_parameters");

    //Parsing
    SchedSel.clear(); //From the previous sub-layer
    for (int32u SchedSelIdx=0; SchedSelIdx<=hrd.hrd_cpb_cnt_minus1; SchedSelIdx++)
    {
        Element_Begin1("ShedSel");
        int64u bit_rate_value, cpb_size_value;
        int32u bit_rate_value_minus1, cpb_size_value_minus1;
        bool cbr_flag;
        Get_UE (bit_rate_value_minus1,                          "bit_rate_value_minus1");
        bit_rate_value=((int64u)bit_rate_value_minus1+1)<<(6+hrd.bit_rate_scale); Param_Info2(bit_rate_value, " bps");
        Get_UE (cpb_size_value_minus1,                          "cpb_size_value_minus1");
        cpb_size_value=((int64u)cpb_size_value_minus1+1)<<(4+hrd.cpb_size_scale); Param_Info2(cpb_size_value, " bits");
        if (hrd.general_du_hrd_params_present_flag)
        {
            Skip_UE(                                            "cpb_size_du_value_minus1");
            Skip_UE(                                            "bit_rate_du_value_minus1");
        }
        Get_SB (cbr_flag,                                       "cbr_flag");
        Element_End0();

        FILLING_BEGIN();
            SchedSel.push_back({bit_rate_value, cpb_size_value, cbr_flag});
        FILLING_END();
    }

    //Validity test
    if (!Element_IsOK())
        SchedSel.clear(); //We do not trust this kind of data

    Element_End0();
}

//---------------------------------------------------------------------------
void File_Vvc::vui_parameters(vui_parameters_struct& vui, int32u payloadSize)
{
    Element_Begin1("vui_payload");

    //Parsing
    const size_t Remain_Begin=Data_BS_Remain_Exact();
    if (Remain_Begin<(size_t)payloadSize*8)
    {
        Trusted_IsNot("sps_vui_payload_size_minus1 not valid");
        Element_End0();
        return;
    }
    const size_t Remain_End=Remain_Begin-(size_t)payloadSize*8;
    Get_SB (vui.progressive_source_flag,                        "vui_progressive_source_flag");
    Get_SB (vui.interlaced_source_flag,                         "vui_interlaced_source_flag");
    Skip_SB(                                                    "vui_non_packed_constraint_flag");
    Skip_SB(                                                    "vui_non_projected_constraint_flag");
    TEST_SB_SKIP(                                               "vui_aspect_ratio_info_present_flag");
        int8u vui_aspect_ratio_idc;
        Skip_SB(                                                "vui_aspect_ratio_constant_flag");
        Get_S1 (8, vui_aspect_ratio_idc,                        "vui_aspect_ratio_idc");
        if (vui_aspect_ratio_idc==0xFF)
        {
            Get_S2 (16, vui.sar_width,                          "vui_sar_width");
            Get_S2 (16, vui.sar_height,                         "vui_sar_height");
        }
        else if (vui_aspect_ratio_idc && vui_aspect_ratio_idc<=Avc_PixelAspectRatio_Size)
        {
            const auto& aspect_ratio=Avc_PixelAspectRatio[vui_aspect_ratio_idc-1];
            Param_Info1(aspect_ratio.w);
            Param_Info1(aspect_ratio.h);
            vui.sar_width=aspect_ratio.w;
            vui.sar_height=aspect_ratio.h;
        }
    TEST_SB_END();
    TEST_SB_SKIP(                                               "vui_overscan_info_present_flag");
        Skip_SB(                                                "vui_overscan_appropriate_flag");
    TEST_SB_END();
    TEST_SB_GET (vui.colour_description_present_flag,           "vui_colour_description_present_flag");
        Get_S1 (8, vui.colour_primaries,                        "vui_colour_primaries"); Param_Info1(Mpegv_colour_primaries(vui.colour_primaries));
        Get_S1 (8, vui.transfer_characteristics,                "vui_transfer_characteristics"); Param_Info1(Mpegv_transfer_characteristics(vui.transfer_characteristics));
        Get_S1 (8, vui.matrix_coeffs,                           "vui_matrix_coeffs"); Param_Info1(Mpegv_matrix_coefficients(vui.matrix_coeffs));
        Get_SB (   vui.full_range_flag,                         "vui_full_range_flag"); Param_Info1(Avc_video_full_range[vui.full_range_flag]);
    TEST_SB_END();
    TEST_SB_SKIP(                                               "vui_chroma_loc_info_present_flag");
        if (vui.progressive_source_flag && !vui.interlaced_source_flag)
            Get_UE (vui.chroma_sample_loc_type_frame,           "vui_chroma_sample_loc_type_frame");
        else
        {
            Get_UE (vui.chroma_sample_loc_type_top_field,       "vui_chroma_sample_loc_type_top_field");
            Get_UE (vui.chroma_sample_loc_type_bottom_field,    "vui_chroma_sample_loc_type_bottom_field");
        }
    TEST_SB_END();
    const size_t Remain=Data_BS_Remain_Exact();
    if (Remain<Remain_End)
        Trusted_IsNot("sps_vui_payload_size_minus1 not valid");
    else if (Remain>Remain_End)
        Skip_BS(Remain-Remain_End,                              "(Extension data and alignment)");

    Element_End0();
}

//***************************************************************************
// Specific
//***************************************************************************

//---------------------------------------------------------------------------
void File_Vvc::VPS_SPS_PPS()
{
    //Parsing
    int8u  num_of_arrays;
    bool   ptl_present_flag;
    BS_Begin();
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Get_S1 (2, lengthSizeMinusOne,                          "LengthSizeMinusOne");
        Get_SB (   ptl_present_flag,                            "ptl_present_flag");
    if (ptl_present_flag)
    {
        int8u num_sublayers, chroma_format_idc, num_bytes_constraint_info, general_profile_idc, general_level_idc, ptl_num_sub_profiles;
        bool  general_tier_flag;
        Skip_S2(9,                                              "ols_idx");
        Get_S1 (3, num_sublayers,                               "num_sublayers");
        Skip_S1(2,                                              "constant_frame_rate");
        Get_S1 (2, chroma_format_idc,                           "chroma_format_idc"); Param_Info1(Nalu_chroma_format_idc(chroma_format_idc));
        Skip_S1(3,                                              "bit_depth_minus8");
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Mark_1_NoTrustError();
        Element_Begin1("VvcPTLRecord");
            Mark_0_NoTrustError();
            Mark_0_NoTrustError();
            Get_S1 (6, num_bytes_constraint_info,               "num_bytes_constraint_info");
            Get_S1 (7, general_profile_idc,                     "general_profile_idc"); Param_Info1(Vvc_profile_idc(general_profile_idc));
            Get_SB (   general_tier_flag,                       "general_tier_flag"); Param_Info1(Vvc_tier_flag(general_tier_flag));
            Get_S1 (8, general_level_idc,                       "general_level_idc"); Param_Info1(Vvc_level_idc(general_level_idc));
            Skip_SB(                                            "ptl_frame_only_constraint_flag");
            Skip_SB(                                            "ptl_multilayer_enabled_flag");
            if (num_bytes_constraint_info)
                Skip_BS((size_t)num_bytes_constraint_info*8-2,  "general_constraint_info");
            else
                Trusted_IsNot("num_bytes_constraint_info not valid");
            std::vector<bool> ptl_sublayer_level_present_flags;
            if (num_sublayers>1)
            {
                for (int8u i=0; i<num_sublayers-1; i++)
                {
                    bool ptl_sublayer_level_present_flag;
                    Get_SB (ptl_sublayer_level_present_flag,    "ptl_sublayer_level_present_flag");
                    ptl_sublayer_level_present_flags.push_back(ptl_sublayer_level_present_flag);
                }
                for (int8u i=num_sublayers; i<=8; i++)
                    Mark_0_NoTrustError();
            }
            for (const auto ptl_sublayer_level_present_flag : ptl_sublayer_level_present_flags)
                if (ptl_sublayer_level_present_flag)
                    Skip_S1(8,                                  "sublayer_level_idc");
            Get_S1 (8, ptl_num_sub_profiles,                    "ptl_num_sub_profiles");
            Loop_CheckValue_BS(ptl_num_sub_profiles, 32, "ptl_num_sub_profiles");
            for (int8u i=0; i<ptl_num_sub_profiles; i++)
                Skip_S4(32,                                     "general_sub_profile_idc");
        Element_End0();
        Skip_S2(16,                                             "max_picture_width");
        Skip_S2(16,                                             "max_picture_height");
        Skip_S2(16,                                             "avg_frame_rate");
    }
    BS_End();
    Get_B1 (num_of_arrays,                                      "num_of_arrays");
    for (size_t ArrayPos=0; ArrayPos<num_of_arrays; ArrayPos++)
    {
        Element_Begin1("Array");
        int16u num_nalus=1;
        int8u NAL_unit_type;
        BS_Begin();
            Skip_SB(                                            "array_completeness");
            Mark_0_NoTrustError();
            Mark_0_NoTrustError();
            Get_S1 (5, NAL_unit_type,                           "NAL_unit_type");
        BS_End();
        if (NAL_unit_type!=12 && NAL_unit_type!=13) //Only one operating point information and decoding capability information
            Get_B2 (num_nalus,                                  "num_nalus");
        for (size_t NaluPos=0; NaluPos<num_nalus; NaluPos++)
        {
            Element_Begin1("nalUnit");
            int16u nal_unit_length;
            Get_B2 (nal_unit_length,                            "nal_unit_length");
            if (nal_unit_length<2 || Element_Offset+nal_unit_length>Element_Size)
            {
                Trusted_IsNot("Size is wrong");
                Element_End0();
                break; //There is an error
            }

            //Header
            int8u nal_unit_type;
            nal_unit_header(nal_unit_type);

            //Data
            if (!Trusted_Get())
            {
                Element_End0();
                break; //Header is invalid
            }
            int64u Element_Offset_Save=Element_Offset;
            int64u Element_Size_Save=Element_Size;
            Buffer_Offset+=(size_t)Element_Offset_Save;
            Element_Offset=0;
            Element_Size=nal_unit_length-2;
            Element_Code=nal_unit_type;
            Data_Parse();
            Buffer_Offset-=(size_t)Element_Offset_Save;
            Element_Offset=Element_Offset_Save+nal_unit_length-2;
            Element_Size=Element_Size_Save;

            Element_End0();
        }
        Element_End0();
        if (!Trusted_Get())
            break;
    }

    MustParse_VPS_SPS_PPS=false;
    FILLING_BEGIN_PRECISE();
        SizedBlocks_Probe=false; //The framing is the one of the configuration record
        Accept("VVC");
    FILLING_ELSE();
        //The configuration record is not a frame
        const auto Frame_Count_Save=Frame_Count;
        const auto Frame_Count_InThisBlock_Save=Frame_Count_InThisBlock;
        const auto Frame_Count_NotParsedIncluded_Save=Frame_Count_NotParsedIncluded;
        RanOutOfData("VVC");
        Merge_Conformance(true);
        Frame_Count=Frame_Count_Save;
        Frame_Count_InThisBlock=Frame_Count_InThisBlock_Save;
        Frame_Count_NotParsedIncluded=Frame_Count_NotParsedIncluded_Save;
        SizedBlocks_Probe=true; //The size of the NAL unit length and the framing are not reliable
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Vvc::Picture_Begin(bool IsHigherLayer)
{
    //The first picture met in a higher layer is in the access unit of a picture already counted
    const bool IsCounted=!IsHigherLayer || !Frame_Count;

    //Count of random access pictures (IRAP or GDR)
    const bool IsRandomAccess=Element_Code>=7 && Element_Code<=10;
    if (IsRandomAccess && IsCounted)
        IFrame_Count++;

    //Frame-field information of the first picture and of the first random access picture
    if (FrameFieldInfo_Pending.IsSet)
    {
        if (!FrameFieldInfo_First.IsSet)
            FrameFieldInfo_First=FrameFieldInfo_Pending;
        if (IsRandomAccess && !FrameFieldInfo_FirstRandomAccess.IsSet)
            FrameFieldInfo_FirstRandomAccess=FrameFieldInfo_Pending;
    }

    if (!IsCounted)
        return;

    //Frame_Count
    Frame_Count++;
    if (IFrame_Count && Frame_Count_NotParsedIncluded!=(int64u)-1)
        Frame_Count_NotParsedIncluded++;
    Frame_Count_InThisBlock++;

    //Filling only if not already done
    if (Frame_Count==1 && !Status[IsAccepted])
    {
        if (RiskCalculationD && RiskCalculationN*2>=RiskCalculationD) // Check if we trust or not the sync
        {
            Reject("VVC");
            return;
        }
        Accept("VVC");
    }
    #if defined(MEDIAINFO_T35_YES)
        T35_Picture_Decoded();
    #endif //defined(MEDIAINFO_T35_YES)
    if (!Status[IsFilled])
    {
        #if defined(MEDIAINFO_DTVCCTRANSPORT_YES)
            if (!GA94_03_IsPresent)
        #endif //defined(MEDIAINFO_DTVCCTRANSPORT_YES)
        if (IFrame_Count>=8)
            Frame_Count_Valid=Frame_Count; //We have enough frames
        if (Frame_Count>=Frame_Count_Valid)
        {
            Fill("VVC");
            if (!IsSub && Config->ParseSpeed<1.0)
                Finish("VVC");
        }
    }
}

//---------------------------------------------------------------------------
// Of the first sequence parameter set having a sample aspect ratio, 0 if none
float64 File_Vvc::DisplayAspectRatio() const
{
    for (const auto& seq_parameter_set_Item : seq_parameter_sets)
    {
        if (!seq_parameter_set_Item || !seq_parameter_set_Item->vui_parameters.sar_width || !seq_parameter_set_Item->vui_parameters.sar_height)
            continue;
        int32u Width =seq_parameter_set_Item->pic_width_max_in_luma_samples;
        int32u Height=seq_parameter_set_Item->pic_height_max_in_luma_samples;
        Width -=(seq_parameter_set_Item->conf_win_left_offset+seq_parameter_set_Item->conf_win_right_offset)*Nalu_SubWidthC [seq_parameter_set_Item->chroma_format_idc];
        Height-=(seq_parameter_set_Item->conf_win_top_offset +seq_parameter_set_Item->conf_win_bottom_offset)*Nalu_SubHeightC[seq_parameter_set_Item->chroma_format_idc];
        if (seq_parameter_set_Item->field_seq_flag)
            Height*=2; //The coded picture is a single field; the displayed frame is twice as high
        return ((float64)Width)*seq_parameter_set_Item->vui_parameters.sar_width/seq_parameter_set_Item->vui_parameters.sar_height/Height;
    }
    return 0;
}

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_T35_YES)
void File_Vvc::T35_Parser_Init()
{
    if (T35_Parser)
        return;
    T35_Parser=new File_T35(this, &HDR);
    T35_Parser->Pictures_Reordered=true;
    Open_Buffer_Init(T35_Parser);
}
#endif //defined(MEDIAINFO_T35_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_T35_YES)
void File_Vvc::T35_Picture_Decoded()
{
    const auto seq_parameter_set_Item=PictureHeader.seq_parameter_set_id<seq_parameter_sets.size()?seq_parameter_sets[PictureHeader.seq_parameter_set_id].get():nullptr;
    if (!seq_parameter_set_Item)
        return;

    //Duration of a picture from the frame rate if present, it is the only source of time in a raw stream
    const auto& hrd_parameters_Item=seq_parameter_set_Item->hrd_parameters;
    if (hrd_parameters_Item.num_units_in_tick && hrd_parameters_Item.time_scale)
        Pictures_Duration=float64_int64s(((float64)hrd_parameters_Item.num_units_in_tick)*(hrd_parameters_Item.fixed_pic_rate_within_cvs_flag?(hrd_parameters_Item.elemental_duration_in_tc_minus1+1):1)*1000000000/hrd_parameters_Item.time_scale);

    //The container keeps the last PTS if a picture has none, e.g. in a PES without PTS or after the first picture of a PES
    const auto PTS=FrameInfo.PTS!=Pictures_Decoded_PTS?FrameInfo.PTS:(int64u)-1;
    Pictures_Decoded_PTS=FrameInfo.PTS;

    //Picture order count
    const bool IsClvsStart=Element_Code==7 || Element_Code==8 || prevPicOrderCntLsb==(int32u)-1; //IDR picture, or first picture
    const int8u log2_max_pic_order_cnt_lsb=seq_parameter_set_Item->log2_max_pic_order_cnt_lsb_minus4+4;
    const int32u MaxPicOrderCntLsb=(int32u)1<<log2_max_pic_order_cnt_lsb;
    int64s PicOrderCntMsb;
    if (PictureHeader.poc_msb_cycle_present_flag)
        PicOrderCntMsb=(int64s)(((int64u)PictureHeader.poc_msb_cycle_val)<<log2_max_pic_order_cnt_lsb);
    else if (IsClvsStart)
        PicOrderCntMsb=0;
    else
    {
        PicOrderCntMsb=prevPicOrderCntMsb;
        if (PictureHeader.pic_order_cnt_lsb<prevPicOrderCntLsb && prevPicOrderCntLsb-PictureHeader.pic_order_cnt_lsb>=MaxPicOrderCntLsb/2)
            PicOrderCntMsb+=MaxPicOrderCntLsb;
        else if (PictureHeader.pic_order_cnt_lsb>prevPicOrderCntLsb && PictureHeader.pic_order_cnt_lsb-prevPicOrderCntLsb>MaxPicOrderCntLsb/2)
            PicOrderCntMsb-=MaxPicOrderCntLsb;
    }
    if (IsClvsStart || Element_Code==9)
        Pictures_Sequence++; //The pictures before an IRAP picture are output before it and before its leading pictures, whatever their picture order count
    if (IsClvsStart || (nuh_temporal_id_plus1<=1 && !PictureHeader.non_ref_pic_flag && Element_Code!=2 && Element_Code!=3)) //Not a picture of a higher sub-layer, a non-reference picture, a RADL or a RASL picture
    {
        prevPicOrderCntMsb=PicOrderCntMsb;
        prevPicOrderCntLsb=PictureHeader.pic_order_cnt_lsb;
    }

    //Content of the messages of the picture
    auto& Picture=Pictures_Waiting[std::make_pair(Pictures_Sequence, PicOrderCntMsb+PictureHeader.pic_order_cnt_lsb)];
    if (T35_Parser && T35_Parser->Picture_Decoded)
    {
        if (Picture.T35)
            T35_Parser->Picture_Fill(*Picture.T35); //Not output
        Picture.T35=std::move(T35_Parser->Picture_Decoded);
    }
    Picture.PTS=PTS;

    //The picture with the lowest picture order count is output when more pictures than dpb_max_num_reorder_pics are waiting, as in a decoder.
    //The count is at most the size of the decoded picture buffer, used when the value is not in the sequence parameter set.
    T35_Pictures_Output(seq_parameter_set_Item->dpb_max_num_reorder_pics<16?seq_parameter_set_Item->dpb_max_num_reorder_pics:16);
}
#endif //defined(MEDIAINFO_T35_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_T35_YES)
void File_Vvc::T35_Pictures_Output(size_t Waiting_Max)
{
    while (Pictures_Waiting.size()>Waiting_Max)
    {
        auto Picture=Pictures_Waiting.begin();

        //Time of the picture, if the container does not provide it
        auto PTS=Picture->second.PTS;
        if (PTS==(int64u)-1)
        {
            if (!IsSub)
            {
                if (Pictures_Duration!=(int64u)-1 && Pictures_Output_Count!=(int64u)-1)
                    PTS=Pictures_Output_Count*Pictures_Duration; //Pictures are output at the frame rate
            }
            else if (FrameInfo.DTS!=(int64u)-1 && FrameInfo.DUR!=(int64u)-1)
            {
                //Pictures are output at the pace they are decoded, so it is before the picture being decoded by the pictures waiting
                const auto Waiting_Duration=(Pictures_Waiting.size()-1)*FrameInfo.DUR;
                PTS=FrameInfo.DTS+FrameInfo.DTS_Delay;
                PTS=PTS>Waiting_Duration?(PTS-Waiting_Duration):0;
            }
            else if (Pictures_Output_PTS!=(int64u)-1)
                PTS=Pictures_Output_PTS+(Pictures_Duration!=(int64u)-1?Pictures_Duration:0); //Only some pictures have a PTS (e.g. MPEG-TS), this picture comes after the previous picture output
        }
        Pictures_Output_PTS=PTS;

        if (Picture->second.T35)
        {
            T35_Parser->FrameInfo.PCR=FrameInfo.PCR;
            T35_Parser->FrameInfo.PTS=PTS;
            T35_Parser->FrameInfo.DTS=PTS;
            #if defined(MEDIAINFO_DTVCCTRANSPORT_YES)
                if (T35_Parser->AspectRatio==0)
                    T35_Parser->AspectRatio=DisplayAspectRatio();
                #if defined(MEDIAINFO_EIA608_YES) || defined(MEDIAINFO_EIA708_YES)
                    T35_Parser->ServiceDescriptors=ServiceDescriptors;
                #endif
            #endif //defined(MEDIAINFO_DTVCCTRANSPORT_YES)

            //Frame number of the picture, the pictures waiting are the last ones decoded
            const auto Frame_Count_NotParsedIncluded_Save=Frame_Count_NotParsedIncluded;
            if (Frame_Count_NotParsedIncluded!=(int64u)-1)
                Frame_Count_NotParsedIncluded=Frame_Count_NotParsedIncluded>Pictures_Waiting.size()?(Frame_Count_NotParsedIncluded-Pictures_Waiting.size()):0;
            T35_Parser->Picture_Output=std::move(Picture->second.T35);
            Open_Buffer_Continue(T35_Parser, Buffer, 0);
            Frame_Count_NotParsedIncluded=Frame_Count_NotParsedIncluded_Save;
        }

        Pictures_Waiting.erase(Picture);
        if (Pictures_Output_Count!=(int64u)-1)
            Pictures_Output_Count++;
    }
}
#endif //defined(MEDIAINFO_T35_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_T35_YES)
void File_Vvc::T35_Pictures_Fill()
{
    if (!T35_Parser)
        return;
    for (auto& Picture : Pictures_Waiting)
        if (Picture.second.T35)
            T35_Parser->Picture_Fill(*Picture.second.T35);
    if (T35_Parser->Picture_Decoded)
        T35_Parser->Picture_Fill(*T35_Parser->Picture_Decoded);
}
#endif //defined(MEDIAINFO_T35_YES)

} //NameSpace

//---------------------------------------------------------------------------
#endif //MEDIAINFO_VVC_YES
//---------------------------------------------------------------------------
