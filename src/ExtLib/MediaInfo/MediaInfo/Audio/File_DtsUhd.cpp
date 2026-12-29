/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

// Initial code provided by Xperi Inc. in 2023
// via a Contributor License Agreement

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
#if defined(MEDIAINFO_DTSUHD_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Audio/File_DtsUhd.h"
#include "ZenLib/Utils.h"
#include "ZenLib/BitStream.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if MEDIAINFO_EVENTS
    #include "MediaInfo/MediaInfo_Events.h"
#endif //MEDIAINFO_EVENTS
#include <algorithm>
using namespace ZenLib;
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

static constexpr int32u DTSUHD_NONSYNCWORD=0x71C442E8;
static constexpr int32u DTSUHD_SYNCWORD=0x40411BF2;

/* Return codes from dtsuhd_frame */
enum DTSUHDStatus {
    DTSUHD_OK,
    DTSUHD_INCOMPLETE,    /* Entire frame not in buffer. */
    DTSUHD_INVALID_FRAME, /* Error parsing frame. */
    DTSUHD_NOSYNC,        /* No sync frame prior to non-sync frame. */
    DTSUHD_NULL,          /* Function parameter may not be NULL. */
};

enum RepType {
    REP_TYPE_CH_MASK_BASED,
    REP_TYPE_MTRX2D_CH_MASK_BASED,
    REP_TYPE_MTRX3D_CH_MASK_BASED,
    REP_TYPE_BINAURAL,
    REP_TYPE_AMBISONIC,
    REP_TYPE_AUDIO_TRACKS,
    REP_TYPE_3D_OBJECT_SINGLE_SRC_PER_WF,
    REP_TYPE_3D_MONO_OBJECT_SINGLE_SRC_PER_WF,
};

// Section 5.2.2.2: Long Term Loudness Measure Table
static constexpr float LongTermLoudnessMeasure[] =
{
    -40.00, -39.00, -38.00, -37.00, -36.00, -35.00, -34.00, -33.00,
    -32.00, -31.00, -30.00, -29.50, -29.00, -28.50, -28.00, -27.50,
    -27.00, -26.75, -26.50, -26.25, -26.00, -25.75, -25.50, -25.25,
    -25.00, -24.75, -24.50, -24.25, -24.00, -23.75, -23.50, -23.25,
    -23.00, -22.75, -22.50, -22.25, -22.00, -21.75, -21.50, -21.25,
    -21.00, -20.50, -20.00, -19.50, -19.00, -18.00, -17.00, -16.00,
    -15.00, -14.00, -13.00, -12.00, -11.00, -10.00,  -9.00,  -8.00,
     -7.00,  -6.00,  -5.00,  -4.00,  -3.00,  -2.00,  -1.00,   0.00,
};

/** Read a variable number of bits from a buffer.
    In the ETSI TS 103 491 V1.2.1 specification, the pseudo code defaults
    the 'add' parameter to true.  Table 7-30 shows passing an explicit false,
    most other calls do not pass the extractAndAdd parameter.  This function
    is based on code in Table 5-2

*/
void File_DtsUhd::Get_VR(const uint8_t Table[], int32u& Value, const char* Name)
{
    #if !MEDIAINFO_TRACE
        (void)Name;
    #endif //MEDIAINFO_TRACE
    Element_Begin1(Name?Name:"?");
    static const uint8_t BitsUsed[8] = {1, 1, 1, 1, 2, 2, 3, 3};
    static const uint8_t IndexTable[8] = { 0, 0, 0, 0, 1, 1, 2, 3 };

    uint8_t Code;
    Peek_S1(3, Code);
    Skip_S1(BitsUsed[Code],                                     "index (partial)");
    auto Index=IndexTable[Code];
    Value=0;
    if (Table[Index]>0)
    {
        for (int i=0; i<Index; i++)
            Value+=1<<Table[i];
        uint32_t Add;
        Get_S4 (Table[Index], Add,                              "addition");
        Value+=Add;
    }

    Element_Info1(Value);
    Element_End0();
}

/* Implied by Table 6-2, MD01 chunk objects appended in for loop */
File_DtsUhd::MD01* File_DtsUhd::ChunkAppendMD01(int Id)
{
    MD01List.push_back(MD01());
    MD01List.back().ChunkId=Id;
    return &MD01List.back();
}

/* Return existing MD01 chunk based on chunkID */
File_DtsUhd::MD01* File_DtsUhd::ChunkFindMD01(int Id)
{
    for (auto& MD01 : MD01List)
        if (Id==MD01.ChunkId)
            return &MD01;
    return nullptr;
}

File_DtsUhd::MDObject* File_DtsUhd::FindDefaultAudio()
{
    for (auto& MD01 : MD01List)
    {
        int ObjIndex=-1;
        for (int i=0; i<257; i++)
        {
            MDObject* Object = MD01.Object+i;
            if (Object->Started && AudPresParam[Object->PresIndex].Selectable)
            {
                if (ObjIndex < 0 || (Object->PresIndex < MD01.Object[ObjIndex].PresIndex))
                    ObjIndex = i;
            }
        }
        if (ObjIndex>=0)
            return MD01.Object+ObjIndex;
    }

    return nullptr;
}

/* Save channel mask, count, and rep type to descriptor info.
   ETSI TS 103 491 Table 7-28 channel activity mask bits
   mapping and SCTE DVS 243-4 Rev. 0.2 DG X Table 4.  Convert activity mask and
   representation type to channel mask and channel counts.
*/
void File_DtsUhd::ExtractObjectInfo(MDObject* Object)
{
    if (!Object)
        return;

    constexpr struct
    {
        int32u ActivityMask, ChannelMask; // ChannelMask is defined by ETSI TS 103 491
    }
    ActivityMap[] = {
        // act mask | chan mask | ffmpeg channel mask
        { 0x000001, 0x00000001 },
        { 0x000002, 0x00000006 },
        { 0x000004, 0x00000018 },
        { 0x000008, 0x00000020 },
        { 0x000010, 0x00000040 },
        { 0x000020, 0x0000A000 },
        { 0x000040, 0x00000180 },
        { 0x000080, 0x00004000 },
        { 0x000100, 0x00080000 },
        { 0x000200, 0x00001800 },
        { 0x000400, 0x00060000 },
        { 0x000800, 0x00000600 },
        { 0x001000, 0x00010000 },
        { 0x002000, 0x00300000 },
        { 0x004000, 0x00400000 },
        { 0x008000, 0x01800000 },
        { 0x010000, 0x02000000 },
        { 0x020000, 0x0C000000 },
        { 0x140000, 0x30000000 },
        { 0x080000, 0xC0000000 },
        { 0, 0 } // Terminator
    };

    for (int i = 0; ActivityMap[i].ActivityMask; i++)
        if (ActivityMap[i].ActivityMask & Object->ChActivityMask)
            FrameDescriptor.ChannelMask |= ActivityMap[i].ChannelMask;

    FrameDescriptor.RepType = Object->RepType;
}

/* Assemble the stream information.
   If DecoderProfile == 2, then MaxPayloadCode will be zero.
*/
void File_DtsUhd::UpdateDescriptor()
{
    FrameDescriptor.ChannelMask=0;
    FrameDescriptor.RepType=0;
    ExtractObjectInfo(FindDefaultAudio());

    /* 6.3.6.9: audio frame duration may be a fraction of metadata frame duration. */
    int Fraction=1;
    for (const auto& Audio_Chunk : Audio_Chunks)
    {
        if (Audio_Chunk.Present)
        {
            if (Audio_Chunk.AudioChunkID==3)
                Fraction=2;
            else if (Audio_Chunk.AudioChunkID==4)
                Fraction=4;
        }
    }

    FrameDescriptor.DecoderProfileCode=StreamMajorVerNum-2;
    FrameDescriptor.MaxPayloadCode=0+(StreamMajorVerNum>2);
    FrameDescriptor.SampleCount=(FrameDuration*SampleRate)/(ClockRateInHz*Fraction);
}

