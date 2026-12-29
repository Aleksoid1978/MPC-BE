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
#include "MediaInfo/Multiple/File_Mmt.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "ThirdParty/TimeCode/TimeCode.h"
#if defined(MEDIAINFO_HEVC_YES)
    #include "MediaInfo/Video/File_Hevc.h"
#endif
#if defined(MEDIAINFO_AAC_YES)
    #include "MediaInfo/Audio/File_Aac.h"
#endif
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern const char* Mpegv_colour_primaries(int8u colour_primaries);
extern const char* Mpegv_transfer_characteristics(int8u transfer_characteristics);
extern const char* Mpegv_matrix_coefficients(int8u matrix_coefficients);
extern int8u Aac_Channels_Get(int8u ChannelLayout);
extern std::string Aac_ChannelConfiguration_GetString(int8u ChannelLayout);
extern std::string Aac_ChannelConfiguration2_GetString(int8u ChannelLayout);
extern std::string Aac_ChannelLayout_GetString(int8u ChannelLayout, bool IsMpegh3da, bool IsTip);

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
namespace payload_type
{
    const int8u MPU                                 =0x00;
    const int8u Generic_object                      =0x01;
    const int8u Signalling_message                  =0x02;
    const int8u Repair_symbol                       =0x03;
}

//---------------------------------------------------------------------------
namespace fragment_type
{
    const int8u MFU                                 =2;
}

//---------------------------------------------------------------------------
// Packets parsed without the description of the content being complete, the content already found is kept
static const int64u Mmt_Packets_Max=200000;

// Packets parsed after the package, the present event and the elementary streams are known, in order to catch MH-SDT, less frequent
static const int64u Mmt_Packets_Sdt_Max=20000;

// Packets parsed after the package, the present event and the elementary streams are known, when the present event is not stable yet
static const int64u Mmt_Packets_Settle_Max=5000;

// Bytes sent to the parsers of the elementary streams, sized for 8K content (the first parameter sets may be far from the first random access point)
static const int64u Mmt_Medias_Bytes_Max=64*1024*1024;

// Bytes of a scrambled elementary stream without usable content before the parsing of the elementary stream is stopped, sized for the NAL units of 8K content
static const int64u Mmt_Scrambled_Bytes_Max=4*1024*1024;

// Bytes of an elementary stream for considering the content as not encrypted
static const int64u Mmt_Readable_Bytes_Min=4096;

// Fragments in memory, bigger content is considered as malformed and is dropped
static const size_t Mmt_Fragments_Size_Max=16*1024*1024; //Per packet_id
static const size_t Mmt_Fragments_Size_Total_Max=64*1024*1024;

// Jump to the next event when the present event at the beginning of the content is the end of the previous program
static const int64u Mmt_Event_Seek_Bytes=8*1024*1024;
static const int    Mmt_Event_Seeks_Max=8;

// A present event with less than this duration left is considered as the end of the previous program (times of events have a granularity of 1 minute)
static const int64s Mmt_Event_Guard_Seconds=60;

// The signalling is not stable around the start of an event, it is read up to this duration after the start, the last one is kept
// Also the duration without present event before the content is considered as without event
static const int64s Mmt_Event_Window_Seconds=75;

// The first clock this duration before the start of the present event is not about the start of this event
static const int64s Mmt_Event_Misalign_Seconds=60;

// message_id, version, length
static const size_t Mmt_Message_Header_Size_Min=5;

//---------------------------------------------------------------------------
static const char* Mmt_payload_type(int8u payload_type)
{
    switch (payload_type)
    {
        case payload_type::MPU                  : return "MPU";
        case payload_type::Generic_object       : return "Generic object";
        case payload_type::Signalling_message   : return "Signalling message";
        case payload_type::Repair_symbol        : return "Repair symbol";
        default                                 : return "";
    }
}

//---------------------------------------------------------------------------
#if MEDIAINFO_TRACE
static const char* Mmt_fragmentation_indicator(int8u fragmentation_indicator)
{
    switch (fragmentation_indicator)
    {
        case 0 : return "Complete";
        case 1 : return "First fragment";
        case 2 : return "Middle fragment";
        case 3 : return "Last fragment";
        default: return "";
    }
}

//---------------------------------------------------------------------------
static const char* Mmt_fragment_type(int8u fragment_type)
{
    switch (fragment_type)
    {
        case 0 : return "MPU metadata";
        case 1 : return "Movie fragment metadata";
        case 2 : return "MFU";
        default: return "";
    }
}

//---------------------------------------------------------------------------
static Ztring Mmt_asset_type(int32u asset_type)
{
    Ztring Value=Ztring().From_CC4(asset_type);
    switch (asset_type)
    {
        case mmt_asset_type::hev1 :
        case mmt_asset_type::hvc1 : Value+=__T(" (HEVC)"); break;
        case mmt_asset_type::mp4a : Value+=__T(" (AAC)"); break;
        case mmt_asset_type::stpp : Value+=__T(" (TTML)"); break;
        default                   : ;
    }
    return Value;
}
#endif //MEDIAINFO_TRACE

//---------------------------------------------------------------------------
// The present event with this start is stable
static bool Mmt_Event_Window_IsPassed(int64s Event_Start, int64s Now_First, int64s Now)
{
    if (Event_Start<0 || Now_First<0 || Now<0)
        return false;
    int64s Since_Start=Now_First-Event_Start;
    if (Since_Start<-Mmt_Event_Misalign_Seconds || Since_Start>Mmt_Event_Window_Seconds)
        return true;
    return Now-Event_Start>=Mmt_Event_Window_Seconds;
}

//---------------------------------------------------------------------------
static int32u Mmt_Bcd_To_Seconds(int32u Time)
{
    return Mmt_Bcd2((int8u)(Time>>16))*3600+Mmt_Bcd2((int8u)(Time>>8))*60+Mmt_Bcd2((int8u)Time);
}

//---------------------------------------------------------------------------
// Video_Component_Descriptor
static int32u Mmt_video_resolution_Height(int8u video_resolution)
{
    switch (video_resolution)
    {
        case 1 : return 180;
        case 2 : return 240;
        case 3 : return 480;
        case 4 : return 720;
        case 5 : return 1080;
        case 6 : return 2160;
        case 7 : return 4320;
        default: return 0;
    }
}

