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
#if defined(MEDIAINFO_AAC_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Audio/File_Aac.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include <string>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Infos
//***************************************************************************

extern const char* Aac_audioObjectType(int8u audioObjectType);
extern string Mpeg4_Descriptors_AudioProfileLevelString(int8u AudioProfileLevelIndication);
extern string Mpeg4_Descriptors_AudioProfileLevelIndicationString(const profilelevel_struct& ProfileLevel);

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Aac::File_Aac()
:File_Usac(), File__Tags_Helper()
{
    //Config
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_Aac;
        StreamIDs_Width[0]=0;
    #endif //MEDIAINFO_EVENTS

    //File__Tags_Helper
    Base=this;
    Tags_AtStart_AreParsed=true;

    //Configuration
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(8); //Stream
    #endif //MEDIAINFO_TRACE
    MustSynchronize=true;
    Buffer_TotalBytes_FirstSynched_Max=64*1024;
    PTS_DTS_Needed=true;
    StreamSource=IsStream;

    //In
    Frame_Count_Valid=0;
    FrameIsAlwaysComplete=false;
    Mode=Mode_Unknown;
    FromIamf=false;
    objectTypeIndication=0;

    //Conformance
    #if MEDIAINFO_CONFORMANCE
        SamplingRate=0;
    #endif

    audioObjectType=(int8u)-1;
    extensionAudioObjectType=(int8u)-1;
    frame_length=1024;
    extension_sampling_frequency=(int32u)-1;
    aacSpectralDataResilienceFlag=false;
    aacSectionDataResilienceFlag=false;
    aacScalefactorDataResilienceFlag=false;
    FrameSize_Min=(int64u)-1;
    FrameSize_Max=0;
    FrameSize_Total=0;
    LastFrame_End=(int64u)-1;
    LastFrame_TagsSize=0;
    adts_buffer_fullness_Is7FF=false;
    Frame_IsCut=false;
    #if MEDIAINFO_ADVANCED
        aac_frame_length_Total=0;
    #endif //MEDIAINFO_ADVANCED
    #if MEDIAINFO_MACROBLOCKS
        ParseCompletely=0;
    #endif //MEDIAINFO_MACROBLOCKS

    //Temp - Main
    muxConfigPresent=true;
    audioMuxVersionA=false;
    StreamMuxConfig_IsUnknown=false;
    numSubFrames=0;
    streamCnt=0;
    for (size_t i=0; i<128; i++)
    {
        AuEndFlag[i]=true;
        AuContinued[i]=false;
    }
    AudioMuxElement_FrameCount=1;

    //Temp - General Audio
    num_window_groups=0;
    for (size_t g=0; g<8; g++)
        num_sec[g]=0;
    sbr=NULL;
    ps=NULL;
    raw_data_block_Pos=0;
    ChannelPos_Temp=0;
    ChannelCount_Temp=0;

    //Temp
    CanFill=true;
    gain_control_data_present_AtLeastOnce=false;
}