/* Table 6-17 p47 */
int File_DtsUhd::ExtractExplicitObjectsLists(int64u DepAuPresExplObjListMask, int CurrentAuPresInd)
{
    Element_Begin1("ExtractExplicitObjectsLists");
    constexpr int8u Table[4] = {4, 8, 16, 32};

    for (int i=0; i<CurrentAuPresInd; i++)
        if ((DepAuPresExplObjListMask>>i)&1)
        {
            bool UpdFlag=SyncFrameFlag;
            if (!UpdFlag)
                Get_SB (UpdFlag,                                "UpdFlag");

            if (UpdFlag)
                Skip_VR(Table,                                  "ExplObjListMasks");
        }

    Element_End0();
    return 0;
}

/* Table 6-15 p44, Table 6-16 p45 */
int File_DtsUhd::ResolveAudPresParams()
{
    Element_Begin1("ResolveAudPresParams");
    constexpr uint8_t Table[4] = {0, 2, 4, 5};

    if (SyncFrameFlag)
    {
        if (FullChannelBasedMixFlag)
            NumAudioPres=0;
        else
            Get_VR (Table, NumAudioPres,                        "NumAudioPres");
        NumAudioPres++;
        for (int32u AuPresInd=0; AuPresInd<NumAudioPres; AuPresInd++)
            AudPresParam[AuPresInd]=UHDAudPresParam();
    }

    for (int32u AuPresInd=0; AuPresInd<NumAudioPres; AuPresInd++)
    {
        Element_Begin1("AudPres");
        if (SyncFrameFlag)
        {
            if (FullChannelBasedMixFlag)
                AudPresParam[AuPresInd].Selectable=true;
            else
                Get_SB (AudPresParam[AuPresInd].Selectable,     "AudPresSelectableFlag");
        }

        if (AudPresParam[AuPresInd].Selectable)
        {
            if (SyncFrameFlag)
            {
                int64u DepAuPresMask;
                Get_S8 (AuPresInd, DepAuPresMask,               "DepAuPresMask");
                AudPresParam[AuPresInd].DepAuPresMask=0;
                for (int i = 0; DepAuPresMask; i++, DepAuPresMask>>=1)
                    if (DepAuPresMask&1)
                    {
                        bool DepAuPresMask;
                        Get_SB (DepAuPresMask,                  "DepAuPresExplObjListPresMask");
                        AudPresParam[AuPresInd].DepAuPresMask|=(int64u)DepAuPresMask<<i;
                    }
            }

            if (AuPresInd && ExtractExplicitObjectsLists(AudPresParam[AuPresInd].DepAuPresMask, AuPresInd))
                return 1;
        }
        else
            AudPresParam[AuPresInd].DepAuPresMask=0;
        Element_End0();
    }

    Element_End0();
    return 0;
}

//---------------------------------------------------------------------------
extern const int16u CRC_16_CCITT_Table[256];
static int16u CheckCRC(const int8u* Buffer, int Size)
{
    int16u C=0xFFFF;
    const uint8_t *End=Buffer+Size;

    while (Buffer<End)
        C = (C>>8)^CRC_16_CCITT_Table[((int8u)C)^*Buffer++];

    return C;
}

/* Table 6-12 p 53 */
void File_DtsUhd::DecodeVersion()
{
    bool ShortRevNum;
    Get_SB (ShortRevNum,                                        "ShortRevNum");
    int8u Bits=6>>(unsigned)ShortRevNum;
    Get_S1 (Bits, StreamMajorVerNum,                            "StreamMajorVerNum");
    StreamMajorVerNum+=2;
    Skip_S1(Bits,                                               "StreamMinorRevNum");
}

/* Table 6-12 p 53 */
int File_DtsUhd::ExtractStreamParams()
{
    Element_Begin1("ExtractStreamParams");
    static constexpr uint16_t TableBaseDuration[4] = {512, 480, 384, 0};
    static constexpr uint16_t TableClockRate[4] = {32000, 44100, 48000, 0};

    if (SyncFrameFlag)
        Get_SB (FullChannelBasedMixFlag,                        "FullChannelMixFlag");

    if (SyncFrameFlag || !FullChannelBasedMixFlag)
        if (CheckCRC(Buffer+Buffer_Offset, FTOCPayloadinBytes))
            return 1;

    if (SyncFrameFlag)
    {
        if (FullChannelBasedMixFlag)
            StreamMajorVerNum=2;
        else
            DecodeVersion();

        int8u BaseDuration, FrameDurationCode, Temp, SampleRateMod;
        bool TimeStampPresent;
        Get_S1 (2, BaseDuration,                                "BaseDuration");
        FrameDuration=TableBaseDuration[BaseDuration];
        Get_S1 (3, FrameDurationCode,                           "FrameDurationCode");
        FrameDuration*=FrameDurationCode+1;
        Param_Info2(FrameDuration, " samples");
        Get_S1 (2, Temp,                                        "ClockRateInHz");
        ClockRateInHz=TableClockRate[Temp];
        Param_Info2(ClockRateInHz, " Hz");
        if (FrameDuration==0 || ClockRateInHz==0)
            return 1; /* bitstream error */
        Get_SB (TimeStampPresent,                               "TimeStampPresent");
        if (TimeStampPresent)
            Skip_BS(36,                                         "TimeStamp");
        Get_S1 (2, SampleRateMod,                               "SampleRateMod");
        SampleRate=ClockRateInHz*(1<<SampleRateMod);
        Param_Info2(SampleRate, " Hz");
        if (FullChannelBasedMixFlag)
        {
            InteractObjLimitsPresent=false;
        }
        else
        {
            Skip_SB(                                            "Reserved");
            Get_SB (InteractObjLimitsPresent,                   "InteractObjLimitsPresent");
        }
    }
    Element_End0();
    return 0;
}

/* Table 6-24 p52 */
void File_DtsUhd::NaviPurge()
{
    for (auto& Navi : Audio_Chunks)
        if (!Navi.Present)
            Navi.AudioChunkSize=0;
}

/* Table 6-23 p51.  Return 0 on success, and the index is returned in
   the *listIndex parameter.
*/
int File_DtsUhd::NaviFindIndex(int DesiredIndex, int32u* ListIndex)
{
    for (auto& Navi : Audio_Chunks)
    {
        if (Navi.Index==(int32u)DesiredIndex)
        {
            Navi.Present=true;
            *ListIndex=(int32u)(&Navi-Audio_Chunks.data());
            return 0;
        }
    }

    size_t Index=0;
    for (auto& Navi : Audio_Chunks)
    {
        if (!Navi.Present&&Navi.AudioChunkSize==0)
            break;
        Index++;
    }

    if (Index>=Audio_Chunks.size())
        Audio_Chunks.push_back(audio_chunk());

    auto& Navi=Audio_Chunks[Index];
    Navi.AudioChunkSize=0;
    Navi.Present=true;
    Navi.AudioChunkID=256;
    Navi.Index=DesiredIndex;
    *ListIndex=Index;

    return 0;
}

