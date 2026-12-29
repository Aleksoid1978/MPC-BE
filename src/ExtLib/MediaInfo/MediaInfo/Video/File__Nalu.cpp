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
#if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_VVC_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Video/File__Nalu.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include <string>
using namespace ZenLib;
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Info
//***************************************************************************

//---------------------------------------------------------------------------
extern const int8u Nalu_SubWidthC[4]=
{
    1,
    2,
    2,
    1,
};

//---------------------------------------------------------------------------
extern const int8u Nalu_SubHeightC[4]=
{
    1,
    2,
    1,
    1,
};

//---------------------------------------------------------------------------
const char* Nalu_chroma_format_idc(int8u chroma_format_idc)
{
    switch (chroma_format_idc)
    {
        case 1: return "4:2:0";
        case 2: return "4:2:2";
        case 3: return "4:4:4";
        default: return "";
    }
}

//---------------------------------------------------------------------------
const char* Nalu_chroma_format_idc_ColorSpace(int8u chroma_format_idc)
{
    switch (chroma_format_idc)
    {
        case 0: return "Y";
        case 1: return "YUV";
        case 2: return "YUV";
        default: return "";
    }
}

//---------------------------------------------------------------------------
extern const char* Mpegv_colour_primaries(int8u colour_primaries);
extern const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
extern const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
extern const char* Mpegv_matrix_coefficients_ColorSpace(int8u matrix_coefficients);
extern std::string Mpegv_colour_description(const char* Name, int64u Value);

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
void File__Nalu::Fill_BitRate_Mode(File__Analyze* Instance, bool cbr_flag, bool cbr_flag_IsSet, bool cbr_flag_IsValid, int64u bit_rate_value, bool bit_rate_value_IsValid)
{
    if (cbr_flag_IsSet && cbr_flag_IsValid)
    {
        Instance->Fill(Stream_Video, 0, Video_BitRate_Mode, cbr_flag?"CBR":"VBR");
        if (bit_rate_value!=(int64u)-1 && bit_rate_value_IsValid)
            Instance->Fill(Stream_Video, 0, cbr_flag?Video_BitRate_Nominal:Video_BitRate_Maximum, bit_rate_value);
    }
}

//---------------------------------------------------------------------------
static size_t Nalu_Header_Size(File__Nalu::nalu_header Header)
{
    return Header==File__Nalu::NaluHeader_Avc?1:2;
}
static bool Nalu_Header_IsValid(const int8u* Buffer, File__Nalu::nalu_header Header)
{
    if (Buffer[0]&0x80) //forbidden_zero_bit
        return false;
    switch (Header)
    {
        case File__Nalu::NaluHeader_Avc : return Buffer[0]&0x1F; //nal_unit_type
        default                         : return Buffer[1]&0x07; //nuh_temporal_id_plus1
    }
}
File__Nalu::nalu_framing File__Nalu::NaluFraming_Probe(const int8u* Buffer, size_t Buffer_Size, nalu_header Header, int8u LengthSizeMinusOne_Hint)
{
    const size_t Header_Size=Nalu_Header_Size(Header);

    //Sized: the NAL units fill the block (zeroes are accepted after them), all with a valid header; tested first because a length can look like a start code
    int8u LengthSizeMinusOnes[4];
    size_t LengthSizeMinusOnes_Count=0;
    if (LengthSizeMinusOne_Hint==0 || LengthSizeMinusOne_Hint==1 || LengthSizeMinusOne_Hint==3) //A length on 3 bytes is not allowed
        LengthSizeMinusOnes[LengthSizeMinusOnes_Count++]=LengthSizeMinusOne_Hint;
    for (int8u LengthSizeMinusOne : {3, 1, 0})
        if (LengthSizeMinusOne!=LengthSizeMinusOne_Hint)
            LengthSizeMinusOnes[LengthSizeMinusOnes_Count++]=LengthSizeMinusOne;
    for (size_t Pos=0; Pos<LengthSizeMinusOnes_Count; Pos++)
    {
        const size_t Length_Size=(size_t)LengthSizeMinusOnes[Pos]+1;
        size_t Offset=0;
        size_t Count=0;
        bool IsValid=true;
        while (Offset+Length_Size+Header_Size<=Buffer_Size)
        {
            size_t Length=0;
            for (size_t i=0; i<Length_Size; i++)
                Length=(Length<<8)|Buffer[Offset+i];
            if (!Length)
                break; //Zeroes after the NAL units, checked below
            if (Length<Header_Size || Length>Buffer_Size-Offset-Length_Size || !Nalu_Header_IsValid(Buffer+Offset+Length_Size, Header))
            {
                IsValid=false;
                break;
            }
            Offset+=Length_Size+Length;
            Count++;
        }
        if (!IsValid || !Count)
            continue;
        while (Offset<Buffer_Size && !Buffer[Offset])
            Offset++;
        if (Offset==Buffer_Size)
            return (nalu_framing)LengthSizeMinusOnes[Pos];
    }

    //Annex B: a start code then a valid header
    size_t StartCode_Size=0;
    if (Buffer_Size>=3 && !Buffer[0] && !Buffer[1])
    {
        if (Buffer[2]==0x01)
            StartCode_Size=3;
        else if (Buffer_Size>=4 && !Buffer[2] && Buffer[3]==0x01)
            StartCode_Size=4;
    }
    if (StartCode_Size && StartCode_Size+Header_Size<=Buffer_Size && Nalu_Header_IsValid(Buffer+StartCode_Size, Header))
        return NaluFraming_AnnexB;

    return NaluFraming_Unknown;
}