//---------------------------------------------------------------------------
static float64 Mmt_video_frame_rate(int8u video_frame_rate)
{
    switch (video_frame_rate)
    {
        case  1 : return 15;
        case  2 : return 24000.0/1001;
        case  3 : return 24;
        case  4 : return 25;
        case  5 : return 30000.0/1001;
        case  6 : return 30;
        case  7 : return 50;
        case  8 : return 60000.0/1001;
        case  9 : return 60;
        case 10 : return 100;
        case 11 : return 120000.0/1001;
        case 12 : return 120;
        default : return 0;
    }
}

//---------------------------------------------------------------------------
// video_transfer_characteristics to transfer_characteristics of ISO/IEC 23091-2, 0 if not known
static int8u Mmt_video_transfer_characteristics(int8u video_transfer_characteristics)
{
    switch (video_transfer_characteristics)
    {
        case 1 : return 1;
        case 2 : return 11;
        case 3 : return 14;
        case 4 : return 16;
        case 5 : return 18;
        default: return 0;
    }
}

//---------------------------------------------------------------------------
// MH-Audio_Component_Descriptor
static int32u Mmt_sampling_rate(int8u sampling_rate)
{
    switch (sampling_rate)
    {
        case 1 : return 16000;
        case 2 : return 22050;
        case 3 : return 24000;
        case 5 : return 32000;
        case 6 : return 44100;
        case 7 : return 48000;
        default: return 0;
    }
}