/* Table 6-20 p48 */
int File_DtsUhd::ExtractChunkNaviData()
{
    Element_Begin1("ExtractChunkNaviData");
    constexpr int8u Table2468[4] = {2, 4, 6, 8};
    constexpr int8u TableAudioChunkSizes[4] = {9, 11, 13, 16};
    constexpr int8u TableChunkSizes[4] = {6, 9, 12, 15};

    ChunkBytes = 0;
    if (FullChannelBasedMixFlag)
        MD_Chunks.resize(SyncFrameFlag);
    else
    {
        int32u Num_MD_Chunks;
        Get_VR(Table2468, Num_MD_Chunks,                        "Num_MD_Chunks");
        MD_Chunks.resize(Num_MD_Chunks);
    }

    for (auto& MD_Chunk : MD_Chunks)
    {
        Get_VR(TableChunkSizes, MD_Chunk.MDChunkSize,           "MDChunkSize");
        ChunkBytes+=MD_Chunk.MDChunkSize;
        if (FullChannelBasedMixFlag)
            MD_Chunk.MDChunkCRCFlag=false;
        else
            Get_SB (MD_Chunk.MDChunkCRCFlag,                    "MDChunkCRCFlag");
    }

    int32u Num_Audio_Chunks;
    if (FullChannelBasedMixFlag)
        Num_Audio_Chunks=1;
    else
        Get_VR (Table2468, Num_Audio_Chunks,                    "Num_Audio_Chunks");

    if (!SyncFrameFlag)
    {
        for (auto& Navi : Audio_Chunks)
            Navi.Present=false;
    }
    else
        Audio_Chunks.clear();

    for (int32u i=0; i<Num_Audio_Chunks; i++)
    {
        int32u AudioChunkIndex=0;
        if (FullChannelBasedMixFlag)
            AudioChunkIndex=0;
        else
            Get_VR (Table2468, AudioChunkIndex,                 "AudioChunkIndex");

        if (NaviFindIndex(AudioChunkIndex, &AudioChunkIndex))
            return 1;

        bool ACIDsPresentFlag;
        if (SyncFrameFlag)
            ACIDsPresentFlag=true;
        else if (FullChannelBasedMixFlag)
            ACIDsPresentFlag=false;
        else
            Get_SB (ACIDsPresentFlag,                           "ACIDsPresentFlag");
        if (ACIDsPresentFlag)
            Get_VR (Table2468, Audio_Chunks[AudioChunkIndex].AudioChunkID, "AudioChunkID");
        if (Audio_Chunks[AudioChunkIndex].AudioChunkID)
            Get_VR(TableAudioChunkSizes, Audio_Chunks[AudioChunkIndex].AudioChunkSize, "AudioChunkSize");
        else
            Audio_Chunks[AudioChunkIndex].AudioChunkSize=0; //NULL chunk
        ChunkBytes+=Audio_Chunks[AudioChunkIndex].AudioChunkSize;
    }

    NaviPurge();

    Element_End0();
    return 0;
}

/* Table 6-26 */
void File_DtsUhd::ExtractPBRSmoothParams()
{
    if (SyncFrameFlag)
        Get_SB (VBRSmoothingBufferEnabled,                      "VBRSmoothingBufferEnabled");
    if (!VBRSmoothingBufferEnabled)
        return;

    Element_Begin1("ExtractPBRSmoothParams");
    int8u BitsforCumACPayload;
    bool ACFirstXLLSyncPresent;
    Get_S1 (2, BitsforCumACPayload,                             "BitsforCumACPayload");
    BitsforCumACPayload=9+3*BitsforCumACPayload;
    Param_Info2(BitsforCumACPayload, " bits");
    Skip_S3(BitsforCumACPayload,                                "AudioChunksCumulSmoothPayload");
    Get_SB (ACFirstXLLSyncPresent,                              "ACFirstXLLSyncPresent");
    if (ACFirstXLLSyncPresent)
    {
        Skip_S1(2,                                              "VBRSmoothingBuffSzkB");
        Skip_S1(8,                                              "InitACXLLDecDlyFrames");
        Skip_S3(BitsforCumACPayload-2,                          "ACFirstXLLSyncOffsInDWORDS");
    }
    Element_End0();
}


/* Table 6-6 */
int File_DtsUhd::ExtractMDChunkObjIDList(MD01* MD01)
{
    Element_Begin1("ExtractMDChunkObjIDList");
    if (FullChannelBasedMixFlag)
    {
        MD01->NumObjects=1;
        MD01->ObjectList[0]=256;
    }
    else
    {
        constexpr int8u Table[4] = {3, 4, 6, 8};
        Get_VR (Table, MD01->NumObjects,                        "NumObjects");
        MD01->NumObjects++;
        if (MD01->NumObjects>sizeof(MD01->ObjectList)/sizeof(*MD01->ObjectList))
        {
            Param_Error("NumObjects", conformance::DtsUhd_NumObjects_MoreThanSupported);
            Element_End0();
            return 1;
        }
        for (int32u i=0; i<MD01->NumObjects; i++)
        {
            bool NumBitsforObjID_b;
            Get_SB (NumBitsforObjID_b,                          "NumBitsforObjID");
            int8u NumBitsforObjID=4<<((unsigned)NumBitsforObjID_b);
            Get_S2 (NumBitsforObjID, MD01->ObjectList[i],       "ObjectIDList");
        }
    }
    Element_End0();

    return 0;
}


/* Table 7-9 */
void File_DtsUhd::ExtractLTLMParamSet(MD01* /*MD01*/, bool NominalLD_DescriptionFlag)
{
    Element_Begin1("ExtractLTLMParamSet");
    Get_S1 (6, LongTermLoudnessIndex,                           "LongTermLoudnessMeasureIndex"); /* rLoudness */
    Param_Info2(LongTermLoudnessMeasure[LongTermLoudnessIndex], " LKFS");

    if (!NominalLD_DescriptionFlag)
        Skip_S1(5,                                              "AssociatedAssetType");

    Skip_S1(NominalLD_DescriptionFlag?2:4,                      "LoudnessMsrmType");
    Element_End0();
}

/* Table 7-8 */
int File_DtsUhd::ParseStaticMDParams(MD01* MD01, bool OnlyFirst)
{
    bool NominalLD_DescriptionFlag=true;
    int8u NumLongTermLoudnessMsrmSets=1;

    if (FullChannelBasedMixFlag==false)
        Get_SB (NominalLD_DescriptionFlag,                      "NominalLD_DescriptionFlag");

    if (NominalLD_DescriptionFlag)
    {
        if (!FullChannelBasedMixFlag)
        {
            Get_S1 (1, NumLongTermLoudnessMsrmSets,            "NumLongTermLoudnessMsrmSets");
            NumLongTermLoudnessMsrmSets=1+(NumLongTermLoudnessMsrmSets<<1); //?3:1
            Param_Info2(NumLongTermLoudnessMsrmSets, " sets");
        }
    }
    else
    {
        Get_S1 (4, NumLongTermLoudnessMsrmSets,                 "NumLongTermLoudnessMsrmSets");
        NumLongTermLoudnessMsrmSets++;
        Param_Info2(NumLongTermLoudnessMsrmSets, " sets");
    }

    int8u FirstLongTermLoudnessIndex=0;
    for (int i=0; i<NumLongTermLoudnessMsrmSets; i++)
    {
        ExtractLTLMParamSet(MD01, NominalLD_DescriptionFlag);
        if (OnlyFirst)
            return 0; //Only the first set is sure to be in the first packet (clause 7.7.2, Table 7-8)
        if (!i)
            FirstLongTermLoudnessIndex=LongTermLoudnessIndex;
    }
    LongTermLoudnessIndex=FirstLongTermLoudnessIndex; //The first set is the one of the complete presentation (clause 7.7.2)

    if (!NominalLD_DescriptionFlag)
        Skip_SB(                                                "IsLTLoudnMsrsmOffLine");

    const int NUMDRCOMPRTYPES=3;
    for (int i=0; i<NUMDRCOMPRTYPES; i++) /* Table 7-12 suggest 3 types */
    {
        bool CustomDRCCurveMDPresent;
        Get_SB (CustomDRCCurveMDPresent,                        "CustomDRCCurveMDPresent");
        if (CustomDRCCurveMDPresent)
        {
            Element_Begin1("ExtractCustomDRCCurves");
            int8u DRCCurveIndex;
            Get_S1 (4, DRCCurveIndex,                           "DRCCurveIndex"); /* Table 7-14 */
            if (DRCCurveIndex==15)
                Skip_S2(15,                                     "DRCCurveCode");
            Element_End0();
        }
        bool CustomDRCSmoothMDPresent;
        Get_SB (CustomDRCSmoothMDPresent,                       "CustomDRCSmoothMDPresent");
        if (CustomDRCSmoothMDPresent)
        {
            Skip_S1(6,                                          "FastAttack");
            Skip_S1(6,                                          "SlowAttack");
            Skip_S1(6,                                          "FastRelease");
            Skip_S1(6,                                          "SlowRelease");
            Skip_S1(6,                                          "AttackThreshld");
            Skip_S1(6,                                          "ReleaseThreshld");
        }
    }

    MD01->StaticMDParamsExtracted=true;

    return 0;
}

