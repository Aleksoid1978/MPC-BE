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
#if defined(MEDIAINFO_TLV_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Tlv.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if defined(MEDIAINFO_MMT_YES)
    #include "MediaInfo/Multiple/File_Mmt.h"
#endif
#include <algorithm>
#include <cstring>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern const int32u CRC_32_MPEG_2_Table[256];

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
namespace packet_type
{
    const int8u IPv4_packet                         =0x01;
    const int8u IPv6_packet                         =0x02;
    const int8u Header_compressed_IP_packet         =0x03;
    const int8u Transmission_control_signal_packet  =0xFE;
    const int8u Null_packet                         =0xFF;
}

//---------------------------------------------------------------------------
namespace CID_header_type
{
    const int8u Partial_IPv4_and_partial_UDP        =0x20;
    const int8u IPv4_identifier                     =0x21;
    const int8u Partial_IPv6_and_partial_UDP        =0x60;
    const int8u No_compressed_header                =0x61;
}

//---------------------------------------------------------------------------
static const size_t Tlv_Header_Size=4;

//Count of consecutive packets with a coherent content for considering the stream as synchronized
static const size_t Tlv_Synchro_Count=8;

//Count of checked bytes of the last packets of a file not yet detected (a file with few packets):
//2 per packet (synchronization byte and known type) plus the content with a checked value, so 4 packets or fewer packets with a checked content
static const size_t Tlv_Synchro_Checked_FileEnd=8;

//Count of flows without header compression, the other ones are ignored
static const size_t Tlv_Uncompressed_Flows_Count_Max=256;

//Count of flows for which a parser is created, the other ones are ignored
#if defined(MEDIAINFO_MMT_YES)
static const size_t Tlv_Parsers_Count_Max=16;
#endif //defined(MEDIAINFO_MMT_YES)

//Count of bytes parsed at the end of the file for the last time stamps
static const int64u Tlv_Tail_Size=4*1024*1024;

//Count of bytes parsed from the beginning of the file when no flow is recognized
static const int64u Tlv_NoParser_Size_Max=64*1024*1024;

//---------------------------------------------------------------------------
static const int64s Ntp_To_Unix_Epoch=2208988800LL;
static const int16u Ntp_Port=123;
static const size_t Ntp_Size=48;