//---------------------------------------------------------------------------
//Value after the filling is the value before it, or this value repeated (e.g. "8" then "8 / 8")
static bool Nalu_IsRepetition(const Ztring& Before, const Ztring& After, const Ztring& Separator)
{
    if (After==Before)
        return true;
    const auto Size=Before.size();
    return Size && After.size()==Size*2+Separator.size() && !After.compare(0, Size, Before) && !After.compare(Size, Separator.size(), Separator) && !After.compare(Size+Separator.size(), Size, Before);
}
//Values of a stream by parameter, or values of one of its rows
static void Nalu_RemoveRepetitions(const Variant& Before, Variant& After, const Ztring& Separator)
{
    for (size_t Pos=0; Pos<After.size() && Pos<Before.size(); Pos++)
    {
        const Variant& Before_Item=Before[Pos];
        const Variant& After_Item=After[Pos];
        if (!Before_Item.empty() && !After_Item.empty() && Before_Item!=After_Item && Nalu_IsRepetition(Before_Item.To_Ztring(), After_Item.To_Ztring(), Separator))
            After(Pos)=Before_Item;
    }
}
void File__Nalu::Streams_RemoveRepetitions(const std::vector<Variant>& Before, const std::vector<Variant>& Before_More, std::vector<Variant>& After, std::vector<Variant>& After_More)
{
    const auto Separator=MediaInfoLib::Config.TagSeparator_Get();
    for (size_t StreamPos=0; StreamPos<After.size() && StreamPos<Before.size(); StreamPos++)
        Nalu_RemoveRepetitions(Before[StreamPos], After[StreamPos], Separator);
    for (size_t StreamPos=0; StreamPos<After_More.size() && StreamPos<Before_More.size(); StreamPos++)
        for (size_t Row=0; Row<After_More[StreamPos].size() && Row<Before_More[StreamPos].size(); Row++)
            Nalu_RemoveRepetitions(Before_More[StreamPos][Row], After_More[StreamPos](Row), Separator); //Rows of the stream (new ones are after the others), the value is in one of their columns
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File__Nalu::File__Nalu(nalu_header Header, const char* Name)
:
    NaluHeader(Header),
    NaluName(Name)
{
    //In
    Frame_Count_Valid=0;
    SizedBlocks=false;
    SizedBlocks_Probe=false;
    PartialFrames=false;

    //Specific
    RiskCalculationN=0;
    RiskCalculationD=0;

    //ITU-T T.35
    #if defined(MEDIAINFO_T35_YES)
        T35_Parser=NULL;
    #endif //defined(MEDIAINFO_T35_YES)

    //Text
    #if defined(MEDIAINFO_DTVCCTRANSPORT_YES)
        GA94_03_IsPresent=false;
    #endif //defined(MEDIAINFO_DTVCCTRANSPORT_YES)

    //File specific
    lengthSizeMinusOne=(int8u)-1;
    Header_Parser_Fill_Size_KeepZeroByte=false;

    //Temp
    ambient_viewing_environment_illuminance=0;
    preferred_transfer_characteristics=2;
}

//---------------------------------------------------------------------------
File__Nalu::~File__Nalu()
{
    #if defined(MEDIAINFO_T35_YES)
        delete T35_Parser; //T35_Parser=NULL;
    #endif //defined(MEDIAINFO_T35_YES)
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File__Nalu::Streams_Fill_Encoded_Library()
{
    Fill(Stream_General, 0, General_Encoded_Library, Encoded_Library);
    Fill(Stream_General, 0, General_Encoded_Library_Name, Encoded_Library_Name);
    Fill(Stream_General, 0, General_Encoded_Library_Version, Encoded_Library_Version);
    Fill(Stream_General, 0, General_Encoded_Library_Settings, Encoded_Library_Settings);
    Fill(Stream_Video, 0, Video_Encoded_Library, Encoded_Library);
    Fill(Stream_Video, 0, Video_Encoded_Library_Name, Encoded_Library_Name);
    Fill(Stream_Video, 0, Video_Encoded_Library_Version, Encoded_Library_Version);
    Fill(Stream_Video, 0, Video_Encoded_Library_Settings, Encoded_Library_Settings);
}

//---------------------------------------------------------------------------
void File__Nalu::Streams_Fill_HDR()
{
    //Merge info about different HDR formats
    Fill_HDR(HDR);
    #if defined(MEDIAINFO_T35_YES)
        if (T35_Parser)
            T35_Parser->SmpteSt209450_Fill(this, Stream_Video, 0);
    #endif //defined(MEDIAINFO_T35_YES)
    if (!maximum_content_light_level.empty())
        Fill(Stream_Video, 0, Video_MaxCLL, maximum_content_light_level);
    if (!maximum_frame_average_light_level.empty())
        Fill(Stream_Video, 0, Video_MaxFALL, maximum_frame_average_light_level);
}

//---------------------------------------------------------------------------
void File__Nalu::Streams_Fill_ColourDescription(int8u colour_primaries, int8u transfer_characteristics, int8u matrix_coefficients)
{
    Fill(Stream_Video, 0, Video_colour_description_present, "Yes");
    Fill(Stream_Video, 0, Video_colour_primaries, Mpegv_colour_description(Mpegv_colour_primaries(colour_primaries), colour_primaries).c_str());
    Fill(Stream_Video, 0, Video_transfer_characteristics, Mpegv_colour_description(Mpegv_transfer_characteristics(transfer_characteristics), transfer_characteristics).c_str());
    Fill(Stream_Video, 0, Video_matrix_coefficients, Mpegv_colour_description(Mpegv_matrix_coefficients(matrix_coefficients), matrix_coefficients).c_str());
    if (matrix_coefficients!=2)
        Fill(Stream_Video, 0, Video_ColorSpace, Mpegv_matrix_coefficients_ColorSpace(matrix_coefficients), Unlimited, true, true);
}

//---------------------------------------------------------------------------
void File__Nalu::Streams_Fill_PreferredTransferCharacteristics()
{
    if (preferred_transfer_characteristics!=2)
        Fill(Stream_Video, 0, Video_transfer_characteristics, Mpegv_colour_description(Mpegv_transfer_characteristics(preferred_transfer_characteristics), preferred_transfer_characteristics).c_str());
}

//---------------------------------------------------------------------------
void File__Nalu::Streams_Fill_AmbientViewingEnvironment()
{
    if (ambient_viewing_environment_illuminance && !ambient_viewing_environment_illuminance_string.empty())
    {
        Fill(Stream_Video, 0, "AmbientViewingEnvironment_Illuminance", ambient_viewing_environment_illuminance);
        Fill_SetOptions(Stream_Video, 0, "AmbientViewingEnvironment_Illuminance", "N NF");
        Fill(Stream_Video, 0, "AmbientViewingEnvironment_Illuminance/String", ambient_viewing_environment_illuminance_string);
    }
    if (!ambient_viewing_environment_chromaticity.empty())
        Fill(Stream_Video, 0, "AmbientViewingEnvironment_Chromaticity", ambient_viewing_environment_chromaticity);
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Nalu::Synched_Test()
{
    //Must have enough buffer for having header
    if (Buffer_Offset+6>Buffer_Size)
        return false;

    //Quick test of synchro
    if (Buffer[Buffer_Offset  ]!=0x00
     || Buffer[Buffer_Offset+1]!=0x00
     || (Buffer[Buffer_Offset+2]!=0x01 && (Buffer[Buffer_Offset+2]!=0x00 || Buffer[Buffer_Offset+3]!=0x01)))
    {
        Synched=false;
        return true;
    }

    //Quick search
    if (!Header_Parser_QuickSearch())
        return false;

    //We continue
    return true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File__Nalu::Read_Buffer_Continue()
{
    if (!SizedBlocks_Probe || !FrameIsAlwaysComplete || Buffer_Offset>=Buffer_Size)
        return;

    const auto Framing=NaluFraming_Probe(Buffer+Buffer_Offset, Buffer_Size-Buffer_Offset, NaluHeader, lengthSizeMinusOne);
    if (Framing==NaluFraming_Unknown)
        return; //Trying again with the next block
    if (!NaluFraming_Probe_ConfigurationRecord())
        return;
    SizedBlocks_Probe=false;
    if (Framing==NaluFraming_AnnexB)
    {
        SizedBlocks=false;
        NaluFraming_Probe_AnnexB();
        MustSynchronize=true;
        return;
    }
    if (MustSynchronize)
    {
        MustSynchronize=false;
        if (File_Offset_FirstSynched==(int64u)-1)
        {
            Synched_Init();
            Buffer_TotalBytes_FirstSynched=0;
            File_Offset_FirstSynched=File_Offset;
        }
    }
    SizedBlocks=true;
    lengthSizeMinusOne=Framing;
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File__Nalu::Header_Parse_StartCode()
{
    if (Buffer[Buffer_Offset+2]==0x00)
        Skip_B1(                                                "zero_byte");
    Skip_B3(                                                    "start_code_prefix_one_3bytes");
}

//---------------------------------------------------------------------------
bool File__Nalu::Header_Parse_Size(int32u &Size)
{
    switch (lengthSizeMinusOne)
    {
        case 0: {
                    int8u Size_;
                    Get_B1 (Size_,                              "size");
                    Size=Size_;
                }
                break;
        case 1: {
                    int16u Size_;
                    Get_B2 (Size_,                              "size");
                    Size=Size_;
                }
                break;
        case 2: {
                    int32u Size_;
                    Get_B3 (Size_,                              "size");
                    Size=Size_;
                }
                break;
        case 3:     Get_B4 (Size,                               "size");
                break;
        default:    Trusted_IsNot("No size of NALU defined");
                    Header_Fill_Size(Buffer_Size-Buffer_Offset);
                    return false;
    }
    if (Element_Size<(int64u)lengthSizeMinusOne+1+Nalu_Header_Size(NaluHeader) || Size>Element_Size-Element_Offset)
    {
        RanOutOfData(NaluName);
        return false;
    }
    return true;
}

//---------------------------------------------------------------------------
bool File__Nalu::Header_Parser_Fill_Size()
{
    //Look for next Sync word
    if (Buffer_Offset_Temp==0) //Buffer_Offset_Temp is not 0 if Header_Parse_Fill_Size() has already parsed first frames
        Buffer_Offset_Temp=Buffer_Offset+4;
    Buffer_Offset_Temp=Search_0x000001(Buffer_Offset_Temp, 5);

    //Must wait more data?
    if (Buffer_Offset_Temp+5>Buffer_Size)
    {
        if (FrameIsAlwaysComplete || Config->IsFinishing)
            Buffer_Offset_Temp=Buffer_Size; //We are sure that the next bytes are a start
        else
            return false;
    }

    if (!(Header_Parser_Fill_Size_KeepZeroByte && FrameIsAlwaysComplete) && Buffer[Buffer_Offset_Temp-1]==0x00)
        Buffer_Offset_Temp--;

    //OK, we continue
    Header_Fill_Size(Buffer_Offset_Temp-Buffer_Offset);
    Buffer_Offset_Temp=0;
    return true;
}

//---------------------------------------------------------------------------
bool File__Nalu::Header_Parser_QuickSearch()
{
    while (       Buffer_Offset+6<=Buffer_Size
      &&   Buffer[Buffer_Offset  ]==0x00
      &&   Buffer[Buffer_Offset+1]==0x00
      &&  (Buffer[Buffer_Offset+2]==0x01
        || (Buffer[Buffer_Offset+2]==0x00 && Buffer[Buffer_Offset+3]==0x01)))
    {
        //Searching start
        if (Header_Parser_QuickSearch_IsSearched(Buffer+Buffer_Offset+(Buffer[Buffer_Offset+2]==0x00?4:3)))
            return true;

        //Synchronizing
        Buffer_Offset+=4;
        if (!Synchronize())
        {
            Synched=false;
            UnSynched_IsNotJunk=true;
            return false;
        }

        if (Buffer_Offset+6>Buffer_Size)
        {
            UnSynched_IsNotJunk=true;
            return false;
        }
    }

    Trusted_IsNot((string(NaluName)+", Synchronization lost").c_str());
    return Synchronize();
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File__Nalu::sei_message_header(int32u &payloadType, int32u &payloadSize)
{
    payloadType=0;
    payloadSize=0;
    int8u payload_type_byte, payload_size_byte;
    Element_Begin1("sei message header");
        do
        {
            Skip_EmulationPrevention();
            Get_B1 (payload_type_byte,                          "payload_type_byte");
            payloadType+=payload_type_byte;
        }
        while(payload_type_byte==0xFF);
        do
        {
            Skip_EmulationPrevention();
            Get_B1 (payload_size_byte,                          "payload_size_byte");
            payloadSize+=payload_size_byte;
        }
        while(payload_size_byte==0xFF);
    Element_End0();
}

//---------------------------------------------------------------------------
void File__Nalu::sei_message_mastering_display_colour_volume()
{
    Element_Info1("mastering_display_colour_volume");

    auto& HDR_Format=HDR[Video_HDR_Format][HdrFormat_SmpteSt2086];
    if (HDR_Format.empty())
    {
        HDR_Format=__T("SMPTE ST 2086");
        HDR[Video_HDR_Format_Compatibility][HdrFormat_SmpteSt2086]="HDR10";
    }
    Get_MasteringDisplayColorVolume(HDR[Video_MasteringDisplay_ColorPrimaries][HdrFormat_SmpteSt2086], HDR[Video_MasteringDisplay_Luminance][HdrFormat_SmpteSt2086]);
}

//---------------------------------------------------------------------------
void File__Nalu::sei_message_light_level()
{
    Element_Info1("light_level");

    //Parsing
    Get_LightLevel(maximum_content_light_level, maximum_frame_average_light_level);
}

//---------------------------------------------------------------------------
void File__Nalu::sei_alternative_transfer_characteristics()
{
    Element_Info1("alternative_transfer_characteristics");

    //Parsing
    Get_B1 (preferred_transfer_characteristics,                 "preferred_transfer_characteristics"); Param_Info1(Mpegv_transfer_characteristics(preferred_transfer_characteristics));
}

//---------------------------------------------------------------------------
void File__Nalu::sei_ambient_viewing_environment()
{
    Element_Info1("ambient_viewing_environment");

    //Parsing
    Get_AmbientViewingEnvironment(ambient_viewing_environment_illuminance, ambient_viewing_environment_illuminance_string, ambient_viewing_environment_chromaticity);
}

//***************************************************************************
// Packets - Specific
//***************************************************************************

//---------------------------------------------------------------------------
void File__Nalu::rbsp_trailing_bits()
{
    size_t IsRisky;
    size_t Remain=Data_BS_Remain_Exact();
    if (!Remain)
        IsRisky=1; //rbsp_stop_one_bit is missing
    else if (Remain>8)
        IsRisky=1+Remain/80; //there is lot of unexpected content, not normal, so highly risky (risk weight based on remaining content size)
    else
    {
        int8u RealValue;
        const int8u ExpectedValue=1<<(Remain-1);
        Peek_S1((int8u)Remain, RealValue);
        if (RealValue==ExpectedValue)
        {
            // Conform to specs
            IsRisky=0;
            Mark_1();
            while (Data_BS_Remain_Exact())
                Mark_0();
        }
        else
            IsRisky=1; //there is some unexpected content, not normal, so highly risky
    }
    if (IsRisky)
    {
        Skip_BS(Remain,                                     "Unknown");
        RiskCalculationN+=IsRisky;
        RiskCalculationD+=IsRisky;
    }
    else
        RiskCalculationD++;
}

} //NameSpace

//---------------------------------------------------------------------------
#endif //...
//---------------------------------------------------------------------------