/* Table 7-7 */
int File_DtsUhd::ExtractMultiFrameDistribStaticMD(MD01* MD01)
{
    Element_Begin1("ExtractMultiFrameDistribStaticMD");
    static const uint8_t Table1[4] = {0, 6, 9, 12};
    static const uint8_t Table2[4] = {5, 7, 9, 11};

    if (SyncFrameFlag)
    {
        MD01->PacketsAcquired=0;
        if (FullChannelBasedMixFlag)
        {
            MD01->NumStaticMDPackets=1;
            MD01->StaticMDPacketByteSize=0/*2*/; //TEMP, only with p2.mp4
        }
        else
        {
            Get_VR (Table1, MD01->NumStaticMDPackets,           "NumStaticMDPackets");
            MD01->NumStaticMDPackets++;
            Get_VR (Table2, MD01->StaticMDPacketByteSize,       "StaticMDPacketByteSize");
            MD01->StaticMDPacketByteSize+=3;
        }

        //Up to 4673 packets of 2722 bytes are valid but real streams use only few bytes: above 64 KiB, only the first packet is kept, it has the loudness of the complete presentation (clause 7.7.2)
        auto StaticMDSize=(size_t)MD01->NumStaticMDPackets*MD01->StaticMDPacketByteSize;
        MD01->Buffer.resize(StaticMDSize<=0x10000?StaticMDSize:MD01->StaticMDPacketByteSize);
        if (MD01->NumStaticMDPackets>1)
            Get_SB (MD01->StaticMetadataUpdtFlag,               "StaticMetadataUpdtFlag");
        else
            MD01->StaticMetadataUpdtFlag=true;
    }

    if (MD01->PacketsAcquired<MD01->NumStaticMDPackets)
    {
        if (Data_BS_Remain()<(size_t)MD01->StaticMDPacketByteSize*8)
        {
            Trusted_IsNot("Static metadata packet is bigger than the frame");
            Element_End0();
            return 1;
        }
        int n=MD01->PacketsAcquired*MD01->StaticMDPacketByteSize;
        auto IsFullyBuffered=MD01->Buffer.size()==(size_t)MD01->NumStaticMDPackets*MD01->StaticMDPacketByteSize;
        if (!IsFullyBuffered && MD01->PacketsAcquired)
            Skip_BS(MD01->StaticMDPacketByteSize*8,             "MetadataPacketPayload");
        else
        {
            for (int32u i = 0; i < MD01->StaticMDPacketByteSize; i++)
                Get_S1 (8/*i==1?6:8*/, MD01->Buffer[n+i],                   ("MetadataPacketPayload[" + std::to_string(n+i) + "]").c_str()); //TEMP, only with p2.mp4
        }
        //MD01->Buffer[1]<<=2; //TEMP, only with p2.mp4
        //MD01->Buffer.resize(3); //TEMP, only with p2.mp4
        MD01->PacketsAcquired++;

        if ((MD01->PacketsAcquired==MD01->NumStaticMDPackets && IsFullyBuffered) || MD01->PacketsAcquired==1)
        {
            if (MD01->StaticMetadataUpdtFlag||!MD01->StaticMDParamsExtracted)
            {
                const int8u* Save_Buffer=nullptr;
                size_t Save_Buffer_Offset=0;
                size_t Save_Buffer_Size=0;
                int64u Save_Element_Offset=0;
                int64u Save_Element_Size=0;
                BitStream_Fast_Mixed Save_BS;
                #if MEDIAINFO_TRACE
                    size_t Save_BS_Size=0;
                #endif
                if (!MD01->Buffer.empty())
                {
                    //Use the buffered content
                    Save_Buffer=Buffer;
                    Save_Buffer_Offset=Buffer_Offset;
                    Save_Buffer_Size=Buffer_Size;
                    Save_Element_Offset=Element_Offset;
                    Save_Element_Size=Element_Size;
                    Save_BS=*BS;
                    #if MEDIAINFO_TRACE
                        Save_BS_Size=BS_Size;
                    #endif
                    File_Offset+=Buffer_Offset+Element_Size-(Data_BS_Remain()+7)/8-MD01->StaticMDPacketByteSize;
                    Buffer=MD01->Buffer.data();
                    Buffer_Offset=0;
                    Buffer_Size=MD01->Buffer.size();
                    Element_Offset=0;
                    Element_Size=Buffer_Size;
                    BS_Begin();
                }
                auto Result=ParseStaticMDParams(MD01, MD01->PacketsAcquired!=MD01->NumStaticMDPackets);
                if (!MD01->Buffer.empty())
                {
                    //Back to normal buffer
                    if (Data_BS_Remain())
                        Skip_BS(Data_BS_Remain(),               MD01->PacketsAcquired==MD01->NumStaticMDPackets?"Padding":"(Not parsed with the first packet)");
                    BS_End();
                    Buffer=Save_Buffer;
                    Buffer_Offset=Save_Buffer_Offset;
                    Buffer_Size=Save_Buffer_Size;
                    Element_Offset=Save_Element_Offset;
                    Element_Size=Save_Element_Size;
                    *BS=Save_BS;
                    #if MEDIAINFO_TRACE
                        BS_Size=Save_BS_Size;
                    #endif
                    File_Offset-=Buffer_Offset+Element_Size-(Data_BS_Remain()+7)/8-MD01->StaticMDPacketByteSize;
                }
                if (Result)
                {
                    Element_End0();
                    return 1;
                }
            }
        }
    }

    Element_End0();
    return 0;
}

/* Return 1 if suitable, 0 if not.  Table 7-18.  OBJGROUPIDSTART=224 Sec 7.8.7 p75 */
bool File_DtsUhd::CheckIfMDIsSuitableforImplObjRenderer(MD01* /*MD01*/, int ObjectId)
{
    if (ObjectId>=224)
        return true;
    Element_Begin1("CheckIfMDIsSuitableforImplObjRenderer");
    bool MDUsedByAllRenderersFlag;
    Get_SB (MDUsedByAllRenderersFlag,                           "MDUsedByAllRenderersFlag");
    if (MDUsedByAllRenderersFlag)
    {
        Element_End0();
        return true;
    }

    int32u NumBits2Skip;
    constexpr int8u Table[4] = {8, 10, 12, 14};
    bool RequiredRendererType;
    Get_SB (RequiredRendererType,                               "RequiredRendererType"); Param_Info1(RequiredRendererType?"Extended":"Basic");
    Get_VR (Table, NumBits2Skip,                                "NumBits2Skip");
    if (!RequiredRendererType) //Metadata for the basic renderer
    {
        Element_End0();
        return true;
    }

    /*  Reject the render and skip the render data. */
    Skip_BS (1+NumBits2Skip,                                    "data");
    Element_End0();
    return false;
}