//---------------------------------------------------------------------------
static const char* Tlv_packet_type(int8u packet_type)
{
    switch (packet_type)
    {
        case packet_type::IPv4_packet                           : return "IPv4 packet";
        case packet_type::IPv6_packet                           : return "IPv6 packet";
        case packet_type::Header_compressed_IP_packet           : return "Header compressed IP packet";
        case packet_type::Transmission_control_signal_packet    : return "Transmission control signal packet";
        case packet_type::Null_packet                           : return "Null packet";
        default                                                 : return "";
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Tlv_CID_header_type(int8u CID_header_type)
{
    switch (CID_header_type)
    {
        case CID_header_type::Partial_IPv4_and_partial_UDP      : return "Partial IPv4 header and partial UDP header";
        case CID_header_type::IPv4_identifier                   : return "IPv4 identifier";
        case CID_header_type::Partial_IPv6_and_partial_UDP      : return "Partial IPv6 header and partial UDP header";
        case CID_header_type::No_compressed_header              : return "No compressed header";
        default                                                 : return "";
    }
}

//---------------------------------------------------------------------------
static const char* Tlv_descriptor_tag(int8u descriptor_tag)
{
    switch (descriptor_tag)
    {
        case 0x40 : return "network_name_descriptor";
        case 0x41 : return "service_list_descriptor";
        case 0x43 : return "satellite_delivery_system_descriptor";
        case 0xCD : return "remote_control_key_descriptor";
        case 0xFE : return "system_management_descriptor";
        default   : return "";
    }
}

//---------------------------------------------------------------------------
static const char* Tlv_service_type(int8u service_type)
{
    switch (service_type)
    {
        case 0x01 : return "Digital TV service";
        case 0x02 : return "Digital audio service";
        case 0xA1 : return "Special video service";
        case 0xA2 : return "Special audio service";
        case 0xA3 : return "Special data service";
        case 0xA4 : return "Engineering service";
        case 0xA5 : return "Promotion video service";
        case 0xA6 : return "Promotion audio service";
        case 0xA7 : return "Promotion data service";
        case 0xA8 : return "Data service for accumulation in advance";
        case 0xA9 : return "Data service exclusive for accumulation";
        case 0xAA : return "Book mark list data service";
        case 0xC0 : return "Data service";
        case 0xC1 : return "Storage type service using TLV";
        case 0xC2 : return "Multimedia service";
        default   : return "";
    }
}
#endif //MEDIAINFO_TRACE

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
static bool Tlv_IsKnown(int8u packet_type)
{
    switch (packet_type)
    {
        case packet_type::IPv4_packet                           :
        case packet_type::IPv6_packet                           :
        case packet_type::Header_compressed_IP_packet           :
        case packet_type::Transmission_control_signal_packet    :
        case packet_type::Null_packet                           :
                                                                  return true;
        default                                                 : return false;
    }
}

//---------------------------------------------------------------------------
// Coherency of the beginning of the content of a packet, Size is the count of bytes of content which are available
static bool Tlv_IsCoherent(int8u packet_type, int16u length, const int8u* Data, size_t Size)
{
    switch (packet_type)
    {
        case packet_type::IPv4_packet :
                                        if (length<20)
                                            return false;
                                        return !Size || (Data[0]>>4)==4;
        case packet_type::IPv6_packet :
                                        if (length<40)
                                            return false;
                                        return !Size || (Data[0]>>4)==6;
        case packet_type::Header_compressed_IP_packet :
                                        if (length<3)
                                            return false;
                                        if (Size<3)
                                            return true;
                                        switch (Data[2])
                                        {
                                            case CID_header_type::Partial_IPv4_and_partial_UDP  : return length>=3+16+4;
                                            case CID_header_type::IPv4_identifier               : return length>=3+2;
                                            case CID_header_type::Partial_IPv6_and_partial_UDP  : return length>=3+38+4;
                                            case CID_header_type::No_compressed_header          : return true;
                                            default                                             : return false;
                                        }
        case packet_type::Transmission_control_signal_packet :
                                        if (length<3+5+4)
                                            return false;
                                        if (Size<3)
                                            return true;
                                        return (size_t)3+(BigEndian2int16u(Data+1)&0x0FFF)<=length;
        case packet_type::Null_packet :
                                        if (Size>length)
                                            Size=length;
                                        for (size_t Pos=0; Pos<Size; Pos++)
                                            if (Data[Pos]!=0xFF)
                                                return false;
                                        return true;
        default                       : return false;
    }
}

//---------------------------------------------------------------------------
// Count of bytes of the content of a coherent and complete packet having a checked value
static size_t Tlv_Checked_Size(int8u packet_type, int16u length, const int8u* Data)
{
    switch (packet_type)
    {
        case packet_type::IPv4_packet :
                                        return BigEndian2int16u(Data+2)==length?2:0; //Total length
        case packet_type::IPv6_packet :
                                        return BigEndian2int16u(Data+4)==length-40?2:0; //Payload length
        case packet_type::Transmission_control_signal_packet :
                                        {
                                        int32u CRC_32=0xFFFFFFFF;
                                        const int8u* End=Data+3+(BigEndian2int16u(Data+1)&0x0FFF);
                                        while (Data<End)
                                            CRC_32=(CRC_32<<8)^CRC_32_MPEG_2_Table[(CRC_32>>24)^(*Data++)];
                                        return CRC_32?0:4;
                                        }
        case packet_type::Null_packet :
                                        return length; //Padding bytes
        default                       : return 0;
    }
}

//---------------------------------------------------------------------------
File_Tlv::ip_address::ip_address()
    : IsIPv6(false)
{
    memset(Value, 0, sizeof(Value));
}

//---------------------------------------------------------------------------
bool File_Tlv::ip_address::Matches(const ip_address& Prefix, int8u Prefix_Length) const
{
    if (IsIPv6!=Prefix.IsIPv6)
        return false;
    size_t Pos=IsIPv6?0:12;
    size_t Bits=Prefix_Length;
    if (Bits>(sizeof(Value)-Pos)*8)
        Bits=(sizeof(Value)-Pos)*8;
    for (; Bits>=8; Bits-=8, Pos++)
        if (Value[Pos]!=Prefix.Value[Pos])
            return false;
    if (!Bits)
        return true;
    int8u Mask=(int8u)(0xFF<<(8-Bits));
    return (Value[Pos]&Mask)==(Prefix.Value[Pos]&Mask);
}

//---------------------------------------------------------------------------
bool File_Tlv::ip_address::operator<(const ip_address& Other) const
{
    if (IsIPv6!=Other.IsIPv6)
        return !IsIPv6;
    return memcmp(Value, Other.Value, sizeof(Value))<0;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Tlv::File_Tlv()
{
    //Configuration
    ParserName="TLV";
    MustSynchronize=true;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Tlv::Streams_Accept()
{
    Fill(Stream_General, 0, General_Format, "TLV");
}

//---------------------------------------------------------------------------
void File_Tlv::Streams_Finish()
{
    if (!Network_Name.empty())
        Fill(Stream_General, 0, General_NetworkName, Network_Name);

    //Content of the flows
    size_t Contents_Count=0;
    Parsers_ForEach([&](flow& Flow)
    {
        if (Flow.Parser->Status[IsAccepted])
            Contents_Count++;
    });
    bool HasContent=false;
    auto Content=[&](flow& Flow, int16u Flow_ID)
    {
        File__Analyze* Parser=Flow.Parser.get();
        if (!Parser || !Parser->Status[IsAccepted])
            return;
        Finish(Parser);
        if (!HasContent)
        {
            Ztring Format=Parser->Retrieve(Stream_General, 0, General_Format);
            Merge(*Parser, Stream_General, 0, 0);
            if (!Format.empty())
                Fill(Stream_General, 0, General_Format, Format+__T("/TLV"), true);
            HasContent=true;
        }
        for (size_t StreamKind=Stream_General+1; StreamKind<Stream_Max; StreamKind++)
            for (size_t StreamPos=0; StreamPos<Parser->Count_Get((stream_t)StreamKind); StreamPos++)
            {
                Stream_Prepare((stream_t)StreamKind);
                Merge(*Parser, (stream_t)StreamKind, StreamPos, StreamPos_Last);
                if (Contents_Count>1)
                {
                    //Same identifiers may be used in several flows
                    Ztring ID=Ztring::ToZtring(Flow_ID)+__T('-')+Retrieve((stream_t)StreamKind, StreamPos_Last, General_ID);
                    Ztring ID_String=Get_Hex_ID(Flow_ID)+__T('-')+Retrieve((stream_t)StreamKind, StreamPos_Last, General_ID_String);
                    Fill((stream_t)StreamKind, StreamPos_Last, General_ID, ID, true);
                    Fill((stream_t)StreamKind, StreamPos_Last, General_ID_String, ID_String, true);
                }
            }
    };
    for (compressed_flows::iterator Flow=Compressed_Flows.begin(); Flow!=Compressed_Flows.end(); ++Flow)
        Content(Flow->second, Flow->first); //Context identifier
    for (uncompressed_flows::iterator Flow=Uncompressed_Flows.begin(); Flow!=Uncompressed_Flows.end(); ++Flow)
        Content(Flow->second, Flow->first.second); //Destination port
    if (Contents_Count>1)
    {
        //Not about the whole content
        Clear(Stream_General, 0, General_Title);
        Clear(Stream_General, 0, General_ServiceName);
        Clear(Stream_General, 0, General_ServiceProvider);
        Clear(Stream_General, 0, General_ServiceType);
    }

    //Clock
    if (Ntp_First!=-1 && Retrieve_IsEmpty(Stream_General, 0, General_Duration_Start))
    {
        Fill(Stream_General, 0, General_Duration_Start, Ztring().Date_From_Seconds_1970(Ntp_First));
        if (Ntp_Last>Ntp_First)
        {
            Fill(Stream_General, 0, General_Duration_End, Ztring().Date_From_Seconds_1970(Ntp_Last));
            if (Retrieve_IsEmpty(Stream_General, 0, General_Duration))
                Fill(Stream_General, 0, General_Duration, (Ntp_Last-Ntp_First)*1000);
        }
    }

    Parsers.clear();
    Compressed_Flows.clear();
    Uncompressed_Flows.clear();
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Tlv::Synchronize()
{
    //Synchronizing
    while (Buffer_Offset+Tlv_Header_Size<=Buffer_Size)
    {
        const int8u* Sync=(const int8u*)memchr(Buffer+Buffer_Offset, 0x7F, Buffer_Size-Buffer_Offset);
        if (!Sync)
        {
            Buffer_Offset=Buffer_Size;
            return false;
        }
        Buffer_Offset=(size_t)(Sync-Buffer);

        //Testing the coherency of the next packets
        size_t Offset=Buffer_Offset;
        size_t Count=0;
        bool IsNOK=false;
        for (; Count<Tlv_Synchro_Count; Count++)
        {
            if (Offset+Tlv_Header_Size>Buffer_Size)
                break;
            int8u packet_type=Buffer[Offset+1];
            int16u length=BigEndian2int16u(Buffer+Offset+2);
            if (Buffer[Offset]!=0x7F || !Tlv_IsKnown(packet_type) || !Tlv_IsCoherent(packet_type, length, Buffer+Offset+Tlv_Header_Size, Buffer_Size-(Offset+Tlv_Header_Size)))
            {
                IsNOK=true;
                break;
            }
            Offset+=Tlv_Header_Size+length;
        }
        if (!IsNOK)
        {
            if (Count==Tlv_Synchro_Count)
                return true;
            if (!Count || File_Offset+Buffer_Size<File_Size)
                return false; //Need more data
            if (Status[IsAccepted])
                return true; //Last packets of the file
            if (Offset>Buffer_Size)
                return false; //The last packet is not complete
            size_t Checked=0;
            Offset=Buffer_Offset;
            for (; Count; Count--)
            {
                int16u length=BigEndian2int16u(Buffer+Offset+2);
                Checked+=2+Tlv_Checked_Size(Buffer[Offset+1], length, Buffer+Offset+Tlv_Header_Size);
                Offset+=Tlv_Header_Size+length;
            }
            return Checked>=Tlv_Synchro_Checked_FileEnd; //Last packets of the file, if a single empty packet it may be anything
        }

        Buffer_Offset++;
    }

    return false;
}

//---------------------------------------------------------------------------
bool File_Tlv::Synched_Test()
{
    //Must have enough buffer for having header
    if (Buffer_Offset+Tlv_Header_Size>Buffer_Size)
        return false;

    //Quick test of synchro
    if (Buffer[Buffer_Offset]!=0x7F || !Tlv_IsKnown(Buffer[Buffer_Offset+1]))
    {
        Synched=false;
        return true;
    }

    //The last packet may be incomplete (e.g. end of a capture), it is ignored
    if (File_Offset+Buffer_Offset+Tlv_Header_Size+BigEndian2int16u(Buffer+Buffer_Offset+2)>File_Size)
    {
        Buffer_Offset=Buffer_Size;
        return false;
    }

    //We continue
    return true;
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Tlv::Read_Buffer_Unsynched()
{
    Parsers_Unsynch();
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Tlv::Header_Parse()
{
    //Parsing
    int16u length;
    int8u packet_type;
    BS_Begin();
    Mark_0();
    Mark_1();
    Skip_S1(6,                                                  "reserved_future_use");
    BS_End();
    Get_B1 (packet_type,                                        "packet_type"); Param_Info1(Tlv_packet_type(packet_type));
    Get_B2 (length,                                             "length");

    //Filling
    Header_Fill_Code(packet_type, Tlv_packet_type(packet_type));
    Header_Fill_Size(Tlv_Header_Size+length);
}

//---------------------------------------------------------------------------
void File_Tlv::Data_Parse()
{
    if (!Status[IsAccepted])
        Accept();

    //Parsing
    switch (Element_Code)
    {
        case packet_type::IPv4_packet                           : IPv4_packet(); break;
        case packet_type::IPv6_packet                           : IPv6_packet(); break;
        case packet_type::Header_compressed_IP_packet           : Header_compressed_IP_packet(); break;
        case packet_type::Transmission_control_signal_packet    : Transmission_control_signal_packet(); break;
        case packet_type::Null_packet                           : Null_packet(); break;
        default                                                 : ;
    }
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Data");

    //Parsing strategy: the beginning of the file up to the description of the content of all flows, then the end of the file for the last time stamps
    if (Tail_IsParsing || Config->ParseSpeed>=1 || File_GoTo!=(int64u)-1)
        return;
    bool HasContent=false, HasContentNotFilled=false;
    int64u Seek_Request=(int64u)-1;
    Parsers_ForEach([&](flow& Flow)
    {
        if (Flow.Parser->Status[IsAccepted])
        {
            HasContent=true;
            if (!Flow.Parser->Status[IsFilled])
                HasContentNotFilled=true;
        }
        #if defined(MEDIAINFO_MMT_YES)
            File_Mmt* Parser=static_cast<File_Mmt*>(Flow.Parser.get());
            if (Parser->Seek_Request!=(int64u)-1)
            {
                Seek_Request=Parser->Seek_Request;
                Parser->Seek_Request=(int64u)-1;
            }
        #endif //defined(MEDIAINFO_MMT_YES)
    });
    if (Seek_Request!=(int64u)-1 && Seek_Request>File_Offset+Buffer_Offset+Element_Size && Seek_Request<File_Size)
    {
        //The content at the beginning of the file is not the main content
        Parsers_Unsynch();
        GoTo(Seek_Request, "TLV");
        return;
    }
    if (HasContentNotFilled || (!HasContent && File_Offset+Buffer_Offset<Tlv_NoParser_Size_Max))
        return;
    Fill();
    Tail_IsParsing=true;
    if (File_Size!=(int64u)-1 && File_Offset+Buffer_Offset+Element_Size+Tlv_Tail_Size<File_Size)
    {
        Parsers_Unsynch();
        GoToFromEnd(Tlv_Tail_Size, "TLV");
    }
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Tlv::IPv4_packet()
{
    //Integrity
    if (Element_Size<20)
    {
        Trusted_IsNot("Size is wrong");
        return;
    }

    //Parsing
    ip_address Destination;
    int16u total_length, fragment_offset;
    int8u version, IHL, protocol;
    bool more_fragments;
    Element_Begin1("IPv4 header");
    BS_Begin();
    Get_S1 ( 4, version,                                        "version");
    Get_S1 ( 4, IHL,                                            "IHL");
    Skip_S1( 8,                                                 "type_of_service");
    Get_S2 (16, total_length,                                   "total_length");
    Skip_S2(16,                                                 "identification");
    Skip_SB(                                                    "reserved");
    Skip_SB(                                                    "dont_fragment");
    Get_SB (    more_fragments,                                 "more_fragments");
    Get_S2 (13, fragment_offset,                                "fragment_offset");
    Skip_S1( 8,                                                 "time_to_live");
    Get_S1 ( 8, protocol,                                       "protocol");
    Skip_S2(16,                                                 "header_checksum");
    BS_End();
    Skip_B4(                                                    "source_address");
    memcpy(Destination.Value+12, Buffer+Buffer_Offset+(size_t)Element_Offset, 4);
    Skip_B4(                                                    "destination_address");
    if (version!=4 || IHL<5 || (int64u)IHL*4>Element_Size || total_length<IHL*4 || total_length>Element_Size)
    {
        Element_End0();
        Trusted_IsNot("IPv4 header");
        return;
    }
    if (IHL>5)
        Skip_XX((IHL-5)*4,                                      "options");
    Element_End0();

    if (protocol!=17 || more_fragments || fragment_offset) //UDP only, fragmented datagrams are not handled
        return;
    if (Element_Size-Element_Offset<8)
        return;
    int16u destination_port=BigEndian2int16u(Buffer+Buffer_Offset+(size_t)Element_Offset+2);
    flow* Flow=Uncompressed_Flow(Destination, destination_port);
    if (!Flow)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    }
    UDP(*Flow, Udp_Header);
}

//---------------------------------------------------------------------------
void File_Tlv::IPv6_packet()
{
    //Integrity
    if (Element_Size<40)
    {
        Trusted_IsNot("Size is wrong");
        return;
    }

    //Parsing
    ip_address Destination;
    int16u payload_length;
    int8u version, next_header;
    Element_Begin1("IPv6 header");
    BS_Begin();
    Get_S1 ( 4, version,                                        "version");
    Skip_S1( 8,                                                 "traffic_class");
    Skip_S3(20,                                                 "flow_label");
    BS_End();
    Get_B2 (payload_length,                                     "payload_length");
    Get_B1 (next_header,                                        "next_header");
    Skip_B1(                                                    "hop_limit");
    Skip_XX(16,                                                 "source_address");
    Destination.IsIPv6=true;
    memcpy(Destination.Value, Buffer+Buffer_Offset+(size_t)Element_Offset, 16);
    Skip_XX(16,                                                 "destination_address");
    Element_End0();
    if (version!=6 || payload_length>Element_Size-Element_Offset)
    {
        Trusted_IsNot("IPv6 header");
        return;
    }

    if (next_header!=17) //UDP only
        return;
    if (Element_Size-Element_Offset<8)
        return;
    int16u destination_port=BigEndian2int16u(Buffer+Buffer_Offset+(size_t)Element_Offset+2);
    flow* Flow=Uncompressed_Flow(Destination, destination_port);
    if (!Flow)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    }
    UDP(*Flow, Udp_Header);
}

//---------------------------------------------------------------------------
void File_Tlv::Header_compressed_IP_packet()
{
    //Parsing
    int16u CID;
    int8u SN, CID_header_type;
    BS_Begin();
    Get_S2 (12, CID,                                            "CID");
    Get_S1 ( 4, SN,                                             "SN");
    BS_End();
    Get_B1 (CID_header_type,                                    "CID_header_type"); Param_Info1(Tlv_CID_header_type(CID_header_type));
    Element_Info1(CID);

    flow& Flow=Compressed_Flows[CID];

    //Lost packets
    //A context carries several streams and the missing packet may be from any of them, so the parser is not resynchronized,
    //it has its own sequence numbers for knowing which stream misses a packet
    if (Flow.SN!=(int8u)-1 && SN!=((Flow.SN+1)&0xF))
        Element_Info1("Discontinuity");
    Flow.SN=SN;

    switch (CID_header_type)
    {
        case CID_header_type::Partial_IPv4_and_partial_UDP :
                                                            {
                                                            if (Element_Size-Element_Offset<16+4)
                                                            {
                                                                Trusted_IsNot("Partial IPv4 header");
                                                                return;
                                                            }
                                                            ip_address Destination;
                                                            IPv4_header_wo_length(Destination);
                                                            if (Flow.Destination_IsKnown && Flow.Parser && (Destination<Flow.Destination || Flow.Destination<Destination))
                                                            {
                                                                //The context is used for another flow
                                                                Flow_Parser_Delete(Flow);
                                                            }
                                                            Flow.Destination=Destination;
                                                            UDP(Flow, Udp_Header_wo_length);
                                                            }
                                                            break;
        case CID_header_type::IPv4_identifier :
                                                            Skip_B2(        "identification");
                                                            UDP(Flow, Udp_NoHeader);
                                                            break;
        case CID_header_type::Partial_IPv6_and_partial_UDP :
                                                            {
                                                            if (Element_Size-Element_Offset<38+4)
                                                            {
                                                                Trusted_IsNot("Partial IPv6 header");
                                                                return;
                                                            }
                                                            ip_address Destination;
                                                            int8u next_header;
                                                            IPv6_header_wo_length(Destination, next_header);
                                                            if (Flow.Destination_IsKnown && Flow.Parser && (Destination<Flow.Destination || Flow.Destination<Destination))
                                                            {
                                                                //The context is used for another flow
                                                                Flow_Parser_Delete(Flow);
                                                            }
                                                            Flow.Destination=Destination;
                                                            UDP(Flow, Udp_Header_wo_length);
                                                            }
                                                            break;
        case CID_header_type::No_compressed_header :
                                                            UDP(Flow, Udp_NoHeader);
                                                            break;
        default                                            :
                                                            Trusted_IsNot("CID_header_type");
    }
}

//---------------------------------------------------------------------------
void File_Tlv::Transmission_control_signal_packet()
{
    //Integrity
    if (Element_Size<3+5+4)
    {
        Trusted_IsNot("Size is wrong");
        return;
    }
    int16u section_length=BigEndian2int16u(Buffer+Buffer_Offset+1)&0x0FFF;
    if ((int64u)3+section_length>Element_Size || section_length<5+4)
    {
        Trusted_IsNot("section_length");
        return;
    }
    int32u CRC_32=0xFFFFFFFF;
    const int8u* CRC_32_Buffer=Buffer+Buffer_Offset;
    const int8u* CRC_32_Buffer_End=CRC_32_Buffer+3+section_length;
    while (CRC_32_Buffer<CRC_32_Buffer_End)
        CRC_32=(CRC_32<<8)^CRC_32_MPEG_2_Table[(CRC_32>>24)^(*CRC_32_Buffer++)];
    if (CRC_32)
    {
        Skip_XX(Element_Size,                                   "Data (CRC error)");
        Trusted_IsNot("CRC error");
        return;
    }

    //Parsing
    int16u table_id_extension;
    int8u table_id;
    bool current_next_indicator;
    Get_B1 (table_id,                                           "table_id");
    BS_Begin();
    Skip_SB(                                                    "section_syntax_indicator");
    Skip_SB(                                                    "reserved_future_use");
    Skip_S1( 2,                                                 "reserved");
    Skip_S2(12,                                                 "section_length");
    BS_End();
    Get_B2 (table_id_extension,                                 "table_id_extension");
    BS_Begin();
    Skip_S1( 2,                                                 "reserved");
    Skip_S1( 5,                                                 "version_number");
    Get_SB (    current_next_indicator,                         "current_next_indicator");
    BS_End();
    Skip_B1(                                                    "section_number");
    Skip_B1(                                                    "last_section_number");
    int64u Element_Size_Save=Element_Size;
    Element_Size=(int64u)3+section_length-4;
    switch (table_id)
    {
        case 0x40 : Element_Info1("TLV-NIT (actual network)"); TLV_NIT(); break;
        case 0x41 : Element_Info1("TLV-NIT (other network)"); TLV_NIT(); break;
        case 0xFE : if (!table_id_extension)
                    {
                        Element_Info1("AMT");
                        AMT(current_next_indicator);
                    }
                    break;
        default   : ;
    }
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Data");
    Element_Size=Element_Size_Save;
    Skip_B4(                                                    "CRC_32");
}

//---------------------------------------------------------------------------
void File_Tlv::Null_packet()
{
    Skip_XX(Element_Size,                                       "Padding");
}

//---------------------------------------------------------------------------
void File_Tlv::TLV_NIT()
{
    //Parsing
    int16u network_descriptors_length, TLV_stream_loop_length;
    BS_Begin();
    Skip_S1( 4,                                                 "reserved_future_use");
    Get_S2 (12, network_descriptors_length,                     "network_descriptors_length");
    BS_End();
    Descriptors(network_descriptors_length);
    BS_Begin();
    Skip_S1( 4,                                                 "reserved_future_use");
    Get_S2 (12, TLV_stream_loop_length,                         "TLV_stream_loop_length");
    BS_End();
    int64u End=Element_Offset+TLV_stream_loop_length;
    if (End>Element_Size)
        End=Element_Size;
    while (Element_Offset+6<=End)
    {
        Element_Begin1("TLV stream");
        int16u tlv_stream_id, tlv_stream_descriptors_length;
        Get_B2 (tlv_stream_id,                                  "tlv_stream_id"); Element_Info1(Ztring().From_Number(tlv_stream_id, 16));
        Skip_B2(                                                "original_network_id");
        BS_Begin();
        Skip_S1( 4,                                             "reserved_future_use");
        Get_S2 (12, tlv_stream_descriptors_length,              "tlv_stream_descriptors_length");
        BS_End();
        if (Element_Offset+tlv_stream_descriptors_length>End)
            tlv_stream_descriptors_length=(int16u)(End-Element_Offset);
        Descriptors(tlv_stream_descriptors_length);
        Element_End0();
    }
}

//---------------------------------------------------------------------------
// IsCurrent is false for a table which is not yet applicable, it is not used
void File_Tlv::AMT(bool IsCurrent)
{
    //Parsing
    std::vector<amt_entry> Entries;
    int16u num_of_service_id;
    BS_Begin();
    Get_S2 (10, num_of_service_id,                              "num_of_service_id");
    Skip_S1( 6,                                                 "reserved_future_use");
    BS_End();
    for (int16u Pos=0; Pos<num_of_service_id; Pos++)
    {
        if (Element_Size-Element_Offset<4)
            break;
        Element_Begin1("service");
        int16u service_id, service_loop_length;
        bool ip_version;
        Get_B2 (service_id,                                     "service_id"); Element_Info1(Ztring().From_Number(service_id, 16));
        BS_Begin();
        Get_SB (    ip_version,                                 "ip_version"); Param_Info1(ip_version?"IPv6":"IPv4");
        Skip_S1( 5,                                             "reserved_future_use");
        Get_S2 (10, service_loop_length,                        "service_loop_length");
        BS_End();
        int64u End=Element_Offset+service_loop_length;
        if (End>Element_Size)
            End=Element_Size;
        size_t Address_Size=ip_version?16:4;
        if (Element_Offset+2*(Address_Size+1)<=End)
        {
            amt_entry Entry;
            Entry.Destination.IsIPv6=ip_version;
            Skip_XX(Address_Size,                               "src_address");
            Skip_B1(                                            "src_address_mask");
            memcpy(Entry.Destination.Value+(sizeof(Entry.Destination.Value)-Address_Size), Buffer+Buffer_Offset+(size_t)Element_Offset, Address_Size);
            Skip_XX(Address_Size,                               "dst_address");
            Get_B1 (Entry.Destination_Mask,                     "dst_address_mask");
            Entries.push_back(Entry);
        }
        if (Element_Offset<End)
            Skip_XX(End-Element_Offset,                         "private_data_byte");
        Element_End0();
    }

    FILLING_BEGIN();
        if (IsCurrent)
        {
            Amt=Entries;
            Amt_IsKnown=true;
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Tlv::Descriptors(int16u Length)
{
    int64u End=Element_Offset+Length;
    if (End>Element_Size)
        End=Element_Size;
    while (Element_Offset+2<=End)
    {
        Element_Begin0();
        int8u descriptor_tag, descriptor_length;
        Get_B1 (descriptor_tag,                                 "descriptor_tag");
        Get_B1 (descriptor_length,                              "descriptor_length");
        #if MEDIAINFO_TRACE
            const char* Name=Tlv_descriptor_tag(descriptor_tag);
            Element_Name(Name[0]?Ztring().From_UTF8(Name):Ztring().From_Number(descriptor_tag, 16));
        #endif //MEDIAINFO_TRACE
        int64u Descriptor_End=Element_Offset+descriptor_length;
        if (Descriptor_End>End)
            Descriptor_End=End;
        switch (descriptor_tag)
        {
            case 0x40 : //network_name_descriptor
                        {
                        Ztring Name;
                        Get_UTF8(Descriptor_End-Element_Offset, Name, "network_name");
                        if (Network_Name.empty())
                            Network_Name=Name;
                        }
                        break;
            case 0x41 : //service_list_descriptor
                        while (Element_Offset+3<=Descriptor_End)
                        {
                            int8u service_type;
                            Skip_B2(                            "service_id");
                            Get_B1 (service_type,               "service_type"); Param_Info1(Tlv_service_type(service_type));
                        }
                        break;
            default   : ;
        }
        if (Element_Offset<Descriptor_End)
            Skip_XX(Descriptor_End-Element_Offset,              "Data");
        Element_End0();
    }
    if (Element_Offset<End)
        Skip_XX(End-Element_Offset,                             "Data");
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
void File_Tlv::IPv4_header_wo_length(ip_address& Destination)
{
    Element_Begin1("IPv4_header_wo_length");
    BS_Begin();
    Skip_S1( 4,                                                 "version");
    Skip_S1( 4,                                                 "IHL");
    Skip_S1( 8,                                                 "type_of_service");
    Skip_S2(16,                                                 "identification");
    Skip_S1( 3,                                                 "flags");
    Skip_S2(13,                                                 "fragment_offset");
    Skip_S1( 8,                                                 "time_to_live");
    Skip_S1( 8,                                                 "protocol");
    BS_End();
    Skip_B4(                                                    "source_address");
    memcpy(Destination.Value+12, Buffer+Buffer_Offset+(size_t)Element_Offset, 4);
    Skip_B4(                                                    "destination_address");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Tlv::IPv6_header_wo_length(ip_address& Destination, int8u& next_header)
{
    Element_Begin1("IPv6_header_wo_length");
    BS_Begin();
    Skip_S1( 4,                                                 "version");
    Skip_S1( 8,                                                 "traffic_class");
    Skip_S3(20,                                                 "flow_label");
    BS_End();
    Get_B1 (next_header,                                        "next_header");
    Skip_B1(                                                    "hop_limit");
    Skip_XX(16,                                                 "source_address");
    Destination.IsIPv6=true;
    memcpy(Destination.Value, Buffer+Buffer_Offset+(size_t)Element_Offset, 16);
    Skip_XX(16,                                                 "destination_address");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Tlv::UDP(flow& Flow, udp_header Header)
{
    //Parsing
    if (Header!=Udp_NoHeader)
    {
        Element_Begin1(Header==Udp_Header?"UDP header":"UDP_header_wo_length");
        Skip_B2(                                                "source_port");
        Get_B2 (Flow.Destination_Port,                          "destination_port");
        if (Header==Udp_Header)
        {
            int16u length;
            Get_B2 (length,                                     "length");
            Skip_B2(                                            "checksum");
            if (length<8 || (int64u)length-8>Element_Size-Element_Offset)
            {
                Element_End0();
                Trusted_IsNot("UDP length");
                return;
            }
        }
        Element_End0();
        Flow.Destination_IsKnown=true;
    }

    //Clock
    if (Flow.Destination_IsKnown && Flow.Destination_Port==Ntp_Port)
    {
        if (Flow.Parser && !Flow.Parser->Status[IsAccepted])
            Flow_Parser_Delete(Flow); //Created before the destination of the flow was known
        NTP();
        return;
    }

    //Content
    if (!Flow.Parser)
    {
        #if defined(MEDIAINFO_MMT_YES)
            if (Parsers.size()<Tlv_Parsers_Count_Max && Flow_IsService(Flow))
            {
                File_Mmt* Parser=new File_Mmt;
                Flow.Parser.reset(Parser);
                Open_Buffer_Init(Parser);
                if (Ntp_Last!=-1)
                    Parser->ReferenceClock(Ntp_Last);
                Parsers.push_back(&Flow);
            }
        #endif //defined(MEDIAINFO_MMT_YES)
    }
    else if (!Flow_IsService(Flow) && !Flow.Parser->Status[IsAccepted])
    {
        //The destination of the flow is now known and is not the one of a service
        Flow_Parser_Delete(Flow);
    }
    if (!Flow.Parser)
    {
        Skip_XX(Element_Size-Element_Offset,                    "Data");
        return;
    }
    #if defined(MEDIAINFO_MMT_YES)
        static_cast<File_Mmt*>(Flow.Parser.get())->Seek_IsPossible=Parsers.size()==1 && !Tail_IsParsing && Config->ParseSpeed<1 && File_Size!=(int64u)-1;
    #endif //defined(MEDIAINFO_MMT_YES)
    Open_Buffer_Continue(Flow.Parser.get());
}

//---------------------------------------------------------------------------
void File_Tlv::NTP()
{
    //Integrity
    if (Element_Size-Element_Offset<Ntp_Size)
        return;
    const int8u* Ntp=Buffer+Buffer_Offset+(size_t)Element_Offset;
    if (!(Ntp[0]&0x07) || Ntp[1]>15) //Mode and stratum
        return;

    //Parsing
    int32u Seconds;
    Element_Begin1("NTP");
    BS_Begin();
    Skip_S1(2,                                                  "leap_indicator");
    Skip_S1(3,                                                  "version");
    Skip_S1(3,                                                  "mode");
    BS_End();
    Skip_B1(                                                    "stratum");
    Skip_B1(                                                    "poll");
    Skip_B1(                                                    "precision");
    Skip_B4(                                                    "root_delay");
    Skip_B4(                                                    "root_dispersion");
    Skip_B4(                                                    "reference_identification");
    Skip_B8(                                                    "reference_timestamp");
    Skip_B8(                                                    "origin_timestamp");
    Skip_B8(                                                    "receive_timestamp");
    Get_B4 (Seconds,                                            "transmit_timestamp (seconds)");
    Skip_B4(                                                    "transmit_timestamp (fraction)");
    Element_End0();

    FILLING_BEGIN();
        if (!Seconds)
            return;
        int64s Utc=(int64s)Seconds-Ntp_To_Unix_Epoch;
        #if MEDIAINFO_TRACE
            Element_Info1(Ztring().Date_From_Seconds_1970(Utc));
        #endif //MEDIAINFO_TRACE
        if (Ntp_First==-1 || Utc<Ntp_First)
            Ntp_First=Utc;
        if (Ntp_Last==-1 || Utc>Ntp_Last)
            Ntp_Last=Utc;
        #if defined(MEDIAINFO_MMT_YES)
            Parsers_ForEach([&](flow& Flow)
            {
                static_cast<File_Mmt*>(Flow.Parser.get())->ReferenceClock(Utc);
            });
        #endif //defined(MEDIAINFO_MMT_YES)
    FILLING_END();
}

//---------------------------------------------------------------------------
// A flow is tested as a service if its destination is not known, if the address map table is not known or if its destination is in the address map table
bool File_Tlv::Flow_IsService(const flow& Flow) const
{
    if (!Flow.Destination_IsKnown || !Amt_IsKnown)
        return true;
    for (size_t Pos=0; Pos<Amt.size(); Pos++)
        if (Flow.Destination.Matches(Amt[Pos].Destination, Amt[Pos].Destination_Mask))
            return true;
    return false;
}

//---------------------------------------------------------------------------
File_Tlv::flow* File_Tlv::Uncompressed_Flow(const ip_address& Destination, int16u Destination_Port)
{
    std::pair<ip_address, int16u> Key(Destination, Destination_Port);
    uncompressed_flows::iterator Flow=Uncompressed_Flows.find(Key);
    if (Flow==Uncompressed_Flows.end())
    {
        if (Uncompressed_Flows.size()>=Tlv_Uncompressed_Flows_Count_Max)
            return nullptr;
        Flow=Uncompressed_Flows.insert(std::make_pair(Key, flow())).first;
        Flow->second.Destination=Destination;
    }
    return &Flow->second;
}

//---------------------------------------------------------------------------
void File_Tlv::Flow_Parser_Delete(flow& Flow)
{
    Parsers.erase(std::remove(Parsers.begin(), Parsers.end(), &Flow), Parsers.end());
    Flow.Parser.reset();
}

//---------------------------------------------------------------------------
void File_Tlv::Parsers_Unsynch()
{
    Parsers_ForEach([&](flow& Flow)
    {
        Flow.Parser->Open_Buffer_Unsynch();
    });
    for (compressed_flows::iterator Flow=Compressed_Flows.begin(); Flow!=Compressed_Flows.end(); ++Flow)
        Flow->second.SN=(int8u)-1;
}

} //NameSpace

#endif //MEDIAINFO_TLV_YES
