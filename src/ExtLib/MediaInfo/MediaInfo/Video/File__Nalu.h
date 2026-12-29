/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Code common to the video formats made of NAL units (AVC, HEVC, VVC)
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File__NaluH
#define MediaInfo_File__NaluH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#if MEDIAINFO_DUPLICATE
    #include "MediaInfo/File__Duplicate.h"
#else //MEDIAINFO_DUPLICATE
    #include "MediaInfo/File__Analyze.h"
#endif //MEDIAINFO_DUPLICATE
#include "ThirdParty/TimeCode/TimeCode.h"
#if defined(MEDIAINFO_T35_YES)
    #include "MediaInfo/Multiple/File_T35.h"
#endif //defined(MEDIAINFO_T35_YES)
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Info
//***************************************************************************

extern const int8u Nalu_SubWidthC[4];  //Per chroma_format_idc
extern const int8u Nalu_SubHeightC[4]; //Per chroma_format_idc
const char* Nalu_chroma_format_idc(int8u chroma_format_idc);
const char* Nalu_chroma_format_idc_ColorSpace(int8u chroma_format_idc);

//***************************************************************************
// Class File__Nalu
//***************************************************************************

class File__Nalu :
#if MEDIAINFO_DUPLICATE
    public File__Duplicate
#else //MEDIAINFO_DUPLICATE
    public File__Analyze
#endif //MEDIAINFO_DUPLICATE
{
public :
    //In
    int64u Frame_Count_Valid;
    bool   SizedBlocks;
    bool   SizedBlocks_Probe; //Sized blocks or Annex B decided by the content of the first complete block, e.g. no usable configuration record
    bool   PartialFrames; //Complete frames parsed only up to their first slice header if the first frame (parsed with all its NAL units, for the slice count) permits it, e.g. by the probe of captions (in SEI messages before the slices)

    //Helper for BitRate_Mode
    static void Fill_BitRate_Mode(File__Analyze* Instance, bool cbr_flag, bool cbr_flag_IsSet, bool cbr_flag_IsValid, int64u bit_rate_value, bool bit_rate_value_IsValid);

    //Helper for the framing of a complete block of NAL units: sized (value is the size of the NAL unit length minus 1), Annex B, or unknown
    enum nalu_header : int8u
    {
        NaluHeader_Avc,
        NaluHeader_Hevc,
        NaluHeader_Vvc,
    };
    enum nalu_framing : int8u
    {
        NaluFraming_Sized1,
        NaluFraming_Sized2,
        NaluFraming_Sized3,
        NaluFraming_Sized4,
        NaluFraming_AnnexB,
        NaluFraming_Unknown,
    };
    static nalu_framing NaluFraming_Probe(const int8u* Buffer, size_t Buffer_Size, nalu_header Header, int8u LengthSizeMinusOne_Hint);

    //Helper for streams filled from several parameter sets: a value added by a set only repeating the value before it (e.g. "8" then "8 / 8") is removed
    static void Streams_RemoveRepetitions(const std::vector<Variant>& Before, const std::vector<Variant>& Before_More, std::vector<Variant>& After, std::vector<Variant>& After_More);

protected :
    //Constructor/Destructor
    File__Nalu(nalu_header Header, const char* Name);
    ~File__Nalu();

    #if MEDIAINFO_DUPLICATE
        bool File__Duplicate_Set(const Ztring&) { return false; }
    #endif //MEDIAINFO_DUPLICATE

    //Streams management
    void Streams_Fill_Encoded_Library();
    void Streams_Fill_HDR();
    void Streams_Fill_ColourDescription(int8u colour_primaries, int8u transfer_characteristics, int8u matrix_coefficients);
    void Streams_Fill_PreferredTransferCharacteristics();
    void Streams_Fill_AmbientViewingEnvironment();

    //Buffer - File header
    bool FileHeader_Begin() { return FileHeader_Begin_0x000001(); }

    //Buffer - Synchro
    bool Synchronize() { return Synchronize_0x000001(true); }
    bool Synched_Test();

    //Buffer - Global
    void Read_Buffer_Continue();
    virtual bool NaluFraming_Probe_ConfigurationRecord() { return true; } //Called when the framing of a block is known, false if a configuration record is still expected in this block
    virtual void NaluFraming_Probe_AnnexB() {} //Called when the framing found is Annex B

    //Buffer - Per element
    void Header_Parse_StartCode();
    bool Header_Parse_Size(int32u &Size); //Size of a NAL unit in sized blocks, false if not available (the element is then filled)
    bool Header_Parser_QuickSearch();
    bool Header_Parser_Fill_Size();
    virtual bool Header_Parser_QuickSearch_IsSearched(const int8u* Header)=0; //Header: first byte of the NAL unit header

    //Elements
    void sei_message_header(int32u &payloadType, int32u &payloadSize);
    void sei_message_mastering_display_colour_volume();
    void sei_message_light_level();
    void sei_alternative_transfer_characteristics();
    void sei_ambient_viewing_environment();

    //Packets - Specific
    void rbsp_trailing_bits();
    size_t RiskCalculationN;
    size_t RiskCalculationD;

    //ITU-T T.35
    #if defined(MEDIAINFO_T35_YES)
        File_T35*                       T35_Parser;
    #endif //defined(MEDIAINFO_T35_YES)

    //Text
    #if defined(MEDIAINFO_DTVCCTRANSPORT_YES)
        bool                            GA94_03_IsPresent;
    #endif //defined(MEDIAINFO_DTVCCTRANSPORT_YES)

    //Misc
    TimeCode                            TC_Current;

    //File specific
    int8u                               lengthSizeMinusOne;
    bool                                Header_Parser_Fill_Size_KeepZeroByte; //The zero_byte before the start code of the next NAL unit stays in the element when frames are always complete

    //Temp
    hdr                                 HDR;
    Ztring                              Encoded_Library;
    Ztring                              Encoded_Library_Name;
    Ztring                              Encoded_Library_Version;
    Ztring                              Encoded_Library_Date;
    Ztring                              Encoded_Library_Settings;
    Ztring                              maximum_content_light_level;
    Ztring                              maximum_frame_average_light_level;
    float64                             ambient_viewing_environment_illuminance;
    Ztring                              ambient_viewing_environment_illuminance_string;
    Ztring                              ambient_viewing_environment_chromaticity;
    int8u                               preferred_transfer_characteristics;

private :
    const nalu_header                   NaluHeader;
    const char* const                   NaluName;
};

} //NameSpace

#endif