/* Table 7-26 */
void File_DtsUhd::ExtractChMaskParams(MD01* /*MD01*/, MDObject* Object)
{
    Element_Begin1("ExtractChMaskParams");
    constexpr int32u MaskTable[14] = /* Table 7-27 */
    {
        0x000001, 0x000002, 0x000006, 0x00000F, 0x00001F, 0x00084B, 0x00002F, 0x00802F,
        0x00486B, 0x00886B, 0x03FBFB, 0x000003, 0x000007, 0x000843,
    };

    int8u ChLayoutIndex;
    if (Object->RepType==REP_TYPE_BINAURAL)
        ChLayoutIndex=1;
    else
        Get_S1 (4, ChLayoutIndex,                               "ChLayoutIndex");
    if (ChLayoutIndex>=14) // Index=14->read 16 bits, Index=15->read 32 bits
        Get_S4 (16<<(ChLayoutIndex-14), Object->ChActivityMask, "ChActivityMask");
    else
        Object->ChActivityMask=MaskTable[ChLayoutIndex];
    Element_End0();

    IsType1CertifiedContent=ChLayoutIndex==14 && (Object->ChActivityMask==0xF || Object->ChActivityMask==0x2F || Object->ChActivityMask==0x802F);
}

/* Table 7-22 */
int File_DtsUhd::ExtractObjectMetadata(MD01* MD01, MDObject* Object,
                                     bool ObjStartFrameFlag, int ObjectId)
{
    Element_Begin1("ExtractObjectMetadata");
    if (ObjectId!=256)
        Skip_SB(                                                "ObjActiveFlag");
    if (ObjStartFrameFlag)
    {
        bool ChMaskObjectFlag=false, Object3DMetaDataPresent=false;
        Get_S1 (3, Object->RepType,                             "ObjRepresTypeIndex");
        switch (Object->RepType)
        {
            case REP_TYPE_BINAURAL:
            case REP_TYPE_CH_MASK_BASED:
            case REP_TYPE_MTRX2D_CH_MASK_BASED:
            case REP_TYPE_MTRX3D_CH_MASK_BASED:
                ChMaskObjectFlag=true;
                break;
            case REP_TYPE_3D_OBJECT_SINGLE_SRC_PER_WF:
            case REP_TYPE_3D_MONO_OBJECT_SINGLE_SRC_PER_WF:
                Object3DMetaDataPresent=true;
                break;
        }

        if (ChMaskObjectFlag)
        {
            if (ObjectId!=256)
            {
                bool ObjTypeDescrPresent;
                Skip_S1(3,                                      "ObjectImportanceLevel");
                Get_SB (ObjTypeDescrPresent,                    "ObjTypeDescrPresent");
                if (ObjTypeDescrPresent)
                {
                    bool TypeBitWidth;
                    Get_SB (TypeBitWidth,                       "TypeBitWidth");
                    Skip_S1(TypeBitWidth?3:5,                   "ObjTypeDescrIndex");
                }

                constexpr int8u Table1[4]={1, 4, 4, 8};
                constexpr int8u Table2[4]={3, 3, 4, 8};
                Skip_VR(Table1,                                 "ObjAudioChunkIndex");
                Skip_VR(Table2,                                 "ObjNaviWithinACIndex");

                /* Skip optional Loudness block. */
                bool PerObjLTLoudnessMDPresent;
                Get_SB (PerObjLTLoudnessMDPresent,              "PerObjLTLoudnessMDPresent");
                if (PerObjLTLoudnessMDPresent)
                    Skip_S1(8,                                  "PerObjLTLoudnessMD");

                /* Skip optional Object Interactive MD (Table 7-25). */
                bool ObjInteractiveFlag;
                Get_SB (ObjInteractiveFlag,                     "ObjInteractiveFlag");
                if (ObjInteractiveFlag && InteractObjLimitsPresent)
                {
                    bool ObjInterLimitsFlag;
                    Get_SB (ObjInterLimitsFlag,                 "ObjInterLimitsFlag");
                    if (ObjInterLimitsFlag)
                        Skip_S2(5+6*Object3DMetaDataPresent,    "ObjectInteractMD");
                }
            }
            ExtractChMaskParams(MD01, Object);
        }
    }

    /* Skip rest of object */
    Element_End0();
    return 0;
}

/* Table 7-4 */
int File_DtsUhd::ParseMD01(MD01 *MD01, int AuPresInd)
{
    if (AudPresParam[AuPresInd].Selectable)
    {
        if (SyncFrameFlag)
        {
            Element_Begin1("ExtractPresScalingParams");
            for (int i = 0; i<4; i++)  /* Table 7-5.  Scaling data. */
            {
                bool OutScalePresent;
                Get_SB (OutScalePresent,                        "OutScalePresent");
                if (OutScalePresent)
                    Skip_S1(5,                                  "OutScale");
            }
            Element_End0();
            Get_SB (MD01->MFDistrStaticMDPresent,               "MFDistrStaticMDPresent");
        }
        if (MD01->MFDistrStaticMDPresent && ExtractMultiFrameDistribStaticMD(MD01))
            return 1;
    }
    else
        MD01->MFDistrStaticMDPresent=false;

    /* Table 7-16: Object metadata. */
    if (SyncFrameFlag && !FullChannelBasedMixFlag)
    {
        bool MixStudioParamsPresent;
        Get_SB (MixStudioParamsPresent,                     "MixStudioParamsPresent");
        if (MixStudioParamsPresent)
            Skip_S2(11,                                     "MixStudioParams");
    }

    for (int32u i=0; i<MD01->NumObjects; i++)
    {
        int32u Id = MD01->ObjectList[i];
        if (!CheckIfMDIsSuitableforImplObjRenderer(MD01, Id))
            continue;

        MD01->Object[Id].PresIndex = AuPresInd;
        bool StartFlag=false;
        if (!MD01->Object[Id].Started)
        {
            if (Id!=256)
                Skip_SB(                                    "ObjStaticFlag");
            StartFlag=MD01->Object[Id].Started=true;
        }

        if ((Id<224||Id>255) && ExtractObjectMetadata(MD01, MD01->Object+Id, StartFlag, Id))
            return 1;

        break;
    }

    return 0;
}

/* Table 6-2 */
int File_DtsUhd::UnpackMDFrame()
{
    Element_Begin1("UnpackMDFrame");
    if (SyncFrameFlag) //Table 7-16: the object list is reset only in sync frames
        for (auto& MD01 : MD01List)
            for (auto& Object : MD01.Object)
                Object=MDObject();
    for (auto& MDChunk : MD_Chunks)
    {
        if (!MDChunk.MDChunkSize)
            continue;
        if (MDChunk.MDChunkCRCFlag && (Element_Offset+MDChunk.MDChunkSize>Element_Size || CheckCRC(Buffer+Buffer_Offset+(size_t)Element_Offset, MDChunk.MDChunkSize)))
        {
            Element_End0();
            return 1;
        }
        Element_Begin1("MDChunk");
        int64u End=Element_Offset+MDChunk.MDChunkSize;
        int8u MDChunkID;
        Get_B1 (MDChunkID,                                      "MDChunkID");
        switch (MDChunkID)
        {
            case 1 : UnpackMDFrame_1(MDChunkID); break;
        }
        if (End>Element_Offset)
            Skip_XX(End-Element_Offset,                        "(Unknown)");
        Element_End0();
    }

    Element_End0();
    return 0;
}