//---------------------------------------------------------------------------
File_Aac::~File_Aac()
{
    for (size_t i=0; i<sbrs.size(); i++)
        delete sbrs[i];
    for (size_t i=0; i<pss.size(); i++)
        delete pss[i];
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Aac::Streams_Accept()
{
    switch (Mode)
    {
         case Mode_ADTS :
                       if (!IsSub)
                            TestContinuousFileNames();
                       break;
        default : ;
    }
    if (Frame_Count_NotParsedIncluded==(int64u)-1)
        Frame_Count_NotParsedIncluded=0;
}

//---------------------------------------------------------------------------
void File_Aac::Streams_Fill()
{
    switch(Mode)
    {
        case Mode_LATM : Fill(Stream_General, 0, General_Format, "LATM"); if (IsSub) Fill(Stream_Audio, 0, Audio_MuxingMode, "LATM"); break;
        default : ;
    }

    for (std::map<std::string, Ztring>::iterator Info=Infos_General.begin(); Info!=Infos_General.end(); ++Info)
        Fill(Stream_General, 0, Info->first.c_str(), Info->second);
    File__Tags_Helper::Stream_Prepare(Stream_Audio);
    for (std::map<std::string, Ztring>::iterator Info_AudioSpecificConfig=Infos_AudioSpecificConfig.begin(); Info_AudioSpecificConfig!=Infos_AudioSpecificConfig.end(); ++Info_AudioSpecificConfig)
        if (Infos.find(Info_AudioSpecificConfig->first)==Infos.end())
            Infos[Info_AudioSpecificConfig->first]=Info_AudioSpecificConfig->second; // Use AudioSpecificConfig info if info not present in stream itself
    if (objectTypeIndication>=0x66 && objectTypeIndication<=0x68) //MPEG-2 AAC Main, LC, SSR: only one audio object type is permitted
    {
        auto CodecID=Infos.find("CodecID");
        if (CodecID!=Infos.end())
        {
            int8u audioObjectType_Expected=objectTypeIndication-0x65;
            int8u audioObjectType_Actual=CodecID->second.To_int8u();
            if (audioObjectType_Actual==audioObjectType_Expected)
                Infos.erase(CodecID);
            #if MEDIAINFO_CONFORMANCE
            else
            {
                auto audioObjectTypeString=[](int8u Value) {
                    auto Result=to_string(Value);
                    auto Name=Aac_audioObjectType(Value);
                    if (Name && *Name)
                    {
                        Result+=" (";
                        Result+=Name;
                        Result+=')';
                    }
                    return Result;
                };
                Fill_Conformance(conformance::Aac_objectTypeIndication_NotPermittedAudioObjectType, {{"objectTypeIndication", objectTypeIndication}, {"actual", audioObjectTypeString(audioObjectType_Actual)}, {"expected", audioObjectTypeString(audioObjectType_Expected)}});
            }
            #endif
        }
    }
    for (std::map<std::string, Ztring>::iterator Info=Infos.begin(); Info!=Infos.end(); ++Info)
        Fill(Stream_Audio, StreamPos_Last, Info->first.c_str(), Info->second);

    switch(Mode)
    {
        case Mode_ADTS    :
        case Mode_LATM    : File__Tags_Helper::Streams_Fill(); break;
        default           : ;
    }

    if (Retrieve_IsEmpty(Stream_Audio, StreamPos_Last, Audio_SamplesPerFrame))
    {
    int16u frame_length_Multiplier=1;
    if (!MediaInfoLib::Config.LegacyStreamDisplay_Get() && Retrieve(Stream_Audio, StreamPos_Last, Audio_Format).find(__T("AAC"))==0 && Retrieve(Stream_Audio, StreamPos_Last, Audio_Format_Settings_SBR).find(__T("Yes"))==0)
        frame_length_Multiplier=2;
    Fill(Stream_Audio, StreamPos_Last, Audio_SamplesPerFrame, frame_length*frame_length_Multiplier);
    }
    if (gain_control_data_present_AtLeastOnce)
    {
        Fill(Stream_Audio, 0, "GainControl_Present", "Yes");
        Fill_SetOptions(Stream_Audio, 0, "GainControl_Present", "N NTY");
    }
}

//---------------------------------------------------------------------------
void File_Aac::Streams_Update()
{
    if (Frame_Count)
    {
        #if MEDIAINFO_ADVANCED
            switch(Mode)
            {
                case Mode_ADTS    :
                case Mode_LATM    : if (Config->File_RiskyBitRateEstimation_Get() && !adts_buffer_fullness_Is7FF && (Config->ParseSpeed<1.0 || File_Offset+Buffer_Offset<File_Size))
                                    {
                                        float64 BitRate=((float64)Frequency_b)/frame_length;
                                        BitRate*=aac_frame_length_Total*8;
                                        BitRate/=Frame_Count;

                                        Fill(Stream_Audio, 0, Audio_BitRate, BitRate, 10, true);
                                        Fill(Stream_Audio, 0, Audio_Duration, (File_Size-Buffer_TotalBytes_FirstSynched)/BitRate*8*1000, 0, true);
                                    }
                                    break;
                default           : ;
            }
        #endif //MEDIAINFO_ADVANCED
    }
}

//---------------------------------------------------------------------------
void File_Aac::Streams_Finish()
{
    for (int g = 0; g < num_window_groups; g++)
    {
        for (int8u i = 0; i < num_sec[g]; i++)
        {
            if (sect_cb[g][i] == 13) //NOISE_HCB
            {
                Fill(Stream_Audio, 0, Audio_Format_Settings, "PNS");
                break;
            }
        }
    }

    bool AllFramesAreCounted=(Mode==Mode_ADTS || Mode==Mode_LATM) && !IsSub && Frame_Count_NotParsedIncluded && Frame_Count_NotParsedIncluded!=(int64u)-1 && File_Offset+Buffer_Size==File_Size; //All frames up to the end of the file
    if (AllFramesAreCounted && Retrieve_IsEmpty(Stream_Audio, 0, Audio_StreamSize))
    {
        Fill(Stream_Audio, 0, Audio_StreamSize, FrameSize_Total);
        if (File_Size>TagsSize+File_BeginPaddingSize+FrameSize_Total)
            Fill(Stream_General, 0, General_StreamSize, File_Size-(TagsSize+File_BeginPaddingSize+FrameSize_Total)); //Bytes neither in a frame nor in a tag, the tags helper adds the tags and the zero bytes at the beginning of the file
    }
    else if ((Mode==Mode_ADTS || Mode==Mode_LATM) && !IsSub && LastFrame_End!=(int64u)-1 && File_Size!=(int64u)-1 && File_Offset+Buffer_Size==File_Size && Retrieve_IsEmpty(Stream_Audio, 0, Audio_StreamSize))
    {
        //Last frames parsed after a jump, the end tags are parsed after them or were parsed before them
        int64u TagsSize_AfterLastFrame=TagsSize-LastFrame_TagsSize;
        if (TagsSize_AfterLastFrame<File_EndTagSize)
            TagsSize_AfterLastFrame=File_EndTagSize;
        int64u End=LastFrame_End+TagsSize_AfterLastFrame;
        if (File_Size>End && File_Size-End<File_Size-TagsSize-File_BeginPaddingSize)
        {
            Fill(Stream_Audio, 0, Audio_StreamSize, File_Size-TagsSize-File_BeginPaddingSize-(File_Size-End));
            Fill(Stream_General, 0, General_StreamSize, File_Size-End); //Bytes after the last frame and not in a tag, the tags helper adds the tags and the zero bytes at the beginning of the file
        }
    }

    switch(Mode)
    {
        case Mode_payload : if (!IsSub) File__Tags_Helper::Streams_Finish(); break; //ADIF raw data blocks up to the end
        case Mode_ADIF    :
        case Mode_ADTS    :
        case Mode_LATM    : File__Tags_Helper::Streams_Finish(); break;
        default           : ;
    }

    if (FrameSize_Min!=(int32u)-1 && FrameSize_Max)
    {
        if (FrameSize_Max>FrameSize_Min*1.02)
        {
            Fill(Stream_Audio, 0, Audio_BitRate_Mode, "VBR", Unlimited, true, true);
            if (Config->ParseSpeed>=1.0)
            {
                Fill(Stream_Audio, 0, Audio_BitRate_Minimum, ((float64)FrameSize_Min)/frame_length*Frequency_b*8, 0);
                Fill(Stream_Audio, 0, Audio_BitRate_Maximum, ((float64)FrameSize_Max)/frame_length*Frequency_b*8, 0);
                Fill(Stream_Audio, 0, Audio_SamplingCount, Frame_Count*frame_length);
                Fill(Stream_Audio, 0, Audio_Duration, ((float64)Frame_Count)*frame_length/Frequency_b*1000, 0);
            }
        }
        else if (Config->ParseSpeed>=1.0)
        {
            Fill(Stream_Audio, 0, Audio_BitRate_Mode, "CBR");
        }
    }
    if (AllFramesAreCounted && Frequency_b && Retrieve_IsEmpty(Stream_Audio, 0, Audio_Duration))
    {
        bool FrameLength_IsKnown;
        if (Mode==Mode_LATM)
        {
            //The frame length is the one of GASpecificConfig, and of the last configuration if there are several streams
            switch (streamCnt==1?audioObjectTypes[0]:0)
            {
                case  1:
                case  2:
                case  3:
                case  4:
                case  6:
                case  7:
                case 17:
                case 19:
                case 20:
                case 21:
                case 22: FrameLength_IsKnown=true; break;
                default: FrameLength_IsKnown=false;
            }
        }
        else
            FrameLength_IsKnown=true;
        if (FrameLength_IsKnown)
            Fill(Stream_Audio, 0, Audio_Duration, ((float64)Frame_Count_NotParsedIncluded)*frame_length/Frequency_b*1000, 0);
    }

    if (Mode==Mode_ADTS && !ChannelCount_Temp && ChannelPos_Temp && Retrieve_IsEmpty(Stream_Audio, 0, Audio_Channel_s_))
        Fill(Stream_Audio, 0, Audio_Channel_s_, ChannelPos_Temp);

    #if MEDIAINFO_CONFORMANCE
        if (audioObjectType==42 && !ConformanceFlags) {
            ConformanceFlags.set(Usac);
        }
        if (Retrieve_IsEmpty(Stream_Audio, 0, "ConformanceErrors") && Retrieve_IsEmpty(Stream_Audio, 0, "ConformanceWarnings") && Retrieve_IsEmpty(Stream_Audio, 0, "ConformanceInfos")) { //TODO: check why called twice in some cases
        if (ProfileLevel.profile != UnknownAudio && ProfileLevel.profile != UnspecifiedAudio
            && ((audioObjectType == 42 && !ConformanceFlags[BaselineUsac] && !ConformanceFlags[xHEAAC])
             || (audioObjectType != 42 && (ConformanceFlags[BaselineUsac] || (ConformanceFlags[xHEAAC] && audioObjectType != 2 && audioObjectType != 5 && audioObjectType != 29))))) {
            string ProfileLevelString = Mpeg4_Descriptors_AudioProfileLevelIndicationString(ProfileLevel);
            auto audioObjectTypeString = to_string(audioObjectType);
            auto audioObjectTypeTemp = Aac_audioObjectType(audioObjectType);
            if (audioObjectTypeTemp && *audioObjectTypeTemp) {
                audioObjectTypeString += " (";
                audioObjectTypeString += audioObjectTypeTemp;
                audioObjectTypeString += ')';
            }
            Fill_Conformance(conformance::Aac_ProfileLevel_NotPermittedAudioObjectType, {{"audioProfileLevelIndication", ProfileLevelString}, {"actual", audioObjectTypeString}}, bitset8().set(Usac).set(BaselineUsac).set(xHEAAC), (int64u)-1);
        }
        Streams_Finish_Conformance();
        }
    #endif
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Aac::FileHeader_Begin()
{
    if (!Frame_Count_Valid)
        Frame_Count_Valid=Config->ParseSpeed>=0.5?128:(Config->ParseSpeed>=0.3?32:8);

    switch(Mode)
    {
        case Mode_AudioSpecificConfig :
        case Mode_ADIF                :
                                        MustSynchronize=false; break;
        default                       : ; //Synchronization is requested, and this is the default
    }

    switch(Mode)
    {
        case Mode_Unknown             :
        case Mode_ADIF                :
        case Mode_ADTS                :
                                        break;
        case Mode_LATM                :
                                        if (IsSub && !IsFormatCandidate)
                                            return true; //no file header test with LATM given by a container
                                        if (Buffer_Size<4)
                                            return false;
                                        if (CC4(Buffer)==0x1A45DFA3 || CC4(Buffer)==0x25504446) //Matroska or PDF, the synchronization may find LATM frames in an attachment
                                        {
                                            File__Tags_Helper::Reject("AAC");
                                            return false;
                                        }
                                        return true;
        default                       : return true; //no file header test with other modes
    }

    //Tags
    if (!File__Tags_Helper::FileHeader_Begin())
        return false;

    //Testing
    if (Buffer_Size<4)
        return false;
    if ((!IsSub || IsFormatCandidate) && (CC4(Buffer)==0x1A45DFA3 || CC4(Buffer)==0x25504446)) //Matroska or PDF, the synchronization may find ADTS frames in an attachment
    {
        File__Tags_Helper::Reject("AAC");
        return false;
    }
    if (Buffer[0]==0x41 //"ADIF"
     && Buffer[1]==0x44
     && Buffer[2]==0x49
     && Buffer[3]==0x46)
    {
        Mode=Mode_ADIF;
        File__Tags_Helper::Accept("ADIF");
        MustSynchronize=false;
    }
    else if (Mode==Mode_ADIF)
        File__Tags_Helper::Reject("ADIF");

    return true;
}

//---------------------------------------------------------------------------
void File_Aac::FileHeader_Parse()
{
    switch (Mode)
    {
        case Mode_ADIF    : FileHeader_Parse_ADIF(); break;
        default           : ; //no file header test with other modes
    }
}

//---------------------------------------------------------------------------
void File_Aac::FileHeader_Parse_ADIF()
{
    adif_header();

    FILLING_BEGIN();
        Infos_AudioSpecificConfig=Infos;
        Mode=Mode_payload;
    FILLING_END();
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Aac::Read_Buffer_Continue()
{
    if (Element_Size==0)
        return;

    if (Frame_Count==0)
    {
        PTS_Begin=FrameInfo.PTS;
        #if MEDIAINFO_MACROBLOCKS
            ParseCompletely=Config->File_Macroblocks_Parse_Get();
        #endif //MEDIAINFO_MACROBLOCKS
    }

    switch(Mode)
    {
        case Mode_AudioSpecificConfig : Read_Buffer_Continue_AudioSpecificConfig(); break;
        case Mode_payload             : if (IsSub) Read_Buffer_Continue_payload(); else Read_Buffer_Continue_ADIF(); break;
        case Mode_ADIF                :
        case Mode_LATM:
        case Mode_ADTS                : File__Tags_Helper::Read_Buffer_Continue(); break;
        case Mode_HEAACWAVEFORMAT     : Read_Buffer_Continue_HEAACWAVEFORMAT(); break;
        default                       : if (Frame_Count)
                                            File__Tags_Helper::Finish();
    }
}

//---------------------------------------------------------------------------
void File_Aac::Read_Buffer_Continue_AudioSpecificConfig()
{
    File__Analyze::Accept(); //We automaticly trust it

    //For MPEG-4 ObjectTypeIds 0x66, 0x67, and 0x68, DecoderSpecificInfo is supposed to be an ISO/IEC 13818-7 adif_header() instead of an ISO/IEC 14496-3 AudioSpecificConfig.
    if (Element_Offset+4<=Element_Size && CC4(Buffer+Buffer_Offset+(size_t)Element_Offset)==0x41444946) //"ADIF"
        adif_header();
    else
    {
        BS_Begin();
        AudioSpecificConfig(0); //Up to the end of the block
        BS_End();
    }

    Infos_AudioSpecificConfig=Infos;
    Mode=Mode_payload; //Mode_AudioSpecificConfig only once
}

//---------------------------------------------------------------------------
void File_Aac::Read_Buffer_Continue_HEAACWAVEFORMAT()
{
    //Parsing
    Element_Begin1("HEAACWAVEINFO");
    int16u wPayloadType, wStructType;
    Get_L2 (wPayloadType,                                       "wPayloadType");
    Info_L2(wAudioProfileLevelIndication,                       "wAudioProfileLevelIndication"); Param_Info1(Mpeg4_Descriptors_AudioProfileLevelString(wAudioProfileLevelIndication));
    Get_L2 (wStructType,                                        "wStructType");
    Skip_L2(                                                    "wReserved1");
    Skip_L4(                                                    "dwReserved2");
    Element_End0();
    switch (wStructType)
    {
        case 0 : Read_Buffer_Continue_AudioSpecificConfig(); break;
        default: Skip_XX(Element_Size-Element_Offset,           "(Unknown)");
    }
    switch (wPayloadType)
    {
        case 0 : Mode=Mode_payload; break;
        case 1 : Mode=Mode_ADTS; break;
        case 2 : Mode=Mode_ADIF; break;
        case 3 : Mode=Mode_LATM; break;
        default: File__Analyze::Finish(); // Unknown mode, stopping
    }
}

//---------------------------------------------------------------------------
void File_Aac::Read_Buffer_Continue_ADIF()
{
    //The raw data blocks have no size, each one is parsed for finding the next one, up to the tags after them
    while (Buffer_Offset<Buffer_Size)
    {
        size_t Buffer_Offset_Before=Buffer_Offset;
        bool Tag_Found;
        bool Tag_Synched=File__Tags_Helper::Synchronize(Tag_Found);
        if (Buffer_Offset!=Buffer_Offset_Before)
        {
            Mode=Mode_ADIF; //Tags after the stream
            break;
        }
        if (!Tag_Synched && File_Offset+Buffer_Size<File_Size)
        {
            Element_WaitForMoreData();
            return;
        }

        Element_Offset=0;
        Element_Size=Buffer_Size-Buffer_Offset;
        Read_Buffer_Continue_payload();
        if (Mode!=Mode_payload || Element_IsWaitingForMoreData())
            return;
        if (!Element_IsOK())
        {
            Mode=Mode_ADIF; //No next raw data block to find
            File__Tags_Helper::Finish();
            return;
        }
        Buffer_Offset+=(size_t)Element_Offset;
        Element_Offset=0;
    }
}

//---------------------------------------------------------------------------
void File_Aac::Read_Buffer_Continue_payload()
{
    BS_Begin();
    payload();
    BS_End();
    if (FrameIsAlwaysComplete && Element_Offset<Element_Size)
        Skip_XX(Element_Size-Element_Offset,                    "Unknown");

    FILLING_BEGIN();
        //Counting
        Frame_Count++;
        if (Frame_Count_NotParsedIncluded!=(int64u)-1)
            Frame_Count_NotParsedIncluded++;
        Element_Info1(Ztring::ToZtring(Frame_Count));

        //Filling
        if (!Status[IsAccepted])
            File__Analyze::Accept();
        if (Frame_Count>=Frame_Count_Valid)
        {
            //No more need data
            if (Mode==Mode_LATM)
                File__Analyze::Accept();
            File__Analyze::Fill();
            if (Config->ParseSpeed<1.0)
            {
                Open_Buffer_Unsynch();
                if (!IsSub && Mode!=Mode_LATM) //Mainly for knowinf it is ADIF, which has sometimes tags at the end
                {
                    Mode=Mode_ADIF;
                    File__Tags_Helper::Finish();
                }
                else
                    File__Analyze::Finish();
            }
        }
    FILLING_ELSE();
        Infos=Infos_AudioSpecificConfig;
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Aac::Read_Buffer_Unsynched()
{
    FrameInfo=frame_info();
    NotZero_Offset=(int64u)-1;
    FrameSize_Total=0;
    LastFrame_End=(int64u)-1;
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Aac::Synchronize()
{
    switch (Mode)
    {
        case Mode_Unknown     :
        case Mode_ADTS        :
        case Mode_LATM        : break;
        default               : return true; //No synchro
    }

    //Tags and padding
    bool Tag_Found;
    if (!File__Tags_Helper::Synchronize_TagsAndPadding(Tag_Found))
        return false;
    if (Tag_Found)
        return true;

    switch (Mode)
    {
        case Mode_Unknown     :
                                {
                                size_t Buffer_Offset_Begin=Buffer_Offset;
                                if (Synchronize_LATM())
                                    return true;
                                Buffer_Offset=Buffer_Offset_Begin;
                                return Synchronize_ADTS();
                                }
        case Mode_ADTS        : return Synchronize_ADTS();
        default               : return Synchronize_LATM();
    }
}

//---------------------------------------------------------------------------
bool File_Aac::Synchronize_ADTS()
{
    //Synchronizing
    while (Buffer_Offset+6<=Buffer_Size)
    {
         while (Buffer_Offset+6<=Buffer_Size && (Buffer[Buffer_Offset  ]!=0xFF
                                              || (Buffer[Buffer_Offset+1]&0xF6)!=0xF0))
         {
            //Tags
            bool Tag_Found_Synchro;
            size_t Buffer_Offset_BeforeTags=Buffer_Offset;
            if (!File__Tags_Helper::Synchronize(Tag_Found_Synchro))
                return false;
            if (Buffer_Offset==Buffer_Offset_BeforeTags)
                Buffer_Offset++; //Else tags were parsed, the byte after them is not tested yet
         }

        if (Buffer_Offset+6<=Buffer_Size)//Testing if size is coherant
        {
            //Testing next start, to be sure
            int8u sampling_frequency_index=(CC1(Buffer+Buffer_Offset+2)>>2)&0xF;
            if (sampling_frequency_index>=Aac_sampling_frequency_Size)
            {
                Buffer_Offset++;
                continue;
            }
            size_t aac_frame_length=(CC3(Buffer+Buffer_Offset+3)>>5)&0x1FFF;
            if (!IsSub && !(Buffer[Buffer_Offset+1]&0x01)) //protection_absent is 0, the header has the position of each raw data block after the first one, which is in the frame (only for a raw stream, e.g. VLB in NSV has something else there)
            {
                if (Buffer_Offset+7>Buffer_Size)
                    return false; //Need more data
                int8u number_of_raw_data_blocks_in_frame=Buffer[Buffer_Offset+6]&0x03;
                if (Buffer_Offset+7+number_of_raw_data_blocks_in_frame*2>Buffer_Size)
                    return false; //Need more data
                int8u i=0;
                while (i<number_of_raw_data_blocks_in_frame && CC2(Buffer+Buffer_Offset+7+i*2)<aac_frame_length)
                    i++;
                if (i<number_of_raw_data_blocks_in_frame)
                {
                    Buffer_Offset++;
                    continue;
                }
            }
            if (IsSub && !IsFormatCandidate && Buffer_Offset+aac_frame_length==Buffer_Size)
                break;
            if (File_Offset+Buffer_Offset+aac_frame_length!=File_Size-File_EndTagSize)
            {
                //Padding
                while (Buffer_Offset+aac_frame_length<Buffer_Size && Buffer[Buffer_Offset+aac_frame_length]==0x00)
                    aac_frame_length++;

                //After other data, a single frame with padding up to the end is likely a coincidence, also in another file (e.g. in a picture ending with zeros)
                bool SingleFrame_IsPossible=Status[IsAccepted] || NotZero_Offset==File_Offset+Buffer_Offset;
                if (IsSub && !IsFormatCandidate && SingleFrame_IsPossible && Buffer_Offset+aac_frame_length==Buffer_Size)
                    break; //while()
                if (Buffer_Offset+aac_frame_length+2>Buffer_Size)
                {
                    if (File_Offset+Buffer_Offset+aac_frame_length!=File_Size-File_EndTagSize)
                        return false; //Need more data
                    if (SingleFrame_IsPossible)
                        break; //while(), padding up to the end of the file
                    Buffer_Offset++; //False start
                    continue;
                }

                //Tags
                bool Tag_Found0;
                if (!File__Tags_Helper::Synchronize(Tag_Found0, aac_frame_length))
                    return false;
                if (Tag_Found0 || File_Offset+Buffer_Offset+aac_frame_length==File_Size-File_EndTagSize)
                {
                    if (!SingleFrame_IsEnough())
                    {
                        Buffer_Offset++; //False start
                        continue;
                    }
                    break; //while(), followed by a tag or by padding up to the end tags
                }

                //Testing
                if (aac_frame_length<=7 || (CC2(Buffer+Buffer_Offset+aac_frame_length)&0xFFF6)!=0xFFF0)
                    Buffer_Offset++;
                else
                {
                    //Testing next start, to be sure
                    if (Buffer_Offset+aac_frame_length+3+3>Buffer_Size)
                        return false; //Need more data
                    sampling_frequency_index=(CC1(Buffer+Buffer_Offset+aac_frame_length+2)>>2)&0xF;
                    if (sampling_frequency_index>=Aac_sampling_frequency_Size)
                    {
                        Buffer_Offset++;
                        continue;
                    }
                    size_t aac_frame_length2=(CC3(Buffer+Buffer_Offset+aac_frame_length+3)>>5)&0x1FFF;
                    if (File_Offset+Buffer_Offset+aac_frame_length+aac_frame_length2!=File_Size-File_EndTagSize)
                    {
                        //Padding
                        while (Buffer_Offset+aac_frame_length+aac_frame_length2<Buffer_Size && Buffer[Buffer_Offset+aac_frame_length+aac_frame_length2]==0x00)
                            aac_frame_length2++;

                        if (IsSub && !IsFormatCandidate && Buffer_Offset+aac_frame_length+aac_frame_length2==Buffer_Size)
                            break; //while()
                        if (Buffer_Offset+aac_frame_length+aac_frame_length2+2>Buffer_Size)
                        {
                            if (File_Offset+Buffer_Offset+aac_frame_length+aac_frame_length2!=File_Size-File_EndTagSize)
                                return false; //Need more data
                            break; //while(), padding up to the end of the file
                        }

                        //Tags
                        bool Tag_Found1;
                        if (!File__Tags_Helper::Synchronize(Tag_Found1, aac_frame_length+aac_frame_length2))
                            return false;
                        if (Tag_Found1 || File_Offset+Buffer_Offset+aac_frame_length+aac_frame_length2==File_Size-File_EndTagSize)
                            break; //while(), followed by a tag or by padding up to the end tags

                        //Testing
                        if (aac_frame_length2<=7 || (CC2(Buffer+Buffer_Offset+aac_frame_length+aac_frame_length2)&0xFFF6)!=0xFFF0)
                            Buffer_Offset++;
                        else
                        {
                            //Testing next start, to be sure
                            if (Buffer_Offset+aac_frame_length+aac_frame_length2+3+3>Buffer_Size)
                                return false; //Need more data
                            sampling_frequency_index=(CC1(Buffer+Buffer_Offset+aac_frame_length+aac_frame_length2+2)>>2)&0xF;
                            if (sampling_frequency_index>=Aac_sampling_frequency_Size)
                            {
                                Buffer_Offset++;
                                continue;
                            }
                            size_t aac_frame_length3=(CC3(Buffer+Buffer_Offset+aac_frame_length+aac_frame_length2+3)>>5)&0x1FFF;
                            if (File_Offset+Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3!=File_Size-File_EndTagSize)
                            {
                                //Padding
                                while (Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3<Buffer_Size && Buffer[Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3]==0x00)
                                    aac_frame_length3++;

                                if (IsSub && !IsFormatCandidate && Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3==Buffer_Size)
                                    break; //while()
                                if (Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3+2>Buffer_Size)
                                {
                                    if (File_Offset+Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3!=File_Size-File_EndTagSize)
                                        return false; //Need more data
                                    break; //while(), padding up to the end of the file
                                }

                                //Tags
                                bool Tag_Found2;
                                if (!File__Tags_Helper::Synchronize(Tag_Found2, aac_frame_length+aac_frame_length2+aac_frame_length3))
                                    return false;
                                if (Tag_Found2 || File_Offset+Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3==File_Size-File_EndTagSize)
                                    break; //while(), followed by a tag or by padding up to the end tags

                                //Testing
                                if (aac_frame_length3<=7 || (CC2(Buffer+Buffer_Offset+aac_frame_length+aac_frame_length2+aac_frame_length3)&0xFFF6)!=0xFFF0)
                                    Buffer_Offset++;
                                else
                                    break; //while()
                            }
                            else
                                break; //while()
                        }
                    }
                    else
                        break; //while()
                }
            }
            else if (SingleFrame_IsEnough())
                break; //while()
            else
                Buffer_Offset++; //False start
        }
    }

    //Parsing last bytes if needed
    if (Buffer_Offset+6>Buffer_Size)
    {
        if (Buffer_Offset+5==Buffer_Size && (CC2(Buffer+Buffer_Offset)&0xFFF6)!=0xFFF0)
            Buffer_Offset++;
        if (Buffer_Offset+4==Buffer_Size && (CC2(Buffer+Buffer_Offset)&0xFFF6)!=0xFFF0)
            Buffer_Offset++;
        if (Buffer_Offset+3==Buffer_Size && (CC2(Buffer+Buffer_Offset)&0xFFF6)!=0xFFF0)
            Buffer_Offset++;
        if (Buffer_Offset+2==Buffer_Size && (CC2(Buffer+Buffer_Offset)&0xFFF6)!=0xFFF0)
            Buffer_Offset++;
        if (Buffer_Offset+1==Buffer_Size && CC1(Buffer+Buffer_Offset)!=0xFF)
            Buffer_Offset++;
        return false;
    }

    //Synched is OK
    Mode=Mode_ADTS;
    NotZero_Offset=(int64u)-1;
    File__Analyze::Accept();
    return true;
}

//---------------------------------------------------------------------------
bool File_Aac::Synchronize_LATM()
{
    //Synchronizing
    while (Buffer_Offset+3<=Buffer_Size)
    {
         while (Buffer_Offset+3<=Buffer_Size && (Buffer[Buffer_Offset  ]!=0x56
                                              || (Buffer[Buffer_Offset+1]&0xE0)!=0xE0))
         {
            //Tags, tested by the ADTS synchronization tried after this one if the mode is not known
            if (Mode==Mode_LATM)
            {
                bool Tag_Found_Synchro;
                size_t Buffer_Offset_BeforeTags=Buffer_Offset;
                if (!File__Tags_Helper::Synchronize(Tag_Found_Synchro))
                    return false;
                if (Buffer_Offset!=Buffer_Offset_BeforeTags)
                    continue; //Tags were parsed, the byte after them is not tested yet
            }
            Buffer_Offset++;
         }

        if (Buffer_Offset+3<=Buffer_Size)//Testing if size is coherant
        {
            //Testing next start, to be sure
            size_t Size0=3+(CC2(Buffer+Buffer_Offset+1)&0x1FFF); //audioMuxLengthBytes
            if (IsSub && !IsFormatCandidate && Buffer_Offset+Size0==Buffer_Size)
                break;
            if (File_Offset+Buffer_Offset+Size0!=File_Size-File_EndTagSize)
            {
                //Padding
                while (Buffer_Offset+Size0<Buffer_Size && Buffer[Buffer_Offset+Size0]==0x00)
                    Size0++;

                if (Buffer_Offset+Size0+3>Buffer_Size)
                {
                    if (File_Offset+Buffer_Offset+Size0!=File_Size-File_EndTagSize)
                        return false; //Need more data
                    if (SingleFrame_IsEnough())
                        break; //while(), padding up to the end of the file
                    Buffer_Offset++; //False start
                    continue;
                }

                //Tags
                bool Tag_Found0;
                if (!File__Tags_Helper::Synchronize(Tag_Found0, Size0))
                    return false;
                if (Tag_Found0 || File_Offset+Buffer_Offset+Size0==File_Size-File_EndTagSize)
                {
                    if (!SingleFrame_IsEnough())
                    {
                        Buffer_Offset++; //False start
                        continue;
                    }
                    break; //while(), followed by a tag or by padding up to the end tags
                }

                //Testing
                if ((CC2(Buffer+Buffer_Offset+Size0)&0xFFE0)!=0x56E0)
                    Buffer_Offset++;
                else
                {
                    //Testing next start, to be sure
                    size_t Size1=3+(CC2(Buffer+Buffer_Offset+Size0+1)&0x1FFF); //audioMuxLengthBytes
                    if (File_Offset+Buffer_Offset+Size0+Size1!=File_Size-File_EndTagSize)
                    {
                        //Padding
                        while (Buffer_Offset+Size0+Size1<Buffer_Size && Buffer[Buffer_Offset+Size0+Size1]==0x00)
                            Size1++;

                        if (Buffer_Offset+Size0+Size1+3>Buffer_Size)
                        {
                            if (File_Offset+Buffer_Offset+Size0+Size1!=File_Size-File_EndTagSize)
                                return false; //Need more data
                            break; //while(), padding up to the end of the file
                        }

                        //Tags
                        bool Tag_Found1;
                        if (!File__Tags_Helper::Synchronize(Tag_Found1, Size0+Size1))
                            return false;
                        if (Tag_Found1 || File_Offset+Buffer_Offset+Size0+Size1==File_Size-File_EndTagSize)
                            break; //while(), followed by a tag or by padding up to the end tags

                        //Testing
                        if ((CC2(Buffer+Buffer_Offset+Size0+Size1)&0xFFE0)!=0x56E0)
                            Buffer_Offset++;
                        else
                            break; //while()
                    }
                    else
                        break; //while()
                }
            }
            else if (SingleFrame_IsEnough())
                break; //while()
            else
                Buffer_Offset++; //False start
        }
    }


    //Synchronizing
    while (Buffer_Offset+2<=Buffer_Size && (Buffer[Buffer_Offset  ]!=0x56
                                         || (Buffer[Buffer_Offset+1]&0xE0)!=0xE0))
        Buffer_Offset++;
    if (Buffer_Offset+2>=Buffer_Size)
        return false;

    //Synched is OK
    Mode=Mode_LATM;
    NotZero_Offset=(int64u)-1;
    return true;
}

//---------------------------------------------------------------------------
bool File_Aac::Synched_Test()
{
    switch (Mode)
    {
        case Mode_ADTS        : return Synched_Test_ADTS();
        case Mode_LATM        : return Synched_Test_LATM();
        default               : return true; //No synchro
    }
}

//---------------------------------------------------------------------------
bool File_Aac::Synched_Test_ADTS()
{
    //Tags
    if (!File__Tags_Helper::Synched_Test())
        return false;

    //Null padding
    while (Buffer_Offset+2<=Buffer_Size && Buffer[Buffer_Offset]==0x00)
        Buffer_Offset++;

    //Must have enough buffer for having header
    if (Buffer_Offset+2>Buffer_Size)
        return false;

    //Quick test of synchro
    if ((CC2(Buffer+Buffer_Offset)&0xFFF6)!=0xFFF0)
        Synched=false;

    //We continue
    return true;
}

//---------------------------------------------------------------------------
bool File_Aac::Synched_Test_LATM()
{
    //Must have enough buffer for having header
    if (Buffer_Offset+2>Buffer_Size)
        return false;

    //Quick test of synchro
    if ((CC2(Buffer+Buffer_Offset)&0xFFE0)!=0x56E0)
        Synched=false;

    //We continue
    return true;
}

//***************************************************************************
// Buffer - Demux
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_DEMUX
bool File_Aac::Demux_UnpacketizeContainer_Test()
{
    switch (Mode)
    {
        case Mode_ADTS        : return Demux_UnpacketizeContainer_Test_ADTS();
        case Mode_LATM        : return Demux_UnpacketizeContainer_Test_LATM();
        default               : return true; //No header
    }
}
bool File_Aac::Demux_UnpacketizeContainer_Test_ADTS()
{
    int16u aac_frame_length=(BigEndian2int24u(Buffer+Buffer_Offset+3)>>5)&0x1FFF; //13 bits
    Demux_Offset=Buffer_Offset+aac_frame_length;

    if (Demux_Offset>Buffer_Size && File_Offset+Buffer_Size!=File_Size)
        return false; //No complete frame

    Demux_UnpacketizeContainer_Demux();

    return true;
}
bool File_Aac::Demux_UnpacketizeContainer_Test_LATM()
{
    int16u audioMuxLengthBytes=BigEndian2int16u(Buffer+Buffer_Offset+1)&0x1FFF; //13 bits
    Demux_Offset=Buffer_Offset+3+audioMuxLengthBytes;

    if (Demux_Offset>Buffer_Size && File_Offset+Buffer_Size!=File_Size)
        return false; //No complete frame

    Demux_UnpacketizeContainer_Demux();

    return true;
}
#endif //MEDIAINFO_DEMUX

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Aac::Header_Begin()
{
    switch (Mode)
    {
        case Mode_ADTS        : return Header_Begin_ADTS();
        case Mode_LATM        : return Header_Begin_LATM();
        default               : return true; //No header
    }
}

//---------------------------------------------------------------------------
bool File_Aac::Header_Begin_ADTS()
{
    //There is no real header in ADTS, retrieving only the frame length
    if (Buffer_Offset+8>Buffer_Size) //size of adts_fixed_header + adts_variable_header
        return false;

    return true;
}

//---------------------------------------------------------------------------
bool File_Aac::Header_Begin_LATM()
{
    if (Buffer_Offset+3>Buffer_Size) //fixed 24-bit header
        return false;

    return true;
}

//---------------------------------------------------------------------------
void File_Aac::Header_Parse()
{
    switch (Mode)
    {
        case Mode_ADTS        : Header_Parse_ADTS(); break;
        case Mode_LATM        : Header_Parse_LATM(); break;
        default               : ; //No header
    }
}

//---------------------------------------------------------------------------
void File_Aac::Header_Parse_ADTS()
{
    //There is no "header" in ADTS, retrieving only the frame length
    int16u aac_frame_length=(BigEndian2int24u(Buffer+Buffer_Offset+3)>>5)&0x1FFF; //13 bits
    Frame_IsCut=Buffer_Offset+aac_frame_length>Buffer_Size;

    //Filling
    Header_Fill_Size(aac_frame_length);
    Header_Fill_Code(0, "adts_frame");
}

//---------------------------------------------------------------------------
void File_Aac::Header_Parse_LATM()
{
    int16u audioMuxLengthBytes;
    BS_Begin();
    Skip_S2(11,                                                 "syncword");
    Get_S2 (13, audioMuxLengthBytes,                            "audioMuxLengthBytes");
    BS_End();
    Frame_IsCut=Buffer_Offset+3+audioMuxLengthBytes>Buffer_Size;

    //Filling
    Header_Fill_Size(3+audioMuxLengthBytes);
    Header_Fill_Code(0, "LATM");
}

//---------------------------------------------------------------------------
void File_Aac::Data_Parse()
{
    switch (Mode)
    {
        case Mode_ADTS        : Data_Parse_ADTS(); break;
        case Mode_LATM        : Data_Parse_LATM(); break;
        default               : ; //No header
    }

    //An ADTS frame or a LATM AudioMuxElement may contain several AAC frames
    int16u Frames=1;
    switch (Mode)
    {
        case Mode_ADTS        : Frames+=num_raw_data_blocks; break;
        case Mode_LATM        : Frames=AudioMuxElement_FrameCount; break;
        default               : ;
    }
    if (Frames && (IsSub || !Status[IsFilled])) //Not the last frames of a file, parsed after the first ones, the last one is often smaller
    {
        int64u FrameSize=(Header_Size+Element_Size)/Frames;
        if (FrameSize_Min>FrameSize)
            FrameSize_Min=FrameSize;
        if (FrameSize_Max<FrameSize)
            FrameSize_Max=FrameSize;
    }

    FILLING_BEGIN();
        //Counting
        FrameSize_Total+=Header_Size+Element_Size;
        LastFrame_End=File_Offset+Buffer_Offset+Element_Size;
        LastFrame_TagsSize=TagsSize;
        if (File_Offset+Buffer_Offset+Element_Size==File_Size)
            Frame_Count_Valid=Frame_Count; //Finish frames in case of there are less than Frame_Count_Valid frames

        #if MEDIAINFO_ADVANCED
            switch(Mode)
            {
                case Mode_LATM    :
                                    aac_frame_length_Total+=Element_Size;
                                    break;
                default           : ;
            }
        #endif //MEDIAINFO_ADVANCED

        if (!Status[IsAccepted])
            File__Analyze::Accept();

        //Filling
        for (int16u i=0; i<Frames; i++)
            TS_Add(frame_length);
        if (Frame_Count>=Frame_Count_Valid && Config->ParseSpeed<1.0)
        {
            //No more need data
            switch (Mode)
            {
                case Mode_ADTS        :
                case Mode_LATM        :
                                        if (!Status[IsFilled])
                                        {
                                            Fill();
                                            if (!IsSub && File_Size!=(int64u)-1 && File_Offset+Buffer_Offset+Element_Size+16*1024<File_Size)
                                            {
                                                File__Tags_Helper::GoToFromEnd(16*1024, "AAC"); //The last frames give the end of the stream data
                                                if (File_GoTo!=(int64u)-1)
                                                    Open_Buffer_Unsynch();
                                            }
                                            else if (IsSub || File_Size==(int64u)-1)
                                            {
                                                if (File_Offset+Buffer_Offset+Element_Size!=File_Size)
                                                    Open_Buffer_Unsynch();
                                                if (!IsSub)
                                                    File__Tags_Helper::Finish();
                                            }
                                            //Else the last frames are parsed
                                        }
                                        break;
                default               : ; //No header
            }

        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Aac::Data_Parse_ADTS()
{
    //Parsing
    BS_Begin();
    adts_frame();
    BS_End();
}

//---------------------------------------------------------------------------
void File_Aac::Data_Parse_LATM()
{
    BS_Begin();
    AudioMuxElement();
    BS_End();
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

#endif //MEDIAINFO_AAC_YES
