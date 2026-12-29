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
#if defined(MEDIAINFO_AV2_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Video/File_Av2.h"
#if defined(MEDIAINFO_T35_YES)
    #include "MediaInfo/Multiple/File_T35.h"
#endif //defined(MEDIAINFO_T35_YES)
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if defined(MEDIAINFO_ICC_YES)
    #include "MediaInfo/Tag/File_Icc.h"
#endif
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
extern const char* Mpegv_colour_primaries(int8u colour_primaries);
extern const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
extern std::string Mpegv_colour_description(const char* Name, int64u Value);
extern const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
extern const char* Mpegv_matrix_coefficients_ColorSpace(int8u matrix_coefficients);
extern const char* Avc_video_full_range[];

#define GLOBAL_XLAYER_ID 31

#define SIMPLE     0
#define INTERINTRA 1
#define LOCALWARP  2
#define DELTAWARP  3
#define EXTENDWARP 4

#define MOTION_MODES 5

#define SELECT_SCREEN_CONTENT_TOOLS 2

#define SEG_LVL_MAX 3

#define MAXQ_8_BITS 255
#define MAXQ_OFFSET 24
#define MAXQ_10_BITS MAXQ_8_BITS + 2 * MAXQ_OFFSET
#define MAXQ_12_BITS MAXQ_8_BITS + 4 * MAXQ_OFFSET

#define BLOCK_64X64   12
#define BLOCK_128X128 15
#define BLOCK_256X256 18

#define BLOCK_SIZES 31

#define MAX_TILE_WIDTH 4096
#define MAX_TILE_AREA  4096 * 2304
#define MAX_TILE_ROWS  64
#define MAX_TILE_COLS  64

#define MAX_REF_BV_STACK_SIZE 4
#define MAX_REF_MV_STACK_SIZE 6

//---------------------------------------------------------------------------
static const char* Av2_obu_type(int8u obu_type)
{
    switch (obu_type)
    {
    case  1 : return "OBU_SEQUENCE_HEADER";
    case  2 : return "OBU_TEMPORAL_DELIMITER";
    case  3 : return "OBU_MULTI_FRAME_HEADER";
    case  4 : return "OBU_CLOSED_LOOP_KEY";
    case  5 : return "OBU_OPEN_LOOP_KEY";
    case  6 : return "OBU_LEADING_TILE_GROUP";
    case  7 : return "OBU_REGULAR_TILE_GROUP";
    case  8 : return "OBU_METADATA_SHORT";
    case  9 : return "OBU_METADATA_GROUP";
    case 10 : return "OBU_SWITCH";
    case 11 : return "OBU_LEADING_SEF";
    case 12 : return "OBU_REGULAR_SEF";
    case 13 : return "OBU_LEADING_TIP";
    case 14 : return "OBU_REGULAR_TIP";
    case 15 : return "OBU_BUFFER_REMOVAL_TIMING";
    case 16 : return "OBU_LAYER_CONFIGURATION_RECORD";
    case 17 : return "OBU_ATLAS_SEGMENT";
    case 18 : return "OBU_OPERATING_POINT_SET";
    case 19 : return "OBU_BRIDGE_FRAME";
    case 20 : return "OBU_MSDO";
    case 21 : return "OBU_RAS_FRAME";
    case 22 : return "OBU_QUANTIZATION_MATRIX";
    case 23 : return "OBU_FILM_GRAIN";
    case 24 : return "OBU_CONTENT_INTERPRETATION";
    case 25 : return "OBU_PADDING";
    default : return "";
    }
}

//---------------------------------------------------------------------------
const char* Av2_seq_profile_idc(int8u seq_profile_idc)
{
    switch (seq_profile_idc)
    {
    case 0: return "Main_420_10_IP0";
    case 1: return "Main_420_10_IP1";
    case 2: return "Main_420_10_IP2";
    case 3: return "Main_422_10_IP1";
    case 4: return "Main_444_10_IP1";
    case 5: return "Main_444C_12_IP2";
    case 31: return "Configurable";
    default: return "";
    }
}