/* Table 6-2 */
void File_DtsUhd::UnpackMDFrame_1(int8u MDChunkID)
{
    BS_Begin();
    static constexpr int8u Table[4] = { 0, 2, 4, 4 };
    int32u AudPresIndex;
    Get_VR (Table, AudPresIndex,                                "AudPresIndex");
    if (AudPresIndex>255)
    {
        BS_End();
        return;
    }
    MD01* MD01=ChunkFindMD01(MDChunkID);
    if (MD01==nullptr)
        MD01=ChunkAppendMD01(MDChunkID);
    if (!MD01)
    {
        BS_End();
        return;
    }
    if (ExtractMDChunkObjIDList(MD01))
    {
        BS_End();
        return;
    }
    if (ParseMD01(MD01, AudPresIndex))
    {
        BS_End();
        return;
    }
    BS_End();
}

/** Parse the FTOC of a single DTS:X Profile 2 frame and compute the frame size.
    The frame must start at the first byte of the data buffer, and enough
    of the frame must be present to decode the majority of the FTOC.
    From Table 6-11 p52.  A sync frame must be provided.
*/
int File_DtsUhd::FTOC()
{
    int32u SyncWord;
    Get_B4 (SyncWord,                                           "SyncWord");
    SyncFrameFlag=SyncWord==DTSUHD_SYNCWORD;
    Element_Info1C(SyncFrameFlag, "Key frame");
    BS_Begin();
    static constexpr int8u Table[4]={5, 8, 10, 12};
    Get_VR (Table, FTOCPayloadinBytes,                          "FTOCPayloadinBytes");
    FTOCPayloadinBytes++;
    if (FTOCPayloadinBytes<=4 || FTOCPayloadinBytes>FrameSize)
    {
        BS_End();
        return DTSUHD_INCOMPLETE;  //Data buffer does not contain entire FTOC
    }
    if (ExtractStreamParams())
    {
        BS_End();
        return DTSUHD_INVALID_FRAME;
    }
    if (ResolveAudPresParams())
    {
        BS_End();
        return DTSUHD_INVALID_FRAME;
    }
    if (ExtractChunkNaviData())  //AudioChunkTypes and payload sizes.
    {
        BS_End();
        return DTSUHD_INVALID_FRAME;
    }
    size_t CRC_Size=(SyncFrameFlag || !FullChannelBasedMixFlag)?2:0;
    int64u BitPos_CRC=((int64u)FTOCPayloadinBytes-CRC_Size)*8;
    if (Element_Size*8-Data_BS_Remain()<BitPos_CRC)
        ExtractPBRSmoothParams();
    else if (SyncFrameFlag)
        VBRSmoothingBufferEnabled=false; //Some streams have no room before the CRC for the smoothing flag, then not present

    //Reserved fields and byte alignment (Table 6-27), up to the CRC
    int64u BitPos=Element_Size*8-Data_BS_Remain();
    if (BitPos>BitPos_CRC)
    {
        BS_End();
        return DTSUHD_INVALID_FRAME;
    }
    if (BitPos<BitPos_CRC)
        Skip_BS((size_t)(BitPos_CRC-BitPos),                    "Reserved/Padding");
    BS_End();
    if (CRC_Size)
        Skip_B2(                                                "CRC16");

    //At this point in the parsing, we can calculate the size of the frame.
    if (FrameSize<FTOCPayloadinBytes+ChunkBytes)
        return DTSUHD_INCOMPLETE;
    FrameSize=FTOCPayloadinBytes+ChunkBytes;

    return DTSUHD_OK;
}

/** Parse a single DTS:X Profile 2 frame. */
int File_DtsUhd::Frame()
{
    auto Result=FTOC();
    if (Result!=DTSUHD_OK)
        return Result;
    if (UnpackMDFrame() || !Element_IsOK())
        return DTSUHD_INVALID_FRAME;
    UpdateDescriptor();

    return DTSUHD_OK;
}

const int32u FrequencyCodeTable[2]={44100, 48000};
const char* RepresentationTypeTable[8]=
{
    "Channel Mask Based Representation",
    "Matrix 2D Channel Mask Based Representation",
    "Matrix 3D Channel Mask Based Representation",
    "Binaurally Processed Audio Representation",
    "Ambisonic Representation",
    "Audio Tracks with Mixing Matrix Representation",
    "3D Object with One 3D Source Per Waveform Representation",
    "Mono 3D Object with Multiple 3D Sources Per Waveform Representation",
};

//---------------------------------------------------------------------------
struct DTSUHD_ChannelMaskInfo DTSUHD_DecodeChannelMask(int32u ChannelMask)
{
    DTSUHD_ChannelMaskInfo Info={};

