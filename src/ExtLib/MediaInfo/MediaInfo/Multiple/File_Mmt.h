/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about MMT (MPEG Media Transport) protocol packets
// ISO/IEC 23008-1, ARIB STD-B60
//
// One MMTP packet per buffer, from the transport layer (e.g. TLV)
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_MmtH
#define MediaInfo_File_MmtH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include "MediaInfo/Multiple/File_Mmt_Signaling.h"
#include <map>
#include <memory>
#include <set>
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Mmt
//***************************************************************************

class File_Mmt : public File__Analyze
{
public :
    //In
    bool   Seek_IsPossible=false;           //The caller honors Seek_Request
    void   ReferenceClock(int64s Utc);      //Clock from outside of the MMTP flow (e.g. NTP), in seconds since 1970

    //Out
    int64u Seek_Request=(int64u)-1;         //File offset from which the caller should continue, the content before it is not the main content

    //Constructor/Destructor
    File_Mmt();

private :
    //Streams management
    void Streams_Accept() override;
    void Streams_Fill() override;
    void Streams_Finish() override;
    void Streams_Fill_Service();

    //Buffer - Global
    void Read_Buffer_Init() override;
    void Read_Buffer_Unsynched() override;

    //Buffer - Per element
    void Header_Parse() override;
    void Data_Parse() override;

    //Elements
    void MPU();
    void Signalling();

    //Fragments of a data unit or of a signalling message, per packet_id
    struct fragments
    {
        enum state
        {
            State_Init,
            State_Complete,
            State_InFragment,
            State_Skip,                     //Up to the next first or complete fragment
        };
        state  State=State_Init;
        int32u Sequence_Last=0;
        std::vector<int8u> Data;
    };
    std::map<int16u, fragments> Mpu_Fragments;
    std::map<int16u, fragments> Signalling_Fragments;
    size_t Fragments_Size=0;                //Of all fragments in memory
    bool Fragments_Sequence(fragments& Fragments);
    void Fragments_Clear(fragments& Fragments);
    bool Fragments_Append(fragments& Fragments, const int8u* Data, size_t Size);

    //Signalling
    bool Message_IsUseful(const int8u* Data, size_t Size);
    void Message_Parse(const int8u* Data, size_t Size);
    void Message_Apply(const mmt_message& Message);
    void Message_Apply_MPT(const mmt_message& Message);
    void Message_Apply_MH_EIT(const mmt_message& Message);

    //Elementary streams
    enum framing
    {
        Framing_Nal,                        //Size then NAL unit, sent with a start code
        Framing_Latm,                       //LATM, sent in LOAS
    };
    struct media
    {
        std::unique_ptr<File__Analyze> Parser;
        stream_t StreamKind=Stream_Max;
        size_t   StreamPos=(size_t)-1;      //(size_t)-1 if no stream is related
        framing  Framing=Framing_Nal;
        bool     IsDone=false;              //Enough content for the description of the stream
        bool     IsUnreadable=false;        //Scrambled without usable content
        int64u   Bytes=0;                   //Sent to the parser
        int64u   Bytes_Valid=0;             //With a checked framing
        int64u   Bytes_Scrambled=0;         //In packets with the scrambling flag
        int32u   Nal_Size=0;                //Of the NAL unit being received in fragments
        int32u   Nal_Remaining=0;
        bool     Nal_IsParsing=false;
    };
    std::map<int16u, media> Medias;
    bool Media_Create(int32u asset_type, media& Media);
    bool Media_DataUnit(media& Media, const int8u* Data, size_t Size);
    bool Media_NalFragment(media& Media, const int8u* Data, size_t Size, int8u fragmentation_indicator);
    void Media_Send(media& Media, const std::vector<int8u>& Frame);
    bool Media_IsEncrypted(int16u PacketId) const;
    bool Medias_HaveNal() const;
    bool Medias_AreReadable() const;
    bool   Medias_AreDone=false;
    bool   Medias_ParseAll=false;           //The elementary streams are parsed up to the end of the content
    int64u Medias_Bytes=0;

    //Clock
    void Clock(int64s Utc);
    bool IsSettled() const;

    //Temp - Packet
    int32u packet_sequence_number=0;
    int16u packet_id=0;
    int8u  payload_type=0;

    //Temp - Package
    std::vector<mmt_asset> Assets;
    std::set<int16u> Scrambled;             //packet_id of the packets with the scrambling flag
    bool   Ecm_IsPresent=false;
    bool   Mpt_IsParsed=false;
    int    Mpt_Assets_Count=-1;             //Count of assets with a known type in the kept version of the table
    int    Mpt_Version=-1;
    int8u  Transfer=0;                      //video_transfer_characteristics, 0 if not known

    //Temp - Present event
    struct event
    {
        int16u EventId=0;
        int16u StartDate=0;
        int32u StartTime=0;
        int32u Duration=0;
        Ztring Name;
        Ztring Text;
        Ztring Language;
    };
    event  Event;
    event  Event_Ended;                     //Last event found already ended, used if there is no other event
    bool   Event_IsPresent=false;
    bool   Event_Ended_IsPresent=false;
    int64s Event_Start=-1;                  //In seconds since 1970 (UTC), -1 if not known
    int    Event_Seeks=0;
    int16u Eit_ServiceId=0;
    bool   Eit_ServiceId_IsKnown=false;

    //Temp - Service
    bool   Sdt_IsParsed=false;
    Ztring ServiceName;
    Ztring ServiceProvider;
    Ztring ServiceType;
    int32s TlvStreamId=-1;                  //-1 if not known

    //Temp - Clock, in seconds since 1970 (UTC), -1 if not known
    bool   Tot_IsPresent=false;             //MH-TOT has priority over the reference clock
    int64s Now=-1;
    int64s Now_First=-1;
    int64s Now_Last=-1;

    //Temp - Presentation time stamps of the video, in microseconds, -1 if not known
    int64s Pts_First=-1;
    int64s Pts_Last=-1;

    //Temp - Parsing
    int64u Packets_Count=0;
    int64u Packets_Count_Core=(int64u)-1;   //When the package, the present event and the elementary streams were known, (int64u)-1 if not yet
    int64s Now_Medias=-1;                   //Clock when the package and the elementary streams were known, -1 if not yet
};

} //NameSpace

#endif