#if MEDIAINFO_TRACE
//---------------------------------------------------------------------------
static const char* Av2_lcr_global_purpose_id(int8u lcr_global_purpose_id)
{
    switch (lcr_global_purpose_id)
    {
    case 0: return "Unspecified multiview";
    case 1: return "Stereoscopic viewports";
    case 2: return "Immersive multiple viewports";
    case 3: return "Immersive multiple viewports with alpha";
    case 4: return "Immersive multiple viewports with depth";
    case 5: return "Immersive multiple viewports with alpha and depth";
    case 6: return "Multiview playback";
    case 7: return "Subregion playback";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Av2_lcr_layer_type(int8u lcr_layer_type)
{
    switch (lcr_layer_type)
    {
    case 0: return "Texture";
    case 1: return "Auxiliary";
    case 2: return "Stereo";
    case 3: return "Dependent";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Av2_lcr_view_type(int8u lcr_view_type)
{
    switch (lcr_view_type)
    {
    case 0: return "Unspecified";
    case 1: return "Center";
    case 2: return "Left";
    case 3: return "Right";
    case 4: return "Explicit";
    default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
static const char* Av2_lcr_auxiliary_type(int8u lcr_auxiliary_type)
{
    switch (lcr_auxiliary_type)
    {
    case 0: return "Alpha";
    case 1: return "Depth";
    case 2: return "Segmentation";
    case 3: return "Gain map";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Av2_bit_depth_idc(int32u bit_depth_idc)
{
    switch (bit_depth_idc)
    {
    case 0: return "10";
    case 1: return "8";
    case 2: return "12";
    default: return "";
    }
}

//---------------------------------------------------------------------------
const char* Av2_seq_level_idx(int8u seq_level_idx)
{
    switch (seq_level_idx)
    {
    case 0:  return "2.0";
    case 1:  return "2.1";
    case 2:  return "3.0";
    case 3:  return "3.1";
    case 4:  return "4.0";
    case 5:  return "4.1";
    case 6:  return "5.0";
    case 7:  return "5.1";
    case 8:  return "5.2";
    case 9:  return "5.3";
    case 10: return "6.0";
    case 11: return "6.1";
    case 12: return "6.2";
    case 13: return "6.3";
    case 14: return "7.0";
    case 15: return "7.1";
    case 16: return "7.2";
    case 17: return "7.3";
    case 18: return "8.0";
    case 19: return "8.1";
    case 20: return "8.2";
    case 21: return "8.3";
    case 31: return "Maximum parameters";
    default: return "";
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Av2_scan_type_idc(int8u scan_type_idc)
{
    switch (scan_type_idc)
    {
    case 0: return "Unspecified";
    case 1: return "Progressive frame";
    case 2: return "Interlace field";
    case 3: return "Interlace complementary field-pair";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Av2_color_description_idc(int8u color_description_idc)
{
    switch (color_description_idc)
    {
    case 0: return "Explicitly signaled";
    case 1: return "BT.709 SDR";
    case 2: return "BT.2100 PQ";
    case 3: return "BT.2100 HLG";
    case 4: return "sRGB";
    case 5: return "sYCC";
    default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Av2_metadata_type(int8u metadata_type)
{
    switch (metadata_type)
    {
    case 1: return "METADATA_TYPE_HDR_CLL";
    case 2: return "METADATA_TYPE_HDR_MDCV";
    case 3: return "METADATA_TYPE_ITUT_T35";
    case 4: return "METADATA_TYPE_TIMECODE";
    case 6: return "METADATA_TYPE_BANDING_HINTS";
    case 7: return "METADATA_TYPE_ICC_PROFILE";
    case 8: return "METADATA_TYPE_SCAN_TYPE";
    case 9: return "METADATA_TYPE_TEMPORAL_POINT_INFO";
    default: return "";
    }
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
//Position of an OBU in a temporal unit up to the first sequence header (spec 7.3.7 then 7.3.6 for the extended layer), 0 if it can not be there
static int8u Av2_TemporalUnit_Rank(int8u obu_type, bool IsGlobal)
{
    switch (obu_type) {
    case  1: return IsGlobal ? 0 : 10; // OBU_SEQUENCE_HEADER
    case  2: return IsGlobal ? 1 :  0; // OBU_TEMPORAL_DELIMITER
    case  8:
    case  9: return IsGlobal ? 6 :  0; // OBU_METADATA_SHORT, OBU_METADATA_GROUP
    case 16: return IsGlobal ? 3 :  7; // OBU_LAYER_CONFIGURATION_RECORD
    case 17: return IsGlobal ? 5 :  9; // OBU_ATLAS_SEGMENT
    case 18: return IsGlobal ? 4 :  8; // OBU_OPERATING_POINT_SET
    case 20: return IsGlobal ? 2 :  0; // OBU_MSDO
    case 25: return IsGlobal ? 6 :  7; // OBU_PADDING
    default: return 0;
    }
}

//***************************************************************************
// Math utils
//***************************************************************************

//---------------------------------------------------------------------------
static int FloorLog2(unsigned int n) {
    if (n == 0) return -1;
    int res = -1;
    while (n > 0) {
        n >>= 1;
        res++;
    }
    return res;
}

//---------------------------------------------------------------------------
static int CeilLog2(unsigned int n) {
    if (n <= 1) return 0;
    return FloorLog2(n - 1) + 1;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Av2::File_Av2()
{
    StreamSource = IsStream;
    FrameIsAlwaysComplete = false;
}

//---------------------------------------------------------------------------
File_Av2::~File_Av2()
{
    #if defined(MEDIAINFO_T35_YES)
        delete T35_Parser;
    #endif //defined(MEDIAINFO_T35_YES)
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Av2::Streams_Accept()
{
    Fill(Stream_General, 0, General_Format, "AV2");

    if (!Count_Get(Stream_Video))
        Stream_Prepare(Stream_Video); //Already there if ITU-T T.35 metadata (e.g. AFD) was parsed before
    Fill(Stream_Video, 0, Video_Format, "AV2");
}

//---------------------------------------------------------------------------
void File_Av2::Streams_Fill()
{
    xlayer First;
    auto First_Item = XLayers.find(FirstXLayer);
    if (First_Item != XLayers.end())
        First = First_Item->second;
    else
        First.chroma_format_idc = chroma_format_idc;
    First.ColorDescriptionPresent = ColorDescriptionPresent;
    First.ColorPrimaries = ColorPrimaries;
    First.TransferCharacteristics = TransferCharacteristics;
    First.MatrixCoefficients = MatrixCoefficients;
    First.FullRange = FullRange;
    Fill_Color(0, First);
    if (First.EmbeddedLayer_Count > 1)
        Fill(Stream_Video, 0, "EmbeddedLayer_Count", First.EmbeddedLayer_Count);

    //Other extended layers: views of the picture of the first stream, or other pictures (auxiliary, subpicture...)
    if (First_Item == XLayers.end() || Count_Get(Stream_Video) != 1)
        return;
    auto IsView = [](const xlayer& XLayer) { return XLayer.lcr_layer_type == 2 || (XLayer.lcr_layer_type == 0 && (XLayer.lcr_view_type == 2 || XLayer.lcr_view_type == 3)); }; //Stereo layer, or texture layer of a left or right view
    auto Type = [](const xlayer& XLayer) -> const char* { return XLayer.lcr_layer_type == 1 ? Av2_lcr_auxiliary_type(XLayer.lcr_auxiliary_type) : XLayer.lcr_atlas ? "Subpicture" : ""; };
    size_t MultiView_Count = 1;
    int8u Second_View_Type = (int8u)-1;
    bool HasOtherPictures = false;
    for (const auto& Item : XLayers) {
        const auto& XLayer = Item.second;
        if (Item.first == FirstXLayer || !XLayer.sequence_header_Parsed)
            continue;
        if (IsView(First) && IsView(XLayer)) {
            if (MultiView_Count == 1)
                Second_View_Type = XLayer.lcr_view_type;
            MultiView_Count++;
            continue;
        }
        HasOtherPictures = true;
        Stream_Prepare(Stream_Video);
        Fill(Stream_Video, StreamPos_Last, General_ID, Item.first);
        Fill(Stream_Video, StreamPos_Last, Video_Format, "AV2");
        Fill(Stream_Video, StreamPos_Last, "Type", Type(XLayer));
        Fill(Stream_Video, StreamPos_Last, Video_Format_Profile, XLayer.Format_Profile);
        Fill(Stream_Video, StreamPos_Last, Video_Width, XLayer.Width);
        Fill(Stream_Video, StreamPos_Last, Video_Height, XLayer.Height);
        Fill(Stream_Video, StreamPos_Last, Video_BitDepth, XLayer.BitDepth);
        if (XLayer.FilmGrain)
            Fill(Stream_Video, StreamPos_Last, Video_Format_Settings, "Film Grain Synthesis");
        if (XLayer.Scalable)
            Fill(Stream_Video, StreamPos_Last, Video_Format_Settings, "Scalable Video Coding");
        Fill_Color(StreamPos_Last, XLayer);
        if (XLayer.EmbeddedLayer_Count > 1)
            Fill(Stream_Video, StreamPos_Last, "EmbeddedLayer_Count", XLayer.EmbeddedLayer_Count);
    }
    if (HasOtherPictures) {
        Fill(Stream_Video, 0, General_ID, FirstXLayer);
        Fill(Stream_Video, 0, "Type", Type(First));
    }
    if (MultiView_Count > 1) {
        Fill(Stream_Video, 0, Video_MultiView_Count, MultiView_Count);
        if (MultiView_Count == 2 && First.lcr_view_type == 2 && Second_View_Type == 3)
            Fill(Stream_Video, 0, Video_MultiView_Layout, "Separate layers (left eye first)");
        if (MultiView_Count == 2 && First.lcr_view_type == 3 && Second_View_Type == 2)
            Fill(Stream_Video, 0, Video_MultiView_Layout, "Separate layers (right eye first)");
    }
}

//---------------------------------------------------------------------------
void File_Av2::Fill_Color(size_t StreamPos, const xlayer& XLayer)
{
    string ColorSpace = XLayer.chroma_format_idc == 1 ? "Y" : (XLayer.ColorPrimaries == 1 && XLayer.TransferCharacteristics == 13 && XLayer.MatrixCoefficients == 0) ? "RGB" : "YUV";
    Fill(Stream_Video, StreamPos, Video_ColorSpace, ColorSpace);
    if (ColorSpace == "YUV")
    {
        Fill(Stream_Video, StreamPos, Video_ChromaSubsampling, XLayer.chroma_format_idc == 0 ? "4:2:0" : XLayer.chroma_format_idc == 2 ? "4:4:4" : XLayer.chroma_format_idc == 3 ? "4:2:2" : "");
    }
    if (XLayer.ColorDescriptionPresent) {
        Fill(Stream_Video, StreamPos, Video_colour_description_present, "Yes");
        Fill(Stream_Video, StreamPos, Video_colour_primaries, Mpegv_colour_description(Mpegv_colour_primaries(XLayer.ColorPrimaries), XLayer.ColorPrimaries).c_str());
        Fill(Stream_Video, StreamPos, Video_transfer_characteristics, Mpegv_colour_description(Mpegv_transfer_characteristics(XLayer.TransferCharacteristics), XLayer.TransferCharacteristics).c_str());
        Fill(Stream_Video, StreamPos, Video_matrix_coefficients, Mpegv_colour_description(Mpegv_matrix_coefficients(XLayer.MatrixCoefficients), XLayer.MatrixCoefficients).c_str());
        Fill(Stream_Video, StreamPos, Video_colour_range, Avc_video_full_range[XLayer.FullRange]);
    }
}

//---------------------------------------------------------------------------
void File_Av2::Streams_Finish()
{
    //Merge info about different HDR formats
    Fill_HDR(HDR);
    #if defined(MEDIAINFO_T35_YES)
        if (T35_Parser)
        {
            T35_Parser->SmpteSt209450_Fill(this, Stream_Video, 0);
            T35_Parser->GA94_03_Streams_Finish(this, "ITU-T T.35");
        }
    #endif //defined(MEDIAINFO_T35_YES)

    if (!maximum_content_light_level.empty())
        Fill(Stream_Video, 0, Video_MaxCLL, maximum_content_light_level);
    if (!maximum_frame_average_light_level.empty())
        Fill(Stream_Video, 0, Video_MaxFALL, maximum_frame_average_light_level);

    #if defined(MEDIAINFO_T35_YES)
        DolbyVision_Streams_Fill(DV_RPU_data, DV_Source_AV2);
    #endif //defined(MEDIAINFO_T35_YES)
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
//Size (leb128) read before the parsing of the elements: 1 if read, 0 if the data ends before its end, -1 if it is longer than 8 bytes
static int Av2_leb128(const int8u* Buffer, size_t Buffer_Size, size_t& Offset, int64u& Value)
{
    Value = 0;
    for (int8u i = 0; i < 8; i++) {
        if (Offset >= Buffer_Size)
            return 0;
        auto leb128_byte = Buffer[Offset++];
        Value |= static_cast<int64u>(leb128_byte & 0x7F) << (i * 7);
        if (!(leb128_byte & 0x80))
            return 1;
    }
    return -1;
}

//---------------------------------------------------------------------------
bool File_Av2::FileHeader_Begin()
{
    if ((IsSub && !IsFormatCandidate) || !IsAnnexB)
        return true; //Elements given by the container

    //A stream starts with a temporal delimiter (a temporal unit starts with it), then come the OBU types permitted before a sequence header in their order,
    //with layer identifiers equal to 0, no data in the temporal delimiter except trailing bits, and prefix metadata: tested up to the sequence header before
    //parsing the elements, else the parser waits for an element of a size read in the data of a file in another format
    size_t Offset = 0;
    int8u TemporalUnit_Rank = 0;
    for (;;) {
        //num_bytes_in_obu
        auto Begin = Offset;
        int64u num_bytes_in_obu;
        auto Result = Av2_leb128(Buffer, Buffer_Size, Offset, num_bytes_in_obu);
        if (!Result)
            return false; //Must wait for more data
        if (Result < 0) {
            Reject();
            return false;
        }
        auto obu_size = Offset - Begin + num_bytes_in_obu;

        //obu_header
        if (Offset >= Buffer_Size)
            return false; //Must wait for more data
        auto obu_header_extension_flag = Buffer[Offset] >> 7;
        auto obu_type = (int8u)((Buffer[Offset] >> 2) & 0x1F);
        auto tlayer_id = (int8u)(Buffer[Offset] & 0x03);
        int8u mlayer_id = 0;
        int8u xlayer_id = (obu_type == 20 || obu_type == 2) ? GLOBAL_XLAYER_ID : 0;
        Offset++;
        if (obu_header_extension_flag) {
            if (Offset >= Buffer_Size)
                return false; //Must wait for more data
            mlayer_id = Buffer[Offset] >> 5;
            xlayer_id = Buffer[Offset] & 0x1F;
            Offset++;
        }
        auto Header_Size = Offset - Begin;

        //Testing
        auto IsGlobal = xlayer_id == GLOBAL_XLAYER_ID;
        auto Rank = Av2_TemporalUnit_Rank(obu_type, IsGlobal);
        bool IsOK;
        switch (obu_type) {
        case  2: IsOK = !TemporalUnit_Rank; break; // First
        case 20: IsOK = TemporalUnit_Rank == 1; break; // Zero or one, after the temporal delimiter
        case 25: IsOK = TemporalUnit_Rank && TemporalUnit_Rank <= (IsGlobal ? 6 : 9); break; // Any position, global only outside the extended layer part
        default: IsOK = TemporalUnit_Rank && Rank >= TemporalUnit_Rank; // Zero or more, in order
        }
        IsOK = IsOK && Rank && !tlayer_id && !mlayer_id
            && obu_size >= Header_Size && (File_Size == (int64u)-1 || File_Offset + Begin + obu_size <= File_Size);
        if (IsOK && obu_type != 1) {
            if (Begin + obu_size > Buffer_Size)
                return false; //Must wait for more data
            auto End = (size_t)(Begin + obu_size);
            switch (obu_type) {
            case  2: // trailing_bits
                for (auto i = Offset; i < End; i++)
                    if (Buffer[i] != (i == Offset ? 0x80 : 0x00))
                        IsOK = false;
                break;
            case  8:
            case  9: IsOK = Offset < End && !(Buffer[Offset] & 0x80); break; // metadata_is_suffix
            }
            if (obu_type != 25 || !IsGlobal) //Global padding does not change the position
                TemporalUnit_Rank = std::max(TemporalUnit_Rank, Rank);
            Offset = End;
        }
        if (!IsOK) {
            Reject();
            return false;
        }
        if (obu_type == 1)
            return true; //Sequence header
    }
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Av2::Read_Buffer_OutOfBand()
{
    //Parsing
    if (Element_Offset<Element_Size && !(Buffer[Buffer_Offset+(size_t)Element_Offset]&0x80)) //Without marker bit, OutOfBandAV2CodecConfigurationBox from the AV2 ISOBMFF binding
    {
        Skip_B1(                                                "reserved1");
        Skip_B1(                                                "config_obus_count_minus1");
    }
    else
    {
        bool initial_presentation_delay_present;
        BS_Begin();
        Mark_1 ();
        Skip_S1(7,                                              "version");
        Skip_S1(3,                                              "seq_profile");
        Skip_S1(5,                                              "seq_level_idx_0");
        Skip_SB(                                                "seq_tier_0");
        Skip_S1(2,                                              "bitdepth_idx");
        Skip_SB(                                                "monochrome");
        Skip_SB(                                                "chroma_subsampling_x");
        Skip_SB(                                                "chroma_subsampling_y");
        Skip_S1(3,                                              "chroma_sample_position");
        Skip_S1(2,                                              "reserved");
        Get_SB (   initial_presentation_delay_present,          "initial_presentation_delay_present");
        Skip_S1(4,                                              initial_presentation_delay_present?"initial_presentation_delay_minus_one":"reserved");
        BS_End();
    }

    Open_Buffer_Continue(Buffer, Buffer_Size);
}

//---------------------------------------------------------------------------
void File_Av2::Read_Buffer_Init()
{
    if (!Frame_Count_Valid)
        Frame_Count_Valid = IsSub ? 1 : 2;
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Av2::Header_Parse()
{
    //Parsing
    int64u obu_size;
    if (IsAnnexB) {
        Element_DoNotShow();
        Element_End0();
        Get_leb128(obu_size,                                    "num_bytes_in_obu");
        Element_Begin0();
        obu_size += Element_Offset;
    }
    else {
        obu_size = Element_Size;
    }

    Element_Name("obu_header");
    bool obu_header_extension_flag;
    int8u obu_type;
    BS_Begin();
    Get_SB  (   obu_header_extension_flag,                      "obu_header_extension_flag");
    Get_S1  (5, obu_type,                                       "obu_type");
    Skip_S1 (2,                                                 "obu_tlayer_id");
    if (obu_header_extension_flag) {
        Get_S1  (3, obu_mlayer_id,                              "obu_mlayer_id");
        Get_S1  (5, obu_xlayer_id,                              "obu_xlayer_id");
    }
    else {
        obu_mlayer_id = 0;
        obu_xlayer_id = (obu_type == 20 || obu_type == 2) ? GLOBAL_XLAYER_ID : 0;
    }
    BS_End();

    FILLING_BEGIN();
    Header_Fill_Size(obu_size);
    Header_Fill_Code(obu_type, Av2_obu_type(obu_type));
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::Data_Parse()
{
    //Parsing
    switch (Element_Code)
    {
    case  1: sequence_header_obu(); break;
    case  2: temporal_delimiter_obu(); break;
    case 20: multistream_decoder_operation_obu(); break;
    case  3: multi_frame_header_obu(); break;
    case 11:
    case 12:
    case 13:
    case 14:
    case 19: BS_Begin(); frame_header(true); BS_End(); break;
    case  8: metadata_short_obu(); break;
    case  9: metadata_group_obu(); break;
    case  6:
    case  7:
    case  4:
    case  5:
    case 10:
    case 21: tile_group_obu(); break;
    case 16:
    case 18: {
             auto Trusted_Before = Trusted;
             Trusted++; //Not needed for decoding, an error in it is not an error of the stream
             if (Element_Code == 16)
                 layer_config_record_obu();
             else
                 operating_point_set_obu();
             if (Trusted > Trusted_Before)
                 Trusted = Trusted_Before;
             }
             break;
    case 17: atlas_segment_info_obu(); break;
    case 15: buffer_removal_timing_obu(); break;
    case 22: quantizer_matrix_obu(); break;
    case 23: film_grain_obu(); break;
    case 24: content_interpretation_obu(); break;
    case 25: padding_obu(); break;
    default: reserved_obu(); break;
    }

    if (!Status[IsAccepted] && Frame_Count && !IsSub && File_Offset + Buffer_Offset + Element_TotalSize_Get() >= File_Size) {
        Accept();
    }
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Av2::obu_extension_data(int64u sz)
{
    Element_Begin1("obu_extension_data");
    Skip_BS(sz,                                                 "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::trailing_bits(int64u nbBits)
{
    Element_Begin1("trailing_bits");
    Mark_1(); // trailing_one_bit
    if (nbBits < 1) return; // prevent underflow
    --nbBits;
    while (nbBits > 0) {
        Mark_0(); // trailing_zero_bit
        --nbBits;
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::byte_alignment()
{
    Element_Begin1("byte_alignment");
    while (BS->Remain() & 7) {
        Mark_0();
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::reserved_obu()
{
    Element_Begin1("reserved_obu");
    Skip_XX(Element_Size,                                       "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_header_obu()
{
    //Parsing
    BS_Begin();

    Element_Begin1("sequence_header_obu");
    Skip_uvlc(                                                  "seq_header_id");
    int8u seq_profile_idc;
    Get_S1(5, seq_profile_idc,                                  "seq_profile_idc"); Param_Info1(Av2_seq_profile_idc(seq_profile_idc));
    Get_SB(single_picture_header_flag,                          "single_picture_header_flag");
    Get_S1(5, seq_level_idx,                                    "seq_level_idx"); Param_Info1(Av2_seq_level_idx(seq_level_idx));
    if (seq_level_idx > 3 && !single_picture_header_flag) {
        Get_SB(seq_tier,                                        "seq_tier");
    }
    else {
        seq_tier = 0;
    }
    int32u bit_depth_idc;
    Get_uvlc(chroma_format_idc,                                 "chroma_format_idc"); Param_Info1(chroma_format_idc == 0 ? "4:2:0" : chroma_format_idc == 2 ? "4:4:4" : chroma_format_idc == 3 ? "4:2:2" : "");
    Monochrome = chroma_format_idc == 1;
    Get_uvlc(bit_depth_idc,                                     "bit_depth_idc"); Param_Info2(Av2_bit_depth_idc(bit_depth_idc), " bits");
    int8u max_tlayer_id, max_mlayer_id;
    int32u seq_max_mlayer_cnt_minus_1 = 0;
    if (single_picture_header_flag) {
        // seq_lcr_id = 0
        // still_picture = 1
        max_tlayer_id = 0;
        max_mlayer_id = 0;
        // SeqMaxMlayerCnt = 1
        // monotonic_output_order_flag = 1
    }
    else {
        Skip_S1(3,                                              "seq_lcr_id");
        Skip_SB(                                                "still_picture");
        Get_S1(2, max_tlayer_id,                                "max_tlayer_id");
        Get_S1(3, max_mlayer_id,                                "max_mlayer_id");
        if (max_mlayer_id > 0) {
            auto n = CeilLog2(max_mlayer_id + 1);
            Get_S4 (n, seq_max_mlayer_cnt_minus_1,              "seq_max_mlayer_cnt_minus_1");
            // SeqMaxMlayerCnt = seq_max_mlayer_cnt_minus_1 + 1
        }
        else {
            // SeqMaxMlayerCnt = 1
        }
        Skip_SB(                                                "monotonic_output_order_flag");
    }
    int8u frame_width_bits_minus_1, frame_height_bits_minus_1;
    Get_S1(4, frame_width_bits_minus_1,                         "frame_width_bits_minus_1");
    Get_S1(4, frame_height_bits_minus_1,                        "frame_height_bits_minus_1 ");
    Get_S4(frame_width_bits_minus_1 + 1, max_frame_width_minus_1, "max_frame_width_minus_1");
    Get_S4(frame_height_bits_minus_1 + 1, max_frame_height_minus_1, "max_frame_height_minus_1");
    TESTELSE_SB_SKIP(                                           "seq_cropping_window_present_flag");
        Skip_uvlc(                                              "seq_cropping_win_left_offset");
        Skip_uvlc(                                              "seq_cropping_win_right_offset");
        Skip_uvlc(                                              "seq_cropping_win_top_offset");
        Skip_uvlc(                                              "seq_cropping_win_bottom_offset");
    TESTELSE_SB_ELSE(                                           "seq_cropping_window_present_flag");
        // seq_cropping_win_left_offset = 0
        // seq_cropping_win_right_offset = 0
        // seq_cropping_win_top_offset = 0
        // seq_cropping_win_bottom_offset = 0
    TESTELSE_SB_END();
    if (single_picture_header_flag) {
        // decoder_model_info_present_flag = 0
    }
    else {
        TEST_SB_SKIP(                                           "seq_initial_display_delay_present_flag");
            Skip_S1(4,                                          "seq_initial_display_delay_minus_1");
        TEST_SB_END();
        TEST_SB_SKIP(                                           "decoder_model_info_present_flag");
            Skip_S4(32,                                         "num_units_in_decoding_tick");
            TEST_SB_SKIP(                                       "seq_decoder_model_info_present_flag");
                seq_decoder_model_info();
            TEST_SB_END();
        TEST_SB_END();
    }
    if (max_mlayer_id > 0) {
        TEST_SB_SKIP(                                           "mlayer_dependency_present_flag");
            for (int currLayer = 1; currLayer <= max_mlayer_id; ++currLayer) {
                for (int refLayer = currLayer; refLayer >= 0; --refLayer) {
                    Skip_SB(                                    "mlayer_dependency_map");
                }
            }
        TEST_SB_END();
    }
    if (max_tlayer_id > 0) {
        TEST_SB_SKIP(                                           "tlayer_dependency_present_flag");
            for (int currLayer = 1; currLayer <= max_tlayer_id; ++currLayer) {
                for (int refLayer = currLayer; refLayer >= 0; --refLayer) {
                    Skip_SB(                                    "tlayer_dependency_map");
                }
            }
        TEST_SB_END();
    }
    sequence_partition_config();
    sequence_segment_config();
    sequence_intra_config();
    sequence_inter_config();
    sequence_scc_config();
    sequence_transform_quant_entropy_config();
    sequence_filter_config();
    sequence_tile_config();
    bool film_grain_params_present;
    Get_SB(film_grain_params_present,                           "film_grain_params_present");
    Element_End0();

    obu_end();
    BS_End();

    //Filling
    FILLING_BEGIN_PRECISE();
    auto& XLayer = XLayers[obu_xlayer_id];
    if (!XLayer.sequence_header_Parsed)
    {
        XLayer.Format_Profile = Av2_seq_profile_idc(seq_profile_idc);
        XLayer.Format_Profile += '@';
        XLayer.Format_Profile += Av2_seq_level_idx(seq_level_idx);
        XLayer.Width = max_frame_width_minus_1 + 1;
        XLayer.Height = max_frame_height_minus_1 + 1;
        XLayer.BitDepth = Av2_bit_depth_idc(bit_depth_idc);
        XLayer.chroma_format_idc = chroma_format_idc;
        XLayer.EmbeddedLayer_Count = max_mlayer_id > 0 ? seq_max_mlayer_cnt_minus_1 + 1 : 1;
        XLayer.FilmGrain = film_grain_params_present;
        XLayer.Scalable = max_mlayer_id > 0 || max_tlayer_id > 0;
        XLayer.sequence_header_Parsed = true;
    }
    if (!sequence_header_Parsed)
    {
        FirstXLayer = obu_xlayer_id;
        Fill(Stream_Video, 0, Video_Format_Profile, XLayer.Format_Profile);
        Fill(Stream_Video, 0, Video_Width, XLayer.Width);
        Fill(Stream_Video, 0, Video_Height, XLayer.Height);
        Fill(Stream_Video, 0, Video_BitDepth, XLayer.BitDepth);
        if (XLayer.FilmGrain)
            Fill(Stream_Video, 0, Video_Format_Settings, "Film Grain Synthesis");
        if (XLayer.Scalable)
            Fill(Stream_Video, 0, Video_Format_Settings, "Scalable Video Coding");

        sequence_header_Parsed = true;
    }
    #if MEDIAINFO_CONFORMANCE
        //Crosscheck with the in-band configuration of the container: maximum profile, level and tier of the stream
        if (InBand_max_profile_idc != (int8u)-1) {
            if (seq_profile_idc > InBand_max_profile_idc)
                Fill_Conformance(conformance::Av2_max_profile_idc_LessThanSeqProfileIdc, {{"actual", InBand_max_profile_idc}, {"expected", seq_profile_idc}});
            if (seq_level_idx > InBand_max_level_idx)
                Fill_Conformance(conformance::Av2_max_level_idx_LessThanSeqLevelIdx, {{"actual", InBand_max_level_idx}, {"expected", seq_level_idx}});
            if (seq_tier && !InBand_max_tier)
                Fill_Conformance(conformance::Av2_max_tier_LessThanSeqTier, {{"actual", InBand_max_tier?1:0}, {"expected", seq_tier?1:0}});
        }
    #endif //MEDIAINFO_CONFORMANCE
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_tile_config()
{
    Element_Begin1("sequence_tile_config");
    TEST_SB_SKIP(                                               "seq_tile_info_present_flag ");
        Skip_SB(                                                "allow_tile_info_change");
        auto seqSbSize = get_seq_sb_size();
        tile_params(max_frame_width_minus_1 + 1, max_frame_height_minus_1 + 1, seqSbSize, seqSbSize, false);
    TEST_SB_END();
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_partition_config() 
{
    Element_Begin1("sequence_partition_config");
    TESTELSE_SB_GET(use_256x256_superblock,                     "use_256x256_superblock");
    TESTELSE_SB_ELSE(                                           "use_256x256_superblock");
        Get_SB(use_128x128_superblock,                          "use_128x128_superblock");
    TESTELSE_SB_END();
    bool enable_sdp;
    if (Monochrome) {
        enable_sdp = 0;
    }
    else {
        Get_SB(enable_sdp,                                      "enable_sdp");
    }
    if (enable_sdp && !single_picture_header_flag) {
        Skip_SB(                                                "enable_extended_sdp");
    }
    else {
        // enable_extended_sdp = 0
    }
    TESTELSE_SB_SKIP(                                           "enable_ext_partitions");
        Skip_SB(                                                "enable_uneven_4way_partitions");
    TESTELSE_SB_ELSE(                                           "enable_ext_partitions");
        // enable_uneven_4way_partitions = 0
    TESTELSE_SB_END();
    TESTELSE_SB_SKIP(                                           "reduce_pb_aspect_ratio");
        Skip_SB(                                                "max_pb_aspect_ratio_log2_minus_1");
        // MaxPbAspectRatio = 1 << (max_pb_aspect_ratio_log2_minus_1 + 1)
    TESTELSE_SB_ELSE(                                           "reduce_pb_aspect_ratio");
        // MaxPbAspectRatio = 8
    TESTELSE_SB_END();
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_segment_config() 
{
    Element_Begin1("sequence_segment_config");
    bool enable_ext_seg;
    Get_SB(enable_ext_seg,                                      "enable_ext_seg");
    int8u MaxSegments = enable_ext_seg ? 16 : 8;
    TEST_SB_SKIP(                                               "seq_seg_info_present_flag");
        Skip_SB(                                                "seq_allow_seg_info_change");
        seg_info(MaxSegments);
    TEST_SB_END();
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_intra_config() 
{
    Element_Begin1("sequence_intra_config");
    Skip_SB(                                                    "enable_dip");
    Skip_SB(                                                    "enable_intra_edge_filter");
    Skip_SB(                                                    "enable_mrls");
    Skip_SB(                                                    "enable_cfl_intra");
    if (Monochrome) {
        // cfl_ds_filter_index = 0
    }
    else {
        Skip_S1(2,                                              "cfl_ds_filter_index");
    }
    Skip_SB(                                                    "enable_mhccp");
    Skip_SB(                                                    "enable_ibp");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_inter_config() 
{
    Element_Begin1("sequence_inter_config");
    if (single_picture_header_flag) {
        Skip_SB(                                                "enable_refmvbank");
        TESTELSE_SB_SKIP(                                       "disable_drl_reorder");
        TESTELSE_SB_ELSE(                                       "disable_drl_reorder");
            Skip_SB(                                            "constrain_drl_reorder");
        TESTELSE_SB_END();
        auto n = MAX_REF_BV_STACK_SIZE - 1;
        Skip_ns(n,                                              "seq_max_bvp_drl_bits_minus_1");
        Skip_SB(                                                "allow_frame_max_bvp_drl_bits");
        Skip_SB(                                                "enable_bawp");
    }
    else {
        bool motionModeEnabled = false;
        bool seq_enabled_motion_modes[MOTION_MODES]{};
        for (int mode = INTERINTRA; mode < MOTION_MODES; ++mode) {
            Get_SB(seq_enabled_motion_modes[mode],              "seq_enabled_motion_modes[ mode ]");
            motionModeEnabled |= seq_enabled_motion_modes[mode];
        }
        if (motionModeEnabled)
            Skip_SB(                                            "seq_frame_motion_modes_present_flag");
        if (seq_enabled_motion_modes[DELTAWARP])
            Skip_SB(                                            "enable_six_param_warp_delta");
        Skip_SB(                                                "enable_masked_compound");
        TEST_SB_SKIP(                                           "enable_ref_frame_mvs");
        Skip_SB(                                                "reduced_ref_frame_mvs_mode");
        TEST_SB_END();
        Skip_S1(4,                                              "order_hint_bits_minus_1");
        Skip_SB(                                                "enable_refmvbank");
        TESTELSE_SB_SKIP(                                       "disable_drl_reorder");
        TESTELSE_SB_ELSE(                                       "disable_drl_reorder");
            Skip_SB(                                            "constrain_drl_reorder");
        TESTELSE_SB_END();
        Skip_SB(                                                "explicit_ref_frame_map");
        TEST_SB_SKIP(                                           "explicit_num_ref_frames");
            Skip_S1(4,                                          "num_ref_frames_minus_1");
        TEST_SB_END();
        Skip_S1(3,                                              "long_term_frame_id_bits");
        auto n1 = MAX_REF_MV_STACK_SIZE - 1;
        Skip_ns(n1,                                             "seq_max_drl_bits_minus1");
        Skip_SB(                                                "allow_frame_max_drl_bits");
        auto n2 = MAX_REF_BV_STACK_SIZE - 1;
        Skip_ns(n2,                                             "seq_max_bvp_drl_bits_minus1");
        Skip_SB(                                                "allow_frame_max_bvp_drl_bits");
        Skip_S1(2,                                              "num_same_ref_compound");
        bool enable_tip, EnableTipOutput;
        TESTELSE_SB_GET(enable_tip,                             "enable_tip");
            bool disable_tip_output;
            Get_SB(disable_tip_output,                          "disable_tip_output");
            EnableTipOutput = !disable_tip_output;
            Skip_SB(                                            "enable_tip_hole_fill");
        TESTELSE_SB_ELSE(                                       "enable_tip");
            EnableTipOutput = false;
        TESTELSE_SB_END();
        Skip_SB(                                                "enable_mv_traj");
        Skip_SB(                                                "enable_bawp");
        Skip_SB(                                                "enable_cwp");
        Skip_SB(                                                "enable_imp_msk_bld");
        bool enable_df_sub_pu;
        Get_SB(enable_df_sub_pu,                                "enable_df_sub_pu");
        if (EnableTipOutput && enable_df_sub_pu)
            Skip_SB(                                            "enable_tip_explicit_qp");
        int8u enable_opfl_refine;
        Get_S1(2, enable_opfl_refine,                           "enable_opfl_refine");
        bool enable_refinemv;
        Get_SB(enable_refinemv,                                 "enable_refinemv");
        if (enable_tip && (enable_opfl_refine != 0 || enable_refinemv))
            Skip_SB(                                            "enable_tip_refinemv");
        Skip_SB(                                                "enable_bru");
        Skip_SB(                                                "enable_adaptive_mvd");
        Skip_SB(                                                "enable_mvd_sign_derive");
        Skip_SB(                                                "enable_flex_mvres");
        if (single_picture_header_flag) {
        }
        else {
            Skip_SB(                                            "enable_global_motion");
        }
        Skip_SB(                                                "enable_short_refresh_frame_flags");
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_scc_config() 
{
    Element_Begin1("sequence_scc_config");
    int8u seq_force_screen_content_tools;
    if (single_picture_header_flag) {
        seq_force_screen_content_tools = SELECT_SCREEN_CONTENT_TOOLS;
    }
    else {
        TESTELSE_SB_SKIP(                                       "seq_choose_screen_content_tools");
            seq_force_screen_content_tools = SELECT_SCREEN_CONTENT_TOOLS;
        TESTELSE_SB_ELSE(                                       "seq_choose_screen_content_tools");
            Get_S1(1, seq_force_screen_content_tools,           "seq_force_screen_content_tools");
        TESTELSE_SB_END();
        if (seq_force_screen_content_tools > 0) {
            TESTELSE_SB_SKIP(                                   "seq_choose_integer_mv");
            TESTELSE_SB_ELSE(                                   "seq_choose_integer_mv");
                Skip_S1(1,                                      "seq_force_integer_mv");
            TESTELSE_SB_END();
        }
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_transform_quant_entropy_config() 
{
    Element_Begin1("sequence_transform_quant_entropy_config");
    TESTELSE_SB_SKIP(                                           "enable_fsc");
    TESTELSE_SB_ELSE(                                           "enable_fsc");
        Skip_SB(                                                "enable_idtx_intra");
    TESTELSE_SB_END();
    Skip_SB(                                                    "enable_intra_ist");
    Skip_SB(                                                    "enable_inter_ist");
    if (Monochrome) {
    }
    else {
        Skip_SB(                                                "enable_chroma_dctonly");
    }
    if (!single_picture_header_flag)
        Skip_SB(                                                "enable_inter_ddt");
    Skip_SB(                                                    "reduced_tx_part_set");
    if (Monochrome) {
    }
    else {
        Skip_SB(                                                "enable_cctx");
    }
    bool enable_tcq, choose_tcq_per_frame;
    Get_SB(enable_tcq,                                          "enable_tcq");
    if (enable_tcq && !single_picture_header_flag)
        Get_SB(choose_tcq_per_frame,                            "choose_tcq_per_frame");
    else
        choose_tcq_per_frame = false;
    if (enable_tcq && !choose_tcq_per_frame) {
    }
    else {
        Skip_SB(                                                "enable_parity_hiding");
    }
    if (single_picture_header_flag) {
    }
    else {
        TEST_SB_SKIP(                                           "enable_avg_cdf");
            Skip_SB(                                            "avg_cdf_type");
        TEST_SB_END();
    }
    if (Monochrome) {
    }
    else {
        Skip_SB(                                                "separate_uv_delta_q");
    }
    bool equal_ac_dc_q;
    TESTELSE_SB_GET(equal_ac_dc_q,                              "equal_ac_dc_q");
    TESTELSE_SB_ELSE(                                           "equal_ac_dc_q");
        Skip_S1(5,                                              "base_y_dc_delta_q");
        Skip_SB(                                                "y_dc_delta_q_enabled");
    TESTELSE_SB_END();
    if (!Monochrome) {
        if (!equal_ac_dc_q) {
            Skip_S1(5,                                          "base_uv_dc_delta_q");
            Skip_SB(                                            "uv_dc_delta_q_enabled");
        }
        Skip_S1(5,                                              "base_uv_ac_delta_q");
        Skip_SB(                                                "uv_ac_delta_q_enabled");
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::seg_info(int8u numSegments)
{
    const int8u Segmentation_Feature_Bits[SEG_LVL_MAX] = { 9, 0, 0 };
    const int8u Segmentation_Feature_Signed[SEG_LVL_MAX] = { 1, 0, 0 };

    Element_Begin1("seg_info");
    for (int8u i = 0; i < numSegments; ++i) {
        for (int8u j = 0; j < SEG_LVL_MAX; ++j) {
            TEST_SB_SKIP(                                       "feature_enabled");
                auto bitsToRead = Segmentation_Feature_Bits[j];
                auto n = 1 + bitsToRead;
                if (Segmentation_Feature_Signed[j] == 1)
                    Skip_S2(n,                                  "feature_value");
                else
                    Skip_S2(bitsToRead,                         "feature_value");
            TEST_SB_END();
        }
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::sequence_filter_config() 
{
    Element_Begin1("sequence_filter_config");
    bool enable_gdf;
    Skip_SB(                                                    "disable_loopfilters_across_tiles");
    Skip_SB(                                                    "enable_cdef");
    Get_SB(enable_gdf,                                          "enable_gdf");
    if (enable_gdf && get_seq_sb_size() == BLOCK_64X64) {
        Skip_SB(                                                "gdf_unit_matches_sb_size");
    }
    else {
        // gdf_unit_matches_sb_size = 0
    }
    TEST_SB_SKIP(                                               "enable_restoration");
        Skip_SB(                                                "lr_tools_disable[ 0 ][ RESTORE_PC_WIENER ]");
        Skip_SB(                                                "lr_tools_disable[ 0 ][ RESTORE_WIENER_NONSEP ]");
        TEST_SB_SKIP(                                           "lr_tools_uv_present");
            Skip_SB(                                            "lr_tools_disable[ 1 ][ RESTORE_WIENER_NONSEP ]");
        TEST_SB_END();
    TEST_SB_END();
    TESTELSE_SB_SKIP(                                           "enable_ccso");
        Skip_SB(                                                "ccso_unit_matches_sb_size");
    TESTELSE_SB_ELSE(                                           "enable_ccso");
        // ccso_unit_matches_sb_size = 0
    TESTELSE_SB_END();
    if (single_picture_header_flag) {
    }
    else {
        TESTELSE_SB_SKIP(                                       "cdef_on_skip_txfm_always_on");
        TESTELSE_SB_ELSE(                                       "cdef_on_skip_txfm_always_on");
            Skip_SB(                                            "cdef_on_skip_txfm_disabled");
        TESTELSE_SB_END();
    }
    Skip_S1(2,                                                  "df_par_bits_minus_2");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::seq_decoder_model_info()
{
    Element_Begin1("seq_decoder_model_info");
    Skip_uvlc(                                                  "decoder_buffer_delay");
    Skip_uvlc(                                                  "encoder_buffer_delay");
    Skip_SB(                                                    "low_delay_mode_flag");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::temporal_delimiter_obu()
{
    Element_Begin1("temporal_delimiter_obu");
    SeenFrameHeader = false;
    Element_End0();

    if (Element_Size - Element_Offset) {
        BS_Begin();
        obu_end();
        BS_End();
    }

    FILLING_BEGIN_PRECISE();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::multistream_decoder_operation_obu()
{
#if MEDIAINFO_TRACE
    if (Trace_Activated)
    {
        //Parsing
        BS_Begin();

        Element_Begin1("multistream_decoder_operation_obu");
        int8u num_streams_minus_2;
        Get_S1 (3, num_streams_minus_2,                         "num_streams_minus_2");
        Skip_S1(5,                                              "multistream_profile_idc");
        Skip_S1(5,                                              "multistream_level_idx");
        Skip_SB(                                                "multistream_tier");
        TESTELSE_SB_SKIP(                                       "multistream_even_allocation_flag");
        TESTELSE_SB_ELSE(                                       "multistream_even_allocation_flag");
        Skip_S1(3,                                              "multistream_large_picture_idc");
        TESTELSE_SB_END();
        for (int8u i = 0; i < num_streams_minus_2 + 2; i++) {
            Skip_S1(5,                                          "sub_xlayer_id[ i ]");
            Skip_S1(5,                                          "sub_stream_max_profile[ i ]");
            Skip_S1(5,                                          "sub_stream_max_level[ i ]");
            Skip_SB(                                            "sub_stream_max_tier[ i ]");
        }
        Skip_SB(                                                "multistream_doh_constraint_flag");
        Element_End0();

        obu_end();
        BS_End();
    }
    else
#endif //MEDIAINFO_TRACE
        Skip_XX(Element_Size,                                   "Data");

    FILLING_BEGIN_PRECISE();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::multi_frame_header_obu()
{
    Element_Begin1("multi_frame_header_obu");
    Skip_XX(Element_Size,                                       "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::layer_config_record_obu()
{
    //Parsing
    BS_Begin();
    Element_Begin1("layer_config_record_obu");
    if (obu_xlayer_id == GLOBAL_XLAYER_ID) {
        int32u lcr_xlayer_map;
        int8u lcr_global_purpose_id;
        bool lcr_aggregate_info_present_flag, lcr_seq_profile_tier_level_info_present_flag, lcr_global_payload_present_flag, lcr_dependent_xlayers_flag, lcr_global_atlas_id_present_flag;
        Skip_S1( 3,                                             "lcr_global_config_record_id");
        Get_S4 (31, lcr_xlayer_map,                             "lcr_xlayer_map");
        Get_SB (    lcr_aggregate_info_present_flag,            "lcr_aggregate_info_present_flag");
        Get_SB (    lcr_seq_profile_tier_level_info_present_flag, "lcr_seq_profile_tier_level_info_present_flag");
        Get_SB (    lcr_global_payload_present_flag,            "lcr_global_payload_present_flag");
        Get_SB (    lcr_dependent_xlayers_flag,                 "lcr_dependent_xlayers_flag");
        Get_SB (    lcr_global_atlas_id_present_flag,           "lcr_global_atlas_id_present_flag");
        Get_S1 ( 7, lcr_global_purpose_id,                      "lcr_global_purpose_id"); Param_Info1(Av2_lcr_global_purpose_id(lcr_global_purpose_id));
        Skip_SB(                                                "lcr_doh_constraint_flag");
        Skip_SB(                                                "lcr_enforce_tile_alignment_flag");
        if (lcr_global_atlas_id_present_flag) {
            Skip_S1(3,                                          "lcr_global_atlas_id");
        }
        else {
            Skip_S1(3,                                          "lcr_reserved_zero_3bits");
        }
        Skip_S1(5,                                              "lcr_reserved_zero_5bits");
        if (lcr_aggregate_info_present_flag) {
            Element_Begin1("lcr_aggregate_info");
            Skip_S1(6,                                          "lcr_config_idc");
            Skip_S1(5,                                          "lcr_aggregate_level_idx");
            Skip_SB(                                            "lcr_max_tier_flag");
            Skip_S1(4,                                          "lcr_max_interop");
            Element_End0();
        }
        if (lcr_seq_profile_tier_level_info_present_flag) {
            for (int8u i = 0; i < 31; i++) {
                if (lcr_xlayer_map & (1 << i)) {
                    lcr_seq_profile_tier_level_info();
                }
            }
        }
        if (lcr_global_payload_present_flag) {
            BS_End(); //56 bits, 16 bits of aggregate information and 16 bits of profile, tier and level information per extended layer before
            for (int8u i = 0; i < 31 && Element_IsOK(); i++) {
                if (lcr_xlayer_map & (1 << i)) {
                    Element_Begin1("lcr_global_payload");
                    Element_Info1(i);
                    int64u lcr_data_size;
                    Get_leb128(lcr_data_size,                   "lcr_data_size");
                    if (lcr_data_size > Element_Size - Element_Offset) {
                        Trusted_IsNot("lcr_data_size is too big");
                        Element_End0();
                        break;
                    }
                    auto End = (Element_Size - Element_Offset - lcr_data_size) * 8;
                    BS_Begin();
                    if (lcr_dependent_xlayers_flag && i) {
                        Skip_S4(i,                              "lcr_num_dependent_xlayer_map");
                    }
                    lcr_xlayer_info(i, true, lcr_global_atlas_id_present_flag);
                    if (Data_BS_Remain() > End) {
                        Skip_BS(Data_BS_Remain() - End,         "lcr_remaining_payload_bits");
                    }
                    else if (Data_BS_Remain() < End) {
                        Trusted_IsNot("lcr_data_size is too small");
                    }
                    BS_End();
                    Element_End0();
                }
            }
            BS_Begin();
        }
    }
    else {
        bool lcr_profile_tier_level_info_present_flag, lcr_local_atlas_id_present_flag;
        Skip_S1(3,                                              "lcr_global_id");
        Skip_S1(3,                                              "lcr_local_id");
        Get_SB (   lcr_profile_tier_level_info_present_flag,    "lcr_profile_tier_level_info_present_flag");
        Get_SB (   lcr_local_atlas_id_present_flag,             "lcr_local_atlas_id_present_flag");
        if (lcr_profile_tier_level_info_present_flag) {
            lcr_seq_profile_tier_level_info();
        }
        if (lcr_local_atlas_id_present_flag) {
            Skip_S1(3,                                          "lcr_local_atlas_id");
        }
        else {
            Skip_S1(3,                                          "lcr_reserved_zero_3bits");
        }
        Skip_S1(5,                                              "lcr_reserved_zero_5bits");
        lcr_xlayer_info(obu_xlayer_id, false, lcr_local_atlas_id_present_flag);
    }
    Element_End0();

    if (Element_IsOK()) {
        obu_end();
    }
    BS_End();
}

//---------------------------------------------------------------------------
void File_Av2::lcr_seq_profile_tier_level_info()
{
    Element_Begin1("lcr_seq_profile_tier_level_info");
    int8u lcr_seq_profile_idc, lcr_max_level_idx;
    Get_S1(5, lcr_seq_profile_idc,                              "lcr_seq_profile_idc"); Param_Info1(Av2_seq_profile_idc(lcr_seq_profile_idc));
    Get_S1(5, lcr_max_level_idx,                                "lcr_max_level_idx"); Param_Info1(Av2_seq_level_idx(lcr_max_level_idx));
    Skip_SB(                                                    "lcr_tier_flag");
    Skip_S1(3,                                                  "lcr_max_mlayer_count");
    Skip_S1(2,                                                  "lcr_reserved_2bits");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::lcr_xlayer_info(int8u xlayer_id, bool is_global, bool atlas_id_present)
{
    Element_Begin1("lcr_xlayer_info");
    Element_Info1(xlayer_id);
    bool lcr_rep_info_present_flag, lcr_xlayer_purpose_present_flag, lcr_xlayer_color_info_present_flag, lcr_embedded_layer_info_present_flag;
    Get_SB (lcr_rep_info_present_flag,                          "lcr_rep_info_present_flag");
    Get_SB (lcr_xlayer_purpose_present_flag,                    "lcr_xlayer_purpose_present_flag");
    Get_SB (lcr_xlayer_color_info_present_flag,                 "lcr_xlayer_color_info_present_flag");
    Get_SB (lcr_embedded_layer_info_present_flag,               "lcr_embedded_layer_info_present_flag");
    if (lcr_rep_info_present_flag) {
        Element_Begin1("lcr_rep_info");
        bool lcr_format_info_present_flag, crop_window_present_flag;
        Skip_uvlc(                                              "lcr_max_pic_width");
        Skip_uvlc(                                              "lcr_max_pic_height");
        Get_SB (lcr_format_info_present_flag,                   "lcr_format_info_present_flag");
        Get_SB (crop_window_present_flag,                       "crop_window_present_flag");
        if (lcr_format_info_present_flag) {
            Skip_uvlc(                                          "lcr_bit_depth_idc");
            Skip_uvlc(                                          "lcr_chroma_format_idc");
        }
        if (crop_window_present_flag) {
            Skip_uvlc(                                          "crop_win_left_offset");
            Skip_uvlc(                                          "crop_win_right_offset");
            Skip_uvlc(                                          "crop_win_top_offset");
            Skip_uvlc(                                          "crop_win_bottom_offset");
        }
        Element_End0();
    }
    if (lcr_xlayer_purpose_present_flag) {
        Skip_S1(7,                                              "lcr_xlayer_purpose_id");
    }
    if (lcr_xlayer_color_info_present_flag) {
        Element_Begin1("lcr_xlayer_color_info");
        int64u layer_color_description_idc;
        Get_rg (2, layer_color_description_idc,                 "layer_color_description_idc");
        if (layer_color_description_idc == 0) { // Explicitly signaled
            Skip_S1(8,                                          "layer_color_primaries");
            Skip_S1(8,                                          "layer_transfer_characteristics");
            Skip_S1(8,                                          "layer_matrix_coefficients");
        }
        Skip_SB(                                                "layer_full_range_flag");
        Element_End0();
    }
    byte_alignment();
    if (lcr_embedded_layer_info_present_flag) {
        Element_Begin1("lcr_embedded_layer_info");
        int8u lcr_mlayer_map;
        Get_S1 (8, lcr_mlayer_map,                              "lcr_mlayer_map");
        bool IsFirst = true;
        for (int8u i = 0; i < 8; i++) {
            if (lcr_mlayer_map & (1 << i)) {
                Element_Begin1("mlayer");
                Element_Info1(i);
                int8u lcr_layer_type, lcr_auxiliary_type = (int8u)-1, lcr_view_type;
                bool lcr_same_sh_max_resolution_flag;
                Skip_S1(4,                                      "lcr_tlayer_map");
                if (atlas_id_present) {
                    Skip_S1(8,                                  "lcr_layer_atlas_segment_id");
                    Skip_S1(8,                                  "lcr_priority_order");
                    Skip_S1(8,                                  "lcr_rendering_method");
                }
                Get_S1 (8, lcr_layer_type,                      "lcr_layer_type"); Param_Info1(Av2_lcr_layer_type(lcr_layer_type));
                if (lcr_layer_type == 1) { // Auxiliary
                    Get_S1 (8, lcr_auxiliary_type,              "lcr_auxiliary_type"); Param_Info1(Av2_lcr_auxiliary_type(lcr_auxiliary_type));
                }
                Get_S1 (8, lcr_view_type,                       "lcr_view_type"); Param_Info1(Av2_lcr_view_type(lcr_view_type));
                if (lcr_view_type == 4) { // Explicit
                    Skip_S1(8,                                  "lcr_view_id");
                }
                if (i) {
                    Skip_S1(i,                                  "lcr_dependent_layer_map");
                }
                Get_SB (lcr_same_sh_max_resolution_flag,        "lcr_same_sh_max_resolution_flag");
                if (!lcr_same_sh_max_resolution_flag) {
                    Skip_uvlc(                                  "lcr_max_expected_width");
                    Skip_uvlc(                                  "lcr_max_expected_height");
                }
                byte_alignment();
                Element_End0();

                FILLING_BEGIN();
                    auto& XLayer = XLayers[xlayer_id];
                    if (IsFirst && XLayer.lcr_layer_type == (int8u)-1) { //The first embedded layer gives the role of the extended layer
                        XLayer.lcr_layer_type = lcr_layer_type;
                        XLayer.lcr_auxiliary_type = lcr_auxiliary_type;
                        XLayer.lcr_view_type = lcr_view_type;
                    }
                    IsFirst = false;
                FILLING_END();
            }
        }
        Element_End0();
    }
    else if (is_global && atlas_id_present) {
        Skip_S1(8,                                              "lcr_xlayer_atlas_segment_id");
        Skip_S1(8,                                              "lcr_xlayer_priority_order");
        Skip_S1(8,                                              "lcr_xlayer_rendering_method");
    }
    Element_End0();

    FILLING_BEGIN();
        if (atlas_id_present)
            XLayers[xlayer_id].lcr_atlas = true;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::atlas_segment_info_obu()
{
    Element_Begin1("atlas_segment_info_obu");
    Skip_XX(Element_Size,                                       "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::operating_point_set_obu()
{
    //Parsing
    BS_Begin();
    Element_Begin1("operating_point_set_obu");
    int8u ops_cnt;
    Skip_SB(                                                    "ops_reset_flag");
    Skip_S1(4,                                                  "ops_id");
    Get_S1 (3, ops_cnt,                                         "ops_cnt");
    if (ops_cnt) {
        bool ops_intent_present_flag;
        Skip_S1(4,                                              "ops_priority");
        Skip_S1(7,                                              "ops_intent");
        Get_SB (   ops_intent_present_flag,                     "ops_intent_present_flag");
        Skip_SB(                                                "ops_ptl_present_flag");
        Skip_SB(                                                "ops_color_info_present_flag");
        if (obu_xlayer_id == GLOBAL_XLAYER_ID) {
            Skip_S1(2,                                          "ops_mlayer_info_idc");
        }
        else {
            Skip_S1(2,                                          "ops_reserved_2bits");
        }
        BS_End(); //24 bits before
        for (int8u i = 0; i < ops_cnt && Element_IsOK(); i++) {
            Element_Begin1("operating_point");
            Element_Info1(i);
            int64u ops_data_size;
            Get_leb128(ops_data_size,                           "ops_data_size");
            if (ops_data_size > Element_Size - Element_Offset) {
                Trusted_IsNot("ops_data_size is too big");
                Element_End0();
                break;
            }
            auto End = (Element_Size - Element_Offset - ops_data_size) * 8;
            BS_Begin();
            if (ops_intent_present_flag) {
                Skip_S1(7,                                      "ops_intent_op");
            }
            if (Data_BS_Remain() > End) {
                Skip_BS(Data_BS_Remain() - End,                 "(Not parsed)");
            }
            else if (Data_BS_Remain() < End) {
                Trusted_IsNot("ops_data_size is too small");
            }
            BS_End();
            Element_End0();
        }
        BS_Begin();
    }
    Element_End0();

    if (Element_IsOK()) {
        obu_end();
    }
    BS_End();
}

//---------------------------------------------------------------------------
void File_Av2::buffer_removal_timing_obu()
{
    Element_Begin1("buffer_removal_timing_obu");
    Skip_XX(Element_Size,                                       "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::quantizer_matrix_obu()
{
    Element_Begin1("quantizer_matrix_obu");
    Skip_XX(Element_Size,                                       "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::film_grain_obu()
{
    Element_Begin1("film_grain_obu");
    Skip_XX(Element_Size,                                       "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::content_interpretation_obu()
{
    //Parsing
    BS_Begin();

    Element_Begin1("content_interpretation_obu");
    int8u ci_scan_type_idc;
    bool ci_color_description_present_flag, ci_chroma_sample_position_present_flag, ci_aspect_ratio_info_present_flag, ci_timing_info_present_flag;
    Get_S1(2, ci_scan_type_idc,                                 "ci_scan_type_idc");            Param_Info1(Av2_scan_type_idc(ci_scan_type_idc));
    Get_SB(ci_color_description_present_flag,                   "ci_color_description_present_flag");
    Get_SB(ci_chroma_sample_position_present_flag,              "ci_chroma_sample_position_present_flag");
    Get_SB(ci_aspect_ratio_info_present_flag,                   "ci_aspect_ratio_info_present_flag");
    Get_SB(ci_timing_info_present_flag,                         "ci_timing_info_present_flag");
    Skip_S1(2,                                                  "ci_reserved_2bit");
    int8u ci_color_primaries{ 2 };
    int8u ci_transfer_characteristics{ 2 };
    int8u ci_matrix_coefficients{ 2 };
    bool ci_full_range_flag{};
    if (ci_color_description_present_flag) {
        int64u ci_color_description_idc;
        Get_rg(2, ci_color_description_idc,                     "ci_color_description_idc");    Param_Info1(Av2_color_description_idc(static_cast<int8u>(ci_color_description_idc)));
        if (ci_color_description_idc == 0) { // Explicitly signaled
            Get_S1(8, ci_color_primaries,                       "ci_color_primaries");          Param_Info1(Mpegv_colour_primaries(ci_color_primaries));
            Get_S1(8, ci_transfer_characteristics,              "ci_transfer_characteristics"); Param_Info1(Mpegv_transfer_characteristics(ci_transfer_characteristics));
            Get_S1(8, ci_matrix_coefficients,                   "ci_matrix_coefficients");      Param_Info1(Mpegv_matrix_coefficients(ci_matrix_coefficients));
        }
        else {
            switch (ci_color_description_idc) {
            case 1: // BT.709 SDR
                ci_color_primaries = 1; ci_transfer_characteristics = 1; ci_matrix_coefficients = 1; break;
            case 2: // BT.2100 PQ
                ci_color_primaries = 9; ci_transfer_characteristics = 16; ci_matrix_coefficients = 9; break;
            case 3: // BT.2100 HLG
                ci_color_primaries = 9; ci_transfer_characteristics = 18; ci_matrix_coefficients = 9; break;
            case 4: // sRGB
                ci_color_primaries = 1; ci_transfer_characteristics = 13; ci_matrix_coefficients = 0; break;
            case 5: // sYCC
                ci_color_primaries = 1; ci_transfer_characteristics = 13; ci_matrix_coefficients = 6; break;
            }
        }
        Get_SB(ci_full_range_flag,                              "ci_full_range_flag");
    }
    int32u ci_chroma_sample_position_top{}, ci_chroma_sample_position_bottom{};
    if (ci_chroma_sample_position_present_flag) {
        Get_uvlc(ci_chroma_sample_position_top,                 "ci_chroma_sample_position_top");
        if (ci_scan_type_idc != 1)
            Get_uvlc(ci_chroma_sample_position_bottom,          "ci_chroma_sample_position_bottom");
    }
    if (ci_aspect_ratio_info_present_flag) {
        int8u ci_aspect_ratio_idc;
        Get_S1(8, ci_aspect_ratio_idc,                          "ci_aspect_ratio_idc");
        if (ci_aspect_ratio_idc == 255) {
            Skip_uvlc(                                          "ci_sar_width");
            Skip_uvlc(                                          "ci_sar_height");
        }
    }
    float64 framerate{};
    bool equal_picture_interval;
    if (ci_timing_info_present_flag) {
        Element_Begin1("timing_info");
        int32u num_units_in_display_tick, time_scale;
        Get_S4(32, num_units_in_display_tick,                   "num_units_in_display_tick");
        Get_S4(32, time_scale,                                  "time_scale");
        framerate = static_cast<float64>(time_scale) / num_units_in_display_tick;
        TEST_SB_GET(equal_picture_interval,                     "equal_picture_interval");
        int32u num_ticks_per_picture_minus_1;
            Get_uvlc(num_ticks_per_picture_minus_1,             "num_ticks_per_picture_minus_1");
            framerate /= num_ticks_per_picture_minus_1 + 1;
        TEST_SB_END();
        Element_End0();
    }
    Element_End0();

    obu_end();
    BS_End();

    //Filling
    FILLING_BEGIN_PRECISE();
    if (ci_color_description_present_flag)
    {
        auto& XLayer = XLayers[obu_xlayer_id];
        XLayer.ColorDescriptionPresent = ci_color_description_present_flag;
        XLayer.ColorPrimaries = ci_color_primaries;
        XLayer.TransferCharacteristics = ci_transfer_characteristics;
        XLayer.MatrixCoefficients = ci_matrix_coefficients;
        XLayer.FullRange = ci_full_range_flag;
    }
    if (FirstXLayer != (int8u)-1 && obu_xlayer_id != FirstXLayer) //Not the extended layer of the first video stream
        return;
    if (ci_color_description_present_flag)
    {
        ColorDescriptionPresent = ci_color_description_present_flag;
        ColorPrimaries = ci_color_primaries;
        TransferCharacteristics = ci_transfer_characteristics;
        MatrixCoefficients = ci_matrix_coefficients;
        FullRange = ci_full_range_flag;
    }
    if (ci_chroma_sample_position_present_flag) {
        Fill(Stream_Video, 0, "ChromaSubsampling_Position", __T("Type ") + Ztring::ToZtring(ci_chroma_sample_position_top));
        if (ci_scan_type_idc != 1 && ci_chroma_sample_position_bottom != ci_chroma_sample_position_top)
            Fill(Stream_Video, 0, "ChromaSubsampling_Position", __T("Type ") + Ztring::ToZtring(ci_chroma_sample_position_bottom));
    }
    if (ci_timing_info_present_flag) {
        Fill(Stream_Video, 0, Video_FrameRate, framerate, 3);
        if (equal_picture_interval)
            Fill(Stream_Video, 0, Video_FrameRate_Mode, "Constant");
    }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::padding_obu()
{
    Element_Begin1("padding_obu");
    Skip_XX(Element_Size,                                       "Padding");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_unit(int64u metadata_type, int64u metadataPayloadSize)
{
    auto Element_Size_Save = Element_Size;
    if (metadataPayloadSize > Element_Size - Element_Offset) {
        Trusted_IsNot("payload_size");
        metadataPayloadSize = Element_Size - Element_Offset;
    }
    Element_Size = Element_Offset + metadataPayloadSize;

    switch (metadata_type) {
    case 1: metadata_hdr_cll(); break;
    case 2: metadata_hdr_mdcv(); break;
    case 3: metadata_itu_t_t35(); break;
    case 4: metadata_timecode(); break;
    case 5: metadata_decoded_frame_hash(); break;
    case 6: metadata_banding_hints(); break;
    case 7: metadata_icc_profile(); break;
    case 8: metadata_scan_type(); break;
    case 9: metadata_temporal_point_info(); break;
    case 10: metadata_user_data_unregistered(); break;
    default: Skip_XX(Element_Size - Element_Offset,             "(Unknown)");
    }

    if (Element_Size - Element_Offset)
        Skip_XX(Element_Size - Element_Offset,                  "metadata_unit_remaining_bit");

    Element_Size = Element_Size_Save;
}

//---------------------------------------------------------------------------
void File_Av2::metadata_short_obu()
{
    Element_Begin1("metadata_short_obu");
    Element_Begin1("muh");
    BS_Begin();
    Skip_SB(                                                    "metadata_is_suffix");
    Skip_S1(3,                                                  "muh_layer_idc");
    bool muh_cancel_flag;
    Get_SB(muh_cancel_flag,                                     "muh_cancel_flag");
    Skip_S1(3,                                                  "muh_persistence_idc");
    BS_End();
    int64u metadata_type;
    Get_leb128(metadata_type,                                   "metadata_type"); Param_Info1(Av2_metadata_type(static_cast<int8u>(metadata_type)));
    Element_End0();
    if (!muh_cancel_flag && (Element_Size - Element_Offset) > 1) {
        metadata_unit(metadata_type, Element_Size - Element_Offset - 1);
    }
    Element_End0();
    if (Element_Size - Element_Offset) {
        BS_Begin();
        obu_end();
        BS_End();
    }

    FILLING_BEGIN_PRECISE();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_group_obu()
{
    Element_Begin1("metadata_group_obu");
    BS_Begin();
    Skip_SB(                                                    "metadata_is_suffix");
    Skip_S1(2,                                                  "metadata_necessity_idc");
    Skip_S1(5,                                                  "metadata_application_id");
    BS_End();
    int64u metadata_unit_cnt_minus_1;
    Get_leb128(metadata_unit_cnt_minus_1,                       "metadata_unit_cnt_minus_1");
    if (metadata_unit_cnt_minus_1 > Element_Size) {
        Reject();
        return;
    }
    for (int64u i = 0; i <= metadata_unit_cnt_minus_1; ++i) {
        Element_Begin1("metadata_unit");
        Element_Begin1("muh");
        int64u metadata_type;
        Get_leb128(metadata_type,                               "metadata_type"); Param_Info1(Av2_metadata_type(static_cast<int8u>(metadata_type)));
        BS_Begin();
        int8u muh_header_size;
        Get_S1(7, muh_header_size,                              "muh_header_size");
        bool muh_cancel_flag;
        Get_SB(muh_cancel_flag,                                 "muh_cancel_flag");
        BS_End();
        auto Element_Offset_Header_Begin = Element_Offset;
        int64u muh_payload_size{};
        if (!muh_cancel_flag) {
            Get_leb128(muh_payload_size,                        "muh_payload_size"); 
            BS_Begin();
            int8u muh_layer_idc;
            Get_S1 (3, muh_layer_idc,                           "muh_layer_idc");
            Skip_S1(3,                                          "muh_persistence_idc");
            Skip_S1(8,                                          "muh_priority");
            Skip_S1(2,                                          "muh_reserved_zero_2bits");
            BS_End();
            if (muh_layer_idc == 3) {
                if (obu_xlayer_id == GLOBAL_XLAYER_ID) {
                    int32u muh_xlayer_map;
                    Get_B4(muh_xlayer_map,                      "muh_xlayer_map");
                    for (int8u n = 0; n < 31; ++n) {
                        if (muh_xlayer_map & (0x1 << n)) {
                            Skip_B1(                            "muh_mlayer_map");
                        }
                    }
                }
                else {
                    Skip_B1(                                    "muh_mlayer_map");
                }
            }
        }
        auto headerRemainingBytes = muh_header_size - (Element_Offset - Element_Offset_Header_Begin);
        Skip_XX(headerRemainingBytes,                           "muh_header_extension_bytes");
        Element_End0();
        if (!muh_cancel_flag) {
            metadata_unit(metadata_type, muh_payload_size);
        }
        Element_End0();
    }
    Element_End0();
    if (Element_Size - Element_Offset) {
        BS_Begin();
        obu_end();
        BS_End();
    }

    FILLING_BEGIN_PRECISE();
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_itu_t_t35()
{
    Element_Begin1("metadata_itu_t_t35");

    #if defined(MEDIAINFO_T35_YES)
        //Parsing
        if (!T35_Parser)
        {
            T35_Parser=new File_T35(this, &HDR, nullptr, &DV_RPU_data);
            Open_Buffer_Init(T35_Parser);
        }
        if (!T35_Parser->AspectRatio)
        {
            const auto Height=Retrieve_Value(Stream_Video, 0, Video_Height).To_float64();
            if (Height)
                T35_Parser->AspectRatio=Retrieve_Value(Stream_Video, 0, Video_Width).To_float64()/Height;
        }
        T35_Parser->FrameInfo.PCR=FrameInfo.PCR;
        T35_Parser->FrameInfo.PTS=FrameInfo.PTS;
        T35_Parser->FrameInfo.DTS=FrameInfo.DTS;
        Open_Buffer_Continue(T35_Parser);
        Merge_Conformance(*T35_Parser);
        if (T35_Parser->GA94_03_IsPresent)
        {
            MustExtendParsingDuration=true;
            Buffer_TotalBytes_Fill_Max=(int64u)-1; //Disabling this feature for this format, this is done in the parser
        }
    #else //defined(MEDIAINFO_T35_YES)
        Skip_XX(Element_Size-Element_Offset,                    "Data");
    #endif //defined(MEDIAINFO_T35_YES)

    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_hdr_cll()
{
    Element_Begin1("metadata_hdr_cll");

    //Parsing
    Get_LightLevel(maximum_content_light_level, maximum_frame_average_light_level);
    
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_hdr_mdcv()
{
    Element_Begin1("metadata_hdr_mdcv");

    //Parsing
    auto& HDR_Format = HDR[Video_HDR_Format][HdrFormat_SmpteSt2086];
    if (HDR_Format.empty())
    {
        HDR_Format = __T("SMPTE ST 2086");
        HDR[Video_HDR_Format_Compatibility][HdrFormat_SmpteSt2086] = "HDR10";
    }
    Get_MasteringDisplayColorVolume(HDR[Video_MasteringDisplay_ColorPrimaries][HdrFormat_SmpteSt2086], HDR[Video_MasteringDisplay_Luminance][HdrFormat_SmpteSt2086], MdcvFormat_Av2);
    
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_timecode()
{
    BS_Begin();
    Element_Begin1("metadata_timecode");
    Skip_S1(5,                                                  "counting_type");
    bool full_timestamp_flag;
    Get_SB(full_timestamp_flag,                                 "full_timestamp_flag");
    Skip_SB(                                                    "discontinuity_flag");
    Skip_SB(                                                    "cnt_dropped_flag");
    Skip_S2(9,                                                  "n_frames");
    if (full_timestamp_flag) {
        Skip_S1(6,                                              "seconds_value");
        Skip_S1(6,                                              "minutes_value");
        Skip_S1(5,                                              "hours_value");
    }
    else {
        TEST_SB_SKIP(                                           "seconds_flag");
            Skip_S1(6,                                          "seconds_value");
            TEST_SB_SKIP(                                       "minutes_flag");
                Skip_S1(6,                                      "minutes_value");
                TEST_SB_SKIP(                                   "hours_flag");
                    Skip_S1(5,                                  "hours_value");
                TEST_SB_END();
            TEST_SB_END();
        TEST_SB_END();
    }
    int8u time_offset_length;
    Get_S1(5, time_offset_length,                               "time_offset_length");
    if (time_offset_length > 0) {
        Skip_BS(time_offset_length,                             "time_offset_value");
    }
    Element_End0();
    byte_alignment();
    BS_End();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_banding_hints()
{
#if MEDIAINFO_TRACE
    if (Trace_Activated)
    {
        BS_Begin();
        Element_Begin1("metadata_banding_hints");
        bool coding_banding_present_flag;
        Get_SB(coding_banding_present_flag,                     "coding_banding_present_flag");
        Skip_SB(                                                "source_banding_present_flag");
        if (coding_banding_present_flag) {
            TEST_SB_SKIP(                                       "banding_hints_flag");
                bool three_color_components_flag;
                Get_SB(three_color_components_flag,             "three_color_components_flag");
                auto numComponents = three_color_components_flag ? 3 : 1;
                for (int8u plane = 0; plane < numComponents; ++plane) {
                    TEST_SB_SKIP(                               "banding_in_component_present_flag");
                        Skip_S1(6,                              "max_band_width_minus_4");
                        Skip_S1(4,                              "max_band_step_minus_1");
                    TEST_SB_END();
                }
                TEST_SB_SKIP(                                   "band_units_information_present_flag");
                    int8u num_band_units_rows_minus_1, num_band_units_cols_minus_1;
                    Get_S1(5, num_band_units_rows_minus_1,      "num_band_units_rows_minus_1");
                    Get_S1(5, num_band_units_cols_minus_1,      "num_band_units_cols_minus_1");
                    TEST_SB_SKIP(                               "varying_size_band_units_flag");
                        Skip_S1(3,                              "band_block_in_luma_samples");
                        for (int8u r = 0; r <= num_band_units_rows_minus_1; r++) {
                            Skip_S1(5,                          "vert_size_in_band_blocks_minus_1");
                        }
                        for (int8u c = 0; c <= num_band_units_cols_minus_1; c++) {
                            Skip_S1(5,                          "horz_size_in_band_blocks_minus_1");
                        }
                    TEST_SB_END();
                    for (int8u r = 0; r <= num_band_units_rows_minus_1; r++) {
                        for (int8u c = 0; c <= num_band_units_cols_minus_1; c++) {
                            Skip_SB(                            "banding_in_band_unit_present_flag");
                        }
                    }
                TEST_SB_END();
            TEST_SB_END();
        }
        Element_End0();
        byte_alignment();
        BS_End();
    } else
#endif //MEDIAINFO_TRACE
        Skip_XX(Element_Size-Element_Offset,                    "Data");
}

//---------------------------------------------------------------------------
void File_Av2::metadata_icc_profile()
{
    Element_Begin1("metadata_icc_profile");
#if defined(MEDIAINFO_ICC_YES)
    File_Icc ICC_Parser;
    ICC_Parser.StreamKind = Stream_Video;
    ICC_Parser.IsAdditional = true;
    Open_Buffer_Init(&ICC_Parser);
    Open_Buffer_Continue(&ICC_Parser);
    Open_Buffer_Finalize(&ICC_Parser);
    Merge(ICC_Parser, Stream_Video, 0, 0);
#else
    Skip_XX(Element_Size-Element_Offset,                        "icc_profile_data_payload_bytes");
#endif
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_scan_type()
{
    Element_Begin1("metadata_scan_type");
    BS_Begin();
    Skip_S1(5,                                                  "mps_pic_struct_type");
    Skip_S1(2,                                                  "mps_source_scan_type_idc");
    Skip_S1(1,                                                  "mps_duplicate_flag");
    BS_End();
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_temporal_point_info()
{
    Element_Begin1("metadata_temporal_point_info");
    int64u frame_presentation_time;
    Get_leb128(frame_presentation_time,                         "frame_presentation_time");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_decoded_frame_hash()
{
    Element_Begin1("metadata_decoded_frame_hash");
    bool per_plane, is_monochrome;
    BS_Begin();
    Skip_S1(4,                                                  "hash_type");
    Get_SB (per_plane,                                          "per_plane");
    Skip_SB(                                                    "has_grain");
    Get_SB (is_monochrome,                                      "is_monochrome");
    Skip_SB(                                                    "reserved");
    BS_End();
    if (per_plane) {
        int8u numPlanes = is_monochrome ? 1 : 3;
        for (int8u i = 0; i < numPlanes; ++i) {
            Skip_L2(                                            "plane_hash[ i ]");
        }
    }
    else {
        Skip_L2(                                                "frame_hash");
    }
    BS_End();
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::metadata_user_data_unregistered()
{
    Element_Begin1("metadata_user_data_unregistered");
    Skip_UUID(                                                  "uuid_iso_iec_11578");
    Skip_XX(Element_Size - Element_Offset,                      "user_data_payload_byte");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::frame_header(bool isFirst)
{
    Element_Begin1("frame_header");
    if (isFirst)
        SeenFrameHeader = 1;
    Element_End0();

    FILLING_BEGIN();
    if (isFirst && sequence_header_Parsed) {
        Frame_Count++;
        if (!Status[IsAccepted]) {
            if (Frame_Count == 1) {
                Buffer_MaximumSize *= 4; // Frames may be big
            }
            if (Frame_Count >= Frame_Count_Valid) {
                Accept();
            }
        }
        if (!Status[IsFilled] && Frame_Count >= (Frame_Count_Valid << 2) && !(MustExtendParsingDuration && Config->ParseSpeed >= 0.3 && Frame_Count < 512)) { //Caption services may start later, same count of frames as for AVC
            Fill();
            if (Config->ParseSpeed <= 1.0) {
                Finish();
            }
        }
    }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Av2::tile_params(int16u frameWidth, int16u frameHeight, int8u /*uniformSbSize*/, int8u sbSize, bool isBridge)
{
    const int8u Num_4x4_Blocks_Wide[BLOCK_SIZES] = {
        1, 1, 2, 2, 2, 4, 4, 4, 8, 8, 8,
        16, 16, 16, 32, 32, 32, 64, 64, 1, 4, 2, 8, 4, 16,
        1, 8, 2, 16, 1, 16
    };

    const int8u Mi_Width_Log2[BLOCK_SIZES] = {
        0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3,
        4, 4, 4, 5, 5, 5, 6, 6, 0, 2, 1, 3, 2, 4,
        0, 3, 1, 4, 0, 4,
    };

    #define reserved (int8u)-1

    const int8u Tile_Width_Scaling_Factor[2][31] = {
        {4, 4, 4, 4, 4, 4,
        4, 4, 4, 4, 4, 4, 4, 4,
        4, 4, 4, 4, 8, 8, 8, 8,
        reserved, reserved, reserved,
        reserved, reserved, reserved,
        reserved, reserved, reserved},
        {4, 4, 4, 4, 4, 4,
        4, 4, 4, 4, 4, 4, 4, 4,
        8, 8, 8, 8, 16, 16, 16, 16,
        reserved, reserved, reserved,
        reserved, reserved, reserved,
        reserved, reserved, reserved}
    };

    const int8u Tile_Area_Scaling_Factor[2][31] = {
        {4, 4, 4, 4, 4, 4,
        4, 4, 4, 4, 4, 4, 4, 4,
        8, 8, 8, 8, 16, 16, 16, 16,
        reserved, reserved, reserved,
        reserved, reserved, reserved,
        reserved, reserved, reserved},
        {4, 4, 4, 4, 4, 4,
        4, 4, 4, 4, 4, 4, 4, 4,
        16, 16, 16, 16, 32, 32, 32, 32,
        reserved, reserved, reserved,
        reserved, reserved, reserved,
        reserved, reserved, reserved}
    };

    #undef reserved

    Element_Begin1("tile_params");
    auto miCols = 2 * ((frameWidth + 7) >> 3);
    auto miRows = 2 * ((frameHeight + 7) >> 3);
    auto sb4x4 = Num_4x4_Blocks_Wide[sbSize];
    auto sbShift = Mi_Width_Log2[sbSize];
    auto sbCols = (miCols + sb4x4 - 1) >> sbShift;
    auto sbRows = (miRows + sb4x4 - 1) >> sbShift;
    int maxTileWidthSb{}, maxTileAreaSb{};
    if (seq_level_idx != 31 && Tile_Area_Scaling_Factor[seq_tier][seq_level_idx] != (int8u)-1) { //Level 31 (no level) or reserved level: no constraint
        maxTileWidthSb = (Tile_Width_Scaling_Factor[seq_tier][seq_level_idx] * MAX_TILE_WIDTH) >> (sbShift + 4);
        maxTileAreaSb = (Tile_Area_Scaling_Factor[seq_tier][seq_level_idx] * MAX_TILE_AREA) >> (2 * (sbShift + 2) + 2);
    }
    else {
        maxTileWidthSb = sbCols;
        maxTileAreaSb = sbCols * sbRows;
    }
    auto minLog2TileCols = tile_log2(maxTileWidthSb, sbCols);
    auto maxLog2TileCols = tile_log2(1, std::min(sbCols, MAX_TILE_COLS));
    auto maxLog2TileRows = tile_log2(1, std::min(sbRows, MAX_TILE_ROWS));
    auto minLog2Tiles = std::max(minLog2TileCols, tile_log2(maxTileAreaSb, sbRows * sbCols));
    bool uniform_tile_spacing_flag;
    if (isBridge) {
        uniform_tile_spacing_flag = true;
    }
    else {
        Get_SB(uniform_tile_spacing_flag,                       "uniform_tile_spacing_flag");
    }
    auto tileColsLog2 = minLog2TileCols;
    if (uniform_tile_spacing_flag) {
        if (!isBridge) {
            while (tileColsLog2 < maxLog2TileCols) {
                TESTELSE_SB_SKIP(                               "increment_tile_cols_log2");
                    tileColsLog2 += 1;
                TESTELSE_SB_ELSE(                               "increment_tile_cols_log2");
                    break;
                TESTELSE_SB_END();
            }
        }
        auto minLog2TileRows = std::max(minLog2Tiles - tileColsLog2, 0);
        auto tileRowsLog2 = minLog2TileRows;
        if (!isBridge) {
            while (tileRowsLog2 < maxLog2TileRows) {
                TESTELSE_SB_SKIP(                               "increment_tile_rows_log2");
                    tileRowsLog2 += 1;
                TESTELSE_SB_ELSE(                               "increment_tile_cols_log2");
                    break;
                TESTELSE_SB_END();
            }
        }
    }
    else {
        auto widestTileSb = 1;
        auto startSb = 0;
        while (startSb < sbCols) {
            auto maxWidth = std::min(sbCols - startSb, maxTileWidthSb);
            int64u width_in_sbs_minus_1;
            Get_ns(maxWidth, width_in_sbs_minus_1,              "width_in_sbs_minus_1");
            auto sizeSb = static_cast<int>(width_in_sbs_minus_1) + 1;
            widestTileSb = std::max(sizeSb, widestTileSb);
            startSb += sizeSb;
        }
        startSb = 0;
        while (startSb < sbRows) {
            auto maxTileHeightSb = std::max(maxTileAreaSb / widestTileSb, 1);
            auto maxHeight = std::min(sbRows - startSb, maxTileHeightSb);
            int64u height_in_sbs_minus_1;
            Get_ns(maxHeight, height_in_sbs_minus_1,            "height_in_sbs_minus_1");
            auto sizeSb = static_cast<int>(height_in_sbs_minus_1) + 1;
            startSb += sizeSb;
        }
    }
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Av2::tile_group_obu()
{
    Element_Begin1("tile_group_obu");
    BS_Begin();
    bool is_first_tile_group, uncompressed_header_flag;
    Get_SB(is_first_tile_group,                                 "is_first_tile_group");
    if (Element_Code == 10 || Element_Code == 21) {
        Skip_SB(                                                "restricted_prediction_switch");
    }
    if (is_first_tile_group) {
        uncompressed_header_flag = true;
    }
    else {
        Get_SB(uncompressed_header_flag,                        "uncompressed_header_flag");
    }
    if (uncompressed_header_flag) {
        frame_header(is_first_tile_group);
    }
    Skip_BS(BS->Remain(), "(Not parsed)");
    BS_End();
    Element_End0();
}

//***************************************************************************
// Functions
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Av2::is_extensible_obu(int8u obu_type) const
{
    switch (obu_type)
    {
    case  1:
    case  3:
    case 16:
    case 24:
    case 18:
    case 17: return true;
    default: return false;
    }
}

//---------------------------------------------------------------------------
int8u File_Av2::get_seq_sb_size() const
{
    if (use_256x256_superblock) {
        return BLOCK_256X256;
    }
    else if (use_128x128_superblock) {
        return BLOCK_128X128;
    }
    else {
        return BLOCK_64X64;
    }
}

//---------------------------------------------------------------------------
int File_Av2::tile_log2(int blkSize, int target) const
{
    int k;
    for (k = 0; (blkSize << k) < target; ++k) {}
    return k;
}

//***************************************************************************
// Custom functions for common code
//***************************************************************************

//---------------------------------------------------------------------------
void File_Av2::obu_end()
{
    if (is_extensible_obu(static_cast<int8u>(Element_Code))) {
        TESTELSE_SB_SKIP(                                       "obu_extension_flag");
            obu_extension_data(BS->Remain());
        TESTELSE_SB_ELSE(                                       "obu_extension_flag");
            trailing_bits(BS->Remain());
        TESTELSE_SB_END();
    }
    else {
        trailing_bits(BS->Remain());
    }
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
void File_Av2::Get_leb128(int64u& Info, const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    Info = 0;
    for (int8u i = 0; i < 8; i++)
    {
        if (Element_Offset >= Element_Size)
            break; // End of stream reached, not normal
        int8u leb128_byte = BigEndian2int8u(Buffer + Buffer_Offset + (size_t)Element_Offset);
        Element_Offset++;
        Info |= (static_cast<int64u>(leb128_byte & 0x7f) << (i * 7));
        if (!(leb128_byte & 0x80))
        {
            #if MEDIAINFO_TRACE
            if (Trace_Activated)
            {
                Element_Offset -= (1LL + i);
                Param(Name, Info, (i + 1) * 8);
                Param_Info(__T("(") + Ztring::ToZtring(i + 1) + __T(" bytes)"));
                Element_Offset += (1LL + i);
            }
            #endif //MEDIAINFO_TRACE
            return;
        }
    }
    Trusted_IsNot("Size is wrong");
    Info = 0;
}

#define INTEGRITY(TOVALIDATE, ERRORTEXT, OFFSET) \
if (!(TOVALIDATE)) \
{ \
    Trusted_IsNot(ERRORTEXT); \
    return; \
} \

void File_Av2::Get_uvlc(int32u& Info, const char* Name)
{
    Info = 0;
    int64u Info64 = 0;
    #if MEDIAINFO_TRACE
        auto remain_begin = BS->Remain();
    #else //MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    int64u leadingZeros = 0;
    while (true) {
        INTEGRITY(BS->Remain() >= 1, "Size is wrong", BS->Offset_Get())
        if (BS->GetB())
            break;
        ++leadingZeros;
    }
    if (leadingZeros >= 32) {
        Info64 = (1ULL << 32) - 1;
    }
    else {
        INTEGRITY(BS->Remain() >= leadingZeros, "Size is wrong", BS->Offset_Get())
        int64u value = BS->Get4(static_cast<int8u>(leadingZeros)); // leadingZeros < 32 at this point
        Info64 = value + (1ULL << leadingZeros) - 1;
    }
    Info = static_cast<int32u>(Info64);
    #if MEDIAINFO_TRACE
        if (Trace_Activated)
        {
            auto Bits = remain_begin - BS->Remain();
            Param(Name, Info, static_cast<int8u>(Bits));
            Param_Info(__T("(") + Ztring::ToZtring(Bits) + __T(" bits)"));
        }
    #endif //MEDIAINFO_TRACE
}

void File_Av2::Skip_uvlc(const char* Name)
{
    int32u temp;
    Get_uvlc(temp, Name);
}

void File_Av2::Get_su(int8u n, int64s& Info, const char* Name)
{
    Info = 0;
    #if MEDIAINFO_TRACE
        auto remain_begin = BS->Remain();
    #else //MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    INTEGRITY(BS->Remain() >= n, "Size is wrong", BS->Offset_Get())
    Info = BS->Get4(n);
    auto signMask = 1ULL << (n - 1);
    if (Info & signMask)
        Info = Info - 2 * signMask;
    #if MEDIAINFO_TRACE
        if (Trace_Activated)
        {
            auto Bits = remain_begin - BS->Remain();
            Param(Name, Info, static_cast<int8u>(Bits));
            Param_Info(__T("(") + Ztring::ToZtring(Bits) + __T(" bits)"));
        }
    #endif //MEDIAINFO_TRACE
}

void File_Av2::Skip_su(int8u n, const char* Name)
{
    int64s temp;
    Get_su(n, temp, Name);
}

void File_Av2::Get_ns(int8u n, int64u& Info, const char* Name)
{
    Info = 0;
    #if MEDIAINFO_TRACE
        auto remain_begin = BS->Remain();
    #else //MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    auto w = FloorLog2(n) + 1U;
    auto m = (1U << w) - n;
    INTEGRITY(BS->Remain() >= w - 1, "Size is wrong", BS->Offset_Get())
    auto v = BS->Get4(w - 1);
    if (v < m)
        Info = v;
    else {
        INTEGRITY(BS->Remain() >= 1, "Size is wrong", BS->Offset_Get())
        auto extra_bit = BS->GetB();
        Info = (static_cast<int64u>(v) << 1) - m + extra_bit;
    }
    #if MEDIAINFO_TRACE
        if (Trace_Activated)
        {
            auto Bits = remain_begin - BS->Remain();
            Param(Name, Info, static_cast<int8u>(Bits));
            Param_Info(__T("(") + Ztring::ToZtring(Bits) + __T(" bits)"));
        }
    #endif //MEDIAINFO_TRACE
}

void File_Av2::Skip_ns(int8u n, const char* Name)
{
    int64u temp;
    Get_ns(n, temp, Name);
}

void File_Av2::Get_rg(int8u n, int64u& Info, const char* Name)
{
    Info = 0;
    #if MEDIAINFO_TRACE
        auto remain_begin = BS->Remain();
    #else //MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    for (int8u q = 0; q < 32; ++q) {
        INTEGRITY(BS->Remain() >= 1, "Size is wrong", BS->Offset_Get())
        auto rg_bit = BS->GetB();
        if (rg_bit == 0) {
            INTEGRITY(BS->Remain() >= n, "Size is wrong", BS->Offset_Get())
            auto remainder = BS->Get4(n);
            Info = (static_cast<int64u>(q) << n) + remainder;
            #if MEDIAINFO_TRACE
                if (Trace_Activated)
                {
                    auto Bits = remain_begin - BS->Remain();
                    Param(Name, Info, static_cast<int8u>(Bits));
                    Param_Info(__T("(") + Ztring::ToZtring(Bits) + __T(" bits)"));
                }
            #endif //MEDIAINFO_TRACE
            return;
        }
    }
    Trusted_IsNot("Size is wrong"); // bitstream conformance fail
}

//---------------------------------------------------------------------------
} //NameSpace

#endif //MEDIAINFO_AV2_YES