    // ETSI TS 103 491 V1.2.1 Table C-4: Speaker Labels for ChannelMask
    if (ChannelMask)
    {
        if (ChannelMask & 0x00001803)
        {
            Info.ChannelPositionsText+=", Front:";
            if (ChannelMask & 0x00000002)
            {
                Info.ChannelLayoutText+=" L";
                Info.ChannelPositionsText+=" L";
                Info.CountFront++;
            }
            if (ChannelMask & 0x00000800)
                Info.ChannelPositionsText+=" Lc"; //Channel layout and count with the other Lc/Rc code
            if (ChannelMask & 0x00000001)
            {
                Info.ChannelLayoutText+=" C";
                Info.ChannelPositionsText+=" C";
                Info.CountFront++;
            }
            if (ChannelMask & 0x00001000)
                Info.ChannelPositionsText+=" Rc";
            if (ChannelMask & 0x00000004)
            {
                Info.ChannelLayoutText+=" R";
                Info.ChannelPositionsText+=" R";
                Info.CountFront++;
            }
        }

        if (ChannelMask & 0x00000020)
            Info.ChannelLayoutText+=" LFE";
        if (ChannelMask & 0x00010000)
            Info.ChannelLayoutText+=" LFE2";

        if (ChannelMask & 0x00000618)
        {
            Info.ChannelPositionsText+=", Side:";
            if (ChannelMask & 0x00000008)
            {
                Info.ChannelLayoutText+=" Ls";
                Info.ChannelPositionsText+=" L";
                Info.CountSide++;
            }
            if (ChannelMask & 0x00000010)
            {
                Info.ChannelLayoutText+=" Rs";
                Info.ChannelPositionsText+=" R";
                Info.CountSide++;
            }
            if (ChannelMask & 0x00000200)
            {
                Info.ChannelLayoutText+=" Lss";
                Info.ChannelPositionsText+=" L";
                Info.CountSide++;
            }
            if (ChannelMask & 0x00000400)
            {
                Info.ChannelLayoutText+=" Rss";
                Info.ChannelPositionsText+=" R";
                Info.CountSide++;
            }
        }

        if (ChannelMask & 0x000001C0)
        {
            Info.ChannelPositionsText+=", Back:";
            if (ChannelMask & 0x00000080)
            {
                Info.ChannelLayoutText+=" Lsr";
                Info.ChannelPositionsText+=" L";
                Info.CountRear++;
            }
            if (ChannelMask & 0x00000040)
            {
                Info.ChannelLayoutText+=" Cs";
                Info.ChannelPositionsText+=" C";
                Info.CountRear++;
            }
            if (ChannelMask & 0x00000100)
            {
                Info.ChannelLayoutText+=" Rsr";
                Info.ChannelPositionsText+=" R";
                Info.CountRear++;
            }
        }

        if (ChannelMask & 0x0E000000)
        {
            Info.ChannelPositionsText+=", LowFront:";
            if (ChannelMask & 0x04000000)
            {
                Info.ChannelLayoutText+=" Lb";
                Info.ChannelPositionsText+=" L";
                Info.CountLows++;
            }
            if (ChannelMask & 0x02000000)
            {
                Info.ChannelLayoutText+=" Cb";
                Info.ChannelPositionsText+=" C";
                Info.CountLows++;
            }
            if (ChannelMask & 0x08000000)
            {
                Info.ChannelLayoutText+=" Rb";
                Info.ChannelPositionsText+=" R";
                Info.CountLows++;
            }
        }

        if (ChannelMask & 0x3000E000)
        {
            Info.ChannelPositionsText+=", High:";
            if (ChannelMask & 0x00002000)
            {
                Info.ChannelLayoutText+=" Lh";
                Info.ChannelPositionsText+=" L";
                Info.CountHeights++;
            }
            if (ChannelMask & 0x00004000)
            {
                Info.ChannelLayoutText+=" Ch";
                Info.ChannelPositionsText+=" C";
                Info.CountHeights++;
            }
            if (ChannelMask & 0x00008000)
            {
                Info.ChannelLayoutText+=" Rh";
                Info.ChannelPositionsText+=" R";
                Info.CountHeights++;
            }
            if (ChannelMask & 0x10000000)
                Info.ChannelPositionsText+=" L"; //Ltf, channel layout and count with the other Ltf/Rtf code
            if (ChannelMask & 0x20000000)
                Info.ChannelPositionsText+=" R"; //Rtf
        }

        if (ChannelMask & 0x00060000)
        {
            Info.ChannelPositionsText+=", Wide:";
            if (ChannelMask & 0x00020000)
            {
                Info.ChannelLayoutText+=" Lw";
                Info.ChannelPositionsText+=" L";
                Info.CountSide++; //Between front and side
            }
            if (ChannelMask & 0x00040000)
            {
                Info.ChannelLayoutText+=" Rw";
                Info.ChannelPositionsText+=" R";
                Info.CountSide++;
            }
        }

        if (ChannelMask & 0x10000000)
        {
            Info.ChannelLayoutText+=" Ltf"; //In the high channel positions
            Info.CountHeights++;
        }
        if (ChannelMask & 0x20000000)
        {
            Info.ChannelLayoutText+=" Rtf";
            Info.CountHeights++;
        }

        if (ChannelMask & 0x00080000)
        {
            Info.ChannelPositionsText+=", TopCtrSrrd";
            Info.ChannelLayoutText+=" Oh";
            Info.CountHeights++;
        }

        if (ChannelMask & 0x00000800)
        {
            Info.ChannelLayoutText+=" Lc"; //In the front channel positions
            Info.CountFront++;
        }
        if (ChannelMask & 0x00001000)
        {
            Info.ChannelLayoutText+=" Rc";
            Info.CountFront++;
        }

        if (ChannelMask & 0x40000000)
        {
            Info.ChannelLayoutText+=" Ltr"; //In the high rear channel positions
            Info.CountHeights++;
        }
        if (ChannelMask & 0x80000000)
        {
            Info.ChannelLayoutText+=" Rtr";
            Info.CountHeights++;
        }

        if (ChannelMask & 0x00300000)
        {
            Info.ChannelPositionsText+=", HiSide:";
            if (ChannelMask & 0x00100000)
            {
                Info.ChannelLayoutText+=" Lhs";
                Info.ChannelPositionsText+=" L";
                Info.CountHeights++;
            }
            if (ChannelMask & 0x00200000)
            {
                Info.ChannelLayoutText+=" Rhs";
                Info.ChannelPositionsText+=" R";
                Info.CountHeights++;
            }
        }

        if (ChannelMask & 0xC1C00000)
        {
            Info.ChannelPositionsText+=", HiRear:";
            if (ChannelMask & 0x00800000)
            {
                Info.ChannelLayoutText+=" Lhr";
                Info.ChannelPositionsText+=" L";
                Info.CountHeights++;
            }
            if (ChannelMask & 0x00400000)
            {
                Info.ChannelLayoutText+=" Chr";
                Info.ChannelPositionsText+=" C";
                Info.CountHeights++;
            }
            if (ChannelMask & 0x01000000)
            {
                Info.ChannelLayoutText+=" Rhr";
                Info.ChannelPositionsText+=" R";
                Info.CountHeights++;
            }
            if (ChannelMask & 0x40000000)
                Info.ChannelPositionsText+=" L"; //Ltr, channel layout and count with the other Ltr/Rtr code
            if (ChannelMask & 0x80000000)
                Info.ChannelPositionsText+=" R"; //Rtr
        }

        if (ChannelMask & 0x00000020)
        {
            Info.ChannelPositionsText+=", LFE";
            Info.CountLFE++;
        }
        if (ChannelMask & 0x00010000)
        {
            Info.ChannelPositionsText+=", LFE2";
            Info.CountLFE++;
        }

        Info.ChannelLayoutText.erase(0, 1);
        Info.ChannelPositionsText.erase(0, 2);
        Info.ChannelPositions2Text = std::to_string(Info.CountFront) + "/" +
                std::to_string(Info.CountSide) + "/" +
                std::to_string(Info.CountRear);
        if (Info.CountLFE || Info.CountHeights || Info.CountLows)
            Info.ChannelPositions2Text+="." + std::to_string(Info.CountLFE);
        if (Info.CountHeights || Info.CountLows)
            Info.ChannelPositions2Text+="." + std::to_string(Info.CountHeights);
        if (Info.CountLows)
            Info.ChannelPositions2Text+="." + std::to_string(Info.CountLows);
    }

    Info.ChannelCount=Info.CountFront+Info.CountSide+Info.CountRear+Info.CountLFE+Info.CountHeights+Info.CountLows;

    return Info;
}