//---------------------------------------------------------------------------
// Audio mode to MPEG-4 channelConfiguration, 0 if there is no equivalence
static int8u Mmt_audio_mode_ChannelConfiguration(int8u audio_mode)
{
    switch (audio_mode)
    {
        case 0x01 : return 1;
        case 0x02 : return 8;
        case 0x03 : return 2;
        case 0x05 : return 3;
        case 0x07 : return 4;
        case 0x08 : return 5;
        case 0x09 : return 6;
        case 0x0C : return 7;
        case 0x11 : return 13;
        default   : return 0;
    }
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Mmt::File_Mmt()
{
    //Configuration
    ParserName="MMT";
    FrameIsAlwaysComplete=true;
    Trusted_Multiplier=8;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt::Streams_Accept()
{
    Fill(Stream_General, 0, General_Format, "MMT");
}

//---------------------------------------------------------------------------
void File_Mmt::Streams_Fill()
{
    //An event already ended is better than no event
    if (!Event_IsPresent && Event_Ended_IsPresent)
    {
        Event=Event_Ended;
        Event_IsPresent=true;
    }

    //Assets
    //The main stream and its backup (more robust, for rain fade) are in the same group, the selection level 0 is the default one
    for (const mmt_asset& Asset : Assets)
    {
        stream_t StreamKind;
        switch (Asset.Type)
        {
            case mmt_asset_type::hev1 :
            case mmt_asset_type::hvc1 :
                Stream_Prepare(Stream_Video);
                Fill(Stream_Video, StreamPos_Last, Video_Format, "HEVC");
                Fill(Stream_Video, StreamPos_Last, Video_CodecID, Ztring().From_CC4(Asset.Type));
                if (Asset.GroupId>=0 && !Asset.SelectionLevel)
                    Fill(Stream_Video, StreamPos_Last, Video_Default, "Yes");
                break;
            case mmt_asset_type::mp4a :
                Stream_Prepare(Stream_Audio);
                Fill(Stream_Audio, StreamPos_Last, Audio_Format, "AAC");
                Fill(Stream_Audio, StreamPos_Last, Audio_CodecID, "mp4a");
                Fill(Stream_Audio, StreamPos_Last, Audio_Title, Asset.Title);
                if (Asset.MainComponent && !Asset.SelectionLevel)
                    Fill(Stream_Audio, StreamPos_Last, Audio_Default, "Yes");
                if (Asset.Handicapped==1)
                {
                    Fill(Stream_Audio, StreamPos_Last, Audio_ServiceKind, "VI");
                    Fill(Stream_Audio, StreamPos_Last, Audio_ServiceKind_String, "Visually Impaired");
                }
                if (int8u ChannelConfiguration=Mmt_audio_mode_ChannelConfiguration(Asset.AudioMode))
                {
                    //The elementary stream has priority if it has more channels
                    Fill(Stream_Audio, StreamPos_Last, Audio_Channel_s_, Aac_Channels_Get(ChannelConfiguration));
                    Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions, Aac_ChannelConfiguration_GetString(ChannelConfiguration));
                    Fill(Stream_Audio, StreamPos_Last, Audio_ChannelPositions_String2, Aac_ChannelConfiguration2_GetString(ChannelConfiguration));
                    Fill(Stream_Audio, StreamPos_Last, Audio_ChannelLayout, Aac_ChannelLayout_GetString(ChannelConfiguration, false, false));
                }
                if (Media_IsEncrypted(Asset.PacketId))
                {
                    //No detail from the elementary stream
                    if (int32u SamplingRate=Mmt_sampling_rate(Asset.SamplingRate))
                        Fill(Stream_Audio, StreamPos_Last, Audio_SamplingRate, SamplingRate);
                }
                break;
            case mmt_asset_type::stpp :
                Stream_Prepare(Stream_Text);
                Fill(Stream_Text, StreamPos_Last, Text_Format, "TTML");
                Fill(Stream_Text, StreamPos_Last, Text_CodecID, "stpp");
                Fill(Stream_Text, StreamPos_Last, Text_Format_Profile, Asset.Superimpose?"Superimpose":"Subtitle");
                break;
            default :
                continue;
        }
        StreamKind=StreamKind_Last;
        if (Asset.PacketId)
        {
            Fill(StreamKind, StreamPos_Last, General_ID, Asset.PacketId);
            Fill(StreamKind, StreamPos_Last, General_ID_String, Get_Hex_ID(Asset.PacketId), true);
        }
        if (StreamKind!=Stream_Video)
            Fill(StreamKind, StreamPos_Last, "Language", Asset.Language);
        if (StreamKind!=Stream_Text && Asset.GroupId>=0)
            Fill(StreamKind, StreamPos_Last, "AlternateGroup", (int8u)Asset.GroupId);
        if (Media_IsEncrypted(Asset.PacketId))
            Fill(StreamKind, StreamPos_Last, "Encryption", "Encrypted");
        auto Media=Medias.find(Asset.PacketId);
        if (Media!=Medias.end() && Media->second.StreamKind==StreamKind && Media->second.StreamPos==(size_t)-1)
            Media->second.StreamPos=StreamPos_Last;
    }

    //Present event
    //Same presentation as the events of MPEG-TS: the start in UTC then name / text / content / rating / duration / running status
    if (Event_IsPresent)
    {
        Stream_Prepare(Stream_Menu);
        Fill(Stream_Menu, StreamPos_Last, Menu_ID, Event.EventId);
        Fill(Stream_Menu, StreamPos_Last, Menu_ID_String, Get_Hex_ID(Event.EventId), true);
        Fill(Stream_General, 0, General_Title, Event.Name);
        Fill(Stream_Menu, StreamPos_Last, Menu_Language, Event.Language);
        int64s Start=Mmt_DateTime_To_Seconds(Event.StartDate, Event.StartTime);
        if (Start>=0)
        {
            Ztring Time=Ztring().Date_From_Seconds_1970(Start-Mmt_JST_Offset_Seconds);
            Time.FindAndReplace(__T("UTC "), __T(""));
            Time+=__T(" UTC");
            Ztring Value=Event.Name+__T(" / ")+Event.Text+__T(" /  /  / ")+Ztring().From_UTF8(Time_BCD(Event.Duration))+__T(" / ");
            Fill(Stream_Menu, StreamPos_Last, Menu_Chapters_Pos_Begin, Count_Get(Stream_Menu, StreamPos_Last), 10, true);
            Fill(Stream_Menu, StreamPos_Last, Time.To_UTF8().c_str(), Value, true);
            Fill(Stream_Menu, StreamPos_Last, Menu_Chapters_Pos_End, Count_Get(Stream_Menu, StreamPos_Last), 10, true);
        }
    }

    Streams_Fill_Service();
}

//---------------------------------------------------------------------------
void File_Mmt::Streams_Fill_Service()
{
    //May be known only after the streams are filled
    if (TlvStreamId>=0 && Retrieve_IsEmpty(Stream_General, 0, General_ID))
    {
        Fill(Stream_General, 0, General_ID, (int32u)TlvStreamId);
        Fill(Stream_General, 0, General_ID_String, Get_Hex_ID((int32u)TlvStreamId), true);
    }
    if (!Sdt_IsParsed || ServiceName.empty() || !Retrieve_IsEmpty(Stream_General, 0, General_ServiceName))
        return;
    Fill(Stream_General, 0, General_ServiceName, ServiceName);
    Fill(Stream_General, 0, General_ServiceProvider, ServiceProvider);
    Fill(Stream_General, 0, General_ServiceType, ServiceType);
    if (Count_Get(Stream_Menu))
        Fill(Stream_Menu, 0, Menu_ServiceName, ServiceName);
}

//---------------------------------------------------------------------------
void File_Mmt::Streams_Finish()
{
    Streams_Fill_Service();

    //Elementary streams
    for (auto& Item : Medias)
    {
        media& Media=Item.second;
        if (Media.StreamPos==(size_t)-1)
            continue;
        const mmt_asset* Asset=nullptr;
        for (const mmt_asset& Asset_Item : Assets)
            if (Asset_Item.PacketId==Item.first)
            {
                Asset=&Asset_Item;
                break;
            }
        if (!Media.IsUnreadable && !Media_IsEncrypted(Item.first))
        {
            Open_Buffer_Finalize(Media.Parser.get());
            Merge(*Media.Parser, Media.StreamKind, 0, Media.StreamPos, false); //The content from the signalling is kept
        }
        if (Media.Framing==Framing_Latm && Retrieve_IsEmpty(Stream_Audio, Media.StreamPos, Audio_MuxingMode))
            Fill(Stream_Audio, Media.StreamPos, Audio_MuxingMode, "LATM");
        if (!Asset)
            continue;

        if (Media.StreamKind==Stream_Audio)
        {
            //The channels from the signalling are kept if the elementary stream has less channels (e.g. during a transition)
            int8u ChannelConfiguration=Mmt_audio_mode_ChannelConfiguration(Asset->AudioMode);
            if (ChannelConfiguration && Retrieve_Value(Stream_Audio, Media.StreamPos, Audio_Channel_s_).To_int64u()<Aac_Channels_Get(ChannelConfiguration))
            {
                Fill(Stream_Audio, Media.StreamPos, Audio_Channel_s_, Aac_Channels_Get(ChannelConfiguration), 10, true);
                Fill(Stream_Audio, Media.StreamPos, Audio_ChannelPositions, Aac_ChannelConfiguration_GetString(ChannelConfiguration), true, true);
                Fill(Stream_Audio, Media.StreamPos, Audio_ChannelPositions_String2, Aac_ChannelConfiguration2_GetString(ChannelConfiguration), true, true);
                Fill(Stream_Audio, Media.StreamPos, Audio_ChannelLayout, Aac_ChannelLayout_GetString(ChannelConfiguration, false, false), true, true);
            }
        }

        if (Media.StreamKind==Stream_Video)
        {
            //The transfer characteristics from the last descriptor have priority over the elementary stream, whose parsed part may be about the beginning of the content only
            if (int8u transfer_characteristics=Mmt_video_transfer_characteristics(Transfer))
            {
                Fill(Stream_Video, Media.StreamPos, Video_transfer_characteristics, Mpegv_transfer_characteristics(transfer_characteristics), Unlimited, true, true);
                if (Transfer>=3)
                {
                    if (Retrieve_IsEmpty(Stream_Video, Media.StreamPos, Video_colour_primaries))
                        Fill(Stream_Video, Media.StreamPos, Video_colour_primaries, Mpegv_colour_primaries(9));
                    if (Retrieve_IsEmpty(Stream_Video, Media.StreamPos, Video_matrix_coefficients))
                        Fill(Stream_Video, Media.StreamPos, Video_matrix_coefficients, Mpegv_matrix_coefficients(9));
                }
            }

            //The elementary stream has priority for the other characteristics
            int32u Height=Mmt_video_resolution_Height(Asset->VideoResolution);
            if (Height && Retrieve_IsEmpty(Stream_Video, Media.StreamPos, Video_Height))
            {
                Fill(Stream_Video, Media.StreamPos, Video_Height, Height);
                if (Asset->VideoAspectRatio==1)
                    Fill(Stream_Video, Media.StreamPos, Video_Width, Height*4/3);
                if (Asset->VideoAspectRatio==2 || Asset->VideoAspectRatio==3)
                    Fill(Stream_Video, Media.StreamPos, Video_Width, Height*16/9);
            }
            float64 FrameRate=Mmt_video_frame_rate(Asset->VideoFrameRate);
            if (FrameRate && Retrieve_IsEmpty(Stream_Video, Media.StreamPos, Video_FrameRate))
                Fill(Stream_Video, Media.StreamPos, Video_FrameRate, FrameRate, 3);
            if (Asset->VideoScan!=(int8u)-1 && Retrieve_IsEmpty(Stream_Video, Media.StreamPos, Video_ScanType))
                Fill(Stream_Video, Media.StreamPos, Video_ScanType, Asset->VideoScan?"Progressive":"Interlaced");
        }
    }
    Medias.clear();

    //Clock
    if (Now_First>=0)
        Fill(Stream_General, 0, General_Duration_Start, Ztring().Date_From_Seconds_1970(Now_First));

    //Duration
    //The presentation time stamps are more precise than the clock
    //but the clock is used if it shows a longer duration, the last time stamps are then not known (e.g. parsing stopped before them)
    float64 Duration_Pts=(Pts_First>=0 && Pts_Last>Pts_First)?((float64)(Pts_Last-Pts_First)/1000):-1;
    float64 Duration_Clock=(Now_First>=0 && Now_Last>Now_First)?((float64)(Now_Last-Now_First)*1000):-1;
    float64 Duration=(Duration_Pts>0 && Duration_Clock<=Duration_Pts+2000)?Duration_Pts:Duration_Clock;
    if (Duration>0)
    {
        Fill(Stream_General, 0, General_Duration, Duration, 3);
        for (size_t Pos=0; Pos<Count_Get(Stream_Video); Pos++)
            Fill(Stream_Video, Pos, Video_Duration, Duration, 3);
        for (size_t Pos=0; Pos<Count_Get(Stream_Audio); Pos++)
            Fill(Stream_Audio, Pos, Audio_Duration, Duration, 3);
        if (Now_First>=0)
            Fill(Stream_General, 0, General_Duration_End, Ztring().Date_From_Seconds_1970(Now_First+(int64s)(Duration/1000+0.5))); //Coherent with the start and the duration
    }
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt::Read_Buffer_Init()
{
    Medias_ParseAll=Config->ParseSpeed>=1;
}

//---------------------------------------------------------------------------
void File_Mmt::Read_Buffer_Unsynched()
{
    for (auto& Item : Mpu_Fragments)
    {
        Fragments_Clear(Item.second);
        Item.second.State=fragments::State_Init;
    }
    for (auto& Item : Signalling_Fragments)
    {
        Fragments_Clear(Item.second);
        Item.second.State=fragments::State_Init;
    }
    for (auto& Item : Medias)
        if (Medias_ParseAll || !Item.second.IsDone)
            Item.second.Parser->Open_Buffer_Unsynch();
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt::Header_Parse()
{
    //Parsing
    int8u version;
    bool packet_counter_flag, extension_flag;
    payload_type=(int8u)-1;
    BS_Begin();
    Get_S1 (2, version,                                         "version");
    Get_SB (   packet_counter_flag,                             "packet_counter_flag");
    Skip_S1(2,                                                  "FEC_type");
    Skip_SB(                                                    "reserved");
    Get_SB (   extension_flag,                                  "extension_flag");
    Skip_SB(                                                    "RAP_flag");
    Skip_S1(2,                                                  "reserved");
    Get_S1 (6, payload_type,                                    "payload_type");
    BS_End();
    Get_B2 (packet_id,                                          "packet_id");
    Skip_B4(                                                    "timestamp");
    Get_B4 (packet_sequence_number,                             "packet_sequence_number");
    if (packet_counter_flag)
        Skip_B4(                                                "packet_counter");
    if (extension_flag)
    {
        int16u extension_length;
        Skip_B2(                                                "extension_type");
        Get_B2 (extension_length,                               "extension_length");
        if (extension_length>Element_Size-Element_Offset)
        {
            Trusted_IsNot("extension_length");
            return;
        }
        int64u End=Element_Offset+extension_length;
        while (End-Element_Offset>=4)
        {
            Element_Begin1("header_extension");
            int16u header_extension_type, header_extension_length;
            BS_Begin();
            Skip_SB(                                            "header_extension_end_flag");
            Get_S2 (15, header_extension_type,                  "header_extension_type");
            BS_End();
            Get_B2 (header_extension_length,                    "header_extension_length");
            if (header_extension_length>End-Element_Offset)
            {
                Element_End0();
                break;
            }
            int64u header_extension_End=Element_Offset+header_extension_length;
            if (header_extension_type==0x0001 && header_extension_length)
            {
                int8u MMT_scrambling_control;
                BS_Begin();
                Skip_S1(3,                                      "reserved");
                Get_S1 (2, MMT_scrambling_control,              "MMT_scrambling_control");
                Skip_S1(3,                                      "flags");
                BS_End();
                if (MMT_scrambling_control>=2)
                    Scrambled.insert(packet_id);
            }
            if (Element_Offset<header_extension_End)
                Skip_XX(header_extension_End-Element_Offset,    "Data");
            Element_End0();
        }
        if (Element_Offset<End)
            Skip_XX(End-Element_Offset,                         "Data");
    }
    if (version)
    {
        Trusted_IsNot("version");
        return;
    }

    //Filling
    const char* Name=Mmt_payload_type(payload_type);
    Header_Fill_Code(payload_type, Name[0]?Ztring().From_UTF8(Name):Ztring().From_Number(payload_type, 16));
    Header_Fill_Size(Buffer_Size-Buffer_Offset);
}

//---------------------------------------------------------------------------
void File_Mmt::Data_Parse()
{
    Packets_Count++;

    //Parsing
    switch (payload_type)
    {
        case payload_type::MPU                  : MPU(); break;
        case payload_type::Signalling_message   : Signalling(); break;
        default                                 : ;
    }
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Data");

    //Is the description of the content complete?
    if (!Status[IsAccepted] || Status[IsFilled])
        return;
    if (Mpt_IsParsed && !Medias_AreDone)
    {
        Medias_AreDone=true;
        if (Medias_Bytes<Mmt_Medias_Bytes_Max)
            for (const auto& Item : Medias)
                if (!Item.second.IsDone)
                {
                    Medias_AreDone=false;
                    break;
                }
    }
    if (Mpt_IsParsed && Medias_AreDone && Now>=0 && Now_Medias<0)
        Now_Medias=Now;
    bool IsCore=Mpt_IsParsed && Event_IsPresent && Medias_AreDone;
    if (IsCore && Packets_Count_Core==(int64u)-1)
        Packets_Count_Core=Packets_Count;
    int64u Packets_Count_AfterCore=Packets_Count_Core==(int64u)-1?0:(Packets_Count-Packets_Count_Core);
    if (IsCore
     && (IsSettled() || Packets_Count_AfterCore>=Mmt_Packets_Settle_Max)
     && (Sdt_IsParsed || Packets_Count_AfterCore>=Mmt_Packets_Sdt_Max))
        Fill();
    else if (Mpt_IsParsed && Medias_AreDone && !Event_IsPresent && Now_Medias>=0 && Now>=0 && Now-Now_Medias>=Mmt_Event_Window_Seconds)
        Fill(); //No present event
    else if (Packets_Count>=Mmt_Packets_Max)
        Fill();
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt::MPU()
{
    //Only the first bytes of the elementary streams are parsed, except if all the content is requested
    auto Media_Item=Medias.find(packet_id);
    if (Media_Item==Medias.end())
        return;
    media& Media=Media_Item->second;
    if (Media.IsUnreadable || (!Medias_ParseAll && (Status[IsFilled] || Medias_AreDone || Media.IsDone)))
        return;
    bool IsScrambled=Scrambled.count(packet_id)!=0;
    if (IsScrambled)
        Media.Bytes_Scrambled+=Element_Size-Element_Offset;

    //Parsing
    int16u payload_length;
    int8u fragment_type, fragmentation_indicator;
    bool timed_flag, aggregation_flag;
    Get_B2 (payload_length,                                     "payload_length");
    if (payload_length>Element_Size-Element_Offset)
    {
        Trusted_IsNot("payload_length");
        return;
    }
    int64u Element_Size_Save=Element_Size;
    Element_Size=Element_Offset+payload_length;
    BS_Begin();
    Get_S1 (4, fragment_type,                                   "fragment_type"); Param_Info1(Mmt_fragment_type(fragment_type));
    Get_SB (   timed_flag,                                      "timed_flag");
    Get_S1 (2, fragmentation_indicator,                         "fragmentation_indicator"); Param_Info1(Mmt_fragmentation_indicator(fragmentation_indicator));
    Get_SB (   aggregation_flag,                                "aggregation_flag");
    BS_End();
    Skip_B1(                                                    "fragment_counter");
    Skip_B4(                                                    "MPU_sequence_number");
    #if MEDIAINFO_TRACE
        for (const mmt_asset& Asset : Assets)
            if (Asset.PacketId==packet_id)
            {
                Element_Info1(Mmt_asset_type(Asset.Type));
                break;
            }
    #endif //MEDIAINFO_TRACE

    fragments& Fragments=Mpu_Fragments[packet_id];
    if (!Fragments_Sequence(Fragments))
    {
        //The NAL unit being received is not complete
        Media.Nal_IsParsing=false;
        Media.Parser->Open_Buffer_Unsynch();
    }
    const int64u Header_Size=timed_flag?(4+4+4+1+1):4;
    auto Header=[&]()
    {
        if (timed_flag)
        {
            Skip_B4(                                            "movie_fragment_sequence_number");
            Skip_B4(                                            "sample_number");
            Skip_B4(                                            "offset");
            Skip_B1(                                            "priority");
            Skip_B1(                                            "dependency_counter");
        }
        else
            Skip_B4(                                            "item_id");
    };
    if (fragment_type!=fragment_type::MFU || (aggregation_flag && fragmentation_indicator))
    {
        //Not parsed
        Fragments_Clear(Fragments);
        Fragments.State=fragments::State_Skip;
    }
    else if (aggregation_flag)
    {
        //Complete data units
        Fragments_Clear(Fragments);
        Fragments.State=fragments::State_Complete;
        while (Element_Size-Element_Offset>=2)
        {
            Element_Begin1("data_unit");
            int16u data_unit_length;
            Get_B2 (data_unit_length,                           "data_unit_length");
            if (data_unit_length>Element_Size-Element_Offset || data_unit_length<Header_Size)
            {
                Element_End0();
                break;
            }
            int64u End=Element_Offset+data_unit_length;
            Header();
            size_t Size=(size_t)(End-Element_Offset);
            if (Media_DataUnit(Media, Buffer+Buffer_Offset+(size_t)Element_Offset, Size))
                Element_Offset+=Size;
            else
                Skip_XX(Size,                                   "Data");
            Element_End0();
        }
    }
    else if (Element_Size-Element_Offset>=Header_Size)
    {
        Header();
        const int8u* Data=Buffer+Buffer_Offset+(size_t)Element_Offset;
        size_t Size=(size_t)(Element_Size-Element_Offset);
        bool IsParsed=false;
        switch (fragmentation_indicator)
        {
            case 0 : //Complete
                Fragments_Clear(Fragments);
                Fragments.State=fragments::State_Complete;
                IsParsed=Media_DataUnit(Media, Data, Size);
                break;
            case 1 : //First fragment
                Fragments_Clear(Fragments);
                Fragments.State=fragments::State_InFragment;
                if (Media.Framing==Framing_Nal)
                    IsParsed=Media_NalFragment(Media, Data, Size, fragmentation_indicator); //Parsed as it comes, for having the real file offsets
                else
                    Fragments_Append(Fragments, Data, Size);
                break;
            case 2 : //Middle fragment
                if (Fragments.State!=fragments::State_InFragment)
                    break;
                if (Media.Framing==Framing_Nal)
                    IsParsed=Media_NalFragment(Media, Data, Size, fragmentation_indicator);
                else
                    Fragments_Append(Fragments, Data, Size);
                break;
            case 3 : //Last fragment
                if (Fragments.State==fragments::State_InFragment)
                {
                    if (Media.Framing==Framing_Nal)
                        IsParsed=Media_NalFragment(Media, Data, Size, fragmentation_indicator);
                    else if (Fragments_Append(Fragments, Data, Size))
                        Media_DataUnit(Media, Fragments.Data.data(), Fragments.Data.size());
                }
                Fragments_Clear(Fragments);
                Fragments.State=fragments::State_Complete;
                break;
            default: ;
        }
        if (IsParsed)
            Element_Offset+=Size;
    }
    if (Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Data");
    Element_Size=Element_Size_Save;

    //The scrambling flag does not prevent the parsing, as it may still be set in descrambled content
    //but the parsing is stopped if nothing is usable
    if (IsScrambled && !Medias_AreReadable())
    {
        bool IsUnreadable;
        if (Media.Framing==Framing_Nal)
            IsUnreadable=Media.Bytes_Scrambled>=Mmt_Scrambled_Bytes_Max;
        else
        {
            //Same as the streams with a framing which can be checked
            IsUnreadable=false;
            for (const auto& Item : Medias)
                if (Item.second.Framing==Framing_Nal)
                {
                    IsUnreadable=Item.second.IsUnreadable;
                    if (!IsUnreadable)
                        break;
                }
        }
        if (IsUnreadable)
        {
            Media.IsDone=true;
            Media.IsUnreadable=true;
        }
    }
}

//---------------------------------------------------------------------------
void File_Mmt::Signalling()
{
    //Parsing
    int8u fragmentation_indicator;
    bool length_extension_flag, aggregation_flag;
    BS_Begin();
    Get_S1 (2, fragmentation_indicator,                         "fragmentation_indicator"); Param_Info1(Mmt_fragmentation_indicator(fragmentation_indicator));
    Skip_S1(4,                                                  "reserved");
    Get_SB (   length_extension_flag,                           "length_extension_flag");
    Get_SB (   aggregation_flag,                                "aggregation_flag");
    BS_End();
    Skip_B1(                                                    "fragment_counter");
    if (Element_Offset>=Element_Size)
        return;

    fragments& Fragments=Signalling_Fragments[packet_id];
    Fragments_Sequence(Fragments);
    if (aggregation_flag)
    {
        //Complete messages
        if (fragmentation_indicator)
        {
            Fragments_Clear(Fragments);
            Fragments.State=fragments::State_Skip;
            return;
        }
        Fragments_Clear(Fragments);
        Fragments.State=fragments::State_Complete;
        while (Element_Offset<Element_Size)
        {
            int32u message_length;
            if (length_extension_flag)
                Get_B4 (message_length,                         "message_length");
            else
            {
                int16u message_length16;
                Get_B2 (message_length16,                       "message_length");
                message_length=message_length16;
            }
            if (message_length>Element_Size-Element_Offset)
            {
                Trusted_IsNot("message_length");
                return;
            }
            Message_Parse(nullptr, message_length);
        }
        return;
    }

    const int8u* Data=Buffer+Buffer_Offset+(size_t)Element_Offset;
    size_t Size=(size_t)(Element_Size-Element_Offset);
    switch (fragmentation_indicator)
    {
        case 0 : //Complete
            Fragments_Clear(Fragments);
            Fragments.State=fragments::State_Complete;
            Message_Parse(nullptr, Size);
            break;
        case 1 : //First fragment
            Fragments_Clear(Fragments);
            Fragments.State=fragments::State_InFragment;
            Fragments_Append(Fragments, Data, Size);
            break;
        case 2 : //Middle fragment
            if (Fragments.State==fragments::State_InFragment)
                Fragments_Append(Fragments, Data, Size);
            break;
        case 3 : //Last fragment
            if (Fragments.State==fragments::State_InFragment && Fragments_Append(Fragments, Data, Size))
            {
                Skip_XX(Size,                                   "Data");
                Message_Parse(Fragments.Data.data(), Fragments.Data.size());
            }
            Fragments_Clear(Fragments);
            Fragments.State=fragments::State_Complete;
            break;
        default: ;
    }
}

//***************************************************************************
// Fragments
//***************************************************************************

//---------------------------------------------------------------------------
// Returns false if a packet is missing
bool File_Mmt::Fragments_Sequence(fragments& Fragments)
{
    //Fragments before a missing packet are dropped
    bool IsContinuous=true;
    if (Fragments.State==fragments::State_Init)
        Fragments.State=fragments::State_Skip;
    else if (packet_sequence_number!=Fragments.Sequence_Last+1)
    {
        Fragments_Clear(Fragments);
        Fragments.State=fragments::State_Skip;
        IsContinuous=false;
    }
    Fragments.Sequence_Last=packet_sequence_number;
    return IsContinuous;
}

//---------------------------------------------------------------------------
void File_Mmt::Fragments_Clear(fragments& Fragments)
{
    Fragments_Size-=Fragments.Data.size();
    Fragments.Data.clear();
}

//---------------------------------------------------------------------------
bool File_Mmt::Fragments_Append(fragments& Fragments, const int8u* Data, size_t Size)
{
    if (Fragments.Data.size()+Size>Mmt_Fragments_Size_Max || Fragments_Size+Size>Mmt_Fragments_Size_Total_Max)
    {
        Fragments_Clear(Fragments);
        Fragments.State=fragments::State_Skip;
        return false;
    }
    Fragments.Data.insert(Fragments.Data.end(), Data, Data+Size);
    Fragments_Size+=Size;
    return true;
}

//***************************************************************************
// Signalling
//***************************************************************************

//---------------------------------------------------------------------------
// Most messages have no content of interest, their parsing is avoided
bool File_Mmt::Message_IsUseful(const int8u* Data, size_t Size)
{
    #if MEDIAINFO_TRACE
        if (Trace_Activated)
            return true;
    #endif //MEDIAINFO_TRACE
    if (!Status[IsAccepted])
        return true;
    if (Size<2+1+2+1)
        return false;
    switch (BigEndian2int16u(Data))
    {
        case 0x0000 : //PA message, for MPT
            return true;
        case 0x8000 : //M2 section message
        case 0x8001 : //CA message
        case 0x8002 : //M2 short section message
            break;
        default     :
            return false;
    }
    switch (Data[2+1+2]) //table_id
    {
        case 0x82 :
        case 0x83 : //ECM
            return !Ecm_IsPresent;
        case 0x8B : //MH-EIT (present and following)
            return !Status[IsFilled] && !(Event_IsPresent && Mmt_Event_Window_IsPassed(Event_Start, Now_First, Now));
        case 0x9F : //MH-SDT (actual stream)
            return !Sdt_IsParsed;
        case 0xA1 : //MH-TOT
            return true;
        default   :
            return false;
    }
}

//---------------------------------------------------------------------------
void File_Mmt::Message_Parse(const int8u* Data, size_t Size)
{
    //Complete message, in the current element (no data) or reassembled
    bool IsInElement=!Data;
    if (IsInElement)
        Data=Buffer+Buffer_Offset+(size_t)Element_Offset;
    if (Size<Mmt_Message_Header_Size_Min || !Message_IsUseful(Data, Size))
    {
        if (IsInElement)
            Skip_XX(Size,                                       "Data");
        return;
    }

    //Parsing
    mmt_message Message;
    Message.Sdt_ServiceId=Eit_ServiceId;
    Message.Sdt_ServiceId_IsKnown=Eit_ServiceId_IsKnown;
    File_Mmt_Signaling Parser;
    Parser.Message=&Message;
    Open_Buffer_Init(&Parser);
    if (IsInElement)
        Open_Buffer_Continue(&Parser, Size);
    else
        Open_Buffer_Continue(&Parser, Data, Size);

    Message_Apply(Message);
}

//---------------------------------------------------------------------------
void File_Mmt::Message_Apply(const mmt_message& Message)
{
    if (!Message.Table_IsParsed)
        return;
    if (!Status[IsAccepted])
        Accept();

    //Always, including after the streams are filled (the end of the content is parsed for the last time stamps)
    if (Message.Ecm_IsPresent)
        Ecm_IsPresent=true;
    if (Message.Pts_Min>=0 && (Pts_First<0 || Message.Pts_Min<Pts_First))
        Pts_First=Message.Pts_Min;
    if (Message.Pts_Max>=0 && (Pts_Last<0 || Message.Pts_Max>Pts_Last))
        Pts_Last=Message.Pts_Max;
    if (Message.Tot!=-1)
    {
        Tot_IsPresent=true;
        Now=Message.Tot;
        Clock(Message.Tot);
    }
    if (Message.TlvStreamId>=0 && TlvStreamId<0)
        TlvStreamId=Message.TlvStreamId;
    if (Message.Eit_ServiceId_IsKnown && !Eit_ServiceId_IsKnown)
    {
        Eit_ServiceId=Message.Eit_ServiceId;
        Eit_ServiceId_IsKnown=true;
    }
    if (Message.Sdt_IsParsed && !Sdt_IsParsed)
    {
        ServiceName=Message.ServiceName;
        ServiceProvider=Message.ServiceProvider;
        ServiceType=Message.ServiceType;
        Sdt_IsParsed=true;
    }

    //The package and the present event at the end of the content may be the ones of the next program
    if (Status[IsFilled])
        return;
    if (Message.Mpt_IsParsed)
        Message_Apply_MPT(Message);
    if (Message.Eit_IsParsed)
        Message_Apply_MH_EIT(Message);
}

//---------------------------------------------------------------------------
void File_Mmt::Message_Apply_MPT(const mmt_message& Message)
{
    if (Message.Transfer)
        Transfer=Message.Transfer;

    //A new version of the table replaces the previous content
    //Else the table with the most assets is kept, the list is not always complete at the beginning
    int Count=0;
    for (const mmt_asset& Asset : Message.Assets)
        switch (Asset.Type)
        {
            case mmt_asset_type::hev1 :
            case mmt_asset_type::hvc1 :
            case mmt_asset_type::mp4a :
            case mmt_asset_type::stpp :
                Count++;
                break;
            default : ;
        }
    bool IsNewVersion=Message.Mpt_Version!=Mpt_Version;
    if (!Count || (!IsNewVersion && Count<=Mpt_Assets_Count))
        return;
    if (IsNewVersion)
    {
        Medias.clear();
        Mpt_Version=Message.Mpt_Version;
        Medias_AreDone=false;
        Packets_Count_Core=(int64u)-1;
        Now_Medias=-1;
    }
    Mpt_Assets_Count=Count;
    Assets=Message.Assets;
    Mpt_IsParsed=true;

    for (const mmt_asset& Asset : Assets)
    {
        if (!Asset.PacketId || Medias.count(Asset.PacketId))
            continue;
        media Media;
        if (Media_Create(Asset.Type, Media))
            Medias[Asset.PacketId]=std::move(Media);
    }
}

//---------------------------------------------------------------------------
void File_Mmt::Message_Apply_MH_EIT(const mmt_message& Message)
{
    //The present event is not stable around its start, the last one found during this period is kept
    if (Event_IsPresent && Mmt_Event_Window_IsPassed(Event_Start, Now_First, Now))
        return;

    //A clock is needed for knowing if the event is the right one
    if (Now<0)
        return;

    event Event_New;
    Event_New.EventId=Message.Eit_EventId;
    Event_New.StartDate=Message.Eit_StartDate;
    Event_New.StartTime=Message.Eit_StartTime;
    Event_New.Duration=Message.Eit_Duration;
    Event_New.Name=Message.Eit_Name;
    Event_New.Text=Message.Eit_Text;
    Event_New.Language=Message.Eit_Language;

    int64s Start=Mmt_DateTime_To_Seconds(Message.Eit_StartDate, Message.Eit_StartTime);
    if (Start>=0)
    {
        Start-=Mmt_JST_Offset_Seconds;
        Event_Start=Start;
        int64s Duration=Mmt_Bcd_To_Seconds(Message.Eit_Duration);
        int64s End=Start+Duration;
        if (Duration>0 && End<=Now+Mmt_Event_Guard_Seconds)
        {
            //The event is the end of the previous program, the content begins before the main program
            if (Seek_IsPossible && Event_Seeks<Mmt_Event_Seeks_Max)
            {
                //Just after the end of the event, based on the byte rate up to now
                int64u Current=File_Offset+Buffer_Offset;
                int64u Seek_Bytes=Mmt_Event_Seek_Bytes;
                if (Now>Now_First && End+2>Now)
                {
                    int64u ByteRate=Current/(int64u)(Now-Now_First);
                    if (ByteRate && (int64u)(End+2-Now)>Mmt_Event_Seek_Bytes/ByteRate)
                        Seek_Bytes=ByteRate*(int64u)(End+2-Now);
                }
                int64u Target=Current+Seek_Bytes;
                if (Target>=File_Size)
                    Target=Current+Mmt_Event_Seek_Bytes/4;
                if (Target<File_Size)
                {
                    //The streams may be different after the end of the event
                    Medias.clear();
                    Assets.clear();
                    Mpt_IsParsed=false;
                    Mpt_Assets_Count=-1;
                    Transfer=0;
                    Medias_AreDone=false;
                    Medias_Bytes=0;
                    Packets_Count_Core=(int64u)-1;
                    Now_Medias=-1;

                    Event_Seeks++;
                    Seek_Request=Target;
                    return;
                }
            }
            if (!Seek_IsPossible || Event_Seeks<Mmt_Event_Seeks_Max)
            {
                //The next event is awaited
                Event_Ended=Event_New;
                Event_Ended_IsPresent=true;
                return;
            }
        }
    }

    Event=Event_New;
    Event_IsPresent=true;
}

//***************************************************************************
// Elementary streams
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Mmt::Media_Create(int32u asset_type, media& Media)
{
    switch (asset_type)
    {
        #if defined(MEDIAINFO_HEVC_YES)
        case mmt_asset_type::hev1 :
        case mmt_asset_type::hvc1 : //The parameter sets are not in the MFUs, the content from the signalling is used
            {
            File_Hevc* Parser=new File_Hevc;
            Parser->FrameIsAlwaysComplete=false; //A NAL unit is in several fragments, sent as they come
            Parser->MustAdaptSubOffsets=true; //Each fragment is at its real file offset in the trace
            Media.Parser.reset(Parser);
            Media.StreamKind=Stream_Video;
            Media.Framing=Framing_Nal;
            }
            break;
        #endif //defined(MEDIAINFO_HEVC_YES)
        #if defined(MEDIAINFO_AAC_YES)
        case mmt_asset_type::mp4a :
            {
            File_Aac* Parser=new File_Aac;
            Parser->Mode=File_Aac::Mode_LATM;
            Media.Parser.reset(Parser);
            Media.StreamKind=Stream_Audio;
            Media.Framing=Framing_Latm;
            }
            break;
        #endif //defined(MEDIAINFO_AAC_YES)
        default :
            return false;
    }
    Open_Buffer_Init(Media.Parser.get());
    return true;
}

//---------------------------------------------------------------------------
// Complete data unit
bool File_Mmt::Media_DataUnit(media& Media, const int8u* Data, size_t Size)
{
    std::vector<int8u> Frame;
    if (Media.Framing==Framing_Latm)
    {
        //AudioMuxElement, sent with a LOAS header
        if (!Size || Size>=(1<<13))
            return false;
        if (Scrambled.count(packet_id) && Medias_HaveNal() && !Medias_AreReadable())
            return false; //The framing can not be checked, the content is sent only when the content of another stream is known as readable
        Frame.reserve(3+Size);
        Frame.push_back(0x56);
        Frame.push_back((int8u)(0xE0|(Size>>8)));
        Frame.push_back((int8u)Size);
        Frame.insert(Frame.end(), Data, Data+Size);
    }
    else
    {
        //Size then NAL unit, sent with a start code
        if (Size<4 || BigEndian2int32u(Data)!=Size-4)
            return false;
        Media.Bytes_Valid+=Size-4;
        Frame.reserve(3+Size-4);
        Frame.push_back(0x00);
        Frame.push_back(0x00);
        Frame.push_back(0x01);
        Frame.insert(Frame.end(), Data+4, Data+Size);
    }
    Media_Send(Media, Frame);
    return true;
}

//---------------------------------------------------------------------------
// Fragment of a NAL unit, the size at the beginning of the first fragment is replaced by a start code
bool File_Mmt::Media_NalFragment(media& Media, const int8u* Data, size_t Size, int8u fragmentation_indicator)
{
    std::vector<int8u> Frame;
    if (fragmentation_indicator==1)
    {
        //The content may be scrambled, the size and the header of the NAL unit (HEVC) must be coherent
        Media.Nal_IsParsing=false;
        if (Size<4+2)
            return false;
        int32u Nal_Size=BigEndian2int32u(Data);
        if (Nal_Size<Size-4 || Nal_Size>Mmt_Fragments_Size_Max || (Data[4]&0x80) || !(Data[5]&0x07))
            return false;
        Media.Nal_IsParsing=true;
        Media.Nal_Size=Nal_Size;
        Media.Nal_Remaining=Nal_Size-(int32u)(Size-4);
        Frame.reserve(3+Size-4);
        Frame.push_back(0x00);
        Frame.push_back(0x00);
        Frame.push_back(0x01);
        Frame.insert(Frame.end(), Data+4, Data+Size);
    }
    else
    {
        if (!Media.Nal_IsParsing)
            return false;
        if (!Size || Size>Media.Nal_Remaining)
        {
            Media.Nal_IsParsing=false;
            return false;
        }
        Media.Nal_Remaining-=(int32u)Size;
        if (fragmentation_indicator==3)
        {
            if (!Media.Nal_Remaining)
                Media.Bytes_Valid+=Media.Nal_Size; //The size of the NAL unit is the one announced
            Media.Nal_IsParsing=false;
        }
        Frame.assign(Data, Data+Size);
    }
    Media_Send(Media, Frame);
    return true;
}

//---------------------------------------------------------------------------
void File_Mmt::Media_Send(media& Media, const std::vector<int8u>& Frame)
{
    Open_Buffer_Continue(Media.Parser.get(), Frame.data(), Frame.size());
    Element_Show(); //Else the packet is removed from the trace when the parser has no trace output, e.g. a fragment of a NAL unit not yet complete
    Media.Bytes+=Frame.size();
    Medias_Bytes+=Frame.size();
    if (Media.Parser->Status[IsAccepted] || Media.Parser->Status[IsFinished])
        Media.IsDone=true;
}

//---------------------------------------------------------------------------
bool File_Mmt::Medias_HaveNal() const
{
    for (const auto& Item : Medias)
        if (Item.second.Framing==Framing_Nal)
            return true;
    return false;
}

//---------------------------------------------------------------------------
// The framing of the content of a stream is coherent, the content is not encrypted
bool File_Mmt::Medias_AreReadable() const
{
    for (const auto& Item : Medias)
        if (Item.second.Bytes_Valid>=Mmt_Readable_Bytes_Min)
            return true;
    return false;
}

//---------------------------------------------------------------------------
bool File_Mmt::Media_IsEncrypted(int16u PacketId) const
{
    if (!PacketId || !Scrambled.count(PacketId))
        return false;

    //The scrambling flag may still be set in descrambled content, so the content is tested
    //A stream with a coherent framing is enough for considering all streams as readable
    if (Medias_AreReadable())
        return false;
    if (!Medias_HaveNal())
    {
        //No framing to check, based on the bytes accepted by the parsers
        for (const auto& Item : Medias)
            if (Item.second.Bytes>=Mmt_Readable_Bytes_Min)
                return false;
    }

    //With ECM only, the beginning of a descrambled content may still be scrambled without being encrypted
    return Ecm_IsPresent;
}

//***************************************************************************
// Clock
//***************************************************************************

//---------------------------------------------------------------------------
void File_Mmt::ReferenceClock(int64s Utc)
{
    if (!Tot_IsPresent)
        Now=Utc;
    else if (!Status[IsFilled])
        return; //MH-TOT has priority
    Clock(Utc);
}

//---------------------------------------------------------------------------
void File_Mmt::Clock(int64s Utc)
{
    if (Now_First<0 || Utc<Now_First)
        Now_First=Utc;
    if (Now_Last<0 || Utc>Now_Last)
        Now_Last=Utc;
}

//---------------------------------------------------------------------------
// The present event is stable, or the content has no present event or no clock
bool File_Mmt::IsSettled() const
{
    if (Event_Start<0 || Now_First<0 || Now<0)
        return true;
    return Mmt_Event_Window_IsPassed(Event_Start, Now_First, Now);
}

} //NameSpace

#endif //MEDIAINFO_MMT_YES
