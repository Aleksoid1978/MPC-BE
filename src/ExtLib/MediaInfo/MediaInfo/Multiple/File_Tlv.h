/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about TLV (Type Length Value) multiplexing of IP packets
// ITU-R BT.1869, ARIB STD-B32 Part 3
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_TlvH
#define MediaInfo_File_TlvH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include <map>
#include <memory>
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Tlv
//***************************************************************************

class File_Tlv : public File__Analyze
{
public :
    //Constructor/Destructor
    File_Tlv();

private :
    //Streams management
    void Streams_Accept() override;
    void Streams_Finish() override;

    //Buffer - Synchro
    bool Synchronize() override;
    bool Synched_Test() override;

    //Buffer - Global
    void Read_Buffer_Unsynched() override;

    //Buffer - Per element
    void Header_Parse() override;
    void Data_Parse() override;

    //Elements
    void IPv4_packet();
    void IPv6_packet();
    void Header_compressed_IP_packet();
    void Transmission_control_signal_packet();
    void Null_packet();
    void TLV_NIT();
    void AMT(bool IsCurrent);
    void Descriptors(int16u Length);

    //An IP address, IPv4 in the last 4 bytes
    struct ip_address
    {
        int8u               Value[16];
        bool                IsIPv6;

        ip_address();
        bool                Matches(const ip_address& Prefix, int8u Prefix_Length) const;
        bool                operator<(const ip_address& Other) const;
    };

    //A flow of UDP datagrams, known by its header compression context or by its destination
    struct flow
    {
        std::unique_ptr<File__Analyze> Parser;
        ip_address          Destination;
        int16u              Destination_Port=0;
        bool                Destination_IsKnown=false;
        int8u               SN=(int8u)-1; //Sequence number of the header compression, (int8u)-1 if not known
    };
    typedef std::map<int16u, flow> compressed_flows; //Key is the context identifier
    typedef std::map<std::pair<ip_address, int16u>, flow> uncompressed_flows; //Key is the destination address and port
    compressed_flows        Compressed_Flows;
    uncompressed_flows      Uncompressed_Flows;
    std::vector<flow*>      Parsers; //Flows having a parser

    //Address map table: the destination addresses of the services
    struct amt_entry
    {
        ip_address          Destination;
        int8u               Destination_Mask;
    };
    std::vector<amt_entry>  Amt;
    bool                    Amt_IsKnown=false;

    //Helpers
    void IPv4_header_wo_length(ip_address& Destination);
    void IPv6_header_wo_length(ip_address& Destination, int8u& next_header);
    enum udp_header
    {
        Udp_Header,
        Udp_Header_wo_length,
        Udp_NoHeader,
    };
    void UDP(flow& Flow, udp_header Header);
    void NTP();
    bool Flow_IsService(const flow& Flow) const;
    flow* Uncompressed_Flow(const ip_address& Destination, int16u Destination_Port);
    void Flow_Parser_Delete(flow& Flow);
    void Parsers_Unsynch();
    template<typename functor> void Parsers_ForEach(functor Functor)
    {
        for (size_t Pos=0; Pos<Parsers.size(); Pos++)
            Functor(*Parsers[Pos]);
    }

    //Clock (NTP), in seconds since 1970, -1 if not known
    int64s                  Ntp_First=-1;
    int64s                  Ntp_Last=-1;

    //Parsing strategy
    bool                    Tail_IsParsing=false;
    Ztring                  Network_Name;
};

} //NameSpace

#endif