bool File_DtsUhd::CheckCurrentFrame()
{
    //Read length of CRC'd frame data and perform CRC check
    #if MEDIAINFO_TRACE
    auto Trace_Activated_Sav=Trace_Activated;
    Trace_Activated=false; // Do not show trace while trying to sync
    #endif
    constexpr int8u VbitsPayload[4]={5, 8, 10, 12}; //varbits decode table
    bool SyncFrame=CC4(Buffer+Buffer_Offset)==DTSUHD_SYNCWORD;
    Buffer_Offset+=4; // SyncWord
    Element_Size=Buffer_Size-Buffer_Offset;
    BS_Begin();
    int32u FtocSize;
    Get_VR(VbitsPayload, FtocSize,                              "FTOCPayloadinBytes");
    FtocSize++;
    if (SyncFrame)
        Get_SB(FullChannelBasedMixFlag,                         "FullChannelBasedMixFlag");
    BS_End();
    #if MEDIAINFO_TRACE
    Trace_Activated=Trace_Activated_Sav;
    #endif
    Buffer_Offset-=4; // SyncWord
    Element_Offset=0; // Reset BitStream parser
    if (FtocSize>Buffer_Size-Buffer_Offset)
        return false;
    bool HasCRC=SyncFrame||!FullChannelBasedMixFlag;
    return !HasCRC || CheckCRC(Buffer+Buffer_Offset, FtocSize)==0;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_DtsUhd::File_DtsUhd()
:File_Dts_Common()
{
    //Configuration
    ParserName="DtsUhd";
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_Dts;
        StreamIDs_Width[0]=0;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(8); //Stream
    #endif //MEDIAINFO_TRACE
    IsType1CertifiedContent=false;
    VBRSmoothingBufferEnabled=false;
    LongTermLoudnessIndex=(int8u)-1;
    MustSynchronize=true;
    Buffer_TotalBytes_FirstSynched_Max=64*1024;
    PTS_DTS_Needed=true;
    StreamSource=IsStream;
}

//---------------------------------------------------------------------------
void File_DtsUhd::Streams_Fill()
{
    DTSUHD_ChannelMaskInfo ChannelMaskInfo = DTSUHD_DecodeChannelMask(FrameDescriptor.ChannelMask);
    float32 BitRate_Max=0;
    if (FrameDuration && Retrieve_IsEmpty(Stream_Audio, 0, Audio_BitRate_Maximum)) // Only if not provided by header
    {
        int32u MaxPayload=2048<<FrameDescriptor.MaxPayloadCode;
        BitRate_Max = 8.0f * MaxPayload * ClockRateInHz / FrameDuration; //FrameDuration is in periods of the clock rate
    }
    std::string AudioCodec="dtsx", CommercialString="DTS:X P2";
    AudioCodec.back()+=FrameDescriptor.DecoderProfileCode > 0;
    CommercialString.back()+=FrameDescriptor.DecoderProfileCode;
    if (IsType1CertifiedContent)
        CommercialString+=" with IMAX Enhanced";

    Fill(Stream_General, 0, General_Format, "DTS-UHD");
    Fill(Stream_General, 0, General_OverallBitRate_Mode, "VBR");

    Stream_Prepare(Stream_Audio);
    if (BitRate_Max)
        Fill(Stream_Audio, 0, Audio_BitRate_Maximum, BitRate_Max, 0, true);
    Fill(Stream_Audio, 0, Audio_BitRate_Mode, "VBR", Unlimited, true, true);
    Fill(Stream_Audio, 0, Audio_Codec, AudioCodec);
    Fill(Stream_Audio, 0, Audio_Format, "DTS-UHD");
    Fill(Stream_Audio, 0, Audio_Format_Commercial_IfAny, CommercialString);
    Fill(Stream_Audio, 0, Audio_Format_Profile, FrameDescriptor.DecoderProfileCode + 2);
    Fill(Stream_Audio, 0, Audio_Format_Settings, RepresentationTypeTable[FrameDescriptor.RepType]);
    if (IsType1CertifiedContent)
        Fill(Stream_Audio, 0, Audio_Format_Settings, "T1-CC");
    Fill(Stream_Audio, 0, Audio_SamplesPerFrame, FrameDescriptor.SampleCount, 10, true);
    if (SampleRate)
        Fill(Stream_Audio, 0, Audio_SamplingRate, SampleRate);

    if (LongTermLoudnessIndex<64)
    {
        Fill(Stream_Audio, 0, "Loudness", "Yes", Unlimited, true, true);
        Fill_Measure(Stream_Audio, 0, "Loudness LongTermLoudness", Ztring::ToZtring(LongTermLoudnessMeasure[LongTermLoudnessIndex], 2), __T(" LKFS"));
    }

    if (FrameDescriptor.ChannelMask)
    {
        Fill(Stream_Audio, 0, Audio_Channel_s_, ChannelMaskInfo.ChannelCount);
        Fill(Stream_Audio, 0, Audio_ChannelLayout, ChannelMaskInfo.ChannelLayoutText);
        Fill(Stream_Audio, 0, Audio_ChannelPositions, ChannelMaskInfo.ChannelPositionsText);
        Fill(Stream_Audio, 0, Audio_ChannelPositions_String2, ChannelMaskInfo.ChannelPositions2Text);
    }
}

//---------------------------------------------------------------------------
bool File_DtsUhd::Synchronize()
{
    while (Buffer_Offset+4<=Buffer_Size)
    {
        if (!FrameSynchPoint_Test(false))
            return false; //Need more data
        if (Synched)
            break;
        Buffer_Offset++;
    }

    return true;
}

//---------------------------------------------------------------------------
bool File_DtsUhd::Synched_Test()
{
     //Quick test of synchro
    if (!FrameSynchPoint_Test(true))
        return false; //Need more data
    if (!Synched)
    {
        if (Stream_Offset_Max!=(int64u)-1 && File_Offset+Buffer_Offset==Stream_Offset_Max && File_Size!=(int64u)-1)
            Synched=true; // It is the file footer
        return true;
    }

    //We continue
    return true;
}

//---------------------------------------------------------------------------
void File_DtsUhd::Read_Buffer_Unsynched()
{
    FrameInfo=frame_info();
}

//---------------------------------------------------------------------------
void File_DtsUhd::Header_Parse()
{
    if (!IsSub)
    {
        //Frame size from the FTOC (Table 6-11), the sync word found by the synchronization may be inside the chunks
        //The FTOC is parsed again with the frame
        #if MEDIAINFO_TRACE
            auto Trace_Activated_Sav=Trace_Activated;
            Trace_Activated=false;
        #endif
        auto FrameSize_Sav=FrameSize;
        FrameSize=(int32u)Element_Size;
        auto Result=FTOC();
        #if MEDIAINFO_TRACE
            Trace_Activated=Trace_Activated_Sav;
        #endif
        Element_Offset=0;
        if (Result!=DTSUHD_OK)
        {
            FrameSize=FrameSize_Sav;
            if (Result==DTSUHD_INCOMPLETE && File_Offset+Buffer_Size<File_Size)
            {
                Element_WaitForMoreData();
                return;
            }
        }
    }

    Header_Fill_Size(FrameSize);
}

//---------------------------------------------------------------------------
void File_DtsUhd::Data_Parse()
{
    Element_Name("Frame");
    Element_Info1(Frame_Count);
    if (Frame()!=DTSUHD_OK)
        Trusted_IsNot("Parsing issue");
    for (const auto& Audio_Chunk : Audio_Chunks)
        Skip_XX(Audio_Chunk.AudioChunkSize,                     "AudioChunk");
    Skip_XX(Element_Size-Element_Offset,                        "(Unknown)");

    FILLING_BEGIN();
        if (!Status[IsAccepted])
            Accept("DTS-UHD");
        Frame_Count++;
        if (Frame_Count>=Frame_Count_Valid)
        {
            Fill("DTS-UHD");

            //No more need data
            if (!IsSub && Config->ParseSpeed<1.0)
            {
                if (Stream_Offset_Max!=(int64u)-1)
                    GoTo(Stream_Offset_Max);
                else
                    Finish("DTS");
            }
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
bool File_DtsUhd::FrameSynchPoint_Test(bool AcceptNonSync)
{
    if (Buffer_Offset+16>Buffer_Size)
        return false; //Must wait for more data

    int32u SyncWord=CC4(Buffer+Buffer_Offset);
    if (SyncWord!=DTSUHD_SYNCWORD && (!AcceptNonSync || SyncWord!=DTSUHD_NONSYNCWORD))
    {
        Synched=false;
        return true; //Not a syncpoint, done
    }

    Synched=CheckCurrentFrame();

    if (Synched)
    {
        FrameSize=4;
        if (IsSub)
        {
            FrameSize+=Element_Size;
            return true; // We trust the container enough
        }
        while (Buffer_Offset+FrameSize+4<=Buffer_Size)
        {
            int32u SyncWord=CC4(Buffer+Buffer_Offset+FrameSize);
            if (SyncWord==DTSUHD_SYNCWORD||SyncWord==DTSUHD_NONSYNCWORD)
            {
                Buffer_Offset+=FrameSize;
                bool IsOk=CheckCurrentFrame();
                Buffer_Offset-=FrameSize;
                if (IsOk)
                    return true;
            }
            FrameSize++;
        }
    }

    return false; //Must wait for more data
}

//---------------------------------------------------------------------------
} //NameSpace

#endif //MEDIAINFO_DTSUHD_YES
