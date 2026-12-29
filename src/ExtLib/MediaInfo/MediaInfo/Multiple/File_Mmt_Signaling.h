/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about MMT signalling messages and their tables
// ISO/IEC 23008-1, ARIB STD-B60
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_Mmt_SignalingH
#define MediaInfo_File_Mmt_SignalingH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
const int64s Mmt_JST_Offset_Seconds=9*3600;

//---------------------------------------------------------------------------
inline int Mmt_Bcd2(int8u Value)
{
    return (Value>>4)*10+(Value&0x0F);
}

//---------------------------------------------------------------------------
// MJD and BCD time to seconds since 1970, in the time zone of the table, -1 if not valid
inline int64s Mmt_DateTime_To_Seconds(int16u Date, int32u Time)
{
    if (!Date || Date==0xFFFF)
        return -1;
    return ((int64s)Date-40587)*86400+Mmt_Bcd2((int8u)(Time>>16))*3600+Mmt_Bcd2((int8u)(Time>>8))*60+Mmt_Bcd2((int8u)Time);
}

//---------------------------------------------------------------------------
// asset_type
namespace mmt_asset_type
{
    const int32u hev1=0x68657631;
    const int32u hvc1=0x68766331;
    const int32u mp4a=0x6D703461;
    const int32u stpp=0x73747070;
}

//***************************************************************************
// An asset of the MMT package table
//***************************************************************************

struct mmt_asset
{
    int32u Type=0;
    int16u PacketId=0;                  //From the location of type 0 (same MMTP flow), 0 if none

    //MH-Data_Component_Descriptor
    bool   Superimpose=false;

    //MH-Audio_Component_Descriptor and MH-Data_Component_Descriptor
    Ztring Language;

    //MH-Audio_Component_Descriptor
    Ztring Title;
    bool   MainComponent=false;
    int8u  Handicapped=0;
    int8u  AudioMode=0;
    int8u  SamplingRate=0;

    //Video_Component_Descriptor
    int8u  VideoResolution=0;
    int8u  VideoAspectRatio=0;
    int8u  VideoScan=(int8u)-1;         //0 for interlaced, 1 for progressive, (int8u)-1 if not known
    int8u  VideoFrameRate=0;

    //Asset_Group_Descriptor
    int    GroupId=-1;                  //-1 if not known
    int8u  SelectionLevel=0;
};

//***************************************************************************
// Content of a signalling message
//***************************************************************************

struct mmt_message
{
    //In
    int16u Sdt_ServiceId=0;             //The service to select in MH-SDT, from MH-EIT
    bool   Sdt_ServiceId_IsKnown=false;

    //Any table
    bool   Table_IsParsed=false;        //A table with a valid content was parsed

    //MMT package table
    bool   Mpt_IsParsed=false;
    int8u  Mpt_Version=0;
    std::vector<mmt_asset> Assets;
    int8u  Transfer=0;                  //video_transfer_characteristics of the last Video_Component_Descriptor, 0 if none
    int64s Pts_Min=-1;                  //Presentation time stamps of the video MPUs, in microseconds, -1 if none
    int64s Pts_Max=-1;

    //ECM
    bool   Ecm_IsPresent=false;

    //MH-EIT, present event
    bool   Eit_ServiceId_IsKnown=false;
    int16u Eit_ServiceId=0;
    bool   Eit_IsParsed=false;
    int16u Eit_EventId=0;
    int16u Eit_StartDate=0;
    int32u Eit_StartTime=0;
    int32u Eit_Duration=0;
    Ztring Eit_Name;
    Ztring Eit_Text;
    Ztring Eit_Language;

    //MH-SDT
    bool   Sdt_IsParsed=false;
    Ztring ServiceName;
    Ztring ServiceProvider;
    Ztring ServiceType;

    //MH-SDT and MH-EIT
    int32s TlvStreamId=-1;              //-1 if not known

    //MH-TOT
    int64s Tot=-1;                      //In seconds since 1970 (UTC), -1 if not known
};

//***************************************************************************
// Class File_Mmt_Signaling
//***************************************************************************

class File_Mmt_Signaling : public File__Analyze
{
public :
    //In/Out
    mmt_message* Message=nullptr;

    //Constructor/Destructor
    File_Mmt_Signaling();

private :
    //Buffer - Global
    void FileHeader_Parse() override;

    //Buffer - Per element
    void Header_Parse() override;
    void Data_Parse() override;

    //Messages
    void PA_message();
    void M2_section_message();

    //Tables
    void Table(int8u table_id, int8u version);
    void Section();
    void MPT(int8u version);
    void MH_EIT(int16u service_id, int8u section_number, bool current_next_indicator);
    void MH_SDT(int16u tlv_stream_id);
    void MH_TOT();
    void Descriptors(int64u Size, mmt_asset* Asset=nullptr);

    //Temp
    int32u length=0;
};

} //NameSpace

#endif
