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
#if defined(MEDIAINFO_MMT_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Mmt_Signaling.h"
#include "MediaInfo/Multiple/File_Mmt_Descriptors.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern const int32u CRC_32_MPEG_2_Table[256];

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
namespace message_id
{
    const int16u PA_message                         =0x0000;
    const int16u M2_section_message                 =0x8000;
    const int16u CA_message                         =0x8001;
    const int16u M2_short_section_message           =0x8002;
    const int16u Data_transmission_message          =0x8003;
}

//---------------------------------------------------------------------------
namespace table_id
{
    const int8u MPT                                 =0x20;
    const int8u ECM_0                               =0x82;
    const int8u ECM_1                               =0x83;
    const int8u MH_EIT_present_following            =0x8B;
    const int8u MH_SDT_actual                       =0x9F;
    const int8u MH_TOT                              =0xA1;
}

//---------------------------------------------------------------------------
static const char* Mmt_message_id(int16u message_id)
{
    switch (message_id)
    {
        case message_id::PA_message                 : return "PA message";
        case message_id::M2_section_message         : return "M2 section message";
        case message_id::CA_message                 : return "CA message";
        case message_id::M2_short_section_message   : return "M2 short section message";
        case message_id::Data_transmission_message  : return "Data transmission message";
        default                                     : return "";
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
// ARIB STD-B60, table 4-8 of part 2
static const char* Mmt_table_id(int8u table_id)
{
    switch (table_id)
    {
        case 0x00 : return "PA";
        case 0x01 : return "MPI (subset 0)";
        case 0x10 : return "MPI (complete)";
        case 0x20 : return "MPT";
        case 0x21 : return "CRI";
        case 0x22 : return "DCI";
        case 0x80 : return "PLT";
        case 0x81 : return "LCT";
        case 0x82 :
        case 0x83 : return "ECM";
        case 0x84 :
        case 0x85 : return "EMM";
        case 0x86 : return "CAT (MH)";
        case 0x87 :
        case 0x88 : return "DCM";
        case 0x89 :
        case 0x8A : return "DMM";
        case 0x8B : return "MH-EIT (present and following)";
        case 0x9C : return "MH-AIT";
        case 0x9D : return "MH-BIT";
        case 0x9E : return "MH-SDTT";
        case 0x9F : return "MH-SDT (actual stream)";
        case 0xA0 : return "MH-SDT (other stream)";
        case 0xA1 : return "MH-TOT";
        case 0xA2 : return "MH-CDT";
        case 0xA3 : return "DDM";
        case 0xA4 : return "DAM";
        case 0xA5 : return "DCC";
        case 0xA6 : return "EMT";
        case 0xA7 : return "MH-DIT";
        case 0xA8 : return "MH-SIT";
        default   : ;
    }
    if (table_id>=0x02 && table_id<=0x0F)
        return "MPI (subset)";
    if (table_id>=0x11 && table_id<=0x1F)
        return "MPT (subset)";
    if (table_id>=0x8C && table_id<=0x9B)
        return "MH-EIT (schedule)";
    return "";
}

//---------------------------------------------------------------------------
// ARIB STD-B60, table 7-19 of part 2
static const char* Mmt_running_status(int8u running_status)
{
    switch (running_status)
    {
        case 1 : return "Not running";
        case 2 : return "Starts in a few seconds";
        case 3 : return "Pausing";
        case 4 : return "Running";
        default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Mmt_location_type(int8u location_type)
{
    switch (location_type)
    {
        case 0x00 : return "Same MMTP flow";
        case 0x01 : return "MMTP flow, IPv4";
        case 0x02 : return "MMTP flow, IPv6";
        case 0x03 : return "MPEG-2 TS";
        case 0x04 : return "MPEG-2 TS, IPv6";
        case 0x05 : return "URL";
        default   : return "";
    }
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Mmt_Signaling::File_Mmt_Signaling()
{
    //Configuration
    ParserName="MMT signalling";
    FrameIsAlwaysComplete=true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt_Signaling::FileHeader_Parse()
{
    Accept();
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt_Signaling::Header_Parse()
{
    //Parsing
    int16u message_id;
    Get_B2 (message_id,                                         "message_id");
    Skip_B1(                                                    "version");
    if (message_id==message_id::PA_message)
        Get_B4 (length,                                         "length");
    else
    {
        int16u length16;
        Get_B2 (length16,                                       "length");
        length=length16;
    }

    //Filling
    const char* Name=Mmt_message_id(message_id);
    Header_Fill_Code(message_id, Name[0]?Ztring().From_UTF8(Name):Ztring().From_Number(message_id, 16));
    Header_Fill_Size(Buffer_Size-Buffer_Offset);
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::Data_Parse()
{
    if (!Message)
    {
        Skip_XX(Element_Size,                                   "Data");
        return;
    }

    //Parsing
    //If the message is bigger than its content, the available content is parsed
    int64u Element_Size_Save=Element_Size;
    if (length<Element_Size)
        Element_Size=length;
    switch (Element_Code)
    {
        case message_id::PA_message                 : PA_message(); break;
        case message_id::M2_section_message         :
        case message_id::CA_message                 :
        case message_id::M2_short_section_message   : M2_section_message(); break;
        default                                     : ;
    }
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Data");
    Element_Size=Element_Size_Save;
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Padding");
}

//***************************************************************************
// Messages
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt_Signaling::PA_message()
{
    //Parsing
    int8u number_of_tables;
    Get_B1 (number_of_tables,                                   "number_of_tables");
    for (int8u Pos=0; Pos<number_of_tables; Pos++)
    {
        if (Element_Size-Element_Offset<4)
            return;
        Element_Begin1("table");
        Info_B1(table_id,                                       "table_id"); Param_Info1(Mmt_table_id(table_id));
        Skip_B1(                                                "table_version");
        Skip_B2(                                                "table_length");
        Element_End0();
    }
    while (Element_Size-Element_Offset>=4)
    {
        Element_Begin0();
        int16u length;
        int8u table_id, version;
        Get_B1 (table_id,                                       "table_id");
        Get_B1 (version,                                        "version");
        Get_B2 (length,                                         "length");
        #if MEDIAINFO_TRACE
            const char* Name=Mmt_table_id(table_id);
            Element_Name(Name[0]?Ztring().From_UTF8(Name):Ztring().From_Number(table_id, 16));
        #endif //MEDIAINFO_TRACE
        int64u Element_Size_Save=Element_Size;
        if (Element_Offset+length<Element_Size)
            Element_Size=Element_Offset+length;
        Table(table_id, version);
        if (Element_Offset<Element_Size)
            Skip_XX(Element_Size-Element_Offset,                "Data");
        Element_Size=Element_Size_Save;
        Element_End0();
    }
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::M2_section_message()
{
    Section();
}

//***************************************************************************
// Tables
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt_Signaling::Table(int8u table_id, int8u version)
{
    switch (table_id)
    {
        case table_id::MPT : MPT(version); break;
        default            : ;
    }
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::Section()
{
    //Integrity
    if (Element_Size-Element_Offset<3)
        return;
    const int8u* Section_Begin=Buffer+Buffer_Offset+(size_t)Element_Offset;

    //Parsing
    Element_Begin0();
    int16u section_length, table_id_extension=0;
    int8u table_id, section_number=0;
    bool section_syntax_indicator, current_next_indicator=true;
    Get_B1 (table_id,                                           "table_id");
    BS_Begin();
    Get_SB (    section_syntax_indicator,                       "section_syntax_indicator");
    Skip_SB(                                                    "reserved_future_use");
    Skip_S1( 2,                                                 "reserved");
    Get_S2 (12, section_length,                                 "section_length");
    BS_End();
    #if MEDIAINFO_TRACE
        const char* Name=Mmt_table_id(table_id);
        Element_Name(Name[0]?Ztring().From_UTF8(Name):Ztring().From_Number(table_id, 16));
    #endif //MEDIAINFO_TRACE
    bool HasCRC=section_syntax_indicator || table_id==table_id::MH_TOT;
    if (section_length>Element_Size-Element_Offset || section_length<(HasCRC?4:0)+(section_syntax_indicator?5:0))
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data (size error)");
        Element_End0();
        return;
    }
    if (HasCRC)
    {
        int32u CRC_32=0xFFFFFFFF;
        const int8u* Section_End=Section_Begin+3+section_length;
        for (const int8u* Section_Pos=Section_Begin; Section_Pos<Section_End; Section_Pos++)
            CRC_32=(CRC_32<<8)^CRC_32_MPEG_2_Table[(CRC_32>>24)^(*Section_Pos)];
        if (CRC_32)
        {
            Skip_XX(section_length,                             "Data (CRC error)");
            Element_End0();
            return;
        }
    }
    if (HasCRC)
        Message->Table_IsParsed=true;
    int64u Element_Size_Save=Element_Size;
    Element_Size=Element_Offset+section_length-(HasCRC?4:0);
    if (section_syntax_indicator)
    {
        Get_B2 (table_id_extension,                             "table_id_extension");
        BS_Begin();
        Skip_S1( 2,                                             "reserved");
        Skip_S1( 5,                                             "version_number");
        Get_SB (    current_next_indicator,                     "current_next_indicator");
        BS_End();
        Get_B1 (section_number,                                 "section_number");
        Skip_B1(                                                "last_section_number");
    }
    switch (table_id)
    {
        case table_id::ECM_0 :
        case table_id::ECM_1 :
                                Message->Ecm_IsPresent=true;
                                break;
        case table_id::MH_EIT_present_following :
                                MH_EIT(table_id_extension, section_number, current_next_indicator);
                                break;
        case table_id::MH_SDT_actual :
                                MH_SDT(table_id_extension);
                                break;
        case table_id::MH_TOT :
                                MH_TOT();
                                break;
        default              : ;
    }
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Data");
    Element_Size=Element_Size_Save;
    if (HasCRC)
        Skip_B4(                                                "CRC_32");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::MPT(int8u version)
{
    //Parsing
    std::vector<mmt_asset> Assets;
    int16u MPT_descriptors_length;
    int8u MMT_package_id_length, number_of_assets;
    BS_Begin();
    Skip_S1(6,                                                  "reserved");
    Skip_S1(2,                                                  "MPT_mode");
    BS_End();
    Get_B1 (MMT_package_id_length,                              "MMT_package_id_length");
    if (MMT_package_id_length>Element_Size-Element_Offset)
        return;
    Skip_XX(MMT_package_id_length,                              "MMT_package_id");
    if (Element_Size-Element_Offset<2)
        return;
    Get_B2 (MPT_descriptors_length,                             "MPT_descriptors_length");
    if (MPT_descriptors_length>Element_Size-Element_Offset)
        return;
    Descriptors(MPT_descriptors_length);
    if (Element_Size-Element_Offset<1)
        return;
    Get_B1 (number_of_assets,                                   "number_of_assets");
    for (int8u Pos=0; Pos<number_of_assets; Pos++)
    {
        //Assets of a table with less content than expected are kept up to the last complete one
        if (Element_Size-Element_Offset<6)
            break;
        Element_Begin1("asset");
        mmt_asset Asset;
        int16u asset_descriptors_length;
        int8u asset_id_length, location_count;
        bool asset_clock_relation_flag;
        Skip_B1(                                                "identifier_type");
        Skip_C4(                                                "asset_id_scheme");
        Get_B1 (asset_id_length,                                "asset_id_length");
        if ((int64u)asset_id_length+4+1+1>Element_Size-Element_Offset)
        {
            Element_End0();
            break;
        }
        Skip_XX(asset_id_length,                                "asset_id");
        Get_C4 (Asset.Type,                                     "asset_type"); Element_Info1(Ztring().From_CC4(Asset.Type));
        BS_Begin();
        Skip_S1(7,                                              "reserved");
        Get_SB (   asset_clock_relation_flag,                   "asset_clock_relation_flag");
        BS_End();
        if (asset_clock_relation_flag)
        {
            if (Element_Size-Element_Offset<2+1)
            {
                Element_End0();
                break;
            }
            bool asset_timescale_flag;
            Skip_B1(                                            "asset_clock_relation_id");
            BS_Begin();
            Skip_S1(7,                                          "reserved");
            Get_SB (   asset_timescale_flag,                    "asset_timescale_flag");
            BS_End();
            if (asset_timescale_flag)
            {
                if (Element_Size-Element_Offset<4+1)
                {
                    Element_End0();
                    break;
                }
                Skip_B4(                                        "asset_timescale");
            }
        }
        Get_B1 (location_count,                                 "location_count");
        bool Location_IsOk=true;
        bool PacketId_IsKnown=false;
        bool Location_IsMalformed=false;
        for (int8u Location_Pos=0; Location_Pos<location_count && !Location_IsMalformed; Location_Pos++)
        {
            Location_IsOk=false;
            if (Element_Size-Element_Offset<1)
                break;
            Element_Begin1("MMT_general_location_info");
            int8u location_type;
            Get_B1 (location_type,                              "location_type"); Param_Info1(Mmt_location_type(location_type));
            int64u Location_Size;
            switch (location_type)
            {
                case 0x00 : Location_Size=2; break;
                case 0x01 : Location_Size=4+4+2+2; break;
                case 0x02 : Location_Size=16+16+2+2; break;
                case 0x03 : Location_Size=2+2+2; break;
                case 0x04 : Location_Size=16+16+2+2; break;
                case 0x05 : Location_Size=1; break;
                default   : Location_Size=(int64u)-1; //Size not known, the remaining content can not be parsed
            }
            if (Location_Size>Element_Size-Element_Offset)
            {
                Element_End0();
                break;
            }
            switch (location_type)
            {
                case 0x00 :
                            {
                            int16u packet_id;
                            Get_B2 (packet_id,                  "packet_id");
                            if (!PacketId_IsKnown)
                            {
                                Asset.PacketId=packet_id;
                                PacketId_IsKnown=true;
                            }
                            }
                            break;
                case 0x01 :
                            Skip_B4(                            "ipv4_src_addr");
                            Skip_B4(                            "ipv4_dst_addr");
                            Skip_B2(                            "dst_port");
                            Skip_B2(                            "packet_id");
                            break;
                case 0x02 :
                            Skip_XX(16,                         "ipv6_src_addr");
                            Skip_XX(16,                         "ipv6_dst_addr");
                            Skip_B2(                            "dst_port");
                            Skip_B2(                            "packet_id");
                            break;
                case 0x03 :
                            Skip_B2(                            "network_id");
                            Skip_B2(                            "MPEG_2_transport_stream_id");
                            BS_Begin();
                            Skip_S1( 3,                         "reserved");
                            Skip_S2(13,                         "MPEG_2_PID");
                            BS_End();
                            break;
                case 0x04 :
                            Skip_XX(16,                         "ipv6_src_addr");
                            Skip_XX(16,                         "ipv6_dst_addr");
                            Skip_B2(                            "dst_port");
                            BS_Begin();
                            Skip_S1( 3,                         "reserved");
                            Skip_S2(13,                         "MPEG_2_PID");
                            BS_End();
                            break;
                case 0x05 :
                            {
                            int8u URL_length;
                            Get_B1 (URL_length,                 "URL_length");
                            if (URL_length>Element_Size-Element_Offset)
                            {
                                Element_End0();
                                Location_IsMalformed=true;
                                continue;
                            }
                            Skip_UTF8(URL_length,               "URL_byte");
                            }
                            break;
                default   : ;
            }
            Element_End0();
            Location_IsOk=true;
        }
        if (!Location_IsOk || Element_Size-Element_Offset<2)
        {
            Element_End0();
            break;
        }
        Get_B2 (asset_descriptors_length,                       "asset_descriptors_length");
        if (asset_descriptors_length>Element_Size-Element_Offset)
        {
            Element_End0();
            break;
        }
        Descriptors(asset_descriptors_length, &Asset);
        Element_End0();
        Assets.push_back(Asset);
    }

    FILLING_BEGIN();
        Message->Assets=Assets;
        Message->Mpt_Version=version;
        Message->Mpt_IsParsed=true;
        Message->Table_IsParsed=true;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::MH_EIT(int16u service_id, int8u section_number, bool current_next_indicator)
{
    //Parsing
    int16u tlv_stream_id;
    Get_B2 (tlv_stream_id,                                      "tlv_stream_id");
    Skip_B2(                                                    "original_network_id");
    Skip_B1(                                                    "segment_last_section_number");
    Skip_B1(                                                    "last_table_id");

    FILLING_BEGIN();
        Message->Eit_ServiceId=service_id;
        Message->Eit_ServiceId_IsKnown=true;
        Message->TlvStreamId=tlv_stream_id;
    FILLING_END();

    //The present event is the first event of the first section
    if (section_number || !current_next_indicator || Element_Size-Element_Offset<12)
        return;
    Element_Begin1("event");
    int32u start_time, duration;
    int16u event_id, start_date, descriptors_loop_length;
    int8u running_status;
    Get_B2 (event_id,                                           "event_id");
    Get_B2 (start_date,                                         "start_time (date)");
    Get_B3 (start_time,                                         "start_time (time)");
    Get_B3 (duration,                                           "duration");
    BS_Begin();
    Get_S1 ( 3, running_status,                                 "running_status"); Param_Info1(Mmt_running_status(running_status));
    Skip_SB(                                                    "free_CA_mode");
    Get_S2 (12, descriptors_loop_length,                        "descriptors_loop_length");
    BS_End();
    if (descriptors_loop_length>Element_Size-Element_Offset)
        descriptors_loop_length=(int16u)(Element_Size-Element_Offset);
    Descriptors(descriptors_loop_length);
    Element_End0();

    FILLING_BEGIN();
        Message->Eit_EventId=event_id;
        Message->Eit_StartDate=start_date;
        Message->Eit_StartTime=start_time;
        Message->Eit_Duration=duration;
        Message->Eit_IsParsed=true;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::MH_SDT(int16u tlv_stream_id)
{
    //Parsing
    Skip_B2(                                                    "original_network_id");
    Skip_B1(                                                    "reserved_future_use");

    FILLING_BEGIN();
        Message->TlvStreamId=tlv_stream_id;
    FILLING_END();

    while (Element_Size-Element_Offset>=5)
    {
        Element_Begin1("service");
        int16u service_id, descriptors_loop_length;
        int8u running_status;
        Get_B2 (service_id,                                     "service_id"); Element_Info1(Ztring().From_Number(service_id, 16));
        BS_Begin();
        Skip_S1( 3,                                             "reserved_future_use");
        Skip_S1( 3,                                             "EIT_user_defined_flags");
        Skip_SB(                                                "EIT_schedule_flag");
        Skip_SB(                                                "EIT_present_following_flag");
        Get_S1 ( 3, running_status,                             "running_status"); Param_Info1(Mmt_running_status(running_status));
        Skip_SB(                                                "free_CA_mode");
        Get_S2 (12, descriptors_loop_length,                    "descriptors_loop_length");
        BS_End();
        if (descriptors_loop_length>Element_Size-Element_Offset)
            descriptors_loop_length=(int16u)(Element_Size-Element_Offset);

        //The service of the present event if known, else the first one with a name
        bool IsSelected=!Message->Sdt_IsParsed && (!Message->Sdt_ServiceId_IsKnown || service_id==Message->Sdt_ServiceId);
        if (IsSelected)
        {
            Descriptors(descriptors_loop_length);
            if (!Message->ServiceName.empty())
                Message->Sdt_IsParsed=true;
        }
        else
        {
            mmt_message Ignored;
            mmt_message* Message_Save=Message;
            Message=&Ignored;
            Descriptors(descriptors_loop_length);
            Message=Message_Save;
        }
        Element_End0();
    }
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::MH_TOT()
{
    //Parsing
    int32u Time;
    int16u Date;
    Get_B2 (Date,                                               "JST_time (date)");
    Get_B3 (Time,                                               "JST_time (time)");
    if (Element_Size-Element_Offset>=2)
    {
        int16u descriptors_loop_length;
        BS_Begin();
        Skip_S1( 4,                                             "reserved");
        Get_S2 (12, descriptors_loop_length,                    "descriptors_loop_length");
        BS_End();
        if (descriptors_loop_length>Element_Size-Element_Offset)
            descriptors_loop_length=(int16u)(Element_Size-Element_Offset);
        Descriptors(descriptors_loop_length);
    }

    FILLING_BEGIN();
        int64s Seconds=Mmt_DateTime_To_Seconds(Date, Time);
        if (Seconds!=-1)
            Message->Tot=Seconds-Mmt_JST_Offset_Seconds;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Mmt_Signaling::Descriptors(int64u Size, mmt_asset* Asset)
{
    if (!Size)
        return;

    File_Mmt_Descriptors Parser;
    Parser.Message=Message;
    Parser.Asset=Asset;
    Element_Begin1("descriptors");
    Open_Buffer_Init(&Parser);
    Open_Buffer_Continue(&Parser, (size_t)Size);
    Element_End0();
}

} //NameSpace

#endif //MEDIAINFO_MMT_YES
