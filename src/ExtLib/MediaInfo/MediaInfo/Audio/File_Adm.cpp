/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

 // audioProgramme
 // - audioContent
 // - - audioObject
 // - - - audioPackFormat
 // - - - - audioChannelFormat
 // - - - audioTrackUID
 // - - - - audioChannelFormat +
 // - - - - audioPackFormat
 // - - - - - audioChannelFormat +
 // - - - - audioTrackFormat
 // - - - - - audioStreamFormat
 // - - - - - - audioChannelFormat +
 // - - - - - - audioPackFormat +
 // - - - - - - audioTrackFormat +
 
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
#if defined(MEDIAINFO_ADM_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Audio/File_Adm.h"
#include "ThirdParty/TimeCode/TimeCode.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "ThirdParty/tfsxml/tfsxml.h"
#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
using namespace ZenLib;
using namespace std;
#if (__cplusplus > 202002L || (defined(_MSC_VER) && _MSC_VER >= 1910 && _MSVC_LANG > 202002L)) && defined(__cpp_lib_constexpr_bitset)
    #define constexpr_bitset constexpr
#else
    #define constexpr_bitset
#endif
#if __cplusplus >= 202002L || (defined(_MSC_VER) && _MSC_VER >= 1910 && _MSVC_LANG >= 202002L)
#else
    #define consteval constexpr
#endif
#if  __cplusplus >= 201703 || _MSC_VER >= 1900
#else
    template <typename T, size_t N>
    inline constexpr size_t size(const T(&)[N]) noexcept { return N; }
#endif
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

#define IncoherencyMessage "Incoherency between enums and message strings"

#if MEDIAINFO_CONFORMANCE
static const char* ADM_Atmos_1_0 = "Dolby Atmos Master ADM Profile v1.0";
static const char* ADM_Atmos_1_1 = "Dolby Atmos Master ADM Profile v1.1";
static const char* ADM_AdvSSE_1 = "AdvSS Emission v1";
static const char* ADM_DolbyE_1_2 = "Dolby E Profile for emission v1.2";
static const char* ADM_Ebu3392 = "EBU Tech 3392";
static const char* ADM_Ebu3393 = "EBU Tech 3393";

static const uint8_t Version_Max = 3;
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
static const char Hex2String_List[16] = {'0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'};
static string Hex2String(int Value, size_t Size)
{
    string Result;
    Result.resize(Size);
    for (int i = (int)Size - 1; i >= 0; i--) {
        Result[i] = Hex2String_List[Value & 0xF];
        Value >>= 4;
    }
    return Result;
}

static char* strnstr(const char* Str, size_t Size, const char* ToSearch)
{
    size_t ToSearch_Size = strlen(ToSearch);
    if (ToSearch_Size == 0)
        return (char *)Str;

    if (ToSearch_Size > Size)
        return NULL;

    const char* LastPos = (const char *)Str + Size - ToSearch_Size;
    for (const char* Start = Str; Start <= LastPos; Start++)
        if (Start[0] == ToSearch[0] && !memcmp((const void*)&Start[1], (const void*)&ToSearch[1], ToSearch_Size - 1))
            return (char*)Start;

    return NULL;
}

//---------------------------------------------------------------------------
static const char* profile_names[]=
{
    "profileName",
    "profileVersion",
    "profileID",
    "levelID",
};
static const int profile_names_size=(int)sizeof(profile_names)/sizeof(const char*);
static const char* profile_names_InternalID[profile_names_size]=
{
    "Format",
    "Version",
    "Profile",
    "Level",
};
struct profile_info
{
    string Strings[4];
    string profile_info_build(size_t Max=profile_names_size)
    {
        bool HasParenthsis=false;
        string ToReturn;
        bool IsMpegH = Strings[0] == "MPEG-H";
        for (size_t i=0; i<Max; i++)
        {
            if (!Strings[i].empty())
            {
                if (!ToReturn.empty())
                {
                    if (i==1)
                        ToReturn+=", Version ";
                }
                if (i>=2 && IsMpegH)
                {
                    if (!HasParenthsis)
                    {
                        ToReturn+=' ';
                        ToReturn+='(';
                        HasParenthsis=true;
                    }
                    else
                    {
                        ToReturn+=',';
                        ToReturn+=' ';
                    }
                }
                if (i>=2)
                {
                    if (IsMpegH)
                    {
                        ToReturn+=profile_names[i];
                        ToReturn+='=';
                    }
                    else
                    {
                        ToReturn+=',';
                        ToReturn+=' ';
                        ToReturn+=profile_names_InternalID[i];
                        ToReturn+=' ';
                    }
                }
                ToReturn+=Strings[i];
            }
        }
        if (HasParenthsis)
            ToReturn+=')';
        return ToReturn;
    }
};

static bool IsHexaDigit(char Value)
{
    return (Value >= '0' && Value <= '9')
        || (Value >= 'A' && Value <= 'F')
        || (Value >= 'a' && Value <= 'f');
}

static bool IsHexaDigit(const string& Value, size_t pos, size_t len)
{
    len += pos;
    for (; pos < len; pos++) {
        if (!IsHexaDigit(Value[pos]))
            return false;
    }
    return true;
}

enum check_flags_items {
    Count0,
    Count1,
    Count2,
    CountReserved,
    Atmos0,
    Atmos1,
    Atmos2,
    AtmosReserved,
    AdvSSE0,
    AdvSSE1,
    AdvSSE2,
    AdvSSEReserved,
    DolbyE0,
    DolbyE1,
    DolbyE2,
    DolbyE2Reserved,
    Version_Max0,
    Version_Max1,
    Version_Max2,
    Version_MaxReserved,
    Version_Min0,
    Version_Min1,
    Version_Min3,
    Version_MinReserved,
    flags_Max
};
auto Info_Flag_Max = Version_Max0 >> 2;
class check_flags : public bitset<flags_Max> {
public:
    consteval check_flags(unsigned long val) : bitset(val) {}
    consteval check_flags(unsigned long min, unsigned long max,
                         unsigned long Flag_Count0, unsigned long Flag_Count1, unsigned long Flag_Count2,
                          unsigned long Flag_Atmos0, unsigned long Flag_Atmos1, unsigned long Flag_Atmos2,
                          unsigned long Flag_AdvSSE0, unsigned long Flag_AdvSSE1, unsigned long Flag_AdvSSE2,
                          unsigned long Flag_DolbyE0 = 1, unsigned long Flag_DolbyE1 = 1, unsigned long Flag_DolbyE2 = 1,
                          unsigned long = 1)
    : check_flags(((Flag_Count0) << Count0)
                | ((Flag_Count1) << Count1)
                | ((Flag_Count2) << Count2)
                | ((Flag_Atmos0 | !Flag_Count0) << Atmos0)
                | ((Flag_Atmos1 | !Flag_Count1) << Atmos1)
                | ((Flag_Atmos2 | !Flag_Count2) << Atmos2)
                | ((Flag_AdvSSE0 | !Flag_Count0) << AdvSSE0)
                | ((Flag_AdvSSE1 | !Flag_Count1) << AdvSSE1)
                | ((Flag_AdvSSE2 | !Flag_Count2) << AdvSSE2)
                | ((Flag_DolbyE0 | !Flag_Count0 | !Flag_AdvSSE0) << DolbyE0)
                | ((Flag_DolbyE1 | !Flag_Count1 | !Flag_AdvSSE1) << DolbyE1)
                | ((Flag_DolbyE2 | !Flag_Count2 | !Flag_AdvSSE2) << DolbyE2)
                | (min << Version_Min0)
                | (max << Version_Max0)
                ) {}
};

struct attribute_item {
    const char*         Name;
    check_flags         Flags;
    unsigned long       Min() const {
        return (Flags.to_ulong() >> Version_Min0);
    }
    unsigned long       Max() const {
        return (Flags.to_ulong() >> Version_Max0) & 0x7;
    }
};
typedef attribute_item attribute_items[];

struct element_item {
    const char* const   Name;
    const check_flags   Flags;
    const uint8_t       LinkedItem;
    constexpr element_item(const char* const Name, const check_flags Flags, const uint8_t LinkedItem = 0)
        : Name(Name), Flags(Flags), LinkedItem(LinkedItem) {}
    constexpr_bitset unsigned long Min() const noexcept {
        return (Flags.to_ulong() >> Version_Min0);
    }
    constexpr_bitset unsigned long Max() const noexcept {
        return (Flags.to_ulong() >> Version_Max0) & 0x7;
    }
};
typedef element_item element_items[];

enum item {
    item_root,
    item_audioFormatExtended,
    item_audioProgramme,
    item_audioContent,
    item_audioObject,
    item_audioPackFormat,
    item_audioChannelFormat,
    item_audioTrackUID,
    item_audioTrackFormat,
    item_audioStreamFormat,
    item_profileList,
    item_tagList,
    item_frameHeader,
    item_frameFormat,
    item_transportTrackFormat,
    item_audioTrack,
    item_changedIDs,
    item_audioProgrammeLabel,
    item_loudnessMetadata,
    item_renderer,
    item_audioProgrammeReferenceScreen,
    item_screenCentrePosition,
    item_screenWidth,
    item_authoringInformation,
    item_referenceLayout,
    item_audioContentLabel,
    item_dialogue,
    item_audioObjectLabel,
    item_audioComplementaryObjectGroupLabel,
    item_audioObjectInteraction,
    item_gainInteractionRange,
    item_positionInteractionRange,
    item_audioBlockFormat,
    item_gain,
    item_headphoneVirtualise,
    item_position,
    item_positionOffset,
    item_channelLock,
    item_objectDivergence,
    item_jumpPosition,
    item_zoneExclusion,
    item_zone,
    item_matrix,
    item_coefficient,
    item_alternativeValueSet,
    item_frequency,
    item_profile,
    item_tagGroup,
    item_tag,
    item_profileList_audioFormatExtended,
    item_profileList_frameHeader,
    item_profile_audioFormatExtended,
    item_profile_frameHeader,
    item_dbmd,
    item_metadataSegment,
    item_dolbyE,
    item_ac3Program,
    item_encodeParameters,
    item_programInfo,
    item_langCode,
    item_audioProdInfo,
    item_extBsi1e,
    item_extBsi2e,
    item_compr1,
    item_dynRng1,
    item_Max
};

enum root_Attribute {
    root_version,
    root_Attribute_Max
};

enum root_Element {
    root_frameHeader,
    root_audioFormatExtended,
    root_Element_Max
};

enum audioFormatExtended_Attribute {
    audioFormatExtended_Attribute_Max
};

enum audioFormatExtended_Element {
    audioFormatExtended_audioProgramme,
    audioFormatExtended_audioContent,
    audioFormatExtended_audioObject,
    audioFormatExtended_audioPackFormat,
    audioFormatExtended_audioChannelFormat,
    audioFormatExtended_audioTrackUID,
    audioFormatExtended_audioTrackFormat,
    audioFormatExtended_audioStreamFormat,
    audioFormatExtended_profileList,
    audioFormatExtended_tagList,
    audioFormatExtended_Element_Max
};

enum audioProgramme_Attribute {
    audioProgramme_audioProgrammeID,
    audioProgramme_audioProgrammeName,
    audioProgramme_audioProgrammeLanguage,
    audioProgramme_start,
    audioProgramme_end,
    audioProgramme_typeLabel,
    audioProgramme_typeDefinition,
    audioProgramme_typeLink,
    audioProgramme_typeLanguage,
    audioProgramme_formatLabel,
    audioProgramme_formatDefinition,
    audioProgramme_formatLink,
    audioProgramme_formatLanguage,
    audioProgramme_maxDuckingDepth,
    audioProgramme_Attribute_Max
};

enum audioProgramme_Element {
    audioProgramme_audioProgrammeLabel,
    audioProgramme_audioContentIDRef,
    audioProgramme_loudnessMetadata,
    audioProgramme_audioProgrammeReferenceScreen,
    audioProgramme_authoringInformation,
    audioProgramme_alternativeValueSetIDRef,
    audioProgramme_Element_Max
};

enum audioContent_Attribute {
    audioContent_audioContentID,
    audioContent_audioContentName,
    audioContent_audioContentLanguage,
    audioContent_typeLabel,
    audioContent_Attribute_Max
};

enum audioContent_Element {
    audioContent_audioContentLabel,
    audioContent_audioObjectIDRef,
    audioContent_loudnessMetadata,
    audioContent_dialogue,
    audioContent_alternativeValueSetIDRef,
    audioContent_Element_Max
};

enum audioObject_Attribute {
    audioObject_audioObjectID,
    audioObject_audioObjectName,
    audioObject_start,
    audioObject_startTime,
    audioObject_duration,
    audioObject_dialogue,
    audioObject_importance,
    audioObject_interact,
    audioObject_disableDucking,
    audioObject_typeLabel,
    audioObject_Attribute_Max
};

enum audioObject_Element {
    audioObject_audioPackFormatIDRef,
    audioObject_audioObjectIDRef,
    audioObject_audioObjectLabel,
    audioObject_audioComplementaryObjectGroupLabel,
    audioObject_audioComplementaryObjectIDRef,
    audioObject_audioTrackUIDRef,
    audioObject_audioObjectInteraction,
    audioObject_gain,
    audioObject_headLocked,
    audioObject_positionOffset,
    audioObject_mute,
    audioObject_alternativeValueSet,
    audioObject_Element_Max
};

enum audioPackFormat_Attribute {
    audioPackFormat_audioPackFormatID,
    audioPackFormat_audioPackFormatName,
    audioPackFormat_typeDefinition,
    audioPackFormat_typeLabel,
    audioPackFormat_typeLink,
    audioPackFormat_typeLanguage,
    audioPackFormat_importance,
    audioPackFormat_Attribute_Max
};

enum audioPackFormat_Element {
    audioPackFormat_audioChannelFormatIDRef,
    audioPackFormat_audioPackFormatIDRef,
    audioPackFormat_absoluteDistance,
    audioPackFormat_encodePackFormatIDRef,
    audioPackFormat_decodePackFormatIDRef,
    audioPackFormat_inputPackFormatIDRef,
    audioPackFormat_outputPackFormatIDRef,
    audioPackFormat_normalization,
    audioPackFormat_nfcRefDist,
    audioPackFormat_screenRef,
    audioPackFormat_Element_Max
};

enum audioChannelFormat_Attribute {
    audioChannelFormat_audioChannelFormatID,
    audioChannelFormat_audioChannelFormatName,
    audioChannelFormat_typeDefinition,
    audioChannelFormat_typeLabel,
    audioChannelFormat_typeLink,
    audioChannelFormat_typeLanguage,
    audioChannelFormat_Attribute_Max
};

enum audioChannelFormat_Element {
    audioChannelFormat_audioBlockFormat,
    audioChannelFormat_frequency,
    audioChannelFormat_Element_Max
};

enum audioTrackUID_Attribute {
    audioTrackUID_UID,
    audioTrackUID_sampleRate,
    audioTrackUID_bitDepth,
    audioTrackUID_typeLabel,
    audioTrackUID_Attribute_Max
};

enum audioTrackUID_Element {
    audioTrackUID_audioMXFLookUp,
    audioTrackUID_audioTrackFormatIDRef,
    audioTrackUID_audioChannelFormatIDRef,
    audioTrackUID_audioPackFormatIDRef,
    audioTrackUID_Element_Max
};

enum audioTrackFormat_Attribute {
    audioTrackFormat_audioTrackFormatID,
    audioTrackFormat_audioTrackFormatName,
    audioTrackFormat_typeDefinition,
    audioTrackFormat_typeLabel,
    audioTrackFormat_formatLabel,
    audioTrackFormat_formatDefinition,
    audioTrackFormat_formatLink,
    audioTrackFormat_formatLanguage,
    audioTrackFormat_Attribute_Max
};

enum audioTrackFormat_Element {
    audioTrackFormat_audioStreamFormatIDRef,
    audioTrackFormat_Element_Max
};

enum audioStreamFormat_Attribute {
    audioStreamFormat_audioStreamFormatID,
    audioStreamFormat_audioStreamFormatName,
    audioStreamFormat_typeLabel,
    audioStreamFormat_typeDefinition,
    audioStreamFormat_formatLabel,
    audioStreamFormat_formatDefinition,
    audioStreamFormat_formatLink,
    audioStreamFormat_formatLanguage,
    audioStreamFormat_Attribute_Max
};

enum audioStreamFormat_Element {
    audioStreamFormat_audioChannelFormatIDRef,
    audioStreamFormat_audioPackFormatIDRef,
    audioStreamFormat_audioTrackFormatIDRef,
    audioStreamFormat_Element_Max
};

enum profileList_Attribute {
    profileList_Attribute_Max
};

enum profileList_Element {
    profileList_profile,
    profileList_Element_Max
};

enum profileList_audioFormatExtended_Attribute {
    profileList_audioFormatExtended_Attribute_Max
};

enum profileList_audioFormatExtended_Element {
    profileList_audioFormatExtended_profile,
    profileList_audioFormatExtended_Element_Max
};

enum profileList_frameHeader_Attribute {
    profileList_frameHeader_Attribute_Max
};

enum profileList_frameHeader_Element {
    profileList_frameHeader_profile,
    profileList_frameHeader_Element_Max
};

enum tagList_Attribute {
    tagList_Attribute_Max
};

enum tagList_Element {
    tagList_tagGroup,
    tagList_Element_Max
};

enum tag_Attribute {
    tag_class,
    tag_Attribute_Max
};

enum tagElement {
    tag_Element_Max
};

enum frameHeader_Attribute {
    frameHeader_Attribute_Max
};

enum frameHeader_Element {
    frameHeader_profileList,
    frameHeader_frameFormat,
    frameHeader_transportTrackFormat,
    frameHeader_Element_Max
};

enum frameFormat_Attribute {
    frameFormat_frameFormatID,
    frameFormat_start,
    frameFormat_duration,
    frameFormat_type,
    frameFormat_timeReference,
    frameFormat_flowID,
    frameFormat_countToFull,
    frameFormat_numMetadataChunks,
    frameFormat_countToSameChunk,
    frameFormat_Attribute_Max
};

enum frameFormat_Element {
    frameFormat_changedIDs,
    frameFormat_chunkAdmElement,
    frameFormat_Element_Max
};

enum transportTrackFormat_Attribute {
    transportTrackFormat_transportID,
    transportTrackFormat_transportName,
    transportTrackFormat_numTracks,
    transportTrackFormat_numIDs,
    transportTrackFormat_Attribute_Max
};

enum transportTrackFormat_Element {
    transportTrackFormat_audioTrack,
    transportTrackFormat_Element_Max
};

enum audioTrack_Attribute {
    audioTrack_trackID,
    audioTrack_formatLabel,
    audioTrack_formatDefinition,
    audioTrack_Attribute_Max
};

enum audioTrack_Element {
    audioTrack_audioTrackUIDRef,
    audioTrack_Element_Max
};

enum changedIDs_Attribute {
    changedIDs_Attribute_Max
};

enum changedIDs_Element {
    // TODO: changedIDs sub elements
    changedIDs_Element_Max
};

enum audioProgrammeLabel_Attribute {
    audioProgrammeLabel_language,
    audioProgrammeLabel_Attribute_Max
};

enum audioProgrammeLabel_Element {
    audioProgrammeLabel_Element_Max
};

enum loudnessMetadata_Attribute {
    loudnessMetadata_loudnessMethod,
    loudnessMetadata_loudnessRecType,
    loudnessMetadata_loudnessCorrectionType,
    loudnessMetadata_Attribute_Max
};

enum loudnessMetadata_Element {
    loudnessMetadata_integratedLoudness,
    loudnessMetadata_loudnessRange,
    loudnessMetadata_maxTruePeak,
    loudnessMetadata_maxMomentary,
    loudnessMetadata_maxShortTerm,
    loudnessMetadata_dialogueLoudness,
    loudnessMetadata_renderer,
    loudnessMetadata_Element_Max
};

enum renderer_Attribute {
    renderer_uri,
    renderer_name,
    renderer_version,
    renderer_coordinateMode,
    renderer_Attribute_Max
};

enum renderer_Element {
    renderer_audioPackFormatIDRef,
    renderer_audioObjectIDRef,
    renderer_Element_Max
};

enum audioProgrammeReferenceScreen_Attribute {
    audioProgrammeReferenceScreen_aspectRatio,
    audioProgrammeReferenceScreen_Attribute_Max
};

enum audioProgrammeReferenceScreen_Element {
    audioProgrammeReferenceScreen_screenCentrePosition,
    audioProgrammeReferenceScreen_screenWidth,
    audioProgrammeReferenceScreen_Element_Max
};

enum screenCentrePosition_Attribute {
    screenCentrePosition_coordinate,
    screenCentrePosition_azimuth,
    screenCentrePosition_elevation,
    screenCentrePosition_distance,
    screenCentrePosition_X,
    screenCentrePosition_Y,
    screenCentrePosition_Z,
    screenCentrePosition_Attribute_Max
};

enum screenCentrePosition_Element {
    screenCentrePosition_Element_Max
};

enum screenWidth_Attribute {
    screenWidth_coordinate,
    screenWidth_azimuth,
    screenWidth_X,
    screenWidth_Attribute_Max
};

enum screenWidth_Element {
    screenWidth_Element_Max
};

enum authoringInformation_Attribute {
    authoringInformation_Attribute_Max
};

enum authoringInformation_Element {
    authoringInformation_referenceLayout,
    authoringInformation_renderer,
    authoringInformation_Element_Max
};

enum referenceLayout_Attribute {
    referenceLayout_Attribute_Max
};

enum referenceLayout_Element {
    referenceLayout_audioPackFormatIDRef,
    referenceLayout_Element_Max
};

enum audioContentLabel_Attribute {
    audioContentLabel_language,
    audioContentLabel_Attribute_Max
};

enum audioContentLabel_Element {
    audioContentLabel_Element_Max
};

enum dialogue_Attribute {
    dialogue_nonDialogueContentKind,
    dialogue_dialogueContentKind,
    dialogue_mixedContentKind,
    dialogue_Attribute_Max
};

enum dialogue_Element {
    dialogue_Element_Max
};

enum audioObjectLabel_Attribute {
    audioObjectLabel_language,
    audioObjectLabel_Attribute_Max
};

enum audioObjectLabel_Element {
    audioObjectLabel_Element_Max
};

enum audioComplementaryObjectGroupLabel_Attribute {
    audioComplementaryObjectGroupLabel_language,
    audioComplementaryObjectGroupLabel_Attribute_Max
};

enum audioComplementaryObjectGroupLabel_Element {
    audioComplementaryObjectGroupLabel_Element_Max
};

enum audioObjectInteraction_Attribute {
    audioObjectInteraction_onOffInteract,
    audioObjectInteraction_gainInteract,
    audioObjectInteraction_positionInteract,
    audioObjectInteraction_Attribute_Max
};

enum audioObjectInteraction_Element {
    audioObjectInteraction_gainInteractionRange,
    audioObjectInteraction_positionInteractionRange,
    audioObjectInteraction_Element_Max
};

enum gainInteractionRange_Attribute {
    gainInteractionRange_gainUnit,
    gainInteractionRange_bound,
    gainInteractionRange_Attribute_Max
};

enum gainInteractionRange_Element {
    gainInteractionRange_Element_Max
};

enum positionInteractionRange_Attribute {
    positionInteractionRange_coordinate,
    positionInteractionRange_bound,
    positionInteractionRange_Attribute_Max
};

enum positionInteractionRange_Element {
    positionInteractionRange_Element_Max
};

enum audioBlockFormat_Attribute {
    audioBlockFormat_audioBlockFormatID,
    audioBlockFormat_rtime,
    audioBlockFormat_duration,
    audioBlockFormat_lstart,
    audioBlockFormat_lduration,
    audioBlockFormat_initializeBlock,
    audioBlockFormat_Attribute_Max
};

enum audioBlockFormat_Element {
    audioBlockFormat_gain,
    audioBlockFormat_importance,
    audioBlockFormat_jumpPosition,
    audioBlockFormat_headLocked,
    audioBlockFormat_headphoneVirtualise,
    audioBlockFormat_speakerLabel,
    audioBlockFormat_position,
    audioBlockFormat_outputChannelFormatIDRef,
    audioBlockFormat_outputChannelIDRef,
    audioBlockFormat_matrix,
    audioBlockFormat_width,
    audioBlockFormat_height,
    audioBlockFormat_depth,
    audioBlockFormat_cartesian,
    audioBlockFormat_diffuse,
    audioBlockFormat_channelLock,
    audioBlockFormat_objectDivergence,
    audioBlockFormat_zoneExclusion,
    audioBlockFormat_equation,
    audioBlockFormat_order,
    audioBlockFormat_degree,
    audioBlockFormat_normalization,
    audioBlockFormat_nfcRefDist,
    audioBlockFormat_screenRef,
    audioBlockFormat_Element_Max
};

enum gain_Attribute {
    gain_gainUnit,
    gain_Attribute_Max
};

enum gain_Element {
    gain_Element_Max
};

enum headphoneVirtualise_Attribute {
    headphoneVirtualise_bypass,
    headphoneVirtualise_DRR,
    headphoneVirtualise_Attribute_Max
};

enum headphoneVirtualise_Element {
    headphoneVirtualise_Element_Max
};

enum position_Attribute {
    position_coordinate,
    position_bound,
    position_screenEdgeLock,
    position_Attribute_Max
};

enum position_Element {
    position_Element_Max
};

enum positionOffset_Attribute {
    positionOffset_coordinate,
    positionOffset_Attribute_Max
};

enum positionOffset_Element {
    positionOffset_Element_Max
};

enum channelLock_Attribute {
    channelLock_maxDistance,
    channelLock_Attribute_Max
};

enum channelLock_Element {
    channelLock_Element_Max
};

enum objectDivergence_Attribute {
    objectDivergence_azimuthRange,
    objectDivergence_positionRange,
    objectDivergence_Attribute_Max
};

enum objectDivergence_Element {
    objectDivergence_Element_Max
};
enum jumpPosition_Attribute {
    jumpPosition_interpolationLength,
    jumpPosition_Attribute_Max
};

enum jumpPosition_Element {
    jumpPosition_Element_Max
};

enum zoneExclusion_Attribute {
    zoneExclusion_Attribute_Max
};

enum zoneExclusion_Element {
    zoneExclusion_zone,
    zoneExclusion_Element_Max
};

enum zone_Attribute {
    zone_minX,
    zone_maxX,
    zone_minY,
    zone_maxY,
    zone_minZ,
    zone_maxZ,
    zone_minElevation,
    zone_maxElevation,
    zone_minAzimuth,
    zone_maxAzimuth,
    zone_Attribute_Max
};

enum zone_Element {
    zone_Element_Max
};

enum matrix_Attribute {
    matrix_Attribute_Max
};

enum matrix_Element {
    matrix_coefficient,
    matrix_Element_Max
};

enum coefficient_Attribute {
    coefficient_gainUnit,
    coefficient_gain,
    coefficient_gainVar,
    coefficient_phase,
    coefficient_phaseVar,
    coefficient_delay,
    coefficient_delayVar,
    coefficient_Attribute_Max
};

enum coefficient_Element {
    coefficient_Element_Max
};

enum alternativeValueSet_Attribute {
    alternativeValueSet_alternativeValueSetID,
    alternativeValueSet_Attribute_Max
};

enum alternativeValueSet_Element {
    alternativeValueSet_Element_Max
};

enum frequency_Attribute {
    frequency_typeDefinition,
    frequency_Attribute_Max
};

enum frequency_Element {
    frequency_Element_Max
};

enum profile_Attribute {
    profile_profileName,
    profile_profileVersion,
    profile_profileLevel,
    profile_Attribute_Max
};

enum profile_Element {
    profile_Element_Max
};

enum tagGroup_Attribute {
    tagGroup_Attribute_Max
};

enum tagGroup_Element {
    tagGroup_tag,
    tagGroup_audioProgrammeIDRef,
    tagGroup_audioContentIDRef,
    tagGroup_audioObjectIDRef,
    tagGroup_Element_Max
};

enum dbmd_Attribute {
    dbmd_Attribute_Max
};

enum dbmd_Element {
    dbmd_metadataSegment,
    dbmd_Element_Max
};

enum metadataSegment_Attribute {
    metadataSegment_ID,
    metadataSegment_Attribute_Max
};

enum metadataSegment_Element {
    metadataSegment_dolbyE,
    metadataSegment_ac3Program,
    metadataSegment_encodeParameters,
    metadataSegment_Element_Max
};

enum dolbyE_Attribute {
    dolbyE_ID,
    dolbyE_Attribute_Max
};

enum dolbyE_Element {
    dolbyE_programConfig,
    dolbyE_frameRateCode,
    dolbyE_smpteTimeCode,
    dolbyE_Element_Max
};

enum ac3Program_Attribute {
    ac3Program_ID,
    ac3Program_Attribute_Max
};

enum ac3Program_Element {
    ac3Program_programInfo,
    ac3Program_cMixLev,
    ac3Program_surMixLev,
    ac3Program_dSurMod,
    ac3Program_dialNorm,
    ac3Program_copyRightB,
    ac3Program_origBs,
    ac3Program_langCode,
    ac3Program_audioProdInfo,
    ac3Program_extBsi1e,
    ac3Program_extBsi2e,
    ac3Program_compr1,
    ac3Program_dynRng1,
    ac3Program_programDescriptionText,
    ac3Program_Element_Max
};

enum encodeParameters_Attribute {
    encodeParameters_ID,
    encodeParameters_Attribute_Max
};

enum encodeParameters_Element {
    encodeParameters_hpFOn,
    encodeParameters_bwLpFOn,
    encodeParameters_lfeLpFOn,
    encodeParameters_sur90On,
    encodeParameters_surAttOn,
    encodeParameters_rfPremphOn,
    encodeParameters_Element_Max
};

enum programInfo_Attribute {
    programInfo_Attribute_Max
};

enum programInfo_Element {
    programInfo_acMod,
    programInfo_bsMod,
    programInfo_lfeOn,
    programInfo_Element_Max
};

enum langCode_Attribute {
    langCode_exists,
    langCode_Attribute_Max
};

enum langCode_Element {
    langCode_langCod,
    langCode_Element_Max
};

enum audioProdInfo_Attribute {
    audioProdInfo_exists,
    audioProdInfo_Attribute_Max
};

enum audioProdInfo_Element {
    audioProdInfo_mixLevel,
    audioProdInfo_roomTyp,
    audioProdInfo_Element_Max
};

enum extBsi1e_Attribute {
    extBsi1e_exists,
    extBsi1e_Attribute_Max
};

enum extBsi1e_Element {
    extBsi1e_loRoCMixLev,
    extBsi1e_loRoSurMixLev,
    extBsi1e_ltRtCMixLev,
    extBsi1e_ltRtSurMixLev,
    extBsi1e_dMixMod,
    extBsi1e_Element_Max
};

enum extBsi2e_Attribute {
    extBsi2e_exists,
    extBsi2e_Attribute_Max
};

enum extBsi2e_Element {
    extBsi2e_dSurExMod,
    extBsi2e_dHeadPhonMod,
    extBsi2e_adConvTyp,
    extBsi2e_Element_Max
};

enum compr1_Attribute {
    compr1_exists,
    compr1_Attribute_Max
};

enum compr1_Element {
    compr1_Element_Max
};

enum dynRng1_Attribute {
    dynRng1_exists,
    dynRng1_Attribute_Max
};

enum dynRng1_Element {
    dynRng1_Element_Max
};

enum error_Type {
    Error,
    Warning,
    Information,
    error_Type_Max,
};

enum source {
    Source_ADM,
    Source_Atmos_1_0,
    Source_AdvSSE_1,
    Source_DolbyE_1_2,
    Source_Ebu3392,
    Source_Ebu3393,
    // Minor update, not in the common checks
    Source_Atmos_1_1,
    source_Max,
};
#if MEDIAINFO_CONFORMANCE
static const char* Source_Strings[] = {
    "",
    ADM_Atmos_1_0,
    ADM_AdvSSE_1,
    ADM_DolbyE_1_2,
    ADM_Ebu3392,
    ADM_Ebu3393,
    ADM_Atmos_1_1,
};
static_assert(sizeof(Source_Strings) / sizeof(Source_Strings[0]) == source_Max, "");

static const char* error_Type_String[] = {
    "Errors",
    "Warnings",
    "Infos",
};
static_assert(sizeof(error_Type_String) / sizeof(error_Type_String[0]) == error_Type_Max, IncoherencyMessage);
#endif //MEDIAINFO_CONFORMANCE

enum schema {
    Schema_Unknown,
    Schema_ebuCore_2014,
    Schema_ebuCore_2016,
    Schema_Max
};

static const char* schema_String[] = {
    "ebuCore_2014",
    "ebuCore_2016",
};
static constexpr size_t schema_String_Size = sizeof(schema_String) / sizeof(schema_String[0]);
static_assert(schema_String_Size + 1 == Schema_Max, IncoherencyMessage);


                                                 // Ver  |Count   |Atmos   |AdvSS-E |DolbyE
                                                 // m  M |0  1  2+|0  1  2+|0  1  2+|0  1  2+
static attribute_items root_Attributes =
{
    { "version"                                 , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 0, 1, 0 } },
};
static_assert(sizeof(root_Attributes) / sizeof(attribute_item) == root_Attribute_Max, IncoherencyMessage);

static constexpr element_items root_Elements =
{
    { "frameHeader"                             , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 }, item_frameHeader },
    { "audioFormatExtended"                     , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 }, item_audioFormatExtended },
};
static_assert(sizeof(root_Elements) / sizeof(element_item) == root_Element_Max, IncoherencyMessage);

static element_items audioFormatExtended_Elements =
{
    { "audioProgramme"                          , { 0, 7, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 }, item_audioProgramme },
    { "audioContent"                            , { 0, 7, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1 }, item_audioContent },
    { "audioObject"                             , { 0, 7, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1 }, item_audioObject },
    { "audioPackFormat"                         , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0 }, item_audioPackFormat },
    { "audioChannelFormat"                      , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0 }, item_audioChannelFormat },
    { "audioTrackUID"                           , { 0, 7, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1 }, item_audioTrackUID },
    { "audioTrackFormat"                        , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0 }, item_audioTrackFormat },
    { "audioStreamFormat"                       , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0 }, item_audioStreamFormat },
    { "profileList"                             , { 3, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 }, item_profileList },
    { "tagList"                                 , { 3, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0 }, item_tagList },
};
static_assert(sizeof(audioFormatExtended_Elements) / sizeof(element_item) == audioFormatExtended_Element_Max, IncoherencyMessage);

static attribute_items audioProgramme_Attributes =
{
    { "audioProgrammeID"                        , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "audioProgrammeName"                      , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "audioProgrammeLanguage"                  , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "start"                                   , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "end"                                     , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "typeLabel"                               , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "typeDefinition"                          , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "typeLink"                                , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "typeLanguage"                            , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "formatLabel"                             , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "formatDefinition"                        , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "formatLink"                              , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "formatLanguage"                          , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "maxDuckingDepth"                         , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(audioProgramme_Attributes) / sizeof(attribute_item) == audioProgramme_Attribute_Max, IncoherencyMessage);

static element_items audioProgramme_Elements =
{
    { "audioProgrammeLabel"                     , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 }, item_audioProgrammeLabel },
    { "audioContentIDRef"                       , { 0, 7, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 0 } },
    { "loudnessMetadata"                        , { 0, 7, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0 }, item_loudnessMetadata },
    { "audioProgrammeReferenceScreen"           , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 }, item_audioProgrammeReferenceScreen },
    { "authoringInformation"                    , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 }, item_authoringInformation },
    { "alternativeValueSetIDRef"                , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 } },
};
static_assert(sizeof(audioProgramme_Elements) / sizeof(element_item) == audioProgramme_Element_Max, IncoherencyMessage);

static attribute_items audioContent_Attributes =
{
    { "audioContentID"                          , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "audioContentName"                        , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "audioContentLanguage"                    , { 0, 7, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0 } },
    { "typeLabel"                               , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } }, // TODO
};
static_assert(sizeof(audioContent_Attributes) / sizeof(attribute_item) == audioContent_Attribute_Max, IncoherencyMessage);

static element_items audioContent_Elements =
{
    { "audioContentLabel"                       , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 }, item_audioContentLabel },
    { "audioObjectIDRef"                        , { 0, 7, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0 } },
    { "loudnessMetadata"                        , { 0, 7, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1, 0 }, item_loudnessMetadata },
    { "dialogue"                                , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "alternativeValueSetIDRef"                , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 } },
};
static_assert(sizeof(audioContent_Elements) / sizeof(element_item) == audioContent_Element_Max, IncoherencyMessage);

static attribute_items audioObject_Attributes =
{
    { "audioObjectID"                           , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "audioObjectName"                         , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "start"                                   , { 1, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "startTime"                               , { 0, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "duration"                                , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "dialogue"                                , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "importance"                              , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "interact"                                , { 0, 7, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0 } },
    { "disableDucking"                          , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "typeLabel"                               , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } }, // TODO
};
static_assert(sizeof(audioObject_Attributes) / sizeof(attribute_item) == audioObject_Attribute_Max, IncoherencyMessage);

static element_items audioObject_Elements =
{
    { "audioPackFormatIDRef"                    , { 0, 7, 1, 1, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0 } },
    { "audioObjectIDRef"                        , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 } },
    { "audioObjectLabel"                        , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 }, item_audioObjectLabel },
    { "audioComplementaryObjectGroupLabel"      , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 }, item_audioComplementaryObjectGroupLabel },
    { "audioComplementaryObjectIDRef"           , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 } },
    { "audioTrackUIDRef"                        , { 0, 7, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1 } },
    { "audioObjectInteraction"                  , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 0 }, item_audioObjectInteraction },
    { "gain"                                    , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 0 }, item_gain },
    { "headLocked"                              , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "positionOffset"                          , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 0, 0 }, item_positionOffset },
    { "mute"                                    , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "alternativeValueSet"                     , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 0 }, item_alternativeValueSet },
};
static_assert(sizeof(audioObject_Elements) / sizeof(element_item) == audioObject_Element_Max, IncoherencyMessage);

static attribute_items audioPackFormat_Attributes =
{
    { "audioPackFormatID"                       , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "audioPackFormatName"                     , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "typeDefinition"                          , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "typeLabel"                               , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "typeLink"                                , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0 } },
    { "typeLanguage"                            , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0 } },
    { "importance"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioPackFormat_Attributes) / sizeof(attribute_item) == audioPackFormat_Attribute_Max, IncoherencyMessage);

static element_items audioPackFormat_Elements =
{
    { "audioChannelFormatIDRef"                 , { 0, 7, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1 } },
    { "audioPackFormatIDRef"                    , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 1, 1 } },
    { "absoluteDistance"                        , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1 } },
    { "encodePackFormatIDRef"                   , { 1, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 1, 1 } },
    { "decodePackFormatIDRef"                   , { 1, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 1, 1 } },
    { "inputPackFormatIDRef"                    , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 1 } },
    { "outputPackFormatIDRef"                   , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 1 } },
    { "normalization"                           , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1 } },
    { "nfcRefDist"                              , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1 } },
    { "screenRef"                               , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1 } },
};
static_assert(sizeof(audioPackFormat_Elements) / sizeof(element_item) == audioPackFormat_Element_Max, IncoherencyMessage);

static attribute_items audioChannelFormat_Attributes =
{
    { "audioChannelFormatID"                    , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "audioChannelFormatName"                  , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "typeDefinition"                          , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "typeLabel"                               , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "typeLink"                                , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0 } },
    { "typeLanguage"                            , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioChannelFormat_Attributes) / sizeof(attribute_item) == audioChannelFormat_Attribute_Max, IncoherencyMessage);

static element_items audioChannelFormat_Elements =
{
    { "audioBlockFormat"                        , { 0, 7, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 }, item_audioBlockFormat },
    { "frequency"                               , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1 }, item_frequency },
};
static_assert(sizeof(audioChannelFormat_Elements) / sizeof(element_item) == audioChannelFormat_Element_Max, IncoherencyMessage);

static attribute_items audioTrackUID_Attributes =
{
    { "UID"                                     , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "sampleRate"                              , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0 } },
    { "bitDepth"                                , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0 } },
    { "typeLabel"                               , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } }, // TODO
};
static_assert(sizeof(audioTrackUID_Attributes) / sizeof(attribute_item) == audioTrackUID_Attribute_Max, IncoherencyMessage);

static element_items audioTrackUID_Elements =
{
    { "audioMXFLookUp"                          , { 0, 2, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "audioTrackFormatIDRef"                   , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "audioChannelFormatIDRef"                 , { 2, 7, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0 } },
    { "audioPackFormatIDRef"                    , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
};
static_assert(sizeof(audioTrackUID_Elements) / sizeof(element_item) == audioTrackUID_Element_Max, IncoherencyMessage);

static attribute_items audioTrackFormat_Attributes =
{
    { "audioTrackFormatID"                      , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "audioTrackFormatName"                    , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "typeLabel"                               , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } }, // TODO: present in some Atmos files
    { "typeDefinition"                          , { 7, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } }, // TODO: present in some Atmos files
    { "formatLabel"                             , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "formatDefinition"                        , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "formatLink"                              , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
    { "formatLanguage"                          , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioTrackFormat_Attributes) / sizeof(attribute_item) == audioTrackFormat_Attribute_Max, IncoherencyMessage);

static element_items audioTrackFormat_Elements =
{
    { "audioStreamFormatIDRef"                  , { 0, 7, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioTrackFormat_Elements) / sizeof(element_item) == audioTrackFormat_Element_Max, IncoherencyMessage);

static attribute_items audioStreamFormat_Attributes =
{
    { "audioStreamFormatID"                     , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "audioStreamFormatName"                   , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "typeLabel"                               , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } }, // TODO: present in some Atmos files
    { "typeDefinition"                          , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } }, // TODO: present in some Atmos files
    { "formatLabel"                             , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "formatDefinition"                        , { 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "formatLink"                              , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
    { "formatLanguage"                          , { 0, 0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioStreamFormat_Attributes) / sizeof(attribute_item) == audioStreamFormat_Attribute_Max, IncoherencyMessage);

static element_items audioStreamFormat_Elements =
{
    { "audioChannelFormatIDRef"                 , { 0, 7, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1 } },
    { "audioPackFormatIDRef"                    , { 0, 7, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1 } },
    { "audioTrackFormatIDRef"                   , { 0, 7, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 1 } },
};
static_assert(sizeof(audioStreamFormat_Elements) / sizeof(element_item) == audioStreamFormat_Element_Max, IncoherencyMessage);

static element_items profileList_Elements =
{
    { "profile"                                 , { 3, 7, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 } },
};
static_assert(sizeof(profileList_Elements) / sizeof(element_item) == profileList_Element_Max, IncoherencyMessage);

static element_items tagList_Elements =
{
    { "tagGroup"                                , { 3, 7, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 } },
};
static_assert(sizeof(tagList_Elements) / sizeof(element_item) == tagList_Element_Max, IncoherencyMessage);

static element_items frameHeader_Elements =
{
    { "profileList"                             , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 }, item_profileList },
    { "frameFormat"                             , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 }, item_frameFormat },
    { "transportTrackFormat"                    , { 0, 7, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 }, item_transportTrackFormat },
};
static_assert(sizeof(frameHeader_Elements) / sizeof(element_item) == frameHeader_Element_Max, IncoherencyMessage);

static attribute_items frameFormat_Attributes =
{
    { "frameFormatID"                           , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "start"                                   , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "duration"                                , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "type"                                    , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "timeReference"                           , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "flowID"                                  , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "countToFull"                             , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0 } },
    { "numMetadataChunks"                       , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0 } },
    { "countToSameChunk"                        , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0 } },
};
static_assert(sizeof(frameFormat_Attributes) / sizeof(attribute_item) == frameFormat_Attribute_Max, IncoherencyMessage);

static element_items frameFormat_Elements =
{
    { "changedIDs"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "chunkAdmElement"                         , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(frameFormat_Elements) / sizeof(element_item) == frameFormat_Element_Max, IncoherencyMessage);

static attribute_items transportTrackFormat_Attributes =
{
    { "transportID"                             , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "transportName"                           , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "numTracks"                               , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "numIDs"                                  , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 } },
};
static_assert(sizeof(transportTrackFormat_Attributes) / sizeof(attribute_item) == transportTrackFormat_Attribute_Max, IncoherencyMessage);

static element_items transportTrackFormat_Elements =
{
    { "audioTrack"                              , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1 }, item_audioTrack },
};
static_assert(sizeof(transportTrackFormat_Elements) / sizeof(element_item) == transportTrackFormat_Element_Max, IncoherencyMessage);

static attribute_items audioTrack_Attributes =
{
    { "trackID"                                 , { 0, 7, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0 } },
    { "formatLabel"                             , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "formatDefinition"                        , { 0, 7, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 1, 0 } },
};
static_assert(sizeof(audioTrack_Attributes) / sizeof(attribute_item) == audioTrack_Attribute_Max, IncoherencyMessage);

static element_items audioTrack_Elements =
{
    { "audioTrackUIDRef"                        , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(audioTrack_Elements) / sizeof(element_item) == audioTrack_Element_Max, IncoherencyMessage);

static attribute_items audioProgrammeLabel_Attributes =
{
    { "language"                                , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioProgrammeLabel_Attributes) / sizeof(attribute_item) == audioProgrammeLabel_Attribute_Max, IncoherencyMessage);

static attribute_items loudnessMetadata_Attributes =
{
    { "loudnessMethod"                          , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "loudnessRecType"                         , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "loudnessCorrectionType"                  , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(loudnessMetadata_Attributes) / sizeof(attribute_item) == loudnessMetadata_Attribute_Max, IncoherencyMessage);

static element_items loudnessMetadata_Elements =
{
    { "integratedLoudness"                      , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 0 } },
    { "loudnessRange"                           , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "maxTruePeak"                             , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "maxMomentary"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "maxShortTerm"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "dialogueLoudness"                        , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 0, 1, 0 } },
    { "renderer"                                , { 3, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 }, item_renderer },
};
static_assert(sizeof(loudnessMetadata_Elements) / sizeof(element_item) == loudnessMetadata_Element_Max, IncoherencyMessage);

static attribute_items renderer_Attributes =
{
    { "uri"                                     , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "name"                                    , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "version"                                 , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "coordinateMode"                          , { 3, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(renderer_Attributes) / sizeof(attribute_item) == renderer_Attribute_Max, IncoherencyMessage);

static element_items renderer_Elements =
{
    { "audioPackFormatIDRef"                    , { 3, 7, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0 } },
    { "audioObjectIDRef"                        , { 3, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
};
static_assert(sizeof(renderer_Elements) / sizeof(element_item) == renderer_Element_Max, IncoherencyMessage);

static attribute_items audioProgrammeReferenceScreen_Attributes =
{
    { "aspectRatio"                             , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioProgrammeReferenceScreen_Attributes) / sizeof(attribute_item) == audioProgrammeReferenceScreen_Attribute_Max, IncoherencyMessage);

static element_items audioProgrammeReferenceScreen_Elements =
{
    { "screenCentrePosition"                    , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1 }, item_screenCentrePosition },
    { "screenWidth"                             , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1 }, item_screenWidth },
};
static_assert(sizeof(audioProgrammeReferenceScreen_Elements) / sizeof(element_item) == audioProgrammeReferenceScreen_Element_Max, IncoherencyMessage);

static attribute_items screenCentrePosition_Attributes =
{
    { "coordinate"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } }, // TODO: clarify coordinate="X" or X=
    { "azimuth"                                 , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "elevation"                               , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "distance"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "X"                                       , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "Y"                                       , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "Z"                                       , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(screenCentrePosition_Attributes) / sizeof(attribute_item) == screenCentrePosition_Attribute_Max, IncoherencyMessage);

static attribute_items screenWidth_Attributes =
{
    { "coordinate"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } }, // TODO: clarify coordinate="X" or X=
    { "azimuth"                                 , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "X"                                       , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(screenWidth_Attributes) / sizeof(attribute_item) == screenWidth_Attribute_Max, IncoherencyMessage);

static element_items authoringInformation_Elements =
{
    { "referenceLayout"                         , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1 }, item_referenceLayout },
    { "renderer"                                , { 2, 7, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1 }, item_renderer },
};
static_assert(sizeof(authoringInformation_Elements) / sizeof(element_item) == authoringInformation_Element_Max, IncoherencyMessage);

static element_items referenceLayout_Elements =
{
    { "audioPackFormatIDRef"                    , { 2, 7, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(referenceLayout_Elements) / sizeof(element_item) == referenceLayout_Element_Max, IncoherencyMessage);

static attribute_items audioContentLabel_Attributes =
{
    { "language"                                , { 0, 7, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioContentLabel_Attributes) / sizeof(attribute_item) == audioContentLabel_Attribute_Max, IncoherencyMessage);

static attribute_items dialogue_Attributes =
{
    { "nonDialogueContentKind"                  , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "dialogueContentKind"                     , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "mixedContentKind"                        , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(dialogue_Attributes) / sizeof(attribute_item) == dialogue_Attribute_Max, IncoherencyMessage);

static attribute_items audioObjectLabel_Attributes =
{
    { "language"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioObjectLabel_Attributes) / sizeof(attribute_item) == audioObjectLabel_Attribute_Max, IncoherencyMessage);

static attribute_items audioComplementaryObjectGroupLabel_Attributes =
{
    { "language"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioComplementaryObjectGroupLabel_Attributes) / sizeof(attribute_item) == audioComplementaryObjectGroupLabel_Attribute_Max, IncoherencyMessage);

static attribute_items audioObjectInteraction_Attributes =
{
    { "onOffInteract"                           , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "gainInteract"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "positionInteract"                        , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioObjectInteraction_Attributes) / sizeof(attribute_item) == audioObjectInteraction_Attribute_Max, IncoherencyMessage);

static element_items audioObjectInteraction_Elements =
{
    { "gainInteractionRange"                    , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, item_gainInteractionRange },
    { "positionInteractionRange"                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, item_positionInteractionRange },
};
static_assert(sizeof(audioObjectInteraction_Elements) / sizeof(element_item) == audioObjectInteraction_Element_Max, IncoherencyMessage);

static attribute_items gainInteractionRange_Attributes =
{
    { "gainUnit"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "bound"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(gainInteractionRange_Attributes) / sizeof(attribute_item) == gainInteractionRange_Attribute_Max, IncoherencyMessage);

static attribute_items positionInteractionRange_Attributes =
{
    { "coordinate"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "bound"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(positionInteractionRange_Attributes) / sizeof(attribute_item) == positionInteractionRange_Attribute_Max, IncoherencyMessage);

static attribute_items audioBlockFormat_Attributes =
{
    { "audioBlockFormatID"                      , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "rtime"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "duration"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "lstart"                                  , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
    { "lduration"                               , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
    { "initializeBlock"                         , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(audioBlockFormat_Attributes) / sizeof(attribute_item) == audioBlockFormat_Attribute_Max, IncoherencyMessage);

static element_items audioBlockFormat_DirectSpeakers_Elements =
{
    { "gain"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 }, item_gain },
    { "importance"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "jumpPosition"                            , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "headLocked"                              , { 2, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "headphoneVirtualise"                     , { 2, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "speakerLabel"                            , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "position"                                , { 0, 7, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1 }, item_position },
    { "outputChannelFormatIDRef"                , { 1, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "outputChannelIDRef,"                     , { 1, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "matrix"                                  , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "width"                                   , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "height"                                  , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "depth"                                   , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "cartesian"                               , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "diffuse"                                 , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "channelLock"                             , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "objectDivergence"                        , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "zoneExclusion"                           , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "equation"                                , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "order"                                   , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "degree"                                  , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "normalization"                           , { 1, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "nfcRefDist"                              , { 1, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "screenRef"                               , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(audioBlockFormat_DirectSpeakers_Elements) / sizeof(element_item) == audioBlockFormat_Element_Max, IncoherencyMessage);

static element_items audioBlockFormat_Matrix_Elements =
{
    { "gain"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 }, item_gain },
    { "importance"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "jumpPosition"                            , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "headLocked"                              , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "headphoneVirtualise"                     , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 }, item_headphoneVirtualise },
    { "speakerLabel"                            , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "position"                                , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "outputChannelFormatIDRef"                , { 1, 7, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0 } },
    { "outputChannelIDRef,"                     , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "matrix"                                  , { 0, 7, 0, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1, 0 }, item_matrix },
    { "width"                                   , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "height"                                  , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "depth"                                   , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "cartesian"                               , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "diffuse"                                 , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "channelLock"                             , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "objectDivergence"                        , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "zoneExclusion"                           , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "equation"                                , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "order"                                   , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "degree"                                  , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "normalization"                           , { 1, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "nfcRefDist"                              , { 1, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "screenRef"                               , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(audioBlockFormat_Matrix_Elements) / sizeof(element_item) == audioBlockFormat_Element_Max, IncoherencyMessage);

static element_items audioBlockFormat_Object_Elements =
{
    { "gain"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 }, item_gain },
    { "importance"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "jumpPosition"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 }, item_jumpPosition },
    { "headLocked"                              , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "headphoneVirtualise"                     , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 }, item_headphoneVirtualise },
    { "speakerLabel"                            , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "position"                                , { 0, 7, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1 }, item_position },
    { "outputChannelFormatIDRef"                , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "outputChannelIDRef,"                     , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "matrix"                                  , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "width"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "height"                                  , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "depth"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "cartesian"                               , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "diffuse"                                 , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "channelLock"                             , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 }, item_channelLock },
    { "objectDivergence"                        , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 }, item_objectDivergence },
    { "zoneExclusion"                           , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 }, item_zoneExclusion },
    { "equation"                                , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "order"                                   , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "degree"                                  , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "normalization"                           , { 1, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "nfcRefDist"                              , { 1, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "screenRef"                               , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(audioBlockFormat_Object_Elements) / sizeof(element_item) == audioBlockFormat_Element_Max, IncoherencyMessage);

static element_items audioBlockFormat_Elements =
{
    { "gain"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 }, item_gain },
    { "importance"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "jumpPosition"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 }, item_jumpPosition },
    { "headLocked"                              , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "headphoneVirtualise"                     , { 2, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 }, item_headphoneVirtualise },
    { "speakerLabel"                            , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "position"                                , { 0, 7, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1 }, item_position },
    { "outputChannelFormatIDRef"                , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 } },
    { "outputChannelIDRef,"                     , { 1, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "matrix"                                  , { 0, 7, 1, 0, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 }, item_matrix },
    { "width"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "height"                                  , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "depth"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "cartesian"                               , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "diffuse"                                 , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "channelLock"                             , { 0, 7, 1, 1, 1, 1, 1, 0, 1, 0, 0, 1, 0, 0 }, item_channelLock },
    { "objectDivergence"                        , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0 }, item_objectDivergence },
    { "zoneExclusion"                           , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 }, item_zoneExclusion },
    { "equation"                                , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "order"                                   , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "degree"                                  , { 0, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "normalization"                           , { 1, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "nfcRefDist"                              , { 1, 7, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "screenRef"                               , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(audioBlockFormat_Elements) / sizeof(element_item) == audioBlockFormat_Element_Max, IncoherencyMessage);

static attribute_items gain_Attributes =
{
    { "gainUnit"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(gain_Attributes) / sizeof(attribute_item) == gain_Attribute_Max, IncoherencyMessage);

static attribute_items headphoneVirtualise_Attributes =
{
    { "bypass"                                  , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "DRR"                                     , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(headphoneVirtualise_Attributes) / sizeof(attribute_item) == headphoneVirtualise_Attribute_Max, IncoherencyMessage);

static attribute_items position_Attributes =
{
    { "coordinate"                              , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 1, 1, 0 } },
    { "bound"                                   , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
    { "screenEdgeLock"                          , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(position_Attributes) / sizeof(attribute_item) == position_Attribute_Max, IncoherencyMessage);

static attribute_items positionOffset_Attributes =
{
    { "coordinate"                              , { 0, 7, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
};
static_assert(sizeof(position_Attributes) / sizeof(attribute_item) == position_Attribute_Max, IncoherencyMessage);

static attribute_items channelLock_Attributes =
{
    { "maxDistance"                             , { 0, 7, 1, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(channelLock_Attributes) / sizeof(attribute_item) == channelLock_Attribute_Max, IncoherencyMessage);

static attribute_items objectDivergence_Attributes =
{
    { "azimuthRange"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "positionRange"                           , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(objectDivergence_Attributes) / sizeof(attribute_item) == objectDivergence_Attribute_Max, IncoherencyMessage);

static attribute_items jumpPosition_Attributes =
{
    { "interpolationLength"                     , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(jumpPosition_Attributes) / sizeof(attribute_item) == jumpPosition_Attribute_Max, IncoherencyMessage);

static element_items zoneExclusion_Elements =
{
    { "zone"                                    , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, item_zone },
};
static_assert(sizeof(zoneExclusion_Elements) / sizeof(element_item) == zoneExclusion_Element_Max, IncoherencyMessage);

static attribute_items zone_Attributes =
{
    { "minX"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "maxX"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "minY"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "maxY"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "minZ"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "maxZ"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "minElevation"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "maxElevation"                            , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "minAzimuth"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "maxAzimuth"                              , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(zone_Attributes) / sizeof(attribute_item) == zone_Attribute_Max, IncoherencyMessage);

static element_items matrix_Elements =
{
    { "coefficient"                             , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, item_coefficient },
};
static_assert(sizeof(matrix_Elements) / sizeof(element_item) == matrix_Element_Max, IncoherencyMessage);

static attribute_items coefficient_Attributes =
{
    { "gainUnit"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "gain"                                    , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
    { "gainVar"                                 , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "phase"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "phaseVar"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "delay"                                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
    { "delayVar"                                , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 0 } },
};
static_assert(sizeof(coefficient_Attributes) / sizeof(attribute_item) == coefficient_Attribute_Max, IncoherencyMessage);

static attribute_items alternativeValueSet_Attributes =
{
    { "alternativeValueSetID"                   , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(alternativeValueSet_Attributes) / sizeof(attribute_item) == alternativeValueSet_Attribute_Max, IncoherencyMessage);

static attribute_items frequency_Attributes =
{
    { "typeDefinition"                          , { 0, 7, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 } },
};
static_assert(sizeof(frequency_Attributes) / sizeof(attribute_item) == frequency_Attribute_Max, IncoherencyMessage);

static attribute_items profile_Attributes =
{
    { "profileName"                             , { 3, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "profileVersion"                          , { 3, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
    { "profileLevel"                            , { 3, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
};
static_assert(sizeof(profile_Attributes) / sizeof(attribute_item) == profile_Attribute_Max, IncoherencyMessage);

static element_items tagGroup_Elements =
{
    { "tag"                                     , { 3, 7, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1 } },
    { "audioProgrammeIDRef"                     , { 3, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
    { "audioContentIDRef"                       , { 3, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
    { "audioObjectIDRef"                        , { 3, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
};
static_assert(sizeof(tagGroup_Elements) / sizeof(element_item) == tagGroup_Element_Max, IncoherencyMessage);

static attribute_items tag_Attributes =
{
    { "class"                                   , { 0, 7, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0 } },
};
static_assert(sizeof(tag_Attributes) / sizeof(attribute_item) == tag_Attribute_Max, IncoherencyMessage);

static element_items dbmd_Elements =
{
    { "metadataSegment"                         , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, item_metadataSegment },
};
static_assert(sizeof(dbmd_Elements) / sizeof(element_item) == dbmd_Element_Max, IncoherencyMessage);

static attribute_items metadataSegment_Attributes =
{
    { "ID"                                      , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(metadataSegment_Attributes) / sizeof(attribute_item) == metadataSegment_Attribute_Max, IncoherencyMessage);

static element_items metadataSegment_Elements =
{
    { "dolbyE"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0 }, item_dolbyE },
    { "ac3Program"                              , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, item_ac3Program },
    { "encodeParameters"                        , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, item_encodeParameters },
};
static_assert(sizeof(metadataSegment_Elements) / sizeof(element_item) == metadataSegment_Element_Max, IncoherencyMessage);

static attribute_items dolbyE_Attributes =
{
    { "ID"                                      , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(dolbyE_Attributes) / sizeof(attribute_item) == dolbyE_Attribute_Max, IncoherencyMessage);

static element_items dolbyE_Elements =
{
    { "programConfig"                           , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "frameRateCode"                           , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "smpteTimeCode"                           , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(dolbyE_Elements) / sizeof(element_item) == dolbyE_Element_Max, IncoherencyMessage);

static attribute_items ac3Program_Attributes =
{
    { "ID"                                      , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(ac3Program_Attributes) / sizeof(attribute_item) == ac3Program_Attribute_Max, IncoherencyMessage);

static element_items ac3Program_Elements =
{
    { "programInfo"                             , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0 }, item_programInfo },
    { "cMixLev"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "surMixLev"                               , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "dSurMod"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "dialNorm"                                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
    { "copyRightB"                              , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "origBs"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "langCode"                                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 }, item_langCode },
    { "audioProdInfo"                           , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 }, item_audioProdInfo },
    { "extBsi1e"                                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 }, item_extBsi1e },
    { "extBsi2e"                                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 }, item_extBsi2e },
    { "compr1"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 }, item_compr1 },
    { "dynRng1"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 }, item_dynRng1 },
    { "programDescriptionText"                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0 } },
};
static_assert(sizeof(ac3Program_Elements) / sizeof(element_item) == ac3Program_Element_Max, IncoherencyMessage);

static attribute_items encodeParameters_Attributes =
{
    { "ID"                                      , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(encodeParameters_Attributes) / sizeof(attribute_item) == encodeParameters_Attribute_Max, IncoherencyMessage);

static element_items encodeParameters_Elements =
{
    { "hpFOn"                                   , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "bwLpFOn"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "lfeLpFOn"                                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "sur90On"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "surAttOn"                                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "rfPremphOn"                              , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(encodeParameters_Elements) / sizeof(element_item) == encodeParameters_Element_Max, IncoherencyMessage);

static element_items programInfo_Elements =
{
    { "acMod"                                   , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "bsMod"                                   , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "lfeOn"                                   , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(programInfo_Elements) / sizeof(element_item) == programInfo_Element_Max, IncoherencyMessage);

static attribute_items langCode_Attributes =
{
    { "exists"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(langCode_Attributes) / sizeof(attribute_item) == langCode_Attribute_Max, IncoherencyMessage);

static element_items langCode_Elements =
{
    { "langCod"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(langCode_Elements) / sizeof(element_item) == langCode_Element_Max, IncoherencyMessage);

static attribute_items audioProdInfo_Attributes =
{
    { "exists"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(audioProdInfo_Attributes) / sizeof(attribute_item) == audioProdInfo_Attribute_Max, IncoherencyMessage);

static element_items audioProdInfo_Elements =
{
    { "mixLevel"                                , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "roomTyp"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(audioProdInfo_Elements) / sizeof(element_item) == audioProdInfo_Element_Max, IncoherencyMessage);

static attribute_items extBsi1e_Attributes =
{
    { "exists"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(extBsi1e_Attributes) / sizeof(attribute_item) == extBsi1e_Attribute_Max, IncoherencyMessage);

static element_items extBsi1e_Elements =
{
    { "loRoCMixLev"                             , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "loRoSurMixLev"                           , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "ltRtCMixLev"                             , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "ltRtSurMixLev"                           , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "dMixMod"                                 , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(extBsi1e_Elements) / sizeof(element_item) == extBsi1e_Element_Max, IncoherencyMessage);

static attribute_items extBsi2e_Attributes =
{
    { "exists"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(extBsi2e_Attributes) / sizeof(attribute_item) == extBsi2e_Attribute_Max, IncoherencyMessage);

static element_items extBsi2e_Elements =
{
    { "dSurExMod"                               , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "dHeadPhonMod"                            , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
    { "adConvTyp"                               , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(extBsi2e_Elements) / sizeof(element_item) == extBsi2e_Element_Max, IncoherencyMessage);

static attribute_items compr1_Attributes =
{
    { "exists"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(compr1_Attributes) / sizeof(attribute_item) == compr1_Attribute_Max, IncoherencyMessage);

static attribute_items dynRng1_Attributes =
{
    { "exists"                                  , { 0, 7, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0 } },
};
static_assert(sizeof(dynRng1_Attributes) / sizeof(attribute_item) == dynRng1_Attribute_Max, IncoherencyMessage);

#if MEDIAINFO_CONFORMANCE
static const char* formatDefinition_List[] = { "PCM" };
#endif //MEDIAINFO_CONFORMANCE
enum format : int8s
{
    Format_Unknown = -1,
    Format_PCM,
    Format_Max
};
#if MEDIAINFO_CONFORMANCE
static_assert(sizeof(formatDefinition_List) / sizeof(formatDefinition_List[0]) == Format_Max, IncoherencyMessage);
#endif //MEDIAINFO_CONFORMANCE
static const char* typeDefinition_List[] = { "DirectSpeakers", "Matrix", "Objects", "HOA", "Binaural" };
enum type : int8s
{
    Type_Unknown = -1,
    Type_DirectSpeakers,
    Type_Matrix,
    Type_Objects,
    Type_HOA,
    Type_Binaural,
    Type_Max
};
static_assert(sizeof(typeDefinition_List) / sizeof(typeDefinition_List[0]) == Type_Max, IncoherencyMessage);
enum style : int8u {
    Style_Format,
    Style_Type,
    Style_Max = (style)-1
};
struct item_style_info {
    const char** formatDefinition_List;
    const int8u formatDefinition_Size;
};
#if MEDIAINFO_CONFORMANCE
static item_style_info Style_Infos[] = {
    {formatDefinition_List, Format_Max},
    {typeDefinition_List, Type_Max},
};
#endif //MEDIAINFO_CONFORMANCE

struct item_info {
    const attribute_item* Attribute_Infos;
    const element_item* Element_Infos;
    const char* Name;
    const char* ID_Begin;
    enum flags {
        Flags_ID_W,
        Flags_ID_YX,
        Flags_ID_Z1, // Z width x2
        Flags_ID_Z2, // Z width x2
        Flags_ID_V,
        Flags_ID_XZ, // X 8 + option Z 2
        Flags_Max,
    };
    bitset<item_info::Flags_Max> ID_Flags;
    int8u       ID_Pos;
    int16u      MaxKnown; //TODO: per yyyy
};
typedef item_info item_infos[];
#define D(_0,_1,_2,_3,_4,_5,_6,_7) {_0,_1,_2,_3,_4,_5,_6,_7}
#define F(_0) (1 << item_info::Flags_##_0)
static const item_infos item_Infos = {
    { root_Attributes, root_Elements, nullptr, nullptr, 0, (int8u)-1, 0 },
    { nullptr, audioFormatExtended_Elements, nullptr, nullptr, 0, (int8u)-1, 0 },
    { audioProgramme_Attributes, audioProgramme_Elements, "Programme", "APR", F(ID_W), audioProgramme_audioProgrammeID, 0 },
    { audioContent_Attributes, audioContent_Elements, "Content", "ACO", F(ID_W), audioContent_audioContentID, 0 },
    { audioObject_Attributes, audioObject_Elements, "Object", "AO", F(ID_W), audioObject_audioObjectID, 0 },
    { audioPackFormat_Attributes, audioPackFormat_Elements, "PackFormat", "AP", F(ID_YX), audioPackFormat_audioPackFormatID, 0xFFF },
    { audioChannelFormat_Attributes, audioChannelFormat_Elements, "ChannelFormat", "AC", F(ID_YX), audioChannelFormat_audioChannelFormatID, 0xFFF },
    { audioTrackUID_Attributes, audioTrackUID_Elements, "TrackUID", "ATU", F(ID_V), audioTrackUID_UID, 0 },
    { audioTrackFormat_Attributes, audioTrackFormat_Elements, "TrackFormat", "AT", F(ID_YX) | F(ID_Z1), audioTrackFormat_audioTrackFormatID, 0xFFF },
    { audioStreamFormat_Attributes, audioStreamFormat_Elements, "StreamFormat", "AS", F(ID_YX), audioStreamFormat_audioStreamFormatID, 0xFFF },
    { nullptr, profileList_Elements, "profileList", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, tagList_Elements, "tagList", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, frameHeader_Elements, "frameHeader", nullptr, 0, (int8u)-1, 0xFFF},
    { frameFormat_Attributes, frameFormat_Elements, "frameFormat", "FF", F(ID_V), (int8u)-1, 0},
    { transportTrackFormat_Attributes, transportTrackFormat_Elements, "transportTrackFormat", "TP", F(ID_W), (int8u)-1, 0},
    { audioTrack_Attributes, audioTrack_Elements, "Track", nullptr, 0, (int8u)-1, 0 },
    { nullptr, nullptr, "changedIDs", nullptr, 0, (int8u)-1, 0 },
    { audioProgrammeLabel_Attributes, nullptr, "audioProgrammeLabel", nullptr, 0, (int8u)-1, 0},
    { loudnessMetadata_Attributes, loudnessMetadata_Elements, "loudnessMetadata", nullptr, 0, (int8u)-1, 0},
    { renderer_Attributes, renderer_Elements, "renderer", nullptr, 0, (int8u)-1, 0},
    { audioProgrammeReferenceScreen_Attributes, audioProgrammeReferenceScreen_Elements, "audioProgrammeReferenceScreen", nullptr, 0, (int8u)-1, 0},
    { screenCentrePosition_Attributes, nullptr, "screenCentrePosition", nullptr, 0, (int8u)-1, 0},
    { screenWidth_Attributes, nullptr, "screenWidth", nullptr, 0, (int8u)-1, 0},
    { nullptr, authoringInformation_Elements, "authoringInformation", nullptr, 0, (int8u)-1, 0},
    { nullptr, referenceLayout_Elements, "referenceLayout", nullptr, 0, (int8u)-1, 0},
    { audioContentLabel_Attributes, nullptr, "audioContentLabel", nullptr, 0, (int8u)-1, 0},
    { dialogue_Attributes, nullptr, "dialogue", nullptr, 0, (int8u)-1, 0},
    { audioObjectLabel_Attributes, nullptr, "audioObjectLabel", nullptr, 0, (int8u)-1, 0},
    { audioComplementaryObjectGroupLabel_Attributes, nullptr, "audioComplementaryObjectGroupLabel", nullptr, 0, (int8u)-1, 0},
    { audioObjectInteraction_Attributes, audioObjectInteraction_Elements, "audioObjectInteraction", nullptr, 0, (int8u)-1, 0},
    { gainInteractionRange_Attributes, nullptr, "gainInteractionRange", nullptr, 0, (int8u)-1, 0},
    { positionInteractionRange_Attributes, nullptr, "positionInteractionRange", nullptr, 0, (int8u)-1, 0},
    { audioBlockFormat_Attributes, audioBlockFormat_Elements, "BlockFormat", "AB", F(ID_YX) | F(ID_Z1) | F(ID_Z2), (int8u)-1, 0xFFF },
    { gain_Attributes, nullptr, "gain", nullptr, 0, (int8u)-1, 0xFFF},
    { headphoneVirtualise_Attributes, nullptr, "headphoneVirtualise", nullptr, 0, (int8u)-1, 0xFFF},
    { position_Attributes, nullptr, "position", nullptr, 0, (int8u)-1, 0xFFF},
    { positionOffset_Attributes, nullptr, "positionOffset", nullptr, 0, (int8u)-1, 0xFFF},
    { channelLock_Attributes, nullptr, "channelLock", nullptr, 0, (int8u)-1, 0xFFF},
    { objectDivergence_Attributes, nullptr, "objectDivergence", nullptr, 0, (int8u)-1, 0xFFF},
    { jumpPosition_Attributes, nullptr, "jumpPosition", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, zoneExclusion_Elements, "zoneExclusion", nullptr, 0, (int8u)-1, 0xFFF},
    { zone_Attributes, nullptr, "zone", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, matrix_Elements, "matrix", nullptr, 0, (int8u)-1, 0xFFF},
    { coefficient_Attributes, nullptr, "coefficient", nullptr, 0, (int8u)-1, 0xFFF},
    { alternativeValueSet_Attributes, nullptr, "alternativeValueSet", "AVS", F(ID_W) | F(ID_Z2), alternativeValueSet_alternativeValueSetID, 0 },
    { frequency_Attributes, nullptr, "frequency", nullptr, F(ID_W) | F(ID_Z2), (int8u)-1, 0 },
    { profile_Attributes, nullptr, "profile", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, tagGroup_Elements, "tagGroup", nullptr, 0, (int8u)-1, 0xFFF},
    { tag_Attributes, nullptr, "tag", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, profileList_Elements, "profileList", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, profileList_Elements, "profileList", nullptr, 0, (int8u)-1, 0xFFF},
    { profile_Attributes, nullptr, "profile", nullptr, 0, (int8u)-1, 0xFFF},
    { profile_Attributes, nullptr, "profile", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, dbmd_Elements, "dbmd", nullptr, 0, (int8u)-1, 0xFFF},
    { metadataSegment_Attributes, metadataSegment_Elements, "metadataSegment", nullptr, 0, (int8u)-1, 0xFFF},
    { dolbyE_Attributes, dolbyE_Elements, "dolbyE", nullptr, 0, (int8u)-1, 0xFFF},
    { ac3Program_Attributes, ac3Program_Elements, "ac3Program", nullptr, 0, (int8u)-1, 0xFFF},
    { encodeParameters_Attributes, encodeParameters_Elements, "encodeParameters", nullptr, 0, (int8u)-1, 0xFFF},
    { nullptr, programInfo_Elements, "programInfo", nullptr, 0, (int8u)-1, 0xFFF},
    { langCode_Attributes, langCode_Elements, "langCode", nullptr, 0, (int8u)-1, 0xFFF},
    { audioProdInfo_Attributes, audioProdInfo_Elements, "audioProdInfo", nullptr, 0, (int8u)-1, 0xFFF},
    { extBsi1e_Attributes, extBsi1e_Elements, "extBsi1e", nullptr, 0, (int8u)-1, 0xFFF},
    { extBsi2e_Attributes, extBsi2e_Elements, "extBsi2e", nullptr, 0, (int8u)-1, 0xFFF},
    { compr1_Attributes, nullptr, "compr1", nullptr, 0, (int8u)-1, 0xFFF},
    { dynRng1_Attributes, nullptr, "dynRng1", nullptr, 0, (int8u)-1, 0xFFF},
};
#undef D
#undef F
static_assert(sizeof(item_Infos) / sizeof(item_info) == item_Max, IncoherencyMessage);

struct label_info {
    item        item_Type;
    int8u       Label_Pos;
    int8u       Definition_Pos;
    style       Label_Style;
};
typedef label_info label_infos[];
static constexpr label_infos label_Infos = {
    { item_audioTrack, audioTrack_formatLabel, audioTrack_formatDefinition, Style_Format },
    { item_audioPackFormat, audioPackFormat_typeLabel, audioPackFormat_typeDefinition, Style_Type },
    { item_audioChannelFormat, audioChannelFormat_typeLabel, audioChannelFormat_typeDefinition, Style_Type },
    { item_audioTrackFormat, audioTrackFormat_formatLabel, audioTrackFormat_formatDefinition, Style_Format },
    { item_audioStreamFormat, audioStreamFormat_formatLabel, audioStreamFormat_formatDefinition, Style_Format },
};

struct idref {
    item    Source_Type;
    int8u   Source_Pos;
    int8u   Target_Type;
};
typedef idref idrefs[];
#if MEDIAINFO_CONFORMANCE
static constexpr idrefs IDRefs = {
    { item_audioProgramme, audioProgramme_audioContentIDRef, item_audioContent },
    { item_audioProgramme, audioProgramme_alternativeValueSetIDRef, item_alternativeValueSet },
    { item_audioContent, audioContent_audioObjectIDRef, item_audioObject },
    { item_audioContent, audioContent_alternativeValueSetIDRef, item_alternativeValueSet },
    { item_audioObject, audioObject_audioPackFormatIDRef, item_audioPackFormat },
    { item_audioObject, audioObject_audioObjectIDRef, item_audioObject },
    { item_audioObject, audioObject_audioComplementaryObjectIDRef, item_audioObject },
    { item_audioObject, audioObject_audioTrackUIDRef, item_audioTrackUID },
    { item_audioPackFormat, audioPackFormat_audioChannelFormatIDRef, item_audioChannelFormat },
    { item_audioPackFormat, audioPackFormat_audioPackFormatIDRef, item_audioPackFormat },
    { item_audioPackFormat, audioPackFormat_encodePackFormatIDRef, item_audioPackFormat },
    { item_audioPackFormat, audioPackFormat_decodePackFormatIDRef, item_audioPackFormat },
    { item_audioPackFormat, audioPackFormat_inputPackFormatIDRef, item_audioPackFormat },
    { item_audioPackFormat, audioPackFormat_outputPackFormatIDRef, item_audioPackFormat },
    { item_audioTrackUID, audioTrackUID_audioTrackFormatIDRef, item_audioTrackFormat },
    { item_audioTrackUID, audioTrackUID_audioChannelFormatIDRef, item_audioChannelFormat },
    { item_audioTrackUID, audioTrackUID_audioPackFormatIDRef, item_audioPackFormat },
    { item_audioTrackFormat, audioTrackFormat_audioStreamFormatIDRef, item_audioStreamFormat },
    { item_audioStreamFormat, audioStreamFormat_audioChannelFormatIDRef, item_audioChannelFormat },
    { item_audioStreamFormat, audioStreamFormat_audioPackFormatIDRef, item_audioPackFormat },
    { item_audioStreamFormat, audioStreamFormat_audioTrackFormatIDRef, item_audioTrackFormat },
    { item_audioTrack, audioTrack_audioTrackUIDRef, item_audioTrackUID },
};
#endif //MEDIAINFO_CONFORMANCE

// First value of each line is the line count
static const int8u audioPackFormat_2_audioChannelFormatIDRef_Table[] = {
     1, 0x03,
     2, 0x01, 0x02,
     6, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
     8, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F,
    10, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
    11, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x15,
    12, 0x03, 0x01, 0x02, 0x22, 0x23, 0x0A, 0x0B, 0x1C, 0x1D, 0x28, 0x20, 0x21,
    14, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x1C, 0x1D, 0x22, 0x23, 0x1E, 0x1F, 0x24, 0x25,
    24, 0x18, 0x19, 0x03, 0x20, 0x1C, 0x1D, 0x01, 0x02, 0x09, 0x21, 0x0A, 0x0B, 0x22, 0x23, 0x0E, 0x0C, 0x1E, 0x1F, 0x13, 0x14, 0x11, 0x15, 0x16, 0x17,
     3, 0x01, 0x02, 0x03,
     4, 0x01, 0x02, 0x03, 0x09,
     5, 0x01, 0x02, 0x03, 0x05, 0x06,
     7, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x09,
     8, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x26, 0x27,
     8, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x1C, 0x1D,
    22, 0x18, 0x19, 0x03, 0x1C, 0x1D, 0x01, 0x02, 0x09, 0x0A, 0x0B, 0x22, 0x23, 0x0E, 0x0C, 0x1E, 0x1F, 0x13, 0x14, 0x11, 0x15, 0x16, 0x17,
    19, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0A, 0x0B, 0x1A, 0x1B, 0x0D, 0x0F, 0x0E, 0x10, 0x12, 0x13, 0x14, 0x1E, 0x1F,
     8, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x24, 0x25,
     8, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x13, 0x14,
    10, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x13, 0x14, 0x24, 0x25,
    12, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x24, 0x25,
    10, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x1C, 0x1D, 0x13, 0x14,
    12, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x1C, 0x1D, 0x22, 0x23, 0x1E, 0x1F,
    14, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x1C, 0x1D, 0x18, 0x19, 0x22, 0x23, 0x1E, 0x1F,
    16, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x1C, 0x1D, 0x18, 0x19, 0x22, 0x23, 0x13, 0x14, 0x1E, 0x1F,
    24, 0x18, 0x19, 0x03, 0x20, 0x1C, 0x1D, 0x01, 0x02, 0x09, 0x21, 0x0A, 0x0B, 0x22, 0x23, 0x0E, 0x0C, 0x1E, 0x1F, 0x13, 0x14, 0x11, 0x15, 0x16, 0x17,
     7, 0x01, 0x02, 0x03, 0x0A, 0x0B, 0x1C, 0x1D,
     7, 0x01, 0x02, 0x03, 0x05, 0x06, 0x0D, 0x0F,
     7, 0x01, 0x02, 0x03, 0x05, 0x06, 0x13, 0x14,
     9, 0x01, 0x02, 0x03, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
    11, 0x01, 0x02, 0x03, 0x0A, 0x0B, 0x1C, 0x1D, 0x22, 0x23, 0x1E, 0x1F,
     8, 0x01, 0x02, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
    11, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x0C,
    12, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x0C, 0x0E,
    12, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x29, 0x2A, 0x0D, 0x0F, 0x10, 0x12,
    14, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x29, 0x2A, 0x0D, 0x0F, 0x10, 0x12, 0x0C, 0x0E,
    13, 0x03, 0x01, 0x02, 0x05, 0x06, 0x0E, 0x0D, 0x0F, 0x10, 0x12, 0x15, 0x2B, 0x2C,
     0
};
static const int8u audioPackFormat_2_audioChannelFormatIDRef_Table8[] = {
     1, 0x03,
     2, 0x01, 0x02,
     6, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
     8, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F,
    10, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
    11, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x15,
    12, 0x03, 0x01, 0x02, 0x0D, 0x0F, 0x0A, 0x0B, 0x05, 0x06, 0x28, 0x20, 0x21,
    14, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x24, 0x25,
    24, 0x01, 0x02, 0x03, 0x20, 0x05, 0x06, 0x07, 0x08, 0x09, 0x21, 0x0A, 0x0B, 0x0D, 0x0F, 0x0E, 0x0C, 0x10, 0x12, 0x13, 0x14, 0x11, 0x15, 0x16, 0x17,
     3, 0x01, 0x02, 0x03,
     4, 0x01, 0x02, 0x03, 0x09,
     5, 0x01, 0x02, 0x03, 0x05, 0x06,
     7, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x09,
     8, 0x07, 0x08, 0x03, 0x04, 0x05, 0x06, 0x01, 0x02,
     8, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x05, 0x06,
    22, 0x01, 0x02, 0x03, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0D, 0x0F, 0x0E, 0x0C, 0x10, 0x12, 0x13, 0x14, 0x11, 0x15, 0x16, 0x17,
     1, 0x00,
     8, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x24, 0x25,
     8, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x13, 0x14,
    10, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x13, 0x14, 0x24, 0x25,
    12, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x24, 0x25,
    10, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x05, 0x06, 0x13, 0x14,
    12, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
    14, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x05, 0x06, 0x18, 0x19, 0x0D, 0x0F, 0x10, 0x12,
    16, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x0B, 0x05, 0x06, 0x18, 0x19, 0x0D, 0x0F, 0x13, 0x14, 0x10, 0x12,
    24, 0x18, 0x19, 0x03, 0x20, 0x05, 0x06, 0x01, 0x02, 0x09, 0x21, 0x0A, 0x0B, 0x0D, 0x0F, 0x0E, 0x0C, 0x10, 0x12, 0x13, 0x14, 0x11, 0x15, 0x16, 0x17,
     7, 0x01, 0x02, 0x03, 0x0A, 0x0B, 0x05, 0x06,
     7, 0x01, 0x02, 0x03, 0x05, 0x06, 0x0D, 0x0F,
     7, 0x01, 0x02, 0x03, 0x05, 0x06, 0x13, 0x14,
     9, 0x01, 0x02, 0x03, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
    11, 0x01, 0x02, 0x03, 0x0A, 0x0B, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
     8, 0x01, 0x02, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12,
    11, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x0C,
    12, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x0D, 0x0F, 0x10, 0x12, 0x0C, 0x0E,
    12, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x29, 0x2A, 0x0D, 0x0F, 0x10, 0x12,
    14, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x29, 0x2A, 0x0D, 0x0F, 0x10, 0x12, 0x0C, 0x0E,
    13, 0x03, 0x01, 0x02, 0x05, 0x06, 0x0E, 0x0D, 0x0F, 0x10, 0x12, 0x15, 0x16, 0x17,
     0
};

set<string> audioPackFormatID_2_audioChannelFormatIDRef (int16u audioPackFormatID_yyyy) {
    size_t Pos = 0;
    size_t i = 0;
    size_t SearchedPos = audioPackFormatID_yyyy & 0xF7FF; // 0x8xx values
    auto Table = audioPackFormatID_yyyy - SearchedPos ? audioPackFormat_2_audioChannelFormatIDRef_Table8 : audioPackFormat_2_audioChannelFormatIDRef_Table;
    for (;;) {
        const auto Count = Table[i++];
        if (!Count) {
            return {};
        }
        if (++Pos != SearchedPos) {
            i += Count;
            continue;
        }
        if (!Table[i]) {
            return {};
        }
        set<string> Result;
        for (int j = 0; j < Count; j++) {
            Result.insert("AC_000100" + Hex2String(Table[i++], 2));
        }
        return Result;
    }
}

enum atmos_audioChannelFormatName : int8s {
    Atmos_L,
    Atmos_R,
    Atmos_C,
    Atmos_LFE,
    Atmos_Lss,
    Atmos_Rss,
    Atmos_Lrs,
    Atmos_Rrs,
    Atmos_Lts,
    Atmos_Rts,
    Atmos_Ls,
    Atmos_Rs,
    Atmos_audioChannelFormatName_Max
};
struct atmos_audioChannel_Values {
    const char* Name;
    const char* SpeakerLabel;
    float       Pos0;
    float       Pos1;
    float       Pos2;
};
static const atmos_audioChannel_Values Atmos_audioChannelFormat_Content[] = {
    { "RoomCentricLeft"                 , "RC_L"    , -1      ,  1      ,  0       },
    { "RoomCentricRight"                , "RC_R"    ,  1      ,  1      ,  0       },
    { "RoomCentricCenter"               , "RC_C"    ,  0      ,  1      ,  0       },
    { "RoomCentricLFE"                  , "RC_LFE"  , -1      ,  1      , -1       },
    { "RoomCentricLeftSideSurround"     , "RC_Lss"  , -1      ,  0      ,  0       },
    { "RoomCentricRightSideSurround"    , "RC_Rss"  ,  1      ,  0      ,  0       },
    { "RoomCentricLeftRearSurround"     , "RC_Lrs"  , -1      , -1      ,  0       },
    { "RoomCentricRightRearSurround"    , "RC_Rrs"  ,  1      , -1      ,  0       },
    { "RoomCentricLeftTopSurround"      , "RC_Lts"  , -1      ,  0      ,  1       },
    { "RoomCentricRightTopSurround"     , "RC_Rts"  ,  1      ,  0      ,  1       },
    { "RoomCentricLeftSurround"         , "RC_Ls"   , -1      , -0.36397,  0       },
    { "RoomCentricRightSurround"        , "RC_Rs"   ,  1      , -0.36397,  0       },
};
static_assert(sizeof(Atmos_audioChannelFormat_Content) / sizeof(Atmos_audioChannelFormat_Content[0]) == Atmos_audioChannelFormatName_Max, IncoherencyMessage);
atmos_audioChannelFormatName Atmos_audioChannelFormat_Pos(const string& Value, bool Speaker = false) {
    const auto Value_Size = Value.size();
    for (size_t i = 0; i < Atmos_audioChannelFormatName_Max; i++) {
        const auto& Test = Speaker ? Atmos_audioChannelFormat_Content[i].SpeakerLabel : Atmos_audioChannelFormat_Content[i].Name;
        const auto Test_Size = strlen(Test);
        if (Test_Size == Value_Size && !memcmp((void*)Value.c_str(), Test, Value_Size)) {
            return (atmos_audioChannelFormatName)i;
        }
    }
    return (atmos_audioChannelFormatName)-1;
}
atmos_audioChannelFormatName Atmos_audioChannelFormat_Pos(float32 Pos0, float32 Pos1, float32 Pos2, atmos_audioChannelFormatName Prefered = (atmos_audioChannelFormatName)-1) {
    for (size_t i = 0; i < Atmos_audioChannelFormatName_Max; i++) {
        const auto& Test = Atmos_audioChannelFormat_Content[i];
        if (Test.Pos0 == Pos0 && Test.Pos1 == Pos1 && Test.Pos2 == Pos2) {
            if ((i == Atmos_Lrs && Prefered == Atmos_Ls) || (i == Atmos_Rrs && Prefered == Atmos_Rs)) {
                i = Prefered;
            }
            return (atmos_audioChannelFormatName)i;
        }
    }
    return (atmos_audioChannelFormatName)-1;
}

static const atmos_audioChannelFormatName Atmos_ChannelOrder[] = {
    (atmos_audioChannelFormatName) 2, Atmos_L, Atmos_R,
    (atmos_audioChannelFormatName) 3, Atmos_L, Atmos_R, Atmos_C,
    (atmos_audioChannelFormatName) 5, Atmos_L, Atmos_R, Atmos_C, Atmos_Ls, Atmos_Rs,
    (atmos_audioChannelFormatName) 6, Atmos_L, Atmos_R, Atmos_C, Atmos_LFE, Atmos_Ls, Atmos_Rs,
    (atmos_audioChannelFormatName) 7, Atmos_L, Atmos_R, Atmos_C, Atmos_Lss, Atmos_Rss, Atmos_Lrs, Atmos_Rrs,
    (atmos_audioChannelFormatName) 8, Atmos_L, Atmos_R, Atmos_C, Atmos_LFE, Atmos_Lss, Atmos_Rss, Atmos_Lrs, Atmos_Rrs,
    (atmos_audioChannelFormatName) 9, Atmos_L, Atmos_R, Atmos_C, Atmos_Lss, Atmos_Rss, Atmos_Lrs, Atmos_Rrs, Atmos_Lts, Atmos_Rts,
    (atmos_audioChannelFormatName)10, Atmos_L, Atmos_R, Atmos_C, Atmos_LFE, Atmos_Lss, Atmos_Rss, Atmos_Lrs, Atmos_Rrs, Atmos_Lts, Atmos_Rts,
    (atmos_audioChannelFormatName) 0
};
bool Atmos_ChannelOrder_Find(const vector<atmos_audioChannelFormatName>& List) {
    auto List_Size = List.size();
    size_t i = 0;
    for (;;) {
        const size_t ChannelCount = Atmos_ChannelOrder[i++];
        if (!ChannelCount) {
            return false;
        }
        if (ChannelCount != List_Size) {
            i += ChannelCount;
            continue;
        }
        size_t j = 0;
        for (; j < ChannelCount; j++) {
            if (List[j] != Atmos_ChannelOrder[i + j]) {
                break;
            }
        }
        if (j < ChannelCount) {
            continue;
        }
        return true;
    }
}

struct atmos_zone_Values {
    const char* Name;
    float       Values[6]; // X/Y/Z min/max
};
static const atmos_zone_Values Atmos_zone_Content[] = {
    { "ZM1"     , { -1      ,  1      , -1      , -0.41934, -0.499  ,  0.499   } },
    { "ZM2L"    , { -1      , -0.75806, -0.41934,  0.83871, -0.499  ,  0.499   } },
    { "ZM2R"    , {  0.75806,  1      , -0.41934,  0.83871, -0.499  ,  0.499   } },
    { "ZM3L"    , { -1      , -0.16129,  0.5    ,  1      , -0.499  ,  0.499   } },
    { "ZM3Lss"  , { -1      , -0.51611, -0.707  ,  0.49999, -0.499  ,  0.499   } },
    { "ZM3R"    , {  0.16129,  1      ,  0.5    ,  1      , -0.499  ,  0.499   } },
    { "ZM3Rss"  , {  0.51611,  1      , -0.707  ,  0.49999, -0.499  ,  0.499   } },
    { "ZM4"     , { -1      ,  1      , -1      ,  0.83871, -0.499  ,  0.499   } },
    { "ZM5"     , { -1      ,  1      ,  0.5    ,  1      , -0.499  ,  0.499   } },
    { "ZB"      , { -1      ,  1      , -1      ,  1      , -1      , -0.4995  } },
    { "ZT"      , { -1      ,  1      , -1      ,  1      ,  0.4995 ,  1       } },
};
const size_t Atmos_zone_Max = sizeof(Atmos_zone_Content) / sizeof(Atmos_zone_Content[0]);
size_t Atmos_zone_Pos(const string& Name, float32* Values) {
    for (size_t i = 0; i < Atmos_zone_Max; i++) {
        const auto& Test = Atmos_zone_Content[i];
        if (Test.Name == Name) {
            bool IsNok = false;
            for (size_t j = 0; j < 6; j++) {
                if (Test.Values[j] != Values[j]) {
                    IsNok = true;
                }
            }
            if (!IsNok) {
                return i;
            }
        }
    }
    return (size_t)-1;
}

string CraftName(const char* Name, bool ID = false) {
    if (Name)
        return (ID && !strcmp(Name, "Track")) ? "track" : ((Name && Name[0] < 'a' ? "audio" : "") + string(Name));
    else
        return "";
}

enum class E {
    Present0,
    Present1,
    Present2,
    Form,
    Permitted,
    Size
};
enum class e {
    Magic, // 0
    ErrorType,
    AttEle, // bit 7 = 1 means attribute
    Opt0,
    Max
};

//---------------------------------------------------------------------------
// An error is a conformance message (identifier and arguments) at a path (":item0:element:")
// The path is the field of the message in the catalog, after the path of the item the error is added to
// Errors about the presence or the value of an attribute or of an element have a compact path instead (first byte 0, see the "e" enum), their message is known when they are filled
struct adm_error {
    string              Path;
    conformance::id     Id = conformance::None;
    conformance::args   Args;
};
static adm_error Adm_Message(conformance::id Id, conformance::args Args) {
    adm_error Error;
    Error.Path = ':';
    Error.Id = Id;
    Error.Args = std::move(Args);
    #if MEDIAINFO_CONFORMANCE
    for (const auto C : conformance::Field_Get(Id, Error.Args)) {
        Error.Path += C == ' ' ? ':' : C;
    }
    if (Error.Path.size() > 1) {
        Error.Path += ':';
    }
    #endif //MEDIAINFO_CONFORMANCE
    return Error;
}
static adm_error operator+(string Path, adm_error Error) { // Path computed by the caller instead of the field of the catalog
    Error.Path = std::move(Path);
    return Error;
}

struct Item_Struct {
    vector<string> Attributes;
    bitset<64> Attributes_Present;
    vector<vector<string> > Elements;
    vector<adm_error> Errors[error_Type_Max][source_Max];
    bool IsFromElement = false; // audioTrack: from an audioTrack element, not added for a track index without audioTrack

    void AddError(error_Type Type, adm_error NewValue, source Source = Source_ADM)
    {
        auto& Error = Errors[Type][Source];
        if (Error.size() < 9) {
            Error.push_back(std::move(NewValue));
        }
        else if (Error.size() == 9) {
            if (!NewValue.Path.empty() && NewValue.Path[0] == ':') {
                //More errors are not listed, only their place
                if (NewValue.Path.size() < 5 || NewValue.Path.compare(NewValue.Path.size() - 5, 5, "[...]")) { //Not if it is already a place with more errors
                    NewValue.Path += "[...]";
                }
                NewValue.Id = conformance::None;
                NewValue.Args.clear();
                Error.push_back(std::move(NewValue));
            }
            else if (!NewValue.Path.empty() && !NewValue.Path[(size_t)e::Magic]) {
                //More errors about attributes or elements are not listed, the general compliance of the item is their place
                NewValue.Path = "[...]";
                NewValue.Id = conformance::None;
                NewValue.Args.clear();
                Error.push_back(std::move(NewValue));
            }
        }
    }
    void AddError(error_Type Error_Type, item Item_Type, size_t i, adm_error NewValue, source Source = Source_ADM) {
        NewValue.Path.insert(0, ':' + CraftName(item_Infos[Item_Type].Name) + (i != (size_t)-1 ? to_string(i) : ""));
        AddError(Error_Type, std::move(NewValue), Source);
    }
    void AddError(error_Type Error_Type, size_t Item_Type, size_t i, adm_error NewValue, source Source = Source_ADM) {
        AddError(Error_Type, (item)Item_Type, i, std::move(NewValue), Source);
    }
    void AddError(error_Type Error_Type, int8u AttEle, E Error_Value, int8u Opt0, source Source = Source_ADM) {
        adm_error NewValue;
        NewValue.Path.resize((size_t)e::Max);
        NewValue.Path[(size_t)e::ErrorType] = (char)Error_Value;
        NewValue.Path[(size_t)e::AttEle] = (char)AttEle;
        NewValue.Path[(size_t)e::Opt0] = (char)Opt0;
        AddError(Error_Type, std::move(NewValue), Source);
    }
    void AddError(error_Type Error_Type, int8u AttEle, E Error_Value, file_adm_private* File_Adm_Private, const string& Opt0, source Source = Source_ADM);
};

struct Items_Struct {
    void Init(size_t Strings_Size_, size_t Elements_Size_) {
        Attributes_Size = Strings_Size_;
        Elements_Size =Elements_Size_;
    }

    Item_Struct& New()
    {
        Items.resize(Items.size() + 1);
        Item_Struct& Item = Items.back();
        Item.Attributes.resize(Attributes_Size);
        Item.Elements.resize(Elements_Size);
        return Item;
    }

    vector<Item_Struct> Items;
    size_t Attributes_Size{};
    size_t Elements_Size{};
};

static string Apply_Init(File__Analyze& F, const char* Name, size_t i, const Items_Struct& /*audioProgramme_List*/, Ztring Summary) {
    string P = Name + to_string(i);
    F.Fill(Stream_Audio, 0, P.c_str(), Summary.empty() ? __T("Yes") : Summary);
    F.Fill(Stream_Audio, 0, (P + " Pos").c_str(), i);
    F.Fill_SetOptions(Stream_Audio, 0, (P + " Pos").c_str(), "N NIY");
    return P;
}

static void Apply_SubStreams(File__Analyze& F, const string& P_And_LinkedTo, Item_Struct& Source, size_t i, Items_Struct& Dest, bool NoError) {
    ZtringList SubstreamPos, SubstreamNum;
    for (size_t j = 0; j < Source.Elements[i].size(); j++) {
        const string& ID = Source.Elements[i][j];
        size_t Pos = -1;
        for (size_t k = 0; k < Dest.Items.size(); k++) {
            if (Dest.Items[k].Attributes[0] == ID) {
                Pos = k;
                break;
            }
        }
        if (Pos == (size_t)-1) {
            // Trying case insensitive, this is permitted by specs
            auto Start = ID.rfind('_');
            if (Start != string::npos) {
                auto ID_Up = ID;
                for (size_t i = Start; i < ID_Up.size(); i++) {
                    auto& Letter = ID_Up[i];
                    if (Letter >= 'A' && Letter <= 'F') {
                        Letter += 'a' - 'A';
                    }
                }
                for (size_t k = 0; k < Dest.Items.size(); k++) {
                    auto Target_Up = Dest.Items[k].Attributes[0];
                    for (size_t i = Start; i < Target_Up.size(); i++) {
                        auto& Letter = Target_Up[i];
                        if (Letter >= 'A' && Letter <= 'F') {
                            Letter += 'a' - 'A';
                        }
                    }
                    if (Target_Up == ID_Up) {
                        Pos = k;
                        break;
                    }
                }
            }
        }
        if (Pos == (size_t)-1) {
            auto LinkedTo_Pos = P_And_LinkedTo.find(" LinkedTo_TrackUID_Pos");
            auto HasTransport = !F.Retrieve_IsEmpty(Stream_Audio, 0, "Transport0");
            if (!NoError && HasTransport && LinkedTo_Pos != string::npos) { // TODO: better way to avoid common definitions
                if (LinkedTo_Pos) {
                    auto Sub_Pos = P_And_LinkedTo.rfind(' ', LinkedTo_Pos - 1);
                    if (Sub_Pos != string::npos) {
                        bool Target_Found = false;
                        auto Start = ID.rfind('_');
                        if (Start != string::npos) {
                            auto Not0 = ID.find_last_not_of('0');
                            Target_Found = Start == Not0; // Fake: ID 00000000 means not available, we don't raise an error for them
                        }
                        if (!Target_Found) {
                            Source.Errors[Warning][Source_ADM].push_back(Adm_Message(conformance::Adm_audioTrackUIDRef_MissingDescription, {{"id", ID}}));
                        }
                    }
                }
            }
            continue;
        }
        SubstreamPos.push_back(Ztring::ToZtring(Pos));
        SubstreamNum.push_back(Ztring::ToZtring(Pos + 1));
    }
    if (SubstreamPos.empty())
        return;
    SubstreamPos.Separator_Set(0, __T(" + "));
    F.Fill(Stream_Audio, 0, P_And_LinkedTo.c_str(), SubstreamPos.Read());
    F.Fill_SetOptions(Stream_Audio, 0, P_And_LinkedTo.c_str(), "N NIY");
    SubstreamNum.Separator_Set(0, __T(" + "));
    F.Fill(Stream_Audio, 0, (P_And_LinkedTo + "/String").c_str(), SubstreamNum.Read());
    F.Fill_SetOptions(Stream_Audio, 0, (P_And_LinkedTo + "/String").c_str(), "Y NIN");
}

void CheckInt(const string& Value, size_t Min, size_t Max, Item_Struct& Item, const char* Name, source Source)
{
    char* End;
    auto Value_Int = strtoul(Value.c_str(), &End, 10);
    if (to_string(Value_Int) != Value) {
        Item.AddError(Error, Adm_Message(conformance::Adm_AttributeNumber_Malformed, {{"name", Name}, {"actual", Value}}), Source);
    }
    else if (Min <= Max && (Value_Int < Min || Value_Int > Max)) {
        Item.AddError(Error, Adm_Message(Min != Max ? conformance::Adm_AttributeNumber_NotPermittedRange : conformance::Adm_AttributeNumber_NotPermitted, {{"name", Name}, {"actual", Value}, {"min", Min}, {"max", Max}}), Source);
    }
}

void CheckInt(const vector<string>& Values, size_t Min, size_t Max, Item_Struct& Item, const char* Name, source Source, bool LastOnly = false)
{
    for (size_t i = LastOnly ? (Values.size() - 1) : 0; i < Values.size(); i++) {
        auto& Value = Values[i];
        char* End;
        auto Value_Int = strtoul(Value.c_str(), &End, 10);
        if (to_string(Value_Int) != Value) {
            Item.AddError(Error, Adm_Message(conformance::Adm_ElementNumber_Malformed, {{"name", Name}, {"actual", Value}}), Source);
        }
        else if (Min <= Max && (Value_Int < Min || Value_Int > Max)) {
            Item.AddError(Error, Adm_Message(Min != Max ? conformance::Adm_ElementNumber_NotPermittedRange : conformance::Adm_ElementNumber_NotPermitted, {{"name", Name}, {"actual", Value}, {"min", Min}, {"max", Max}}), Source);
        }
    }
}

void CheckInt(const vector<string>& Values, const int8u* List, Item_Struct& Item, const char* Name, source Source)
{
    for (size_t i = 0; i < Values.size(); i++) {
        auto& Value = Values[i];
        char* End;
        auto Value_Int = strtoul(Value.c_str(), &End, 10);
        if (to_string(Value_Int) != Value) {
            Item.AddError(Error, Adm_Message(conformance::Adm_ElementNumber_Malformed, {{"name", Name}, {"actual", Value}}), Source);
            return;
        }
        auto IsValid = false;
        const auto Size = List[0];
        if (!Size) {
            return;
        }
        List++;
        for (size_t i = 0; i < Size; i++) {
            if (List[i] == Value_Int) {
                IsValid = true;
            }
        }
        if (!IsValid) {
            string ListString;
            for (size_t i = 0; i < Size; i++) {
                ListString += to_string(List[i]);
                ListString += " or ";
            }
            ListString.resize(ListString.size() - 4);
            Item.AddError(Error, Adm_Message(conformance::Adm_ElementNumber_NotPermittedList, {{"name", Name}, {"actual", Value}, {"expected", ListString}}), Source);
        }
    }
}

//***************************************************************************
// Private class
//***************************************************************************

class tfsxml
{
public:
    void Enter();
    void Leave();
    int Init(const void* const Buffer, size_t Buffer_Size);
    int Resynch(const string& Value);
    int NextElement();
    int Attribute();
    int Value();
    bool IsInit() { return IsInit_; }
    size_t Remain() { return (size_t)p.len; }

private:
    tfsxml_string p = {};

public:
    tfsxml_string b = {}, v = {};

//private:
    string Code[16] = {};
    set<string> Extra[16];
    int8u Level = 0;
    int8u Level_Max = 0;
    bool IsInit_ = false;
    bool MustEnter = false;
    bool ParsingAttr = false;
    size_t* File_Buffer_Size_Hint_Pointer = {};
};

enum cartesion_test : int8_t {
    cartesian_unknown,
    cartesian_alreadyincoherent,
    cartesian_0,
};

struct channel_list {
    size_t              BlockPos;
    vector<string>      List;
};

struct channel_outputChannelFormatIDRef {
    size_t              BlockPos;
    string              outputChannelFormatIDRef;
};

// Information about an audioChannelFormat collected during audioBlockFormat parsing, for EBU profiles checks
struct ebu_channelformat_info {
    int8u Coordinates = 0; // Bit 0 = polar, bit 1 = Cartesian
    bool UsesScreen = false;
    bool ImportanceVaries = false;
    string speakerLabel;
    string importance;
};

class file_adm_private : public tfsxml
{
public:
    // In
    bool IsSub{};

    // Out
    Items_Struct Items[item_Max];
    string Version_String;
    string Version_S_String;
    uint8_t Version = 0;
    uint8_t Version_S = -1; // S-ADM
    bool IsAtmos = false;
    schema Schema = Schema_Unknown;
    bool DolbyProfileCanNotBeVersion1 = false;
    bool IsPartial = false;
    bool IsLocalTimeReference = false;
    cartesion_test CartesianAlreadyNotCoherent = cartesian_unknown;
    TimeCode LastBlockFormatEnd;
    TimeCode LastBlockFormatEnd_S;
    TimeCode Ebu_LastBlockFormatEnd;
    int64s Ebu_BlockFormat_z_Previous = -1;
    vector<ebu_channelformat_info> Ebu_ChannelFormat_Infos;
    vector<size_t> Ebu_Renderer_Programme; // audioProgramme of each authoringInformation renderer, -1 for loudnessMetadata renderer
    vector<vector<channel_list>> ChannelFormat_Matrix_coefficients;
    vector<vector<channel_list>> ChannelFormat_Matrix_outputChannelFormatIDRefs;
    vector<string> coefficients;
    set<string> coefficients_Unique; // Same content as coefficients, for quick uniqueness test
    vector<profile_info> profileInfos;
    map<string, string> More;
    float32 FrameRate_Sum = 0;
    float32 FrameRate_Den = 0;
    vector<char> loudnessMetadata_Source;
    vector<size_t> ChannelFormat_BlockFormat_ReduceCount;
    string OldLocale;
    vector<string> Errors_Tips[error_Type_Max][source_Max];
    File_Adm::broadcast_metadata BroadcastMetadata; // ITU-R BS.2088-2 11
    int8u BroadcastMetadata_DescriptionType = 0; // 0 = no typeDefinition, 1 = bext, 2 = ubxt, 3 = other
    bool BroadcastMetadata_IsUmid = false;
    bool BroadcastMetadata_IsCodingHistory = false;

    file_adm_private()
    {
        auto OldLocale_Temp = setlocale(LC_NUMERIC, nullptr);
        if (OldLocale_Temp && (*OldLocale_Temp != 'C' || *(OldLocale_Temp + 1))) {
            OldLocale = OldLocale_Temp;
            setlocale(LC_NUMERIC, "C");
        }

        # define STRUCTS(NAME) \
            Items[item_##NAME].Init(NAME##_Attribute_Max, NAME##_Element_Max);

        STRUCTS(root);
        STRUCTS(audioFormatExtended);
        STRUCTS(audioProgramme);
        STRUCTS(audioContent);
        STRUCTS(audioObject);
        STRUCTS(audioPackFormat);
        STRUCTS(audioChannelFormat);
        STRUCTS(audioTrackUID);
        STRUCTS(audioTrackFormat);
        STRUCTS(audioStreamFormat);
        STRUCTS(profileList);
        STRUCTS(tagList);
        STRUCTS(frameHeader);
        STRUCTS(frameFormat);
        STRUCTS(transportTrackFormat);
        STRUCTS(audioTrack);
        STRUCTS(changedIDs);
        STRUCTS(audioProgrammeLabel);
        STRUCTS(loudnessMetadata);
        STRUCTS(renderer);
        STRUCTS(audioProgrammeReferenceScreen);
        STRUCTS(screenCentrePosition);
        STRUCTS(screenWidth);
        STRUCTS(authoringInformation);
        STRUCTS(referenceLayout);
        STRUCTS(audioContentLabel);
        STRUCTS(dialogue);
        STRUCTS(audioObjectLabel);
        STRUCTS(audioComplementaryObjectGroupLabel);
        STRUCTS(audioObjectInteraction);
        STRUCTS(gainInteractionRange);
        STRUCTS(positionInteractionRange);
        STRUCTS(audioBlockFormat);
        STRUCTS(gain);
        STRUCTS(headphoneVirtualise);
        STRUCTS(position);
        STRUCTS(positionOffset);
        STRUCTS(channelLock);
        STRUCTS(objectDivergence);
        STRUCTS(jumpPosition);
        STRUCTS(zoneExclusion);
        STRUCTS(zone);
        STRUCTS(matrix);
        STRUCTS(coefficient);
        STRUCTS(alternativeValueSet);
        STRUCTS(frequency);
        STRUCTS(profile);
        STRUCTS(tagGroup);
        STRUCTS(tag);
        STRUCTS(profileList_audioFormatExtended);
        STRUCTS(profileList_frameHeader);
        STRUCTS(dbmd);
        STRUCTS(metadataSegment);
        STRUCTS(dolbyE);
        STRUCTS(ac3Program);
        STRUCTS(encodeParameters);
        STRUCTS(programInfo);
        STRUCTS(langCode);
        STRUCTS(audioProdInfo);
        STRUCTS(extBsi1e);
        STRUCTS(extBsi2e);
        STRUCTS(compr1);
        STRUCTS(dynRng1);
    }

    ~file_adm_private()
    {
        if (!OldLocale.empty()) {
            setlocale(LC_NUMERIC, OldLocale.c_str());
        }
    }

    // Actions
    int parse(const void* const Buffer, size_t Buffer_Size);
    void clear();

    // Helpers
    void chna_Add(int32u Index, const string& TrackUID)
    {
        if (!Index || Index > 0x10000)
            return;
        if (Items[item_audioTrack].Items.empty())
            Items[item_audioTrack].Init(audioTrack_Attribute_Max, audioTrack_Element_Max);
        while (Items[item_audioTrack].Items.size() < Index)
            Items[item_audioTrack].New();
        Item_Struct& Item = Items[item_audioTrack].Items[Index - 1];
        Item.Elements[audioTrack_audioTrackUIDRef].push_back(TrackUID);
    }

    map<int32u, pair<string, int32u> > chna_Streams; // Index of chna_Add, ID of the stream of the container and channel in this stream

    // Tracks of each transport: index of the track in the transport (from trackID if valid, else after the previous track), position in Items[item_audioTrack]
    vector<map<size_t, size_t> > Transports_Tracks_Get()
    {
        auto& Tracks = Items[item_audioTrack].Items;
        vector<size_t> Counts;
        size_t Count_Total = 0;
        for (const auto& Transport : Items[item_transportTrackFormat].Items) {
            Counts.push_back(Transport.Elements[transportTrackFormat_audioTrack].size());
            Count_Total += Counts.back();
        }
        const auto IsPerTransport = chna_Streams.empty() && Count_Total == Tracks.size() && all_of(Tracks.begin(), Tracks.end(), [](const Item_Struct& Track) { return Track.IsFromElement; });
        const auto WithID_Count = IsPerTransport || Counts.empty() ? Tracks.size() : Counts.front();
        if (!IsPerTransport) {
            Counts.assign(Tracks.empty() ? 0 : 1, Tracks.size()); // The tracks are from e.g. BW64 chna, not from the transports
        }

        vector<map<size_t, size_t> > Transports_Tracks;
        Tracks_IndexCount = 0;
        size_t Track_Pos = 0;
        for (const auto Count : Counts) {
            Transports_Tracks.emplace_back();
            auto& Transport_Tracks = Transports_Tracks.back();
            size_t Index_Next = 0;
            for (const auto End = Track_Pos + Count; Track_Pos < End; Track_Pos++) {
                auto Index = Tracks[Track_Pos].IsFromElement ? Index_Next : Track_Pos; // Position is already the index if from e.g. BW64 chna
                if (Track_Pos < WithID_Count) {
                    const auto trackID = Ztring().From_UTF8(Tracks[Track_Pos].Attributes[audioTrack_trackID].c_str()).To_int32u();
                    if (trackID && trackID <= 0x10000) {
                        Index = trackID - 1;
                    }
                }
                Index_Next = max(Index_Next, Index) + 1;
                const auto Inserted = Transport_Tracks.emplace(Index, Track_Pos);
                if (!Inserted.second) { // Same index as a previous track, both are kept
                    auto& Refs = Tracks[Inserted.first->second].Elements[audioTrack_audioTrackUIDRef];
                    auto& Refs_New = Tracks[Track_Pos].Elements[audioTrack_audioTrackUIDRef];
                    Refs.insert(Refs.end(), Refs_New.begin(), Refs_New.end());
                    Refs_New.clear();
                }
            }
            Tracks_IndexCount += Index_Next;
        }
        return Transports_Tracks;
    }
    size_t Tracks_IndexCount = 0; // Count of track indexes of all transports, including the ones without track

    void chna_Stream(int32u Index, const string& StreamID, int32u Channel)
    {
        if (!Index || Index > 0x10000 || !Channel)
            return;
        chna_Streams[Index] = { StreamID, Channel };
    }

    void Check_Attributes_NotPartOfSpecs(size_t Type, size_t Pos, const tfsxml_string& b, Item_Struct& Content, const char* SubElement = nullptr)
    {
        Content.AddError(Warning, Adm_Message(conformance::Adm_Attribute_NotExpected, {{"item", CraftName(item_Infos[Type].Name)}, {"pos", Pos}, {"x", (SubElement ? (string(":") + SubElement) : "")}, {"name", tfsxml_decode(b)}}));
    }

    void Check_Elements_NotPartOfSpecs(size_t Type, size_t Pos, const tfsxml_string& b, Item_Struct& Content)
    {
        Content.AddError(Warning, Adm_Message(conformance::Adm_Element_NotExpected, {{"item", CraftName(item_Infos[Type].Name)}, {"pos", Pos}, {"name", tfsxml_decode(b)}}));
    }

//private:

    int coreMetadata();
    int format();
    int audioFormatExtended();
    int dbmd();
    int frameHeader();

    // Common definitions
    vector<string> audioChannelFormatIDRefs;

    // Temp
    vector<size_t> Attributes_Counts[16];
};

void tfsxml::Enter() {
    if (Level == Level_Max) {
        if (MustEnter) {
            return;
        }
        MustEnter = true;
        Level++;
        Level_Max = Level;
    }
    else {
        Level++;
    }
}

void tfsxml::Leave() {
    b.len = 0;
    v.len = 0;
    IsInit_ = false;
    MustEnter = false;
    if (Level != (decltype(Level))-1) {
        Level--;
        Level_Max = Level;
    }
}


int tfsxml::Init(const void* const Buffer, size_t Buffer_Size) {
    if (!p.buf)
    {
        int Result = tfsxml_init(&p, Buffer, Buffer_Size, 0);
        if (Result) {
            return Result;
        }
    }
    else
    {
        p.buf = (const char*)Buffer;
        p.len = Buffer_Size;
    }
    return 0;
}

int tfsxml::Resynch(const string& Value) {
    for (size_t i = 0; i < Level_Max; i++) {
        if (Code[i] != Value) {
            continue;
        }
        Level_Max = i + 1;
        IsInit_ = false;
        MustEnter = false;
        ParsingAttr = false;
        p.flags = 0; // Parsing restarts between 2 elements, the XML parser state from before the jump is no more valid
        return 0;
    }
    return 1;
}

int tfsxml::NextElement() {
    IsInit_ = false;
    if (MustEnter && Level == Level_Max + ParsingAttr) {
        int Result;
        if (Level > 1)
            Result = tfsxml_enter(&p);
        else
            Result = 0;
        if (Result > 0) {
            Level = 0;
            return Result;
        }
        MustEnter = false;
        if (Result) {
            return Result;
        }
    }
    if (Level == Level_Max + ParsingAttr) {
        auto Result = tfsxml_next(&p, &b);
        if (Result < 0) {
            return Result;
        }
        if (Result > 0) {
            Level = 0;
            return Result;
        }
        IsInit_ = true;
        Code[Level] = tfsxml_decode(b);
        Code[Level + 1].clear();
    }
    else {
        b.buf = Code[Level].c_str();
        b.len = Code[Level].size();
    }
    return 0;
}

int tfsxml::Attribute() {
    IsInit_ = false;
    if (Level == Level_Max) {
        auto Result = tfsxml_attr(&p, &b, &v);
        if (Result > 0) {
            ParsingAttr = true;
            Level = 0;
            return Result;
        }
        ParsingAttr = false;
        return Result;
    }
    return -1;
}

int tfsxml::Value() {
    auto Result = tfsxml_value(&p, &v);
    if (Result > 0) {
        ParsingAttr = true;
        Level = 0;
        return Result;
    }
    ParsingAttr = false;
    if (Result < 0) {
        v.len = 0; // Element without content, the previous value (possibly in a buffer already released) is not kept
    }
    return Result;
}


//---------------------------------------------------------------------------
void Item_Struct::AddError(error_Type Error_Type, int8u AttEle, E Error_Value, file_adm_private* File_Adm_Private, const string& Opt0, source Source) {
    auto& Tips = File_Adm_Private->Errors_Tips[Error_Type][Source];
    auto Tips_Size = Tips.size();
    if (Tips_Size < 255) {
        Tips.push_back(Opt0);
    }
    else {
        Tips_Size = 255;
    }
    AddError(Error_Type, AttEle, Error_Value, (int8u)Tips_Size, Source);
}

//---------------------------------------------------------------------------
static void MoveErrors (file_adm_private* File_Adm_Private, item Up_Type) {
    auto& Items = File_Adm_Private->Items;
    auto& Ups = Items[Up_Type].Items;
    auto& Up = Ups.back();
    size_t i = Ups.size() - 1;
    const auto Up_Infos_Ptr = item_Infos[Up_Type].Element_Infos;
    if (Up_Infos_Ptr) {
        const auto* Up_Infos = Up_Infos_Ptr;
        for (size_t j = 0; j < Items[Up_Type].Elements_Size; j++) {
            const auto& Up_Info = Up_Infos[j];
            if (!Up_Info.LinkedItem) {
                continue;
            }
            const auto& Elements = Up.Elements[j];
            size_t Count = Elements.size();
            auto& Sources = Items[Up_Info.LinkedItem].Items;
            const auto k_Start = Sources.size() - Count;
            for (size_t k = k_Start; k < Sources.size(); k++) {
                auto& Item = Sources[k];
                for (size_t Error_Type = 0; Error_Type < error_Type_Max; Error_Type++) {
                    for (size_t Source = 0; Source < source_Max; Source++) {
                        for (auto& Error : Item.Errors[Error_Type][Source]) {
                            if (!Error.Path[0]) {
                                Error.Path += (char)Up_Info.LinkedItem;
                                Error.Path += (char)(k - k_Start);
                            }
                            else {
                                //The element and its index are added if the path does not start with them
                                string Intermediate;
                                string Intermediate2 = ':' + CraftName(Up_Info.Name);
                                if (Error.Path.rfind(Intermediate2, 0) || Error.Path.size() <= Intermediate2.size() || !isdigit(Error.Path[Intermediate2.size()])) {
                                    Intermediate = Intermediate2 + to_string(k - k_Start);
                                }
                                if (Error.Path[0] != ':') { // "[...]" of the item, it becomes a path to the general compliance of the item
                                    Intermediate += ":GeneralCompliance:";
                                }
                                Error.Path.insert(0, ':' + CraftName(item_Infos[Up_Type].Name) + to_string(i) + Intermediate);
                            }
                            Up.AddError((error_Type)Error_Type, std::move(Error), (source)Source);
                        }
                        Item.Errors[Error_Type][Source].clear();
                    }
                }
            }
        }
    }
}

//---------------------------------------------------------------------------
static type GetType(file_adm_private* File_Adm_Private, const item item_Type, size_t i);

//---------------------------------------------------------------------------
static bool CheckErrors_ID(file_adm_private* /*File_Adm_Private*/, const string& ID, const item_info& ID_Start, vector<Item_Struct>* Items = nullptr, const char* Sub = nullptr)
{
    auto BeginSize = strlen(ID_Start.ID_Begin);
    const auto Flags = ID_Start.ID_Flags;
    auto MiddleSize = (Flags[item_info::Flags_ID_YX] || Flags[item_info::Flags_ID_V]) ? 8 : (Flags[item_info::Flags_ID_W] ? 4 : 0);
    static const int end_size[] = { 0, 2, 4, 8 };
    auto EndSize = end_size[Flags[item_info::Flags_ID_Z1] + Flags[item_info::Flags_ID_Z2] * 2];
    if (!MiddleSize && !EndSize && ID.size() > BeginSize) {
        EndSize = ID.size() - BeginSize - 1;
    }
    if (ID.size() >= 14 && !strcmp(ID_Start.Name, "frameFormat")) {
        if (ID[11] != '_') {
            // Specs: "Any software that reads S-ADM files should tolerate both 8-digit and 11-digit variants of frameFormatID"
            MiddleSize += 3;
        }
        if (ID[ID.size() - 3] == '_') {
            // _zz is optional
            EndSize = 2;
        }
    }
    auto TotalMiddleSize = MiddleSize ? (1 + MiddleSize) : 0;
    auto TotalEndSize = EndSize ? (1 + EndSize) : 0;
    if (ID.size() == BeginSize + TotalMiddleSize + TotalEndSize
        && !ID.compare(0, BeginSize, ID_Start.ID_Begin, 0, BeginSize)
        && ID[BeginSize] == '_'
        && IsHexaDigit(ID, BeginSize + 1, MiddleSize)
        && (!EndSize || ID[BeginSize + TotalMiddleSize] == '_')
        && IsHexaDigit(ID, BeginSize + TotalMiddleSize + 1, EndSize)
        ) {
        return false;
    }
    if (Items) {
        string Middle;
        if (Flags[item_info::Flags_ID_YX]) {
            Middle.append(4, 'y');
            Middle.append(4, 'x');
        }
        if (Flags[item_info::Flags_ID_W]) {
            Middle.append(4, 'w');
        }
        if (Flags[item_info::Flags_ID_V]) {
            Middle.append(8, 'v');
        }
        string End;
        if (EndSize) {
            End.append(EndSize, 'z');
        }
        string Message;
        if (Sub) {
            Message += ':';
            Message += Sub;
            auto Index_Pos = Message.find(':', 1);
            if (Index_Pos != string::npos) {
                Message.insert(Index_Pos, to_string(Items->size() - 1));
            }
            Message += ':';
        }
        string Form;
        if (BeginSize) {
            Form.append(ID_Start.ID_Begin, BeginSize);
        }
        Form += '_';
        if (!Middle.empty()) {
            Form += Middle;
        }
        if (!Middle.empty() && !End.empty()) {
            Form += '_';
        }
        if (!End.empty()) {
            Form += End;
        }
        string Digits;
        if (!Middle.empty()) {
            Digits += Middle;
        }
        if (!Middle.empty() && !End.empty()) {
            Digits += " and ";
        }
        if (!End.empty()) {
            Digits += End;
        }
        Items->back().Errors[Error][Source_ADM].push_back(Message + Adm_Message(conformance::Adm_ID_MalformedForm, {{"actual", ID}, {"form", Form}, {"digits", Digits}}));
    }
    return true;
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
static void CheckErrors_ID_Additions(file_adm_private* File_Adm_Private, item item_Type, size_t i) {
    const bool IsAtmos = File_Adm_Private->IsAtmos;
    auto& Item = File_Adm_Private->Items[item_Type].Items[i];
    const auto& ID = Item.Attributes[item_Infos[item_Type].ID_Pos];
    if (IsAtmos && !CheckErrors_ID(File_Adm_Private, ID, item_Infos[item_Type])) {
        const auto Flags = item_Infos[item_Type].ID_Flags;
        if (Flags[item_info::Flags_ID_YX]) {
            auto xxxx = ID.substr(strlen(item_Infos[item_Type].ID_Begin) + 5, 4);
            if (xxxx[0] == '0' || xxxx == "1000") {
                Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_IDxxxx_NotPermitted, {{"name", CraftName(item_Infos[item_Type].Name, true)}, {"actual", xxxx}}), Source_Atmos_1_0);
            }
        }
        if (Flags[item_info::Flags_ID_W]) {
            auto wwww = ID.substr(strlen(item_Infos[item_Type].ID_Begin) + 1, 4);
            auto wwww_int = strtoul(wwww.c_str(), nullptr, 16);
            const char* min;
            if (item_Type == item_audioObject && GetType(File_Adm_Private, item_Type, i) == Type_Objects) {
                min = "100b";
            }
            else {
                min = "1001";
            }
            const char* max;
            switch (item_Type)
            {
            case item_audioProgramme: max = "1001"; break;
            case item_audioObject: max = "1080"; break;
            default: max = "FFFF"; break;
            }
            auto min_int = strtoul(min, nullptr, 16);
            auto max_int = strtoul(max, nullptr, 16);
            if ((!i || i - 1 < max_int - min_int) && (wwww_int <= 0x1000 || wwww_int < min_int || wwww_int > max_int)) {
                Item.AddError(Error, item_Type, i, Adm_Message(min_int == 0x100b ? conformance::Adm_IDwwww_NotPermittedForObjects : conformance::Adm_IDwwww_NotPermitted, {{"name", CraftName(item_Infos[item_Type].Name, true)}, {"actual", wwww}, {"min", min}, {"max", max}}), Source_Atmos_1_0);
            }
        }
        if (Flags[item_info::Flags_ID_Z1] && !Flags[item_info::Flags_ID_Z2]) {
            if (ID[12] != '0' || ID[13] != '1') { // zz != 01
                Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_IDzz_NotPermitted, {{"name", CraftName(item_Infos[item_Type].Name, true)}, {"actual", ID.substr(12, 2)}}), Source_Atmos_1_0);
            }
        }
        if (Flags[item_info::Flags_ID_V]) {
            auto vvvvvvvv = ID.substr(strlen(item_Infos[item_Type].ID_Begin) + 1, 8);
            if (vvvvvvvv == "00000000") {
                Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_IDvvvvvvvv_NotPermitted, {{"x", (item_Type == item_audioTrackUID ? "U" : ("" + CraftName(item_Infos[item_Type].Name, true)))}, {"name", item_Type == item_audioTrackUID ? "U" : ("" + CraftName(item_Infos[item_Type].Name))}, {"actual", vvvvvvvv}}), Source_Atmos_1_0);
            }
        }
    }
};

//---------------------------------------------------------------------------
#if defined(_MSC_VER)
#pragma warning( push )
#pragma warning( disable : 26813 ) //false positive "Use 'bitwise and' to check if a flag is set."
#endif
static void CheckErrors_formatLabelDefinition(file_adm_private* File_Adm_Private, item item_Type, size_t i, const label_info& label_Info) {
    const bool IsAtmos = File_Adm_Private->IsAtmos;
    auto& Item = File_Adm_Private->Items[item_Type].Items[i];
    const auto Label_Present = Item.Attributes_Present[label_Info.Label_Pos];
    const auto Definition_Present = Item.Attributes_Present[label_Info.Definition_Pos];
    const auto& Label = Item.Attributes[label_Info.Label_Pos];
    const auto& Definition = Item.Attributes[label_Info.Definition_Pos];
    const auto Style = label_Info.Label_Style;
    const auto List = (Style == (style)-1) ? nullptr : Style_Infos[Style].formatDefinition_List;
    const unsigned long List_Size = (Style == (style)-1) ? 0 : Style_Infos[Style].formatDefinition_Size;
    unsigned long formatLabel_Int = (unsigned long)-1;
    const string LabelName = item_Infos[item_Type].Attribute_Infos[label_Info.Label_Pos].Name;
    const string DefinitionName = item_Infos[item_Type].Attribute_Infos[label_Info.Definition_Pos].Name;

    if (Label_Present) {
        if (Label.size() != 4 || !IsHexaDigit(Label, 0, 4)) {
            Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_Label_Malformed, {{"label", LabelName},{"actual", Label}}));
        }
        else {
            formatLabel_Int = strtoul(Label.c_str(), nullptr, 16);
            if (formatLabel_Int && formatLabel_Int > List_Size) {
                Item.AddError(Warning, item_Type, i, Adm_Message(conformance::Adm_Label_NotExpected, {{"label", LabelName},{"actual", Label}}));
            }
            else if (Definition_Present && List && formatLabel_Int && formatLabel_Int <= List_Size && Definition != List[formatLabel_Int - 1]) {
                Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_Definition_MismatchLabel, {{"definition", DefinitionName}, {"label", LabelName},{"actual", Definition}, {"expected", List[formatLabel_Int - 1]}, {"label_value", Label}}));
            }
            if (IsAtmos && ((Style == Style_Format && formatLabel_Int != 1) || (Style == Style_Type && formatLabel_Int != 1 && formatLabel_Int != 3))) {
                Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_Label_NotPermitted, Style == Style_Type ? conformance::args{{"label", LabelName}, {"actual", Label}, {"expected1", "0001"}, {"expected2", "0003"}} : conformance::args{{"label", LabelName}, {"actual", Label}, {"expected", "0001"}}), Source_Atmos_1_0);
            }
        }
    }

    if (Definition_Present) {
        bool IsKnown = false;
        for (size_t j = 0; j < List_Size; j++) {
            const auto& List_Item = List[j];
            if (List_Item == Definition) {
                j++;
                if (formatLabel_Int == (unsigned long)-1) {
                    formatLabel_Int = j;
                }
                else if (formatLabel_Int != j) {
                    Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_Label_MismatchDefinition, {{"label", LabelName}, {"definition", DefinitionName},{"actual", Label}, {"expected", Hex2String(j, 4)}, {"definition_value", Definition}}));
                }
                IsKnown = true;
                break;
            }
        }
        if (!IsKnown) {
            Item.AddError(Warning, item_Type, i, Adm_Message(conformance::Adm_Definition_NotExpected, {{"definition", DefinitionName},{"actual", Definition}}));
        }
        if (IsAtmos && ((Style == Style_Format && Definition != List[0]) || (Style == Style_Type && Definition != List[0] && Definition != List[2]))) {
            Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_Definition_NotPermitted, Style == Style_Type ? conformance::args{{"definition", DefinitionName}, {"actual", Definition}, {"expected1", List[0]}, {"expected2", List[2]}} : conformance::args{{"definition", DefinitionName}, {"actual", Definition}, {"expected", List[0]}}), Source_Atmos_1_0);
        }
    }

    if (label_Info.Label_Style == Style_Type && formatLabel_Int != (unsigned long)-1) {
        const auto& Item_ID = Item.Attributes[item_Infos[item_Type].ID_Pos];
        if (item_Infos[item_Type].ID_Flags[item_info::Flags_ID_YX] && !CheckErrors_ID(File_Adm_Private, Item_ID, item_Infos[item_Type])) {
            const auto Item_ID_yyyy = Item_ID.substr(strlen(item_Infos[item_Type].ID_Begin) + 1, 4);
            if ((Label_Present && Item_ID_yyyy != Label) || (Definition_Present && formatLabel_Int != strtoul(Item_ID_yyyy.c_str(), nullptr, 16))) {
                Item.AddError(Error, item_Type, i, Adm_Message(Label_Present ? conformance::Adm_IDyyyy_MismatchLabel : conformance::Adm_IDyyyy_MismatchDefinition, {{"name", CraftName(item_Infos[item_Type].Name, true)}, {"actual", Item_ID_yyyy}, {"label", LabelName}, {"label_value", Label}, {"definition", DefinitionName}, {"definition_value", Definition}}));
            }
        }
    }
};
#if defined(_MSC_VER)
#pragma warning( pop )
#endif
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
static void CheckErrors_Attributes(file_adm_private* File_Adm_Private, item Item_Type, const vector<size_t>& Attributes_Counts) {
    auto& Items = File_Adm_Private->Items[Item_Type].Items;
    const auto& Item_Info = item_Infos[Item_Type];
    const auto Attribute_Infos_Ptr = Item_Info.Attribute_Infos;
    if (!Attribute_Infos_Ptr) {
        return;
    }
    const auto* Attribute_Infos = Attribute_Infos_Ptr;
    auto& Item = Items.back();
    size_t i = Items.size() - 1;
    auto& Attributes = Item.Attributes;
    auto& Attributes_Present = Item.Attributes_Present;
    for (size_t j = 0; j < Attributes.size(); j++) {
        const auto& Info = Attribute_Infos[j];
        const auto Count = Attributes_Counts[j];
        auto Count_Max1 = Count ? 1 : Count;
        if (Count > 1) {
            Item.AddError(Error, Adm_Message(conformance::Adm_Attribute_Duplicate, {{"item", CraftName(item_Infos[Item_Type].Name)}, {"i", i}, {"attribute", CraftName(Attribute_Infos[j].Name)}, {"name", string(Attribute_Infos[j].Name)}}));
        }
        if (!Count_Max1 || Info.Flags[Atmos1] || (/*File_Adm_Private->Schema != Schema_ebuCore_2014 ||*/ strcmp(Info.Name, "typeLabel") && strcmp(Info.Name, "typeDefinition"))) {
            // Handling generic errors from arrays
            for (int k = 0; k < Info_Flag_Max; k++) {
                MEDIAINFO_MSVC_SUPPRESS(6297, justification: "shifting k by 2 will not overflow an int")
                if (!Info.Flags[Count0 + Count_Max1 + (k << 2)]) {
                    Item.AddError(Error, 0x80 | (int8u)j, E((unsigned)E::Present0 + Count_Max1), 0, (source)k);
                }
            }
        }
        if (Count) {
            Attributes_Present[j] = true;
            const auto& Attribute = Attributes[j];
            if (Attribute.size() > 64) {
                auto Attribute_Unicode = Ztring().From_UTF8(Attribute).To_Unicode();
                if (Attribute_Unicode.size() > 64) {
                    Item.AddError(Warning, Item_Type, i, Adm_Message(conformance::Adm_AttributeValue_NotRecommendedLength, {{"name", string(Info.Name)}, {"actual", Attribute}}));
                }
            }
            else if (Attribute.empty()) {
                const auto& Attribute_Present = Item.Attributes_Present[j];
                if (Attribute_Present) {
                    Item.AddError(Warning, Item_Type, i, Adm_Message(conformance::Adm_Attribute_Empty, {{"name", string(Info.Name)}}));
                }
            }
        }
    }
};

//---------------------------------------------------------------------------
static void CheckErrors_Elements(file_adm_private* File_Adm_Private, item Item_Type) {
    auto& Items = File_Adm_Private->Items[Item_Type].Items;
    const auto& Item_Info = item_Infos[Item_Type];
    auto& Item = Items.back();
    size_t i = Items.size() - 1;
    auto& Elements = Item.Elements;
    const element_item* Element_Infos_Ptr;
    if (Item_Type == item_audioBlockFormat) {
        static const element_item* audioBlockFormat_xxx_Elements[] = { audioBlockFormat_Elements, audioBlockFormat_DirectSpeakers_Elements, audioBlockFormat_Matrix_Elements, audioBlockFormat_Object_Elements };
        auto Type = GetType(File_Adm_Private, item_audioChannelFormat, File_Adm_Private->Items[item_audioChannelFormat].Items.size() - 1);
        size_t Elements_Pos = (size_t)(Type + 1); // Generic elements for Type_Unknown
        if (Elements_Pos >= size(audioBlockFormat_xxx_Elements)) {
            Elements_Pos = 0;
        }
        Element_Infos_Ptr = audioBlockFormat_xxx_Elements[Elements_Pos];
    }
    else {
        Element_Infos_Ptr = Item_Info.Element_Infos;
    }
    const auto* Element_Infos = Element_Infos_Ptr;
    for (size_t j = 0; j < Elements.size(); j++) {
        const auto& Element = Elements[j];
        const auto& Info = Element_Infos[j];
        const auto Count = Element.size();
        auto Count_Max2 = Count > 2 ? 2 : Count;
        if (true) {
            // Handling generic errors from arrays
            for (int k = 0; k < Info_Flag_Max; k++) {
                MEDIAINFO_MSVC_SUPPRESS(6297, justification: "shifting k by 2 will not overflow an int")
                if (!Info.Flags[Count0 + Count_Max2 + (k << 2)]) {
                    Item.AddError(Error, j, E((unsigned)E::Present0 + Count_Max2), Count <= (int8u)-1 ? (int8u)Count : (int8u)-1, (source)k);
                }
            }
        }
        for (size_t k = 0; k < Element.size(); k++) {
            const auto& Elem = Element[k];
            if (Elem.size() > 64) {
                auto Elem_Unicode = Ztring().From_UTF8(Elem).To_Unicode();
                if (Elem_Unicode.size() > 64) {
                    Item.AddError(Warning, Item_Type, i, Adm_Message(conformance::Adm_ElementValue_NotRecommendedLength, {{"name", string(Info.Name)}, {"actual", Elem}}));
                }
            }
            else if (Elem.empty() && Item_Type) {
                #define ITEM_ELEM(A,B) ((A << 8) | B)
                switch (ITEM_ELEM(static_cast<size_t>(Item_Type), j)) {
                case ITEM_ELEM(item_audioProgrammeReferenceScreen, audioProgrammeReferenceScreen_screenCentrePosition):
                case ITEM_ELEM(item_audioProgrammeReferenceScreen, audioProgrammeReferenceScreen_screenWidth):
                case ITEM_ELEM(item_audioBlockFormat, audioBlockFormat_headphoneVirtualise):
                case ITEM_ELEM(item_ac3Program, ac3Program_compr1):
                case ITEM_ELEM(item_ac3Program, ac3Program_dynRng1):
                #undef ITEM_ELEM
                    break;
                default:
                    Item.AddError(Warning, Item_Type, i, Adm_Message(conformance::Adm_Element_Empty, {{"name", string(Info.Name)}}));
                }
            }
        }
    }
};

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
static void CheckErrors_Element_Target(file_adm_private* File_Adm_Private, item item_Type, size_t i, size_t Element_Pos, size_t Target_Type) {
    const bool IsAtmos = File_Adm_Private->IsAtmos;
    auto& Item = File_Adm_Private->Items[item_Type].Items[i];
    const auto& Element = Item.Elements[Element_Pos];
    const auto& Targets = File_Adm_Private->Items[Target_Type].Items;
    set<int16u> Ref_Int_NotKnown;
    for (const auto& TargetIDRef : Element) {
        if ((item_Type == item_audioTrackFormat && Target_Type == item_audioStreamFormat)
            || (item_Type == item_audioStreamFormat && Target_Type == item_audioChannelFormat)) {
            const auto& Item_ID = Item.Attributes[item_Infos[item_Type].ID_Pos];
            if (!CheckErrors_ID(File_Adm_Private, Item_ID, item_Infos[item_Type]) && !CheckErrors_ID(File_Adm_Private, TargetIDRef, item_Infos[Target_Type])) {
                const auto Item_ID_yyyyxxxx = Item_ID.substr(3, 8);
                const auto TargetIDRef_yyyyxxxx = TargetIDRef.substr(3, 8);
                if (Item_ID_yyyyxxxx != TargetIDRef_yyyyxxxx) {
                    Item.AddError(IsAtmos ? Error : Warning, item_Type, i, Adm_Message(conformance::Adm_IDRefyyyyxxxx_MismatchID, {{"name", CraftName(item_Infos[Target_Type].Name)}, {"actual", TargetIDRef_yyyyxxxx}, {"target", CraftName(item_Infos[item_Type].Name, true)}, {"expected", Item_ID_yyyyxxxx}}), IsAtmos ? Source_Atmos_1_0 : Source_ADM);
                }
            }
        }

        int16u Ref_Int = (int16u)-1;
        if (item_Infos[Target_Type].ID_Flags[item_info::Flags_ID_YX]) {
            const auto TargetIDRef_xxxx_Pos = strlen(item_Infos[Target_Type].ID_Begin) + 5;
            if (TargetIDRef_xxxx_Pos <= TargetIDRef.size()) { // Too short references are handled as unknown targets
                const auto TargetIDRef_xxxx = TargetIDRef.substr(TargetIDRef_xxxx_Pos, 4);
                Ref_Int = strtoul(TargetIDRef_xxxx.c_str(), nullptr, 16);
            }
        }
        if (item_Infos[Target_Type].ID_Flags[item_info::Flags_ID_W]) {
            const auto TargetIDRef_wwww_Pos = strlen(item_Infos[Target_Type].ID_Begin) + 1;
            if (TargetIDRef_wwww_Pos <= TargetIDRef.size()) { // Too short references are handled as unknown targets
                const auto TargetIDRef_wwww = TargetIDRef.substr(TargetIDRef_wwww_Pos, 4);
                Ref_Int = strtoul(TargetIDRef_wwww.c_str(), nullptr, 16);
            }
        }
        if (Ref_Int < 0x1000) {
            if (Ref_Int > item_Infos[Target_Type].MaxKnown && Ref_Int_NotKnown.find(Ref_Int) == Ref_Int_NotKnown.end()) {
                Ref_Int_NotKnown.insert(Ref_Int);
                Item.AddError(Warning, item_Type, i, Adm_Message(conformance::Adm_IDRef_NotExpected, {{"name", CraftName(item_Infos[Target_Type].Name)}, {"actual", TargetIDRef}}));
            }
        }
        else {
            bool Target_Found = false;
            for (const auto& Target : Targets) {
                if (Target.Attributes[item_Infos[Target_Type].ID_Pos] == TargetIDRef) {
                    Target_Found = true;
                }
            }
            if (!Target_Found) {
                auto Start = TargetIDRef.rfind('_');
                if (Start != string::npos) {
                    auto Not0 = TargetIDRef.find_last_not_of('0');
                    if (Start == Not0) {
                        Target_Found = true; // Fake: ID 00000000 means not available, we don't raise an error for them
                    }
                    else {
                        // Trying case insensitive, this is permitted by specs
                        auto TargetIDRef_Up = TargetIDRef;
                        for (size_t i = Start; i < TargetIDRef_Up.size(); i++) {
                            auto& Letter = TargetIDRef_Up[i];
                            if (Letter >= 'A' && Letter <= 'F') {
                                Letter += 'a' - 'A';
                            }
                        }
                        for (const auto& Target : Targets) {
                            auto Target_Up = Target.Attributes[item_Infos[Target_Type].ID_Pos];
                            for (size_t i = Start; i < Target_Up.size(); i++) {
                                auto& Letter = Target_Up[i];
                                if (Letter >= 'A' && Letter <= 'F') {
                                    Letter += 'a' - 'A';
                                }
                            }
                            if (Target_Up == TargetIDRef_Up) {
                                Target_Found = true;
                            }
                        }
                    }
                }
            }
            if (!Target_Found) {
                Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_IDRef_Mismatch, {{"name", CraftName(item_Infos[Target_Type].Name)}, {"actual", TargetIDRef}, {"target", CraftName(item_Infos[Target_Type].Name, true)}, {"target_element", CraftName(item_Infos[Target_Type].Name)}}));
            }
        }
    }
};
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
void CheckError_Language(file_adm_private* File_Adm_Private, item Item_Type, size_t j) {
    auto& Items = File_Adm_Private->Items[Item_Type].Items;
    auto& Item = Items.back();
    auto& Language = Item.Attributes[j];
    if (Language.empty()) {
        return;
    }
    if (Language.size() < 2 || Language.size() > 3 || Language.find_first_not_of("abcdefghijklmnopqrstuvwxyz") != string::npos) {
        Item.AddError(Error, 0x80 | (int8u)j, E::Form, File_Adm_Private, Language);
    }
    else if (Language.size() != 3) {
        Item.AddError(Error, 0x80 | (int8u)j, E::Form, File_Adm_Private, Language, Source_AdvSSE_1);
    }
    else if (Language.size() != 2) {
        Item.AddError(Error, 0x80 | (int8u)j, E::Form, File_Adm_Private, Language, Source_Atmos_1_0);
    }
}

//---------------------------------------------------------------------------
TimeCode CheckError_Time(file_adm_private* File_Adm_Private, item Item_Type, size_t j) {
    auto& Items = File_Adm_Private->Items[Item_Type].Items;
    auto& Item = Items.back();
    if (!Item.Attributes_Present[j]) {
        return TimeCode();
    }
    auto& TimeInfo = Item.Attributes[j];
    TimeCode TimeInfo_TC = TimeInfo;
    if (!TimeInfo_TC.IsValid()) {
        Item.AddError(Error, 0x80 | (int8u)j, E::Form, File_Adm_Private, TimeInfo);
    }
    return TimeInfo_TC;
}

//---------------------------------------------------------------------------
static type TypeLabel2Type(const string& typeLabel) {
    // typeLabel is 1-based (0001 = DirectSpeakers), type enum is 0-based
    auto typeLabel_Int = strtoul(typeLabel.c_str(), nullptr, 16);
    if (!typeLabel_Int || typeLabel_Int > Type_Max) {
        return Type_Unknown;
    }
    return (type)(typeLabel_Int - 1);
}

//---------------------------------------------------------------------------
static type GetType(file_adm_private* File_Adm_Private, const item item_Type, size_t i) {
    for (const auto& Label_Info : label_Infos) {
        if (Label_Info.item_Type == item_Type) {
            const auto& Item = File_Adm_Private->Items[item_Type].Items[i];

            const auto& typeLabel = Item.Attributes[Label_Info.Label_Pos];
            if (typeLabel.size() == 4 && IsHexaDigit(typeLabel, 0, 4)) {
                return TypeLabel2Type(typeLabel);
            }

            const auto& typeDefinition = Item.Attributes[Label_Info.Definition_Pos];
            if (!typeDefinition.empty()) {
                for (size_t i = 0; i < Type_Max; i++) {
                    const auto& List_Item = typeDefinition_List[i];
                    if (List_Item == typeDefinition) {
                        return (type)i;
                    }
                }
            }

            const auto& Item_ID = Item.Attributes[item_Infos[item_Type].ID_Pos];
            if (item_Infos[item_Type].ID_Flags[item_info::Flags_ID_YX] && !CheckErrors_ID(File_Adm_Private, Item_ID, item_Infos[item_Type])) {
                const auto Item_ID_yyyy = Item_ID.substr(strlen(item_Infos[item_Type].ID_Begin) + 1, 4);
                if (IsHexaDigit(Item_ID_yyyy, 0, 4)) {
                    return TypeLabel2Type(Item_ID_yyyy);
                }
            }
        }
    }

    if (item_Type == item_audioObject) {
        for (const auto& ID : File_Adm_Private->Items[item_Type].Items[i].Elements[audioObject_audioPackFormatIDRef]) {
            for (size_t j = 0; j < File_Adm_Private->Items[item_audioPackFormat].Items.size(); j++) {
                const auto& Target = File_Adm_Private->Items[item_audioPackFormat].Items[j];
                if (ID == Target.Attributes[audioPackFormat_audioPackFormatID]) {
                    return GetType(File_Adm_Private, item_audioPackFormat, j);
                }
            }
        }
    }

    return Type_Unknown;
};


//---------------------------------------------------------------------------
void loudnessMetadata_Check(file_adm_private* File_Adm_Private, item Item_Type) {
    auto& Items = File_Adm_Private->Items;
    auto& Programmes = Items[Item_Type].Items;
    auto& Programme = Programmes.back();
    auto& loudnessMetadatas = Items[item_loudnessMetadata].Items;
    auto& loudnessMetadata = loudnessMetadatas.back();

    size_t i = Programmes.size() - 1;
    size_t j = Programme.Elements[Item_Type == item_audioProgramme ? (size_t)audioProgramme_loudnessMetadata : (size_t)audioContent_loudnessMetadata].size() - 1;

    if (loudnessMetadata.Elements[loudnessMetadata_integratedLoudness].empty() && loudnessMetadata.Elements[loudnessMetadata_dialogueLoudness].empty())
        Programme.AddError(Error, Adm_Message(conformance::Adm_integratedLoudness_Missing, {{"name", item_Infos[Item_Type].Name}, {"i", i}, {"j", j}}), Source_AdvSSE_1);

    MoveErrors(File_Adm_Private, item_loudnessMetadata);
}

//---------------------------------------------------------------------------
void audioProgrammeReferenceScreen_Check(file_adm_private* File_Adm_Private) {
    MoveErrors(File_Adm_Private, item_audioProgrammeReferenceScreen);
}

//---------------------------------------------------------------------------
void screenWidth_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& screenWidths = Items[item_screenWidth].Items;
    auto& screenWidth = screenWidths.back();

    if (screenWidth.Attributes_Present[screenWidth_X]) {
        const auto& Element = screenWidth.Attributes[screenWidth_X];
        char* End;
        auto Value = strtof(Element.c_str(), &End);
        if ((size_t)(End - Element.c_str()) != Element.size()) {
            screenWidth.AddError(Error, Adm_Message(conformance::Adm_X_Malformed, {{"actual", Element}}));
        }
        else if (Value < 0 || Value > 2) {
            screenWidth.AddError(Error, Adm_Message(conformance::Adm_X_NotPermitted, {{"actual", Element}}));
        }
    }
}

//---------------------------------------------------------------------------
void authoringInformation_Check(file_adm_private* File_Adm_Private) {
    MoveErrors(File_Adm_Private, item_authoringInformation);
}

//---------------------------------------------------------------------------
void audioProgrammeLabel_Check(file_adm_private* File_Adm_Private) {
    CheckError_Language(File_Adm_Private, item_audioProgrammeLabel, audioProgrammeLabel_language);
}

//---------------------------------------------------------------------------
void audioProgramme_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& Programmes = Items[item_audioProgramme].Items;
    auto& Programme = Programmes.back();

    CheckError_Language(File_Adm_Private, item_audioProgramme, audioProgramme_audioProgrammeLanguage);

    const auto& Name = Programme.Attributes[audioProgramme_audioProgrammeName];
    if (!Name.empty()) {
        if (Name.size() <= 10
            || Name.rfind("Programme ", 0) != 0
            || Name[10] < '1'
            || Name[10] > '4'
            || (Name.size() != 11
                && (Name.size() == 12
                    || Name[11] != ' '
                    || Name[12] != '('
                    || Name[Name.size() - 1] != ')'))) {
            Programme.AddError(Error, Adm_Message(conformance::Adm_ProgrammeName_Malformed, {{"name", item_Infos[item_audioProgramme].Attribute_Infos[audioProgramme_audioProgrammeName].Name}, {"actual", Name}}), Source_DolbyE_1_2);
        }
    }

    MoveErrors(File_Adm_Private, item_audioProgramme);

    if (!File_Adm_Private->IsAtmos && Programme.Attributes[audioProgramme_audioProgrammeName] == "Atmos_Master") {
        File_Adm_Private->IsAtmos = true;
    }
}

//---------------------------------------------------------------------------
void audioContent_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& Contents = Items[item_audioContent].Items;
    auto& Content = Contents.back();

    size_t i = Contents.size() - 1;

    CheckError_Language(File_Adm_Private, item_audioContent, audioContent_audioContentLanguage);

    const auto& Name = Content.Attributes[audioContent_audioContentName];
    if (!Name.empty()) {
        if (Name.size() != 9
            || Name.rfind("Content ", 0) != 0
            || Name[8] < '1'
            || Name[8] > '4') {
            Content.AddError(Error, Adm_Message(conformance::Adm_ContentName_Malformed, {{"name", item_Infos[item_audioContent].Attribute_Infos[audioContent_audioContentName].Name}, {"actual", Name}}), Source_DolbyE_1_2);
        }
    }

    const auto& ID = Content.Attributes[audioContent_audioContentID];
    const auto& audioObjectIDRefs = Content.Elements[audioContent_audioObjectIDRef];
    if (!audioObjectIDRefs.empty() && !CheckErrors_ID(File_Adm_Private, ID, item_Infos[item_audioContent])) {
        for (size_t j = 0; j < audioObjectIDRefs.size(); j++) {
            const auto& audioObjectIDRef = audioObjectIDRefs[j];
            if (!CheckErrors_ID(File_Adm_Private, audioObjectIDRef, item_Infos[item_audioObject])) {
                const auto ID_wwww = ID.substr(4);
                const auto audioObjectIDRef_wwww = audioObjectIDRef.substr(3);
                if (ID_wwww != audioObjectIDRef_wwww) {
                    Content.AddError(Error, Adm_Message(conformance::Adm_audioObjectIDRefwwww_MismatchAudioContentID, {{"i", i}, {"actual", audioObjectIDRef_wwww}, {"expected", ID_wwww}}), Source_AdvSSE_1);
                }
            }
        }
    }

    auto& ContentLabels = Items[item_audioContentLabel].Items;
    auto audioContentLabel_Start = Items[item_audioContentLabel].Items.size() - Content.Elements[audioContent_audioContentLabel].size();
    set<string> PreviousLanguages;
    for (size_t k = audioContentLabel_Start; k < ContentLabels.size(); k++) {
        const auto& language = ContentLabels[k].Attributes[audioContentLabel_language];
        if (PreviousLanguages.find(language) != PreviousLanguages.end()) {
            ContentLabels[k].AddError(Error, item_audioContentLabel, k - audioContentLabel_Start, Adm_Message(conformance::Adm_language_Duplicate, {{"actual", language}}));
        }
        else {
            PreviousLanguages.insert(language);
        }
    }

    MoveErrors(File_Adm_Private, item_audioContent);
}

//---------------------------------------------------------------------------
void audioContentLabel_Check(file_adm_private* File_Adm_Private) {
    CheckError_Language(File_Adm_Private, item_audioContentLabel, audioContentLabel_language);
}

//---------------------------------------------------------------------------
void audioObjectLabel_Check(file_adm_private* File_Adm_Private) {
    CheckError_Language(File_Adm_Private, item_audioObjectLabel, audioObjectLabel_language);
}

//---------------------------------------------------------------------------
void audioComplementaryObjectGroupLabel_Check(file_adm_private* File_Adm_Private) {
    CheckError_Language(File_Adm_Private, item_audioComplementaryObjectGroupLabel, audioComplementaryObjectGroupLabel_language);
}

//---------------------------------------------------------------------------
void audioObject_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& Objects = Items[item_audioObject].Items;
    auto& Object = Objects.back();

    CheckError_Time(File_Adm_Private, item_audioObject, audioObject_start);
    CheckError_Time(File_Adm_Private, item_audioObject, audioObject_startTime);
    CheckError_Time(File_Adm_Private, item_audioObject, audioObject_duration);

    const auto& Name = Object.Attributes[audioObject_audioObjectName];
    if (!Name.empty()) {
        if (Name.size() != 8
            || Name.rfind("Object ", 0) != 0
            || Name[7] < '1'
            || Name[7] > '4') {
            Object.AddError(Error, Adm_Message(conformance::Adm_ObjectName_Malformed, {{"name", item_Infos[item_audioObject].Attribute_Infos[audioObject_audioObjectName].Name}, {"actual", Name}}), Source_DolbyE_1_2);
        }
    }
}

//---------------------------------------------------------------------------
void audioObjectInteraction_Check(file_adm_private* File_Adm_Private) {
    MoveErrors(File_Adm_Private, item_audioObjectInteraction);
}

//---------------------------------------------------------------------------
void Object_Check(file_adm_private* File_Adm_Private) {
    MoveErrors(File_Adm_Private, item_audioObject);
}

//---------------------------------------------------------------------------
static bool Ebu_IsCommonDefinition(const string& ID) {
    // XX_yyyyxxxx[...], common definitions have xxxx < 0x1000
    return ID.size() >= 11 && ID[2] == '_' && IsHexaDigit(ID, 7, 4) && strtoul(ID.substr(7, 4).c_str(), nullptr, 16) < 0x1000;
}

//---------------------------------------------------------------------------
// ITU-R BS.2051 speaker label (SP Label) style: layer (B, M, U, UH, T) then '+' or '-' and a 3-digit azimuth (e.g. M+030) or SC, or LFEn
// Optionally as an URI (urn:itu:bs:2051:n:speaker:Label)
static string Ebu_SpeakerLabel_RemoveUrn(const string& Label) {
    if (Label.rfind("urn:itu:bs:2051:", 0)) {
        return Label;
    }
    const auto Pos = Label.find(":speaker:");
    return Pos == string::npos ? string() : Label.substr(Pos + 9);
}

static bool Ebu_IsBS2051SpeakerLabel(const string& Label_Full) {
    const auto Label = Ebu_SpeakerLabel_RemoveUrn(Label_Full);
    if (!Label.rfind("LFE", 0)) {
        return Label.size() == 4 && isdigit((unsigned char)Label[3]);
    }
    const auto Sign_Pos = Label.find_first_of("+-");
    if (Sign_Pos == string::npos) {
        return false;
    }
    const auto Layer = Label.substr(0, Sign_Pos);
    if (Layer != "B" && Layer != "M" && Layer != "U" && Layer != "UH" && Layer != "T") {
        return false;
    }
    const auto Azimuth = Label.substr(Sign_Pos + 1);
    return Azimuth == "SC" || (Azimuth.size() == 3 && isdigit((unsigned char)Azimuth[0]) && isdigit((unsigned char)Azimuth[1]) && isdigit((unsigned char)Azimuth[2]));
}

//---------------------------------------------------------------------------
// ITU-R BS.2388 speaker label style for Cartesian coordinates: optional layer (B, M, U, UH, T, BMzz, UMzz) and '_',
// then C, TC, FL/FR/BL/BR (optional 2-digit x or 4-digit xy), FC/BC/SL/SR (optional 2-digit value), FSL/FSR/BSL/BSR (2-digit y)
static bool Ebu_IsBS2388SpeakerLabel(string Label) {
    const auto Underscore = Label.find('_');
    if (Underscore != string::npos) {
        const auto Layer = Label.substr(0, Underscore);
        const auto IsIntermediate = Layer.size() == 4 && (!Layer.rfind("BM", 0) || !Layer.rfind("UM", 0)) && isdigit((unsigned char)Layer[2]) && isdigit((unsigned char)Layer[3]);
        if (Layer != "B" && Layer != "M" && Layer != "U" && Layer != "UH" && Layer != "T" && !IsIntermediate) {
            return false;
        }
        Label.erase(0, Underscore + 1);
    }
    if (Label == "C" || Label == "TC") {
        return true;
    }
    const auto Digits_Pos = Label.find_first_of("0123456789");
    const auto Position = Label.substr(0, Digits_Pos);
    const auto Digits_Size = Digits_Pos == string::npos ? 0 : (Label.size() - Digits_Pos);
    if (Digits_Size && Label.find_first_not_of("0123456789", Digits_Pos) != string::npos) {
        return false;
    }
    if (Position == "FL" || Position == "FR" || Position == "BL" || Position == "BR") {
        return Digits_Size == 0 || Digits_Size == 2 || Digits_Size == 4;
    }
    if (Position == "FC" || Position == "BC" || Position == "SL" || Position == "SR") {
        return Digits_Size == 0 || Digits_Size == 2;
    }
    if (Position == "FSL" || Position == "FSR" || Position == "BSL" || Position == "BSR") {
        return Digits_Size == 2;
    }
    return false;
}

//---------------------------------------------------------------------------
// ITU-R BS.2051 SP Label of a loudspeaker position from Table 1, empty if none
static string Ebu_BS2051SpeakerLabel(double Azimuth, double Elevation) {
    static const struct { const char* Layer; double Elevation; } Layers[] = { { "B", -30 }, { "M", 0 }, { "U", 30 }, { "UH", 45 }, { "T", 90 } };
    static const double Azimuths[] = { 0, 22.5, 30, 45, 60, 90, 110, 135, 180 };
    for (const auto& Layer : Layers) {
        if (fabs(Elevation - Layer.Elevation) > 0.01) {
            continue;
        }
        if (Layer.Elevation == 90) {
            return "T+000";
        }
        for (const auto Value : Azimuths) {
            if (fabs(fabs(Azimuth) - Value) > 0.01) {
                continue;
            }
            if (Layer.Elevation == 45 && Value != 180) {
                return {};
            }
            const auto Value_Int = (int)Value;
            char Label[16];
            snprintf(Label, sizeof(Label), "%s%c%03d", Layer.Layer, (Azimuth < 0 && Value != 0 && Value != 180) ? '-' : '+', Value_Int);
            return Label;
        }
        return {};
    }
    return {};
}

//---------------------------------------------------------------------------
// EBU Tech 3392 and EBU Tech 3393 audioBlockFormat requirements
// Checked during parsing as audioBlockFormat elements may not be all kept in memory, errors are filtered depending on the profiles in use
static void Ebu_audioBlockFormat_Check(file_adm_private* File_Adm_Private, type Type, size_t BlockFormat_Pos, size_t Position_Pos, const TimeCode& rtime, const TimeCode& duration) {
    auto& Items = File_Adm_Private->Items;
    auto& BlockFormat = Items[item_audioBlockFormat].Items.back();
    const auto& Elements = BlockFormat.Elements;
    static const source Both[] = { Source_Ebu3392, Source_Ebu3393 };

    auto AddError = [&](conformance::id Id, conformance::args Args, source Source) {
        BlockFormat.AddError(Error, Adm_Message(Id, std::move(Args)), Source);
    };
    auto AddError_Both = [&](conformance::id Id, const conformance::args& Args) {
        for (const auto Source : Both) {
            AddError(Id, Args, Source);
        }
    };
    auto CheckCount = [&](size_t Element, size_t Min, size_t Max, source Source) {
        const auto Count = Elements[Element].size();
        const string Name = item_Infos[item_audioBlockFormat].Element_Infos[Element].Name;
        if (Count < Min) {
            if (Count) {
                AddError(conformance::Adm_SubelementCount_LessThanMinimum, {{"path", ""}, {"name", Name}, {"actual", Count}, {"expected", Min}}, Source);
            }
            else {
                AddError(conformance::Adm_Element_Missing, {{"path", ""}, {"name", Name}}, Source);
            }
        }
        else if (Count > Max) {
            if (Max) {
                AddError(conformance::Adm_SubelementCount_MoreThanMaximum, {{"path", ""}, {"name", Name}, {"actual", Count}, {"expected", Max}}, Source);
            }
            else {
                AddError(conformance::Adm_Element_Present, {{"path", ""}, {"name", Name}}, Source);
            }
        }
    };
    auto CheckCount_Both = [&](size_t Element, size_t Min, size_t Max) {
        for (const auto Source : Both) {
            CheckCount(Element, Min, Max, Source);
        }
    };

    // audioBlockFormatID zzzzzzzz part increases strictly monotonically without skipping any values
    const auto& ID = BlockFormat.Attributes[audioBlockFormat_audioBlockFormatID];
    auto& ID_z_Previous = File_Adm_Private->Ebu_BlockFormat_z_Previous;
    if (ID.size() == 20 && ID[11] == '_' && IsHexaDigit(ID, 12, 8)) {
        const auto ID_z = (int64s)strtoul(ID.substr(12, 8).c_str(), nullptr, 16);
        if (BlockFormat_Pos && ID_z_Previous >= 0 && ID_z != ID_z_Previous + 1) {
            AddError_Both(conformance::Adm_audioBlockFormatIDzzzzzzzz_MismatchPrevious, {{"actual", ID.substr(12)}});
        }
        ID_z_Previous = ID_z;
    }
    else {
        ID_z_Previous = -1;
    }

    // rtime and duration
    if (!BlockFormat_Pos && rtime.IsValid() && rtime.ToSeconds()) {
        AddError_Both(conformance::Adm_rtime_WrongInFirstBlock, {});
    }
    double duration_Seconds = -1;
    if (duration.IsValid()) {
        duration_Seconds = duration.ToSeconds();
        if (!duration_Seconds && BlockFormat_Pos) {
            AddError_Both(conformance::Adm_duration_NotPermitted0, {});
        }
        else if (duration_Seconds && duration_Seconds < 0.001) {
            AddError(conformance::Adm_duration_LessThanMinimum, {}, Source_Ebu3393);
        }
    }
    auto& LastBlockFormatEnd = File_Adm_Private->Ebu_LastBlockFormatEnd;
    if (BlockFormat_Pos && LastBlockFormatEnd.IsValid() && rtime.IsValid() && LastBlockFormatEnd != rtime) {
        AddError_Both(conformance::Adm_rtime_MismatchPreviousBlockEnd, {});
    }
    LastBlockFormatEnd = (rtime.IsValid() && duration.IsValid()) ? (rtime + duration) : TimeCode();
    if (Type == Type_Objects) {
        static const audioBlockFormat_Attribute Timings[] = { audioBlockFormat_rtime, audioBlockFormat_duration };
        for (const auto Timing : Timings) {
            if (!BlockFormat.Attributes_Present[Timing]) {
                const string Name = item_Infos[item_audioBlockFormat].Attribute_Infos[Timing].Name;
                AddError(conformance::Adm_Attribute_Missing, {{"path", ""}, {"name", Name}}, Source_Ebu3392);
                if (BlockFormat_Pos) { // Dynamic audioChannelFormat, first audioBlockFormat is checked with the audioChannelFormat
                    AddError(conformance::Adm_Attribute_Missing, {{"path", ""}, {"name", Name}}, Source_Ebu3393);
                }
            }
        }
    }

    // jumpPosition
    if (Elements[audioBlockFormat_jumpPosition].size() == 1 && duration_Seconds >= 0) {
        const auto& JumpPosition = Items[item_jumpPosition].Items.back();
        if (JumpPosition.Attributes_Present[jumpPosition_interpolationLength]) {
            const auto& interpolationLength = JumpPosition.Attributes[jumpPosition_interpolationLength];
            char* End;
            const auto Value = strtod(interpolationLength.c_str(), &End);
            if (!*End && Value > duration_Seconds) {
                AddError_Both(conformance::Adm_interpolationLength_MoreThanDuration, {{"actual", interpolationLength}});
            }
        }
    }

    // position
    enum coordinate { Azimuth, Elevation, Distance, X, Y, Z, Coordinate_Max };
    enum bound { Bound_None, Bound_Min, Bound_Max, Bound_Other, Bound_Count };
    static const char* Coordinate_Names[] = { "azimuth", "elevation", "distance", "X", "Y", "Z" };
    size_t Coordinate_Counts[Coordinate_Max][Bound_Count] = {};
    size_t ScreenEdgeLock_Count = 0;
    bool HasBound = false;
    const auto& Positions = Items[item_position].Items;
    const auto Position_Count = Elements[audioBlockFormat_position].size();
    for (size_t k = 0; k < Position_Count && Position_Pos + k < Positions.size(); k++) {
        const auto& Position = Positions[Position_Pos + k];
        const auto& Coordinate_Name = Position.Attributes[position_coordinate];
        size_t Coordinate = 0;
        while (Coordinate < Coordinate_Max && Coordinate_Name != Coordinate_Names[Coordinate]) {
            Coordinate++;
        }
        if (Coordinate == Coordinate_Max) {
            continue;
        }
        auto Bound = Bound_None;
        if (Position.Attributes_Present[position_bound]) {
            HasBound = true;
            const auto& Bound_Name = Position.Attributes[position_bound];
            Bound = Bound_Name == "min" ? Bound_Min : (Bound_Name == "max" ? Bound_Max : Bound_Other);
        }
        Coordinate_Counts[Coordinate][Bound]++;
        if (Position.Attributes_Present[position_screenEdgeLock]) {
            ScreenEdgeLock_Count++;
            const auto& screenEdgeLock = Position.Attributes[position_screenEdgeLock];
            const auto IsHorizontal = Coordinate == Azimuth || Coordinate == X;
            const auto IsVertical = Coordinate == Elevation || Coordinate == Z;
            if (Bound != Bound_None || !(IsHorizontal || IsVertical)) {
                AddError(Bound != Bound_None ? conformance::Adm_screenEdgeLock_PresentWithBound : conformance::Adm_screenEdgeLock_Present, {{"coordinate", Coordinate_Name}}, Source_Ebu3392);
            }
            else if ((IsHorizontal && screenEdgeLock != "left" && screenEdgeLock != "right") || (IsVertical && screenEdgeLock != "top" && screenEdgeLock != "bottom")) {
                AddError(conformance::Adm_screenEdgeLock_NotPermitted, {{"coordinate", Coordinate_Name}, {"actual", screenEdgeLock}, {"expected1", IsHorizontal ? "left" : "top"}, {"expected2", IsHorizontal ? "right" : "bottom"}}, Source_Ebu3392);
            }
        }
    }
    bool HasPolar = false;
    bool HasCartesian = false;
    for (size_t Coordinate = 0; Coordinate < Coordinate_Max; Coordinate++) {
        for (size_t Bound = 0; Bound < Bound_Count; Bound++) {
            if (Coordinate_Counts[Coordinate][Bound]) {
                (Coordinate < X ? HasPolar : HasCartesian) = true;
            }
        }
    }
    if (HasPolar && HasCartesian) {
        AddError_Both(conformance::Adm_position_NotPermittedMixedCoordinates, {});
    }
    auto CheckPosition = [&](size_t Coordinate, size_t Bound, size_t Min, size_t Max, source Source) {
        const auto Count = Coordinate_Counts[Coordinate][Bound];
        if (Count >= Min && Count <= Max) {
            return;
        }
        conformance::args Args{{"coordinate", Coordinate_Names[Coordinate]}};
        if (Bound == Bound_Min || Bound == Bound_Max) {
            Args.emplace_back("bound", Bound == Bound_Min ? "min" : "max");
        }
        if (!Count) {
            AddError(conformance::Adm_positionCoordinate_Missing, std::move(Args), Source);
            return;
        }
        Args.emplace_back("actual", Count);
        Args.emplace_back("expected", Count < Min ? Min : Max);
        AddError(Count < Min ? conformance::Adm_positionCoordinateCount_LessThanMinimum : conformance::Adm_positionCoordinateCount_MoreThanMaximum, std::move(Args), Source);
    };
    if ((Type == Type_DirectSpeakers || Type == Type_Objects) && !(HasPolar && HasCartesian)) {
        const auto First = HasCartesian ? X : Azimuth;
        for (const auto Source : Both) {
            CheckPosition(First, Bound_None, 1, 1, Source);
            CheckPosition(First + 1, Bound_None, 1, 1, Source);
        }
        if (Type == Type_DirectSpeakers && HasCartesian) {
            CheckPosition(Z, Bound_None, 1, 1, Source_Ebu3392);
        }
        else {
            CheckPosition(First + 2, Bound_None, 0, 1, Source_Ebu3392);
        }
        CheckPosition(First + 2, Bound_None, 0, 1, Source_Ebu3393);
    }

    switch (Type) {
    case Type_DirectSpeakers:
        for (size_t Coordinate = HasCartesian ? X : Azimuth; Coordinate < (HasCartesian ? (size_t)Coordinate_Max : (size_t)X); Coordinate++) {
            CheckPosition(Coordinate, Bound_Min, 0, 1, Source_Ebu3392);
            CheckPosition(Coordinate, Bound_Max, 0, 1, Source_Ebu3392);
        }
        if (HasBound) {
            AddError(conformance::Adm_positionBound_Present, {}, Source_Ebu3393);
        }
        if (ScreenEdgeLock_Count > 2) {
            AddError(conformance::Adm_screenEdgeLockCount_MoreThan2, {{"actual", ScreenEdgeLock_Count}}, Source_Ebu3393);
        }
        CheckCount(audioBlockFormat_speakerLabel, 1, 1, Source_Ebu3393);
        for (const auto& speakerLabel : Elements[audioBlockFormat_speakerLabel]) {
            if (HasCartesian ? !Ebu_IsBS2388SpeakerLabel(speakerLabel) : !Ebu_IsBS2051SpeakerLabel(speakerLabel)) {
                BlockFormat.AddError(Warning, Adm_Message(conformance::Adm_speakerLabel_NotRecommendedStyle, {{"actual", speakerLabel}, {"style", HasCartesian ? "ITU-R BS.2388" : "ITU-R BS.2051"}, {"example", HasCartesian ? "U_FL" : "M+030"}}), Source_Ebu3393);
            }
        }
        if (!HasCartesian && Coordinate_Counts[Azimuth][Bound_None] == 1 && Coordinate_Counts[Elevation][Bound_None] == 1) {
            // Speaker defined in ITU-R BS.2051: its SP Label or the corresponding URI should be used (Tech 3392)
            double Values[2] = { 0, 0 };
            bool Values_Ok[2] = { false, false };
            for (size_t k = 0; k < Position_Count && Position_Pos + k < Positions.size(); k++) {
                const auto& Position = Positions[Position_Pos + k];
                if (Position.Attributes_Present[position_bound]) {
                    continue;
                }
                const auto& Coordinate_Name = Position.Attributes[position_coordinate];
                const size_t Index = Coordinate_Name == "azimuth" ? 0 : (Coordinate_Name == "elevation" ? 1 : 2);
                if (Index < 2 && k < Elements[audioBlockFormat_position].size()) {
                    const auto& Value = Elements[audioBlockFormat_position][k];
                    char* End;
                    Values[Index] = strtod(Value.c_str(), &End);
                    Values_Ok[Index] = !Value.empty() && !*End;
                }
            }
            if (Values_Ok[0] && Values_Ok[1]) {
                const auto SP_Label = Ebu_BS2051SpeakerLabel(Values[0], Values[1]);
                if (!SP_Label.empty()) {
                    bool Found = false;
                    for (const auto& speakerLabel : Elements[audioBlockFormat_speakerLabel]) {
                        const auto Label = Ebu_SpeakerLabel_RemoveUrn(speakerLabel);
                        if (Label == SP_Label || !Label.rfind("LFE", 0)) { // LFE position is not a Table 1 position
                            Found = true;
                        }
                    }
                    if (!Found) {
                        BlockFormat.AddError(Warning, Adm_Message(conformance::Adm_speakerLabel_MissingSPLabel, {{"expected", SP_Label}}), Source_Ebu3392);
                    }
                }
            }
        }
        if (HasCartesian) {
            CheckCount(audioBlockFormat_cartesian, 1, 1, Source_Ebu3393);
            if (Elements[audioBlockFormat_cartesian].size() == 1 && Elements[audioBlockFormat_cartesian][0] != "1") {
                AddError(conformance::Adm_cartesian_NotPermittedForCartesianPosition, {{"actual", Elements[audioBlockFormat_cartesian][0]}}, Source_Ebu3393);
            }
        }
        break;
    case Type_Matrix:
        CheckCount(audioBlockFormat_outputChannelFormatIDRef, 1, 1, Source_Ebu3392);
        for (const auto& IDRef : Elements[audioBlockFormat_outputChannelFormatIDRef]) {
            if (IDRef.size() < 7 || IDRef.compare(0, 7, "AC_0001")) {
                AddError(conformance::Adm_IDRef_NotPermittedTypeLabel, {{"path", ""}, {"name", "outputChannelFormatIDRef"}, {"actual", IDRef}}, Source_Ebu3392);
            }
        }
        CheckCount(audioBlockFormat_outputChannelFormatIDRef, 0, 1, Source_Ebu3393);
        CheckCount_Both(audioBlockFormat_matrix, 1, 1);
        break;
    case Type_Objects: {
        static const audioBlockFormat_Element ZeroOrOne_Both[] = { audioBlockFormat_width, audioBlockFormat_height, audioBlockFormat_depth, audioBlockFormat_cartesian, audioBlockFormat_diffuse, audioBlockFormat_channelLock, audioBlockFormat_objectDivergence, audioBlockFormat_screenRef };
        for (const auto Element : ZeroOrOne_Both) {
            CheckCount_Both(Element, 0, 1);
        }
        CheckCount(audioBlockFormat_gain, 0, 1, Source_Ebu3392);
        CheckCount(audioBlockFormat_jumpPosition, 0, 1, Source_Ebu3392);
        CheckCount(audioBlockFormat_zoneExclusion, 0, 1, Source_Ebu3392);
        CheckCount(audioBlockFormat_zoneExclusion, 0, HasPolar ? 0 : 1, Source_Ebu3393);
        if (Elements[audioBlockFormat_zoneExclusion].size() == 1 && !Items[item_zoneExclusion].Items.empty()) {
            const auto Zone_Count = Items[item_zoneExclusion].Items.back().Elements[zoneExclusion_zone].size();
            if (Zone_Count > 4) {
                AddError(conformance::Adm_zoneCount_MoreThan4, {{"actual", Zone_Count}}, Source_Ebu3393);
            }
        }
        for (const auto& importance : Elements[audioBlockFormat_importance]) {
            if (importance != "10") {
                AddError(conformance::Adm_importance_NotPermittedNot10, {{"actual", importance}}, Source_Ebu3392);
            }
        }
        break;
    }
    case Type_HOA:
        CheckCount_Both(audioBlockFormat_equation, 0, 0);
        CheckCount_Both(audioBlockFormat_order, 1, 1);
        CheckCount_Both(audioBlockFormat_degree, 1, 1);
        CheckCount(audioBlockFormat_normalization, 0, 0, Source_Ebu3392);
        CheckCount(audioBlockFormat_nfcRefDist, 0, 0, Source_Ebu3392);
        CheckCount(audioBlockFormat_screenRef, 0, 0, Source_Ebu3392);
        CheckCount(audioBlockFormat_normalization, 0, 1, Source_Ebu3393);
        CheckCount(audioBlockFormat_nfcRefDist, 0, 1, Source_Ebu3393);
        CheckCount(audioBlockFormat_screenRef, 0, 1, Source_Ebu3393);
        break;
    default:;
    }

    // Common sub-elements (Tech 3393)
    CheckCount(audioBlockFormat_gain, 0, 1, Source_Ebu3393);
    CheckCount(audioBlockFormat_importance, 0, 1, Source_Ebu3393);
    CheckCount(audioBlockFormat_jumpPosition, 0, 1, Source_Ebu3393);

    // Information for the audioProgramme level checks
    const auto ChannelFormat_Pos = Items[item_audioChannelFormat].Items.size() - 1;
    auto& Infos = File_Adm_Private->Ebu_ChannelFormat_Infos;
    if (Infos.size() <= ChannelFormat_Pos) {
        Infos.resize(ChannelFormat_Pos + 1);
    }
    auto& Info = Infos[ChannelFormat_Pos];
    Info.Coordinates |= (HasPolar ? 1 : 0) | (HasCartesian ? 2 : 0);
    if (ScreenEdgeLock_Count) {
        Info.UsesScreen = true;
    }
    for (const auto& screenRef : Elements[audioBlockFormat_screenRef]) {
        if (screenRef == "1") {
            Info.UsesScreen = true;
        }
    }
    if (!BlockFormat_Pos && !Elements[audioBlockFormat_speakerLabel].empty()) {
        Info.speakerLabel = Elements[audioBlockFormat_speakerLabel][0];
    }

    // importance value should not vary within an audioChannelFormat (Tech 3393 recommendation)
    const auto importance = Elements[audioBlockFormat_importance].empty() ? string("10") : Elements[audioBlockFormat_importance][0];
    if (!BlockFormat_Pos) {
        Info.importance = importance;
    }
    else if (importance != Info.importance && !Info.ImportanceVaries) {
        Info.ImportanceVaries = true;
        BlockFormat.AddError(Warning, Adm_Message(conformance::Adm_importance_NotConstant, {{"actual", importance}, {"previous", Info.importance}}), Source_Ebu3393);
    }
}

//---------------------------------------------------------------------------
// EBU Tech 3392 and EBU Tech 3393 coefficient requirements
static void Ebu_coefficient_Check(Item_Struct& Coefficient) {
    static const coefficient_Attribute NotUsed_3392[] = { coefficient_phase, coefficient_gainVar, coefficient_phaseVar, coefficient_delayVar };
    for (const auto Attribute : NotUsed_3392) {
        if (Coefficient.Attributes_Present[Attribute]) {
            Coefficient.AddError(Error, 0x80 | (int8u)Attribute, E::Present1, 0, Source_Ebu3392);
        }
    }
    if (Coefficient.Attributes_Present[coefficient_delay]) {
        const auto& delay = Coefficient.Attributes[coefficient_delay];
        char* End;
        const auto Value = strtod(delay.c_str(), &End);
        if (!*End && (Value < 0 || Value > 1000)) {
            Coefficient.AddError(Error, Adm_Message(conformance::Adm_delay_NotPermitted, {{"actual", delay}}), Source_Ebu3392);
        }
    }

    // Only linear gain attribute
    for (size_t Attribute = 0; Attribute < coefficient_Attribute_Max; Attribute++) {
        if (Attribute != coefficient_gain && Coefficient.Attributes_Present[Attribute]) {
            Coefficient.AddError(Error, 0x80 | (int8u)Attribute, E::Present1, 0, Source_Ebu3393);
        }
    }
    if (!Coefficient.Attributes_Present[coefficient_gain]) {
        Coefficient.AddError(Error, 0x80 | (int8u)coefficient_gain, E::Present0, 0, Source_Ebu3393);
    }
}

//---------------------------------------------------------------------------
// EBU Tech 3392 and EBU Tech 3393 audioChannelFormat requirements needing all audioBlockFormat elements
static void Ebu_audioChannelFormat_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& ChannelFormats = Items[item_audioChannelFormat].Items;
    auto& ChannelFormat = ChannelFormats.back();
    const auto i = ChannelFormats.size() - 1;
    const auto& ChannelFormat_BlockFormats = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat];
    auto& BlockFormats = Items[item_audioBlockFormat].Items;
    if (ChannelFormat_BlockFormats.empty() || ChannelFormat_BlockFormats.size() > BlockFormats.size()) {
        return;
    }
    auto BlockFormat_Count = ChannelFormat_BlockFormats.size();
    if (i < File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount.size()) {
        BlockFormat_Count += File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount[i];
    }
    const auto& FirstBlockFormat = BlockFormats[BlockFormats.size() - ChannelFormat_BlockFormats.size()]; // First audioBlockFormat elements are always kept
    const auto IsObjects = GetType(File_Adm_Private, item_audioChannelFormat, i) == Type_Objects;
    static const audioBlockFormat_Attribute Timings[] = { audioBlockFormat_rtime, audioBlockFormat_duration };
    for (const auto Timing : Timings) {
        const string Name = item_Infos[item_audioBlockFormat].Attribute_Infos[Timing].Name;
        if (BlockFormat_Count == 1 && FirstBlockFormat.Attributes_Present[Timing]) {
            ChannelFormat.AddError(Error, item_audioChannelFormat, i, Adm_Message(conformance::Adm_TimingAttribute_PresentInStaticChannelFormat, {{"name", Name}}), Source_Ebu3393);
        }
        if (BlockFormat_Count > 1 && IsObjects && !FirstBlockFormat.Attributes_Present[Timing]) {
            ChannelFormat.AddError(Error, item_audioChannelFormat, i, Adm_Message(conformance::Adm_Attribute_Missing, {{"path", "audioBlockFormat0"}, {"name", Name}}), Source_Ebu3393);
        }
    }
}

//---------------------------------------------------------------------------
void audioBlockFormat_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& ChannelFormats = Items[item_audioChannelFormat].Items;
    auto& ChannelFormat = ChannelFormats.back();
    auto& BlockFormats = Items[item_audioBlockFormat].Items;
    auto& BlockFormat = BlockFormats.back();
    auto& Positions = Items[item_position].Items;
    auto& objectDivergences = Items[item_objectDivergence].Items;

    size_t audioBlockFormat_Count = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].size();

    size_t i = ChannelFormats.size() - 1;
    size_t j = audioBlockFormat_Count - 1;
    if (i < File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount.size()) {
        j += File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount[i];
    }
    size_t Position_Pos = Positions.size() - BlockFormat.Elements[audioBlockFormat_position].size();
    const auto objectDivergence_Pos = objectDivergences.size() - BlockFormat.Elements[audioBlockFormat_objectDivergence].size();

    const auto& ID = ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID];
    const auto Type = GetType(File_Adm_Private, item_audioChannelFormat, i);
    const auto ID_yyyyxxxx = CheckErrors_ID(File_Adm_Private, ID, item_Infos[item_audioChannelFormat]) ? string() : ID.substr(3, 8);

    bool initializeBlockActive = (int8s)File_Adm_Private->Version_S >= 0 && BlockFormat.Attributes[audioBlockFormat_initializeBlock] == "1";
    bool CheckNotPresent = Type == Type_Objects && !initializeBlockActive;
    auto GetStart = [&](size_t Element_Pos) -> TimeCode {
        if (BlockFormat.Attributes_Present[Element_Pos]) {
            if (File_Adm_Private->IsLocalTimeReference != (Element_Pos == audioBlockFormat_lstart) || initializeBlockActive) {
                BlockFormat.AddError(Error, 0x80 | (int8u)Element_Pos, E::Present1, 0);
            }
            else if (Type != Type_Objects) {
                BlockFormat.AddError(Error, 0x80 | (int8u)Element_Pos, E::Present1, 0, Source_AdvSSE_1);
            }
            auto Start_TC = CheckError_Time(File_Adm_Private, item_audioBlockFormat, Element_Pos);
            if (Start_TC.IsValid() && audioBlockFormat_Count == 1) {
                const auto& frameFormats = Items[item_frameFormat].Items;
                auto HasFrameStart = false; // rtime is then the frameFormat start, not 0
                for (size_t k = 0; k < frameFormats.size(); k++) {
                    const auto& frameFormat = frameFormats[k];
                    TimeCode frameFormat_start_TC = frameFormat.Attributes[frameFormat_start];
                    if (Element_Pos == audioBlockFormat_rtime && frameFormat_start_TC.IsValid()) {
                        HasFrameStart = true;
                    }
                    if (Element_Pos == audioBlockFormat_rtime && frameFormat_start_TC.IsValid() && frameFormat_start_TC != Start_TC) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_AttributeValue_MismatchFrameFormatStart, {{"name", item_Infos[item_audioBlockFormat].Attribute_Infos[Element_Pos].Name}}), Source_AdvSSE_1);
                    }
                }
                static const TimeCode Zero_TC(0, 0, 0, 0, 0);
                if (!HasFrameStart && Start_TC.IsSet() && Start_TC != Zero_TC) {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_AttributeValue_WrongNot0, {{"name", item_Infos[item_audioBlockFormat].Attribute_Infos[Element_Pos].Name}}), Source_AdvSSE_1);
                }
            }
            return Start_TC;
        }
        else if (File_Adm_Private->IsLocalTimeReference == (Element_Pos == audioBlockFormat_lstart) && CheckNotPresent) {
            BlockFormat.AddError(Error, 0x80 | (int8u)Element_Pos, E::Present0, 0, Source_AdvSSE_1);
        }
        return {};
    };
    auto GetDuration = [&](size_t Element_Pos) -> TimeCode {
        if (BlockFormat.Attributes_Present[Element_Pos]) {
            if (File_Adm_Private->IsLocalTimeReference != (Element_Pos == audioBlockFormat_lduration) || initializeBlockActive) {
                BlockFormat.AddError(Error, 0x80 | (int8u)Element_Pos, E::Present1, 0);
            }
            else if (Type != Type_Objects) {
                BlockFormat.AddError(Error, 0x80 | (int8u)Element_Pos, E::Present1, 0, Source_AdvSSE_1);
            }
            auto Duration_TC = CheckError_Time(File_Adm_Private, item_audioBlockFormat, Element_Pos);
            if (Duration_TC.IsValid()) {
                const auto Duration_ms = Duration_TC.ToMilliseconds();
                if (Duration_ms && Duration_ms < 5) {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_AttributeValue_NotPermittedDuration, {{"name", item_Infos[item_audioBlockFormat].Attribute_Infos[Element_Pos].Name}}), Source_AdvSSE_1);
                }
            }
            return Duration_TC;
        }
        else if (File_Adm_Private->IsLocalTimeReference == (Element_Pos == audioBlockFormat_lduration) && CheckNotPresent) {
            BlockFormat.AddError(Error, 0x80 | (int8u)Element_Pos, E::Present0, 0, Source_AdvSSE_1);
        }
        return {};
    };
    auto CheckTimeOffset = [&](size_t Element_Pos, TimeCode& LastBlockFormatEnd, const TimeCode& Start, const TimeCode& Duration) {
        if (audioBlockFormat_Count != 1 && LastBlockFormatEnd.IsValid() && Start.IsValid() && LastBlockFormatEnd != Start) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_AttributeValue_MismatchPreviousBlock, {{"name", item_Infos[item_audioBlockFormat].Attribute_Infos[Element_Pos].Name}}), Source_AdvSSE_1);
        }
        if (Start.IsValid() && Duration.IsValid()) {
            LastBlockFormatEnd = Start + Duration;
        }
        else {
            LastBlockFormatEnd = {};
        }
    };

    TimeCode rtime, duration, lstart, lduration;
    rtime = GetStart(audioBlockFormat_rtime);
    duration = GetDuration(audioBlockFormat_duration);
    if ((int8s)File_Adm_Private->Version_S < 0 && BlockFormat.Attributes_Present[audioBlockFormat_initializeBlock]) {
        BlockFormat.AddError(Error, 0x80 | (int8u)audioBlockFormat_initializeBlock, E::Present1, 0);
    }
    lstart = GetStart(audioBlockFormat_lstart);
    lduration = GetDuration(audioBlockFormat_lduration);
    CheckTimeOffset(audioBlockFormat_rtime, File_Adm_Private->LastBlockFormatEnd, rtime, duration);
    CheckTimeOffset(audioBlockFormat_lstart, File_Adm_Private->LastBlockFormatEnd_S, lstart, lduration);

    atmos_audioChannelFormatName ChannelAssignment = (atmos_audioChannelFormatName)-1;
    if (Type == Type_DirectSpeakers && ChannelFormat.Attributes_Present[audioChannelFormat_audioChannelFormatName]) {
        const auto& ChannelFormatName = ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatName];
        ChannelAssignment = Atmos_audioChannelFormat_Pos(ChannelFormatName);
    }

    auto channelLocks = BlockFormat.Elements[audioBlockFormat_channelLock];
    for (size_t k = 0; k < channelLocks.size(); k++) {
        const auto& channelLock = channelLocks[k];
        if (channelLock != "0" && channelLock != "1") {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_channelLock_NotPermitted, {{"k", k}, {"actual", channelLock}}));
        }
    }

    auto diffuses = BlockFormat.Elements[audioBlockFormat_diffuse];
    for (size_t k = 0; k < diffuses.size(); k++) {
        const auto& Element = diffuses[k];
        char* End;
        auto Value = strtof(Element.c_str(), &End);
        if ((size_t)(End - Element.c_str()) != Element.size()) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_diffuse_Malformed, {{"k", k}, {"actual", Element}}));
        }
        else if (Value < 0 || Value > 1) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_diffuse_NotPermittedRange, {{"k", k}, {"actual", Element}}));
        }
        else if (Value != 0 && Value != 1) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_diffuse_NotPermitted, {{"k", k}, {"actual", Element}}), Source_Atmos_1_0);
        }
    }

    string Gains_Not0;
    size_t Gains_Not0_Pos = 0;
    auto gains = BlockFormat.Elements[audioBlockFormat_gain];
    for (size_t k = 0; k < gains.size(); k++) {
        const auto& Element = gains[k];
        char* End;
        auto Value = strtof(Element.c_str(), &End);
        if ((size_t)(End - Element.c_str()) != Element.size()) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_gainAttribute_Malformed, {{"actual", Element}}));
        }
        else if (Value){
            Gains_Not0 = Element;
            Gains_Not0_Pos = k;
        }
    }

    auto importances = BlockFormat.Elements[audioBlockFormat_importance];
    for (size_t k = 0; k < importances.size(); k++) {
        const auto& Element = importances[k];
        char* End;
        auto Value = strtof(Element.c_str(), &End);
        if ((size_t)(End - Element.c_str()) != Element.size()) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_importance_Malformed, {{"actual", Element}}));
        }
        else if (Value < 0 || Value > 10) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_importance_NotPermitted, {{"actual", Element}}));
        }
        else if (Value == 0) {
            if (BlockFormat.Elements[audioBlockFormat_gain].empty()) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_gain_Missing, {}), Source_Atmos_1_0);
            }
            else {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_gain_NotPermittedWithImportance, {{"index", Gains_Not0_Pos}, {"actual", Gains_Not0}}), Source_Atmos_1_0);
            }
        }
    }

    auto jumpPositions = BlockFormat.Elements[audioBlockFormat_jumpPosition];
    for (size_t k = 0; k < jumpPositions.size(); k++) {
        const auto& jumpPosition = jumpPositions[k];
        if (jumpPosition != "0" && jumpPosition != "1") {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_jumpPosition_NotPermitted, {{"k", k}, {"actual", jumpPosition}}));
        }
    }
    switch (jumpPositions.size()) {
    case 0:
        switch (Type) {
        case Type_Objects:
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_jumpPosition_Missing, {}), Source_Atmos_1_0);
            break;
        default:;
        }
        break;
    default:
        switch (Type) {
        case Type_DirectSpeakers:
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_jumpPositionCount_MoreThan1, {{"actual", jumpPositions.size()}}), Source_Atmos_1_0);
            break;
        default:;
        }
        [[fallthrough]];
    case 1:
        switch (Type) {
        case Type_Objects: {
            const auto& jumpPositions_Items = Items[item_jumpPosition].Items;
            const auto& jumpPosition = jumpPositions_Items[jumpPositions_Items.size() - jumpPositions.size()];
            if (jumpPosition.Attributes_Present[jumpPosition_interpolationLength]) {
                const auto& interpolationLength = jumpPosition.Attributes[jumpPosition_interpolationLength];
                char* End;
                auto Value = strtof(interpolationLength.c_str(), &End);
                if ((size_t)(End - interpolationLength.c_str()) != interpolationLength.size()) {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_interpolationLength_Malformed, {{"actual", interpolationLength}}));
                }
                else {
                    float ValidValue = j ? 0.005208 : 0;
                    if (Value != ValidValue) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_interpolationLength_NotPermitted, {{"actual", interpolationLength}, {"expected", j ? "0.005208" : "0"}}), Source_Atmos_1_0);
                    }
                }
            }
            else {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_interpolationLength_Missing, {}), Source_Atmos_1_0);
            }
            break;
        }
        default:;
        }
        break;
    }

    if (Type == Type_DirectSpeakers) {
        if (BlockFormat.Attributes_Present[audioBlockFormat_rtime]) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_rtime_Present, {}), Source_Atmos_1_0);
        }
        if (BlockFormat.Attributes_Present[audioBlockFormat_duration]) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_duration_Present, {}), Source_Atmos_1_0);
        }
    }
    if (Type == Type_Objects) {
        if (!BlockFormat.Attributes_Present[audioBlockFormat_rtime]) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_rtime_Missing, {}), Source_Atmos_1_0);
        }
        if (!BlockFormat.Attributes_Present[audioBlockFormat_duration]) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_duration_Missing, {}), Source_Atmos_1_0);
        }
    }

    bool HasNoInit = (int8_t)File_Adm_Private->Version_S < 0 || BlockFormats[BlockFormats.size() - ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].size()].Attributes[audioBlockFormat_initializeBlock] != "1";
    const auto& ID_Block = BlockFormat.Attributes[audioBlockFormat_audioBlockFormatID];
    if (!CheckErrors_ID(File_Adm_Private, ID_Block, item_Infos[item_audioBlockFormat])) {
        if (!CheckErrors_ID(File_Adm_Private, ID, item_Infos[item_audioChannelFormat])) {
            const auto ID_Block_yyyyxxxx = ID_Block.substr(3, 8);
            bool Found = ID_Block_yyyyxxxx == ID_yyyyxxxx;
            if (!Found) {
                // Trying case insensitive, this is permitted by specs
                auto ID_Block_yyyyxxxx_Up = ID_Block_yyyyxxxx;
                for (auto& Letter : ID_Block_yyyyxxxx_Up) {
                    if (Letter >= 'A' && Letter <= 'F') {
                        Letter += 'a' - 'A';
                    }
                }
                auto ID_yyyyxxxx_Up = ID_yyyyxxxx;
                for (auto& Letter : ID_yyyyxxxx_Up) {
                    if (Letter >= 'A' && Letter <= 'F') {
                        Letter += 'a' - 'A';
                    }
                }
                Found = ID_Block_yyyyxxxx_Up == ID_yyyyxxxx_Up;
            }
            if (!Found) {
                ChannelFormat.AddError(File_Adm_Private->IsAtmos ? Error : Warning, Adm_Message(conformance::Adm_audioBlockFormatIDyyyyxxxx_Mismatch, {{"i", i}, {"j", j}, {"actual", ID_Block_yyyyxxxx}, {"expected", ID_yyyyxxxx}}), File_Adm_Private->IsAtmos ? Source_Atmos_1_0 : Source_ADM);
            }
        }
        const auto ID_Block_zzzzzzzz = ID_Block.substr(12, 8);
        auto ID_Block_zzzzzzzz_Int = strtoul(ID_Block_zzzzzzzz.c_str(), nullptr, 16);
        auto ID_Block_zzzzzzzz_Expected = j + HasNoInit;
        if ((HasNoInit || !j) && ID_Block_zzzzzzzz_Int != ID_Block_zzzzzzzz_Expected) {
            const auto ID_Block_Expected = ID_Block.substr(0, 12) + Hex2String(ID_Block_zzzzzzzz_Expected, 8);
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_audioBlockFormatID_MismatchIndex, {{"actual", ID_Block}, {"expected", ID_Block_Expected}}));
        }
    }

    auto List_Check = [&](audioBlockFormat_Element* List, size_t List_Size) {
        for (size_t l = audioBlockFormat_headphoneVirtualise + 1; l < audioBlockFormat_Element_Max; l++) {
            if (BlockFormat.Elements[l].empty()) {
                continue;
            }
            auto IsInList = false;
            for (size_t m = 0; m < List_Size; m++) {
                if (l == List[m]) {
                    IsInList = true;
                }
            }
            if (!IsInList) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_BlockFormatSubelement_Present, {{"name", item_Infos[item_audioBlockFormat].Element_Infos[l].Name}}));
            }
        }
        };
    atmos_audioChannelFormatName speakerLabel_ChannelAssignment = (atmos_audioChannelFormatName)-1;
    switch (Type) {
    case Type_DirectSpeakers: {
        const audioBlockFormat_Element BlockFormat_DirectSpeakers_List[] = { audioBlockFormat_cartesian, audioBlockFormat_speakerLabel, audioBlockFormat_position }; // TODO: cartesian is not in specs but lot of files have it
        List_Check((audioBlockFormat_Element*)&BlockFormat_DirectSpeakers_List, sizeof(BlockFormat_DirectSpeakers_List) / sizeof(*BlockFormat_DirectSpeakers_List));
        if (BlockFormat.Elements[audioBlockFormat_speakerLabel].empty()) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_BlockFormatElement_Missing, {{"name", item_Infos[item_audioBlockFormat].Element_Infos[audioBlockFormat_speakerLabel].Name}}));
        }
        else {
            const auto& speakerLabel = BlockFormat.Elements[audioBlockFormat_speakerLabel].back();
            speakerLabel_ChannelAssignment = Atmos_audioChannelFormat_Pos(speakerLabel, true);
            if (speakerLabel_ChannelAssignment == (atmos_audioChannelFormatName)-1) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_speakerLabel_NotPermitted, {{"actual", speakerLabel}}), Source_Atmos_1_0);
            }
            else {
                if (ChannelAssignment != (atmos_audioChannelFormatName)-1 && speakerLabel_ChannelAssignment != ChannelAssignment) {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_speakerLabel_NotPermittedExpected, {{"actual", speakerLabel}, {"expected", Atmos_audioChannelFormat_Content[ChannelAssignment].SpeakerLabel}}), Source_Atmos_1_0);
                }
            }
        }
        break;
    }
    default:;
    }

    unsigned long is_cartesian;
    static const char* Cartesian_0_Names[] = { "azimuth", "elevation", "distance" };
    const auto& cartesians = BlockFormat.Elements[audioBlockFormat_cartesian];
    size_t position_Count = BlockFormat.Elements[audioBlockFormat_position].size();
    if (!cartesians.empty()) {
        const auto& cartesian = BlockFormat.Elements[audioBlockFormat_cartesian].back();
        char* End;
        is_cartesian = strtoul(cartesian.c_str(), &End, 10);
        if (to_string(is_cartesian) != cartesian) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_cartesian_Malformed, {{"actual", cartesian}}));
            is_cartesian = (unsigned long)-1;
        }
        else if (is_cartesian > 1) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_cartesian_NotPermitted, {{"actual", cartesian}}));
        }
        else {
            if (!is_cartesian) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_cartesian_Wrong, {}), Source_Atmos_1_0);
            }
        }
    }
    else {
        // Autodetection
        bitset<3> HasAED;
        bitset<3> HasXYZ;
        for (size_t k = 0; k < position_Count; k++) {
            auto& Position = Positions[Position_Pos + k];
            if (Position.Attributes_Present[position_coordinate] && !Position.Attributes_Present[position_bound]) {
                if (Position.Attributes[position_coordinate].size() == 1 && Position.Attributes[position_coordinate][0] >= 'X' && Position.Attributes[position_coordinate][0] <= 'Z') {
                    auto Pos = Position.Attributes[position_coordinate][0] - 'X';
                    if (HasXYZ[Pos]) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_positionCoordinate_Duplicate, {{"position_coordinate", Position.Attributes[position_coordinate]}}));
                    }
                    else {
                        HasXYZ.set(Pos);
                    }
                }
                size_t Pos = 0;
                for (; Pos < 3 && Position.Attributes[position_coordinate] != Cartesian_0_Names[Pos]; Pos++) {
                }
                if (Pos < 3) {
                    if (HasAED[Pos]) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_positionCoordinate_Duplicate, {{"position_coordinate", Position.Attributes[position_coordinate]}}));
                    }
                    else {
                        HasAED.set(Pos);
                    }
                }
            }
        }
        if (HasXYZ.count() > HasAED.count()) {
            if (Type == Type_Objects) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_cartesian_Missing, {}));
            }
            else {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_cartesian_Missing, {}), Source_Atmos_1_0);
            }

            is_cartesian = 1;
        }
        else if (HasAED.any()) {
            is_cartesian = 0;
        }
        else {
            is_cartesian = (unsigned long)-1;
        }

        if (Type == Type_Objects) {
            if (is_cartesian == 0) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_position_NotPermittedPolar, {}), Source_Atmos_1_0);
            }
        }
    }

    if (is_cartesian == 0) {
        bitset<3> HasAED;
        static float32 Cartesian_0_Limits[][2] = { {-180, 180}, { -90, 90}, {0, 1 } };
        for (size_t k = 0; k < position_Count; k++) {
            auto& Position = Positions[Position_Pos + k];
            if (Position.Attributes_Present[position_coordinate] && !Position.Attributes_Present[position_bound]) {
                size_t Pos = 0;
                for (; Pos < 3 && Position.Attributes[position_coordinate] != Cartesian_0_Names[Pos]; Pos++) {
                }
                if (Pos < 3) {
                    if (HasAED[Pos]) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_positionCoordinate_Duplicate, {{"position_coordinate", Position.Attributes[position_coordinate]}}));
                    }
                    else {
                        HasAED.set(Pos);
                    }
                    const auto& Element = BlockFormat.Elements[audioBlockFormat_position][k];
                    char* End;
                    auto Value = strtof(Element.c_str(), &End);
                    if ((size_t)(End - Element.c_str()) != Element.size()) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_position_Malformed, {{"k", k}, {"actual", BlockFormat.Elements[audioBlockFormat_position][k]}}));
                    }
                    else if (Value < Cartesian_0_Limits[Pos][0] || Value > Cartesian_0_Limits[Pos][1]) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_position_NotPermitted, {{"k", k}, {"actual", BlockFormat.Elements[audioBlockFormat_position][k]}, {"min", to_string(Cartesian_0_Limits[Pos][0])}, {"max", to_string(Cartesian_0_Limits[Pos][1])}}));
                    }
                }
                else {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_coordinate_Present, {{"k", k}, {"position_coordinate", Position.Attributes[position_coordinate]}}));
                }
            }
        }
        for (size_t k = 0; k < 2; k++) {
            if (!HasAED[k]) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_coordinate_Missing, {{"k", k}, {"coordinate", Cartesian_0_Names[k]}}));
            }
        }

        for (size_t k = objectDivergence_Pos; k < objectDivergences.size(); k++) {
            auto& objectDivergence = objectDivergences[k];
            if (!objectDivergence.Attributes_Present[objectDivergence_azimuthRange]) {
                objectDivergence.AddError(Error, 0x80 | (int8u)objectDivergence_azimuthRange, E::Present0, 0);
            }
            if (objectDivergence.Attributes_Present[objectDivergence_positionRange]) {
                objectDivergence.AddError(Error, 0x80 | (int8u)objectDivergence_positionRange, E::Present1, 0);
            }
        }
    }
    if (is_cartesian == 1) {
        bitset<3> HasXYZ;
        float32 Values[3] = {};
        bool ValuesAreNok = false;
        for (size_t k = 0; k < position_Count; k++) {
            auto& Position = Positions[Position_Pos + k];
            if (Position.Attributes_Present[position_coordinate] && !Position.Attributes_Present[position_bound]) {
                if (Position.Attributes[position_coordinate].size() == 1 && Position.Attributes[position_coordinate][0] >= 'X' && Position.Attributes[position_coordinate][0] <= 'Z') {
                    auto Pos = Position.Attributes[position_coordinate][0] - 'X';
                    if (HasXYZ[Pos]) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_positionCoordinate_Duplicate, {{"position_coordinate", Position.Attributes[position_coordinate]}}));
                    }
                    HasXYZ.set(Pos);
                    const auto& Element = BlockFormat.Elements[audioBlockFormat_position][k];
                    char* End;
                    Values[Pos] = strtof(Element.c_str(), &End);
                    if ((size_t)(End - Element.c_str()) != Element.size()) {
                        ValuesAreNok = true;
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_ElementNumber_Malformed, {{"name", item_Infos[item_audioBlockFormat].Element_Infos[k].Name}, {"actual", Element}}));
                    }
                    else if (Values[Pos] < -1 || Values[Pos] > 1) {
                        ValuesAreNok = true;
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_coordinateValue_NotPermitted, {{"k", k}, {"coordinate", Position.Attributes[position_coordinate]}, {"actual", BlockFormat.Elements[audioBlockFormat_position][k]}}));
                    }
                }
                else {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_coordinate_Present, {{"k", k}, {"position_coordinate", Position.Attributes[position_coordinate]}}));
                }
            }
        }
        for (size_t l = 0; l < 2; l++) {
            if (!HasXYZ[l]) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_coordinate_MissingXYZ, {{"coordinate", string(1, 'X' + l)}}));
            }
        }
        if (!ValuesAreNok && speakerLabel_ChannelAssignment != (atmos_audioChannelFormatName)-1) {
            auto position_ChannelAssignment = Atmos_audioChannelFormat_Pos(Values[0], Values[1], Values[2], speakerLabel_ChannelAssignment);
            if (position_ChannelAssignment == (atmos_audioChannelFormatName)-1) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_positionXYZ_NotPermitted, {{"x", Ztring::ToZtring(Values[0], Values[0] != floor(Values[0]) ? 5 : 0).To_UTF8()}, {"y", Ztring::ToZtring(Values[1], Values[2] != floor(Values[2]) ? 5 : 0).To_UTF8()}, {"z", Ztring::ToZtring(Values[2], Values[2] != floor(Values[2]) ? 5 : 0).To_UTF8()}}), Source_Atmos_1_0);
            }
            else if (position_ChannelAssignment != speakerLabel_ChannelAssignment) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_positionXYZ_MismatchSpeakerLabel, {{"x", Ztring::ToZtring(Values[0], Values[0] != floor(Values[0]) ? 5 : 0).To_UTF8()}, {"y", Ztring::ToZtring(Values[1], Values[2] != floor(Values[2]) ? 5 : 0).To_UTF8()}, {"z", Ztring::ToZtring(Values[2], Values[2] != floor(Values[2]) ? 5 : 0).To_UTF8()}, {"position_label", Atmos_audioChannelFormat_Content[position_ChannelAssignment].SpeakerLabel}, {"speakerLabel", Atmos_audioChannelFormat_Content[speakerLabel_ChannelAssignment].SpeakerLabel}}), Source_Atmos_1_0);
            }
        }

        for (size_t k = objectDivergence_Pos; k < objectDivergences.size(); k++) {
            auto& objectDivergence = objectDivergences[k];
            if (objectDivergence.Attributes_Present[objectDivergence_azimuthRange]) {
                objectDivergence.AddError(Error, 0x80 | (int8u)objectDivergence_azimuthRange, E::Present1, 0);
            }
            if (!objectDivergence.Attributes_Present[objectDivergence_positionRange]) {
                objectDivergence.AddError(Error, 0x80 | (int8u)objectDivergence_positionRange, E::Present0, 0);
            }
        }
    }
    if (!is_cartesian || is_cartesian == 1) {
        static_assert(audioBlockFormat_depth - audioBlockFormat_width == 2, "");
        auto Count = 0;
        string Value_Ref;
        bool AreNotSame = false;
        for (size_t k = audioBlockFormat_width; k <= audioBlockFormat_depth; k++) {
            const auto& Elements = BlockFormat.Elements[k];
            if (!Elements.empty()) {
                const auto& Element = Elements.back();
                if (Value_Ref.empty()) {
                    Value_Ref = Element;
                }
                else if (Element != Value_Ref && !AreNotSame) {
                    AreNotSame = true;
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_widthHeightDepth_Mismatch, {}), Source_Atmos_1_0);
                }
                auto Max = (is_cartesian || k == audioBlockFormat_depth) ? 1 : 360;
                char* End;
                auto Value = strtof(Element.c_str(), &End);
                if ((size_t)(End - Element.c_str()) < Element.size()) {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_ElementNumber_Malformed, {{"name", item_Infos[item_audioBlockFormat].Element_Infos[k].Name}, {"actual", Element}}));
                }
                else if (Value < 0 || Value > Max) {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_BlockFormatElementValue_NotPermitted, {{"name", item_Infos[item_audioBlockFormat].Element_Infos[k].Name}, {"actual", Element}, {"max", Max}}));
                }
                Count++;
            }
        }
        if (Count && Count != 3) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_widthHeightDepth_MissingOne, {}), Source_Atmos_1_0);
        }
    }

    if (Type == Type_Objects) {
        switch (File_Adm_Private->CartesianAlreadyNotCoherent) {
        case cartesian_unknown:
            if (is_cartesian <= 1) {
                File_Adm_Private->CartesianAlreadyNotCoherent = cartesion_test(cartesian_0 + is_cartesian);
            }
            break;
        case cartesian_alreadyincoherent:
            break;
        default:
            if (is_cartesian != (size_t)(File_Adm_Private->CartesianAlreadyNotCoherent - cartesian_0)) {
                BlockFormat.AddError(Error, Adm_Message(conformance::Adm_cartesian_NotConstant, {}), Source_AdvSSE_1);
                File_Adm_Private->CartesianAlreadyNotCoherent = cartesian_alreadyincoherent;
            }
        }
    }

    while (File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs.size() < ChannelFormats.size()) {
        File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs.push_back({});
    }
    const auto& outputChannelFormatIDRefs = BlockFormat.Elements[audioBlockFormat_outputChannelFormatIDRef];
    if (File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs.back().empty() || outputChannelFormatIDRefs != File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs.back().back().List) {
        if (File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs.back().size() < 0x100) { // Limit the count of different outputChannelFormatIDRefs stored
            File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs.back().push_back({ audioBlockFormat_Count - 1, outputChannelFormatIDRefs });
        }
    }

    if (!Ebu_IsCommonDefinition(ID)) {
        Ebu_audioBlockFormat_Check(File_Adm_Private, Type, j, Position_Pos, rtime, duration);
    }

    MoveErrors(File_Adm_Private, item_audioBlockFormat);
}

//---------------------------------------------------------------------------
void gain_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& BlockFormats = Items[item_audioBlockFormat].Items;
    auto& BlockFormat = BlockFormats.back();
    auto& Gains = Items[item_gain].Items;
    auto& Gain = Gains.back();

    static const char* gain_List[] = { "linear", "dB" };
    int Unit = -1;
    if (Gain.Attributes_Present[gain_gainUnit]) {
        const auto& Type = Gain.Attributes[gain_gainUnit];
        size_t List_Size = sizeof(gain_List) / sizeof(gain_List[0]);
        for (size_t i = 0; i < List_Size; i++) {
            if (Type == gain_List[i]) {
                Unit = i;
            }
        }
        if (Unit < 0) {
            Gain.AddError(Error, 0x80 | (int8u)gain_gainUnit, E::Form, File_Adm_Private, Type);
        }
    }
    else {
        Unit = 0;
    }

    const auto& Value = BlockFormat.Elements[audioBlockFormat_gain].back();
    char* End;
    auto Float = strtod(Value.c_str(), &End);
    if ((size_t)(End - Value.c_str()) != Value.size()) {
        BlockFormat.AddError(Error, audioBlockFormat_gain, E::Form, File_Adm_Private, Value);
    }
    else if (Unit >= 0) {
        static const double Linear_10dB = 3.1622776601683793319988935444327; // 10 ^ ( dB / 20)
        if ((Unit == 0 && Float > Linear_10dB) || (Unit == 1 && Float > 10)) {
            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_gain_NotPermitted, {{"actual", Value}}), Source_AdvSSE_1);
        }
    }
}

//---------------------------------------------------------------------------
void coefficient_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& Matrixes = Items[item_matrix].Items;
    auto& Matrix = Matrixes.back();
    const auto& Matrix_Coefficients = Matrix.Elements[matrix_coefficient];
    const auto& coefficient = Matrix_Coefficients.back();
    auto& Coefficients = Items[item_coefficient].Items;
    auto& Coefficient = Coefficients.back();

    static const char* gain_List[] = { "linear", "dB" };
    int Unit = -1;
    if (Coefficient.Attributes_Present[coefficient_gainUnit]) {
        const auto& Type = Coefficient.Attributes[coefficient_gainUnit];
        size_t List_Size = sizeof(gain_List) / sizeof(gain_List[0]);
        for (size_t i = 0; i < List_Size; i++) {
            if (Type == gain_List[i]) {
                Unit = i;
            }
        }
        if (Unit < 0) {
            Coefficient.AddError(Error, 0x80 | (int8u)coefficient_gainUnit, E::Form, File_Adm_Private, Type);
        }
    }
    else {
        Unit = 0;
    }

    if (Coefficient.Attributes_Present[coefficient_gain]) {
        const auto& Value = Coefficient.Attributes[coefficient_gain];
        char* End;
        auto Float = strtod(Value.c_str(), &End);
        if ((size_t)(End - Value.c_str()) != Value.size()) {
            Coefficient.AddError(Error, 0x80 | (int8u)coefficient_gain, E::Form, File_Adm_Private, Value);
        }
        else if (Unit >= 0) {
            static const int Linear_20dB = 10; // 10 ^ ( dB / 20)
            if ((Unit == 0 && Float > Linear_20dB) || (Unit == 1 && Float > 20)) {
                Coefficient.AddError(Error, Adm_Message(conformance::Adm_gainAttribute_NotPermitted, {{"actual", Value}}), Source_AdvSSE_1);
            }
        }
    }

    if (!File_Adm_Private->coefficients_Unique.insert(coefficient).second) {
        Matrix.AddError(Error, item_matrix, 0, Adm_Message(conformance::Adm_coefficient_Duplicate, {{"matrix_coefficients", Matrix_Coefficients.size() - 1}, {"actual", coefficient}}));
    }
    else {
        File_Adm_Private->coefficients.push_back(coefficient);
    }

    Ebu_coefficient_Check(Coefficient);
}

//---------------------------------------------------------------------------
void matrix_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& ChannelFormats = Items[item_audioChannelFormat].Items;
    auto& ChannelFormat = ChannelFormats.back();

    auto& Matrix = Items[item_matrix].Items.back();
    const auto Coefficient_Count = Matrix.Elements[matrix_coefficient].size();
    if (!Coefficient_Count) {
        Matrix.AddError(Error, Adm_Message(conformance::Adm_Element_Missing, {{"path", ""}, {"name", "coefficient"}}), Source_Ebu3392);
        Matrix.AddError(Error, Adm_Message(conformance::Adm_Element_Missing, {{"path", ""}, {"name", "coefficient"}}), Source_Ebu3393);
    }
    else if (Coefficient_Count > 32) {
        Matrix.AddError(Error, Adm_Message(conformance::Adm_SubelementCount_MoreThanMaximum, {{"path", ""}, {"name", "coefficient"}, {"actual", Coefficient_Count}, {"expected", 32}}), Source_Ebu3393);
    }

    while (File_Adm_Private->ChannelFormat_Matrix_coefficients.size() < ChannelFormats.size()) {
        File_Adm_Private->ChannelFormat_Matrix_coefficients.push_back({});
    }
    if (!File_Adm_Private->ChannelFormat_Matrix_coefficients.back().empty() && File_Adm_Private->coefficients == File_Adm_Private->ChannelFormat_Matrix_coefficients.back().back().List) {
        File_Adm_Private->coefficients.clear();
        File_Adm_Private->coefficients_Unique.clear();
        return;
    }

    auto audioBlockFormat_Count = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].size();
    if (File_Adm_Private->ChannelFormat_Matrix_coefficients.back().size() < 0x100) { // Limit the count of different coefficients stored
        File_Adm_Private->ChannelFormat_Matrix_coefficients.back().push_back({ audioBlockFormat_Count - 1, std::move(File_Adm_Private->coefficients) });
        File_Adm_Private->coefficients.clear();
        File_Adm_Private->coefficients_Unique.clear();
    }
}

//---------------------------------------------------------------------------
void objectDivergence_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& BlockFormats = Items[item_audioBlockFormat].Items;
    auto& BlockFormat = BlockFormats.back();
    auto& objectDivergence_Items = BlockFormat.Elements[audioBlockFormat_objectDivergence];
    auto& objectDivergences = Items[item_objectDivergence].Items;
    auto& objectDivergence = objectDivergences.back();

    const size_t k = objectDivergence_Items.size() - 1;

    if (objectDivergence.Attributes_Present[objectDivergence_azimuthRange])
    {
        const auto& Element = objectDivergence.Attributes[objectDivergence_azimuthRange];
        char* End;
        auto Value = strtof(Element.c_str(), &End);
        if ((size_t)(End - Element.c_str()) != Element.size()) {
            objectDivergence.AddError(Error, 0x80 | (int8u)objectDivergence_azimuthRange, E::Form, File_Adm_Private, Element);
        }
        else if (Value < 0 || Value > 1) {
            objectDivergence.AddError(Error, Adm_Message(conformance::Adm_azimuthRange_NotPermitted, {{"k", k}, {"actual", Element}}));
        }
    }

    if (objectDivergence.Attributes_Present[objectDivergence_positionRange])
    {
        const auto& Element = objectDivergence.Attributes[objectDivergence_positionRange];
        char* End;
        auto Value = strtof(Element.c_str(), &End);
        if ((size_t)(End - Element.c_str()) != Element.size()) {
            objectDivergence.AddError(Error, 0x80 | (int8u)objectDivergence_positionRange, E::Form, File_Adm_Private, Element);
        }
        else if (Value < 0 || Value > 1) {
            objectDivergence.AddError(Error, Adm_Message(conformance::Adm_positionRange_NotPermitted, {{"k", k}, {"actual", Element}}));
        }
    }

    const auto& Element = objectDivergence_Items.back();
    char* End;
    auto Value = strtof(Element.c_str(), &End);
    if ((size_t)(End - Element.c_str()) != Element.size()) {
        BlockFormat.AddError(Error, (char)audioBlockFormat_objectDivergence, E::Form, File_Adm_Private, Element);
    }
    else if (Value < 0 || Value > 1) {
        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_objectDivergence_NotPermitted, {{"k", k}, {"actual", Element}}));
    }
}

//---------------------------------------------------------------------------
void zoneExclusion_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& BlockFormats = Items[item_audioBlockFormat].Items;
    auto& BlockFormat = BlockFormats.back();
    auto& ZoneExclusions = Items[item_zoneExclusion].Items;
    auto& ZoneExclusion = ZoneExclusions.back();
    auto& Zones = Items[item_zone].Items;

    size_t zoneExclusion_Count = BlockFormat.Elements[audioBlockFormat_zoneExclusion].size();
    size_t zone_Count = ZoneExclusion.Elements[zoneExclusion_zone].size();
    size_t zone_Pos = Zones.size() - zone_Count;

    for (size_t k = 0; k < zoneExclusion_Count; k++) {
        size_t zone_Count = ZoneExclusion.Elements[zoneExclusion_zone].size();
        for (size_t l = 0; l < zone_Count; l++) {
            auto& Zone = Zones[zone_Pos + l];

            // Autodetection
            bitset<4> HasAED = 0;
            bitset<6> HasXYZ = 0;
            for (size_t m = 0; m < zone_Attribute_Max; m++) {
                if (Zone.Attributes_Present[m]) {
                    const auto& Info = item_Infos[item_zone].Attribute_Infos[m];
                    if (Info.Name[3] >= 'X') {
                        auto Pos = m - zone_minX;
                        HasXYZ.set(Pos);
                    }
                    else {
                        auto Pos = m - zone_minElevation;
                        HasAED.set(Pos);
                    }
                }
            }
            unsigned long is_cartesian;
            if (HasXYZ.count() * 4 > HasAED.count() * 6) {
                is_cartesian = 1;
            }
            else if (HasAED.any()) {
                is_cartesian = 0;
            }
            else {
                is_cartesian = (unsigned long)-1;
            }

            if (is_cartesian == 1) {
                atmos_zone_Values Values;
                Values.Name = ZoneExclusion.Elements[zoneExclusion_zone][l].c_str();
                bool ValuesAreNok = false;
                for (size_t m = zone_minX; m <= zone_maxZ; m++) {
                    if (m >= zone_minX && m <= zone_maxZ) {
                        const auto& Attribute = Zone.Attributes[m - zone_minX];
                        char* End;
                        Values.Values[m] = strtof(Attribute.c_str(), &End);
                        if ((size_t)(End - Attribute.c_str()) != Attribute.size()) {
                            ValuesAreNok = true;
                            const auto& Info = item_Infos[item_zone].Attribute_Infos[m];
                            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_ZoneAttributeValue_Malformed, {{"k", k}, {"l", l}, {"name", Info.Name}, {"actual", Attribute}}));
                        }
                        else if (Values.Values[m] < -1 || Values.Values[m] > 1) {
                            ValuesAreNok = true;
                            const auto& Info = item_Infos[item_zone].Attribute_Infos[m];
                            BlockFormat.AddError(Error, Adm_Message(conformance::Adm_ZoneAttributeValue_NotPermitted, {{"k", k}, {"l", l}, {"name", Info.Name}, {"actual", Attribute}}));
                        }
                    }
                }
                for (size_t m = 0; m < 6; m++) {
                    if (!HasXYZ[m]) {
                        const auto& Info = item_Infos[item_zone].Attribute_Infos[m];
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_ZoneAttribute_Missing, {{"k", k}, {"l", l}, {"name", Info.Name}}));
                    }
                }
                if (!ValuesAreNok) {
                    auto position_Channezone_PoslAssignment = Atmos_zone_Pos(Values.Name, Values.Values);
                    if (position_Channezone_PoslAssignment == (size_t)-1) {
                        BlockFormat.AddError(Error, Adm_Message(conformance::Adm_Zone_NotPermitted, {{"k", k}, {"l", l}, {"zone_minX", Zone.Attributes[zone_minX]}, {"zone_maxX", Zone.Attributes[zone_maxX]}, {"zone_minY", Zone.Attributes[zone_minY]}, {"zone_maxY", Zone.Attributes[zone_maxY]}, {"zone_minZ", Zone.Attributes[zone_minZ]}, {"zone_maxZ", Zone.Attributes[zone_maxZ]}, {"value", ZoneExclusion.Elements[zoneExclusion_zone][l]}}), Source_Atmos_1_0);
                    }
                }
            }
        }
    }

    MoveErrors(File_Adm_Private, item_zoneExclusion);
}

//---------------------------------------------------------------------------
void audioChannelFormat_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& ChannelFormats = Items[item_audioChannelFormat].Items;
    auto& ChannelFormat = ChannelFormats.back();

    if (!ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].empty()) {
        auto& BlockFormats = Items[item_audioBlockFormat].Items;
        auto& BlockFormat = BlockFormats.back();

        auto CheckTimeOffset = [&](size_t Element_Pos, TimeCode& LastBlockFormatEnd) {
            if (!LastBlockFormatEnd.IsValid()) {
                return;
            }
            const auto IsLocal = Element_Pos == audioBlockFormat_lduration;
            const auto& frameFormats = Items[item_frameFormat].Items;
            for (size_t k = 0; k < frameFormats.size(); k++) {
                const auto& frameFormat = frameFormats[k];
                TimeCode frameFormat_start_TC = frameFormat.Attributes[frameFormat_start];
                TimeCode frameFormat_duration_TC = frameFormat.Attributes[frameFormat_duration];
                if ((IsLocal || frameFormat_start_TC.IsValid()) && frameFormat_duration_TC.IsValid() && (IsLocal ? frameFormat_duration_TC : (frameFormat_start_TC + frameFormat_duration_TC)) != LastBlockFormatEnd) {
                    BlockFormat.AddError(Error, Adm_Message(conformance::Adm_AttributeValue_MismatchFrameFormatEnd, {{"name", item_Infos[item_audioBlockFormat].Attribute_Infos[Element_Pos].Name}, {"frameFormat_attribute", IsLocal ? "duration" : "start+duration"}}), Source_AdvSSE_1);
                }
            }
        };

        CheckTimeOffset(audioBlockFormat_duration, File_Adm_Private->LastBlockFormatEnd);
        CheckTimeOffset(audioBlockFormat_lduration, File_Adm_Private->LastBlockFormatEnd_S);
    }

    if (!Ebu_IsCommonDefinition(ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID])) {
        Ebu_audioChannelFormat_Check(File_Adm_Private);
    }

    MoveErrors(File_Adm_Private, item_audioChannelFormat);
}

//---------------------------------------------------------------------------
void profileList_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& ProfileLists = Items[item_profileList].Items;
    auto& ProfileList = ProfileLists.back();
    auto& Profiles = Items[item_profile].Items;

    size_t i = ProfileLists.size() - 1;
    size_t Profile_Count = ProfileList.Elements[profileList_profile].size();
    size_t Profile_Start = Profiles.size() - Profile_Count;

    for (size_t j = 0; j < Profile_Count; j++) {
        const auto& Profile = Profiles[Profile_Start + j];
        for (size_t k = 0; k < j; k++) {
            const auto& Profile2 = Profiles[Profile_Start + k];
            if (Profile2.Attributes[profile_profileName] == Profile.Attributes[profile_profileName]
                && Profile2.Attributes[profile_profileVersion] == Profile.Attributes[profile_profileVersion]
                && Profile2.Attributes[profile_profileLevel] == Profile.Attributes[profile_profileLevel]) {
                ProfileList.AddError(Error, Adm_Message(conformance::Adm_profile_Duplicate, {{"i", i}, {"j", j}}), Source_AdvSSE_1);
                break;
            }
        }
    }
}

//---------------------------------------------------------------------------
void metadataSegment_Check(file_adm_private* File_Adm_Private) {
    MoveErrors(File_Adm_Private, item_metadataSegment);
}

//---------------------------------------------------------------------------
void dolbyE_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& dolbyEs = Items[item_dolbyE].Items;
    auto& dolbyE = dolbyEs.back();
    auto& metadataSegment = Items[item_metadataSegment].Items.back();

    if (metadataSegment.Attributes_Present[metadataSegment_ID]) {
        CheckInt(metadataSegment.Attributes[metadataSegment_ID], 1, 1, metadataSegment, metadataSegment_Attributes[metadataSegment_ID].Name, Source_DolbyE_1_2);
    }
    if (dolbyE.Attributes_Present[dolbyE_ID]) {
        CheckInt(dolbyE.Attributes[dolbyE_ID], 0, 0, dolbyE, dolbyE_Attributes[dolbyE_ID].Name, Source_DolbyE_1_2);
    }
    static const int8u programConfig_List[] = { 4, 0, 6, 11, 19 };
    CheckInt(dolbyE.Elements[dolbyE_programConfig], programConfig_List, dolbyE, dolbyE_Elements[dolbyE_programConfig].Name, Source_DolbyE_1_2);
    CheckInt(dolbyE.Elements[dolbyE_frameRateCode], 1, 5, dolbyE, dolbyE_Elements[dolbyE_frameRateCode].Name, Source_DolbyE_1_2);
    for (size_t i = 0; i < dolbyE.Elements[dolbyE_smpteTimeCode].size(); i++) {
        const auto& Value = dolbyE.Elements[dolbyE_smpteTimeCode][i];
        TimeCode TC(Value);
        if (!TC.IsValid()) {
            const auto Name = dolbyE_Elements[dolbyE_smpteTimeCode].Name;
            dolbyE.AddError(Error, Adm_Message(conformance::Adm_ElementNumber_Malformed, {{"name", Name}, {"actual", Value}}), Source_DolbyE_1_2);
        }
    }

    MoveErrors(File_Adm_Private, item_dolbyE);
}

//---------------------------------------------------------------------------
void ac3Program_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& ac3Programs = Items[item_ac3Program].Items;
    auto& ac3Program = ac3Programs.back();
    auto& metadataSegment = Items[item_metadataSegment].Items.back();

    if (metadataSegment.Attributes_Present[metadataSegment_ID]) {
        CheckInt(metadataSegment.Attributes[metadataSegment_ID], 3, 3, metadataSegment, metadataSegment_Attributes[metadataSegment_ID].Name, Source_DolbyE_1_2);
    }
    if (ac3Program.Attributes_Present[ac3Program_ID]) {
        CheckInt(ac3Program.Attributes[ac3Program_ID], 0, 7, ac3Program, ac3Program_Attributes[ac3Program_ID].Name, Source_DolbyE_1_2);
    }
    CheckInt(ac3Program.Elements[ac3Program_cMixLev], 0, 3, ac3Program, ac3Program_Elements[ac3Program_cMixLev].Name, Source_DolbyE_1_2);
    CheckInt(ac3Program.Elements[ac3Program_surMixLev], 0, 3, ac3Program, ac3Program_Elements[ac3Program_surMixLev].Name, Source_DolbyE_1_2);
    CheckInt(ac3Program.Elements[ac3Program_dSurMod], 0, 3, ac3Program, ac3Program_Elements[ac3Program_dSurMod].Name, Source_DolbyE_1_2);
    CheckInt(ac3Program.Elements[ac3Program_dialNorm], 0, 31, ac3Program, ac3Program_Elements[ac3Program_dialNorm].Name, Source_DolbyE_1_2);
    CheckInt(ac3Program.Elements[ac3Program_copyRightB], 0, 1, ac3Program, ac3Program_Elements[ac3Program_copyRightB].Name, Source_DolbyE_1_2);
    CheckInt(ac3Program.Elements[ac3Program_origBs], 0, 1, ac3Program, ac3Program_Elements[ac3Program_origBs].Name, Source_DolbyE_1_2);
    for (size_t i = 0; i < ac3Program.Elements[ac3Program_programDescriptionText].size(); i++) {
        const auto& Value = ac3Program.Elements[ac3Program_programDescriptionText][i];
        if (Value.size() > 32) {
            const auto Name = ac3Program_Elements[ac3Program_programDescriptionText].Name;
            ac3Program.AddError(Error, Adm_Message(conformance::Adm_ElementValueLength_MoreThan32, {{"name", Name}, {"length", Value.size()}, {"actual", Value}}), Source_DolbyE_1_2);
        }
    }
    

    MoveErrors(File_Adm_Private, item_ac3Program);
}

//---------------------------------------------------------------------------
void encodeParameters_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& encodeParameterss = Items[item_encodeParameters].Items;
    auto& encodeParameters = encodeParameterss.back();
    auto& metadataSegment = Items[item_metadataSegment].Items.back();

    if (metadataSegment.Attributes_Present[metadataSegment_ID]) {
        CheckInt(metadataSegment.Attributes[metadataSegment_ID], 11, 11, metadataSegment, metadataSegment_Attributes[metadataSegment_ID].Name, Source_DolbyE_1_2);
    }
    if (encodeParameters.Attributes_Present[encodeParameters_ID]) {
        CheckInt(encodeParameters.Attributes[encodeParameters_ID], 0, 7, encodeParameters, ac3Program_Attributes[encodeParameters_ID].Name, Source_DolbyE_1_2);
    }
    CheckInt(encodeParameters.Elements[encodeParameters_hpFOn], 0, 1, encodeParameters, encodeParameters_Elements[encodeParameters_hpFOn].Name, Source_DolbyE_1_2);
    CheckInt(encodeParameters.Elements[encodeParameters_bwLpFOn], 0, 1, encodeParameters, encodeParameters_Elements[encodeParameters_bwLpFOn].Name, Source_DolbyE_1_2);
    CheckInt(encodeParameters.Elements[encodeParameters_lfeLpFOn], 0, 1, encodeParameters, encodeParameters_Elements[encodeParameters_lfeLpFOn].Name, Source_DolbyE_1_2);
    CheckInt(encodeParameters.Elements[encodeParameters_sur90On], 0, 1, encodeParameters, encodeParameters_Elements[encodeParameters_sur90On].Name, Source_DolbyE_1_2);
    CheckInt(encodeParameters.Elements[encodeParameters_surAttOn], 0, 1, encodeParameters, encodeParameters_Elements[encodeParameters_surAttOn].Name, Source_DolbyE_1_2);
    CheckInt(encodeParameters.Elements[encodeParameters_rfPremphOn], 0, 1, encodeParameters, encodeParameters_Elements[encodeParameters_rfPremphOn].Name, Source_DolbyE_1_2);

    MoveErrors(File_Adm_Private, item_encodeParameters);
}

//---------------------------------------------------------------------------
void programInfo_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& programInfos = Items[item_programInfo].Items;
    auto& programInfo = programInfos.back();
 
    CheckInt(programInfo.Elements[programInfo_acMod], 2, 7, programInfo, programInfo_Elements[programInfo_acMod].Name, Source_DolbyE_1_2);
    CheckInt(programInfo.Elements[programInfo_bsMod], 0, 7, programInfo, programInfo_Elements[programInfo_bsMod].Name, Source_DolbyE_1_2);
    CheckInt(programInfo.Elements[programInfo_lfeOn], 0, 1, programInfo, programInfo_Elements[programInfo_lfeOn].Name, Source_DolbyE_1_2);

    MoveErrors(File_Adm_Private, item_programInfo);
}

//---------------------------------------------------------------------------
void langCode_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& langCodes = Items[item_langCode].Items;
    auto& langCode = langCodes.back();

    if (langCode.Attributes_Present[langCode_exists]) {
        CheckInt(langCode.Attributes[langCode_exists], 0, 1, langCode, langCode_Attributes[langCode_exists].Name, Source_DolbyE_1_2);
    }
    CheckInt(langCode.Elements[langCode_langCod], 0, 127, langCode, langCode_Elements[langCode_langCod].Name, Source_DolbyE_1_2);

    MoveErrors(File_Adm_Private, item_langCode);
}

//---------------------------------------------------------------------------
void audioProdInfo_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& audioProdInfos = Items[item_audioProdInfo].Items;
    auto& audioProdInfo = audioProdInfos.back();
 
    if (audioProdInfo.Attributes_Present[audioProdInfo_exists]) {
        CheckInt(audioProdInfo.Attributes[audioProdInfo_exists], 0, 1, audioProdInfo, audioProdInfo_Attributes[audioProdInfo_exists].Name, Source_DolbyE_1_2);
    }
    CheckInt(audioProdInfo.Elements[audioProdInfo_mixLevel], 0, 31, audioProdInfo, audioProdInfo_Elements[audioProdInfo_mixLevel].Name, Source_DolbyE_1_2);
    CheckInt(audioProdInfo.Elements[audioProdInfo_roomTyp], 0, 3, audioProdInfo, audioProdInfo_Elements[audioProdInfo_roomTyp].Name, Source_DolbyE_1_2);

    MoveErrors(File_Adm_Private, item_audioProdInfo);
}

//---------------------------------------------------------------------------
void extBsi1e_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& extBsi1es = Items[item_extBsi1e].Items;
    auto& extBsi1e = extBsi1es.back();

    if (extBsi1e.Attributes_Present[extBsi1e_exists]) {
        CheckInt(extBsi1e.Attributes[extBsi1e_exists], 0, 1, extBsi1e, extBsi1e_Attributes[extBsi1e_exists].Name, Source_DolbyE_1_2);
    }
    CheckInt(extBsi1e.Elements[extBsi1e_loRoCMixLev], 0, 7, extBsi1e, extBsi1e_Elements[extBsi1e_loRoCMixLev].Name, Source_DolbyE_1_2);
    CheckInt(extBsi1e.Elements[extBsi1e_loRoSurMixLev], 0, 7, extBsi1e, extBsi1e_Elements[extBsi1e_loRoSurMixLev].Name, Source_DolbyE_1_2);
    CheckInt(extBsi1e.Elements[extBsi1e_ltRtCMixLev], 0, 7, extBsi1e, extBsi1e_Elements[extBsi1e_ltRtCMixLev].Name, Source_DolbyE_1_2);
    CheckInt(extBsi1e.Elements[extBsi1e_ltRtSurMixLev], 0, 7, extBsi1e, extBsi1e_Elements[extBsi1e_ltRtSurMixLev].Name, Source_DolbyE_1_2);
    CheckInt(extBsi1e.Elements[extBsi1e_dMixMod], 0, 3, extBsi1e, extBsi1e_Elements[extBsi1e_dMixMod].Name, Source_DolbyE_1_2);

    MoveErrors(File_Adm_Private, item_extBsi1e);
}

//---------------------------------------------------------------------------
void extBsi2e_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& extBsi2es = Items[item_extBsi2e].Items;
    auto& extBsi2e = extBsi2es.back();

    if (extBsi2e.Attributes_Present[extBsi2e_exists]) {
        CheckInt(extBsi2e.Attributes[extBsi2e_exists], 0, 1, extBsi2e, extBsi2e_Attributes[extBsi2e_exists].Name, Source_DolbyE_1_2);
    }
    CheckInt(extBsi2e.Elements[extBsi2e_dSurExMod], 0, 3, extBsi2e, extBsi2e_Elements[extBsi2e_dSurExMod].Name, Source_DolbyE_1_2);
    CheckInt(extBsi2e.Elements[extBsi2e_dHeadPhonMod], 0, 3, extBsi2e, extBsi2e_Elements[extBsi2e_dHeadPhonMod].Name, Source_DolbyE_1_2);
    CheckInt(extBsi2e.Elements[extBsi2e_adConvTyp], 0, 1, extBsi2e, extBsi2e_Elements[extBsi2e_adConvTyp].Name, Source_DolbyE_1_2);

    MoveErrors(File_Adm_Private, item_extBsi2e);
}

//---------------------------------------------------------------------------
void compr1_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& compr1s = Items[item_compr1].Items;
    auto& compr1 = compr1s.back();
    auto& ac3Program = Items[item_ac3Program].Items.back();
    

    if (compr1.Attributes_Present[compr1_exists]) {
        CheckInt(compr1.Attributes[compr1_exists], 0, 1, compr1, compr1_Attributes[compr1_exists].Name, Source_DolbyE_1_2);
        if (compr1.Attributes[compr1_exists] == "1" || !ac3Program.Elements[ac3Program_compr1].back().empty()) {
            CheckInt(ac3Program.Elements[ac3Program_compr1], 0, 5, ac3Program, ac3Program_Elements[ac3Program_compr1].Name, Source_DolbyE_1_2, true);
        }
    }

    MoveErrors(File_Adm_Private, item_compr1);
}

//---------------------------------------------------------------------------
void dynRng1_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& dynRng1s = Items[item_dynRng1].Items;
    auto& dynRng1 = dynRng1s.back();
    auto& ac3Program = Items[item_ac3Program].Items.back();

    if (dynRng1.Attributes_Present[dynRng1_exists]) {
        CheckInt(dynRng1.Attributes[dynRng1_exists], 0, 1, dynRng1, dynRng1_Attributes[dynRng1_exists].Name, Source_DolbyE_1_2);
        if (dynRng1.Attributes[compr1_exists] == "1" || !ac3Program.Elements[ac3Program_dynRng1].back().empty()) {
            CheckInt(ac3Program.Elements[ac3Program_dynRng1], 0, 5, ac3Program, ac3Program_Elements[ac3Program_dynRng1].Name, Source_DolbyE_1_2, true);
        }
    }

    MoveErrors(File_Adm_Private, item_dynRng1);
}

//---------------------------------------------------------------------------
void frameFormat_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& FrameFormats = Items[item_frameFormat].Items;
    auto& FrameFormat = FrameFormats.back();

    CheckError_Time(File_Adm_Private, item_frameFormat, frameFormat_start);
    if (FrameFormat.Attributes_Present[frameFormat_start]) {
        auto& TimeCode_FirstFrame = File_Adm_Private->More["TimeCode_FirstFrame"];
        if (TimeCode_FirstFrame.empty()) {
            TimeCode_FirstFrame = FrameFormat.Attributes[frameFormat_start];
        }
    }

    auto Duration_TC = CheckError_Time(File_Adm_Private, item_frameFormat, frameFormat_duration);
    if (Duration_TC.IsValid()) {
        auto Duration = Duration_TC.ToSeconds();
        if (File_Adm_Private->FrameRate_Den < 5) // Handling of 1.001 frames rates
        {
            File_Adm_Private->FrameRate_Sum += Duration;
            File_Adm_Private->FrameRate_Den++;
        }
        Duration = File_Adm_Private->FrameRate_Sum / File_Adm_Private->FrameRate_Den;
        if (File_Adm_Private->IsSub)
            File_Adm_Private->More["FrameRate"] = Ztring().From_Number(1 / Duration).To_UTF8();
        else
            File_Adm_Private->More["Duration"] = Ztring().From_Number(Duration * 1000, 0).To_UTF8();
    }

    if (FrameFormat.Attributes_Present[frameFormat_type]) {
        auto& Metadata_Format_Type = File_Adm_Private->More["Metadata_Format_Type"];
        if (Metadata_Format_Type.empty()) {
            Metadata_Format_Type = FrameFormat.Attributes[frameFormat_type];
        }
        const auto& Type = FrameFormat.Attributes[frameFormat_type];
        static const char* type_List[] = {"header", "full", "divided", "intermediate", "all"};
        size_t type_List_Size = sizeof(type_List) / sizeof(type_List[0]);
        bool Found = false;
        for (size_t i = 0; i < type_List_Size; i++) {
            if (Type == type_List[i]) {
                if (i > 1) {
                    FrameFormat.AddError(Error, 0x80 | (int8u)frameFormat_type, E::Permitted, File_Adm_Private, Type, Source_AdvSSE_1);
                }
                Found = true;
            }
        }
        if (!Found) {
            FrameFormat.AddError(Error, 0x80 | (int8u)frameFormat_type, E::Form, File_Adm_Private, Type);
        }
    }

    static const char* timeReference_List[] = { "total", "local" };
    if (FrameFormat.Attributes_Present[frameFormat_timeReference]) {
        const auto& Type = FrameFormat.Attributes[frameFormat_timeReference];
        size_t timeReference_List_Size = sizeof(timeReference_List) / sizeof(timeReference_List[0]);
        bool Found = false;
        for (size_t i = 0; i < timeReference_List_Size; i++) {
            if (Type == timeReference_List[i]) {
                if (i != 1) {
                    FrameFormat.AddError(Error, 0x80 | (int8u)frameFormat_timeReference, E::Permitted, File_Adm_Private, Type, Source_AdvSSE_1);
                }
                Found = true;
            }
        }
        if (!Found) {
            FrameFormat.AddError(Error, 0x80 | (int8u)frameFormat_timeReference, E::Form, File_Adm_Private, Type);
        }
    }
    File_Adm_Private->IsLocalTimeReference = FrameFormat.Attributes[frameFormat_timeReference] == timeReference_List[1];

    if (FrameFormat.Attributes_Present[frameFormat_flowID]) {
        auto& FlowID = File_Adm_Private->More["FlowID"];
        if (FlowID.empty()) {
            FlowID = FrameFormat.Attributes[frameFormat_flowID];
        }
    }
}

//---------------------------------------------------------------------------
void audioTrack_Check(file_adm_private* File_Adm_Private) {
    File_Adm_Private->Items[item_audioTrack].Items.back().IsFromElement = true;
}

//---------------------------------------------------------------------------
void transportTrackFormat_Check(file_adm_private* File_Adm_Private) {
    auto& Items = File_Adm_Private->Items;
    auto& TransportTrackFormats = Items[item_transportTrackFormat].Items;
    auto& TransportTrackFormat = TransportTrackFormats.back();
    auto& Tracks = Items[item_audioTrack].Items;

    size_t i = TransportTrackFormats.size() - 1;

    if (TransportTrackFormat.Attributes_Present[transportTrackFormat_numIDs]) {
        const auto& numIDs = TransportTrackFormat.Attributes[transportTrackFormat_numIDs];
        if (TransportTrackFormat.Attributes_Present[transportTrackFormat_numTracks]) {
            const auto& numTracks = TransportTrackFormat.Attributes[transportTrackFormat_numTracks];
            if (numTracks != numIDs) {
                TransportTrackFormat.AddError(Error, Adm_Message(conformance::Adm_numIDs_MismatchNumTracks, {{"i", i}, {"actual", numIDs}, {"expected", numTracks}}), Source_AdvSSE_1);
            }
        }
    }
    // Check on numIDs == 0 is made during the other check

    const auto& Track_Items = TransportTrackFormat.Elements[transportTrackFormat_audioTrack];
    set<string> PreviousIDs;
    set<string> PreviousaudioTrackUIDRef_Itemss;
    const auto Tracks_Pos = Tracks.size() - Track_Items.size();
    for (size_t j = 0; j < Track_Items.size();  j++) {
        auto& Track = Tracks[Tracks_Pos + j];
        if (Track.Attributes_Present[audioTrack_trackID]) {
            const auto& ID = Track.Attributes[audioTrack_trackID];
            if (PreviousIDs.find(ID) != PreviousIDs.end()) {
                Track.AddError(Error, item_audioTrack, j, Adm_Message(conformance::Adm_ID_Duplicate, {{"name", CraftName(item_Infos[item_audioTrack].Name, true)}, {"actual", ID}}));
            }
            else {
                PreviousIDs.insert(ID);
                char* End;
                auto ID_Int = strtoul(ID.c_str(), &End, 10);
                if (to_string(ID_Int) != ID) {
                    Track.AddError(Error, item_audioTrack, j, Adm_Message(conformance::Adm_ID_Malformed, {{"name", CraftName(item_Infos[item_audioTrack].Name, true)}, {"actual", ID}}));
                }
                else if (!ID_Int) {
                    Track.AddError(Error, item_audioTrack, j, Adm_Message(conformance::Adm_ID_NotPermitted, {{"name", CraftName(item_Infos[item_audioTrack].Name, true)}, {"actual", ID}}));
                }
            }
        }
        const auto& audioTrackUIDRef_Items = Track.Elements[audioTrack_audioTrackUIDRef];
        for (const auto& ID : audioTrackUIDRef_Items) {
            if (ID == "ATU_00000000") {
                Track.AddError(Error, item_audioTrack, j, Adm_Message(conformance::Adm_audioTrackUIDRef_NotPermitted0, {}));
            }
            else {
                if (PreviousaudioTrackUIDRef_Itemss.find(ID) != PreviousaudioTrackUIDRef_Itemss.end()) {
                    Track.AddError(Error, item_audioTrack, j, Adm_Message(conformance::Adm_ID_Duplicate, {{"name", CraftName(item_Infos[item_audioTrack].Name, true)}, {"actual", ID}}));
                }
                else {
                    PreviousaudioTrackUIDRef_Itemss.insert(ID);
                }
            }
        }
    }

    if (TransportTrackFormat.Attributes_Present[transportTrackFormat_numIDs]) {
        const auto& numIDs = TransportTrackFormat.Attributes[transportTrackFormat_numIDs];
        auto numIDs_Int = strtoul(numIDs.c_str(), nullptr, 10);
        if (to_string(numIDs_Int) != numIDs) {
            TransportTrackFormat.AddError(Error, 0x80 | (int8u)transportTrackFormat_numIDs, E::Form, File_Adm_Private, numIDs);
        }
    }

    MoveErrors(File_Adm_Private, item_transportTrackFormat);
}

//---------------------------------------------------------------------------
int file_adm_private::parse(const void* const Buffer, size_t Buffer_Size)
{
    #define XML_BEGIN \

    #define XML_ATTR_START \
        for (;;) { \
            { \
                int Result = Attribute(); \
                if (Result < 0) { \
                    break; \
                } \
                if (Result > 0) { \
                    return Result; \
                } \
            } \
            if (false) { \
            } \

    #define XML_ATTR_END \
        } \

    #define XML_VALUE \
        { \
            auto Result = Value(); \
            if (Result > 0) { \
                return Result; \
            } \
        } \

    #define XML_ELEM_START \
        Enter(); \
        for (;;) { \
            { \
                int Result = NextElement(); \
                if (Result < 0) { \
                    break; \
                } \
                if (Result > 0) { \
                    return Result; \
                } \
            } \
            if (false) { \
            } \

    #define XML_ELEM_END \
        } \
        Leave(); \

    #define XML_SUB(_A) \
        { \
            int Result = _A; \
            if (Result > 0) { \
                return Result; \
            } \
        } \

    #define XML_END \
        return -1;
   
    // Element Start
    #define ELEMENT_s(UP,NAME,CALL) \
        else if (!tfsxml_strcmp_charp(b, #NAME)) \
        { \
            auto& Elements_Up = UP##_Content.Elements[UP##_##NAME]; \
            auto& Items_##NAME = Items[item_##NAME]; \
            if (IsInit()) { \
                CALL; \
                if (item_Infos[item_##NAME].Element_Infos) { \
                    Elements_Up.emplace_back(string(1, '\0')); \
                } \
            } \
            Item_Struct& NAME##_Content = IsInit() ? Items_##NAME.New() : Items_##NAME.Items.back(); \
            if (IsInit()) { \
                Attributes_Counts[Level].clear(); \
                Attributes_Counts[Level].resize(NAME##_Attribute_Max); \
                Extra[Level].clear(); \
            } \
            XML_ATTR_START \

    #define ELEMENT_S(UP,NAME) \
        ELEMENT_s(UP,NAME,{}) \

    // Element Middle
    #define ELEMENT_M(NAME) \
                else { \
                    Check_Attributes_NotPartOfSpecs(item_##NAME, Items[item_##NAME].Items.size() - 1, b, NAME##_Content); \
                } \
            XML_ATTR_END \
            CheckErrors_Attributes(this, item_##NAME, Attributes_Counts[Level]); \
            if (item_Infos[item_##NAME].Element_Infos) { \
                XML_ELEM_START \

    #define ELEMENT_e(NAME,UP,CALL) \
                else { \
                    string Value = tfsxml_decode(b); \
                    if (Extra[Level].find(Value) == Extra[Level].end() && Value.rfind("!--", 0)) { \
                        Extra[Level].insert(Value); \
                        Check_Elements_NotPartOfSpecs(item_##NAME, Items[item_##NAME].Items.size() - 1, b, NAME##_Content); \
                    } \
                } \
                XML_ELEM_END \
                CheckErrors_Elements(this, item_##NAME); \
            } \
            else { \
                XML_VALUE \
                Elements_Up.emplace_back(tfsxml_decode(v)); \
            } \
            CALL; \
        } \

    // Element End
    #define ELEMENT_E(NAME,UP) \
        ELEMENT_e(NAME,UP,{}) \

    // Attribute
    #define ATTRIBUTE(NAME,ATTR) \
        else if (!tfsxml_strcmp_charp(b, #ATTR)) { \
            NAME##_Content.Attributes[NAME##_##ATTR].assign(tfsxml_decode(v)); \
            Attributes_Counts[Level][NAME##_##ATTR]++; \
        } \

    #define ATTRIB_ID(NAME,ATTR) \
        else if (!tfsxml_strcmp_charp(b, #ATTR)) { \
            NAME##_Content.Attributes[NAME##_##ATTR].assign(tfsxml_decode(v)); \
            Attributes_Counts[Level][NAME##_##ATTR]++; \
            CheckErrors_ID(this, NAME##_Content.Attributes[NAME##_##ATTR], item_Infos[item_##NAME], &this->Items[item_##NAME].Items, #NAME":"#ATTR); \
        } \

    #define ATTRIBU_I(NAME,ATTR) \
        else if (!tfsxml_strcmp_charp(b, #ATTR)) { \
            if (!tfsxml_decode(v).empty()) { \
                NAME##_Content.Attributes[NAME##_##ATTR].assign(string(1, '\0')); \
            } \
            Attributes_Counts[Level][NAME##_##ATTR]++; \
        } \

    // Element
    #define ELEMENT__(NAME,ELEM) \
        else if (!tfsxml_strcmp_charp(b, #ELEM)) { \
            XML_ATTR_START \
                else { \
                    Check_Attributes_NotPartOfSpecs(item_##NAME, Items[item_##NAME].Items.size() - 1, b, NAME##_Content, #ELEM); \
                } \
            XML_ATTR_END \
            XML_VALUE \
            if (NAME##_Content.Elements[NAME##_##ELEM].empty()) { \
                const auto Element_Infos = item_Infos[item_##NAME].Element_Infos; \
                if (Element_Infos) { \
                    const auto& Info = Element_Infos[NAME##_##ELEM]; \
                    if (Version < Info.Min() || Version > Info.Max()) { \
                        Check_Elements_NotPartOfSpecs(item_##NAME, Items[item_##NAME].Items.size() - 1, b, NAME##_Content); \
                    } \
                } \
            } \
            NAME##_Content.Elements[NAME##_##ELEM].push_back(tfsxml_decode(v)); \
        } \

    #define ELEMENT_I(NAME,ELEM) \
        else if (!tfsxml_strcmp_charp(b, #ELEM)) { \
            XML_ATTR_START \
                else { \
                    Check_Attributes_NotPartOfSpecs(item_##NAME, Items[item_##NAME].Items.size() - 1, b, NAME##_Content, #ELEM); \
                } \
            XML_ATTR_END \
            XML_VALUE \
            if (v.len) { \
                NAME##_Content.Elements[NAME##_##ELEM].push_back(string(1, '\0')); \
            } \
        } \

    if (auto Result = Init(Buffer, Buffer_Size)) {
        return Result;
    }

    XML_ELEM_START
        else if (!tfsxml_strcmp_charp(b, "audioFormatCustom")) {
            XML_ELEM_START
                if (!tfsxml_strcmp_charp(b, "audioFormatCustomSet")) {
                    XML_ELEM_START
                        if (!tfsxml_strcmp_charp(b, "dbmd")) {
                            XML_SUB(dbmd());
                        }
                    XML_ELEM_END
                }
            XML_ELEM_END
        }
        else if (!tfsxml_strcmp_charp(b, "audioFormatExtended"))
        {
            XML_SUB(audioFormatExtended())

            Items[item_profileList_audioFormatExtended] = std::move(Items[item_profileList]);
            Items[item_profile_audioFormatExtended] = std::move(Items[item_profile]);
        }
        if (!tfsxml_strcmp_charp(b, "ebuCoreMain"))
        {
            XML_ATTR_START
                if ((!tfsxml_strcmp_charp(b, "xmlns") || !tfsxml_strcmp_charp(b, "xsi:schemaLocation"))) {
                    for (size_t i = 0; i < schema_String_Size; i++) {
                        if (tfsxml_strstr_charp(v, schema_String[i]).len) {
                            Schema = (schema)(i + 1);
                        }
                    }
                    if (Schema == Schema_Unknown) {
                        DolbyProfileCanNotBeVersion1 = true;
                    }
                }
            XML_ATTR_END
            XML_ELEM_START
                    if (!tfsxml_strcmp_charp(b, "coreMetadata"))
                    {
                        XML_SUB(coreMetadata());
                    }
            XML_ELEM_END
        }
        if (!tfsxml_strcmp_charp(b, "frame"))
        {
            if (IsInit()) {
                clear();
                Version_S = 0;
            }
            auto version_Present = false;
            XML_ATTR_START
                if (!tfsxml_strcmp_charp(b, "version")) {
                    version_Present = true;
                    if (!tfsxml_strncmp_charp(v, "ITU-R_BS.2125-", 14) && v.len == 15 && v.buf[14] >= '0' && v.buf[14] <= '9') {
                        Version_S = v.buf[14] - '0';
                    }
                    else {
                        Version_S_String = tfsxml_decode(v);
                        Version_S = -1;
                    }
                }
            XML_ATTR_END
            XML_SUB(format());
            if (!version_Present) {
                auto& Root = Items[item_root].Items;
                if (Root.empty()) {
                    Items[item_root].New(); // e.g. frame without content, the error needs a root
                }
                Root[0].AddError(Error, 0x80 | root_version, E::Present0, 0, Source_DolbyE_1_2);
            }
        }
        if (!tfsxml_strcmp_charp(b, "format"))
        {
            XML_SUB(format());
        }
    XML_ELEM_END
    XML_END
}


void file_adm_private::clear()
{
    bool IsFromChna = Items[item_transportTrackFormat].Items.empty() && !Items[item_audioTrack].Items.empty();
    for (size_t i = 0; i < item_Max; i++) {
        if (IsFromChna && i == item_audioTrack) {
            continue;
        }
        auto& Item = Items[i];
        Item.Items.clear();
    }
    Version_String.clear();
    Version_S_String.clear();
    Version = 0;
    Version_S = -1;
    IsAtmos = false;
    Schema = Schema_Unknown;
    DolbyProfileCanNotBeVersion1 = false;
    IsLocalTimeReference = false;
    IsPartial = false;
    profileInfos.clear();
    loudnessMetadata_Source.clear();
    Ebu_LastBlockFormatEnd = {};
    Ebu_BlockFormat_z_Previous = -1;
    Ebu_ChannelFormat_Infos.clear();
    Ebu_Renderer_Programme.clear();
}

int file_adm_private::coreMetadata()
{
    XML_BEGIN
    XML_ELEM_START
        if (!tfsxml_strcmp_charp(b, "format"))
        {
            XML_SUB(format());
        }
        // Broadcast metadata e.g. converted from BWF bext or ubxt chunks (ITU-R BS.2088-2 11)
        else if (!tfsxml_strcmp_charp(b, "creator"))
        {
            XML_ELEM_START
                if (!tfsxml_strcmp_charp(b, "contactDetails"))
                {
                    XML_ELEM_START
                        if (!tfsxml_strcmp_charp(b, "name"))
                        {
                            XML_VALUE
                            BroadcastMetadata.CreatorName = tfsxml_decode(v);
                        }
                    XML_ELEM_END
                }
                else if (!tfsxml_strcmp_charp(b, "organisationDetails"))
                {
                    XML_ELEM_START
                        if (!tfsxml_strcmp_charp(b, "organisationName"))
                        {
                            XML_VALUE
                            BroadcastMetadata.OrganisationName = tfsxml_decode(v);
                        }
                    XML_ELEM_END
                }
            XML_ELEM_END
        }
        else if (!tfsxml_strcmp_charp(b, "description"))
        {
            if (IsInit()) {
                BroadcastMetadata_DescriptionType = 0;
            }
            XML_ATTR_START
                else if (!tfsxml_strcmp_charp(b, "typeDefinition"))
                {
                    if (!tfsxml_strcmp_charp(v, "bextDescription"))
                        BroadcastMetadata_DescriptionType = 1;
                    else if (!tfsxml_strcmp_charp(v, "ubxtDescription"))
                        BroadcastMetadata_DescriptionType = 2;
                    else
                        BroadcastMetadata_DescriptionType = 3;
                    if (BroadcastMetadata_DescriptionType <= 2)
                        BroadcastMetadata.IsFromBext = true;
                }
            XML_ATTR_END
            XML_ELEM_START
                if (!tfsxml_strcmp_charp(b, "dc:description"))
                {
                    XML_VALUE
                    // ubxt (UTF-8) has priority over bext (ASCII)
                    if (BroadcastMetadata_DescriptionType == 2 || (BroadcastMetadata_DescriptionType < 2 && BroadcastMetadata.Description.empty()))
                        BroadcastMetadata.Description = tfsxml_decode(v);
                }
            XML_ELEM_END
        }
        else if (!tfsxml_strcmp_charp(b, "date"))
        {
            XML_ELEM_START
                if (!tfsxml_strcmp_charp(b, "created"))
                {
                    XML_ATTR_START
                        else if (!tfsxml_strcmp_charp(b, "startDate"))
                            BroadcastMetadata.CreatedDate = tfsxml_decode(v);
                        else if (!tfsxml_strcmp_charp(b, "startTime"))
                            BroadcastMetadata.CreatedTime = tfsxml_decode(v);
                    XML_ATTR_END
                }
            XML_ELEM_END
        }
        else if (!tfsxml_strcmp_charp(b, "identifier"))
        {
            if (IsInit()) {
                BroadcastMetadata_IsUmid = false;
            }
            XML_ATTR_START
                else if (!tfsxml_strcmp_charp(b, "formatLabel"))
                    BroadcastMetadata_IsUmid = !tfsxml_strcmp_charp(v, "UMID");
            XML_ATTR_END
            XML_ELEM_START
                if (BroadcastMetadata_IsUmid && !tfsxml_strcmp_charp(b, "dc:identifier"))
                {
                    XML_VALUE
                    BroadcastMetadata.UMID = tfsxml_decode(v);
                }
            XML_ELEM_END
        }
    XML_ELEM_END
    XML_END
}

int file_adm_private::format()
{
    if (IsInit()) {
        clear();
        Items[item_root].New();
    }

    XML_BEGIN
    XML_ELEM_START
    else if (!tfsxml_strcmp_charp(b, "audioFormatCustom")) {
        XML_ELEM_START
            if (!tfsxml_strcmp_charp(b, "audioFormatCustomSet")) {
                XML_ELEM_START
                    if (!tfsxml_strcmp_charp(b, "admInformation")) {
                        if (IsInit()) {
                            profileInfos.clear();
                        }
                        XML_ELEM_START
                            if (!tfsxml_strcmp_charp(b, "profile")) {
                                if (IsInit()) {
                                    profileInfos.resize(profileInfos.size() + 1);
                                }
                                profile_info& profileInfo = profileInfos[profileInfos.size() - 1];
                                XML_ATTR_START
                                    for (size_t i = 0; i < profile_names_size; i++)
                                    {
                                        if (!tfsxml_strcmp_charp(b, profile_names[i])) {
                                            profileInfo.Strings[i] = tfsxml_decode(v);
                                            if (!i && profileInfo.Strings[0].size() >= 12 && !profileInfo.Strings[0].compare(profileInfo.Strings[0].size() - 12, 12, " ADM Profile"))
                                                profileInfo.Strings[0].resize(profileInfo.Strings[0].size() - 12);
                                        }
                                    }
                                XML_ATTR_END
                            }
                        XML_ELEM_END
                    }
                    if (!tfsxml_strcmp_charp(b, "dbmd")) {
                        XML_SUB(dbmd());
                    }
                XML_ELEM_END
            }
        XML_ELEM_END
    }
    else if (!tfsxml_strcmp_charp(b, "audioFormatExtended")) {
        XML_SUB(audioFormatExtended());

        Items[item_profileList_audioFormatExtended] = std::move(Items[item_profileList]);
        Items[item_profile_audioFormatExtended] = std::move(Items[item_profile]);
    }
    else if (!tfsxml_strcmp_charp(b, "frameHeader")) {
        XML_SUB(frameHeader());

        Items[item_profileList_frameHeader] = std::move(Items[item_profileList]);
        Items[item_profile_frameHeader] = std::move(Items[item_profile]);
    }
    else if (!tfsxml_strcmp_charp(b, "technicalAttributeString")) {
        // Broadcast metadata e.g. converted from BWF bext or ubxt chunks (ITU-R BS.2088-2 11)
        if (IsInit()) {
            BroadcastMetadata_IsCodingHistory = false;
        }
        XML_ATTR_START
            else if (!tfsxml_strcmp_charp(b, "typeDefinition"))
                BroadcastMetadata_IsCodingHistory = !tfsxml_strcmp_charp(v, "CodingHistory");
        XML_ATTR_END
        XML_VALUE
        if (BroadcastMetadata_IsCodingHistory)
            BroadcastMetadata.CodingHistory = tfsxml_decode(v);
    }
    XML_ELEM_END
    XML_END
}

static const size_t BlockFormat_MaxParsed = 2;

int file_adm_private::audioFormatExtended()
{
    if (IsInit()) {
        if (Items[item_root].Items.empty()) {
            Items[item_root].New();
        }
        Items[item_root].Items.back().Elements[root_audioFormatExtended].push_back({});
        Items[item_audioFormatExtended].New();
    }

    auto audioBlockformat_Reduce = [&]() {
        auto& ChannelFormats = Items[item_audioChannelFormat].Items;
        auto& ChannelFormat = ChannelFormats.back();
        auto& ChannelFormat_BlockFormats = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat];
        if (ChannelFormat_BlockFormats.size() < BlockFormat_MaxParsed) {
            return;
        }

        // We keep track of only few first blocks + the last one, while we keep doing conformance check on all blocks
        auto& BlockFormats = Items[item_audioBlockFormat].Items;

        auto& BlockFormat_gains = BlockFormats.back().Elements[audioBlockFormat_gain];
        auto& Gains = Items[item_gain].Items;
        Gains.resize(BlockFormat_gains.size());

        auto& BlockFormat_headphoneVirtualises = BlockFormats.back().Elements[audioBlockFormat_headphoneVirtualise];
        auto& HeadphoneVirtualises = Items[item_headphoneVirtualise].Items;
        HeadphoneVirtualises.resize(BlockFormat_headphoneVirtualises.size());

        auto& BlockFormat_positions = BlockFormats.back().Elements[audioBlockFormat_position];
        auto& Positions = Items[item_position].Items;
        Positions.resize(BlockFormat_positions.size());

        auto& BlockFormat_jumpPosition = BlockFormats.back().Elements[audioBlockFormat_jumpPosition];
        auto& JumpPositions = Items[item_jumpPosition].Items;
        JumpPositions.resize(BlockFormat_jumpPosition.size());

        auto& BlockFormat_channelLock = BlockFormats.back().Elements[audioBlockFormat_channelLock];
        auto& ChannelLocks = Items[item_channelLock].Items;
        ChannelLocks.resize(BlockFormat_channelLock.size());

        auto& BlockFormat_objectDivergence = BlockFormats.back().Elements[audioBlockFormat_objectDivergence];
        auto& ObjectDivergences = Items[item_objectDivergence].Items;
        ObjectDivergences.resize(BlockFormat_objectDivergence.size());

        auto& BlockFormat_zoneExclusions = BlockFormats.back().Elements[audioBlockFormat_zoneExclusion];
        auto& ZoneExclusions = Items[item_zoneExclusion].Items;
        auto& Zones = Items[item_zone].Items;
        size_t Zones_ToRemove = 0;
        for (size_t i = ZoneExclusions.size() - BlockFormat_zoneExclusions.size(); i < ZoneExclusions.size(); i++) {
            const auto& ZoneExclusion = ZoneExclusions[i];
            Zones_ToRemove += ZoneExclusion.Elements[zoneExclusion_zone].size();
        }
        Zones.resize(Zones.size() - Zones_ToRemove);
        ZoneExclusions.resize(BlockFormat_zoneExclusions.size());

        auto& matrixes = Items[item_matrix].Items;
        matrixes.clear();
        
        auto& coefficients = Items[item_coefficient].Items;
        coefficients.clear();

        MoveErrors(this, item_audioChannelFormat);
        ChannelFormat_BlockFormats.pop_back();
        BlockFormats.pop_back();
        if (ChannelFormat_BlockFormat_ReduceCount.size() < ChannelFormats.size()) {
            ChannelFormat_BlockFormat_ReduceCount.resize(ChannelFormats.size());
        }
        ChannelFormat_BlockFormat_ReduceCount.back()++;
    };

    Item_Struct& audioFormatExtended_Content = Items[item_audioFormatExtended].Items.back();
    XML_BEGIN
    XML_ATTR_START
        if (!tfsxml_strcmp_charp(b, "version")) {
            if (!tfsxml_strncmp_charp(v, "ITU-R_BS.2076-", 14) && v.len == 15 && v.buf[14] >= '0' && v.buf[14] <= '9') {
                Version = v.buf[14] - '0';
            }
            else {
                Version_String = tfsxml_decode(v);
                Version = -1;
            }
        }
    XML_ATTR_END
    XML_ELEM_START
    ELEMENT_S(audioFormatExtended, audioProgramme)
        ATTRIB_ID(audioProgramme, audioProgrammeID)
        ATTRIBUTE(audioProgramme, audioProgrammeName)
        ATTRIBUTE(audioProgramme, audioProgrammeLanguage)
        ATTRIBUTE(audioProgramme, start)
        ATTRIBUTE(audioProgramme, end)
        ATTRIBUTE(audioProgramme, typeLabel)
        ATTRIBUTE(audioProgramme, typeDefinition)
        ATTRIBUTE(audioProgramme, typeLink)
        ATTRIBUTE(audioProgramme, typeLanguage)
        ATTRIBUTE(audioProgramme, formatLabel)
        ATTRIBUTE(audioProgramme, formatDefinition)
        ATTRIBUTE(audioProgramme, formatLink)
        ATTRIBUTE(audioProgramme, formatLanguage)
        ATTRIBUTE(audioProgramme, maxDuckingDepth)
        ELEMENT_M(audioProgramme)
        ELEMENT_S(audioProgramme, audioProgrammeLabel)
            ATTRIBUTE(audioProgrammeLabel, language)
            ELEMENT_M(audioProgrammeLabel)
            ELEMENT_e(audioProgrammeLabel, audioProgramme, audioProgrammeLabel_Check(this))
        ELEMENT__(audioProgramme, audioContentIDRef)
        ELEMENT_s(audioProgramme, loudnessMetadata, loudnessMetadata_Source.push_back('P'))
            ATTRIBUTE(loudnessMetadata, loudnessMethod)
            ATTRIBUTE(loudnessMetadata, loudnessRecType)
            ATTRIBUTE(loudnessMetadata, loudnessCorrectionType)
            ELEMENT_M(loudnessMetadata)
            ELEMENT__(loudnessMetadata, integratedLoudness)
            ELEMENT_I(loudnessMetadata, loudnessRange)
            ELEMENT_I(loudnessMetadata, maxTruePeak)
            ELEMENT_I(loudnessMetadata, maxMomentary)
            ELEMENT_I(loudnessMetadata, maxShortTerm)
            ELEMENT_I(loudnessMetadata, dialogueLoudness)
            ELEMENT_s(loudnessMetadata, renderer, Ebu_Renderer_Programme.push_back((size_t)-1))
                ATTRIBUTE(renderer, uri)
                ATTRIBUTE(renderer, name)
                ATTRIBUTE(renderer, version)
                ATTRIBUTE(renderer, coordinateMode)
                ELEMENT_M(renderer)
                ELEMENT_I(renderer, audioPackFormatIDRef)
                ELEMENT_I(renderer, audioObjectIDRef)
                ELEMENT_E(renderer, loudnessMetadata)
            ELEMENT_e(loudnessMetadata, audioProgramme, loudnessMetadata_Check(this, item_audioProgramme))
        ELEMENT_S(audioProgramme, audioProgrammeReferenceScreen)
            ATTRIBUTE(audioProgrammeReferenceScreen, aspectRatio)
            ELEMENT_M(audioProgrammeReferenceScreen)
            ELEMENT_S(audioProgrammeReferenceScreen, screenCentrePosition)
                ATTRIBUTE(screenCentrePosition, coordinate)
                ATTRIBUTE(screenCentrePosition, azimuth)
                ATTRIBUTE(screenCentrePosition, elevation)
                ATTRIBUTE(screenCentrePosition, distance)
                ATTRIBUTE(screenCentrePosition, X)
                ATTRIBUTE(screenCentrePosition, Y)
                ATTRIBUTE(screenCentrePosition, Z)
                ELEMENT_M(screenCentrePosition)
                ELEMENT_E(screenCentrePosition, audioProgrammeReferenceScreen)
            ELEMENT_S(audioProgrammeReferenceScreen, screenWidth)
                ATTRIBUTE(screenWidth, coordinate)
                ATTRIBUTE(screenWidth, azimuth)
                ATTRIBUTE(screenWidth, X)
                ELEMENT_M(screenWidth)
                ELEMENT_e(screenWidth, audioProgrammeReferenceScreen, screenWidth_Check(this))
            ELEMENT_e(audioProgrammeReferenceScreen, audioProgramme, audioProgrammeReferenceScreen_Check(this))
        ELEMENT_S(audioProgramme, authoringInformation)
            ELEMENT_M(authoringInformation)
            ELEMENT_S(authoringInformation, referenceLayout)
                ELEMENT_M(referenceLayout)
                ELEMENT__(referenceLayout, audioPackFormatIDRef)
                ELEMENT_E(referenceLayout, authoringInformation)
            ELEMENT_s(authoringInformation, renderer, Ebu_Renderer_Programme.push_back(Items[item_audioProgramme].Items.size() - 1))
                ATTRIBUTE(renderer, uri)
                ATTRIBUTE(renderer, name)
                ATTRIBUTE(renderer, version)
                ATTRIBUTE(renderer, coordinateMode)
                ELEMENT_M(renderer)
                ELEMENT_I(renderer, audioPackFormatIDRef)
                ELEMENT_I(renderer, audioObjectIDRef)
                ELEMENT_E(renderer, authoringInformation)
            ELEMENT_e(authoringInformation, audioProgramme, authoringInformation_Check(this))
        ELEMENT__(audioProgramme, alternativeValueSetIDRef)
        ELEMENT_e(audioProgramme, audioFormatExtended, audioProgramme_Check(this))
    ELEMENT_S(audioFormatExtended, audioContent)
        ATTRIB_ID(audioContent, audioContentID)
        ATTRIBUTE(audioContent, audioContentName)
        ATTRIBUTE(audioContent, audioContentLanguage)
        ATTRIBUTE(audioContent, typeLabel)
        ELEMENT_M(audioContent)
        ELEMENT__(audioContent, audioObjectIDRef)
        ELEMENT_S(audioContent, audioContentLabel)
            ATTRIBUTE(audioContentLabel, language)
            ELEMENT_M(audioContentLabel)
            ELEMENT_e(audioContentLabel, audioContent, audioContentLabel_Check(this))
        ELEMENT_s(audioContent, loudnessMetadata, loudnessMetadata_Source.push_back('C'))
            ATTRIBUTE(loudnessMetadata, loudnessMethod)
            ATTRIBUTE(loudnessMetadata, loudnessRecType)
            ATTRIBUTE(loudnessMetadata, loudnessCorrectionType)
            ELEMENT_M(loudnessMetadata)
            ELEMENT__(loudnessMetadata, integratedLoudness)
            ELEMENT_I(loudnessMetadata, loudnessRange)
            ELEMENT_I(loudnessMetadata, maxTruePeak)
            ELEMENT_I(loudnessMetadata, maxMomentary)
            ELEMENT_I(loudnessMetadata, maxShortTerm)
            ELEMENT_I(loudnessMetadata, dialogueLoudness)
            ELEMENT_s(loudnessMetadata, renderer, Ebu_Renderer_Programme.push_back((size_t)-1))
                ATTRIBUTE(renderer, uri)
                ATTRIBUTE(renderer, name)
                ATTRIBUTE(renderer, version)
                ATTRIBUTE(renderer, coordinateMode)
                ELEMENT_M(renderer)
                ELEMENT_I(renderer, audioPackFormatIDRef)
                ELEMENT_I(renderer, audioObjectIDRef)
                ELEMENT_E(renderer, loudnessMetadata)
            ELEMENT_e(loudnessMetadata, audioContent, loudnessMetadata_Check(this, item_audioContent))
        ELEMENT_S(audioContent, dialogue)
            ATTRIBUTE(dialogue, nonDialogueContentKind)
            ATTRIBUTE(dialogue, dialogueContentKind)
            ATTRIBUTE(dialogue, mixedContentKind)
            ELEMENT_M(dialogue)
            ELEMENT_E(dialogue, audioContent)
        ELEMENT__(audioContent, alternativeValueSetIDRef)
        ELEMENT_e(audioContent, audioFormatExtended, audioContent_Check(this))
    ELEMENT_S(audioFormatExtended, audioObject)
        ATTRIB_ID(audioObject, audioObjectID)
        ATTRIBUTE(audioObject, audioObjectName)
        ATTRIBUTE(audioObject, start)
        ATTRIBUTE(audioObject, startTime)
        ATTRIBUTE(audioObject, duration)
        ATTRIBUTE(audioObject, dialogue)
        ATTRIBUTE(audioObject, importance)
        ATTRIBUTE(audioObject, interact)
        ATTRIBUTE(audioObject, disableDucking)
        ATTRIBUTE(audioObject, typeLabel)
        ELEMENT_M(audioObject)
        ELEMENT__(audioObject, audioPackFormatIDRef)
        ELEMENT__(audioObject, audioObjectIDRef)
        ELEMENT_S(audioObject, audioObjectLabel)
            ATTRIBUTE(audioObjectLabel, language)
            ELEMENT_M(audioObjectLabel)
            ELEMENT_e(audioObjectLabel, audioObject, audioObjectLabel_Check(this))
        ELEMENT_S(audioObject, audioComplementaryObjectGroupLabel)
            ATTRIBUTE(audioComplementaryObjectGroupLabel, language)
            ELEMENT_M(audioComplementaryObjectGroupLabel)
            ELEMENT_e(audioComplementaryObjectGroupLabel, audioObject, audioComplementaryObjectGroupLabel_Check(this))
        ELEMENT__(audioObject, audioComplementaryObjectIDRef)
        ELEMENT__(audioObject, audioTrackUIDRef)
        ELEMENT_S(audioObject, audioObjectInteraction)
            ATTRIBUTE(audioObjectInteraction, onOffInteract)
            ATTRIBUTE(audioObjectInteraction, gainInteract)
            ATTRIBUTE(audioObjectInteraction, positionInteract)
            ELEMENT_M(audioObjectInteraction)
            ELEMENT_S(audioObjectInteraction, gainInteractionRange)
                ATTRIBUTE(gainInteractionRange, gainUnit)
                ATTRIBUTE(gainInteractionRange, bound)
                ELEMENT_M(gainInteractionRange)
                ELEMENT_E(gainInteractionRange, audioObjectInteraction)
            ELEMENT_S(audioObjectInteraction, positionInteractionRange)
                ATTRIBUTE(positionInteractionRange, coordinate)
                ATTRIBUTE(positionInteractionRange, bound)
                ELEMENT_M(positionInteractionRange)
                ELEMENT_E(positionInteractionRange, audioObjectInteraction)
            ELEMENT_E(audioObjectInteraction, audioObject)
        ELEMENT_S(audioObject, gain)
            ATTRIBUTE(gain, gainUnit)
            ELEMENT_M(gain)
            ELEMENT_E(gain, audioObject)
        ELEMENT__(audioObject, headLocked)
        ELEMENT_S(audioObject, positionOffset)
            ATTRIBUTE(positionOffset, coordinate)
            ELEMENT_M(positionOffset)
            ELEMENT_E(positionOffset, audioObject)
        ELEMENT__(audioObject, mute)
        ELEMENT_S(audioObject, alternativeValueSet)
            ATTRIBUTE(alternativeValueSet, alternativeValueSetID)
            ELEMENT_M(alternativeValueSet)
            ELEMENT_E(alternativeValueSet, audioObject)
        ELEMENT_e(audioObject, audioFormatExtended, audioObject_Check(this))
    ELEMENT_S(audioFormatExtended, audioPackFormat)
        ATTRIB_ID(audioPackFormat, audioPackFormatID)
        ATTRIBUTE(audioPackFormat, audioPackFormatName)
        ATTRIBUTE(audioPackFormat, typeDefinition)
        ATTRIBUTE(audioPackFormat, typeLabel)
        ATTRIBUTE(audioPackFormat, typeLink)
        ATTRIBUTE(audioPackFormat, typeLanguage)
        ATTRIBUTE(audioPackFormat, importance)
        ELEMENT_M(audioPackFormat)
        ELEMENT__(audioPackFormat, audioChannelFormatIDRef)
        ELEMENT__(audioPackFormat, audioPackFormatIDRef)
        ELEMENT__(audioPackFormat, absoluteDistance)
        ELEMENT__(audioPackFormat, encodePackFormatIDRef)
        ELEMENT__(audioPackFormat, decodePackFormatIDRef)
        ELEMENT__(audioPackFormat, inputPackFormatIDRef)
        ELEMENT__(audioPackFormat, outputPackFormatIDRef)
        ELEMENT__(audioPackFormat, normalization)
        ELEMENT__(audioPackFormat, nfcRefDist)
        ELEMENT__(audioPackFormat, screenRef)
        ELEMENT_E(audioPackFormat, audioFormatExtended)
    ELEMENT_S(audioFormatExtended, audioChannelFormat)
        ATTRIB_ID(audioChannelFormat, audioChannelFormatID)
        ATTRIBUTE(audioChannelFormat, audioChannelFormatName)
        ATTRIBUTE(audioChannelFormat, typeDefinition)
        ATTRIBUTE(audioChannelFormat, typeLabel)
        ELEMENT_M(audioChannelFormat)
        ELEMENT_s(audioChannelFormat, audioBlockFormat, audioBlockformat_Reduce())
            ATTRIB_ID(audioBlockFormat, audioBlockFormatID)
            ATTRIBUTE(audioBlockFormat, rtime)
            ATTRIBUTE(audioBlockFormat, duration)
            ATTRIBUTE(audioBlockFormat, lstart)
            ATTRIBUTE(audioBlockFormat, lduration)
            ATTRIBUTE(audioBlockFormat, initializeBlock)
            ELEMENT_M(audioBlockFormat)
            ELEMENT_S(audioBlockFormat, gain)
                ATTRIBUTE(gain, gainUnit)
                ELEMENT_M(gain)
                ELEMENT_e(gain, audioBlockFormat, gain_Check(this))
            ELEMENT__(audioBlockFormat, importance)
            ELEMENT__(audioBlockFormat, headLocked)
            ELEMENT_S(audioBlockFormat, jumpPosition)
                ATTRIBUTE(jumpPosition, interpolationLength)
                ELEMENT_M(jumpPosition)
                ELEMENT_E(jumpPosition, audioBlockFormat)
            ELEMENT_S(audioBlockFormat, headphoneVirtualise)
                ATTRIBUTE(headphoneVirtualise, bypass)
                ATTRIBUTE(headphoneVirtualise, DRR)
                ELEMENT_M(headphoneVirtualise)
                ELEMENT_E(headphoneVirtualise, audioBlockFormat)
            ELEMENT__(audioBlockFormat, speakerLabel)
            ELEMENT_S(audioBlockFormat, position)
                ATTRIBUTE(position, coordinate)
                ATTRIBUTE(position, bound)
                ATTRIBUTE(position, screenEdgeLock)
                ELEMENT_M(position)
                ELEMENT_E(position, audioBlockFormat)
            ELEMENT__(audioBlockFormat, outputChannelFormatIDRef)
            ELEMENT_S(audioBlockFormat, matrix)
                ELEMENT_M(matrix)
                ELEMENT_S(matrix, coefficient)
                    ATTRIBUTE(coefficient, gainUnit)
                    ATTRIBUTE(coefficient, gain)
                    ATTRIBUTE(coefficient, gainVar)
                    ATTRIBUTE(coefficient, phase)
                    ATTRIBUTE(coefficient, phaseVar)
                    ATTRIBUTE(coefficient, delay)
                    ATTRIBUTE(coefficient, delayVar)
                    ELEMENT_M(coefficient)
                    ELEMENT_e(coefficient, matrix, coefficient_Check(this))
                ELEMENT_e(matrix, audioBlockFormat, matrix_Check(this))
            ELEMENT__(audioBlockFormat, width)
            ELEMENT__(audioBlockFormat, height)
            ELEMENT__(audioBlockFormat, depth)
            ELEMENT__(audioBlockFormat, cartesian)
            ELEMENT__(audioBlockFormat, diffuse)
            ELEMENT_S(audioBlockFormat, channelLock)
                ATTRIBUTE(channelLock, maxDistance)
                ELEMENT_M(channelLock)
                ELEMENT_E(channelLock, audioBlockFormat)
            ELEMENT_S(audioBlockFormat, objectDivergence)
                ATTRIBUTE(objectDivergence, azimuthRange)
                ATTRIBUTE(objectDivergence, positionRange)
                ELEMENT_M(objectDivergence)
                ELEMENT_e(objectDivergence, audioBlockFormat, objectDivergence_Check(this))
            ELEMENT_S(audioBlockFormat, zoneExclusion)
                ELEMENT_M(zoneExclusion)
                ELEMENT_S(zoneExclusion, zone)
                    ATTRIBUTE(zone, minX)
                    ATTRIBUTE(zone, maxX)
                    ATTRIBUTE(zone, minY)
                    ATTRIBUTE(zone, maxY)
                    ATTRIBUTE(zone, minZ)
                    ATTRIBUTE(zone, maxZ)
                    ATTRIBUTE(zone, minElevation)
                    ATTRIBUTE(zone, maxElevation)
                    ATTRIBUTE(zone, minAzimuth)
                    ATTRIBUTE(zone, maxAzimuth)
                    ELEMENT_M(zone)
                    ELEMENT_E(zone, zoneExclusion)
                ELEMENT_e(zoneExclusion, audioBlockFormat, zoneExclusion_Check(this))
            ELEMENT__(audioBlockFormat, equation)
            ELEMENT__(audioBlockFormat, order)
            ELEMENT__(audioBlockFormat, degree)
            ELEMENT__(audioBlockFormat, normalization)
            ELEMENT__(audioBlockFormat, nfcRefDist)
            ELEMENT__(audioBlockFormat, screenRef)
            ELEMENT_e(audioBlockFormat, audioChannelFormat, audioBlockFormat_Check(this))
        ELEMENT_S(audioChannelFormat, frequency)
            ATTRIBUTE(frequency, typeDefinition)
            ELEMENT_M(frequency)
            ELEMENT_E(frequency, audioChannelFormat)
        ELEMENT_e(audioChannelFormat, audioFormatExtended, audioChannelFormat_Check(this))
            ELEMENT_S(audioFormatExtended, audioTrackUID)
        ATTRIB_ID(audioTrackUID, UID)
        ATTRIBUTE(audioTrackUID, sampleRate)
        ATTRIBUTE(audioTrackUID, bitDepth)
        ATTRIBUTE(audioTrackUID, typeLabel)
        ELEMENT_M(audioTrackUID)
        ELEMENT__(audioTrackUID, audioMXFLookUp)
        ELEMENT__(audioTrackUID, audioTrackFormatIDRef)
        ELEMENT__(audioTrackUID, audioChannelFormatIDRef)
        ELEMENT__(audioTrackUID, audioPackFormatIDRef)
        ELEMENT_E(audioTrackUID, audioFormatExtended)
    ELEMENT_S(audioFormatExtended, audioTrackFormat)
        ATTRIB_ID(audioTrackFormat, audioTrackFormatID)
        ATTRIBUTE(audioTrackFormat, audioTrackFormatName)
        ATTRIBUTE(audioTrackFormat, typeLabel)
        ATTRIBUTE(audioTrackFormat, typeDefinition)
        ATTRIBUTE(audioTrackFormat, formatLabel)
        ATTRIBUTE(audioTrackFormat, formatDefinition)
        ATTRIBUTE(audioTrackFormat, formatLink)
        ATTRIBUTE(audioTrackFormat, formatLanguage)
        ELEMENT_M(audioTrackFormat)
        ELEMENT__(audioTrackFormat, audioStreamFormatIDRef)
        ELEMENT_E(audioTrackFormat, audioFormatExtended)
    ELEMENT_S(audioFormatExtended, audioStreamFormat)
        ATTRIB_ID(audioStreamFormat, audioStreamFormatID)
        ATTRIBUTE(audioStreamFormat, audioStreamFormatName)
        ATTRIBUTE(audioStreamFormat, typeLabel)
        ATTRIBUTE(audioStreamFormat, typeDefinition)
        ATTRIBUTE(audioStreamFormat, formatLabel)
        ATTRIBUTE(audioStreamFormat, formatDefinition)
        ATTRIBUTE(audioStreamFormat, formatLink)
        ATTRIBUTE(audioStreamFormat, formatLanguage)
        ELEMENT_M(audioStreamFormat)
        ELEMENT__(audioStreamFormat, audioChannelFormatIDRef)
        ELEMENT__(audioStreamFormat, audioPackFormatIDRef)
        ELEMENT__(audioStreamFormat, audioTrackFormatIDRef)
        ELEMENT_E(audioStreamFormat, audioFormatExtended)
    ELEMENT_S(audioFormatExtended, profileList)
        ELEMENT_M(profileList)
        ELEMENT_S(profileList, profile)
            ATTRIBUTE(profile, profileName)
            ATTRIBUTE(profile, profileVersion)
            ATTRIBUTE(profile, profileLevel)
            ELEMENT_M(profile)
            ELEMENT_E(profile, profileList)
        ELEMENT_e(profileList, audioFormatExtended, profileList_Check(this))
    ELEMENT_S(audioFormatExtended, tagList)
        ELEMENT_M(tagList)
        ELEMENT_S(tagList, tagGroup)
            ELEMENT_M(tagGroup)
            ELEMENT_S(tagGroup, tag)
                ATTRIBUTE(tag, class)
                ELEMENT_M(tag)
                ELEMENT_E(tag, tagGroup)
            ELEMENT__(tagGroup, audioProgrammeIDRef)
            ELEMENT__(tagGroup, audioContentIDRef)
            ELEMENT__(tagGroup, audioObjectIDRef)
            ELEMENT_E(tagGroup, tagList)
        ELEMENT_E(tagList, audioFormatExtended)
    XML_ELEM_END
    CheckErrors_Elements(this, item_audioFormatExtended);
    XML_END
}

int file_adm_private::dbmd()
{
    if (IsInit()) {
        if (Items[item_root].Items.empty()) {
            Items[item_root].New();
        }
        Items[item_dbmd].New();
    }

    Item_Struct& dbmd_Content = Items[item_dbmd].Items.back();
    XML_BEGIN
    XML_ATTR_START
    XML_ATTR_END
    XML_ELEM_START
    ELEMENT_S(dbmd, metadataSegment)
        ATTRIBUTE(metadataSegment, ID)
        ELEMENT_M(metadataSegment)
        ELEMENT_S(metadataSegment, dolbyE)
            ATTRIBUTE(dolbyE, ID)
            ELEMENT_M(dolbyE)
            ELEMENT__(dolbyE, frameRateCode)
            ELEMENT__(dolbyE, programConfig)
            ELEMENT__(dolbyE, smpteTimeCode)
            ELEMENT_e(dolbyE, metadataSegment, dolbyE_Check(this))
        ELEMENT_S(metadataSegment, ac3Program)
            ATTRIBUTE(ac3Program, ID)
            ELEMENT_M(ac3Program)
            ELEMENT_S(ac3Program, programInfo)
                ELEMENT_M(programInfo)
                ELEMENT__(programInfo, acMod)
                ELEMENT__(programInfo, bsMod)
                ELEMENT__(programInfo, lfeOn)
                ELEMENT_e(programInfo, ac3Program, programInfo_Check(this))
            ELEMENT__(ac3Program, cMixLev)
            ELEMENT__(ac3Program, surMixLev)
            ELEMENT__(ac3Program, dSurMod)
            ELEMENT__(ac3Program, dialNorm)
            ELEMENT__(ac3Program, copyRightB)
            ELEMENT__(ac3Program, origBs)
            ELEMENT_S(ac3Program, langCode)
                ATTRIBUTE(langCode, exists)
                ELEMENT_M(langCode)
                ELEMENT__(langCode, langCod)
                ELEMENT_e(langCode, ac3Program, langCode_Check(this))
            ELEMENT_S(ac3Program, audioProdInfo)
                ATTRIBUTE(audioProdInfo, exists)
                ELEMENT_M(audioProdInfo)
                ELEMENT__(audioProdInfo, mixLevel)
                ELEMENT__(audioProdInfo, roomTyp)
                ELEMENT_e(audioProdInfo, ac3Program, audioProdInfo_Check(this))
            ELEMENT_S(ac3Program, extBsi1e)
                ATTRIBUTE(extBsi1e, exists)
                ELEMENT_M(extBsi1e)
                ELEMENT__(extBsi1e, loRoCMixLev)
                ELEMENT__(extBsi1e, loRoSurMixLev)
                ELEMENT__(extBsi1e, ltRtCMixLev)
                ELEMENT__(extBsi1e, ltRtSurMixLev)
                ELEMENT__(extBsi1e, dMixMod)
                ELEMENT_e(extBsi1e, ac3Program, extBsi1e_Check(this))
            ELEMENT_S(ac3Program, extBsi2e)
                ATTRIBUTE(extBsi2e, exists)
                ELEMENT_M(extBsi2e)
                ELEMENT__(extBsi2e, dSurExMod)
                ELEMENT__(extBsi2e, dHeadPhonMod)
                ELEMENT__(extBsi2e, adConvTyp)
                ELEMENT_e(extBsi2e, ac3Program, extBsi2e_Check(this))
            ELEMENT_S(ac3Program, compr1)
                ATTRIBUTE(compr1, exists)
                ELEMENT_M(compr1)
                ELEMENT_e(compr1, ac3Program, compr1_Check(this))
            ELEMENT_S(ac3Program, dynRng1)
                ATTRIBUTE(dynRng1, exists)
                ELEMENT_M(dynRng1)
                ELEMENT_e(dynRng1, ac3Program, dynRng1_Check(this))
            ELEMENT__(ac3Program, programDescriptionText)
            ELEMENT_e(ac3Program, metadataSegment, ac3Program_Check(this))
        ELEMENT_S(metadataSegment, encodeParameters)
            ATTRIBUTE(encodeParameters, ID)
            ELEMENT_M(encodeParameters)
            ELEMENT__(encodeParameters, hpFOn)
            ELEMENT__(encodeParameters, bwLpFOn)
            ELEMENT__(encodeParameters, lfeLpFOn)
            ELEMENT__(encodeParameters, sur90On)
            ELEMENT__(encodeParameters, surAttOn)
            ELEMENT__(encodeParameters, rfPremphOn)
            ELEMENT_e(encodeParameters, metadataSegment, encodeParameters_Check(this))
        ELEMENT_e(metadataSegment, audioFormatExtended, metadataSegment_Check(this))
    XML_ELEM_END
    CheckErrors_Elements(this, item_dbmd);
    MoveErrors(this, item_dbmd);
    XML_END
}

int file_adm_private::frameHeader()
{
    if (IsInit()) {
        if (Items[item_root].Items.empty()) {
            Items[item_root].New();
        }
        Items[item_root].Items.back().Elements[root_frameHeader].push_back({});
        Items[item_frameHeader].New();
    }

    Item_Struct& frameHeader_Content = Items[item_frameHeader].Items.back();
    XML_BEGIN
    XML_ATTR_START
    XML_ATTR_END
    XML_ELEM_START
    ELEMENT_S(frameHeader, profileList)
        ELEMENT_M(profileList)
        ELEMENT_S(profileList, profile)
            ATTRIBUTE(profile, profileName)
            ATTRIBUTE(profile, profileVersion)
            ATTRIBUTE(profile, profileLevel)
            ELEMENT_M(profile)
            ELEMENT_E(profile, profileList)
        ELEMENT_e(profileList, audioFormatExtended, profileList_Check(this))
    ELEMENT_S(frameHeader, frameFormat)
        ATTRIB_ID(frameFormat, frameFormatID)
        ATTRIBUTE(frameFormat, start)
        ATTRIBUTE(frameFormat, duration)
        ATTRIBUTE(frameFormat, type)
        ATTRIBUTE(frameFormat, timeReference)
        ATTRIBUTE(frameFormat, flowID)
        ATTRIBUTE(frameFormat, countToFull)
        ATTRIBUTE(frameFormat, numMetadataChunks)
        ATTRIBUTE(frameFormat, countToSameChunk)
        ELEMENT_M(frameFormat)
        ELEMENT_S(frameFormat, changedIDs)
            ELEMENT_M(changedIDs)
            ELEMENT_E(changedIDs, frameFormat)
        ELEMENT_e(frameFormat, frameHeader, frameFormat_Check(this))
    ELEMENT_s(frameHeader, transportTrackFormat, if (Items[item_transportTrackFormat].Items.empty()) Items[item_audioTrack].Items.clear()) // Has priority over e.g. BW64 chna
        ATTRIB_ID(transportTrackFormat, transportID)
        ATTRIBUTE(transportTrackFormat, transportName)
        ATTRIBUTE(transportTrackFormat, numTracks)
        ATTRIBUTE(transportTrackFormat, numIDs)
        ELEMENT_M(transportTrackFormat)
        ELEMENT_S(transportTrackFormat, audioTrack)
            ATTRIBUTE(audioTrack, trackID)
            ATTRIBUTE(audioTrack, formatLabel)
            ATTRIBUTE(audioTrack, formatDefinition)
            ELEMENT_M(audioTrack)
            ELEMENT__(audioTrack, audioTrackUIDRef)
            ELEMENT_e(audioTrack, transportTrackFormat, audioTrack_Check(this))
        ELEMENT_e(transportTrackFormat, frameHeader, transportTrackFormat_Check(this))
    XML_ELEM_END
    CheckErrors_Elements(this, item_frameHeader);
    XML_END
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
static void FillErrors(file_adm_private* File_Adm_Private, const item item_Type, size_t i, const char* Name, vector<string>* Errors_Field, vector<string>* Errors_Value, vector<string>* Errors_Data, bool WarningError, size_t* Error_Count_Per_Type, bool IsAdvSSE, bool IsDolbyE, bool IsEbu3392, bool IsEbu3393)
{
    const bool IsAtmos = File_Adm_Private->IsAtmos;
    for (size_t k = 0; k < error_Type_Max; k++) {
    for (size_t l = 0; l < source_Max; l++) {
        if ((!IsAtmos && (l == Source_Atmos_1_0 || l == Source_Atmos_1_1))
         || (!IsDolbyE && l == Source_DolbyE_1_2)
         || (!IsAdvSSE && l == Source_AdvSSE_1)
         || (!IsEbu3392 && l == Source_Ebu3392)
         || (!IsEbu3393 && l == Source_Ebu3393)) {
            continue;
        }
        auto& Item = File_Adm_Private->Items[item_Type];
        if (!Item.Items[i].Errors[k][l].empty()) {
            for (size_t j = 0; j < Item.Items[i].Errors[k][l].size(); j++) {
                string Field = Name ? string(Name) : string();
                const auto& Item_Error = Item.Items[i].Errors[k][l][j];
                string Value = Item_Error.Path; // Path then text
                auto Message_Id = Item_Error.Id;
                auto Message_Args = Item_Error.Args;
                if (Message_Id) {
                    Value += conformance::Text_Get(Message_Id, Message_Args);
                }
                else if (!Value.empty() && Value[0] && Value.size() >= 5 && !Value.compare(Value.size() - 5, 5, "[...]")) {
                    Message_Id = conformance::Adm_Messages_MoreThanLimit;
                    if (Value.size() == 5) { // More errors about attributes or elements, the place is the general compliance of the item
                        Field = item_Infos[item_Type].Name ? (CraftName(item_Infos[item_Type].Name) + to_string(i) + " GeneralCompliance") : string("GeneralCompliance");
                    }
                }
                if (!Value.empty() && Value[0] == '!') {
                    auto End = Value.find('!', 1);
                    if (End != string::npos)
                    {
                        Field.insert(0, Value.substr(1, End - 1) + ' ');
                        Value.erase(0, End + 1);
                    }
                }
                if (!Value.empty() && Value[0] == ':') {
                    Field.clear();
                    auto Space = Value.find(' ');
                    auto End = Value.rfind(':', Space);
                    if (End != string::npos)
                    {
                        if (!Field.empty())
                            Field += ' ';
                        Field += Value.substr(1, End - 1);
                        Value.erase(0, End + 1);
                        for (;;)
                        {
                            auto Next = Field.find(':');
                            if (Next == string::npos)
                                break;
                            Field[Next] = ' ';
                        }
                    }
                }
                auto ErrorType = WarningError ? (size_t)Error : k;
                Error_Count_Per_Type[ErrorType]++;
                if (Error_Count_Per_Type[ErrorType] < 256)
                {

                    if (!Item_Error.Path.empty() && !Item_Error.Path[(size_t)e::Magic]) {
                        const auto ErrorType = Value[(size_t)e::ErrorType];
                        const auto Opt0 = Value[(size_t)e::Opt0];
                        const auto Element_Pos = Value[(size_t)e::AttEle] & 0x7F;
                        bool IsAttribute = ((int8s)Value[(size_t)e::AttEle]) < 0;

                        size_t Value_Pos = Value.size();
                        Field = item_Infos[item_Type].Name ? (CraftName(item_Infos[item_Type].Name) + to_string(i) + ' ') : string();
                        auto item_Type2 = item_Type;
                        while (Value_Pos > (size_t)e::Max) {
                            Value_Pos--;
                            const auto j = Value[Value_Pos];
                            Value_Pos--;
                            item_Type2 = (item)Value[Value_Pos];
                            Field += CraftName(item_Infos[item_Type2].Name) + to_string(j) + ' ';
                        }
                        const auto& item_Info = item_Infos[item_Type2];
                        const auto Info_Name = IsAttribute ? item_Info.Attribute_Infos[Element_Pos].Name : item_Info.Element_Infos[Element_Pos].Name;

                        //Message of the catalog for this kind of error, its field is the path then the name of the attribute or element
                        if (!Field.empty()) {
                            Field.pop_back();
                        }
                        Message_Args = {{"path", Field}, {"name", Info_Name}};
                        const auto& Tips = File_Adm_Private->Errors_Tips[k][l];
                        switch ((E)ErrorType) {
                        case E::Present0: Message_Id = IsAttribute ? conformance::Adm_Attribute_Missing : conformance::Adm_Element_Missing; break;
                        case E::Present1: Message_Id = IsAttribute ? conformance::Adm_Attribute_Present : conformance::Adm_Element_Present; break;
                        case E::Present2:
                            Message_Id = IsAttribute ? conformance::Adm_SubattributeCount_MoreThan1 : conformance::Adm_SubelementCount_MoreThan1;
                            Message_Args.emplace_back("actual", (int8u)Opt0);
                            break;
                        case E::Form:
                            Message_Id = IsAttribute ? conformance::Adm_AttributeValue_Malformed : conformance::Adm_ElementValue_Malformed;
                            Message_Args.emplace_back("actual", (int8u)Opt0 < Tips.size() ? Tips[(int8u)Opt0] : string());
                            break;
                        case E::Permitted:
                            Message_Id = IsAttribute ? conformance::Adm_AttributeValue_NotPermitted : conformance::Adm_ElementValue_NotPermitted;
                            Message_Args.emplace_back("actual", (int8u)Opt0 < Tips.size() ? Tips[(int8u)Opt0] : string());
                            break;
                        default:;
                        }
                        if (Message_Id) {
                            Field = conformance::Field_Get(Message_Id, Message_Args);
                            Value = conformance::Text_Get(Message_Id, Message_Args);
                        }
                    }
                    Errors_Field[ErrorType].push_back(Field);
                    Errors_Value[ErrorType].push_back(Value);
                    conformance::Text_AdditionalConstraint_Add(Errors_Value[ErrorType].back(), Source_Strings[l]);
                    string Data;
                    if (Message_Id) {
                        conformance::data Message_Data;
                        conformance::Data_Set(Message_Data, Message_Id, Message_Args);
                        Message_Data.Text = Value;
                        Message_Data.AdditionalConstraint = Source_Strings[l];
                        Data = conformance::Data_Serialize(Message_Data);
                    }
                    Errors_Data[ErrorType].push_back(Data);
                }
                else if (Error_Count_Per_Type[ErrorType] == 256)
                {
                    if (!Item_Error.Path.empty() && !Item_Error.Path[(size_t)e::Magic]) { // Error about an attribute or element, the place is the type of item
                        Field = item_Infos[item_Type].Name ? CraftName(item_Infos[item_Type].Name) : string("GeneralCompliance");
                    }
                    Errors_Field[ErrorType].push_back(Field);
                    Errors_Value[ErrorType].push_back("[...]");
                    conformance::data Message_Data;
                    Message_Data.Name = conformance::Message_Get(conformance::Adm_Messages_MoreThanLimit).Name;
                    Message_Data.Text = Errors_Value[ErrorType].back();
                    Errors_Data[ErrorType].push_back(conformance::Data_Serialize(Message_Data));
                }
            }
        }
    }
    }
}
#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Adm::File_Adm()
:File__Analyze()
{
    //Configuration
    Buffer_MaximumSize = 256 * 1024 * 1024;

    File_Adm_Private = new file_adm_private();
}

//---------------------------------------------------------------------------
File_Adm::~File_Adm()
{
    delete File_Adm_Private;
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
void File_Adm::Streams_Accept()
{
    Fill(Stream_General, 0, General_Format, "ADM");
    Stream_Prepare(Stream_Audio);
    if (!IsSub)
        Fill(Stream_Audio, StreamPos_Last, Audio_Format, "ADM");
}

//---------------------------------------------------------------------------
// EBU ADM profiles
// - EBU Tech 3392 "ADM broadcast production profile", referenced as urn:ebu:tech:3392:1.0:l[:t]
// - EBU Tech 3393 "EBU ADM production profile", writing requirements
//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
struct ebu_profile_limits {
    int32u audioProgrammeCount;
    int32u audioContentCount;
    int32u audioObjectCount;             // In the whole file or flow
    int32u concurrentAudioObjectCount;
    int32u interactiveObjectsCount;      // Per audioProgramme
    int32u complementaryGroupsCount;     // Per audioProgramme
    int32u audioObjectNestingLevel;
    int32u audioTrackUIDCount;           // In the whole file or flow
    int32u concurrentAudioTrackUIDCount;
    int32u audioPackFormatCount;         // Without common definitions
    int32u audioPackFormatNestingLevel;  // Without common definitions
    int32u audioChannelFormatCount;      // Without common definitions, same limit for audioStreamFormat and audioTrackFormat
    int32u nameLength;
    int32u trackCount;                   // In the audio file, recommendation
    bool   PerProgrammeCountsAreConcurrent;
};
// 0 means unbounded
static const ebu_profile_limits Ebu3392_Limits[] = {
    {  4,   4,   8,   4,  1,  4, 2,  32,   0,  16, 1,   32,  32,  32, false }, // Level 1
    { 16,  16,  64,  20,  4, 16, 2, 128,   0,  64, 2,  128,  32,  64, false }, // Level 2
    { 32, 128, 512, 128, 16, 64, 4, 512,   0, 256, 4,  512,  32, 128, false }, // Level 3
    {  0,   0,   0,   0,  0,  0, 0,   0,   0,   0, 0,    0,   0,   0, false }, // Level 4
};
static const ebu_profile_limits Ebu3393_Limits =
    { 32, 128,   0, 128, 32, 32, 6,   0, 128, 256, 5, 1024, 128, 128, true  };

// Arguments of Adm_version_NotPermitted, with the value of the version attribute of audioFormatExtended if present
static conformance::args Version_Args(const file_adm_private* File_Adm_Private, conformance::args Args) {
    auto Actual = File_Adm_Private->Version_String;
    if (Actual.empty() && File_Adm_Private->Version) {
        Actual = "ITU-R_BS.2076-" + to_string(File_Adm_Private->Version);
    }
    if (!Actual.empty()) {
        Args.emplace_back("actual", std::move(Actual));
    }
    return Args;
}

static int Ebu_TypeFromID(const string& ID) {
    // XX_yyyyxxxx[...], yyyy is the typeLabel
    if (ID.size() < 7 || ID[2] != '_' || !IsHexaDigit(ID, 3, 4)) {
        return 0;
    }
    return (int)strtoul(ID.substr(3, 4).c_str(), nullptr, 16);
}

static int Ebu_Type(const Item_Struct& Item, size_t typeLabel_Pos, size_t typeDefinition_Pos, size_t ID_Pos) {
    // Returns the typeLabel value, 0 if unknown
    const auto& typeLabel = Item.Attributes[typeLabel_Pos];
    if (typeLabel.size() == 4 && IsHexaDigit(typeLabel, 0, 4)) {
        return (int)strtoul(typeLabel.c_str(), nullptr, 16);
    }
    const auto& typeDefinition = Item.Attributes[typeDefinition_Pos];
    for (size_t i = 0; i < Type_Max; i++) {
        if (typeDefinition == typeDefinition_List[i]) {
            return (int)i + 1;
        }
    }
    return Ebu_TypeFromID(Item.Attributes[ID_Pos]);
}

static size_t Ebu_Utf8Length(const string& Value) {
    size_t Count = 0;
    for (const auto c : Value) {
        if ((c & 0xC0) != 0x80) {
            Count++;
        }
    }
    return Count;
}

static double Ebu_Time(const string& Value) {
    // hh:mm:ss.zzzzz or hh:mm:ss.zzzzzSfffff, -1 if malformed
    const char* Begin = Value.c_str();
    char* End;
    auto H = strtoul(Begin, &End, 10);
    if (End == Begin || *End != ':') {
        return -1;
    }
    Begin = End + 1;
    auto M = strtoul(Begin, &End, 10);
    if (End == Begin || *End != ':') {
        return -1;
    }
    Begin = End + 1;
    auto S = strtoul(Begin, &End, 10);
    if (End == Begin) {
        return -1;
    }
    double Fraction = 0;
    if (*End == '.') {
        Begin = End + 1;
        const auto S_Pos = strchr(Begin, 'S');
        if (S_Pos) {
            auto Numerator = strtoul(Begin, &End, 10);
            if (End != S_Pos) {
                return -1;
            }
            Begin = S_Pos + 1;
            auto Denominator = strtoul(Begin, &End, 10);
            if (End == Begin || *End || !Denominator) {
                return -1;
            }
            Fraction = ((double)Numerator) / Denominator;
        }
        else {
            Fraction = strtod(End, &End);
            if (*End) {
                return -1;
            }
        }
    }
    else if (*End) {
        return -1;
    }
    return H * 3600.0 + M * 60.0 + S + Fraction;
}

// Maximum of the sum of weights of intervals [Start, End) at the same time instant
static size_t Ebu_MaxConcurrent(const vector<pair<double, double> >& Intervals, const vector<size_t>& Weights) {
    vector<pair<double, ptrdiff_t> > Events;
    Events.reserve(Intervals.size() * 2);
    for (size_t i = 0; i < Intervals.size(); i++) {
        Events.emplace_back(Intervals[i].first, (ptrdiff_t)Weights[i]);
        Events.emplace_back(Intervals[i].second, -(ptrdiff_t)Weights[i]);
    }
    sort(Events.begin(), Events.end()); // At the same time instant, ends (negative) are before starts
    ptrdiff_t Current = 0;
    ptrdiff_t Max = 0;
    for (const auto& Event : Events) {
        Current += Event.second;
        if (Current > Max) {
            Max = Current;
        }
    }
    return (size_t)Max;
}

// Depth of each node in a directed graph (1 = no child), and nodes being part of a loop
static void Ebu_Depths(const vector<vector<size_t> >& Children, vector<size_t>& Depths, vector<bool>& InLoop) {
    const auto Size = Children.size();
    Depths.assign(Size, 0);
    InLoop.assign(Size, false);
    vector<int8u> State(Size, 0); // 0 = not visited, 1 = in progress, 2 = done
    vector<pair<size_t, size_t> > Stack;
    for (size_t Root = 0; Root < Size; Root++) {
        if (State[Root]) {
            continue;
        }
        Stack.emplace_back(Root, 0);
        State[Root] = 1;
        while (!Stack.empty()) {
            auto& Top = Stack.back();
            const auto Node = Top.first;
            if (Top.second < Children[Node].size()) {
                const auto Child = Children[Node][Top.second++];
                if (State[Child] == 1) {
                    InLoop[Node] = true;
                }
                else if (!State[Child]) {
                    State[Child] = 1;
                    Stack.emplace_back(Child, 0);
                }
                continue;
            }
            size_t Depth = 0;
            for (const auto Child : Children[Node]) {
                if (State[Child] == 2 && Depths[Child] > Depth) {
                    Depth = Depths[Child];
                }
            }
            Depths[Node] = Depth + 1;
            State[Node] = 2;
            Stack.pop_back();
        }
    }
}

static void Ebu_Check(file_adm_private* File_Adm_Private, const ebu_profile_limits& Limits, int8u Types, bool Is3393, source Source, size_t Container_TrackCount) {
    auto& Items = File_Adm_Private->Items;
    auto& Programmes = Items[item_audioProgramme].Items;
    auto& Contents = Items[item_audioContent].Items;
    auto& Objects = Items[item_audioObject].Items;
    auto& PackFormats = Items[item_audioPackFormat].Items;
    auto& ChannelFormats = Items[item_audioChannelFormat].Items;
    auto& StreamFormats = Items[item_audioStreamFormat].Items;
    auto& TrackFormats = Items[item_audioTrackFormat].Items;
    auto& TrackUIDs = Items[item_audioTrackUID].Items;
    const auto Is3392 = !Is3393;
    const auto IsComplete = !File_Adm_Private->IsPartial && !Items[item_audioFormatExtended].Items.empty();

    // Helpers
    // The path of the item is the "path" argument of the messages
    auto AddMessage = [&](error_Type Type, item Item_Type, size_t i, conformance::id Id, conformance::args Args) {
        Args.emplace(Args.begin(), "path", item_Infos[Item_Type].Name ? (CraftName(item_Infos[Item_Type].Name) + to_string(i)) : string("audioFormatExtended"));
        Items[Item_Type].Items[i].AddError(Type, Adm_Message(Id, std::move(Args)), Source);
    };
    auto AddError = [&](item Item_Type, size_t i, conformance::id Id, conformance::args Args) {
        AddMessage(Error, Item_Type, i, Id, std::move(Args));
    };
    auto ElementName = [&](item Item_Type, size_t Element) {
        return string(item_Infos[Item_Type].Element_Infos[Element].Name);
    };
    auto AttributeName = [&](item Item_Type, size_t Attribute) {
        return string(item_Infos[Item_Type].Attribute_Infos[Attribute].Name);
    };
    auto CheckElementCount = [&](item Item_Type, size_t i, size_t Element, size_t Min, size_t Max) {
        const auto Count = Items[Item_Type].Items[i].Elements[Element].size();
        const auto Name = ElementName(Item_Type, Element);
        if (Count < Min) {
            if (Count) {
                AddError(Item_Type, i, conformance::Adm_SubelementCount_LessThanMinimum, {{"name", Name}, {"actual", Count}, {"expected", Min}});
            }
            else {
                AddError(Item_Type, i, conformance::Adm_Element_Missing, {{"name", Name}});
            }
        }
        else if (Count > Max) {
            if (Max) {
                AddError(Item_Type, i, conformance::Adm_SubelementCount_MoreThanMaximum, {{"name", Name}, {"actual", Count}, {"expected", Max}});
            }
            else {
                AddError(Item_Type, i, conformance::Adm_Element_Present, {{"name", Name}});
            }
        }
    };
    auto CheckAttributePresence = [&](item Item_Type, size_t i, size_t Attribute, bool Expected) {
        if (Items[Item_Type].Items[i].Attributes_Present[Attribute] != Expected) {
            AddError(Item_Type, i, Expected ? conformance::Adm_Attribute_Missing : conformance::Adm_Attribute_Present, {{"name", AttributeName(Item_Type, Attribute)}});
        }
    };
    auto CheckNameLength = [&](item Item_Type, size_t i) {
        if (!Limits.nameLength) {
            return;
        }
        const auto& Name = Items[Item_Type].Items[i].Attributes[1]; // Name is always the second attribute
        const auto Length = Ebu_Utf8Length(Name);
        if (Length > Limits.nameLength) {
            AddError(Item_Type, i, conformance::Adm_AttributeLength_MoreThanMaximum, {{"name", AttributeName(Item_Type, 1)}, {"actual", Length}, {"expected", Limits.nameLength}});
        }
    };
    auto CheckCount = [&](item Item_Type, const vector<size_t>& Positions, int32u Max, bool WithoutCommonDefinitions) {
        if (Max && Positions.size() > Max) {
            Items[Item_Type].Items[Positions[Max]].AddError(Error, Adm_Message(WithoutCommonDefinitions ? conformance::Adm_ElementCount_MoreThanMaximumWithoutCommonDefinitions : conformance::Adm_ElementCount_MoreThanMaximum, {{"item_Type", Positions[Max]}, {"name", CraftName(item_Infos[Item_Type].Name)}, {"actual", Positions.size()}, {"expected", Max}}), Source);
        }
    };
    auto AllPositions = [&](item Item_Type) {
        vector<size_t> Positions(Items[Item_Type].Items.size());
        for (size_t i = 0; i < Positions.size(); i++) {
            Positions[i] = i;
        }
        return Positions;
    };
    auto NonCommonPositions = [&](item Item_Type) {
        vector<size_t> Positions;
        const auto& List = Items[Item_Type].Items;
        for (size_t i = 0; i < List.size(); i++) {
            if (!Ebu_IsCommonDefinition(List[i].Attributes[0])) {
                Positions.push_back(i);
            }
        }
        return Positions;
    };
    auto MakeMap = [&](item Item_Type) {
        map<string, size_t> Map;
        const auto& List = Items[Item_Type].Items;
        for (size_t i = 0; i < List.size(); i++) {
            Map.emplace(List[i].Attributes[0], i);
        }
        return Map;
    };
    const auto ContentMap = MakeMap(item_audioContent);
    const auto ObjectMap = MakeMap(item_audioObject);
    const auto PackFormatMap = MakeMap(item_audioPackFormat);
    const auto PackFormats_NonCommon = NonCommonPositions(item_audioPackFormat);
    const auto ChannelFormats_NonCommon = NonCommonPositions(item_audioChannelFormat);
    const auto StreamFormats_NonCommon = NonCommonPositions(item_audioStreamFormat);
    const auto TrackFormats_NonCommon = NonCommonPositions(item_audioTrackFormat);

    // Element counts
    CheckCount(item_audioProgramme, AllPositions(item_audioProgramme), Limits.audioProgrammeCount, false);
    CheckCount(item_audioContent, AllPositions(item_audioContent), Limits.audioContentCount, false);
    CheckCount(item_audioObject, AllPositions(item_audioObject), Limits.audioObjectCount, false);
    CheckCount(item_audioTrackUID, AllPositions(item_audioTrackUID), Limits.audioTrackUIDCount, false);
    CheckCount(item_audioPackFormat, PackFormats_NonCommon, Limits.audioPackFormatCount, true);
    CheckCount(item_audioChannelFormat, ChannelFormats_NonCommon, Limits.audioChannelFormatCount, true);
    if (Is3392) {
        CheckCount(item_audioStreamFormat, StreamFormats_NonCommon, Limits.audioChannelFormatCount, true);
        CheckCount(item_audioTrackFormat, TrackFormats_NonCommon, Limits.audioChannelFormatCount, true);
    }
    else {
        // audioTrackUID references audioChannelFormat directly when writing
        if (!StreamFormats.empty()) {
            AddError(item_audioStreamFormat, 0, conformance::Adm_Item_Present, {{"name", "audioStreamFormat"}});
        }
        if (!TrackFormats.empty()) {
            AddError(item_audioTrackFormat, 0, conformance::Adm_Item_Present, {{"name", "audioTrackFormat"}});
        }
    }

    // audioFormatExtended
    if (IsComplete) {
        static const item Mandatory[] = { item_audioProgramme, item_audioContent, item_audioObject, item_audioTrackUID };
        for (const auto Item_Type : Mandatory) {
            if (Items[Item_Type].Items.empty()) {
                AddError(item_audioFormatExtended, 0, conformance::Adm_Element_Missing, {{"name", CraftName(item_Infos[Item_Type].Name)}});
            }
        }
        const auto Version = File_Adm_Private->Version;
        if (Is3392 ? (Version != 1) : (Version != 2 && Version != 3)) {
            if (Is3392) {
                AddError(item_audioFormatExtended, 0, conformance::Adm_version_NotPermitted, Version_Args(File_Adm_Private, {{"expected", "ITU-R_BS.2076-1"}}));
            }
            else {
                AddError(item_audioFormatExtended, 0, conformance::Adm_version_NotPermitted, Version_Args(File_Adm_Private, {{"expected1", "ITU-R_BS.2076-2"}, {"expected2", "ITU-R_BS.2076-3"}}));
            }
        }
    }

    // Object graph
    vector<vector<size_t> > Object_Children(Objects.size());
    vector<size_t> Object_ReferencedCount(Objects.size());
    for (size_t i = 0; i < Contents.size(); i++) {
        for (const auto& IDRef : Contents[i].Elements[audioContent_audioObjectIDRef]) {
            const auto Found = ObjectMap.find(IDRef);
            if (Found != ObjectMap.end()) {
                Object_ReferencedCount[Found->second]++;
            }
        }
    }
    for (size_t i = 0; i < Objects.size(); i++) {
        for (const auto& IDRef : Objects[i].Elements[audioObject_audioObjectIDRef]) {
            const auto Found = ObjectMap.find(IDRef);
            if (Found != ObjectMap.end()) {
                Object_Children[i].push_back(Found->second);
                Object_ReferencedCount[Found->second]++;
            }
        }
    }
    vector<size_t> Object_Depths;
    vector<bool> Object_InLoop;
    Ebu_Depths(Object_Children, Object_Depths, Object_InLoop);

    // Object timing
    vector<pair<double, double> > Object_Intervals(Objects.size());
    for (size_t i = 0; i < Objects.size(); i++) {
        const auto& Object = Objects[i];
        double Start = 0;
        if (Object.Attributes_Present[audioObject_start]) {
            Start = Ebu_Time(Object.Attributes[audioObject_start]);
            if (Start < 0) {
                Start = 0;
            }
        }
        double End = numeric_limits<double>::infinity();
        if (Object.Attributes_Present[audioObject_duration]) {
            const auto Duration = Ebu_Time(Object.Attributes[audioObject_duration]);
            if (Duration >= 0) {
                End = Start + Duration;
            }
        }
        Object_Intervals[i] = { Start, End };
    }

    // Concurrent audioObjects and audioTrackUIDs
    if (Limits.concurrentAudioObjectCount || Limits.concurrentAudioTrackUIDCount) {
        // Only audioObjects referencing audio (audioPackFormat or audioTrackUID) are counted, parent audioObjects are for grouping
        vector<pair<double, double> > Intervals;
        vector<size_t> Ones, TrackCounts;
        size_t FirstObject = (size_t)-1;
        for (size_t i = 0; i < Objects.size(); i++) {
            const auto& Object = Objects[i];
            if (Object.Elements[audioObject_audioPackFormatIDRef].empty() && Object.Elements[audioObject_audioTrackUIDRef].empty()) {
                continue;
            }
            if (FirstObject == (size_t)-1) {
                FirstObject = i;
            }
            Intervals.push_back(Object_Intervals[i]);
            Ones.push_back(1);
            TrackCounts.push_back(Object.Elements[audioObject_audioTrackUIDRef].size());
        }
        if (FirstObject != (size_t)-1) {
            if (Limits.concurrentAudioObjectCount) {
                const auto Count = Ebu_MaxConcurrent(Intervals, Ones);
                if (Count > Limits.concurrentAudioObjectCount) {
                    AddError(item_audioObject, FirstObject, conformance::Adm_ConcurrentAudioObjectCount_MoreThanMaximum, {{"actual", Count}, {"expected", Limits.concurrentAudioObjectCount}});
                }
            }
            if (Limits.concurrentAudioTrackUIDCount) {
                const auto Count = Ebu_MaxConcurrent(Intervals, TrackCounts);
                if (Count > Limits.concurrentAudioTrackUIDCount) {
                    AddError(item_audioObject, FirstObject, conformance::Adm_ConcurrentAudioTrackUIDRefCount_MoreThanMaximum, {{"actual", Count}, {"expected", Limits.concurrentAudioTrackUIDCount}});
                }
            }
        }
    }

    // audioProgramme
    vector<size_t> Content_ReferencedCount(Contents.size());
    size_t Programmes_WithTime = 0;
    for (size_t i = 0; i < Programmes.size(); i++) {
        const auto& Programme = Programmes[i];
        CheckNameLength(item_audioProgramme, i);
        CheckElementCount(item_audioProgramme, i, audioProgramme_audioContentIDRef, 1, (size_t)-1);
        CheckElementCount(item_audioProgramme, i, audioProgramme_loudnessMetadata, 0, 1);
        CheckElementCount(item_audioProgramme, i, audioProgramme_audioProgrammeReferenceScreen, 0, 1);
        if (Is3392) {
            CheckAttributePresence(item_audioProgramme, i, audioProgramme_maxDuckingDepth, false);
        }
        else {
            CheckElementCount(item_audioProgramme, i, audioProgramme_audioProgrammeLabel, 0, 16);
            CheckElementCount(item_audioProgramme, i, audioProgramme_authoringInformation, 0, 1);
            CheckElementCount(item_audioProgramme, i, audioProgramme_alternativeValueSetIDRef, 0, 32);
            if (Programme.Attributes_Present[audioProgramme_start] || Programme.Attributes_Present[audioProgramme_end]) {
                Programmes_WithTime++;
            }
        }

        // Objects in this audioProgramme
        vector<bool> Visited(Objects.size());
        vector<size_t> ToVisit;
        for (const auto& IDRef : Programme.Elements[audioProgramme_audioContentIDRef]) {
            const auto Content = ContentMap.find(IDRef);
            if (Content == ContentMap.end()) {
                continue;
            }
            Content_ReferencedCount[Content->second]++;
            for (const auto& IDRef2 : Contents[Content->second].Elements[audioContent_audioObjectIDRef]) {
                const auto Object = ObjectMap.find(IDRef2);
                if (Object != ObjectMap.end()) {
                    ToVisit.push_back(Object->second);
                }
            }
        }
        while (!ToVisit.empty()) {
            const auto Object = ToVisit.back();
            ToVisit.pop_back();
            if (Visited[Object]) {
                continue;
            }
            Visited[Object] = true;
            ToVisit.insert(ToVisit.end(), Object_Children[Object].begin(), Object_Children[Object].end());
        }
        vector<pair<double, double> > Interactive_Intervals, Complementary_Intervals;
        for (size_t j = 0; j < Objects.size(); j++) {
            if (!Visited[j]) {
                continue;
            }
            if (Objects[j].Attributes[audioObject_interact] == "1") {
                Interactive_Intervals.push_back(Object_Intervals[j]);
            }
            if (!Objects[j].Elements[audioObject_audioComplementaryObjectIDRef].empty()) {
                Complementary_Intervals.push_back(Object_Intervals[j]);
            }
        }
        auto CheckProgrammeCount = [&](const vector<pair<double, double> >& Intervals, int32u Max, conformance::id Id, conformance::id Id_Concurrent) {
            if (!Max) {
                return;
            }
            const auto Count = Limits.PerProgrammeCountsAreConcurrent ? Ebu_MaxConcurrent(Intervals, vector<size_t>(Intervals.size(), 1)) : Intervals.size();
            if (Count > Max) {
                AddError(item_audioProgramme, i, Limits.PerProgrammeCountsAreConcurrent ? Id_Concurrent : Id, {{"actual", Count}, {"expected", Max}});
            }
        };
        CheckProgrammeCount(Interactive_Intervals, Limits.interactiveObjectsCount, conformance::Adm_InteractiveAudioObjectCount_MoreThanMaximum, conformance::Adm_ConcurrentInteractiveAudioObjectCount_MoreThanMaximum);
        CheckProgrammeCount(Complementary_Intervals, Limits.complementaryGroupsCount, conformance::Adm_ComplementaryAudioObjectCount_MoreThanMaximum, conformance::Adm_ConcurrentComplementaryAudioObjectCount_MoreThanMaximum);
    }
    if (Is3393 && Programmes_WithTime && Programmes.size() > 1) {
        for (size_t i = 0; i < Programmes.size(); i++) {
            CheckAttributePresence(item_audioProgramme, i, audioProgramme_start, true);
            CheckAttributePresence(item_audioProgramme, i, audioProgramme_end, true);
        }
    }

    // loudnessMetadata
    auto& LoudnessMetadatas = Items[item_loudnessMetadata].Items;
    for (size_t i = 0; i < LoudnessMetadatas.size(); i++) {
        const auto& LoudnessMetadata = LoudnessMetadatas[i];
        const auto& loudnessMethod = LoudnessMetadata.Attributes[loudnessMetadata_loudnessMethod];
        if (Is3392) {
            if (i >= File_Adm_Private->loudnessMetadata_Source.size() || File_Adm_Private->loudnessMetadata_Source[i] != 'P') {
                continue; // Requirements are for audioProgramme only
            }
            CheckAttributePresence(item_loudnessMetadata, i, loudnessMetadata_loudnessMethod, true);
            if (LoudnessMetadata.Attributes_Present[loudnessMetadata_loudnessMethod] && loudnessMethod != "ITU-R BS.1770-4") {
                AddError(item_loudnessMetadata, i, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "loudnessMethod"}, {"actual", loudnessMethod}, {"expected", "ITU-R BS.1770-4"}});
            }
            CheckAttributePresence(item_loudnessMetadata, i, loudnessMetadata_loudnessRecType, true);
            const auto& loudnessRecType = LoudnessMetadata.Attributes[loudnessMetadata_loudnessRecType];
            if (LoudnessMetadata.Attributes_Present[loudnessMetadata_loudnessRecType] && loudnessRecType != "EBU R128") {
                AddError(item_loudnessMetadata, i, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "loudnessRecType"}, {"actual", loudnessRecType}, {"expected", "EBU R128"}});
            }
            const auto& loudnessCorrectionType = LoudnessMetadata.Attributes[loudnessMetadata_loudnessCorrectionType];
            if (LoudnessMetadata.Attributes_Present[loudnessMetadata_loudnessCorrectionType] && loudnessCorrectionType != "file-based" && loudnessCorrectionType != "real-time") {
                AddError(item_loudnessMetadata, i, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "loudnessCorrectionType"}, {"actual", loudnessCorrectionType}, {"expected1", "file-based"}, {"expected2", "real-time"}});
            }
            CheckElementCount(item_loudnessMetadata, i, loudnessMetadata_integratedLoudness, 1, 1);
            CheckElementCount(item_loudnessMetadata, i, loudnessMetadata_maxTruePeak, 1, 1);
            CheckElementCount(item_loudnessMetadata, i, loudnessMetadata_dialogueLoudness, 0, 0);
        }
        else {
            CheckAttributePresence(item_loudnessMetadata, i, loudnessMetadata_loudnessMethod, true);
            if (LoudnessMetadata.Attributes_Present[loudnessMetadata_loudnessMethod] && loudnessMethod.rfind("ITU-R BS.1770-", 0)) {
                AddError(item_loudnessMetadata, i, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "loudnessMethod"}, {"actual", loudnessMethod}, {"expected", "ITU-R BS.1770-X"}});
            }
            CheckElementCount(item_loudnessMetadata, i, loudnessMetadata_integratedLoudness, 1, 1);
        }
    }

    // Labels, renderer, referenceLayout (Tech 3393)
    if (Is3393) {
        static const pair<item, size_t> Labels[] = {
            { item_audioProgrammeLabel, audioProgrammeLabel_language },
            { item_audioContentLabel, audioContentLabel_language },
            { item_audioObjectLabel, audioObjectLabel_language },
            { item_audioComplementaryObjectGroupLabel, audioComplementaryObjectGroupLabel_language },
        };
        for (const auto& Label : Labels) {
            for (size_t i = 0; i < Items[Label.first].Items.size(); i++) {
                CheckAttributePresence(Label.first, i, Label.second, true);
            }
        }
        auto& Renderers = Items[item_renderer].Items;
        for (size_t i = 0; i < Renderers.size(); i++) {
            CheckAttributePresence(item_renderer, i, renderer_uri, true);
            const auto& uri = Renderers[i].Attributes[renderer_uri];
            if (Renderers[i].Attributes_Present[renderer_uri] && uri != "urn:itu:bs:2127:0:itu_adm_renderer") {
                AddError(item_renderer, i, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "uri"}, {"actual", uri}, {"expected", "urn:itu:bs:2127:0:itu_adm_renderer"}});
            }
        }
        for (size_t i = 0; i < Items[item_authoringInformation].Items.size(); i++) {
            CheckElementCount(item_authoringInformation, i, authoringInformation_referenceLayout, 0, 8);
            CheckElementCount(item_authoringInformation, i, authoringInformation_renderer, 0, 1);
        }
        for (size_t i = 0; i < Items[item_referenceLayout].Items.size(); i++) {
            CheckElementCount(item_referenceLayout, i, referenceLayout_audioPackFormatIDRef, 1, 1);
        }
    }

    // audioContent
    for (size_t i = 0; i < Contents.size(); i++) {
        CheckNameLength(item_audioContent, i);
        CheckElementCount(item_audioContent, i, audioContent_audioObjectIDRef, 1, (size_t)-1);
        CheckElementCount(item_audioContent, i, audioContent_loudnessMetadata, 0, 1);
        CheckElementCount(item_audioContent, i, audioContent_dialogue, Is3393 ? 1 : 0, 1);
        if (Is3393) {
            CheckElementCount(item_audioContent, i, audioContent_audioContentLabel, 0, 16);
            CheckElementCount(item_audioContent, i, audioContent_alternativeValueSetIDRef, 0, 4);
        }
        if (IsComplete && !Content_ReferencedCount[i]) {
            AddError(item_audioContent, i, conformance::Adm_audioContent_NotReferenced, {});
        }
    }

    // audioPackFormat graph
    vector<vector<size_t> > PackFormat_Children(PackFormats.size());
    vector<bool> PackFormat_TrackCountUnknown(PackFormats.size());
    for (size_t i = 0; i < PackFormats.size(); i++) {
        for (const auto& IDRef : PackFormats[i].Elements[audioPackFormat_audioPackFormatIDRef]) {
            const auto Found = PackFormatMap.find(IDRef);
            if (Found != PackFormatMap.end()) {
                if (!Ebu_IsCommonDefinition(IDRef)) {
                    PackFormat_Children[i].push_back(Found->second);
                }
            }
            PackFormat_TrackCountUnknown[i] = true; // Track count with nested audioPackFormats is not computed
        }
    }
    vector<size_t> PackFormat_Depths;
    vector<bool> PackFormat_InLoop;
    Ebu_Depths(PackFormat_Children, PackFormat_Depths, PackFormat_InLoop);

    // audioObject
    map<size_t, size_t> ComplementaryMemberships; // Count of complementary groups per audioObject
    for (size_t i = 0; i < Objects.size(); i++) {
        const auto& Refs = Objects[i].Elements[audioObject_audioComplementaryObjectIDRef];
        if (Refs.empty()) {
            continue;
        }
        ComplementaryMemberships[i]++; // Leader of the group
        for (const auto& IDRef : Refs) {
            const auto Found = ObjectMap.find(IDRef);
            if (Found != ObjectMap.end()) {
                ComplementaryMemberships[Found->second]++;
            }
        }
    }
    for (size_t i = 0; i < Objects.size(); i++) {
        const auto& Object = Objects[i];
        CheckNameLength(item_audioObject, i);
        CheckElementCount(item_audioObject, i, audioObject_audioPackFormatIDRef, 0, 1);
        CheckElementCount(item_audioObject, i, audioObject_audioObjectInteraction, 0, 1);
        const auto HasPackFormat = !Object.Elements[audioObject_audioPackFormatIDRef].empty();
        const auto HasObjects = !Object.Elements[audioObject_audioObjectIDRef].empty();
        const auto HasTrackUIDs = !Object.Elements[audioObject_audioTrackUIDRef].empty();
        if (HasPackFormat && HasObjects) {
            AddError(item_audioObject, i, conformance::Adm_audioObject_NotPermittedBothReferences, {});
        }
        else if (!HasPackFormat && !HasObjects) {
            AddError(item_audioObject, i, conformance::Adm_audioObject_MissingReference, {});
        }
        if (HasObjects) {
            if (HasTrackUIDs) {
                AddError(item_audioObject, i, conformance::Adm_audioTrackUIDRef_PresentWithAudioObjectIDRef, {});
            }
            if (Is3392) {
                CheckAttributePresence(item_audioObject, i, audioObject_start, false);
                CheckAttributePresence(item_audioObject, i, audioObject_duration, false);
            }
        }
        if (HasPackFormat && !HasObjects) {
            if (Is3392) {
                CheckAttributePresence(item_audioObject, i, audioObject_start, true);
                CheckAttributePresence(item_audioObject, i, audioObject_duration, true);
            }
            const auto& IDRef = Object.Elements[audioObject_audioPackFormatIDRef][0];
            const auto Found = PackFormatMap.find(IDRef);
            if (Found != PackFormatMap.end() && !PackFormat_TrackCountUnknown[Found->second]) {
                const auto TrackCount = PackFormats[Found->second].Elements[audioPackFormat_audioChannelFormatIDRef].size();
                const auto TrackUIDCount = Object.Elements[audioObject_audioTrackUIDRef].size();
                if (TrackUIDCount != TrackCount) {
                    AddError(item_audioObject, i, conformance::Adm_audioTrackUIDRefCount_MismatchPackFormat, {{"actual", TrackUIDCount}, {"expected", TrackCount}, {"audioPackFormatIDRef", IDRef}});
                }
            }
        }
        if (Is3392) {
            CheckAttributePresence(item_audioObject, i, audioObject_disableDucking, false);
        }
        else {
            if (Object.Attributes_Present[audioObject_start] != Object.Attributes_Present[audioObject_duration]) {
                AddError(item_audioObject, i, conformance::Adm_audioObjectStartDuration_MissingOne, {});
            }
            CheckAttributePresence(item_audioObject, i, audioObject_importance, true);
            CheckAttributePresence(item_audioObject, i, audioObject_interact, true);
            CheckElementCount(item_audioObject, i, audioObject_audioObjectLabel, 0, 16);
            CheckElementCount(item_audioObject, i, audioObject_audioComplementaryObjectGroupLabel, 0, 16);
            CheckElementCount(item_audioObject, i, audioObject_gain, 0, 1);
            CheckElementCount(item_audioObject, i, audioObject_headLocked, 0, 1);
            CheckElementCount(item_audioObject, i, audioObject_positionOffset, 0, 1);
            CheckElementCount(item_audioObject, i, audioObject_mute, 0, 1);
            CheckElementCount(item_audioObject, i, audioObject_alternativeValueSet, 0, 16);
            if (!Object.Elements[audioObject_mute].empty() && Object.Attributes[audioObject_interact] != "1") {
                AddError(item_audioObject, i, conformance::Adm_mute_PresentWithoutInteract, {});
            }
        }
        if (IsComplete && !Object_ReferencedCount[i]) {
            AddError(item_audioObject, i, conformance::Adm_audioObject_NotReferenced, {});
        }
        if (Object_InLoop[i]) {
            AddError(item_audioObject, i, conformance::Adm_audioObjectIDRef_NotPermittedLoop, {});
        }
        else if (Limits.audioObjectNestingLevel && Object_Depths[i] > Limits.audioObjectNestingLevel) {
            AddError(item_audioObject, i, conformance::Adm_audioObjectNestingLevel_MoreThanMaximum, {{"actual", Object_Depths[i]}, {"expected", Limits.audioObjectNestingLevel}});
        }
        const auto Membership = ComplementaryMemberships.find(i);
        if (Membership != ComplementaryMemberships.end() && Membership->second > 1) {
            AddError(item_audioObject, i, conformance::Adm_audioObject_NotPermittedComplementaryGroupCount, {{"count", Membership->second}});
        }
    }

    // audioTrackUID
    for (size_t i = 0; i < TrackUIDs.size(); i++) {
        if (Is3392) {
            CheckElementCount(item_audioTrackUID, i, audioTrackUID_audioTrackFormatIDRef, 1, 1);
        }
        else {
            CheckElementCount(item_audioTrackUID, i, audioTrackUID_audioTrackFormatIDRef, 0, 0);
            CheckElementCount(item_audioTrackUID, i, audioTrackUID_audioChannelFormatIDRef, 1, 1);
        }
        CheckElementCount(item_audioTrackUID, i, audioTrackUID_audioPackFormatIDRef, 1, 1);
    }

    // typeLabel and typeDefinition
    auto CheckType = [&](item Item_Type, size_t i, size_t typeLabel_Pos, size_t typeDefinition_Pos, int Type) {
        const auto& Item = Items[Item_Type].Items[i];
        CheckAttributePresence(Item_Type, i, typeLabel_Pos, true);
        if (Is3392) {
            CheckAttributePresence(Item_Type, i, typeDefinition_Pos, false);
        }
        else {
            const auto& typeLabel = Item.Attributes[typeLabel_Pos];
            if (Item.Attributes_Present[typeLabel_Pos] && (Type < 1 || Type > Type_Max || typeLabel.size() != 4 || !IsHexaDigit(typeLabel, 0, 4))) {
                AddError(Item_Type, i, conformance::Adm_TypeAttribute_NotPermittedCustom, {{"name", "typeLabel"}, {"actual", typeLabel}});
            }
            const auto& typeDefinition = Item.Attributes[typeDefinition_Pos];
            if (Item.Attributes_Present[typeDefinition_Pos] && find(begin(typeDefinition_List), end(typeDefinition_List), typeDefinition) == end(typeDefinition_List)) {
                AddError(Item_Type, i, conformance::Adm_TypeAttribute_NotPermittedCustom, {{"name", "typeDefinition"}, {"actual", typeDefinition}});
            }
        }
        if (Types && Type > 0 && Type < 8 && !(Types & (1 << Type))) {
            AddError(Item_Type, i, conformance::Adm_typeLabel_NotPermittedInProfileTypes, {{"actual", Item.Attributes[typeLabel_Pos]}});
        }
    };

    // audioPackFormat
    for (const auto i : PackFormats_NonCommon) {
        const auto& PackFormat = PackFormats[i];
        const auto Type = Ebu_Type(PackFormat, audioPackFormat_typeLabel, audioPackFormat_typeDefinition, audioPackFormat_audioPackFormatID);
        CheckNameLength(item_audioPackFormat, i);
        CheckType(item_audioPackFormat, i, audioPackFormat_typeLabel, audioPackFormat_typeDefinition, Type);
        static const size_t SameType[] = { audioPackFormat_audioChannelFormatIDRef, audioPackFormat_audioPackFormatIDRef };
        for (const auto Element : SameType) {
            for (const auto& IDRef : PackFormat.Elements[Element]) {
                const auto RefType = Ebu_TypeFromID(IDRef);
                if (Type && RefType && RefType != Type) {
                    AddError(item_audioPackFormat, i, conformance::Adm_IDRef_MismatchTypeLabel, {{"name", ElementName(item_audioPackFormat, Element)}, {"actual", IDRef}});
                }
            }
        }
        CheckElementCount(item_audioPackFormat, i, audioPackFormat_absoluteDistance, 0, 1);
        if (Is3393) {
            CheckElementCount(item_audioPackFormat, i, audioPackFormat_audioPackFormatIDRef, 0, 32);
        }
        if (Type == 2) { // Matrix
            if (Is3392) {
                CheckElementCount(item_audioPackFormat, i, audioPackFormat_encodePackFormatIDRef, 0, 0);
                CheckElementCount(item_audioPackFormat, i, audioPackFormat_decodePackFormatIDRef, 0, 0);
                static const size_t DirectSpeakersOnly[] = { audioPackFormat_inputPackFormatIDRef, audioPackFormat_outputPackFormatIDRef };
                for (const auto Element : DirectSpeakersOnly) {
                    for (const auto& IDRef : PackFormat.Elements[Element]) {
                        if (Ebu_TypeFromID(IDRef) != 1) {
                            AddError(item_audioPackFormat, i, conformance::Adm_IDRef_NotPermittedTypeLabel, {{"name", ElementName(item_audioPackFormat, Element)}, {"actual", IDRef}});
                        }
                    }
                }
            }
            else {
                CheckElementCount(item_audioPackFormat, i, audioPackFormat_encodePackFormatIDRef, 0, 1);
                CheckElementCount(item_audioPackFormat, i, audioPackFormat_decodePackFormatIDRef, 0, 1);
            }
            CheckElementCount(item_audioPackFormat, i, audioPackFormat_inputPackFormatIDRef, 0, 1);
            CheckElementCount(item_audioPackFormat, i, audioPackFormat_outputPackFormatIDRef, 0, 1);
        }
        if (Type == 4) { // HOA, Tech 3393 wants these parameters in audioBlockFormat only
            const size_t Max = Is3393 ? 0 : 1;
            CheckElementCount(item_audioPackFormat, i, audioPackFormat_normalization, 0, Max);
            CheckElementCount(item_audioPackFormat, i, audioPackFormat_nfcRefDist, 0, Max);
            CheckElementCount(item_audioPackFormat, i, audioPackFormat_screenRef, 0, Max);
        }
        if (PackFormat_InLoop[i]) {
            AddError(item_audioPackFormat, i, conformance::Adm_audioPackFormatIDRef_NotPermittedLoop, {});
        }
        else if (Limits.audioPackFormatNestingLevel && PackFormat_Depths[i] > Limits.audioPackFormatNestingLevel) {
            AddError(item_audioPackFormat, i, conformance::Adm_audioPackFormatNestingLevel_MoreThanMaximum, {{"actual", PackFormat_Depths[i]}, {"expected", Limits.audioPackFormatNestingLevel}});
        }
    }

    // audioChannelFormat
    map<string, size_t> ChannelFormat_ReferencedCount;
    for (const auto& PackFormat : PackFormats) {
        for (const auto& IDRef : PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef]) {
            ChannelFormat_ReferencedCount[IDRef]++;
        }
    }
    for (const auto i : ChannelFormats_NonCommon) {
        const auto& ChannelFormat = ChannelFormats[i];
        const auto Type = Ebu_Type(ChannelFormat, audioChannelFormat_typeLabel, audioChannelFormat_typeDefinition, audioChannelFormat_audioChannelFormatID);
        CheckNameLength(item_audioChannelFormat, i);
        CheckType(item_audioChannelFormat, i, audioChannelFormat_typeLabel, audioChannelFormat_typeDefinition, Type);
        auto BlockFormat_Count = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].size();
        if (i < File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount.size()) {
            BlockFormat_Count += File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount[i];
        }
        const auto IsStatic = Type == 1 || Type == 4 || Type == 5 || (Is3392 && Type == 2);
        const auto BlockFormat_Name = ElementName(item_audioChannelFormat, audioChannelFormat_audioBlockFormat);
        if (!BlockFormat_Count) {
            AddError(item_audioChannelFormat, i, conformance::Adm_Element_Missing, {{"name", BlockFormat_Name}});
        }
        else if (IsStatic && BlockFormat_Count > 1) {
            AddError(item_audioChannelFormat, i, conformance::Adm_SubelementCount_MoreThan1, {{"name", BlockFormat_Name}, {"actual", BlockFormat_Count}});
        }
        if (Is3393) {
            CheckElementCount(item_audioChannelFormat, i, audioChannelFormat_frequency, 0, 2);
        }
        if (Is3392 && Type == 3) { // Objects
            const auto Found = ChannelFormat_ReferencedCount.find(ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID]);
            if (Found != ChannelFormat_ReferencedCount.end() && Found->second > 1) {
                ChannelFormats[i].AddError(Error, Adm_Message(conformance::Adm_audioChannelFormat_NotPermittedReferenceCount, {{"i", i}, {"count", Found->second}}), Source);
            }
        }
    }

    // HOA order/degree pairs are unique within an audioPackFormat (Tech 3392)
    if (Is3392) {
        auto& BlockFormats = Items[item_audioBlockFormat].Items;
        map<string, size_t> ChannelFormat_FirstBlockFormat;
        size_t BlockFormat_Pos = 0;
        for (const auto& ChannelFormat : ChannelFormats) {
            const auto Count = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].size(); // Kept audioBlockFormat elements only
            if (Count && BlockFormat_Pos < BlockFormats.size()) {
                ChannelFormat_FirstBlockFormat.emplace(ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID], BlockFormat_Pos);
            }
            BlockFormat_Pos += Count;
        }
        for (const auto i : PackFormats_NonCommon) {
            const auto& PackFormat = PackFormats[i];
            if (Ebu_Type(PackFormat, audioPackFormat_typeLabel, audioPackFormat_typeDefinition, audioPackFormat_audioPackFormatID) != 4) {
                continue;
            }
            set<pair<string, string> > OrderDegrees;
            for (const auto& IDRef : PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef]) {
                const auto Found = ChannelFormat_FirstBlockFormat.find(IDRef);
                if (Found == ChannelFormat_FirstBlockFormat.end()) {
                    continue;
                }
                const auto& BlockFormat = BlockFormats[Found->second];
                const auto& Orders = BlockFormat.Elements[audioBlockFormat_order];
                const auto& Degrees = BlockFormat.Elements[audioBlockFormat_degree];
                if (Orders.size() != 1 || Degrees.size() != 1) {
                    continue;
                }
                if (!OrderDegrees.emplace(Orders[0], Degrees[0]).second) {
                    AddError(item_audioPackFormat, i, conformance::Adm_audioChannelFormatIDRef_DuplicateOrderDegree, {{"actual", IDRef}, {"order", Orders[0]}, {"degree", Degrees[0]}});
                }
            }
        }
    }

    // audioStreamFormat and audioTrackFormat (Tech 3392 only, Tech 3393 does not permit them when writing)
    if (Is3392) {
        for (const auto i : StreamFormats_NonCommon) {
            const auto& StreamFormat = StreamFormats[i];
            CheckNameLength(item_audioStreamFormat, i);
            CheckAttributePresence(item_audioStreamFormat, i, audioStreamFormat_formatLabel, true);
            const auto& formatLabel = StreamFormat.Attributes[audioStreamFormat_formatLabel];
            if (StreamFormat.Attributes_Present[audioStreamFormat_formatLabel] && formatLabel != "0001") {
                AddError(item_audioStreamFormat, i, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "formatLabel"}, {"actual", formatLabel}, {"expected", "0001"}});
            }
            CheckAttributePresence(item_audioStreamFormat, i, audioStreamFormat_formatDefinition, false);
            CheckElementCount(item_audioStreamFormat, i, audioStreamFormat_audioChannelFormatIDRef, 1, 1);
            CheckElementCount(item_audioStreamFormat, i, audioStreamFormat_audioPackFormatIDRef, 0, 0);
            CheckElementCount(item_audioStreamFormat, i, audioStreamFormat_audioTrackFormatIDRef, 0, 0);
        }
        for (const auto i : TrackFormats_NonCommon) {
            const auto& TrackFormat = TrackFormats[i];
            CheckNameLength(item_audioTrackFormat, i);
            const auto& ID = TrackFormat.Attributes[audioTrackFormat_audioTrackFormatID];
            if (ID.size() == 14 && ID.compare(12, 2, "01")) {
                TrackFormats[i].AddError(Error, item_audioTrackFormat, i, Adm_Message(conformance::Adm_IDzz_NotPermitted, {{"name", "audioTrackFormat"}, {"actual", ID.substr(12)}}), Source);
            }
            CheckAttributePresence(item_audioTrackFormat, i, audioTrackFormat_formatLabel, true);
            const auto& formatLabel = TrackFormat.Attributes[audioTrackFormat_formatLabel];
            if (TrackFormat.Attributes_Present[audioTrackFormat_formatLabel] && formatLabel != "0001") {
                AddError(item_audioTrackFormat, i, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "formatLabel"}, {"actual", formatLabel}, {"expected", "0001"}});
            }
            CheckAttributePresence(item_audioTrackFormat, i, audioTrackFormat_formatDefinition, false);
            CheckElementCount(item_audioTrackFormat, i, audioTrackFormat_audioStreamFormatIDRef, 1, 1);
        }
    }

    // profileList and tagList (Tech 3393)
    if (Is3393 && IsComplete) {
        auto& ProfileLists = Items[item_profileList_audioFormatExtended].Items;
        auto& Profiles = Items[item_profile_audioFormatExtended].Items;
        bool Found = false;
        size_t Profile_Pos = 0;
        for (size_t i = 0; i < ProfileLists.size(); i++) {
            const auto& ProfileValues = ProfileLists[i].Elements[profileList_profile];
            for (size_t j = 0; j < ProfileValues.size() && Profile_Pos < Profiles.size(); j++, Profile_Pos++) {
                const auto& Profile = Profiles[Profile_Pos];
                if (Profile.Attributes[profile_profileName] != "EBU Production Profile") {
                    continue;
                }
                Found = true;
                if (Profile.Attributes[profile_profileVersion] != "1.0") {
                    AddError(item_profile_audioFormatExtended, Profile_Pos, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "profileVersion"}, {"actual", Profile.Attributes[profile_profileVersion]}, {"expected", "1.0"}});
                }
                if (Profile.Attributes[profile_profileLevel] != "1") {
                    AddError(item_profile_audioFormatExtended, Profile_Pos, conformance::Adm_AttributeValue_NotPermittedExpected, {{"name", "profileLevel"}, {"actual", Profile.Attributes[profile_profileLevel]}, {"expected", "1"}});
                }
                if (ProfileValues[j] != "EBU Tech 3393") {
                    AddError(item_profile_audioFormatExtended, Profile_Pos, conformance::Adm_profile_NotPermittedExpected, {{"actual", ProfileValues[j]}, {"expected", "EBU Tech 3393"}});
                }
            }
        }
        if (!Found) {
            AddError(item_audioFormatExtended, 0, conformance::Adm_profileList_MissingProfile, {{"profile", "EBU Production Profile"}});
        }

        auto& TagLists = Items[item_tagList].Items;
        auto& TagGroups = Items[item_tagGroup].Items;
        auto& Tags = Items[item_tag].Items;
        if (TagLists.empty()) {
            AddError(item_audioFormatExtended, 0, conformance::Adm_Element_Missing, {{"name", "tagList"}});
        }
        else if (TagLists.size() > 1) {
            AddError(item_audioFormatExtended, 0, conformance::Adm_SubelementCount_MoreThan1, {{"name", "tagList"}, {"actual", TagLists.size()}});
        }
        size_t Tag_Pos = 0;
        size_t TagGroups_Layer = 0;
        size_t TagGroups_Other = 0;
        for (size_t i = 0; i < TagGroups.size(); i++) {
            const auto& TagGroup = TagGroups[i];
            CheckElementCount(item_tagGroup, i, tagGroup_tag, 1, 1);
            CheckElementCount(item_tagGroup, i, tagGroup_audioProgrammeIDRef, 0, 1);
            if (TagGroup.Elements[tagGroup_audioProgrammeIDRef].empty() && TagGroup.Elements[tagGroup_audioContentIDRef].empty() && TagGroup.Elements[tagGroup_audioObjectIDRef].empty()) {
                AddError(item_tagGroup, i, conformance::Adm_tagGroup_MissingReference, {});
            }
            bool IsLayer = false;
            const auto& TagValues = TagGroup.Elements[tagGroup_tag];
            for (size_t j = 0; j < TagValues.size() && Tag_Pos < Tags.size(); j++, Tag_Pos++) {
                auto Class = Tags[Tag_Pos].Attributes[tag_class];
                transform(Class.begin(), Class.end(), Class.begin(), [](unsigned char c) { return (char)tolower(c); });
                if (Class == "urn:profile:production:layer") {
                    IsLayer = true;
                    const auto& Value = TagValues[j];
                    if (Value.empty() || Value.find_first_not_of("0123456789") != string::npos) {
                        AddError(item_tagGroup, i, conformance::Adm_tag_NotPermittedLayerNumber, {{"actual", Value}});
                    }
                }
            }
            (IsLayer ? TagGroups_Layer : TagGroups_Other)++;
        }
        if (!TagLists.empty() && !TagGroups_Layer) {
            AddError(item_tagList, 0, conformance::Adm_tagGroup_MissingLayer, {});
        }
        if (TagGroups_Layer > 8) {
            AddError(item_tagList, 0, conformance::Adm_LayerTagGroupCount_MoreThan8, {{"actual", TagGroups_Layer}});
        }
        if (TagGroups_Other > 8) {
            AddError(item_tagList, 0, conformance::Adm_OtherTagGroupCount_MoreThan8, {{"actual", TagGroups_Other}});
        }
    }

    //***********************************************************************
    // Recommendations, as warnings
    //***********************************************************************
    auto AddWarning = [&](item Item_Type, size_t i, conformance::id Id, conformance::args Args) {
        AddMessage(Warning, Item_Type, i, Id, std::move(Args));
    };

    // Tracks in the audio file
    if (Limits.trackCount && !Items[item_audioFormatExtended].Items.empty()) {
        auto TrackCount = Container_TrackCount;
        if (!TrackCount && File_Adm_Private->chna_Streams.empty()) {
            TrackCount = File_Adm_Private->Tracks_IndexCount; // Up to the last track with an audioTrackUID
        }
        if (TrackCount > Limits.trackCount) {
            AddWarning(item_audioFormatExtended, 0, conformance::Adm_TrackCount_NotRecommendedMoreThanMaximum, {{"actual", TrackCount}, {"expected", Limits.trackCount}});
        }
    }
    const auto ChannelFormatMap = MakeMap(item_audioChannelFormat);
    const auto& ChannelFormat_Infos = File_Adm_Private->Ebu_ChannelFormat_Infos;

    // audioObject and audioChannelFormat elements used by an audioProgramme
    auto ProgrammeObjects = [&](size_t i) {
        vector<bool> Visited(Objects.size());
        vector<size_t> ToVisit;
        for (const auto& IDRef : Programmes[i].Elements[audioProgramme_audioContentIDRef]) {
            const auto Content = ContentMap.find(IDRef);
            if (Content == ContentMap.end()) {
                continue;
            }
            for (const auto& IDRef2 : Contents[Content->second].Elements[audioContent_audioObjectIDRef]) {
                const auto Object = ObjectMap.find(IDRef2);
                if (Object != ObjectMap.end()) {
                    ToVisit.push_back(Object->second);
                }
            }
        }
        while (!ToVisit.empty()) {
            const auto Object = ToVisit.back();
            ToVisit.pop_back();
            if (Visited[Object]) {
                continue;
            }
            Visited[Object] = true;
            ToVisit.insert(ToVisit.end(), Object_Children[Object].begin(), Object_Children[Object].end());
        }
        return Visited;
    };
    auto ObjectsChannelFormats = [&](const vector<bool>& Visited, set<int>& PackTypes) {
        vector<bool> Channels(ChannelFormats.size());
        vector<bool> Packs_Visited(PackFormats.size());
        vector<string> ToVisit;
        for (size_t j = 0; j < Objects.size(); j++) {
            if (Visited[j]) {
                for (const auto& IDRef : Objects[j].Elements[audioObject_audioPackFormatIDRef]) {
                    ToVisit.push_back(IDRef);
                }
            }
        }
        while (!ToVisit.empty()) {
            const auto IDRef = ToVisit.back();
            ToVisit.pop_back();
            const auto Type = Ebu_TypeFromID(IDRef);
            if (Type) {
                PackTypes.insert(Type);
            }
            const auto Pack = PackFormatMap.find(IDRef);
            if (Pack == PackFormatMap.end() || Packs_Visited[Pack->second]) {
                continue;
            }
            Packs_Visited[Pack->second] = true;
            const auto& PackFormat = PackFormats[Pack->second];
            for (const auto& IDRef2 : PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef]) {
                const auto Channel = ChannelFormatMap.find(IDRef2);
                if (Channel != ChannelFormatMap.end()) {
                    Channels[Channel->second] = true;
                }
            }
            const auto& IDRefs = PackFormat.Elements[audioPackFormat_audioPackFormatIDRef];
            ToVisit.insert(ToVisit.end(), IDRefs.begin(), IDRefs.end());
        }
        return Channels;
    };

    // Sub-elements of each audioProgramme and audioObject, in order of appearance
    vector<size_t> Programme_loudnessMetadatas; // Positions in loudnessMetadata items
    for (size_t j = 0; j < File_Adm_Private->loudnessMetadata_Source.size() && j < LoudnessMetadatas.size(); j++) {
        if (File_Adm_Private->loudnessMetadata_Source[j] == 'P') {
            Programme_loudnessMetadatas.push_back(j);
        }
    }
    auto& AuthoringInformations = Items[item_authoringInformation].Items;
    auto& PositionOffsets = Items[item_positionOffset].Items;
    auto& ObjectInteractions = Items[item_audioObjectInteraction].Items;
    auto& PositionInteractionRanges = Items[item_positionInteractionRange].Items;
    auto CoordinateBit = [](const string& Coordinate) -> int8u {
        if (Coordinate == "azimuth" || Coordinate == "elevation" || Coordinate == "distance") {
            return 1;
        }
        if (Coordinate == "X" || Coordinate == "Y" || Coordinate == "Z") {
            return 2;
        }
        return 0;
    };
    vector<int8u> Object_Coordinates(Objects.size());
    {
        size_t PositionOffset_Pos = 0;
        size_t ObjectInteraction_Pos = 0;
        size_t PositionInteractionRange_Pos = 0;
        for (size_t j = 0; j < Objects.size(); j++) {
            for (size_t k = 0; k < Objects[j].Elements[audioObject_positionOffset].size() && PositionOffset_Pos < PositionOffsets.size(); k++, PositionOffset_Pos++) {
                Object_Coordinates[j] |= CoordinateBit(PositionOffsets[PositionOffset_Pos].Attributes[positionOffset_coordinate]);
            }
            for (size_t k = 0; k < Objects[j].Elements[audioObject_audioObjectInteraction].size() && ObjectInteraction_Pos < ObjectInteractions.size(); k++, ObjectInteraction_Pos++) {
                const auto Count = ObjectInteractions[ObjectInteraction_Pos].Elements[audioObjectInteraction_positionInteractionRange].size();
                for (size_t l = 0; l < Count && PositionInteractionRange_Pos < PositionInteractionRanges.size(); l++, PositionInteractionRange_Pos++) {
                    Object_Coordinates[j] |= CoordinateBit(PositionInteractionRanges[PositionInteractionRange_Pos].Attributes[positionInteractionRange_coordinate]);
                }
            }
        }
    }

    // audioProgramme
    vector<double> Programme_Durations(Programmes.size(), -1);
    size_t Programme_loudnessMetadata_Pos = 0;
    size_t AuthoringInformation_Pos = 0;
    for (size_t i = 0; i < Programmes.size(); i++) {
        const auto& Programme = Programmes[i];
        if (Programme.Attributes_Present[audioProgramme_start] && Programme.Attributes_Present[audioProgramme_end]) {
            const auto Start = Ebu_Time(Programme.Attributes[audioProgramme_start]);
            const auto End = Ebu_Time(Programme.Attributes[audioProgramme_end]);
            if (Start >= 0 && End >= Start) {
                Programme_Durations[i] = End - Start;
            }
        }
        const auto Duration = Programme_Durations[i];
        vector<size_t> loudnessMetadatas;
        for (size_t k = 0; k < Programme.Elements[audioProgramme_loudnessMetadata].size() && Programme_loudnessMetadata_Pos < Programme_loudnessMetadatas.size(); k++) {
            loudnessMetadatas.push_back(Programme_loudnessMetadatas[Programme_loudnessMetadata_Pos++]);
        }
        bool HasRenderer = false;
        for (size_t k = 0; k < Programme.Elements[audioProgramme_authoringInformation].size() && AuthoringInformation_Pos < AuthoringInformations.size(); k++, AuthoringInformation_Pos++) {
            if (!AuthoringInformations[AuthoringInformation_Pos].Elements[authoringInformation_renderer].empty()) {
                HasRenderer = true;
            }
        }

        const auto Visited = ProgrammeObjects(i);
        set<int> PackTypes;
        const auto Channels = ObjectsChannelFormats(Visited, PackTypes);
        int8u Coordinates = 0;
        bool UsesScreen = false;
        for (size_t j = 0; j < Channels.size(); j++) {
            if (Channels[j] && j < ChannelFormat_Infos.size()) {
                Coordinates |= ChannelFormat_Infos[j].Coordinates;
                UsesScreen |= ChannelFormat_Infos[j].UsesScreen;
            }
        }
        for (size_t j = 0; j < Objects.size(); j++) {
            if (Visited[j]) {
                Coordinates |= Object_Coordinates[j];
            }
        }

        if (Is3392) {
            if (!loudnessMetadatas.empty() && (PackTypes.size() > 1 || (PackTypes.size() == 1 && *PackTypes.begin() != 1))) {
                AddWarning(item_audioProgramme, i, conformance::Adm_loudnessMetadata_NotRecommendedContent, {});
            }
            if (Duration >= 0 && Duration < 120) {
                for (const auto k : loudnessMetadatas) {
                    if (!LoudnessMetadatas[k].Elements[loudnessMetadata_loudnessRange].empty()) {
                        AddWarning(item_audioProgramme, i, conformance::Adm_loudnessRange_NotRecommendedShortProgramme, {});
                    }
                    if (LoudnessMetadatas[k].Elements[loudnessMetadata_maxShortTerm].empty()) {
                        AddWarning(item_audioProgramme, i, conformance::Adm_maxShortTerm_MissingShortProgramme, {});
                    }
                }
            }
            if (UsesScreen && Programme.Elements[audioProgramme_audioProgrammeReferenceScreen].empty()) {
                AddWarning(item_audioProgramme, i, conformance::Adm_audioProgrammeReferenceScreen_Missing, {});
            }
        }
        else {
            if (Coordinates == 3) {
                AddWarning(item_audioProgramme, i, conformance::Adm_audioProgrammeCoordinates_NotRecommendedMixed, {});
            }
            else if (Coordinates) {
                // renderer coordinateMode should match the coordinate system used in the audioProgramme
                const auto& Renderers = Items[item_renderer].Items;
                const auto& Renderer_Programme = File_Adm_Private->Ebu_Renderer_Programme;
                const char* Expected = Coordinates == 1 ? "polar" : "cartesian";
                for (size_t k = 0; k < Renderers.size() && k < Renderer_Programme.size(); k++) {
                    if (Renderer_Programme[k] != i || !Renderers[k].Attributes_Present[renderer_coordinateMode]) {
                        continue;
                    }
                    const auto& coordinateMode = Renderers[k].Attributes[renderer_coordinateMode];
                    if (coordinateMode != Expected) {
                        AddWarning(item_renderer, k, conformance::Adm_coordinateMode_MismatchProgramme, {{"actual", coordinateMode}, {"audioProgrammeID", Programme.Attributes[audioProgramme_audioProgrammeID]}, {"expected", Expected}});
                    }
                }
            }
            if (PackTypes.count(3) && !HasRenderer) {
                for (const auto k : loudnessMetadatas) {
                    const auto& loudnessMethod = LoudnessMetadatas[k].Attributes[loudnessMetadata_loudnessMethod];
                    if (!loudnessMethod.rfind("ITU-R BS.1770-", 0) && strtoul(loudnessMethod.c_str() + 14, nullptr, 10) >= 5 && LoudnessMetadatas[k].Elements[loudnessMetadata_renderer].empty()) {
                        AddWarning(item_audioProgramme, i, conformance::Adm_renderer_MissingForObjectsLoudness, {{"loudnessMethod", loudnessMethod}});
                    }
                }
            }
        }
    }
    double Programme_Duration_First = -1;
    for (size_t i = 0; i < Programmes.size(); i++) {
        if (Programme_Durations[i] < 0) {
            continue;
        }
        if (Programme_Duration_First < 0) {
            Programme_Duration_First = Programme_Durations[i];
        }
        else if (Programme_Durations[i] != Programme_Duration_First) {
            AddWarning(item_audioProgramme, i, conformance::Adm_audioProgrammeLength_NotConstant, {});
        }
    }

    if (Is3393) {
        // audioObject
        size_t Importance_Count = 0;
        set<string> Importance_Values;
        for (size_t i = 0; i < Objects.size(); i++) {
            const auto& Object = Objects[i];
            if (Object.Attributes_Present[audioObject_importance]) {
                Importance_Count++;
                Importance_Values.insert(Object.Attributes[audioObject_importance]);
            }
            const auto IsTimeLimited = Object.Attributes_Present[audioObject_start] || Object.Attributes_Present[audioObject_duration];
            if (IsTimeLimited && !Object.Elements[audioObject_audioObjectIDRef].empty()) {
                AddWarning(item_audioObject, i, conformance::Adm_audioObjectIDRef_NotRecommendedTimeLimited, {});
            }
            if (Object.Attributes_Present[audioObject_duration]) {
                const auto Duration = Ebu_Time(Object.Attributes[audioObject_duration]);
                if (Duration >= 0 && Duration < 0.1) {
                    AddWarning(item_audioObject, i, conformance::Adm_audioObjectDuration_LessThanMinimum, {});
                }
            }
            if (!Object.Elements[audioObject_audioComplementaryObjectIDRef].empty()) {
                if (Object.Attributes[audioObject_interact] != "1") {
                    AddWarning(item_audioObject, i, conformance::Adm_interact_NotRecommendedComplementaryLeader, {});
                }
                for (const auto& IDRef : Object.Elements[audioObject_audioComplementaryObjectIDRef]) {
                    const auto Found = ObjectMap.find(IDRef);
                    if (Found != ObjectMap.end() && Objects[Found->second].Attributes[audioObject_interact] != "1") {
                        AddWarning(item_audioObject, Found->second, conformance::Adm_interact_NotRecommendedComplementaryMember, {});
                    }
                }
            }
        }
        if (Importance_Count > 1 && Importance_Values.size() == 1) {
            AddWarning(item_audioObject, 0, conformance::Adm_audioObjectImportance_NotRecommendedConstant, {});
        }

        // audioObject dialogue should not contradict audioContent dialogue
        for (const auto& Content : Contents) {
            const auto& Dialogues = Content.Elements[audioContent_dialogue];
            if (Dialogues.size() != 1) {
                continue;
            }
            for (const auto& IDRef : Content.Elements[audioContent_audioObjectIDRef]) {
                const auto Found = ObjectMap.find(IDRef);
                if (Found == ObjectMap.end()) {
                    continue;
                }
                const auto& Object = Objects[Found->second];
                if (Object.Attributes_Present[audioObject_dialogue] && Object.Attributes[audioObject_dialogue] != Dialogues[0]) {
                    AddWarning(item_audioObject, Found->second, conformance::Adm_dialogue_MismatchAudioContent, {{"actual", Object.Attributes[audioObject_dialogue]}, {"expected", Dialogues[0]}, {"audioContentID", Content.Attributes[audioContent_audioContentID]}});
                }
            }
        }

        // Custom DirectSpeakers audioChannelFormat elements use a unique speakerLabel
        map<string, size_t> speakerLabels;
        for (const auto i : ChannelFormats_NonCommon) {
            if (i >= ChannelFormat_Infos.size() || ChannelFormat_Infos[i].speakerLabel.empty()) {
                continue;
            }
            const auto& ChannelFormat = ChannelFormats[i];
            if (Ebu_Type(ChannelFormat, audioChannelFormat_typeLabel, audioChannelFormat_typeDefinition, audioChannelFormat_audioChannelFormatID) != 1) {
                continue;
            }
            const auto& speakerLabel = ChannelFormat_Infos[i].speakerLabel;
            const auto Inserted = speakerLabels.emplace(speakerLabel, i);
            if (!Inserted.second) {
                AddWarning(item_audioChannelFormat, i, conformance::Adm_speakerLabel_Duplicate, {{"actual", speakerLabel}, {"audioChannelFormatID", ChannelFormats[Inserted.first->second].Attributes[audioChannelFormat_audioChannelFormatID]}});
            }
        }

        // Hierarchical Layers
        auto& TagGroups = Items[item_tagGroup].Items;
        auto& Tags = Items[item_tag].Items;
        struct layer {
            size_t TagGroup_Pos;
            set<string> Programmes;
            set<string> Contents;
            set<string> Objects;
        };
        map<unsigned long, layer> Layers;
        size_t Tag_Pos = 0;
        for (size_t i = 0; i < TagGroups.size(); i++) {
            const auto& TagGroup = TagGroups[i];
            const auto& TagValues = TagGroup.Elements[tagGroup_tag];
            for (size_t j = 0; j < TagValues.size() && Tag_Pos < Tags.size(); j++, Tag_Pos++) {
                auto Class = Tags[Tag_Pos].Attributes[tag_class];
                transform(Class.begin(), Class.end(), Class.begin(), [](unsigned char c) { return (char)tolower(c); });
                const auto& Value = TagValues[j];
                if (Class != "urn:profile:production:layer" || Value.empty() || Value.find_first_not_of("0123456789") != string::npos) {
                    continue;
                }
                auto& Layer = Layers[strtoul(Value.c_str(), nullptr, 10)];
                Layer.TagGroup_Pos = i;
                Layer.Programmes.insert(TagGroup.Elements[tagGroup_audioProgrammeIDRef].begin(), TagGroup.Elements[tagGroup_audioProgrammeIDRef].end());
                Layer.Contents.insert(TagGroup.Elements[tagGroup_audioContentIDRef].begin(), TagGroup.Elements[tagGroup_audioContentIDRef].end());
                Layer.Objects.insert(TagGroup.Elements[tagGroup_audioObjectIDRef].begin(), TagGroup.Elements[tagGroup_audioObjectIDRef].end());
            }
        }
        map<string, size_t> Object_ContentReferences;
        for (const auto& Content : Contents) {
            for (const auto& IDRef : Content.Elements[audioContent_audioObjectIDRef]) {
                Object_ContentReferences[IDRef]++;
            }
        }
        const layer* Previous = nullptr;
        unsigned long Previous_Number = 0;
        for (const auto& Layer_Item : Layers) {
            const auto Number = Layer_Item.first;
            const auto& Layer = Layer_Item.second;
            const auto TagGroup_Pos = Layer.TagGroup_Pos;
            if (Previous) {
                if (Layer.Objects.size() >= Previous->Objects.size()) {
                    AddWarning(item_tagGroup, TagGroup_Pos, conformance::Adm_LayerAudioObjectCount_NotRecommendedNotLess, {{"layer", Number}, {"actual", Layer.Objects.size()}, {"previous_layer", Previous_Number}, {"expected", Previous->Objects.size()}});
                }
                if (Layers.begin()->second.Objects.size() < 4 && Previous == &Layers.begin()->second) {
                    AddWarning(item_tagGroup, TagGroup_Pos, conformance::Adm_Layer_NotRecommendedSmallFirstLayer, {{"layer", Number}});
                }
                for (const auto& ID : Layer.Objects) {
                    const auto Found = ObjectMap.find(ID);
                    if (Found == ObjectMap.end()) {
                        continue;
                    }
                    const auto& IDRefs = Objects[Found->second].Elements[audioObject_audioObjectIDRef];
                    if (IDRefs.size() > 3) {
                        AddWarning(item_audioObject, Found->second, conformance::Adm_LayerAudioObjectIDRefCount_MoreThan3, {{"actual", IDRefs.size()}});
                    }
                    for (const auto& IDRef : IDRefs) {
                        if (Number != Previous_Number + 1 || !Previous->Objects.count(IDRef)) {
                            AddWarning(item_audioObject, Found->second, conformance::Adm_audioObjectIDRef_NotRecommendedLayer, {{"actual", IDRef}});
                        }
                    }
                    const auto References = Object_ContentReferences.find(ID);
                    if (References == Object_ContentReferences.end() || References->second != 1) {
                        AddWarning(item_audioObject, Found->second, conformance::Adm_LayerAudioObject_NotRecommendedReferenceCount, {{"layer", Number}});
                    }
                }
            }
            if (Layer.Programmes.empty()) {
                AddWarning(item_tagGroup, TagGroup_Pos, conformance::Adm_LayerAudioProgramme_Missing, {{"layer", Number}});
            }
            for (const auto& ID : Layer.Programmes) {
                size_t Programme_Pos = 0;
                while (Programme_Pos < Programmes.size() && Programmes[Programme_Pos].Attributes[audioProgramme_audioProgrammeID] != ID) {
                    Programme_Pos++;
                }
                if (Programme_Pos == Programmes.size()) {
                    continue;
                }
                const auto& ContentIDRefs = Programmes[Programme_Pos].Elements[audioProgramme_audioContentIDRef];
                for (const auto& Content : Layer.Contents) {
                    if (find(ContentIDRefs.begin(), ContentIDRefs.end(), Content) == ContentIDRefs.end()) {
                        AddWarning(item_audioProgramme, Programme_Pos, conformance::Adm_LayerAudioContent_NotReferenced, {{"layer", Number}, {"audioContentID", Content}});
                    }
                }
            }
            Previous = &Layer;
            Previous_Number = Number;
        }
    }
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
void File_Adm::Streams_Fill()
{
    // chna mapping
    auto& Transports = File_Adm_Private->Items[item_transportTrackFormat].Items;
    auto& Tracks = File_Adm_Private->Items[item_audioTrack].Items;
    if (Transports.empty() && !Tracks.empty()) {
        File_Adm_Private->Items[item_transportTrackFormat].New();
        Transports.back().Elements[transportTrackFormat_audioTrack].resize(Tracks.size());
    }
    // S-ADM mapping
    const auto Transports_Tracks = File_Adm_Private->Transports_Tracks_Get();

    #define FILL_COUNT(NAME) \
        if (!File_Adm_Private->Items[item_##NAME].Items.empty()) \
            Fill(Stream_Audio, 0, ("NumberOf" + string(item_Infos[item_##NAME].Name) + 's').c_str(), File_Adm_Private->Items[item_##NAME].Items.size());

    #define FILL_START(NAME,ATTRIBUTE) \
        for (size_t i = 0; i < File_Adm_Private->Items[item_##NAME].Items.size(); i++) { \
            Ztring Summary = Ztring().From_UTF8(File_Adm_Private->Items[item_##NAME].Items[i].Attributes[NAME##_##ATTRIBUTE]); \
            string P = Apply_Init(*this, item_Infos[item_##NAME].Name, i, File_Adm_Private->Items[item_##NAME], Summary); \

    #define FILL_START_SUB_OFFSET(NAME,ELEMENT__,OFFSET) \
        auto OFFSET##_Previous = OFFSET; \
        OFFSET += File_Adm_Private->Items[item_##NAME].Items[i].Elements[NAME##_##ELEMENT__].size(); \
        for (size_t i = OFFSET##_Previous; i < OFFSET ; i++) { \

    #define FILL_A(NAME,ATTRIBUTE,FIELD) \
        Fill(Stream_Audio, StreamPos_Last, (P + ' ' + FIELD).c_str(), File_Adm_Private->Items[item_##NAME].Items[i].Attributes[NAME##_##ATTRIBUTE].c_str(), Unlimited, true, true); \

    #define FILL_E(NAME,ATTRIBUTE,FIELD) \
        { \
        ZtringList List; \
        List.Separator_Set(0, " + "); \
        for (size_t j = 0; j < File_Adm_Private->Items[item_##NAME].Items[i].Elements[NAME##_##ATTRIBUTE].size(); j++) { \
            List.push_back(Ztring().From_UTF8(File_Adm_Private->Items[item_##NAME].Items[i].Elements[NAME##_##ATTRIBUTE][j].c_str())); \
        } \
        string FieldName = P; \
        if (FIELD) \
        { \
            FieldName += ' '; \
            FieldName += FIELD; \
            const auto& Previous = Retrieve(Stream_Audio, StreamPos_Last, FieldName.c_str()); \
            if (!Previous.empty() && Previous != __T("Yes")) { \
                List.insert(List.begin(), Previous); \
            } \
        } \
        Fill(Stream_Audio, StreamPos_Last, FieldName.c_str(), List.Read(), FIELD == nullptr || List.size() > 1); \
        } \

    #define LINK(NAME,FIELD,VECTOR,TARGET) \
        Apply_SubStreams(*this, P + " LinkedTo_" FIELD "_Pos", File_Adm_Private->Items[item_##NAME].Items[i], NAME##_##VECTOR, File_Adm_Private->Items[item_##TARGET], File_Adm_Private->IsPartial || File_Adm_Private->Items[item_audioFormatExtended].Items.empty()); \

    //Filling
    if ((int8_t)File_Adm_Private->Version_S >= 0)
        Fill(Stream_Audio, StreamPos_Last, "Metadata_Format", "S-ADM, Version " + Ztring::ToZtring(File_Adm_Private->Version_S).To_UTF8());
    string Version_Temp = File_Adm_Private->Version_String.empty() ? to_string(File_Adm_Private->Version) : File_Adm_Private->Version_String;
    Fill(Stream_Audio, StreamPos_Last, "Metadata_Format", "ADM, Version " + Version_Temp + File_Adm_Private->More["Metadata_Format"]);
    if (!MuxingMode.empty())
        Fill(Stream_Audio, StreamPos_Last, "Metadata_MuxingMode", MuxingMode);
    for (map<string, string>::iterator It = File_Adm_Private->More.begin(); It != File_Adm_Private->More.end(); ++It)
        //if (It->first != "Metadata_Format")
            Fill(Stream_Audio, StreamPos_Last, It->first.c_str(), It->second);
    auto IsDolbyAtmosMaster = File_Adm_Private->Items[item_audioProgramme].Items.size() == 1 && File_Adm_Private->Items[item_audioProgramme].Items[0].Attributes[audioProgramme_audioProgrammeName] == "Atmos_Master";
    if (IsDolbyAtmosMaster) {
        File_Adm_Private->profileInfos.resize(File_Adm_Private->profileInfos.size() + 1);
        File_Adm_Private->profileInfos.back().Strings[0] = "Dolby Atmos Master";
        if (!File_Adm_Private->DolbyProfileCanNotBeVersion1)
            File_Adm_Private->profileInfos.back().Strings[1] = "1";
    }
    vector<profile_info>& profileInfos = File_Adm_Private->profileInfos;
    auto ProfileFrom_frameHeader = File_Adm_Private->Items[item_profileList_audioFormatExtended].Items.empty();
    auto& ProfileList = File_Adm_Private->Items[item_profileList_audioFormatExtended + ProfileFrom_frameHeader].Items;
    auto& Profiles = File_Adm_Private->Items[item_profile_audioFormatExtended + ProfileFrom_frameHeader].Items;
    size_t Profiles_Pos = 0;
    bool IsAdvSSE = false;
    bool IsDolbyE = false;
    #if MEDIAINFO_CONFORMANCE
    bool IsEbu3393_InFile = false;
    #endif // MEDIAINFO_CONFORMANCE
    vector<int8u> IsAdvSSE_Versions;
    vector<int8u> IsAdvSSE_Levels;
    for (size_t i = 0; i < ProfileList.size(); i++) {
        auto& ProfileList_Item = ProfileList[i];
        const auto& Profile_Items = ProfileList_Item.Elements[profileList_profile];
        for (size_t j = 0; j < Profile_Items.size(); Profiles_Pos++, j++) {
            const auto& Profile = Profile_Items[j];
            profile_info ProfileInfo;
            auto& Profile_Item = Profiles[Profiles_Pos];
            bool Found = false;
            for (size_t k = 0; k < Profiles_Pos; k++) {
                const auto& Profile2 = Profiles[k];
                if (Profile2.Attributes[profile_profileName] == Profile_Item.Attributes[profile_profileName]
                    && Profile2.Attributes[profile_profileVersion] == Profile_Item.Attributes[profile_profileVersion]
                    && Profile2.Attributes[profile_profileLevel] == Profile_Item.Attributes[profile_profileLevel]) {
                    Found = true;
                }
            }
            if (Found) {
                continue;
            }
            if (Profile_Item.Attributes[profile_profileName] == "Advanced sound system: ADM and S-ADM Profile for emission"
                || Profile_Item.Attributes[profile_profileName] == "Advanced sound system: ADM and S-ADM profile for emission"
                || Profile_Item.Attributes[profile_profileName] == "AdvSS Emission S-ADM Profile") {
                ProfileInfo.Strings[0] = "AdvSS Emission";
                IsAdvSSE = true;
                IsAdvSSE_Versions.push_back(strtoul(Profile_Item.Attributes[profile_profileVersion].c_str(), nullptr, 10));
                IsAdvSSE_Levels.push_back(strtoul(Profile_Item.Attributes[profile_profileLevel].c_str(), nullptr, 10));
                if (IsAdvSSE_Levels.back() > 2 && (Profile == "ITU-R BS.[ADM-NGA-EMISSION]-0")) {
                    Profiles.back().AddError(Error, Adm_Message(conformance::Adm_profileLevel_MoreThan2, {{"name", CraftName(item_Infos[item_profile].Name)}, {"i", i}, {"actual", Profile_Item.Attributes[profile_profileLevel]}}), Source_AdvSSE_1);
                }
            }
            else if (Profile_Item.Attributes[profile_profileName] == "Dolby E ADM and S-ADM Profile for emission"
                || ProfileList_Item.Elements[profileList_profile][j] == "Dolby E ADM and S-ADM Profile for emission") {
                ProfileInfo.Strings[0] = "Dolby E Emission";
                IsDolbyE = true;
                if (ProfileList_Item.Elements[profileList_profile][j] != "Dolby E ADM and S-ADM Profile for emission") {
                    Profile_Item.AddError(Error, Adm_Message(conformance::Adm_profile_NotPermitted, {{"name", CraftName(item_Infos[item_profile].Name)}, {"j", j}, {"actual", ProfileList_Item.Elements[profileList_profile][j]}}), Source_DolbyE_1_2);
                }
                if (Profile_Item.Attributes[profile_profileName] != "Dolby E ADM and S-ADM Profile for emission") {
                    Profile_Item.AddError(Error, Adm_Message(conformance::Adm_profileName_NotPermitted, {{"name", CraftName(item_Infos[item_profile].Name)}, {"j", j}, {"actual", Profile_Item.Attributes[profile_profileName]}}), Source_DolbyE_1_2);
                }
                if (!Profile_Item.Attributes[profile_profileLevel].empty() && Profile_Item.Attributes[profile_profileLevel] != "1") {
                    Profile_Item.AddError(Error, Adm_Message(conformance::Adm_profileLevel_NotPermitted, {{"name", CraftName(item_Infos[item_profile].Name)}, {"j", j}, {"actual", Profile_Item.Attributes[profile_profileLevel]}}), Source_DolbyE_1_2);
                }
            }
            else {
                ProfileInfo.Strings[0] = Profile_Item.Attributes[profile_profileName];
                #if MEDIAINFO_CONFORMANCE
                if (Profile_Item.Attributes[profile_profileName] == "EBU Production Profile") {
                    IsEbu3393_InFile = true;
                }
                #endif // MEDIAINFO_CONFORMANCE
            }
            ProfileInfo.Strings[1] = Profile_Item.Attributes[profile_profileVersion];
            ProfileInfo.Strings[3] = Profile_Item.Attributes[profile_profileLevel];
            profileInfos.insert(profileInfos.begin(), ProfileInfo);
        }
    }
    auto& Profiles_audioFormatExtended = File_Adm_Private->Items[item_profile_audioFormatExtended].Items;
    auto& Profiles_frameHeader = File_Adm_Private->Items[item_profile_frameHeader].Items;
    if (!Profiles_audioFormatExtended.empty() && !Profiles_frameHeader.empty()) {
        set<size_t> Profiles_frameHeader_Checked;
        for (size_t i = 0; i < Profiles_audioFormatExtended.size(); i++) {
            const auto& Profile1 = Profiles_audioFormatExtended[i];
            auto Found = false;
            for (size_t j = 0; j < Profiles_frameHeader.size(); j++) {
                auto Different = false;
                const auto& Profile2 = Profiles_frameHeader[j];
                if (Profile2.Attributes_Present != Profile1.Attributes_Present) {
                    Different = true;
                }
                for (size_t k = 0; k < Profile1.Attributes.size(); k++) {
                    if (Profile2.Attributes[k] != Profile1.Attributes[k]) {
                        Different = true;
                    }
                }
                if (!Different) {
                    Found = true;
                    Profiles_frameHeader_Checked.insert(j);
                    break;
                }
            }
            if (!Found) {
                Profiles_audioFormatExtended[i].AddError(Error, Adm_Message(conformance::Adm_profile_MissingInFrameHeader, {{"name", CraftName(item_Infos[item_profile].Name)}, {"i", i}, {"profile", Profile1.Attributes[profile_profileName]}}), Source_DolbyE_1_2);
            }
        }
        auto Checked = Profiles_frameHeader_Checked.begin();
        for (size_t j = 0; j < Profiles_frameHeader.size(); j++) {
            auto Profile_frameHeader = Profiles_frameHeader[j];
            if (Checked == Profiles_frameHeader_Checked.end() || j != *Checked) {
                Profile_frameHeader.AddError(Error, Adm_Message(conformance::Adm_profile_MissingInAudioFormatExtended, {{"name", CraftName(item_Infos[item_profile].Name)}, {"j", j}, {"profile", Profile_frameHeader.Attributes[profile_profileName]}}), Source_DolbyE_1_2);
            }
            else {
                ++Checked;
            }
        }
    }
    if (IsDolbyE && !IsAdvSSE) {
        Profiles.back().AddError(Error, Adm_Message(conformance::Adm_AdvSSEmissionProfile_Missing, {{"name", CraftName(item_Infos[item_profile].Name)}}), Source_DolbyE_1_2);
    }
    if (!profileInfos.empty())
    {
        // Find what is in common
        int PosCommon = profile_names_size;
        for (int i = 0; i < PosCommon; i++)
            for (size_t j = 1; j < profileInfos.size(); j++)
                if (profileInfos[j].Strings[i] != profileInfos[0].Strings[i])
                    PosCommon = i;

        Fill(Stream_Audio, 0, "AdmProfile", PosCommon ? profileInfos[0].profile_info_build(PosCommon) : string("Multiple"));
        if (profileInfos.size() > 1)
        {
            for (size_t i = 0; i < profileInfos.size(); i++)
            {
                Fill(Stream_Audio, 0, ("AdmProfile AdmProfile" + Ztring::ToZtring(i).To_UTF8()).c_str(), profileInfos[i].profile_info_build());
                for (size_t j = 0; j < profile_names_size; j++)
                {
                    if (profileInfos[i].Strings[j].empty()) {
                        continue;
                    }
                    Fill(Stream_Audio, 0, ("AdmProfile AdmProfile" + Ztring::ToZtring(i).To_UTF8() + ' ' + profile_names_InternalID[j]).c_str(), profileInfos[i].Strings[j]);
                    Fill_SetOptions(Stream_Audio, 0, ("AdmProfile AdmProfile" + Ztring::ToZtring(i).To_UTF8() + ' ' + profile_names_InternalID[j]).c_str(), "N NTY");
                }
            }
        }
        for (size_t j = 0; j < (size_t)(PosCommon == 0 ? 1 : PosCommon); j++)
        {
            if (profileInfos[0].Strings[j].empty()) {
                continue;
            }
            Fill(Stream_Audio, 0, (string("AdmProfile_") + profile_names_InternalID[j]).c_str(), j < (size_t)PosCommon ? profileInfos[0].Strings[j] : "Multiple");
            Fill_SetOptions(Stream_Audio, 0, (string("AdmProfile_") + profile_names_InternalID[j]).c_str(), "N NTY");
        }
    }
    size_t TotalCount = 0;
    for (size_t i = 0; i < item_Max; i++) {
        if (i >= item_audioBlockFormat) {
            break;
        }
        TotalCount += File_Adm_Private->Items[i].Items.size();
    }
    bool Full = TotalCount < 0x1000 ? true : false;
    FILL_COUNT(audioProgramme);
    FILL_COUNT(audioContent);
    FILL_COUNT(audioObject);
    FILL_COUNT(audioPackFormat);
    FILL_COUNT(audioChannelFormat);
    if (Full)
    {
        FILL_COUNT(audioTrackUID);
        FILL_COUNT(audioTrackFormat);
        FILL_COUNT(audioStreamFormat);
    }

    // Preprocessing speakeLabel;
    size_t audioBlockFormat_Pos = 0;
    vector<string> audioChannelFormat_ChannelLayout_List;
    audioChannelFormat_ChannelLayout_List.resize(File_Adm_Private->Items[item_audioChannelFormat].Items.size());
    const auto& audioChannelFormats = File_Adm_Private->Items[item_audioChannelFormat].Items;
    for (size_t i = 0; i < audioChannelFormats.size(); i++) {
        const auto& audioChannelFormat_Item = audioChannelFormats[i];
        const auto& audioChannelFormat_audioBlockFormats = audioChannelFormat_Item.Elements[audioChannelFormat_audioBlockFormat];
        auto& audioChannelFormat_ChannelLayout_Item = audioChannelFormat_ChannelLayout_List[i];
        if (!audioChannelFormat_audioBlockFormats.empty()) {
            const auto& audioBlockFormat_Items = File_Adm_Private->Items[item_audioBlockFormat].Items;
            const auto& audioBlockFormat = audioBlockFormat_Items[audioBlockFormat_Pos];
            auto const& SpeakerLabels = audioBlockFormat.Elements[audioBlockFormat_speakerLabel];
            if (!SpeakerLabels.empty()) {
                auto SpeakerLabel = SpeakerLabels.front();
                size_t Cur = audioBlockFormat_Pos + 1;
                size_t End = audioBlockFormat_Pos + audioChannelFormat_audioBlockFormats.size();
                for (; Cur < End; Cur++) {
                    const auto& audioBlockFormat1 = audioBlockFormat_Items[Cur];
                    auto const& SpeakerLabels1 = audioBlockFormat1.Elements[audioBlockFormat_speakerLabel];
                    if (!SpeakerLabels1.empty()) {
                        const auto& SpeakerLabel1 = SpeakerLabels1.front();
                        if (SpeakerLabel1 != SpeakerLabel) {
                            SpeakerLabel.assign(1, '\0');
                            break;
                        }
                    }
                }
                if (SpeakerLabel.rfind("RC_", 0) == 0) {
                    SpeakerLabel.erase(0, 3);
                }
                audioChannelFormat_ChannelLayout_Item = SpeakerLabel;
            }
        }
        audioBlockFormat_Pos += audioChannelFormat_audioBlockFormats.size();
    }
    auto audioPackFormat_ChannelLayout = [&](const Item_Struct& Source) {
        const Items_Struct& Dest = File_Adm_Private->Items[item_audioChannelFormat];
        string ChannelLayout;
        for (size_t j = 0; j < Source.Elements[audioPackFormat_audioChannelFormatIDRef].size(); j++) {
            const string& ID = Source.Elements[audioPackFormat_audioChannelFormatIDRef][j];
            for (size_t k = 0; k < Dest.Items.size(); k++) {
                if (Dest.Items[k].Attributes[audioChannelFormat_audioChannelFormatID] != ID) {
                    continue;
                }
                const auto& ChannelLayout_Item = audioChannelFormat_ChannelLayout_List[k];
                if (!ChannelLayout_Item.empty()) {
                    if (!ChannelLayout.empty()) {
                        ChannelLayout += ' ';
                    }
                    if (ChannelLayout_Item[0]) {
                        ChannelLayout += ChannelLayout_Item;
                    }
                    else {
                        ChannelLayout += '?';
                    }
                }
            }
        }
        return ChannelLayout;
    };

    // Beds and dynamic objects, as named by Dolby (a bed is an audioObject with a DirectSpeakers pack)
    if (IsDolbyAtmosMaster) {
        const auto& audioObjects = File_Adm_Private->Items[item_audioObject].Items;
        const auto& audioPackFormats = File_Adm_Private->Items[item_audioPackFormat].Items;
        size_t DynamicObjects_Count = 0;
        vector<pair<size_t, string> > Beds; // Channel count and channel layout
        for (const auto& audioObject : audioObjects) {
            const auto& audioPackFormatIDRefs = audioObject.Elements[audioObject_audioPackFormatIDRef];
            if (audioPackFormatIDRefs.empty()) {
                continue;
            }
            for (size_t j = 0; j < audioPackFormats.size(); j++) {
                const auto& audioPackFormat = audioPackFormats[j];
                if (audioPackFormat.Attributes[audioPackFormat_audioPackFormatID] != audioPackFormatIDRefs.front()) {
                    continue;
                }
                switch (GetType(File_Adm_Private, item_audioPackFormat, j)) {
                case Type_DirectSpeakers:
                    Beds.emplace_back(audioPackFormat.Elements[audioPackFormat_audioChannelFormatIDRef].size(), audioPackFormat_ChannelLayout(audioPackFormat));
                    break;
                case Type_Objects:
                    DynamicObjects_Count++;
                    break;
                default:;
                }
                break;
            }
        }
        if (DynamicObjects_Count || !Beds.empty()) {
            Fill(Stream_Audio, 0, "NumberOfDynamicObjects", DynamicObjects_Count);
        }
        if (!Beds.empty()) {
            Fill(Stream_Audio, 0, "NumberOfBeds", Beds.size());
            if (find_if(Beds.begin(), Beds.end(), [&](const pair<size_t, string>& Bed) { return Bed != Beds.front(); }) == Beds.end()) {
                Beds.resize(1); // All beds have the same configuration
            }
            ZtringList BedChannelCounts, BedChannelCount_Strings, BedChannelConfigurations;
            BedChannelCounts.Separator_Set(0, __T(" / "));
            BedChannelCount_Strings.Separator_Set(0, __T(" / "));
            BedChannelConfigurations.Separator_Set(0, __T(" / "));
            for (const auto& Bed : Beds) {
                BedChannelCounts.push_back(Ztring::ToZtring(Bed.first));
                BedChannelCount_Strings.push_back(MediaInfoLib::Config.Language_Get(Ztring::ToZtring(Bed.first), __T(" channel")));
                if (!Bed.second.empty()) {
                    BedChannelConfigurations.push_back(Ztring().From_UTF8(Bed.second));
                }
            }
            Fill(Stream_Audio, 0, "BedChannelCount", BedChannelCounts.Read());
            Fill_SetOptions(Stream_Audio, 0, "BedChannelCount", "N NIY");
            Fill(Stream_Audio, 0, "BedChannelCount/String", BedChannelCount_Strings.Read());
            Fill_SetOptions(Stream_Audio, 0, "BedChannelCount/String", "Y NIN");
            if (BedChannelConfigurations.size() == Beds.size()) {
                Fill(Stream_Audio, 0, "BedChannelConfiguration", BedChannelConfigurations.Read());
            }
        }
    }

    #if MEDIAINFO_CONFORMANCE
    vector<string> Errors_Field[error_Type_Max];
    vector<string> Errors_Value[error_Type_Max];
    vector<string> Errors_Data[error_Type_Max]; //Structured data of the messages
    MediaInfo_Config::adm_profile Config_AdmProfile=MediaInfoLib::Config.AdmProfile();
    bool WarningError=MediaInfoLib::Config.WarningError();
    #endif

    // Common definitions
    for (size_t i = 0; i < File_Adm_Private->Items[item_audioPackFormat].Items.size(); i++) {
        const Item_Struct& Source = File_Adm_Private->Items[item_audioPackFormat].Items[i];
        for (size_t j = 0; j < Source.Elements[audioPackFormat_audioChannelFormatIDRef].size(); j++) {

        }
    }

    size_t audioProgrammeLabel_Pos = 0;
    size_t loudnessMetadata_Pos = 0;
    size_t authoringInformation_Pos = 0;
    size_t referenceLayout_Pos = 0;
    FILL_START(audioProgramme, audioProgrammeName)
        if (Full)
            FILL_A(audioProgramme, audioProgrammeID, "ID");
        FILL_A(audioProgramme, audioProgrammeName, "Title");
        auto& audioProgrammeLabels = File_Adm_Private->Items[item_audioProgramme].Items[i].Elements[audioProgramme_audioProgrammeLabel];
        auto audioProgrammeLabels_Copy = audioProgrammeLabels;
        for (auto& audioProgrammeLabel : audioProgrammeLabels) {
            auto& audioProgrammeLabel_Item = File_Adm_Private->Items[item_audioProgrammeLabel].Items[audioProgrammeLabel_Pos];
            const auto& Language = audioProgrammeLabel_Item.Attributes[audioProgrammeLabel_language];
            if (!audioProgrammeLabel.empty() && !Language.empty()) {
                audioProgrammeLabel.insert(0, '(' + Language + ')');
            }
            audioProgrammeLabel_Pos++;
        }
        FILL_E(audioProgramme, audioProgrammeLabel, "Label");
        audioProgrammeLabels = audioProgrammeLabels_Copy;
        FILL_A(audioProgramme, audioProgrammeLanguage, "Language");
        FILL_A(audioProgramme, start, "Start");
        FILL_A(audioProgramme, start, "Start/String");
        FILL_A(audioProgramme, start, "Start/TimeCode");
        FILL_A(audioProgramme, start, "Start/TimeCodeSubFrames");
        FILL_A(audioProgramme, start, "Start/TimeCodeSamples");
        FILL_A(audioProgramme, end, "End");
        FILL_A(audioProgramme, end, "End/String");
        FILL_A(audioProgramme, end, "End/TimeCode");
        FILL_A(audioProgramme, end, "End/TimeCodeSubFrames");
        FILL_A(audioProgramme, end, "End/TimeCodeSamples");
        while (loudnessMetadata_Pos < File_Adm_Private->loudnessMetadata_Source.size() && File_Adm_Private->loudnessMetadata_Source[loudnessMetadata_Pos] != 'P') {
            loudnessMetadata_Pos++;
        }
        FILL_START_SUB_OFFSET(audioProgramme, loudnessMetadata, loudnessMetadata_Pos)
            FILL_E(loudnessMetadata, integratedLoudness, "IntegratedLoudness");
        }
        LINK(audioProgramme, "Content", audioContentIDRef, audioContent);
        FILL_START_SUB_OFFSET(audioProgramme, authoringInformation, authoringInformation_Pos)
            //FILL_START_SUB_OFFSET(authoringInformation, referenceLayout, referenceLayout_Pos)
            auto referenceLayout_Pos_Previous = referenceLayout_Pos;
            referenceLayout_Pos += File_Adm_Private->Items[item_authoringInformation].Items[i].Elements[authoringInformation_referenceLayout].size();
            for (size_t i = referenceLayout_Pos_Previous; i < referenceLayout_Pos; i++) {
            
            LINK(referenceLayout, "PackFormat", audioPackFormatIDRef, audioPackFormat);
            }
        }
        const Ztring& Label = Retrieve(StreamKind_Last, StreamPos_Last, (P + " Label").c_str());
        if (!Label.empty()) {
            Summary += __T(' ');
            Summary += __T('(');
            Summary += Label;
            Summary += __T(')');
            Fill(StreamKind_Last, StreamPos_Last, P.c_str(), Summary, true);
        }
    }

    size_t audioContentLabel_Pos = 0;
    loudnessMetadata_Pos = 0;
    size_t dialogue_Pos = 0;
    FILL_START(audioContent, audioContentName)
        if (Full)
            FILL_A(audioContent, audioContentID, "ID");
        FILL_A(audioContent, audioContentName, "Title");
        auto& audioContentLabels = File_Adm_Private->Items[item_audioContent].Items[i].Elements[audioContent_audioContentLabel];
        auto audioContentLabels_Copy = audioContentLabels;
        for (auto& audioContentLabel : audioContentLabels) {
            auto& audioContentLabel_Item = File_Adm_Private->Items[item_audioContentLabel].Items[audioContentLabel_Pos];
            const auto& Language = audioContentLabel_Item.Attributes[audioContentLabel_language];
            if (!audioContentLabel.empty() && !Language.empty()) {
                audioContentLabel.insert(0, '(' + Language + ')');
            }
            audioContentLabel_Pos++;
        }
        FILL_E(audioContent, audioContentLabel, "Label");
        audioContentLabels = audioContentLabels_Copy;
        FILL_A(audioContent, audioContentLanguage, "Language");
        auto& dialogues = File_Adm_Private->Items[item_audioContent].Items[i].Elements[audioContent_dialogue];
        auto dialogues_Copy = dialogues;
        for (auto& dialogue : dialogues) {
            auto& dialogue_Item = File_Adm_Private->Items[item_dialogue].Items[dialogue_Pos];
            if (dialogue == "0") {
                const auto& Kind = dialogue_Item.Attributes[dialogue_nonDialogueContentKind];
                if (Kind == "1") {
                    dialogue = "Music";
                }
                else if (Kind == "2") {
                    dialogue = "Effect";
                }
                else {
                    dialogue = "No Dialogue";
                    if (!Kind.empty() && Kind != "0") {
                        dialogue += " (" + Kind + ')';
                    }
                }
            }
            else if (dialogue == "1") {
                const auto& Kind = dialogue_Item.Attributes[dialogue_dialogueContentKind];
                if (Kind == "1") {
                    dialogue = "Storyline Dialogue";
                }
                else if (Kind == "2") {
                    dialogue = "Voiceover";
                }
                else if (Kind == "3") {
                    dialogue = "Spoken Subtitle";
                }
                else if (Kind == "4") {
                    dialogue = "Visually Impaired";
                }
                else if (Kind == "5") {
                    dialogue = "Commentary";
                }
                else if (Kind == "6") {
                    dialogue = "Emergency";
                }
                else {
                    dialogue = "Dialogue";
                    if (!Kind.empty() && Kind != "0") {
                        dialogue += " (" + Kind + ')';
                    }
                }
            }
            else if (dialogue == "2") {
                const auto& kind = dialogue_Item.Attributes[dialogue_mixedContentKind];
                if (kind == "1") {
                    dialogue = "Complete Main";
                }
                else if (kind == "2") {
                    dialogue = "Mixed (Mixed)";
                }
                else if (kind == "3") {
                    dialogue = "Hearing Impaired";
                }
                else {
                    dialogue = "Mixed";
                    if (!kind.empty() && kind != "0") {
                        dialogue += " (" + kind + ')';
                    }
                }
            }
            dialogue_Pos++;
        }
        FILL_E(audioContent, dialogue, "Mode");
        dialogues = dialogues_Copy;
        while (loudnessMetadata_Pos < File_Adm_Private->loudnessMetadata_Source.size() && File_Adm_Private->loudnessMetadata_Source[loudnessMetadata_Pos] != 'C') {
            loudnessMetadata_Pos++;
        }
        FILL_START_SUB_OFFSET(audioContent, loudnessMetadata, loudnessMetadata_Pos)
            FILL_E(loudnessMetadata, integratedLoudness, "IntegratedLoudness");
        }
        LINK(audioContent, "Object", audioObjectIDRef, audioObject);
        const Ztring& Label = Retrieve(StreamKind_Last, StreamPos_Last, (P + " Label").c_str());
        if (!Label.empty()) {
            Summary += __T(' ');
            Summary += __T('(');
            Summary += Label;
            Summary += __T(')');
            Fill(StreamKind_Last, StreamPos_Last, P.c_str(), Summary, true);
        }
    }

    FILL_START(audioObject, audioObjectName)
        if (Full)
            FILL_A(audioObject, audioObjectID, "ID");
        FILL_A(audioObject, audioObjectName, "Title");
        FILL_A(audioObject, startTime, "Start");
        FILL_A(audioObject, start, "Start");
        FILL_A(audioObject, duration, "Duration");
        LINK(audioObject, "PackFormat", audioPackFormatIDRef, audioPackFormat);
        LINK(audioObject, "Object", audioObjectIDRef, audioObject);
        LINK(audioObject, "ComplementaryObject", audioComplementaryObjectIDRef, audioObject);
        if (Full)
            LINK(audioObject, "TrackUID", audioTrackUIDRef, audioTrackUID);
    }

    FILL_START(audioPackFormat, audioPackFormatName)
        if (Full)
            FILL_A(audioPackFormat, audioPackFormatID, "ID");
        FILL_A(audioPackFormat, audioPackFormatName, "Title");
        FILL_A(audioPackFormat, typeDefinition, "TypeDefinition");
        const auto ChannelLayout = audioPackFormat_ChannelLayout(File_Adm_Private->Items[item_audioPackFormat].Items[i]);
        if (!ChannelLayout.empty()) {
            Fill(StreamKind_Last, StreamPos_Last, (P + " ChannelLayout").c_str(), ChannelLayout, true, true);
        }

        LINK(audioPackFormat, "ChannelFormat", audioChannelFormatIDRef, audioChannelFormat);
    }

    FILL_START(audioChannelFormat, audioChannelFormatName)
        if (Full)
            FILL_A(audioChannelFormat, audioChannelFormatID, "ID");
        FILL_A(audioChannelFormat, audioChannelFormatName, "Title");
        FILL_A(audioChannelFormat, typeDefinition, "TypeDefinition");
        const auto& ChannelLayout = audioChannelFormat_ChannelLayout_List[i];
        if (!ChannelLayout.empty()) {
            if (ChannelLayout.size() == 1 && !ChannelLayout[0]) {
                Fill(Stream_Audio, StreamPos_Last, (P + " Type").c_str(), "Dynamic");
            }
            else if (!ChannelLayout.empty()) {
                Fill(Stream_Audio, StreamPos_Last, (P + " ChannelLayout").c_str(), ChannelLayout);
                Fill(Stream_Audio, StreamPos_Last, (P + " Type").c_str(), "Static");
            }
        }
    }

    //Streams of the container having tracks, in their order
    const auto& chna_Streams = File_Adm_Private->chna_Streams;
    vector<string> chna_StreamIDs;
    for (const auto& Item : chna_Streams) {
        if (find(chna_StreamIDs.begin(), chna_StreamIDs.end(), Item.second.first) == chna_StreamIDs.end()) {
            chna_StreamIDs.push_back(Item.second.first);
        }
    }

    if (Full) {
        map<string, vector<pair<size_t, size_t> > > TrackUID_Tracks; // Transport and index of each reference to a track UID
        for (size_t j = 0; j < Transports_Tracks.size(); j++) {
            for (const auto& Track : Transports_Tracks[j]) {
                for (const auto& Ref : Tracks[Track.second].Elements[audioTrack_audioTrackUIDRef]) {
                    TrackUID_Tracks[Ref].emplace_back(j, Track.first);
                }
            }
        }
        FILL_START(audioTrackUID, UID)
            FILL_A(audioTrackUID, UID, "ID");
            FILL_A(audioTrackUID, bitDepth, "BitDepth");
            FILL_A(audioTrackUID, sampleRate, "SamplingRate");
            const auto References = TrackUID_Tracks.find(File_Adm_Private->Items[item_audioTrackUID].Items[i].Attributes[audioTrackUID_UID]);
            if (References != TrackUID_Tracks.end()) {
                for (const auto& Reference : References->second) {
                    const auto Stream = chna_Streams.find((int32u)Reference.second + 1);
                    if (Stream != chna_Streams.end() && chna_StreamIDs.size() > 1) {
                        Fill(Stream_Audio, 0, (P + " StreamID").c_str(), Stream->second.first);
                    }
                    if (Transports_Tracks.size() > 1) {
                        Fill(Stream_Audio, 0, (P + " Transport/String").c_str(), Reference.first + 1);
                        Fill_SetOptions(Stream_Audio, 0, (P + " Transport/String").c_str(), "Y NIN");
                    }
                    Fill(Stream_Audio, 0, (P + " TrackIndex/String").c_str(), Stream == chna_Streams.end() ? (Reference.second + 1) : Stream->second.second);
                    Fill_SetOptions(Stream_Audio, 0, (P + " TrackIndex/String").c_str(), "Y NIN");
                }
            }
            LINK(audioTrackUID, "ChannelFormat", audioChannelFormatIDRef, audioChannelFormat);
            LINK(audioTrackUID, "PackFormat", audioPackFormatIDRef, audioPackFormat);
            LINK(audioTrackUID, "TrackFormat", audioTrackFormatIDRef, audioTrackFormat);
        }

        FILL_START(audioTrackFormat, audioTrackFormatName)
            FILL_A(audioTrackFormat, audioTrackFormatID, "ID");
            FILL_A(audioTrackFormat, audioTrackFormatName, "Title");
            FILL_A(audioTrackFormat, formatDefinition, "FormatDefinition");
            FILL_A(audioTrackFormat, typeDefinition, "TypeDefinition");
            LINK(audioTrackFormat, "StreamFormat", audioStreamFormatIDRef, audioStreamFormat);
        }

        FILL_START(audioStreamFormat, audioStreamFormatName)
            FILL_A(audioStreamFormat, audioStreamFormatID, "ID");
            FILL_A(audioStreamFormat, audioStreamFormatName, "Title");
            FILL_A(audioStreamFormat, formatDefinition, "Format");
            FILL_A(audioStreamFormat, typeDefinition, "TypeDefinition");
            LINK(audioStreamFormat, "ChannelFormat", audioChannelFormatIDRef, audioChannelFormat);
            LINK(audioStreamFormat, "PackFormat", audioPackFormatIDRef, audioPackFormat);
            LINK(audioStreamFormat, "TrackFormat", audioTrackFormatIDRef, audioTrackFormat);
        }
    }

    if (!File_Adm_Private->Items[item_audioTrack].Items.empty() && !chna_Streams.empty())
    {
        //One transport per stream of the container, with the channels of this stream, then the channels without stream
        size_t Transport_Pos = 0;
        for (size_t k = 0; k <= chna_StreamIDs.size(); k++) {
            auto IsFound = false;
            for (const auto& Track : Transports_Tracks.front()) {
                const auto i = Track.second;
                if (Tracks[i].Elements[audioTrack_audioTrackUIDRef].empty()) {
                    continue;
                }
                const auto Stream = chna_Streams.find((int32u)Track.first + 1);
                if (k < chna_StreamIDs.size() ? (Stream == chna_Streams.end() || Stream->second.first != chna_StreamIDs[k]) : (Stream != chna_Streams.end())) {
                    continue;
                }
                const auto Transport = "Transport" + to_string(Transport_Pos);
                if (!IsFound) {
                    IsFound = true;
                    Fill(Stream_Audio, 0, Transport.c_str(), "Yes");
                    if (k < chna_StreamIDs.size() && chna_StreamIDs.size() > 1) {
                        Fill(Stream_Audio, 0, (Transport + " StreamID").c_str(), chna_StreamIDs[k]);
                    }
                }
                const auto Index = Stream == chna_Streams.end() ? Track.first : (size_t)(Stream->second.second - 1);
                const auto P = Apply_Init(*this, (Transport + " TrackIndex").c_str(), Index, File_Adm_Private->Items[item_audioTrack], Ztring().From_UTF8(Tracks[i].Attributes[audioTrack_formatDefinition]));
                FILL_E(audioTrack, audioTrackUIDRef, nullptr);
                if (Full)
                    LINK(audioTrack, "TrackUID", audioTrackUIDRef, audioTrackUID);
            }
            if (IsFound) {
                Transport_Pos++;
            }
        }
    }
    else
    {
        for (size_t k = 0; k < Transports_Tracks.size(); k++) {
            const auto Transport = "Transport" + to_string(k);
            Fill(Stream_Audio, 0, Transport.c_str(), "Yes");
            if (Transports.size() == Transports_Tracks.size()) {
                if (Full)
                    Fill(Stream_Audio, 0, (Transport + " ID").c_str(), Transports[k].Attributes[transportTrackFormat_transportID], true, true);
                Fill(Stream_Audio, 0, (Transport + " Title").c_str(), Transports[k].Attributes[transportTrackFormat_transportName], true, true);
            }
            auto IsFound = false;
            for (const auto& Track : Transports_Tracks[k]) {
                const auto i = Track.second;
                if (!Tracks[i].Elements[audioTrack_audioTrackUIDRef].empty() || Tracks[i].IsFromElement) {
                    IsFound = true;
                    const auto P = Apply_Init(*this, (Transport + " TrackIndex").c_str(), Track.first, File_Adm_Private->Items[item_audioTrack], Ztring().From_UTF8(Tracks[i].Attributes[audioTrack_formatDefinition]));
                    FILL_E(audioTrack, audioTrackUIDRef, nullptr);
                    if (Full)
                        LINK(audioTrack, "TrackUID", audioTrackUIDRef, audioTrackUID);
                }
            }
            if (!IsFound) {
                // In the text output, the transport is named with its number ("Transport #1") only when another field of the transport follows
                Fill(Stream_Audio, 0, (Transport + " Pos").c_str(), k);
                Fill_SetOptions(Stream_Audio, 0, (Transport + " Pos").c_str(), "N NIY");
            }
        }
    }

    if (!Full)
        Fill(Stream_Audio, 0, "PartialDisplay", "Yes");
    if (File_Adm_Private->IsPartial)
        Fill(Stream_Audio, 0, "PartialParsing", "Yes");

    // Errors
    #if MEDIAINFO_CONFORMANCE
    auto IsAtmos = File_Adm_Private->IsAtmos;
    if (File_Adm_Private->Items[item_root].Items.empty()) {
        File_Adm_Private->Items[item_root].New(); // e.g. only chna content, checks need a root
    }
    auto& Root = File_Adm_Private->Items[item_root].Items;
    auto& Programmes = File_Adm_Private->Items[item_audioProgramme].Items;
    auto& Contents = File_Adm_Private->Items[item_audioContent].Items;
    auto& Objects = File_Adm_Private->Items[item_audioObject].Items;
    auto& PackFormats = File_Adm_Private->Items[item_audioPackFormat].Items;
    auto& ChannelFormats = File_Adm_Private->Items[item_audioChannelFormat].Items;
    auto& TrackUIDs = File_Adm_Private->Items[item_audioTrackUID].Items;
    auto& TransportTrackFormats = File_Adm_Private->Items[item_transportTrackFormat].Items;
    auto& frameHeaders = File_Adm_Private->Items[item_frameHeader].Items;

    CheckErrors_Elements(File_Adm_Private, item_root);
    if (File_Adm_Private->Version_S != (uint8_t)-1 && frameHeaders.empty()) {
        Root[0].AddError(Error, root_frameHeader, E::Present0, 0);
    }

    set<string> TopLevelObjects;
    set<string> TopLevel_alternativeValueSetIDRefs;
    for (size_t i = 0; i < Contents.size(); i++) {
        auto& Content = Contents[i];
        for (const auto& audioObjectIDRef : Content.Elements[audioContent_audioObjectIDRef]) {
            if (!audioObjectIDRef.empty()) {
                TopLevelObjects.insert(audioObjectIDRef);
            }
        }
    }
    for (size_t i = 0; i < Objects.size(); i++) {
        auto& Object = Objects[i];
        if (TopLevelObjects.find(Object.Attributes[audioObject_audioObjectID]) == TopLevelObjects.end()) {
            continue;
        }
        for (const auto& alternativeValueS : Object.Elements[audioObject_alternativeValueSet]) {
            TopLevel_alternativeValueSetIDRefs.insert(alternativeValueS);
        }
    }

    // Errors - For all
    for (size_t item_Type = 0; item_Type < item_Max; item_Type++) {
        if (item_Type == item_audioTrack) {
            continue; // TODO
        }
        auto& Items = File_Adm_Private->Items[item_Type].Items;
        static const size_t MaxCount_Size = 11;
        for (auto Level : IsAdvSSE_Levels) {
            if (Level) {
                static const int8u MaxCounts[][MaxCount_Size] =
                {
                    { 0, 0,   8,  16,  48,  32,  32,  32, 0, 0 },
                    { 0, 0,  16,  28,  84,  56,  56,  56, 0, 0 },
                };
                Level--;
                if (Level < sizeof(MaxCounts) / sizeof(MaxCounts[0]) && item_Type < sizeof(MaxCounts[0]) / sizeof(MaxCounts[0][0]) && MaxCounts[Level][item_Type] && Items.size() > MaxCounts[Level][item_Type]) {
                    Items[MaxCounts[Level][item_Type]].AddError(Error, Adm_Message(conformance::Adm_ElementCount_MoreThanMaximum, {{"item_Type", MaxCounts[Level][item_Type]}, {"name", CraftName(item_Infos[item_Type].Name)}, {"actual", Items.size()}, {"expected", MaxCounts[Level][item_Type]}}), Source_AdvSSE_1);
                }
            }
        }
        if (IsAtmos) {
            static const int8u MaxCounts[] = { 0, 0, 1, 123, 123, 123, 128, 128, 128, 128 };
            if (item_Type < sizeof(MaxCounts) / sizeof(MaxCounts[0]) && MaxCounts[item_Type] && Items.size() > MaxCounts[item_Type]) {
                Items[MaxCounts[item_Type]].AddError(Error, Adm_Message(conformance::Adm_ElementCount_MoreThanMaximum, {{"item_Type", MaxCounts[item_Type]}, {"name", CraftName(item_Infos[item_Type].Name)}, {"actual", Items.size()}, {"expected", MaxCounts[item_Type]}}), Source_Atmos_1_0);
            }
        }
        if (IsDolbyE) {
            static const int8u MinCounts[] = { 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 2 };
            if (item_Type < sizeof(MinCounts) / sizeof(MinCounts[0]) && MinCounts[item_Type] && !Items.empty() && Items.size() < MinCounts[item_Type]) {
                Items[Items.size() - 1].AddError(Error, Adm_Message(conformance::Adm_ElementCount_LessThanMinimum, {{"item_Type", MinCounts[item_Type] - 1}, {"name", CraftName(item_Infos[item_Type].Name)}, {"actual", Items.size()}, {"expected", MinCounts[item_Type]}}), Source_DolbyE_1_2);
            }
            static const int8u MaxCounts[] = { 0, 0, 4, 4, 4, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 8 };
            if (item_Type < sizeof(MaxCounts) / sizeof(MaxCounts[0]) && MaxCounts[item_Type] && Items.size() > MaxCounts[item_Type]) {
                Items[MaxCounts[item_Type]].AddError(Error, Adm_Message(conformance::Adm_ElementCount_MoreThanMaximum, {{"item_Type", MaxCounts[item_Type]}, {"name", CraftName(item_Infos[item_Type].Name)}, {"actual", Items.size()}, {"expected", MaxCounts[item_Type]}}), Source_DolbyE_1_2);
            }
            if (item_Type == item_audioObject) {
                for (size_t i = 0; i < Items.size(); i++) {
                    auto& Object = Items[i];
                    auto TrackUIDRef_Count = Object.Elements[audioObject_audioTrackUIDRef].size();
                    if (TrackUIDRef_Count <= 1 || TrackUIDRef_Count > 6) {
                        Object.AddError(Error, Adm_Message(conformance::Adm_audioTrackUIDRefCount_NotPermitted, {{"name", CraftName(item_Infos[item_Type].Name)}, {"item_Type", i}, {"actual", TrackUIDRef_Count}}), Source_DolbyE_1_2);
                    }
                }
            }
            if (item_Type == item_transportTrackFormat) {
                for (size_t i = 0; i < Items.size(); i++) {
                    auto& transportTrackFormat = Items[i];
                    auto Track_Count = transportTrackFormat.Elements[transportTrackFormat_audioTrack].size();
                    if (Track_Count <= 1 || Track_Count > 8) {
                        transportTrackFormat.AddError(Error, Adm_Message(conformance::Adm_audioTrackCount_NotPermitted, {{"name", CraftName(item_Infos[item_Type].Name)}, {"item_Type", i}, {"actual", Track_Count}}), Source_DolbyE_1_2);
                    }
                }
            }
            if (item_Type == item_metadataSegment) {
                bool metadataSegmentPerElement[metadataSegment_Element_Max] = {};
                for (size_t i = 0; i < Items.size(); i++) {
                    auto& Item = Items[i];
                    auto ChoiceCount = false;
                    for (size_t j = 0; j < metadataSegment_Element_Max; j++) {
                        auto& Elements = Item.Elements[j];
                        if (!Elements.empty()) {
                            if (ChoiceCount) {
                                Items[0].AddError(Error, Adm_Message(conformance::Adm_metadataSegmentKind_NotPermittedSeveral, {{"name", CraftName(item_Infos[item_metadataSegment].Name)}, {"i", i}}), Source_DolbyE_1_2);
                                break;
                            }
                            ChoiceCount = true;
                            switch (j) {
                            case metadataSegment_encodeParameters:
                            case metadataSegment_ac3Program:
                                if (Elements.size() > 8) {
                                    Items[0].AddError(Error, Adm_Message(conformance::Adm_ElementCount_MoreThan8, {{"item", CraftName(item_Infos[item_metadataSegment].Name)}, {"i", i}, {"name", metadataSegment_Elements[j].Name}, {"actual", Elements.size()}}), Source_DolbyE_1_2);
                                }
                            }
                            if (metadataSegmentPerElement[j]) {
                                Items[0].AddError(Error, Adm_Message(conformance::Adm_metadataSegment_NotPermittedSeveral, {{"name", CraftName(item_Infos[item_metadataSegment].Name)}, {"i", i}}), Source_DolbyE_1_2);
                            }
                            metadataSegmentPerElement[j] = true;
                        }
                    }
                }
                for (size_t j = 0; j < metadataSegment_Element_Max; j++) {
                    if (!metadataSegmentPerElement[j]) {
                        if (Items.empty())
                            Items.resize(1);
                        Items[0].AddError(Error, Adm_Message(conformance::Adm_Item_Missing, {{"item", CraftName(item_Infos[item_metadataSegment].Name)}, {"name", metadataSegment_Elements[j].Name}}), Source_DolbyE_1_2);
                    }
                }
            }
        }
        set<string> PreviousIDs;
        set<string> PreviousIDs_Forbidden;
        for (size_t i = 0; i < Items.size(); i++) {
            auto& Item = Items[i];
            if (item_Infos[item_Type].ID_Pos != (int8u)-1) {
                const auto& ID = Item.Attributes[item_Infos[item_Type].ID_Pos];
                if (PreviousIDs.find(ID) != PreviousIDs.end()) {
                    Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_ID_Duplicate, {{"name", CraftName(item_Infos[item_Type].Name, true)}, {"actual", ID}}));
                }
                else if (PreviousIDs_Forbidden.find(ID) != PreviousIDs_Forbidden.end()) {
                    Item.AddError(Error, item_Type, i, Adm_Message(conformance::Adm_ID_NotPermittedForDirectSpeakers, {{"name", CraftName(item_Infos[item_Type].Name, true)}, {"actual", ID}}), Source_Atmos_1_0);
                }
                else {
                    PreviousIDs.insert(ID);
                    if (IsAtmos && item_Type == item_audioObject && !CheckErrors_ID(File_Adm_Private, ID, item_Infos[item_Type])) {
                        const auto audioTrackUIDRefs_Size = Item.Elements[audioObject_audioTrackUIDRef].size();
                        if (audioTrackUIDRefs_Size) {
                            const auto ID_wwww = ID.substr(3, 4);
                            auto ID_wwww_Int = strtoul(ID_wwww.c_str(), nullptr, 16);
                            auto ID_wwww_Int_Max = ID_wwww_Int + audioTrackUIDRefs_Size;
                            for (; ID_wwww_Int < ID_wwww_Int_Max; ID_wwww_Int++) {
                                PreviousIDs_Forbidden.insert("AO_" + Hex2String(ID_wwww_Int, 4));
                            }
                        }
                    }
                }
                CheckErrors_ID_Additions(File_Adm_Private, (item)item_Type, i);
            }
        }
    }
    for (const auto& label_Info : label_Infos) {
        auto& Items = File_Adm_Private->Items[label_Info.item_Type].Items;
        for (size_t i = 0; i < Items.size(); i++) {
            CheckErrors_formatLabelDefinition(File_Adm_Private, label_Info.item_Type, i, label_Info);
        }
    }
    if (!File_Adm_Private->IsPartial && !File_Adm_Private->Items[item_audioFormatExtended].Items.empty()) {
        for (const auto& IDRef : IDRefs) {
            auto& Items = File_Adm_Private->Items[IDRef.Source_Type].Items;
            for (size_t i = 0; i < Items.size(); i++) {
                CheckErrors_Element_Target(File_Adm_Private, IDRef.Source_Type, i, IDRef.Source_Pos, IDRef.Target_Type);
            }
        }
    }

    // Errors - General
    if (IsAdvSSE) {
        for (auto Version : IsAdvSSE_Versions) {
            if (Version == 1) {
                if (File_Adm_Private->Version != 3 && !File_Adm_Private->Items[item_audioFormatExtended].Items.empty()) {
                    File_Adm_Private->Items[item_audioFormatExtended].Items[0].AddError(Error, Adm_Message(conformance::Adm_version_NotPermitted, Version_Args(File_Adm_Private, {{"path", "audioFormatExtended"}, {"expected", "ITU-R_BS.2076-3"}})), Source_AdvSSE_1);
                }
            }
        }
    }

    // Errors - audioProgramme
    float32 Programme0_duration = 0;
    string Programme0_duration_String;
    for (size_t i = 0; i < Programmes.size(); i++) {
        auto& Programme = Programmes[i];
        const auto& start = Programme.Attributes[audioProgramme_start];
        const auto& end = Programme.Attributes[audioProgramme_end];
        const TimeCode start_TC = start;
        TimeCode end_TC = end;
        float32 duration;
        if (end_TC.IsValid()) {
            if (start_TC.IsValid()) {
                end_TC -= start_TC;
            }
            duration = end_TC.ToSeconds();
            if (!i) {
                Programme0_duration = duration;
                Programme0_duration_String = start_TC.IsValid() && start_TC.ToSeconds() ? end_TC.ToString() : end;
            }
        }
        else {
            duration = 0;
        }
        static const size_t MaxCount_Size = 6;
        for (auto Level : IsAdvSSE_Levels) {
            if (Level) {
                static const int8u MaxCounts[][MaxCount_Size] =
                {
                    {   4,  16,   0,   0,   0,  16 },
                    {   8,  28,   0,   0,   0,  28 },
                };
                Level--;
                if (Level < sizeof(MaxCounts) / sizeof(MaxCounts[0])) {
                    for (size_t j = 0; j < MaxCount_Size; j++) {
                        if (MaxCounts[Level][j]) {
                            auto MaxCount = MaxCounts[Level][j];
                            if (!((int8u)(MaxCount + 1))) {
                            }
                            if (Programme.Elements[j].size() > MaxCount) {
                                const auto ElementName = item_Infos[item_audioProgramme].Element_Infos[j].Name;
                                Programme.AddError(Error, Adm_Message(conformance::Adm_audioProgrammeElementCount_MoreThanMaximum, {{"i", i}, {"name", ElementName}, {"actual", Programme.Elements[j].size()}, {"expected", MaxCount}}), Source_AdvSSE_1);
                            }
                        }
                    }
                }
            }
        }
        if (IsAtmos) {
            if (Container_Duration && duration && (duration <= Container_Duration * 0.998 || duration >= Container_Duration * 1.002)) {
                Programme.AddError(Error, Adm_Message(conformance::Adm_audioProgrammeDuration_MismatchContent, {{"i", i}, {"start", start}, {"end", end}, {"container_duration", Ztring::ToZtring(Container_Duration, 3).To_UTF8()}}), Source_Atmos_1_0);
            }
            if (Programme.Elements[audioProgramme_audioContentIDRef].size() > 123) {
                Programme.AddError(Error, Adm_Message(conformance::Adm_audioContentIDRefCount_MoreThan123, {{"i", i}, {"actual", Programme.Elements[audioProgramme_audioContentIDRef].size()}}), Source_Atmos_1_0);
            }
        }
        if (IsDolbyE) {
            const auto& audioProgrammeID = Programme.Attributes[audioProgramme_audioProgrammeID];
            if (!CheckErrors_ID(File_Adm_Private, audioProgrammeID, item_Infos[item_audioProgramme])) {
                auto audioProgrammeID_wwww = audioProgrammeID.substr(4, 4);
                auto Value = strtoul(audioProgrammeID_wwww.c_str(), nullptr, 16);
                if (Value != 0x1001 + i) {
                    Programme.AddError(Error, Adm_Message(conformance::Adm_audioProgrammeIDwwww_NotPermitted, {{"i", i}, {"actual", audioProgrammeID_wwww}, {"expected", Ztring().From_CC2(0x1001 + i).To_UTF8()}}), Source_DolbyE_1_2);
                }
            }
        }
    }

    // Errors - audioContent
    dialogue_Pos = 0;
    for (size_t i = 0; i < Contents.size(); i++) {
        auto& Content = Contents[i];
        const auto& dialogues = Content.Elements[audioContent_dialogue];
        for (size_t j = 0; j < dialogues.size(); j++) {
            const auto& dialogue = dialogues[j];
            auto& dialogues = File_Adm_Private->Items[item_audioContent].Items[i].Elements[audioContent_dialogue];
            auto dialogues_Copy = dialogues;
            if (IsAtmos) {
                if (dialogue != "2") {
                    Content.AddError(Error, Adm_Message(conformance::Adm_dialogue_NotPermitted, {{"i", i}, {"j", j}, {"actual", dialogue}}), Source_Atmos_1_0);
                }
                auto kind = File_Adm_Private->Items[item_dialogue].Items[dialogue_Pos].Attributes[dialogue_mixedContentKind];
                if (kind != "0") {
                    Content.AddError(Error, Adm_Message(conformance::Adm_mixedContentKind_NotPermitted, {{"i", i}, {"j", j}, {"actual", kind}}), Source_Atmos_1_0);
                }
            }
            dialogue_Pos++;
        }
        static const size_t MaxCount_Size = audioContent_audioContentLabel + 1;
        for (auto Level : IsAdvSSE_Levels) {
            if (Level) {
                static const int8u MaxCounts[][MaxCount_Size] =
                {
                    {  4 },
                    {  8 },
                };
                Level--;
                if (Level < sizeof(MaxCounts) / sizeof(MaxCounts[0])) {
                    for (size_t j = 0; j < MaxCount_Size; j++) {
                        if (MaxCounts[Level][j]) {
                            auto MaxCount = MaxCounts[Level][j];
                            if (!((int8u)(MaxCount + 1))) {
                            }
                            if (Content.Elements[j].size() > MaxCount) {
                                const auto ElementName = item_Infos[item_audioContent].Element_Infos[j].Name;
                                Content.AddError(Error, Adm_Message(conformance::Adm_audioContentElementCount_MoreThanMaximum, {{"i", i}, {"name", ElementName}, {"actual", Content.Elements[j].size()}, {"expected", MaxCount}}), Source_AdvSSE_1);
                            }
                        }
                    }
                }
            }
        }
        if (IsAtmos || IsDolbyE) {
            auto Item_ID = Content.Attributes[audioContent_audioContentID];
            if (!CheckErrors_ID(File_Adm_Private, Item_ID, item_Infos[item_audioContent])) {
                auto Value = strtoul(Item_ID.c_str() + 4, nullptr, 16);
                if (Value != 0x1001 + i) {
                    Content.AddError(Error, Adm_Message(conformance::Adm_audioContentIDwwww_NotPermitted, {{"i", i}, {"actual", Item_ID.substr(4)}, {"expected", Ztring().From_CC2(0x1001 + i).To_UTF8()}}), Source_Atmos_1_0);
                    Content.AddError(Error, Adm_Message(conformance::Adm_audioContentIDwwww_NotPermitted, {{"i", i}, {"actual", Item_ID.substr(4)}, {"expected", Ztring().From_CC2(0x1001 + i).To_UTF8()}}), Source_DolbyE_1_2);
                }
            }
        }
    }

    // Errors - audioObject
    map<string, size_t> audioTrackUID_Used;
    size_t Object_Objects_Count = 0;
    for (size_t i = 0; i < Objects.size(); i++) {
        auto& Object = Objects[i];
        if (IsAtmos) {
            auto Type = GetType(File_Adm_Private, item_audioObject, i);
            const auto& ChannelFormatIDRefs = Object.Elements[audioObject_audioTrackUIDRef];
            if (!ChannelFormatIDRefs.empty()) {
                auto ChannelFormatIDRefs_Size = ChannelFormatIDRefs.size();
                if ((Type == Type_DirectSpeakers && ChannelFormatIDRefs_Size > 10) || (Type == Type_Objects && ChannelFormatIDRefs_Size > 1)) {
                    Object.AddError(Error, Adm_Message(conformance::Adm_audioTrackUIDRefCount_MoreThanMaximum, {{"i", i}, {"actual", ChannelFormatIDRefs_Size}, {"expected", Type == Type_DirectSpeakers ? 10 : 1}}), Source_Atmos_1_0);
                }
            }
        }
        const auto& start = Object.Attributes[audioObject_start];
        const auto& startTime = Object.Attributes[audioObject_startTime];
        const auto RealStart = start.empty() ? &startTime : &start;
        if (!start.empty() && !startTime.empty() && start != startTime) {
            Object.AddError(Warning, Adm_Message(conformance::Adm_startTime_MismatchStart, {{"i", i}}));
        }
        static const size_t MaxCount_Size = audioObject_alternativeValueSet + 1;
        for (auto Level : IsAdvSSE_Levels) {
            if (Level) {
                static const int8u MaxCounts[][MaxCount_Size] =
                {
                    {  0, 16,  0,  4, 15, 12,  0,  0,  0,  0,  0,  8 },
                    {  0, 28,  0,  8, 27, 24,  0,  0,  0,  0,  0, 16 },
                };
                Level--;
                if (Level < sizeof(MaxCounts) / sizeof(MaxCounts[0])) {
                    for (size_t j = 0; j < MaxCount_Size; j++) {
                        if (MaxCounts[Level][j]) {
                            auto MaxCount = MaxCounts[Level][j];
                            if (!((int8u)(MaxCount + 1))) {
                            }
                            if (Object.Elements[j].size() > MaxCount) {
                                const auto ElementName = item_Infos[item_audioObject].Element_Infos[j].Name;
                                Object.AddError(Error, Adm_Message(conformance::Adm_audioObjectElementCount_MoreThanMaximum, {{"i", i}, {"name", ElementName}, {"actual", Object.Elements[j].size()}, {"expected", MaxCount}}), Source_AdvSSE_1);
                            }
                        }
                    }
                }
            }
        }
        if (IsAdvSSE) {
            if (TopLevelObjects.find(Object.Attributes[audioObject_audioObjectID]) == TopLevelObjects.end()) {
                const auto& alternativeValueSets = Object.Elements[audioObject_alternativeValueSet];
                const auto& positionOffsets = Object.Elements[audioObject_positionOffset];
                for (size_t j = 0; j < positionOffsets.size(); j++) {
                    Object.AddError(Error, Adm_Message(conformance::Adm_positionOffset_NotPermittedNotTopLevel, {{"i", i}}), Source_AdvSSE_1);
                }
                for (size_t j = 0; j < alternativeValueSets.size(); j++) {
                    Object.AddError(Error, Adm_Message(conformance::Adm_alternativeValueSet_NotPermittedNotTopLevel, {{"i", i}}), Source_AdvSSE_1);
                }
            }
        }
        if (IsAtmos) {
            if (!Object.Attributes_Present[audioObject_start] && !Object.Attributes_Present[audioObject_startTime]) {
                Object.AddError(Error, Adm_Message(conformance::Adm_audioObjectStart_Missing, {{"i", i}}), Source_Atmos_1_0);
            }
            if (RealStart->empty()) {
            }
            else if (*RealStart != "00:00:00.00000") {
                Object.AddError(Error, Adm_Message(conformance::Adm_audioObjectStart_NotPermitted, {{"i", i}, {"actual", *RealStart}}), Source_Atmos_1_0);
            }
            if (Programme0_duration && Object.Attributes_Present[audioObject_duration]) {
                const auto& duration = Object.Attributes[audioObject_duration];
                const TimeCode duration_TC = Object.Attributes[audioObject_duration];
                if (duration_TC.IsValid()) {
                    const auto& Object_duration = duration_TC.ToSeconds();
                    if (Object_duration && (Object_duration <= Programme0_duration * 0.998 || Object_duration >= Programme0_duration * 1.002)) {
                        Object.AddError(Error, Adm_Message(conformance::Adm_audioObjectDuration_MismatchProgramme, {{"i", i}, {"duration", duration}, {"expected", Programme0_duration_String}}), Source_Atmos_1_0);
                    }
                }
            }
            const auto& interact = Object.Attributes[audioObject_interact];
            if (!interact.empty() && interact != "0") {
                Object.AddError(Error, Adm_Message(conformance::Adm_interact_NotPermitted, {{"i", i}, {"actual", interact}}), Source_Atmos_1_0);
            }
            const auto& disableDucking = Object.Attributes[audioObject_disableDucking];
            if (!disableDucking.empty() && disableDucking != "1") {
                Object.AddError(Error, Adm_Message(conformance::Adm_disableDucking_NotPermitted, {{"i", i}, {"actual", disableDucking}}), Source_Atmos_1_0);
            }
        }
        if (IsDolbyE) {
            const auto& interact = Object.Attributes[audioObject_interact];
            if (!interact.empty() && interact != "0") {
                Object.AddError(Error, Adm_Message(conformance::Adm_interact_NotPermitted, {{"i", i}, {"actual", interact}}), Source_DolbyE_1_2);
            }
        }
        for (const auto& audioPackFormatIDRef : Object.Elements[audioObject_audioPackFormatIDRef]) {
            for (const auto& audioPackFormat : PackFormats) {
                if (audioPackFormat.Attributes[audioChannelFormat_audioChannelFormatID] == audioPackFormatIDRef && (audioPackFormat.Attributes[audioChannelFormat_typeLabel] == "0003" || audioPackFormat.Attributes[audioChannelFormat_typeDefinition] == "Objects")) {
                    Object_Objects_Count++;
                }
            }
        }
        set<string> audioTrackUID_Used_Current;
        for (const auto& audioTrackUIDRef : Object.Elements[audioObject_audioTrackUIDRef]) {
            if (audioTrackUID_Used_Current.find(audioTrackUIDRef) == audioTrackUID_Used_Current.end()) {
                audioTrackUID_Used_Current.insert(audioTrackUIDRef);
                audioTrackUID_Used[audioTrackUIDRef]++;
            }
        }
        if (IsDolbyE) {
            auto Item_ID = Object.Attributes[audioObject_audioObjectID];
            if (!CheckErrors_ID(File_Adm_Private, Item_ID, item_Infos[item_audioObject])) {
                auto Value = strtoul(Item_ID.c_str() + 3, nullptr, 16);
                if (Value != 0x1001 + i) {
                    Object.AddError(Error, Adm_Message(conformance::Adm_audioObjectIDwwww_NotPermitted, {{"i", i}, {"actual", Item_ID.substr(3)}, {"expected", Ztring().From_CC2(0x1001 + i).To_UTF8()}}), Source_DolbyE_1_2);
                }
            }
        }
    }
    if (Object_Objects_Count > 118) {
        Objects[0].AddError(Error, Adm_Message(conformance::Adm_ObjectsAudioObjectCount_MoreThan118, {{"actual", Object_Objects_Count}}), Source_Atmos_1_0);
    }

    // Errors - audioPackFormat
    size_t PackFormat_Objects_Count = 0;
    for (size_t i = 0; i < PackFormats.size(); i++) {
        auto& PackFormat = PackFormats[i];
        auto Type = GetType(File_Adm_Private, item_audioPackFormat, i);
        const auto& ChannelFormatIDRefs = PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef];
        if (IsAtmos) {
            if (!ChannelFormatIDRefs.empty()) {
                auto ChannelFormatIDRefs_Size = ChannelFormatIDRefs.size();
                if ((Type == Type_DirectSpeakers && ChannelFormatIDRefs_Size > 10) || (Type == Type_Objects && ChannelFormatIDRefs_Size > 1)) {
                    PackFormat.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormatIDRefCount_MoreThanMaximum, {{"i", i}, {"actual", ChannelFormatIDRefs_Size}, {"expected", Type == Type_DirectSpeakers ? 10 : 1}}), Source_Atmos_1_0);
                }
                if (Type == Type_DirectSpeakers) {
                    vector<atmos_audioChannelFormatName> List;
                    vector<string> List_Strings;
                    for (const auto& ChannelFormatIDRef : ChannelFormatIDRefs) {
                        for (const auto& ChannelFormat : ChannelFormats) {
                            const auto& ChannelFormatID = ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID];
                            if (ChannelFormatID == ChannelFormatIDRef) {
                                const auto& ChannelFormatName = ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatName];
                                List.push_back(Atmos_audioChannelFormat_Pos(ChannelFormatName));
                                List_Strings.push_back(ChannelFormatName);
                            }
                        }
                    }
                    if (!Atmos_ChannelOrder_Find(List)) {
                        string List_Strings_Flat;
                        for (const auto& Item : List_Strings) {
                            if (!List_Strings_Flat.empty()) {
                                List_Strings_Flat += ' ';
                            }
                            List_Strings_Flat += Item;
                        }
                        PackFormat.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormatIDRefOrder_NotPermitted, {{"i", i}, {"actual", List_Strings_Flat}}), Source_Atmos_1_0);
                    }
                }
            }
        }
        if (Type == Type_Matrix) {
            for (const auto& inputPackFormatIDRef : PackFormat.Elements[audioPackFormat_inputPackFormatIDRef]) {
                set<string> audioChannelFormatIDRefs;
                for (const auto& TrackUID : TrackUIDs) {
                    for (const auto& audioPackFormatIDRef : TrackUID.Elements[audioTrackUID_audioPackFormatIDRef]) {
                        if (audioPackFormatIDRef != inputPackFormatIDRef) {
                            continue;
                        }
                        for (const auto& audioChannelFormatIDRef : TrackUID.Elements[audioTrackUID_audioChannelFormatIDRef]) {
                            audioChannelFormatIDRefs.insert(audioChannelFormatIDRef);
                        }
                    }
                }
                for (const auto& audioChannelFormatIDRef : PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef]) {
                    for (size_t j = 0; j < ChannelFormats.size(); j++) {
                        auto& ChannelFormat = ChannelFormats[j];
                        if (ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID] != audioChannelFormatIDRef || j >= File_Adm_Private->ChannelFormat_Matrix_coefficients.size()) {
                            continue;
                        }
                        const auto& coefficients_List = File_Adm_Private->ChannelFormat_Matrix_coefficients[j];
                        for (size_t k = 0; k < coefficients_List.size(); k++) {
                            const auto& coefficients = coefficients_List[k];
                            for (size_t l = 0; l < coefficients.List.size(); l++) {
                                const auto& coefficient = coefficients.List[l];
                                if (audioChannelFormatIDRefs.find(coefficient) == audioChannelFormatIDRefs.end()) {
                                    ChannelFormat.AddError(Error, Adm_Message(conformance::Adm_coefficient_MissingInInputPackFormat, {{"j", j}, {"block_pos", coefficients.BlockPos}, {"x", 0}, {"l", l}, {"coefficient", coefficient}, {"inputPackFormatIDRef", inputPackFormatIDRef}}), Source_AdvSSE_1);
                                }
                            }
                        }
                    }
                }
            }
            for (const auto& outputPackFormatIDRef : PackFormat.Elements[audioPackFormat_outputPackFormatIDRef]) {
                set<string> audioChannelFormatIDRefs;
                for (const auto& TrackUID : TrackUIDs) {
                    for (const auto& audioPackFormatIDRef : TrackUID.Elements[audioTrackUID_audioPackFormatIDRef]) {
                        if (audioPackFormatIDRef != outputPackFormatIDRef) {
                            continue;
                        }
                        for (const auto& audioChannelFormatIDRef : TrackUID.Elements[audioTrackUID_audioChannelFormatIDRef]) {
                            audioChannelFormatIDRefs.insert(audioChannelFormatIDRef);
                        }
                    }
                }
                bool CommonDefIsInvalid = false;
                if (audioChannelFormatIDRefs.empty() && !CheckErrors_ID(File_Adm_Private, outputPackFormatIDRef, item_Infos[item_audioPackFormat]) && outputPackFormatIDRef.rfind("AP_00010", 0) == 0) {
                    auto Value = strtoul(outputPackFormatIDRef.c_str() + 8, nullptr, 16);
                    audioChannelFormatIDRefs = audioPackFormatID_2_audioChannelFormatIDRef(Value);
                    if (audioChannelFormatIDRefs.empty()) {
                        CommonDefIsInvalid = true;
                    }
                }
                for (const auto& audioChannelFormatIDRef : PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef]) {
                    for (size_t j = 0; j < ChannelFormats.size(); j++) {
                        auto& ChannelFormat = ChannelFormats[j];
                        if (ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID] != audioChannelFormatIDRef || j >= File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs.size()) {
                            continue;
                        }
                        const auto& outputChannelFormatIDRef_List = File_Adm_Private->ChannelFormat_Matrix_outputChannelFormatIDRefs[j];
                        for (size_t k = 0; k < outputChannelFormatIDRef_List.size(); k++) {
                            const auto& outputChannelFormatIDRefs = outputChannelFormatIDRef_List[k];
                            for (size_t l = 0; l < outputChannelFormatIDRefs.List.size(); l++) {
                                const auto& outputChannelFormatIDRef = outputChannelFormatIDRefs.List[l];
                                if (audioChannelFormatIDRefs.find(outputChannelFormatIDRef) == audioChannelFormatIDRefs.end()) {
                                    if (CommonDefIsInvalid) {
                                        ChannelFormat.AddError(Information, Adm_Message(conformance::Adm_outputChannelFormatIDRef_NotExpected, {{"j", j}, {"block_pos", outputChannelFormatIDRefs.BlockPos}, {"x", 0}, {"actual", outputPackFormatIDRef.substr(7)}}));
                                        break;
                                    }
                                    else {
                                        ChannelFormat.AddError(Error, Adm_Message(conformance::Adm_outputChannelFormatIDRef_MissingInOutputPackFormat, {{"j", j}, {"block_pos", outputChannelFormatIDRefs.BlockPos}, {"x", 0}, {"l", l}, {"outputChannelFormatIDRef", outputChannelFormatIDRef}, {"outputPackFormatIDRef", outputPackFormatIDRef}}), Source_AdvSSE_1);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if (Type == Type_Objects) {
            PackFormat_Objects_Count++;
        }
        if (IsAdvSSE) {
            const auto& inputPackFormatIDRefs = PackFormat.Elements[audioPackFormat_inputPackFormatIDRef];
            const auto& outputPackFormatIDRefs = PackFormat.Elements[audioPackFormat_outputPackFormatIDRef];
            if (Type == Type_Matrix) {
                switch (inputPackFormatIDRefs.size()) {
                case 0:
                    PackFormat.AddError(Error, audioPackFormat_inputPackFormatIDRef, E::Present0, 0, Source_AdvSSE_1);
                    break;
                }
                switch (outputPackFormatIDRefs.size()) {
                case 0:
                    PackFormat.AddError(Error, audioPackFormat_outputPackFormatIDRef, E::Present0, 0, Source_AdvSSE_1);
                    break;
                }
                if (!inputPackFormatIDRefs.empty() && !outputPackFormatIDRefs.empty() && inputPackFormatIDRefs[0] == outputPackFormatIDRefs[0]) {
                    PackFormat.AddError(Error, Adm_Message(conformance::Adm_outputPackFormatIDRef_DuplicateOfInput, {{"i", i}}), Source_AdvSSE_1);
                }
                if (!inputPackFormatIDRefs.empty() && !CheckErrors_ID(File_Adm_Private, inputPackFormatIDRefs[0], item_Infos[item_audioPackFormat])) {
                    auto Value = strtoul(inputPackFormatIDRefs[0].c_str() + 3, nullptr, 16);
                    bool IsNotValid = false;
                    if ((Value & 0xFFFFF700) != 0x00010000) {
                        IsNotValid = true;
                    }
                    else {
                        Value -= 0x00010000;
                        if (Value >= 0x800) {
                            Value -= 0x800;
                        }
                        static int8u List[] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x09, 0x0A, 0x0C, 0x0F, 0x10, 0x17, 0x1B, 0x1C, 0x1E, 0x1F };
                        IsNotValid = true;
                        for (auto List_Item : List) {
                            if (List_Item == Value) {
                                IsNotValid = false;
                            }
                        }
                        if (IsNotValid) {
                            PackFormat.AddError(Error, Adm_Message(conformance::Adm_inputPackFormatIDRef_NotPermitted, {{"i", i}, {"inputPackFormatIDRefs", inputPackFormatIDRefs[0]}}), Source_AdvSSE_1);
                        }
                    }
                }
                if (!outputPackFormatIDRefs.empty() && !CheckErrors_ID(File_Adm_Private, outputPackFormatIDRefs[0], item_Infos[item_audioPackFormat])) {
                    auto Value = strtoul(outputPackFormatIDRefs[0].c_str() + 3, nullptr, 16);
                    bool IsNotValid = false;
                    if ((Value & 0xFFFFF700) != 0x00010000) {
                        IsNotValid = true;
                    }
                    else {
                        Value -= 0x00010000;
                        if (Value >= 0x800) {
                            Value -= 0x800;
                        }
                        static int8u List[] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x09, 0x0F, 0x17 };
                        IsNotValid = true;
                        for (auto List_Item : List) {
                            if (List_Item == Value) {
                                IsNotValid = false;
                            }
                        }
                        if (IsNotValid) {
                            PackFormat.AddError(Error, Adm_Message(conformance::Adm_outputPackFormatIDRef_NotPermitted, {{"i", i}, {"outputPackFormatIDRefs", outputPackFormatIDRefs[0]}}), Source_AdvSSE_1);
                        }
                    }
                }
            }
            else {
                switch (inputPackFormatIDRefs.size()) {
                case 1:
                    PackFormat.AddError(Error, audioPackFormat_inputPackFormatIDRef, E::Present1, 0, Source_AdvSSE_1);
                    break;
                }
                switch (outputPackFormatIDRefs.size()) {
                case 1:
                    PackFormat.AddError(Error, audioPackFormat_outputPackFormatIDRef, E::Present1, 0, Source_AdvSSE_1);
                    break;
                }
            }
            if (PackFormat.Attributes[audioPackFormat_typeLabel] == "0003") {
                const auto& ID = PackFormat.Attributes[audioPackFormat_audioPackFormatID];
                bool Found = false;
                for (size_t i = 0; i < Objects.size(); i++) {
                    const auto& Object = Objects[i];
                    const auto& audioChannelFormatIDRefs = Object.Elements[audioObject_audioPackFormatIDRef];
                    for (size_t j = 0; j < audioChannelFormatIDRefs.size(); j++) {
                        const auto& audioChannelFormatIDRef = audioChannelFormatIDRefs[j];
                        if (audioChannelFormatIDRef == ID) {
                            Found = true;
                        }
                    }
                }
                if (!Found) {
                    PackFormat.AddError(Error, Adm_Message(conformance::Adm_audioPackFormat_NotReferenced, {{"i", i}}), Source_AdvSSE_1);
                }
            }
            if (PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef].size() > 24) {
                PackFormat.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormatIDRefCount_MoreThan24, {{"actual", PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef].size()}}), Source_AdvSSE_1);
            }
        }
    }
    if (PackFormat_Objects_Count > 118) {
        PackFormats[0].AddError(Error, Adm_Message(conformance::Adm_ObjectsAudioPackFormatCount_MoreThan118, {{"actual", PackFormat_Objects_Count}}), Source_Atmos_1_0);
    }

    // Errors - audioChannelFormat
    for (size_t i = 0; i < ChannelFormats.size(); i++) {
        auto& ChannelFormat = ChannelFormats[i];
        const auto Type = GetType(File_Adm_Private, item_audioChannelFormat, i);

        if (IsAdvSSE) {
            if (Type == Type_Matrix) {
                auto audioBlockFormat_Size = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].size();
                switch (audioBlockFormat_Size) {
                case 0:
                case 1:
                    break;
                default:
                    ChannelFormat.AddError(Error, audioChannelFormat_audioBlockFormat, E::Present2, (int8u)audioBlockFormat_Size, Source_AdvSSE_1);
                    break;
                }
            }

            const auto& ID = ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatID];
            size_t Found = 0;
            for (size_t i = 0; i < PackFormats.size(); i++) {
                const auto& PackFormat = PackFormats[i];
                const auto& audioChannelFormatIDRefs = PackFormat.Elements[audioPackFormat_audioChannelFormatIDRef];
                for (size_t j = 0; j < audioChannelFormatIDRefs.size(); j++) {
                    const auto& audioChannelFormatIDRef = audioChannelFormatIDRefs[j];
                    if (audioChannelFormatIDRef == ID) {
                        Found++;
                    }
                }
            }
            if (Found != 1) {
                ChannelFormat.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormat_NotPermittedReferenceCount, {{"i", i}, {"count", Found}}), Source_AdvSSE_1);
            }
        }

        if (IsAtmos) {
            atmos_audioChannelFormatName ChannelAssignment;
            if (Type == Type_DirectSpeakers) {
                if (ChannelFormat.Attributes_Present[audioChannelFormat_audioChannelFormatName]) {
                    const auto& ChannelFormatName = ChannelFormat.Attributes[audioChannelFormat_audioChannelFormatName];
                    ChannelAssignment = Atmos_audioChannelFormat_Pos(ChannelFormatName);
                    if (ChannelAssignment == (atmos_audioChannelFormatName)-1) {
                        ChannelFormat.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormatName_NotPermitted, {{"i", i}, {"actual", ChannelFormatName}}), Source_Atmos_1_0);
                    }
                }
                auto BlockFormats_Size = ChannelFormat.Elements[audioChannelFormat_audioBlockFormat].size();
                if (i < File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount.size()) {
                    BlockFormats_Size += File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount[i];
                }
                if (BlockFormats_Size != 1) {
                    ChannelFormat.AddError(Error, Adm_Message(conformance::Adm_audioBlockFormatCount_MoreThan1, {{"i", i}, {"actual", BlockFormats_Size}}), Source_Atmos_1_0);
                }
            }

            if (!ChannelFormat.Elements[audioChannelFormat_frequency].empty()) {
                ChannelFormat.AddError(Warning, Adm_Message(conformance::Adm_frequency_NotRecommended, {{"i", i}}), Source_Atmos_1_0);
            }
        }
    }


    // Errors - audioTrackUID
    for (size_t i = 0; i < TrackUIDs.size(); i++) {
        auto& TrackUID = TrackUIDs[i];

        if (TrackUID.Attributes_Present[audioTrackUID_sampleRate]) {
            const auto& Element = TrackUID.Attributes[audioTrackUID_sampleRate];
            char* End;
            auto Value = strtof(Element.c_str(), &End);
            if ((size_t)(End - Element.c_str()) < Element.size()) {
                TrackUID.AddError(Error, Adm_Message(conformance::Adm_sampleRate_Malformed, {{"i", i}, {"actual", Element}}));
            }
            else if (IsAtmos && Value != 48000 && Value != 96000) {
                TrackUID.AddError(Error, Adm_Message(conformance::Adm_sampleRate_NotPermitted, {{"i", i}, {"actual", Element}}), Source_Atmos_1_0);
            }
        }

        if (TrackUID.Attributes_Present[audioTrackUID_bitDepth]) {
            const auto& Element = TrackUID.Attributes[audioTrackUID_bitDepth];
            char* End;
            auto Value = strtof(Element.c_str(), &End);
            if ((size_t)(End - Element.c_str()) < Element.size()) {
                TrackUID.AddError(Error, Adm_Message(conformance::Adm_bitDepth_Malformed, {{"i", i}, {"actual", Element}}));
            }
            else if (IsAtmos && Value != 24) {
                TrackUID.AddError(Error, Adm_Message(conformance::Adm_bitDepth_NotPermitted, {{"i", i}, {"actual", Element}}), Source_Atmos_1_1);
            }
        }

        if (IsAdvSSE) {
            const auto& UID = TrackUID.Attributes[audioTrackUID_UID];
            auto Found = audioTrackUID_Used.find(UID);
            bool IsNotUsed = Found == audioTrackUID_Used.end();
            if (IsNotUsed) {
                //TrackUID.AddError(Error, ":audioTrackUID" + to_string(i) + ":GeneralCompliance:this audioTrackUID is not used", Source_AdvSSE_1);
            }
            else if (Found->second > 1) {
                TrackUID.AddError(Error, Adm_Message(conformance::Adm_audioTrackUID_NotPermittedUseCount, {{"i", i}, {"count", Found->second}}), Source_AdvSSE_1);
            }
            if (!IsNotUsed) {
                const auto& audioChannelFormatIDRefs = TrackUID.Elements[audioTrackUID_audioChannelFormatIDRef];
                for (size_t j = 0; j < audioChannelFormatIDRefs.size(); j++) {
                    const auto& audioChannelFormatIDRef = audioChannelFormatIDRefs[j];
                    if (!CheckErrors_ID(File_Adm_Private, audioChannelFormatIDRef, item_Infos[item_audioChannelFormat])) {
                        auto audioChannelFormatIDRef_yyyy = audioChannelFormatIDRef.substr(3, 4);
                        auto Value = strtoul(audioChannelFormatIDRef_yyyy.c_str(), nullptr, 16);
                        switch (Value) {
                        case 1:
                        case 3:
                            break;
                        default:
                            TrackUID.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormatIDRefyyyy_NotPermittedEither, {{"i", i}, {"actual", audioChannelFormatIDRef_yyyy}}), Source_AdvSSE_1);
                        }
                        if (audioChannelFormatIDRef[7] == '0') {
                            auto audioChannelFormatIDRef_xxxx = audioChannelFormatIDRef.substr(7, 4);
                            Value = strtoul(audioChannelFormatIDRef_xxxx.c_str(), nullptr, 16);
                            if (Value > 0x0028) {
                                TrackUID.AddError(Information, Adm_Message(conformance::Adm_audioChannelFormatIDRefxxxx_NotExpected, {{"i", i}, {"actual", audioChannelFormatIDRef_xxxx}}));
                            }
                        }
                    }
                }
                const auto& audioPackFormatIDRefs = TrackUID.Elements[audioTrackUID_audioPackFormatIDRef];
                for (size_t j = 0; j < audioPackFormatIDRefs.size(); j++) {
                    const auto& audioPackFormatIDRef = audioPackFormatIDRefs[j];
                    if (!CheckErrors_ID(File_Adm_Private, audioPackFormatIDRef, item_Infos[item_audioPackFormat])) {
                        auto audioPackFormatIDRef_yyyy = audioPackFormatIDRef.substr(3, 4);
                        auto Value = strtoul(audioPackFormatIDRef_yyyy.c_str(), nullptr, 16);
                        switch (Value) {
                        case 1:
                        case 3:
                            break;
                        default:
                            TrackUID.AddError(Error, Adm_Message(conformance::Adm_audioPackFormatIDRefyyyy_NotPermittedEither, {{"i", i}, {"actual", audioPackFormatIDRef_yyyy}}), Source_AdvSSE_1);
                        }
                    }
                }
            }
        }

        if (IsAtmos) {
            auto Item_ID = TrackUID.Attributes[audioTrackUID_UID];
            if (!CheckErrors_ID(File_Adm_Private, Item_ID, item_Infos[item_audioTrackUID])) {
                char* End;
                auto Value = strtoul(Item_ID.c_str() + 8, &End, 16);
                if (Value != 0x00000001 + i) {
                    TrackUID.AddError(Error, Adm_Message(conformance::Adm_UIDvvvvvvvv_NotPermitted, {{"i", i}, {"actual", Item_ID.substr(4)}, {"expected", "0000" + Ztring().From_CC2(0x0001 + i).To_UTF8()}}), Source_Atmos_1_0);
                }
            }
        }

        if (IsDolbyE) {
            const auto& Item_ID = TrackUID.Attributes[audioTrackUID_UID];
            if (!CheckErrors_ID(File_Adm_Private, Item_ID, item_Infos[item_audioTrackUID])) {
                auto Value = strtoul(Item_ID.c_str() + 4, nullptr, 16);
                if (Value != 0x00000001 + i) {
                    TrackUID.AddError(Error, Adm_Message(conformance::Adm_UIDvvvvvvvv_NotPermittedDolbyE, {{"i", i}, {"actual", Item_ID.substr(4)}, {"expected", "0000" + Ztring().From_CC2(0x0001 + i).To_UTF8()}}), Source_DolbyE_1_2);
                }
            }
            const auto& audioChannelFormatIDRefs = TrackUID.Elements[audioTrackUID_audioChannelFormatIDRef];
            for (size_t j = 0; j < audioChannelFormatIDRefs.size(); j++) {
                const auto& audioChannelFormatIDRef = audioChannelFormatIDRefs[j];
                if (!CheckErrors_ID(File_Adm_Private, audioChannelFormatIDRef, item_Infos[item_audioChannelFormat])) {
                    auto audioChannelFormatIDRef_yyyy = audioChannelFormatIDRef.substr(3, 4);
                    auto Value = strtoul(audioChannelFormatIDRef_yyyy.c_str(), nullptr, 16);
                    switch (Value) {
                    case 1: {
                        auto audioChannelFormatIDRef_xxxx = audioChannelFormatIDRef.substr(7, 4);
                        auto Value_xxxx = strtoul(audioChannelFormatIDRef_xxxx.c_str(), nullptr, 16);
                        if (Value_xxxx & 0x0800) {
                            Value_xxxx -= 0x0800;
                        }
                        if (!Value_xxxx || Value_xxxx > 6) {
                            TrackUID.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormatIDRefxxxx_NotPermitted, {{"i", i}, {"actual", audioChannelFormatIDRef_xxxx}}), Source_DolbyE_1_2);
                        }
                        break;
                    }
                    case 3:
                        TrackUID.AddError(Error, Adm_Message(conformance::Adm_audioChannelFormatIDRefyyyy_NotPermitted, {{"i", i}, {"actual", audioChannelFormatIDRef_yyyy}}), Source_DolbyE_1_2);
                        break;
                    }
                }
            }
            const auto& audioPackFormatIDRefs = TrackUID.Elements[audioTrackUID_audioPackFormatIDRef];
            for (size_t j = 0; j < audioPackFormatIDRefs.size(); j++) {
                const auto& audioPackFormatIDRef = audioPackFormatIDRefs[j];
                if (!CheckErrors_ID(File_Adm_Private, audioPackFormatIDRef, item_Infos[item_audioPackFormat])) {
                    auto audioPackFormatIDRef_yyyy = audioPackFormatIDRef.substr(3, 4);
                    auto Value = strtoul(audioPackFormatIDRef_yyyy.c_str(), nullptr, 16);
                    switch (Value) {
                    case 1: {
                        auto audioPackFormatIDRef_xxxx = audioPackFormatIDRef.substr(7, 4);
                        auto Value_xxxx = strtoul(audioPackFormatIDRef_xxxx.c_str(), nullptr, 16);
                        if (Value_xxxx & 0x0800) {
                            Value_xxxx -= 0x0800;
                        }
                        if (Value_xxxx - 2 >= 2) {
                            TrackUID.AddError(Error, Adm_Message(conformance::Adm_audioPackFormatIDRefxxxx_NotPermitted, {{"i", i}, {"actual", audioPackFormatIDRef_xxxx}}), Source_DolbyE_1_2);
                        }
                        break;
                    }
                    case 3:
                        TrackUID.AddError(Error, Adm_Message(conformance::Adm_audioPackFormatIDRefyyyy_NotPermitted, {{"i", i}, {"actual", audioPackFormatIDRef_yyyy}}), Source_DolbyE_1_2);
                        break;
                    }
                }
            }
        }
    }

    // Errors - transportTrackFormat
    for (size_t i = 0; i < TransportTrackFormats.size(); i++) {
        auto& TransportTrackFormat = TransportTrackFormats[i];
        if (TransportTrackFormat.Attributes_Present[transportTrackFormat_numIDs]) {
            const auto& numIDs = TransportTrackFormat.Attributes[transportTrackFormat_numIDs];
            auto numIDs_Int = strtoul(numIDs.c_str(), nullptr, 10);
            if (to_string(numIDs_Int) != numIDs) {
            }
            else if (numIDs_Int > TrackUIDs.size()) {
                TransportTrackFormat.AddError(Error, Adm_Message(conformance::Adm_numIDs_MoreThanAudioTrackUIDCount, {{"i", i}, {"numIDs", numIDs}, {"count", TrackUIDs.size()}}), Source_AdvSSE_1);
            }
        }
    }   

    // Errors - EBU profiles
    const auto IsEbu3392 = Config_AdmProfile.Ebu3392 >= 1 && Config_AdmProfile.Ebu3392 <= sizeof(Ebu3392_Limits) / sizeof(Ebu3392_Limits[0]);
    const auto IsEbu3393 = Config_AdmProfile.Ebu3393 == 1 || IsEbu3393_InFile;
    // Profiles are based on the ADM format, content with errors about the ADM format itself is not compliant with them
    auto HasErrors = [&](source Source) {
        for (size_t t = 0; t < item_Max; t++) {
            for (const auto& Item : File_Adm_Private->Items[t].Items) {
                if (!Item.Errors[Error][Source].empty()) {
                    return true;
                }
            }
        }
        return false;
    };
    const auto CanBeCompliant = !File_Adm_Private->IsPartial && !File_Adm_Private->Items[item_audioFormatExtended].Items.empty() && File_Adm_Private->Version <= Version_Max && !HasErrors(Source_ADM);
    if (IsEbu3392) {
        Ebu_Check(File_Adm_Private, Ebu3392_Limits[Config_AdmProfile.Ebu3392 - 1], Config_AdmProfile.Ebu3392_Types, false, Source_Ebu3392, Container_TrackCount);
        if (CanBeCompliant && !HasErrors(Source_Ebu3392)) {
            auto Name = "urn:ebu:tech:3392:1.0:" + to_string(Config_AdmProfile.Ebu3392);
            if (Config_AdmProfile.Ebu3392_Types) {
                static const char TypeLetters[] = "dmohb"; // Ordered by typeLabel value
                Name += ':';
                for (size_t i = 0; TypeLetters[i]; i++) {
                    if (Config_AdmProfile.Ebu3392_Types & (1 << (i + 1))) {
                        Name += TypeLetters[i];
                    }
                }
            }
            Fill(Stream_General, 0, General_CompliantWith, Name);
        }
    }
    else if (CanBeCompliant && !HasErrors(Source_Ebu3392)) {
        // Not requested, the lowest level the content is compliant with is listed and the messages are not shown
        for (size_t Level = 0; Level < sizeof(Ebu3392_Limits) / sizeof(Ebu3392_Limits[0]); Level++) {
            Ebu_Check(File_Adm_Private, Ebu3392_Limits[Level], 0, false, Source_Ebu3392, Container_TrackCount);
            if (!HasErrors(Source_Ebu3392)) {
                Fill(Stream_General, 0, General_CompliantWith, "urn:ebu:tech:3392:1.0:" + to_string(Level + 1));
                break;
            }
            for (size_t t = 0; t < item_Max; t++) {
                for (auto& Item : File_Adm_Private->Items[t].Items) {
                    Item.Errors[Error][Source_Ebu3392].clear();
                    Item.Errors[Warning][Source_Ebu3392].clear();
                }
            }
        }
    }
    if (IsEbu3393) {
        Ebu_Check(File_Adm_Private, Ebu3393_Limits, 0, true, Source_Ebu3393, Container_TrackCount);
        if (Config_AdmProfile.Ebu3393 == 1 && CanBeCompliant && !HasErrors(Source_Ebu3393)) { // Not listed when only declared by the content, it is already in the ADM profile field
            Fill(Stream_General, 0, General_CompliantWith, "urn:ebu:tech:3393:1.0:1");
        }
    }

    // Errors - Fill
    for (size_t t = 0; t < item_Max; t++) {
        size_t Error_Count_Per_Type[error_Type_Max] = {};
        for (size_t i = 0; i < File_Adm_Private->Items[t].Items.size(); i++) {
            FillErrors(File_Adm_Private, (item)t, i, item_Infos[t].Name, &Errors_Field[0], &Errors_Value[0], &Errors_Data[0], WarningError, &Error_Count_Per_Type[0], IsAdvSSE, IsDolbyE, IsEbu3392, IsEbu3393);
        }
    }

    //Conformance
    for (size_t k = 0; k < error_Type_Max; k++) {
        if (!Errors_Field[k].empty() && File_Adm_Private->Version <= Version_Max) {
            auto FieldPrefix = "Conformance" + string(error_Type_String[k]);
            Fill(StreamKind_Last, StreamPos_Last, FieldPrefix.c_str(), Errors_Field[k].size());
            FieldPrefix += ' ';
            for (size_t i = 0; i < Errors_Field[k].size(); i++) {
                Fill_Conformance_Text(StreamKind_Last, StreamPos_Last, FieldPrefix + Errors_Field[k][i], Errors_Value[k][i], i < Errors_Data[k].size() ? Errors_Data[k][i] : string(), true);
            }
        }
    }
    #endif // MEDIAINFO_CONFORMANCE

    File_Adm_Private->clear();
}

//---------------------------------------------------------------------------
void File_Adm::Streams_Finish()
{
    Streams_Finish_Conformance();
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Adm::FileHeader_Begin()
{
    // File must be fully loaded
    if (!IsSub && Buffer_Size < File_Size)
    {
        if (Buffer_Size && Buffer[0] != '<')
        {
            Reject();
            return false;
        }
    }

    return true;
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
void File_Adm::Read_Buffer_Init()
{
    File_Adm_Private->IsSub = IsSub;
    File_Adm_Private->File_Buffer_Size_Hint_Pointer = Config->File_Buffer_Size_Hint_Pointer_Get();
}

//---------------------------------------------------------------------------
void File_Adm::Read_Buffer_Continue()
{
    if (NeedToJumpToEnd) {
        // There was a jump, trying to resynch
        NeedToJumpToEnd = false;
        static const char* ToSearch = "</audioChannelFormat>";
        const char* Nok = (const char*)Buffer - 1;
        const char* LastPos = Nok;
        while (auto NextPos = strnstr(LastPos + 1, Buffer_Size - ((const int8u*)(LastPos + 1)-Buffer), ToSearch)) {
            LastPos = NextPos;
        }
        if (LastPos == Nok || File_Adm_Private->Resynch("audioFormatExtended")) {
            Buffer_Offset = Buffer_Size;
            ForceFinish();
            return;
        }
        size_t Offset = (const int8u*)LastPos - Buffer + 21; // + length of ToSearch
        Buffer += Offset;
        Buffer_Size -= Offset;
        Read_Buffer_Continue();
        Buffer_Size += Offset;
        Buffer -= Offset;
    }

    auto Result = File_Adm_Private->parse((void*)Buffer, Buffer_Size);
    if (!Status[IsAccepted]) {
        for (const auto& Items : File_Adm_Private->Items) {
            if (!Items.Items.empty()) {
                Accept("ADM");
                break;
            }
        }
    }
    Buffer_Offset = Buffer_Size - File_Adm_Private->Remain();
    if (Buffer_Offset < Buffer_Size) {
        Element_WaitForMoreData();
    }
    if (Status[IsAccepted]) {
        if (!File_Adm_Private->ChannelFormat_BlockFormat_ReduceCount.empty() && !File_Adm_Private->IsPartial && TotalSize > 512 * 1024 * 1024) {
            // Too big, we stop parsing here
            File_Adm_Private->IsPartial = true;
            NeedToJumpToEnd = true;
        }
        if (Result && TotalSize > 16 * 1024 * 1024 && File_Adm_Private->File_Buffer_Size_Hint_Pointer) {
            auto File_Offset_Now = File_Offset + Buffer_Size;
            auto Size = File_Size - File_Offset_Now;
            if (Size > 16 * 1024 * 1024) {
                Size = 16 * 1024 * 1024;
            }
            if (Size >= 64 * 1024) {
                *File_Adm_Private->File_Buffer_Size_Hint_Pointer = Size;
            }
            Element_WaitForMoreData();
        }
    }
}

//***************************************************************************
// In
//***************************************************************************

void File_Adm::chna_Add(int32u Index, const string& TrackUID)
{
    File_Adm_Private->chna_Add(Index, TrackUID);
}

void File_Adm::chna_Stream(int32u Index, const string& StreamID, int32u Channel)
{
    File_Adm_Private->chna_Stream(Index, StreamID, Channel);
}

void* File_Adm::chna_Move()
{
    if (!File_Adm_Private)
        return NULL;
    return &File_Adm_Private->Items[item_audioTrack];
}

void File_Adm::chna_Move(File_Adm* Adm)
{
    if (!Adm)
        return;
    if (!File_Adm_Private)
        File_Adm_Private = new file_adm_private();
    File_Adm_Private->Items[item_audioTrack] = Adm->File_Adm_Private->Items[item_audioTrack];
    File_Adm_Private->chna_Streams = std::move(Adm->File_Adm_Private->chna_Streams);
    File_Adm_Private->OldLocale = std::move(Adm->File_Adm_Private->OldLocale);
}

//***************************************************************************
// Out
//***************************************************************************

bool File_Adm::ID_IsPresent(const string& Element, const string& ID)
{
    const auto List = ID_List(Element);
    return find(List.begin(), List.end(), ID) != List.end();
}

vector<string> File_Adm::ID_List(const string& Element)
{
    vector<string> List;
    if (!File_Adm_Private)
        return List;
    for (size_t i = 0; i < item_Max; i++) {
        const auto& Info = item_Infos[i];
        if (!Info.Name || Info.ID_Pos == (int8u)-1 || Element != string("audio") + Info.Name)
            continue;
        for (const auto& Item : File_Adm_Private->Items[i].Items) {
            if (Info.ID_Pos < Item.Attributes.size())
                List.push_back(Item.Attributes[Info.ID_Pos]);
        }
        break;
    }
    return List;
}

bool File_Adm::audioTrackUID_Get(const string& UID, string& TrackFormatIDRef, string& ChannelFormatIDRef, string& PackFormatIDRef)
{
    if (!File_Adm_Private)
        return false;
    for (const auto& Item : File_Adm_Private->Items[item_audioTrackUID].Items) {
        if (Item.Attributes.size() <= audioTrackUID_UID || Item.Attributes[audioTrackUID_UID] != UID || Item.Elements.size() < audioTrackUID_Element_Max)
            continue;
        const auto First = [&](size_t Element_Pos) {
            const auto& List = Item.Elements[Element_Pos];
            return List.empty() ? string() : List[0];
        };
        TrackFormatIDRef = First(audioTrackUID_audioTrackFormatIDRef);
        ChannelFormatIDRef = First(audioTrackUID_audioChannelFormatIDRef);
        PackFormatIDRef = First(audioTrackUID_audioPackFormatIDRef);
        return true;
    }
    return false;
}

bool File_Adm::audioProgramme_Get(const string& ID, string& Name, string& FirstLabel)
{
    if (!File_Adm_Private)
        return false;
    for (const auto& Item : File_Adm_Private->Items[item_audioProgramme].Items) {
        if (Item.Attributes.size() < audioProgramme_Attribute_Max || Item.Attributes[audioProgramme_audioProgrammeID] != ID || Item.Elements.size() < audioProgramme_Element_Max)
            continue;
        Name = Item.Attributes[audioProgramme_audioProgrammeName];
        const auto& Labels = Item.Elements[audioProgramme_audioProgrammeLabel];
        FirstLabel = Labels.empty() ? string() : Labels[0];
        if (FirstLabel.size() == 1 && !FirstLabel[0])
            FirstLabel.clear(); // Element without value
        return true;
    }
    return false;
}

string File_Adm::FrameType_Get()
{
    if (!File_Adm_Private)
        return {};
    const auto& FrameFormats = File_Adm_Private->Items[item_frameFormat].Items;
    if (FrameFormats.empty() || FrameFormats.back().Attributes.size() <= frameFormat_type)
        return {};
    return FrameFormats.back().Attributes[frameFormat_type];
}

const File_Adm::broadcast_metadata* File_Adm::BroadcastMetadata_Get()
{
    if (!File_Adm_Private)
        return nullptr;
    return &File_Adm_Private->BroadcastMetadata;
}

size_t File_Adm::audioFormatExtended_Count()
{
    if (!File_Adm_Private)
        return 0;
    return File_Adm_Private->Items[item_audioFormatExtended].Items.size();
}

bool File_Adm::audioMXFLookUp_IsPresent()
{
    if (!File_Adm_Private)
        return false;
    for (const auto& Item : File_Adm_Private->Items[item_audioTrackUID].Items) {
        if (Item.Elements.size() > audioTrackUID_audioMXFLookUp && !Item.Elements[audioTrackUID_audioMXFLookUp].empty())
            return true;
    }
    return false;
}

} //NameSpace

#endif //MEDIAINFO_ADM_YES
