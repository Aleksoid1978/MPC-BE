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
#if defined(MEDIAINFO_DCP_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_DcpCpl.h"
#include "MediaInfo/Multiple/File_DcpAm.h"
#if MEDIAINFO_CONFORMANCE && defined(MEDIAINFO_MXF_YES)
#include "MediaInfo/Multiple/File_Mxf.h"
#endif //MEDIAINFO_CONFORMANCE && defined(MEDIAINFO_MXF_YES)
#include "MediaInfo/MediaInfo.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "MediaInfo/Multiple/File__ReferenceFilesHelper.h"
#include "MediaInfo/XmlUtils.h"
#if defined(MEDIAINFO_REFERENCES_YES)
#include "ZenLib/File.h"
#endif //defined(MEDIAINFO_REFERENCES_YES)
#include "ZenLib/FileName.h"
#if MEDIAINFO_CONFORMANCE
#include "ZenLib/Dir.h"
#include "ZenLib/File.h"
#include <functional>
#endif //MEDIAINFO_CONFORMANCE
#include "ThirdParty/tfsxml/tfsxml_tinyxml2.h"
#include <algorithm>
#include <list>
#include <map>
#include <set>
#include <vector>
using namespace tinyxml2;
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
extern string Jpeg2000_Rsiz(int16u Rsiz);
//---------------------------------------------------------------------------

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_DcpCpl::File_DcpCpl()
:File__Analyze()
{
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_DcpCpl;
        StreamIDs_Width[0]=sizeof(size_t)*2;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_DEMUX
        Demux_EventWasSent_Accept_Specific=true;
    #endif //MEDIAINFO_DEMUX

    //PKL
    PKL_Pos = (size_t)-1;
}

//---------------------------------------------------------------------------

#if defined(MEDIAINFO_REFERENCES_YES) || MEDIAINFO_CONFORMANCE
static bool IsSmpteSt2067_2(const char* Ns)
{
    return Ns &&
           (!strcmp(Ns, "http://www.smpte-ra.org/schemas/2067-2/2013") ||
            !strcmp(Ns, "http://www.smpte-ra.org/schemas/2067-2/2014") || //Some muxers use the namespace of a revision draft between the 2013 and 2016 editions
            !strcmp(Ns, "http://www.smpte-ra.org/schemas/2067-2/2016") ||
            !strcmp(Ns, "http://www.smpte-ra.org/ns/2067-2/2020") ||
            !strcmp(Ns, "http://www.smpte-ra.org/schemas/2067-2/XXXX")); //Some muxers use XXXX instead of year

}
#endif //defined(MEDIAINFO_REFERENCES_YES) || MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
//Edition of SMPTE ST 2067-2 or SMPTE ST 2067-3 from the year of its namespace, XXXX (drafts used before the 2013 editions were published) is the 2013 edition, 2014 (revision draft) is between 2013 and 2016
static int Imf_Edition(const string& Ns)
{
    const auto Pos=Ns.find_last_of('/');
    if (Pos==string::npos)
        return 0;
    const auto Year=Ns.substr(Pos+1);
    if (Year=="XXXX")
        return 2013;
    return atoi(Year.c_str());
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------

static bool IsSmpteSt2067_3(const char* Ns)
{
    return Ns &&
           (!strcmp(Ns, "http://www.smpte-ra.org/schemas/2067-3/2013") ||
            !strcmp(Ns, "http://www.smpte-ra.org/schemas/2067-3/2016") ||
            !strcmp(Ns, "http://www.smpte-ra.org/schemas/2067-3/XXXX")); //Some muxers use XXXX instead of year

}

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_REFERENCES_YES) && MEDIAINFO_CONFORMANCE
//Profiles of the Track Files of an IMF Sequence, declared by the Composition Playlist
static string Imf_DeclaredProfiles(const char* Name, const char* NameSpace, const string& ApplicationIds)
{
    if (!NameSpace)
        return {};
    if (IsSmpteSt2067_2(NameSpace))
    {
        //Rules of the 2013 edition which are relaxed in the later ones
        const auto Profile=string(Imf_Edition(NameSpace)==2013?"SMPTE_ST_2067-2,SMPTE_ST_2067-2:2013":"SMPTE_ST_2067-2");
        if (!strcmp(Name, "MainImageSequence"))
        {
            auto Profiles=Profile;
            if (ApplicationIds.find("/2067-21/")!=string::npos) //Application #2E
                Profiles+=",SMPTE_ST_2067-21";
            if (ApplicationIds.find("/2067-50/")!=string::npos) //Application #5
                Profiles+=",SMPTE_ST_2067-50";
            return Profiles;
        }
        static const char* const TrackFileSequences[]=
        {
            "MainAudioSequence",
            "SubtitlesSequence",
            "HearingImpairedCaptionsSequence",
            "VisuallyImpairedTextSequence",
            "CommentarySequence",
            "KaraokeSequence",
            "ForcedNarrativeSequence",
            "AncillaryDataSequence",
        };
        for (const auto TrackFileSequence : TrackFileSequences)
            if (!strcmp(Name, TrackFileSequence))
                return Profile;
        return {};
    }
    struct plugin
    {
        const char* Name;
        const char* NameSpace;
        const char* Profiles;
    };
    static const plugin Plugins[]=
    {
        { "IABSequence",            "http://www.smpte-ra.org/ns/2067-201/", "SMPTE_ST_2067-2,SMPTE_ST_2067-201" },
        { "ISXDSequence",           "http://www.smpte-ra.org/ns/2067-202/", "SMPTE_ST_2067-2,SMPTE_ST_2067-202" },
        { "MGASADMSignalSequence",  "http://www.smpte-ra.org/ns/2067-203/", "SMPTE_ST_2067-2,SMPTE_ST_2067-203" },
        { "ADMAudioSequence",       "http://www.smpte-ra.org/ns/2067-204/", "SMPTE_ST_2067-204" }, //Includes the overall Track File constraints
    };
    for (const auto& Plugin : Plugins)
        if (!strcmp(Name, Plugin.Name) && !strncmp(NameSpace, Plugin.NameSpace, strlen(Plugin.NameSpace)))
            return Plugin.Profiles;
    return {};
}
#endif //defined(MEDIAINFO_REFERENCES_YES) && MEDIAINFO_CONFORMANCE

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_DcpCpl::FileHeader_Begin()
{
    XMLDocument document;
    if (!FileHeader_Begin_XML(document))
       return false;

    XMLElement* Root=document.FirstChildElement();
    const char *NameSpace;

    //Output Profile List (SMPTE ST 2067-100), IMF XML document parsed here for its conformance
    if (Root && !strcmp(LocalName(Root, NameSpace), "OutputProfileList") && NameSpace && !strcmp(NameSpace, "http://www.smpte-ra.org/schemas/2067-100/2014"))
    {
        Accept("DcpCpl");
        Fill(Stream_General, 0, General_Format, "IMF OPL");
        #if MEDIAINFO_CONFORMANCE
            Conformance_OutputProfileList(Root, NameSpace);
        #endif //MEDIAINFO_CONFORMANCE
        Element_Offset=File_Size;
        return true;
    }

    if (!Root || strcmp(LocalName(Root, NameSpace), "CompositionPlaylist") || !NameSpace)
    {
        Reject("DcpCpl");
        return false;
    }

    bool IsDcp=false, IsImf=false;
    if (!strcmp(NameSpace, "http://www.digicine.com/PROTO-ASDCP-CPL-20040511#") ||
        !strcmp(NameSpace, "http://www.smpte-ra.org/schemas/429-7/2006/CPL"))
    {
        IsDcp=true;
    }
    else if (IsSmpteSt2067_3(NameSpace))
    {
        IsImf=true;
    }
    else
    {
        Reject("DcpCpl");
        return false;
    }

    Accept("DcpCpl");
    Fill(Stream_General, 0, General_Format, IsDcp?"DCP CPL":"IMF CPL");
    #if MEDIAINFO_CONFORMANCE
        if (IsImf)
            Conformance_Composition(Root, NameSpace);
    #endif //MEDIAINFO_CONFORMANCE
    #if defined(MEDIAINFO_REFERENCES_YES)
    Config->File_ID_OnlyRoot_Set(false);

    ReferenceFiles_Accept(this, Config);

    vector<size_t> AssetCountPerReel;
    #if MEDIAINFO_CONFORMANCE
        string ApplicationIds; //Application IDs of SMPTE ST 2067-2, for the profiles of the Track Files
        if (IsImf)
            for (XMLElement* Item=Root->FirstChildElement(); Item; Item=Item->NextSiblingElement())
                if (MatchQName(Item, "ExtensionProperties", NameSpace))
                    for (XMLElement* Property=Item->FirstChildElement(); Property; Property=Property->NextSiblingElement())
                    {
                        const char* Property_NameSpace;
                        const char* Property_Name=LocalName(Property, Property_NameSpace);
                        if (IsSmpteSt2067_2(Property_NameSpace) && !strcmp(Property_Name, "ApplicationIdentification") && Property->GetText())
                        {
                            ApplicationIds+=Property->GetText();
                            ApplicationIds+=' ';
                        }
                    }
        string Composition_EditRate; //Edit Rate of the Resources without EditRate element
        if (IsImf)
            for (XMLElement* Item=Root->FirstChildElement(); Item; Item=Item->NextSiblingElement())
                if (MatchQName(Item, "EditRate", NameSpace) && Item->GetText())
                    Composition_EditRate=Item->GetText();
    #endif //MEDIAINFO_CONFORMANCE
                        
    //Parsing main elements
    for (XMLElement* CompositionPlaylist_Item=Root->FirstChildElement(); CompositionPlaylist_Item; CompositionPlaylist_Item=CompositionPlaylist_Item->NextSiblingElement())
    {
        const char* CompositionPlaylist_Item_Value=CompositionPlaylist_Item->Value();
        if (!CompositionPlaylist_Item_Value)
            continue;

        //CompositionTimecode
        if (IsImf && MatchQName(CompositionPlaylist_Item, "CompositionTimecode", NameSpace))
        {
            sequence* Sequence=new sequence;
            Sequence->StreamKind=Stream_Other;
            Sequence->Infos["Type"]=__T("Time code");
            Sequence->Infos["Format"]=__T("CPL TC");
            Sequence->Infos["TimeCode_Stripped"]=__T("Yes");
            bool IsDropFrame=false;

            for (XMLElement* CompositionTimecode_Item=CompositionPlaylist_Item->FirstChildElement(); CompositionTimecode_Item; CompositionTimecode_Item=CompositionTimecode_Item->NextSiblingElement())
            {
                const char* Text=CompositionTimecode_Item->GetText();
                if (!Text)
                    continue;
                const char *CtItemNs, *CtItemName = LocalName(CompositionTimecode_Item, CtItemNs);
                if (!CtItemNs || strcmp(CtItemNs, NameSpace))
                    continue; // item has wrong namespace

                //TimecodeDropFrame
                if (!strcmp(CtItemName, "TimecodeDropFrame"))
                {
                    if (!strcmp(Text, "true") || !strcmp(Text, "1"))
                        IsDropFrame=true;
                }

                //TimecodeRate
                if (!strcmp(CtItemName, "TimecodeRate"))
                    Sequence->Infos["FrameRate"].From_UTF8(Text);

                //TimecodeStartAddress
                if (!strcmp(CtItemName, "TimecodeStartAddress"))
                    Sequence->Infos["TimeCode_FirstFrame"].From_UTF8(Text);
            }

            //Adaptation
            if (IsDropFrame)
            {
                std::map<string, Ztring>::iterator Info=Sequence->Infos.find("TimeCode_FirstFrame");
                if (Info!=Sequence->Infos.end() && Info->second.size()>=11 && Info->second[8]!=__T(';'))
                    Info->second[8]=__T(';');
            }

            Sequence->StreamID=ReferenceFiles->Sequences_Size()+1;
            ReferenceFiles->AddSequence(Sequence);
            AssetCountPerReel.push_back(1); //Counts per reel are aligned with the list of sequences

            Stream_Prepare(Stream_Other);
            Fill(Stream_Other, StreamPos_Last, Other_ID, Sequence->StreamID);
            for (std::map<string, Ztring>::iterator Info=Sequence->Infos.begin(); Info!=Sequence->Infos.end(); ++Info)
                Fill(Stream_Other, StreamPos_Last, Info->first.c_str(), Info->second);
        }

        #if MEDIAINFO_ADVANCED
            //EssenceDescriptorList
            if (IsImf && !strcmp(CompositionPlaylist_Item_Value, "EssenceDescriptorList"))
            {
                for (XMLElement* EssenceDescriptorList_Item=CompositionPlaylist_Item->FirstChildElement(); EssenceDescriptorList_Item; EssenceDescriptorList_Item=EssenceDescriptorList_Item->NextSiblingElement())
                {
                    const char* EssenceDescriptorList_Item_Value=EssenceDescriptorList_Item->Value();
                    if (!EssenceDescriptorList_Item_Value)
                        continue;

                    //TimecodeDropFrame
                    if (!strcmp(EssenceDescriptorList_Item_Value, "EssenceDescriptor"))
                    {
                        string Id;
                        descriptor* Descriptor=new descriptor;

                        for (XMLElement* EssenceDescriptor_Item=EssenceDescriptorList_Item->FirstChildElement(); EssenceDescriptor_Item; EssenceDescriptor_Item=EssenceDescriptor_Item->NextSiblingElement())
                        {
                            const char* EssenceDescriptor_Item_Value=EssenceDescriptor_Item->Value();
                            const char* EssenceDescriptor_Item_Text=EssenceDescriptor_Item->GetText();
                            if (!EssenceDescriptor_Item_Value)
                                continue;
                            const char* EssenceDescriptor_Item_LocalName=LocalName(EssenceDescriptor_Item);

                            //Id
                            if (EssenceDescriptor_Item_Text && !strcmp(EssenceDescriptor_Item_Value, "Id"))
                                Id=EssenceDescriptor_Item_Text;

                            //CDCIDescriptor
                            if (!strcmp(EssenceDescriptor_Item_LocalName, "RGBADescriptor") || !strcmp(EssenceDescriptor_Item_LocalName, "CDCIDescriptor"))
                            {
                                for (XMLElement* Descriptor_Item=EssenceDescriptor_Item->FirstChildElement(); Descriptor_Item; Descriptor_Item=Descriptor_Item->NextSiblingElement())
                                {
                                    const char* Descriptor_Item_Value=Descriptor_Item->Value();
                                    if (!Descriptor_Item_Value)
                                        continue;

                                    //SubDescriptors
                                    if (!strcmp(LocalName(Descriptor_Item), "SubDescriptors"))
                                    {
                                        for (XMLElement* SubDescriptors_Item=Descriptor_Item->FirstChildElement(); SubDescriptors_Item; SubDescriptors_Item=SubDescriptors_Item->NextSiblingElement())
                                        {
                                            const char* SubDescriptors_Item_Value=SubDescriptors_Item->Value();
                                            if (!SubDescriptors_Item_Value)
                                                continue;

                                            descriptor* SubDescriptor=new descriptor;

                                            //JPEG2000PictureSubDescriptor
                                            if (!strcmp(LocalName(SubDescriptors_Item), "JPEG2000PictureSubDescriptor"))
                                            {
                                                for (XMLElement* JPEG2000PictureSubDescriptor_Item=SubDescriptors_Item->FirstChildElement(); JPEG2000PictureSubDescriptor_Item; JPEG2000PictureSubDescriptor_Item=JPEG2000PictureSubDescriptor_Item->NextSiblingElement())
                                                {
                                                    const char* JPEG2000PictureSubDescriptor_Item_Value=JPEG2000PictureSubDescriptor_Item->Value();
                                                    const char* JPEG2000PictureSubDescriptor_Item_Text=JPEG2000PictureSubDescriptor_Item->GetText();
                                                    if (!JPEG2000PictureSubDescriptor_Item_Value || !JPEG2000PictureSubDescriptor_Item_Text)
                                                        continue;

                                                    //Xsiz
                                                    if (!strcmp(LocalName(JPEG2000PictureSubDescriptor_Item), "Rsiz"))
                                                    {
                                                        SubDescriptor->Jpeg2000_Rsiz=(int16u)atoi(JPEG2000PictureSubDescriptor_Item_Text);
                                                    }
                                                }
                                            }

                                            Descriptor->SubDescriptors.push_back(SubDescriptor);
                                        }
                                    }
                                }
                            }
                        }

                        if (!Id.empty())
                        {
                            auto& Existing=EssenceDescriptorList[Id];
                            delete Existing;
                            Existing=Descriptor;
                        }
                        else
                            delete Descriptor; // Can not be associated
                    }
                }
            }
        #endif //MEDIAINFO_ADVANCED

        //ReelList / SegmentList
        if (MatchQName(CompositionPlaylist_Item, IsDcp?"ReelList":"SegmentList", NameSpace))
        {
            for (XMLElement* ReelList_Item=CompositionPlaylist_Item->FirstChildElement(); ReelList_Item; ReelList_Item=ReelList_Item->NextSiblingElement())
            {
                //Reel
                if (MatchQName(ReelList_Item, IsDcp?"Reel":"Segment", NameSpace))
                {
                    size_t AssetCount=0;

                    for (XMLElement* Reel_Item=ReelList_Item->FirstChildElement(); Reel_Item; Reel_Item=Reel_Item->NextSiblingElement())
                    {
                        //AssetList
                        if (MatchQName(Reel_Item, IsDcp?"AssetList":"SequenceList", NameSpace))
                        {
                            for (XMLElement* AssetList_Item=Reel_Item->FirstChildElement(); AssetList_Item; AssetList_Item=AssetList_Item->NextSiblingElement())
                            {
                                const char *AlItemNs, *AlItemName = LocalName(AssetList_Item, AlItemNs);
                                if (!AlItemNs)
                                    continue;
                                //File
                                //if ((IsDcp && (!strcmp(AssetList_Item->Value(), "MainPicture") || !strcmp(AssetList_Item->Value(), "MainSound")))
                                // || (IsImf && (!strcmp(AssetList_Item->Value(), "cc:MainImageSequence") || !strcmp(AssetList_Item->Value(), "cc:MainImage"))))
                                if (strcmp(AlItemName, "MarkerSequence")) //Ignoring MarkerSequence for the moment. TODO: check what to do with MarkerSequence
                                {
                                    sequence* Sequence=new sequence;
                                    Ztring Asset_Id;
                                    #if MEDIAINFO_CONFORMANCE
                                        if (IsImf)
                                        {
                                            //Track Files checked with the profiles of the Sequence, their compliance is mandatory
                                            const auto Profiles=Imf_DeclaredProfiles(AlItemName, AlItemNs, ApplicationIds);
                                            if (!Profiles.empty())
                                                Sequence->Config["File_Mxf_DeclaredProfiles"].From_UTF8(Profiles);
                                            Sequence->ConformanceFromGeneral=true;
                                        }
                                    #endif //MEDIAINFO_CONFORMANCE

                                    if (IsDcp && !strcmp(NameSpace, AlItemNs))
                                    {
                                        if (!strcmp(AlItemName, "MainPicture"))
                                            Sequence->StreamKind=Stream_Video;
                                        else if (!strcmp(AlItemName, "MainSound"))
                                            Sequence->StreamKind=Stream_Audio;
                                        else if (!strcmp(AlItemName, "MainSubtitle"))
                                            Sequence->StreamKind=Stream_Text;
                                    }
                                    else if (IsImf && IsSmpteSt2067_2(AlItemNs))
                                    {
                                        if (!strcmp(AlItemName, "MainImageSequence"))
                                            Sequence->StreamKind=Stream_Video;
                                        else if (!strcmp(AlItemName, "MainAudioSequence"))
                                            Sequence->StreamKind=Stream_Audio;
                                    }

                                    for (XMLElement* File_Item=AssetList_Item->FirstChildElement(); File_Item; File_Item=File_Item->NextSiblingElement())
                                    {
                                        //Id
                                        if (MatchQName(File_Item, "Id", NameSpace) && Asset_Id.empty())
                                            Asset_Id.From_UTF8(File_Item->GetText());

                                        //ResourceList
                                        if (IsImf && MatchQName(File_Item, "ResourceList", NameSpace))
                                        {
                                            for (XMLElement* ResourceList_Item=File_Item->FirstChildElement(); ResourceList_Item; ResourceList_Item=ResourceList_Item->NextSiblingElement())
                                            {
                                                //Resource
                                                if (MatchQName(ResourceList_Item, "Resource", NameSpace))
                                                {
                                                    Ztring Resource_Id;

                                                    resource* Resource=new resource;
                                                    #if MEDIAINFO_CONFORMANCE
                                                        string Resource_EditRate, Resource_IntrinsicDuration;
                                                    #endif //MEDIAINFO_CONFORMANCE
                                                    for (XMLElement* Resource_Item=ResourceList_Item->FirstChildElement(); Resource_Item; Resource_Item=Resource_Item->NextSiblingElement())
                                                    {
                                                        const char* ResText=Resource_Item->GetText();
                                                        if (!ResText)
                                                            continue;
                                                        const char *ResItemNs, *ResItemName = LocalName(Resource_Item, ResItemNs);
                                                        if (!ResItemNs || strcmp(ResItemNs, NameSpace))
                                                            continue; // item has wrong namespace
                                                        #if MEDIAINFO_CONFORMANCE
                                                            if (!strcmp(ResItemName, "EditRate"))
                                                                Resource_EditRate=ResText;
                                                            else if (!strcmp(ResItemName, "IntrinsicDuration"))
                                                                Resource_IntrinsicDuration=ResText;
                                                        #endif //MEDIAINFO_CONFORMANCE

                                                        //EditRate
                                                        if (!strcmp(ResItemName, "EditRate"))
                                                        {
                                                            Resource->EditRate=atof(ResText);
                                                            const char* EditRate2=strchr(ResText, ' ');
                                                            if (EditRate2!=NULL)
                                                            {
                                                                float64 EditRate2f=atof(EditRate2);
                                                                if (EditRate2f)
                                                                    Resource->EditRate/=EditRate2f;
                                                            }
                                                        }

                                                        //EntryPoint
                                                        if (!strcmp(ResItemName, "EntryPoint"))
                                                        {
                                                            Resource->IgnoreEditsBefore=atoi(ResText);
                                                            if (Resource->IgnoreEditsAfter!=(int64u)-1)
                                                                Resource->IgnoreEditsAfter+=Resource->IgnoreEditsBefore;
                                                        }

                                                        //Id
                                                        if (!strcmp(ResItemName, "Id") && Resource_Id.empty())
                                                            Resource_Id.From_UTF8(ResText);

                                                        //SourceDuration
                                                        if (!strcmp(ResItemName, "SourceDuration"))
                                                            Resource->IgnoreEditsAfter=Resource->IgnoreEditsBefore+atoi(ResText);

                                                        #if MEDIAINFO_ADVANCED
                                                            //SourceEncoding
                                                            if (!strcmp(ResItemName, "SourceEncoding"))
                                                                Resource->SourceEncodings.push_back(ResText);
                                                        #endif //MEDIAINFO_ADVANCED

                                                        //TrackFileId
                                                        if (!strcmp(ResItemName, "TrackFileId"))
                                                            Resource->FileNames.push_back(Ztring().From_UTF8(ResText));
                                                    }

                                                    if (Resource->FileNames.empty())
                                                        Resource->FileNames.push_back(Resource_Id);
                                                    #if MEDIAINFO_CONFORMANCE
                                                        if (!Resource->FileNames[0].empty()) //TrackFileId, Edit Rate and IntrinsicDuration of the Resource, for the checks of its Track File
                                                        {
                                                            auto& Value=Resource->Config["File_Mxf_TrackFileId"];
                                                            Value=Resource->FileNames[0];
                                                            auto Rate=Resource_EditRate.empty()?Composition_EditRate:Resource_EditRate;
                                                            replace(Rate.begin(), Rate.end(), '/', ' ');
                                                            if (Rate.find_first_not_of("0123456789 ")==string::npos && !Resource_IntrinsicDuration.empty() && Resource_IntrinsicDuration.find_first_not_of("0123456789")==string::npos)
                                                                Value+=Ztring().From_UTF8(' '+Rate+' '+Resource_IntrinsicDuration);
                                                        }
                                                    #endif //MEDIAINFO_CONFORMANCE
                                                    Sequence->AddResource(Resource);
                                                }
                                            }
                                        }
                                    }

                                    if (Sequence->Resources.empty())
                                    {
                                        resource* Resource=new resource;
                                        Resource->FileNames.push_back(Asset_Id);
                                        Sequence->AddResource(Resource);
                                    }
                                    #if MEDIAINFO_CONFORMANCE
                                        if (IsImf) //Options of the first Resource, the Track File parsed for this Sequence, the next ones are applied to each Resource
                                        {
                                            const auto TrackFileId=Sequence->Resources[0]->Config.find("File_Mxf_TrackFileId");
                                            if (TrackFileId!=Sequence->Resources[0]->Config.end())
                                                Sequence->Config[TrackFileId->first]=TrackFileId->second;
                                        }
                                    #endif //MEDIAINFO_CONFORMANCE
                                    Sequence->StreamID=ReferenceFiles->Sequences_Size()+1;
                                    ReferenceFiles->AddSequence(Sequence);

                                    AssetCount++;
                                }
                            }
                        }
                    }

                    AssetCountPerReel.push_back(AssetCount);
                }
            }
        }
    }

    ReferenceFiles->DetectSameReels(AssetCountPerReel);

    //Getting files names
    Ztring Assetmap_FileName=FileName::FromFolder_Get(File_Name, __T("ASSETMAP.xml"));
    bool IsOk=false;
    if (RelatedFiles_CanBeSearched(File_Name))
    {
        if (File::Exists(Assetmap_FileName))
            IsOk=true;
        else
        {
            Assetmap_FileName=FileName::FromFolder_Get(File_Name, __T("ASSETMAP")); //Old fashion, without ".xml"
            if (File::Exists(Assetmap_FileName))
                IsOk=true;
        }
    }
    if (IsOk)
    {
        MediaInfo_Internal MI;
        MI.Option(__T("File_KeepInfo"), __T("1"));
        Ztring ParseSpeed_Save=MI.Option(__T("ParseSpeed_Get"), __T(""));
        Ztring Demux_Save=MI.Option(__T("Demux_Get"), __T(""));
        MI.Option(__T("ParseSpeed"), __T("0"));
        MI.Option(__T("Demux"), Ztring());
        MI.Option(__T("File_IsReferenced"), __T("1"));
        size_t MiOpenResult=ReferenceFiles->Open_Related(MI, Assetmap_FileName);
        MI.Option(__T("ParseSpeed"), ParseSpeed_Save); //This is a global value, need to reset it. TODO: local value
        MI.Option(__T("Demux"), Demux_Save); //This is a global value, need to reset it. TODO: local value
        if (MiOpenResult
            && (MI.Get(Stream_General, 0, General_Format)==__T("DCP AM")
            || MI.Get(Stream_General, 0, General_Format)==__T("IMF AM")))
        {
            MergeFromAm(((File_DcpAm*)MI.Info)->Streams);
        }
    }

    ReferenceFiles->FilesForStorage=true;

    #if MEDIAINFO_ADVANCED
        for (std::map<string, descriptor*>::iterator EssenceDescriptor = EssenceDescriptorList.begin(); EssenceDescriptor != EssenceDescriptorList.end(); ++EssenceDescriptor)
            for (std::vector<descriptor*>::iterator SubDescriptor = EssenceDescriptor->second->SubDescriptors.begin(); SubDescriptor != EssenceDescriptor->second->SubDescriptors.end(); ++SubDescriptor)
                if ((*SubDescriptor)->Jpeg2000_Rsiz!=(int16u)-1)
                    ReferenceFiles->UpdateMetaDataFromSourceEncoding(EssenceDescriptor->first, "Format_Profile", Jpeg2000_Rsiz((*SubDescriptor)->Jpeg2000_Rsiz));
    #endif //MEDIAINFO_ADVANCED

    #else //MEDIAINFO_REFERENCES_YES
    (void)IsImf;
    #endif //MEDIAINFO_REFERENCES_YES

    //All should be OK...
    Element_Offset=File_Size;
    return true;
}

//***************************************************************************
// Conformance
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
namespace
{

struct cpl_rational
{
    int64u Num=0;
    int64u Den=0;
    bool IsValid() const { return Num && Den; }
    bool operator==(const cpl_rational& Value) const { return Num*Value.Den==Value.Num*Den; } //Values are less than 2^31
    string ToString() const { return to_string(Num)+'/'+to_string(Den); }
};

struct cpl_resource
{
    string Id;
    string SourceEncoding;
    string TrackFileId;
    cpl_rational EditRate;
    int64u IntrinsicDuration=0;
    int64u EntryPoint=0;
    int64u SourceDuration=0;
    int64u RepeatCount=1;
    bool EditRate_IsPresent=false;
    bool IntrinsicDuration_IsPresent=false;
    bool SourceDuration_IsPresent=false;
    bool Hash_IsPresent=false;
    bool HashAlgorithm_IsPresent=false;
    bool IsTrackFile=false;
    bool IsValid=true; //Integer values are valid
    bool Marker_IsPresent=false;
    int64u Marker_Offset_Min=(int64u)-1;
    int64u Marker_Offset_Max=0;
};

struct cpl_sequence
{
    string Name;
    string NameSpace;
    string TrackId;
    bool IsCoreConstraints=false; //Sequence defined by SMPTE ST 2067-2
    bool ResourceList_IsPresent=false;
    vector<cpl_resource> Resources;
};

struct cpl_segment
{
    string Id;
    vector<cpl_sequence> Sequences;
};

//---------------------------------------------------------------------------
string Cpl_Text(const XMLElement* Element)
{
    const char* Text=Element->GetText();
    if (!Text)
        return {};
    string Value(Text);
    const auto Begin=Value.find_first_not_of(" \t\r\n");
    if (Begin==string::npos)
        return {};
    Value.erase(Value.find_last_not_of(" \t\r\n")+1);
    Value.erase(0, Begin);
    return Value;
}

//---------------------------------------------------------------------------
string Cpl_Uuid(const XMLElement* Element)
{
    auto Value=Cpl_Text(Element);
    for (auto& Character : Value)
        if (Character>='A' && Character<='Z')
            Character+='a'-'A';
    return Value;
}

//---------------------------------------------------------------------------
bool Cpl_Integer(const string& Text, int64u& Value)
{
    if (Text.empty() || Text.size()>18 || Text.find_first_not_of("0123456789")!=string::npos)
        return false;
    Value=strtoull(Text.c_str(), nullptr, 10);
    return true;
}

//---------------------------------------------------------------------------
cpl_rational Cpl_Rational(const string& Text)
{
    cpl_rational Value;
    const auto Space=Text.find_first_of(" \t\r\n");
    if (Space==string::npos)
        return Value;
    int64u Num, Den;
    const auto Den_Begin=Text.find_first_not_of(" \t\r\n", Space);
    if (Den_Begin==string::npos || !Cpl_Integer(Text.substr(0, Space), Num) || !Cpl_Integer(Text.substr(Den_Begin), Den) || Num>0x7FFFFFFF || Den>0x7FFFFFFF)
        return Value;
    Value.Num=Num;
    Value.Den=Den;
    return Value;
}

//---------------------------------------------------------------------------
//Text of the first descendant with this local name
string Cpl_Descendant(const XMLElement* Element, const char* Name)
{
    for (const auto* Item=Element->FirstChildElement(); Item; Item=Item->NextSiblingElement())
    {
        if (!strcmp(LocalName(Item), Name))
            return Cpl_Text(Item);
        auto Value=Cpl_Descendant(Item, Name);
        if (!Value.empty())
            return Value;
    }
    return {};
}

//---------------------------------------------------------------------------
//Values of items which shall be constant in the EssenceDescriptors (list of distinct values per item, in order of appearance), Message is the message for the checked EssenceDescriptors
void Cpl_Homogeneous(const set<string>& Ids, const map<string, const XMLElement*>& Elements, const char* const* Names, size_t Names_Size, conformance::id Message, File__Analyze::conformance_errors& Errors)
{
    for (size_t i=0; i<Names_Size; i++)
    {
        vector<string> Values;
        for (const auto& Id : Ids)
        {
            const auto Element=Elements.find(Id);
            if (Element==Elements.end())
                continue;
            const auto Value=Cpl_Descendant(Element->second, Names[i]);
            if (find(Values.begin(), Values.end(), Value)==Values.end())
                Values.push_back(Value);
        }
        if (Values.size()<=1)
            continue;
        string List;
        for (const auto& Value : Values)
            List+=(List.empty()?"":" / ")+(Value.empty()?string("none"):Value);
        Errors.Add(Message, {{"name", Names[i]}, {"actual", List}});
    }
}

//---------------------------------------------------------------------------
//Labels of the sound EssenceDescriptors of a plug-in (MCA items of the soundfield labels)
void Cpl_SoundLabels(const set<string>& Ids, const map<string, const XMLElement*>& Elements, const char* Label_Name, int Kind, File__Analyze::conformance_errors& Errors, File__Analyze::conformance_errors& Warnings) //Kind: 0 IAB, 1 ADM, 2 MGA
{
    for (const auto& Id : Ids)
    {
        const auto Element=Elements.find(Id);
        if (Element==Elements.end())
            continue;
        vector<const XMLElement*> Stack(1, Element->second);
        size_t Labels_Count=0;
        while (!Stack.empty())
        {
            const auto* Item=Stack.back();
            Stack.pop_back();
            for (const auto* Child=Item->FirstChildElement(); Child; Child=Child->NextSiblingElement())
                Stack.push_back(Child);
            if (strcmp(LocalName(Item), Label_Name))
            {
                if (Stack.empty() && Kind==1 && !Labels_Count)
                    Errors.Add(conformance::DcpCpl_AdmEssenceDescriptorLabel_Missing, {{"label", Label_Name}});
                continue;
            }
            Labels_Count++;
            map<string, string> Values;
            for (const auto* Child=Item->FirstChildElement(); Child; Child=Child->NextSiblingElement())
                Values[LocalName(Child)]=Cpl_Text(Child);
            const auto Value=[&](const char* Name) -> const string* {
                const auto Found=Values.find(Name);
                return Found==Values.end()?nullptr:&Found->second;
            };
            if (Kind==2)
            {
                //MGA Soundfield label (SMPTE ST 2067-203, SMPTE ST 2127-10), as for the Track Files
                const auto DictionaryID=Value("MCALabelDictionaryID");
                string DictionaryID_Lower;
                if (DictionaryID)
                    for (auto Character : *DictionaryID)
                        if (Character!='.' && Character!='-')
                            DictionaryID_Lower+=(Character>='A' && Character<='Z')?(char)(Character+'a'-'A'):Character;
                const auto IsMgaSoundfield=DictionaryID_Lower.size()>=32 && !DictionaryID_Lower.compare(DictionaryID_Lower.size()-32, 32, "060e2b340401010d0302022200000000");
                const auto TagSymbol=Value("MCATagSymbol")?*Value("MCATagSymbol"):string();
                const auto TagName=Value("MCATagName");
                if (!DictionaryID)
                    Errors.Add(conformance::DcpCpl_LabelItem_Missing, {{"name", "MCALabelDictionaryID"}, {"label", Label_Name}});
                if (IsMgaSoundfield?TagSymbol!="MGASf":(TagSymbol.rfind("sg", 0) && (DictionaryID || TagSymbol!="MGASf")))
                {
                    if (IsMgaSoundfield)
                        Errors.Add(conformance::DcpCpl_LabelItem_Wrong, {{"name", "MCATagSymbol"}, {"label", Label_Name}, {"actual", TagSymbol}, {"expected", "MGASf"}});
                    else
                        Errors.Add(conformance::DcpCpl_MCATagSymbol_WrongPrefix, {{"label", Label_Name}, {"actual", TagSymbol}});
                }
                if (!TagName)
                    Errors.Add(conformance::DcpCpl_LabelItem_Missing, {{"name", "MCATagName"}, {"label", Label_Name}});
                else if (IsMgaSoundfield && *TagName!="MGA Soundfield")
                    Errors.Add(conformance::DcpCpl_LabelItem_Wrong, {{"name", "MCATagName"}, {"label", Label_Name}, {"actual", *TagName}, {"expected", "MGA Soundfield"}});
            }
            if (!Kind && Value("MCAChannelID"))
                Errors.Add(conformance::DcpCpl_MCAChannelID_Present, {{"label", Label_Name}}); //SMPTE ST 2067-201
            if (Kind==1)
            {
                //ADM Soundfield label (SMPTE ST 2067-204 with SMPTE ST 2131): items present and all with the ADM Soundfield label
                static const char* const Required[]={"MCALabelDictionaryID", "MCATagSymbol", "MCATagName"};
                for (const auto Name : Required)
                    if (!Value(Name))
                        Errors.Add(conformance::DcpCpl_LabelItem_Missing, {{"name", Name}, {"label", Label_Name}});
                const auto DictionaryID=Value("MCALabelDictionaryID");
                string DictionaryID_Lower;
                if (DictionaryID)
                    for (auto Character : *DictionaryID)
                        if (Character!='.' && Character!='-')
                            DictionaryID_Lower+=(Character>='A' && Character<='Z')?(char)(Character+'a'-'A'):Character;
                const auto IsAdmLabel_Dictionary=DictionaryID_Lower.size()>=32 && !DictionaryID_Lower.compare(DictionaryID_Lower.size()-32, 14, "060e2b34040101") && !DictionaryID_Lower.compare(DictionaryID_Lower.size()-16, 16, "0302022300000000");
                const auto IsAdmLabel_Symbol=Value("MCATagSymbol") && *Value("MCATagSymbol")=="ADM";
                const auto IsAdmLabel_Name=Value("MCATagName") && *Value("MCATagName")=="ADM";
                const auto Count=(IsAdmLabel_Dictionary?1:0)+(IsAdmLabel_Symbol?1:0)+(IsAdmLabel_Name?1:0);
                if (Count && Count<3)
                    Errors.Add(conformance::DcpCpl_AdmSoundfieldLabel_WrongPartial, {{"label", Label_Name}, {"actual", Count}});
            }
            static const char* const Recommended[]={"MCATitle", "MCATitleVersion", "MCAContent", "MCAUseClass"};
            for (const auto Name : Recommended)
                if (!Value(Name))
                    Warnings.Add(conformance::DcpCpl_LabelItem_MissingRecommended, {{"name", Name}, {"label", Label_Name}});
        }
    }
}

//---------------------------------------------------------------------------
//Id of this file in the Asset Map next to it (SMPTE ST 429-9 in a Mapped File Set, SMPTE ST 2067-2 7.3.1), empty if not found
string Cpl_AssetMap_Id(const Ztring& File_Name)
{
    if (!RelatedFiles_CanBeSearched(File_Name))
        return {}; //Not searched without file name (e.g. stdin) or in a build which can not open files
    const ZenLib::FileName Name(File_Name);
    auto Directory=Name.Path_Get();
    if (!Directory.empty())
        Directory+=PathSeparator;
    const Ztring AssetMap_Name=Directory+__T("ASSETMAP.xml");
    if (!File::Exists(AssetMap_Name) || File::Size_Get(AssetMap_Name)>0x1000000)
        return {};
    XMLDocument AssetMap;
    if (AssetMap.LoadFile(AssetMap_Name.To_Local().c_str())!=XML_SUCCESS || !AssetMap.FirstChildElement())
        return {};
    const string Base=Ztring(Name.Name_Get()+__T('.')+Name.Extension_Get()).To_UTF8();
    vector<const XMLElement*> Stack(1, AssetMap.FirstChildElement());
    while (!Stack.empty())
    {
        const auto* Item=Stack.back();
        Stack.pop_back();
        if (!strcmp(LocalName(Item), "Asset"))
        {
            string Id, Path;
            vector<const XMLElement*> Asset_Stack(1, Item);
            while (!Asset_Stack.empty())
            {
                const auto* Asset_Item=Asset_Stack.back();
                Asset_Stack.pop_back();
                for (const auto* Child=Asset_Item->FirstChildElement(); Child; Child=Child->NextSiblingElement())
                {
                    if (!strcmp(LocalName(Child), "Id") && Asset_Item==Item)
                        Id=Cpl_Uuid(Child);
                    else if (!strcmp(LocalName(Child), "Path"))
                        Path=Cpl_Text(Child);
                    else
                        Asset_Stack.push_back(Child);
                }
            }
            if (Path==Base)
                return Id;
            continue;
        }
        for (const auto* Child=Item->FirstChildElement(); Child; Child=Child->NextSiblingElement())
            Stack.push_back(Child);
    }
    return {};
}

//---------------------------------------------------------------------------
//UL in a RegXML text (URN, UUID syntax or bare hexadecimal) compared to an expected UL in hexadecimal, ignoring the version byte
bool Cpl_UL_Is(const string& Text, const char* Expected)
{
    string Hex;
    for (auto Character : Text.rfind("urn:smpte:ul:", 0)?(Text.rfind("urn:uuid:", 0)?Text:Text.substr(9)):Text.substr(13))
        if (Character!='.' && Character!='-')
            Hex+=(Character>='A' && Character<='Z')?(char)(Character+'a'-'A'):Character;
    return Hex.size()==32 && !Hex.compare(0, 14, Expected, 14) && !Hex.compare(16, 16, Expected+16, 16);
}

//---------------------------------------------------------------------------
//EssenceDescriptors of the IAB Virtual Tracks with the rules of the File Descriptor of an IAB Track File (SMPTE ST 2067-201)
void Cpl_Iab(const set<string>& Ids, const map<string, const XMLElement*>& Elements, File__Analyze::conformance_errors& Errors)
{
    for (const auto& Id : Ids)
    {
        const auto Element=Elements.find(Id);
        if (Element==Elements.end())
            continue;
        const auto* Descriptor=Element->second;
        if (strcmp(LocalName(Descriptor), "IABEssenceDescriptor"))
        {
            Errors.Add(conformance::DcpCpl_IabEssenceDescriptor_Wrong, {{"actual", LocalName(Descriptor)}});
            continue;
        }
        map<string, string> Values;
        const XMLElement* SubDescriptors=nullptr;
        for (const auto* Item=Descriptor->FirstChildElement(); Item; Item=Item->NextSiblingElement())
        {
            if (!strcmp(LocalName(Item), "SubDescriptors"))
                SubDescriptors=Item;
            else
                Values[LocalName(Item)]=Cpl_Text(Item);
        }
        const auto Value=[&](const char* Name) -> const string* {
            const auto Found=Values.find(Name);
            return Found==Values.end()?nullptr:&Found->second;
        };
        if (!Value("ContainerFormat") || !Cpl_UL_Is(*Value("ContainerFormat"), "060e2b340401010d0d010301021d0101"))
            Errors.Add(conformance::DcpCpl_IabContainerFormat_Wrong, {{"actual", Value("ContainerFormat")?*Value("ContainerFormat"):string("none")}});
        if (!Value("SoundCompression") || !Cpl_UL_Is(*Value("SoundCompression"), "060e2b34040101050e09060400000000"))
            Errors.Add(conformance::DcpCpl_IabSoundCompression_Wrong, {{"actual", Value("SoundCompression")?*Value("SoundCompression"):string("none")}});
        if (!Value("QuantizationBits") || *Value("QuantizationBits")!="24")
            Errors.Add(conformance::DcpCpl_IabQuantizationBits_Wrong, {{"actual", Value("QuantizationBits")?*Value("QuantizationBits"):string("none")}});
        const auto ElectroSpatial=Value("ElectrospatialFormulation")?Value("ElectrospatialFormulation"):Value("ElectroSpatialFormulation");
        if (ElectroSpatial && ElectroSpatial->find_first_not_of("0123456789")==string::npos && *ElectroSpatial!="15")
            Errors.Add(conformance::DcpCpl_IabElectroSpatialFormulation_Wrong, {{"actual", *ElectroSpatial}});
        if (Value("Codec"))
            Errors.Add(conformance::DcpCpl_IabCodec_Present);
        if (!Value("AudioSampleRate"))
            Errors.Add(conformance::DcpCpl_IabAudioSampleRate_Missing);

        //Sub-descriptors
        size_t Labels=0, Others=0;
        if (SubDescriptors)
            for (const auto* SubDescriptor=SubDescriptors->FirstChildElement(); SubDescriptor; SubDescriptor=SubDescriptor->NextSiblingElement())
            {
                const auto Name=LocalName(SubDescriptor);
                if (!strcmp(Name, "AudioChannelLabelSubDescriptor") || !strcmp(Name, "SoundfieldGroupLabelSubDescriptor") || !strcmp(Name, "GroupOfSoundfieldGroupsLabelSubDescriptor"))
                    Others++;
                if (strcmp(Name, "IABSoundfieldLabelSubDescriptor"))
                    continue;
                Labels++;
                map<string, string> Label;
                for (const auto* Item=SubDescriptor->FirstChildElement(); Item; Item=Item->NextSiblingElement())
                    Label[LocalName(Item)]=Cpl_Text(Item);
                const auto DictionaryID=Label.find("MCALabelDictionaryID");
                if (DictionaryID==Label.end() || !Cpl_UL_Is(DictionaryID->second, "060e2b340401010d0302022100000000"))
                    Errors.Add(conformance::DcpCpl_IabMCALabelDictionaryID_Wrong, {{"actual", DictionaryID==Label.end()?string("none"):DictionaryID->second}});
                for (const auto Name_Item : {"MCATagSymbol", "MCATagName"})
                {
                    const auto Item=Label.find(Name_Item);
                    if (Item==Label.end())
                        Errors.Add(conformance::DcpCpl_LabelItem_Missing, {{"name", Name_Item}, {"label", "IABSoundfieldLabelSubDescriptor"}});
                    else if (Item->second!="IAB")
                        Errors.Add(conformance::DcpCpl_LabelItem_Wrong, {{"name", Name_Item}, {"label", "IABSoundfieldLabelSubDescriptor"}, {"actual", Item->second}, {"expected", "IAB"}});
                }
                if ((Label.find("MCAContent")==Label.end())!=(Label.find("MCAUseClass")==Label.end()))
                    Errors.Add(conformance::DcpCpl_IabMCAContentMCAUseClass_MissingOne); //SMPTE ST 377-4
                #if defined(MEDIAINFO_MXF_YES)
                {
                    const auto Content=Label.find("MCAContent");
                    const auto UseClass=Label.find("MCAUseClass");
                    const auto Vocabulary=File_Mxf::Mca_Vocabulary_Check(Content==Label.end()?nullptr:&Content->second, UseClass==Label.end()?nullptr:&UseClass->second); //Set according to SMPTE ST 377-41:2023 if present (SMPTE ST 2067-201:2026 5.10.3)
                    if (Vocabulary&1)
                        Errors.Add(conformance::DcpCpl_IabMCAContent_NotExpected, {{"actual", Content->second}});
                    if (Vocabulary&2)
                        Errors.Add(conformance::DcpCpl_IabMCAUseClass_NotExpected, {{"actual", UseClass->second}});
                    if (Vocabulary&4)
                        Errors.Add(conformance::DcpCpl_IabMCAUseClass_MismatchMCAContent, {{"actual", Content->second+'/'+UseClass->second}});
                }
                #endif //defined(MEDIAINFO_MXF_YES)
            }
        if (Labels!=1)
            Errors.Add(conformance::DcpCpl_IabSoundfieldLabel_WrongCount, {{"actual", Labels}});
        if (Others)
            Errors.Add(conformance::DcpCpl_IabOtherLabel_Present, {{"actual", Others}});
    }
}

//---------------------------------------------------------------------------
int64u Cpl_Gcd(int64u a, int64u b)
{
    while (b)
    {
        const auto Temp=a%b;
        a=b;
        b=Temp;
    }
    return a;
}

//---------------------------------------------------------------------------
//Adds Duration Resource Edit Units to Sum (fraction of Composition Edit Units), returns false if values are too big
bool Cpl_Duration_Add(int64u Duration, const cpl_rational& Resource_EditRate, const cpl_rational& Composition_EditRate, int64u& Sum_Num, int64u& Sum_Den)
{
    auto Num=Composition_EditRate.Num*Resource_EditRate.Den;
    auto Den=Composition_EditRate.Den*Resource_EditRate.Num;
    auto Gcd=Cpl_Gcd(Num, Den);
    Num/=Gcd;
    Den/=Gcd;
    Gcd=Cpl_Gcd(Duration, Den);
    Duration/=Gcd;
    Den/=Gcd;
    if (Duration>>32 || Num>>31 || Den>>31 || Sum_Num>>32)
        return false;
    Num*=Duration; //Duration*Num/Den Composition Edit Units
    if (Num>>32)
        return false;
    const auto Sum_Gcd=Cpl_Gcd(Sum_Den, Den);
    const auto Den_Common=Sum_Den/Sum_Gcd*Den;
    if (Den_Common>>31)
        return false;
    Sum_Num=Sum_Num*(Den_Common/Sum_Den)+Num*(Den_Common/Den);
    Sum_Den=Den_Common;
    Gcd=Cpl_Gcd(Sum_Num, Sum_Den);
    Sum_Num/=Gcd;
    Sum_Den/=Gcd;
    return true;
}

} //Namespace

//---------------------------------------------------------------------------
// Composition Playlist (SMPTE ST 2067-3:2020, SMPTE ST 2067-3:2016 and SMPTE ST 2067-3:2013), Composition constraints of SMPTE ST 2067-2 6 if the Composition Playlist uses the Sequences of SMPTE ST 2067-2 (Application ID values: unknown values as information, values looking like SMPTE ones as warnings),
// ISXD Virtual Tracks (SMPTE ST 2067-202:2023 6), MGA S-ADM Virtual Track Parameter Sets (SMPTE ST 2067-203:2023 6.3.4)
// Not checked: Sequences or Resources with the same Id but not identical, values of the Track Files (Edit Rate, duration, homogeneous audio, identification), content of the EssenceDescriptors against the Applications, MGASADMSoundfieldGroupSelector, signature
void File_DcpCpl::Conformance_Composition(const XMLElement* Root, const char* NameSpace)
{
    conformance_errors Errors, Warnings, Errors_Core, Warnings_Core, Infos_Core, Errors_Isxd, Errors_Mga, Errors_Adm, Warnings_Adm, Errors_Iab, Warnings_Iab;
    cpl_rational EditRate;
    string EditRate_Text;
    bool EditRate_IsPresent=false;
    bool Signer_IsPresent=false;
    bool Signature_IsPresent=false;
    size_t ApplicationIdentification_Count=0;
    map<string, size_t> ApplicationIdentification_OtherNameSpaces; //ApplicationIdentification elements in a namespace which is not the one of an edition of SMPTE ST 2067-2
    map<string, size_t> EssenceDescriptors; //Id, count of references
    set<string> EssenceDescriptors_Duplicates;
    map<string, pair<string, set<string>>> EssenceDescriptors_Content; //Id, name of the descriptor and of its sub-descriptors
    map<string, const XMLElement*> EssenceDescriptors_Element; //Id, File Descriptor in RegXML
    string ApplicationIds;
    struct mga_parameter_set
    {
        string Id;
        string TrackId;
        string OperationalMode;
    };
    vector<mga_parameter_set> Mga_ParameterSets;
    vector<cpl_segment> Segments;
    for (const auto* Item=Root->FirstChildElement(); Item; Item=Item->NextSiblingElement())
    {
        const char* Item_NameSpace;
        const char* Item_Name=LocalName(Item, Item_NameSpace);
        if (!Item_NameSpace)
            continue;
        if (!strcmp(Item_Name, "Signature") && !strcmp(Item_NameSpace, "http://www.w3.org/2000/09/xmldsig#"))
            Signature_IsPresent=true;
        if (strcmp(Item_NameSpace, NameSpace))
            continue;
        if (!strcmp(Item_Name, "EditRate"))
        {
            EditRate_IsPresent=true;
            EditRate_Text=Cpl_Text(Item);
            EditRate=Cpl_Rational(EditRate_Text);
        }
        else if (!strcmp(Item_Name, "Signer"))
            Signer_IsPresent=true;
        else if (!strcmp(Item_Name, "EssenceDescriptorList"))
        {
            for (const auto* Descriptor=Item->FirstChildElement(); Descriptor; Descriptor=Descriptor->NextSiblingElement())
                if (MatchQName(Descriptor, "EssenceDescriptor", NameSpace))
                {
                    string Id;
                    pair<string, set<string>> Content;
                    for (const auto* Descriptor_Item=Descriptor->FirstChildElement(); Descriptor_Item; Descriptor_Item=Descriptor_Item->NextSiblingElement())
                    {
                        if (MatchQName(Descriptor_Item, "Id", NameSpace))
                        {
                            if (Id.empty())
                            {
                                Id=Cpl_Uuid(Descriptor_Item);
                                if (!EssenceDescriptors.emplace(Id, 0).second)
                                    EssenceDescriptors_Duplicates.insert(Id);
                            }
                        }
                        else if (Content.first.empty())
                        {
                            Content.first=LocalName(Descriptor_Item); //File Descriptor (RegXML)
                            if (!Id.empty())
                                EssenceDescriptors_Element.emplace(Id, Descriptor_Item);
                            for (const auto* Descriptor_Property=Descriptor_Item->FirstChildElement(); Descriptor_Property; Descriptor_Property=Descriptor_Property->NextSiblingElement())
                                if (!strcmp(LocalName(Descriptor_Property), "SubDescriptors"))
                                    for (const auto* SubDescriptor=Descriptor_Property->FirstChildElement(); SubDescriptor; SubDescriptor=SubDescriptor->NextSiblingElement())
                                        Content.second.insert(LocalName(SubDescriptor));
                        }
                    }
                    if (!Id.empty())
                        EssenceDescriptors_Content.emplace(Id, Content);
                }
        }
        else if (!strcmp(Item_Name, "ExtensionProperties"))
        {
            for (const auto* Property=Item->FirstChildElement(); Property; Property=Property->NextSiblingElement())
            {
                const char* Property_NameSpace;
                const char* Property_Name=LocalName(Property, Property_NameSpace);
                if (IsSmpteSt2067_2(Property_NameSpace) && !strcmp(Property_Name, "ApplicationIdentification"))
                {
                    ApplicationIdentification_Count++;
                    ApplicationIds+=Cpl_Text(Property)+' ';
                }
                else if (!strcmp(Property_Name, "ApplicationIdentification"))
                    ApplicationIdentification_OtherNameSpaces[Property_NameSpace?Property_NameSpace:"none"]++;
                if (Property_NameSpace && !strncmp(Property_NameSpace, "http://www.smpte-ra.org/ns/2067-203/", 36) && !strcmp(Property_Name, "MGASADMVirtualTrackParameterSet"))
                {
                    Mga_ParameterSets.emplace_back();
                    auto& ParameterSet=Mga_ParameterSets.back();
                    for (const auto* ParameterSet_Item=Property->FirstChildElement(); ParameterSet_Item; ParameterSet_Item=ParameterSet_Item->NextSiblingElement())
                    {
                        const auto ParameterSet_Item_Name=LocalName(ParameterSet_Item);
                        if (!strcmp(ParameterSet_Item_Name, "Id"))
                            ParameterSet.Id=Cpl_Uuid(ParameterSet_Item);
                        else if (!strcmp(ParameterSet_Item_Name, "TrackId"))
                            ParameterSet.TrackId=Cpl_Uuid(ParameterSet_Item);
                        else if (!strcmp(ParameterSet_Item_Name, "MGASADMOperationalMode"))
                            ParameterSet.OperationalMode=Cpl_Text(ParameterSet_Item);
                    }
                }
            }
        }
        else if (!strcmp(Item_Name, "SegmentList"))
        {
            for (const auto* Segment_Element=Item->FirstChildElement(); Segment_Element; Segment_Element=Segment_Element->NextSiblingElement())
            {
                if (!MatchQName(Segment_Element, "Segment", NameSpace))
                    continue;
                Segments.emplace_back();
                auto& Segment=Segments.back();
                for (const auto* Segment_Item=Segment_Element->FirstChildElement(); Segment_Item; Segment_Item=Segment_Item->NextSiblingElement())
                {
                    if (MatchQName(Segment_Item, "Id", NameSpace))
                        Segment.Id=Cpl_Uuid(Segment_Item);
                    if (!MatchQName(Segment_Item, "SequenceList", NameSpace))
                        continue;
                    for (const auto* Sequence_Element=Segment_Item->FirstChildElement(); Sequence_Element; Sequence_Element=Sequence_Element->NextSiblingElement())
                    {
                        const char* Sequence_NameSpace;
                        const char* Sequence_Name=LocalName(Sequence_Element, Sequence_NameSpace);
                        Segment.Sequences.emplace_back();
                        auto& Sequence=Segment.Sequences.back();
                        Sequence.Name=Sequence_Name;
                        if (Sequence_NameSpace)
                            Sequence.NameSpace=Sequence_NameSpace;
                        Sequence.IsCoreConstraints=IsSmpteSt2067_2(Sequence_NameSpace);
                        for (const auto* Sequence_Item=Sequence_Element->FirstChildElement(); Sequence_Item; Sequence_Item=Sequence_Item->NextSiblingElement())
                        {
                            if (MatchQName(Sequence_Item, "TrackId", NameSpace))
                                Sequence.TrackId=Cpl_Uuid(Sequence_Item);
                            if (!MatchQName(Sequence_Item, "ResourceList", NameSpace))
                                continue;
                            Sequence.ResourceList_IsPresent=true;
                            for (const auto* Resource_Element=Sequence_Item->FirstChildElement(); Resource_Element; Resource_Element=Resource_Element->NextSiblingElement())
                            {
                                if (!MatchQName(Resource_Element, "Resource", NameSpace))
                                    continue;
                                Sequence.Resources.emplace_back();
                                auto& Resource=Sequence.Resources.back();
                                const char* Type=Resource_Element->Attribute("xsi:type");
                                if (Type && strstr(Type, "TrackFileResourceType"))
                                    Resource.IsTrackFile=true;
                                for (const auto* Resource_Item=Resource_Element->FirstChildElement(); Resource_Item; Resource_Item=Resource_Item->NextSiblingElement())
                                {
                                    const char* Resource_Item_NameSpace;
                                    const char* Resource_Item_Name=LocalName(Resource_Item, Resource_Item_NameSpace);
                                    if (!Resource_Item_NameSpace || strcmp(Resource_Item_NameSpace, NameSpace))
                                        continue;
                                    if (!strcmp(Resource_Item_Name, "Id"))
                                        Resource.Id=Cpl_Uuid(Resource_Item);
                                    else if (!strcmp(Resource_Item_Name, "EditRate"))
                                    {
                                        Resource.EditRate_IsPresent=true;
                                        Resource.EditRate=Cpl_Rational(Cpl_Text(Resource_Item));
                                        if (!Resource.EditRate.IsValid())
                                            Errors.Add(conformance::DcpCpl_ResourceEditRate_Malformed, {{"actual", Cpl_Text(Resource_Item)}});
                                    }
                                    else if (!strcmp(Resource_Item_Name, "IntrinsicDuration"))
                                    {
                                        Resource.IntrinsicDuration_IsPresent=true;
                                        if (!Cpl_Integer(Cpl_Text(Resource_Item), Resource.IntrinsicDuration))
                                            Resource.IsValid=false;
                                    }
                                    else if (!strcmp(Resource_Item_Name, "EntryPoint"))
                                    {
                                        if (!Cpl_Integer(Cpl_Text(Resource_Item), Resource.EntryPoint))
                                            Resource.IsValid=false;
                                    }
                                    else if (!strcmp(Resource_Item_Name, "SourceDuration"))
                                    {
                                        Resource.SourceDuration_IsPresent=true;
                                        if (!Cpl_Integer(Cpl_Text(Resource_Item), Resource.SourceDuration))
                                            Resource.IsValid=false;
                                    }
                                    else if (!strcmp(Resource_Item_Name, "RepeatCount"))
                                    {
                                        if (!Cpl_Integer(Cpl_Text(Resource_Item), Resource.RepeatCount) || !Resource.RepeatCount)
                                            Resource.IsValid=false;
                                    }
                                    else if (!strcmp(Resource_Item_Name, "SourceEncoding"))
                                    {
                                        Resource.SourceEncoding=Cpl_Uuid(Resource_Item);
                                        Resource.IsTrackFile=true;
                                    }
                                    else if (!strcmp(Resource_Item_Name, "TrackFileId"))
                                    {
                                        Resource.TrackFileId=Cpl_Uuid(Resource_Item);
                                        Resource.IsTrackFile=true;
                                    }
                                    else if (!strcmp(Resource_Item_Name, "Hash"))
                                        Resource.Hash_IsPresent=true;
                                    else if (!strcmp(Resource_Item_Name, "HashAlgorithm"))
                                        Resource.HashAlgorithm_IsPresent=true;
                                    else if (!strcmp(Resource_Item_Name, "Marker"))
                                    {
                                        Resource.Marker_IsPresent=true;
                                        for (const auto* Marker_Item=Resource_Item->FirstChildElement(); Marker_Item; Marker_Item=Marker_Item->NextSiblingElement())
                                        {
                                            int64u Offset;
                                            if (MatchQName(Marker_Item, "Offset", NameSpace) && Cpl_Integer(Cpl_Text(Marker_Item), Offset))
                                            {
                                                if (Resource.Marker_Offset_Max<Offset)
                                                    Resource.Marker_Offset_Max=Offset;
                                                if (Resource.Marker_Offset_Min>Offset)
                                                    Resource.Marker_Offset_Min=Offset;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    //Id against the Asset Map
    for (const auto* Item=Root->FirstChildElement(); Item; Item=Item->NextSiblingElement())
        if (MatchQName(Item, "Id", NameSpace))
        {
            const auto Id=Cpl_Uuid(Item);
            const auto Id_AssetMap=Cpl_AssetMap_Id(File_Name);
            if (!Id_AssetMap.empty() && Id_AssetMap!=Id)
                Errors.Add(conformance::DcpCpl_Id_MismatchAssetMap, {{"actual", Id}, {"expected", Id_AssetMap}});
            break;
        }

    //Sequence of the XML Schema (SMPTE ST 2067-3)
    {
        static const char* const Root_Items[]={"Id", "?Annotation", "IssueDate", "?Issuer", "?Creator", "?ContentOriginator", "ContentTitle", "?ContentKind", "?ContentVersionList", "?EssenceDescriptorList", "?CompositionTimecode", "EditRate", "?TotalRunningTime", "?LocaleList", "?ExtensionProperties", "SegmentList", "?Signer"}; //Same in all editions, Signature is in another namespace
        vector<xml_sequence_error> Schema_Errors;
        Xml_Sequence_Check(Root, NameSpace, Root_Items, sizeof(Root_Items)/sizeof(*Root_Items), Schema_Errors);
        static const conformance::id Schema_Ids[]={conformance::DcpCpl_Element_NotExpected, conformance::DcpCpl_Element_WrongPosition, conformance::DcpCpl_Element_Missing}; //In the order of xml_sequence_problem
        for (const auto& Error : Schema_Errors)
            Errors.Add(Schema_Ids[Error.Problem], {{"name", Error.Name}, {"parent", "CompositionPlaylist"}});
    }

    //Composition (6.1)
    if (!EditRate_IsPresent)
        Errors.Add(conformance::DcpCpl_EditRate_Missing);
    else if (!EditRate.IsValid())
        Errors.Add(conformance::DcpCpl_EditRate_Malformed, {{"actual", EditRate_Text}});
    for (const auto& Id : EssenceDescriptors_Duplicates)
        Errors.Add(conformance::DcpCpl_EssenceDescriptorId_Duplicate, {{"actual", Id}});
    if (Signer_IsPresent && !Signature_IsPresent)
        Errors.Add(conformance::DcpCpl_Signature_Missing);
    if (!Signer_IsPresent && Signature_IsPresent)
        Errors.Add(conformance::DcpCpl_Signer_Missing);

    //Segments (6.9, 7.2), Sequences (6.10, 7.3), Resources (6.11, 6.12, 7.4)
    bool IsCoreConstraints=ApplicationIdentification_Count!=0;
    bool Core_Is2020=false, Core_IsBefore2020=false; //Editions of the Core Constraints used by the Sequences
    const auto Hash_IsChecked=Imf_Edition(NameSpace)!=2013; //No HashAlgorithm element in SMPTE ST 2067-3:2013
    set<string> Segment_Ids;
    map<string, size_t> TrackIds; //TrackId, count of Segments
    set<string> MainImage_TrackIds;
    set<string> MainImage_EssenceDescriptors;
    set<string> MainAudio_TrackIds;
    set<string> MainAudio_EssenceDescriptors;
    set<string> Adm_EssenceDescriptors, Iab_EssenceDescriptors, Mga_EssenceDescriptors;
    map<string, set<string>> Adm_EssenceDescriptors_PerTrack, Iab_EssenceDescriptors_PerTrack, Isxd_EssenceDescriptors_PerTrack;
    set<string> Mga_TrackIds;
    for (const auto& Segment : Segments)
    {
        if (!Segment.Id.empty() && !Segment_Ids.insert(Segment.Id).second)
            Errors.Add(conformance::DcpCpl_SegmentId_Duplicate, {{"actual", Segment.Id}});
        set<string> Segment_TrackIds;
        bool Segment_Duration_IsKnown=EditRate.IsValid();
        vector<string> Segment_Durations;
        int64u Segment_Duration=(int64u)-1;
        for (const auto& Sequence : Segment.Sequences)
        {
            if (Sequence.IsCoreConstraints)
            {
                IsCoreConstraints=true;
                if (Imf_Edition(Sequence.NameSpace)<2020)
                    Core_IsBefore2020=true;
                else
                    Core_Is2020=true;
                if (Sequence.Name=="MainAudioSequence" && !Sequence.TrackId.empty())
                    MainAudio_TrackIds.insert(Sequence.TrackId);
            }
            if (!Sequence.IsCoreConstraints && (!Sequence.NameSpace.rfind("http://www.smpte-ra.org/schemas/2067-2/", 0) || !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-2/", 0)))
                Errors.Add(conformance::DcpCpl_SequenceNamespace_Wrong, {{"actual", Sequence.NameSpace}});
            const auto IsIsxd=Sequence.Name=="ISXDSequence" && !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-202/", 0);
            const auto IsAdm=Sequence.Name=="ADMAudioSequence" && !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-204/", 0);
            const auto IsIab=Sequence.Name=="IABSequence" && !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-201/", 0);
            if (Sequence.Name=="MGASADMSignalSequence" && !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-203/", 0) && !Sequence.TrackId.empty())
                Mga_TrackIds.insert(Sequence.TrackId);
            if (Sequence.TrackId.empty())
                Errors.Add(conformance::DcpCpl_TrackId_Missing);
            else if (!Segment_TrackIds.insert(Sequence.TrackId).second)
                Errors.Add(conformance::DcpCpl_TrackId_Duplicate, {{"actual", Sequence.TrackId}});
            if (!Sequence.ResourceList_IsPresent)
                Errors.Add(conformance::DcpCpl_ResourceList_Missing);
            else if (Sequence.Resources.empty())
                Errors.Add(conformance::DcpCpl_ResourceList_Empty);
            const auto IsMainImage=Sequence.IsCoreConstraints && Sequence.Name=="MainImageSequence";
            if (IsMainImage && !Sequence.TrackId.empty())
                MainImage_TrackIds.insert(Sequence.TrackId);
            int64u Duration_Num=0, Duration_Den=1;
            auto Duration_IsKnown=EditRate.IsValid();
            for (const auto& Resource : Sequence.Resources)
            {
                if (!Resource.IsValid)
                    Errors.Add(conformance::DcpCpl_ResourceInteger_Malformed);
                if (!Resource.IntrinsicDuration_IsPresent)
                    Errors.Add(conformance::DcpCpl_IntrinsicDuration_Missing);
                else if (Resource.IsValid && Resource.EntryPoint>Resource.IntrinsicDuration)
                    Errors.Add(conformance::DcpCpl_EntryPoint_MoreThanIntrinsicDuration, {{"actual", Resource.EntryPoint}, {"expected", Resource.IntrinsicDuration}});
                else if (Resource.IsValid && Resource.SourceDuration_IsPresent && Resource.SourceDuration>Resource.IntrinsicDuration-Resource.EntryPoint)
                    Errors.Add(conformance::DcpCpl_SourceDuration_MoreThanAvailable, {{"actual", Resource.SourceDuration}, {"expected", Resource.IntrinsicDuration-Resource.EntryPoint}});
                if (Resource.IsTrackFile)
                {
                    if (Resource.SourceEncoding.empty())
                        Errors.Add(conformance::DcpCpl_SourceEncoding_Missing);
                    else
                    {
                        const auto EssenceDescriptor=EssenceDescriptors.find(Resource.SourceEncoding);
                        if (EssenceDescriptor==EssenceDescriptors.end())
                            Errors.Add(conformance::DcpCpl_SourceEncoding_Mismatch, {{"actual", Resource.SourceEncoding}});
                        else
                        {
                            EssenceDescriptor->second++;
                            if (IsIsxd)
                            {
                                Isxd_EssenceDescriptors_PerTrack[Sequence.TrackId].insert(Resource.SourceEncoding);
                                const auto& Content=EssenceDescriptors_Content[Resource.SourceEncoding];
                                if (Content.first!="ISXDDataEssenceDescriptor")
                                    Errors_Isxd.Add(conformance::DcpCpl_IsxdEssenceDescriptor_Wrong, {{"actual", Content.first.empty()?string("none"):Content.first}});
                                else if (Content.second.find("ContainerConstraintsSubDescriptor")==Content.second.end())
                                    Errors_Isxd.Add(conformance::DcpCpl_IsxdContainerConstraintsSubDescriptor_Missing);
                            }
                        }
                    }
                    if (Resource.TrackFileId.empty())
                        Errors.Add(conformance::DcpCpl_TrackFileId_Missing);
                    if (Hash_IsChecked && Resource.Hash_IsPresent && !Resource.HashAlgorithm_IsPresent)
                        Errors.Add(conformance::DcpCpl_HashAlgorithm_Missing);
                    if (Hash_IsChecked && !Resource.Hash_IsPresent && Resource.HashAlgorithm_IsPresent)
                        Errors.Add(conformance::DcpCpl_HashAlgorithm_PresentWithoutHash);
                }
                if (Resource.Marker_IsPresent && Resource.IsValid && Resource.IntrinsicDuration_IsPresent && Resource.IntrinsicDuration<Resource.Marker_Offset_Max)
                    Errors.Add(conformance::DcpCpl_IntrinsicDuration_LessThanMarkerOffset, {{"actual", Resource.IntrinsicDuration}, {"expected", Resource.Marker_Offset_Max}});
                else if (Resource.Marker_IsPresent && Resource.IsValid && Resource.IntrinsicDuration_IsPresent && Resource.EntryPoint<=Resource.IntrinsicDuration && Resource.Marker_Offset_Min!=(int64u)-1)
                {
                    //Playable region (SMPTE ST 2067-3 4.12, 6.11.4, 6.11.5): a Marker outside is not reproduced
                    const auto SourceDuration=Resource.SourceDuration_IsPresent?Resource.SourceDuration:(Resource.IntrinsicDuration-Resource.EntryPoint);
                    const auto Offset=Resource.Marker_Offset_Min<Resource.EntryPoint?Resource.Marker_Offset_Min:Resource.Marker_Offset_Max;
                    if (Offset<Resource.EntryPoint || Offset-Resource.EntryPoint>=SourceDuration)
                    {
                        if (SourceDuration)
                            Warnings.Add(conformance::DcpCpl_MarkerOffset_WrongOutsidePlayableRegion, {{"actual", Offset}, {"expected_min", Resource.EntryPoint}, {"expected_max", Resource.EntryPoint+SourceDuration-1}});
                        else
                            Warnings.Add(conformance::DcpCpl_MarkerOffset_WrongEmptyPlayableRegion, {{"actual", Offset}});
                    }
                }
                if (IsMainImage && !Resource.SourceEncoding.empty())
                    MainImage_EssenceDescriptors.insert(Resource.SourceEncoding);
                if (Sequence.IsCoreConstraints && Sequence.Name=="MainAudioSequence" && !Resource.SourceEncoding.empty())
                    MainAudio_EssenceDescriptors.insert(Resource.SourceEncoding);
                if (!Resource.SourceEncoding.empty() && IsAdm)
                {
                    Adm_EssenceDescriptors.insert(Resource.SourceEncoding);
                    Adm_EssenceDescriptors_PerTrack[Sequence.TrackId].insert(Resource.SourceEncoding);
                }
                if (!Resource.SourceEncoding.empty() && Sequence.Name=="IABSequence" && !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-201/", 0))
                {
                    Iab_EssenceDescriptors.insert(Resource.SourceEncoding);
                    Iab_EssenceDescriptors_PerTrack[Sequence.TrackId].insert(Resource.SourceEncoding);
                }
                if (!Resource.SourceEncoding.empty() && Sequence.Name=="MGASADMSignalSequence" && !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-203/", 0))
                    Mga_EssenceDescriptors.insert(Resource.SourceEncoding);
                const auto& Resource_EditRate=Resource.EditRate_IsPresent?Resource.EditRate:EditRate;
                const auto IsMga=Sequence.Name=="MGASADMSignalSequence" && !Sequence.NameSpace.rfind("http://www.smpte-ra.org/ns/2067-203/", 0);
                if (IsMga || IsAdm)
                {
                    //Audio sampling rate of the MGA Sound Essence Descriptor (SMPTE ST 2067-203) or of the Wave Audio Essence Descriptor of an ADM Audio Track File (SMPTE ST 2067-204 5.1: SMPTE ST 2067-2:2020 5.3.4)
                    const auto Element=EssenceDescriptors_Element.find(Resource.SourceEncoding);
                    if (Element!=EssenceDescriptors_Element.end())
                    {
                        auto Rate_Text=Cpl_Descendant(Element->second, "AudioSampleRate");
                        replace(Rate_Text.begin(), Rate_Text.end(), '/', ' ');
                        const auto Rate=Cpl_Rational(Rate_Text);
                        cpl_rational Rate48, Rate96;
                        Rate48.Num=48000; Rate48.Den=1;
                        Rate96.Num=96000; Rate96.Den=1;
                        if (Rate.IsValid() && !(Rate==Rate48) && !(Rate==Rate96))
                            (IsMga?Errors_Mga:Errors_Adm).Add(IsMga?conformance::DcpCpl_MgaAudioSampleRate_Wrong:conformance::DcpCpl_AdmAudioSampleRate_Wrong, {{"actual", Rate.ToString()}});

                        //Edit Rate of the Resource, the one of the Essence Track (SMPTE ST 2067-204 6.3.2)
                        Rate_Text=Cpl_Descendant(Element->second, "SampleRate");
                        replace(Rate_Text.begin(), Rate_Text.end(), '/', ' ');
                        const auto SampleRate=Cpl_Rational(Rate_Text);
                        if (IsAdm && SampleRate.IsValid() && Resource_EditRate.IsValid() && !(SampleRate==Resource_EditRate))
                            Errors_Adm.Add(conformance::DcpCpl_AdmEditRate_MismatchSampleRate, {{"actual", Resource_EditRate.ToString()}, {"expected", SampleRate.ToString()}});
                    }
                }
                if (IsIab && EditRate.IsValid() && Resource_EditRate.IsValid() && (Resource_EditRate.Num*EditRate.Den)%(Resource_EditRate.Den*EditRate.Num))
                    Errors_Iab.Add(conformance::DcpCpl_IabEditRate_MismatchMainImage, {{"actual", Resource_EditRate.ToString()}, {"expected", EditRate.ToString()}}); //SMPTE ST 2067-201 6.2.1, the Edit Rate of the Composition is the one of the Main Image Virtual Track
                if (IsIsxd && EditRate.IsValid() && Resource_EditRate.IsValid() && !(Resource_EditRate==EditRate))
                    Errors_Isxd.Add(conformance::DcpCpl_IsxdEditRate_MismatchMainImage, {{"actual", Resource_EditRate.ToString()}, {"expected", EditRate.ToString()}});
                if (Sequence.IsCoreConstraints && (IsMainImage || Sequence.Name=="MainAudioSequence") && Resource_EditRate.IsValid())
                {
                    //Edit Rate of the Resources (6.3.1, 6.3.2): Sample Rate of the picture (not for interlaced content, depending on the application) or audio sampling rate
                    const auto Element=EssenceDescriptors_Element.find(Resource.SourceEncoding);
                    if (Element!=EssenceDescriptors_Element.end() && (!IsMainImage || Cpl_Descendant(Element->second, "FrameLayout")!="SeparateFields"))
                    {
                        auto Rate_Text=Cpl_Descendant(Element->second, IsMainImage?"SampleRate":"AudioSampleRate");
                        replace(Rate_Text.begin(), Rate_Text.end(), '/', ' ');
                        const auto Rate=Cpl_Rational(Rate_Text);
                        if (Rate.IsValid() && !(Rate==Resource_EditRate))
                            Errors_Core.Add(IsMainImage?conformance::DcpCpl_ResourceEditRate_MismatchSampleRate:conformance::DcpCpl_ResourceEditRate_MismatchAudioSampleRate, {{"actual", Resource_EditRate.ToString()}, {"expected", Rate.ToString()}});
                    }
                }
                if (IsMainImage && EditRate.IsValid() && Resource_EditRate.IsValid() && !(Resource_EditRate==EditRate))
                    Errors_Core.Add(conformance::DcpCpl_EditRate_MismatchMainImage, {{"actual", EditRate.ToString()}, {"expected", Resource_EditRate.ToString()}});
                if (!Duration_IsKnown || !Resource.IsValid || !Resource.IntrinsicDuration_IsPresent || !Resource_EditRate.IsValid() || Resource.EntryPoint>Resource.IntrinsicDuration || Resource.RepeatCount>>16)
                {
                    Duration_IsKnown=false;
                    continue;
                }
                const auto SourceDuration=Resource.SourceDuration_IsPresent?Resource.SourceDuration:(Resource.IntrinsicDuration-Resource.EntryPoint);
                if (!Cpl_Duration_Add(SourceDuration*Resource.RepeatCount, Resource_EditRate, EditRate, Duration_Num, Duration_Den))
                    Duration_IsKnown=false;
            }
            if (!Duration_IsKnown)
            {
                Segment_Duration_IsKnown=false;
                continue;
            }
            if (Duration_Den!=1)
            {
                Errors.Add(conformance::DcpCpl_SequenceDuration_WrongNotInteger, {{"actual", to_string(Duration_Num)+'/'+to_string(Duration_Den)}});
                Segment_Duration_IsKnown=false;
                continue;
            }
            Segment_Durations.push_back(to_string(Duration_Num));
            if (Segment_Duration==(int64u)-1)
                Segment_Duration=Duration_Num;
            else if (Segment_Duration!=Duration_Num)
                Segment_Duration=(int64u)-2;
        }
        if (Segment_Duration==(int64u)-2)
        {
            string List;
            for (const auto& Duration : Segment_Durations)
                List+=(List.empty()?"":" / ")+Duration;
            Errors.Add(conformance::DcpCpl_SequenceDuration_NotConstant, {{"actual", List}});
        }
        else if (Segment_Duration_IsKnown && !Segment_Duration)
            Errors_Core.Add(conformance::DcpCpl_SegmentDuration_LessThanOneFrame);
        for (const auto& TrackId : Segment_TrackIds)
            TrackIds[TrackId]++;
    }
    for (const auto& TrackId : TrackIds)
        if (TrackId.second!=Segments.size())
            Errors.Add(conformance::DcpCpl_VirtualTrack_MissingInSegments, {{"actual", TrackId.second}, {"segment_count", Segments.size()}, {"track_id", TrackId.first}});
    for (const auto& EssenceDescriptor : EssenceDescriptors)
        if (!EssenceDescriptor.second)
            Errors.Add(conformance::DcpCpl_EssenceDescriptor_NotReferenced, {{"actual", EssenceDescriptor.first}});

    //Composition constraints of IMF (SMPTE ST 2067-2 6)
    if (IsCoreConstraints)
    {
        if (ApplicationIdentification_Count!=1)
        {
            //An element in another namespace is not the one of SMPTE ST 2067-2: count and namespace of the first other namespace, the next ones as text
            conformance::args Args;
            Args.emplace_back("actual", ApplicationIdentification_Count);
            string OtherNameSpaces_More;
            for (const auto& Item : ApplicationIdentification_OtherNameSpaces)
            {
                if (Args.size()==1)
                {
                    Args.emplace_back("other_count", Item.second);
                    Args.emplace_back("other_namespace", Item.first);
                }
                else
                    OtherNameSpaces_More+=(OtherNameSpaces_More.empty()?"":", ")+to_string(Item.second)+" in the namespace "+Item.first;
            }
            if (!OtherNameSpaces_More.empty())
                Args.emplace_back("other_namespaces_more", OtherNameSpaces_More);
            Errors_Core.Add(conformance::DcpCpl_ApplicationIdentification_WrongCount, std::move(Args));
        }

        //Application ID values (6.1): unknown values, values looking like misspelled SMPTE values
        static const char* const Applications_Known[]=
        {
            "http://www.smpte-ra.org/schemas/2067-20/2013", //SMPTE ST 2067-20:2013 (Application #2)
            "http://www.smpte-ra.org/schemas/2067-20/2016", //SMPTE ST 2067-20:2016
            "http://www.smpte-ra.org/schemas/2067-21/2014", //SMPTE ST 2067-21:2014 (Application #2E)
            "http://www.smpte-ra.org/schemas/2067-21/2016", //SMPTE ST 2067-21:2016
            "http://www.smpte-ra.org/ns/2067-21/2020", //SMPTE ST 2067-21:2020
            "http://www.smpte-ra.org/ns/2067-21/2021", //SMPTE ST 2067-21:2023
            "http://www.smpte-ra.org/ns/2067-21/5ED", //SMPTE ST 2067-21:2026
            "http://www.smpte-ra.org/schemas/2067-30/2013", //SMPTE ST 2067-30:2013 (Application #3)
            "http://www.smpte-ra.org/schemas/2067-40/2016", //SMPTE ST 2067-40:2016 (Application #4)
            "http://www.smpte-ra.org/ns/2067-40-linear/2020", //SMPTE ST 2067-40:2021 (linear characteristics)
            "http://www.smpte-ra.org/ns/2067-40-DCDM/2020", //SMPTE ST 2067-40:2021 (DCDM characteristics)
            "http://www.smpte-ra.org/ns/2067-50/2017", //SMPTE ST 2067-50:2018 (Application #5)
            "http://www.smpte-ra.org/ns/2067-60/2020", //SMPTE ST 2067-60:2023 (Application #6)
            "http://www.smpte-ra.org/ns/2067-70/2020", //SMPTE ST 2067-70:2024 (Application VC-3)
            "http://www.smpte-ra.org/ns/2067-71/2023", //SMPTE ST 2067-71 draft (Application VC-6)
            "http://www.smpte-ra.org/ns/2067-71/2024", //SMPTE ST 2067-71:2024 (Application VC-6)
            "tag:apple.com,2017:imf:rdd45:2017", //SMPTE RDD 45:2017 (Application ProRes)
            "http://www.digitalproductionpartnership.co.uk/schema/imf/TSP2121-1/2018", //SMPTE RDD 59-1 (Application DPP)
            "http://schema.thedpp.com/imf/RDD59-1/2021", //SMPTE RDD 59-1 (Application DPP)
        };
        set<string> ApplicationIds_Done;
        for (size_t Start=0; Start<ApplicationIds.size();)
        {
            const auto End=ApplicationIds.find_first_of(" \t\r\n", Start);
            const auto Id=ApplicationIds.substr(Start, End==string::npos?string::npos:(End-Start));
            Start=End==string::npos?ApplicationIds.size():(End+1);
            if (Id.empty() || !ApplicationIds_Done.insert(Id).second)
                continue;
            auto IsKnown=false;
            for (const auto Known : Applications_Known)
                if (Id==Known)
                    IsKnown=true;
            if (IsKnown)
                continue;
            if (!Id.rfind("http://www.smpte-ra.org/", 0))
                Warnings_Core.Add(conformance::DcpCpl_ApplicationIdentification_NotExpectedSmpte, {{"actual", Id}});
            else
            {
                auto Id_Lower=Id;
                for (auto& Char : Id_Lower)
                    Char=(char)tolower((unsigned char)Char);
                if (Id_Lower.find("smpte")!=string::npos)
                    Warnings_Core.Add(conformance::DcpCpl_ApplicationIdentification_NotExpectedSmpteMisspelled, {{"actual", Id}});
                else
                    Infos_Core.Add(conformance::DcpCpl_ApplicationIdentification_NotExpected, {{"actual", Id}});
            }
        }
        if (MainImage_TrackIds.size()!=1)
            Errors_Core.Add(conformance::DcpCpl_MainImageVirtualTrack_WrongCount, {{"actual", MainImage_TrackIds.size()}});
        if (Core_IsBefore2020 && !Core_Is2020 && MainAudio_TrackIds.empty()) //One or more Audio Virtual Tracks in SMPTE ST 2067-2:2013 and SMPTE ST 2067-2:2016, zero or more since SMPTE ST 2067-2:2020
            Errors_Core.Add(conformance::DcpCpl_AudioVirtualTrack_Missing);

        //Homogeneous audio essence (6.2.1)
        static const char* const Audio_Names[]={"QuantizationBits", "AudioSampleRate"};
        Cpl_Homogeneous(MainAudio_EssenceDescriptors, EssenceDescriptors_Element, Audio_Names, sizeof(Audio_Names)/sizeof(*Audio_Names), conformance::DcpCpl_EssenceDescriptorItem_NotConstantAudio, Errors_Core);
    }
    else
        Errors_Core.clear();

    //EssenceDescriptors of the Main Image Virtual Track with the rules of the File Descriptor of the Application (SMPTE ST 2067-2 6.8: mapping of the File Descriptor of the Track File)
    conformance_errors Errors_App2E, Warnings_App2E, Errors_App5, Warnings_App5;
    if (ApplicationIds.find("/2067-21/")!=string::npos)
    {
        //Homogeneous image essence (8.2): characteristics of the frame (6) and JPEG 2000 encoding constraints (6.5.2)
        static const char* const Image_Names[]={"StoredWidth", "StoredHeight", "FrameLayout", "SampleRate", "ColorPrimaries", "TransferCharacteristic", "CodingEquations", "ComponentDepth", "HorizontalSubsampling", "VerticalSubsampling", "BlackRefLevel", "WhiteRefLevel", "ColorRange", "ComponentMinRef", "ComponentMaxRef", "PictureCompression", "Rsiz"};
        Cpl_Homogeneous(MainImage_EssenceDescriptors, EssenceDescriptors_Element, Image_Names, sizeof(Image_Names)/sizeof(*Image_Names), conformance::DcpCpl_EssenceDescriptorItem_NotConstantMainImage, Errors_App2E);

        //HTJ2K, since SMPTE ST 2067-21:2023 (not in the editions with the Application Identification of SMPTE ST 2067-21:2014, 2016 and 2020)
        auto Ht_IsPermitted=false;
        string Editions;
        for (size_t Start=0; Start<ApplicationIds.size();)
        {
            auto End=ApplicationIds.find_first_of(" \t\r\n", Start);
            if (End==string::npos)
                End=ApplicationIds.size();
            const auto Id=ApplicationIds.substr(Start, End-Start);
            Start=End+1;
            if (Id.find("/2067-21/")==string::npos)
                continue;
            Editions+=(Editions.empty()?"":" ")+Id;
            if (Id!="http://www.smpte-ra.org/schemas/2067-21/2014" && Id!="http://www.smpte-ra.org/schemas/2067-21/2016" && Id!="http://www.smpte-ra.org/ns/2067-21/2020")
                Ht_IsPermitted=true;
        }
        if (!Ht_IsPermitted)
            for (const auto& Id : MainImage_EssenceDescriptors)
            {
                const auto Element=EssenceDescriptors_Element.find(Id);
                if (Element!=EssenceDescriptors_Element.end() && Cpl_UL_Is(Cpl_Descendant(Element->second, "PictureCompression"), "060e2b340401010d0401020203010801"))
                    Errors_App2E.Add(conformance::DcpCpl_PictureEssenceCoding_NotPermittedHtj2k, {{"actual", Editions}});
            }
    }
    #if defined(MEDIAINFO_MXF_YES)
        for (int Application=2; Application<=5; Application+=3)
        {
            if (ApplicationIds.find(Application==5?"/2067-50/":"/2067-21/")==string::npos)
                continue;
            for (const auto& Id : MainImage_EssenceDescriptors)
            {
                const auto Element=EssenceDescriptors_Element.find(Id);
                if (Element==EssenceDescriptors_Element.end())
                    continue;
                File_Mxf Mxf;
                Mxf.CompliantWith_RegXml(Element->second, Application, Application==5?Errors_App5:Errors_App2E, Application==5?Warnings_App5:Warnings_App2E);
            }
        }
    #endif //defined(MEDIAINFO_MXF_YES)

    //Labels of the EssenceDescriptors of the ADM and IAB Virtual Tracks (SMPTE ST 2067-2 6.8: mapping of the File Descriptor of the Track File)
    conformance_errors Errors_MgaLabels, Warnings_MgaLabels;
    Cpl_SoundLabels(Adm_EssenceDescriptors, EssenceDescriptors_Element, "ADMSoundfieldGroupLabelSubDescriptor", 1, Errors_Adm, Warnings_Adm);
    Cpl_SoundLabels(Iab_EssenceDescriptors, EssenceDescriptors_Element, "IABSoundfieldLabelSubDescriptor", 0, Errors_Iab, Warnings_Iab);
    Cpl_Iab(Iab_EssenceDescriptors, EssenceDescriptors_Element, Errors_Iab);
    for (const auto& Track : Isxd_EssenceDescriptors_PerTrack) //Same NamespaceURI for the ISXD Track Files of an ISXD Virtual Track (SMPTE ST 2067-202 6)
    {
        static const char* const Isxd_Names[]={"NamespaceURI"};
        Cpl_Homogeneous(Track.second, EssenceDescriptors_Element, Isxd_Names, 1, conformance::DcpCpl_EssenceDescriptorItem_NotConstantIsxd, Errors_Isxd);
    }
    for (const auto& Track : Adm_EssenceDescriptors_PerTrack) //Homogeneous essence of an ADM Audio Virtual Track (SMPTE ST 2067-204 6.3.3: audio sampling rate, Edit Rate)
    {
        static const char* const Adm_Names[]={"AudioSampleRate", "SampleRate"};
        Cpl_Homogeneous(Track.second, EssenceDescriptors_Element, Adm_Names, sizeof(Adm_Names)/sizeof(*Adm_Names), conformance::DcpCpl_EssenceDescriptorItem_NotConstantAdm, Errors_Adm);
    }
    for (const auto& Track : Iab_EssenceDescriptors_PerTrack) //Homogeneous essence of an IAB Virtual Track (SMPTE ST 2067-201 6.2.2: BitDepth, FrameRate, SampleRate)
    {
        static const char* const Iab_Names[]={"QuantizationBits", "SampleRate", "AudioSampleRate"};
        Cpl_Homogeneous(Track.second, EssenceDescriptors_Element, Iab_Names, sizeof(Iab_Names)/sizeof(*Iab_Names), conformance::DcpCpl_EssenceDescriptorItem_NotConstantIab, Errors_Iab);
    }
    Cpl_SoundLabels(Mga_EssenceDescriptors, EssenceDescriptors_Element, "MGASoundfieldGroupLabelSubDescriptor", 2, Errors_MgaLabels, Warnings_MgaLabels);
    Errors_Mga.insert(Errors_Mga.end(), Errors_MgaLabels.begin(), Errors_MgaLabels.end());
    for (const auto& Id : Mga_EssenceDescriptors) //Quantization Bits of the MGA Sound Essence Descriptor (SMPTE ST 2067-203, as for the Track Files)
    {
        const auto Element=EssenceDescriptors_Element.find(Id);
        if (Element==EssenceDescriptors_Element.end())
            continue;
        const auto QuantizationBits=Cpl_Descendant(Element->second, "QuantizationBits");
        if (QuantizationBits!="24")
            Errors_Mga.Add(conformance::DcpCpl_MgaQuantizationBits_Wrong, {{"actual", QuantizationBits.empty()?string("none"):QuantizationBits}});
    }

    //MGA S-ADM Virtual Track Parameter Sets (SMPTE ST 2067-203 6.3.4)
    set<string> Mga_ParameterSet_Ids;
    for (const auto& ParameterSet : Mga_ParameterSets)
    {
        if (!ParameterSet.Id.empty() && !Mga_ParameterSet_Ids.insert(ParameterSet.Id).second)
            Errors_Mga.Add(conformance::DcpCpl_MgaParameterSetId_Duplicate, {{"actual", ParameterSet.Id}});
        if (Mga_TrackIds.find(ParameterSet.TrackId)==Mga_TrackIds.end())
            Errors_Mga.Add(conformance::DcpCpl_MgaParameterSetTrackId_Mismatch, {{"actual", ParameterSet.TrackId}});
        if (ParameterSet.OperationalMode.empty())
            Errors_Mga.Add(conformance::DcpCpl_MGASADMOperationalMode_Missing);
        else if (ParameterSet.OperationalMode!="http://www.smpte-ra.org/ns/2067-203/2022#Operational-Mode-A") //Only Operational Mode A is defined (7)
            Errors_Mga.Add(conformance::DcpCpl_MGASADMOperationalMode_NotExpected, {{"actual", ParameterSet.OperationalMode}});
    }
    for (const auto& TrackId : Mga_TrackIds)
    {
        size_t Count=0;
        for (const auto& ParameterSet : Mga_ParameterSets)
            if (ParameterSet.TrackId==TrackId)
                Count++;
        if (Count!=1)
            Errors_Mga.Add(conformance::DcpCpl_MgaParameterSet_WrongCount, {{"actual", Count}, {"track_id", TrackId}});
    }

    //Filling
    Fill_Conformance(Errors, {}, Stream_General, 0);
    Fill_Conformance(Warnings, {}, Stream_General, 0);
    Fill_Conformance(Errors_Core, "SMPTE_ST_2067-2", Stream_General, 0);
    Fill_Conformance(Warnings_Core, "SMPTE_ST_2067-2", Stream_General, 0);
    Fill_Conformance(Infos_Core, "SMPTE_ST_2067-2", Stream_General, 0);
    Fill_Conformance(Errors_App2E, "SMPTE_ST_2067-21", Stream_General, 0, "CPL"); //With the messages of the MXF parser about the EssenceDescriptors, in the field of the Composition Playlist
    Fill_Conformance(Warnings_App2E, "SMPTE_ST_2067-21", Stream_General, 0, "CPL");
    Fill_Conformance(Errors_App5, "SMPTE_ST_2067-50", Stream_General, 0, "CPL");
    Fill_Conformance(Warnings_App5, "SMPTE_ST_2067-50", Stream_General, 0, "CPL");
    Fill_Conformance(Errors_Adm, "SMPTE_ST_2067-204", Stream_General, 0);
    Fill_Conformance(Warnings_Adm, "SMPTE_ST_2067-204", Stream_General, 0);
    Fill_Conformance(Errors_Iab, "SMPTE_ST_2067-201", Stream_General, 0);
    Fill_Conformance(Warnings_Iab, "SMPTE_ST_2067-201", Stream_General, 0);
    Fill_Conformance(Errors_Isxd, "SMPTE_ST_2067-202", Stream_General, 0);
    Fill_Conformance(Errors_Mga, "SMPTE_ST_2067-203", Stream_General, 0);
    Fill_Conformance(Warnings_MgaLabels, "SMPTE_ST_2067-203", Stream_General, 0);
}

//---------------------------------------------------------------------------
// Output Profile List (SMPTE ST 2067-100:2014), the Composition Playlist is searched next to the Output Profile List
// Not checked: Macros (other specifications), Handles defined by other specifications, signature
void File_DcpCpl::Conformance_OutputProfileList(const XMLElement* Root, const char* NameSpace)
{
    conformance_errors Errors, Warnings;
    bool Id_IsPresent=false, IssueDate_IsPresent=false, CompositionPlaylistId_IsPresent=false, AliasList_IsPresent=false, MacroList_IsPresent=false;
    string CompositionPlaylistId;
    struct alias
    {
        string Name;
        string Handle;
    };
    vector<alias> Aliases;
    struct macro
    {
        string Name;
        vector<string> Inputs; //Handles
        bool IsPreset=false; //Preset Macro (Annex B)
        size_t Presets=0; //Count of Preset elements
    };
    vector<macro> Macros;
    for (const auto* Item=Root->FirstChildElement(); Item; Item=Item->NextSiblingElement())
    {
        const char* Item_NameSpace;
        const char* Item_Name=LocalName(Item, Item_NameSpace);
        if (!Item_NameSpace || strcmp(Item_NameSpace, NameSpace))
            continue;
        if (!strcmp(Item_Name, "Id"))
        {
            Id_IsPresent=true;
            const auto Id=Cpl_Uuid(Item);
            const auto Id_AssetMap=Cpl_AssetMap_Id(File_Name);
            if (!Id_AssetMap.empty() && Id_AssetMap!=Id)
                Errors.Add(conformance::DcpCpl_OplId_MismatchAssetMap, {{"actual", Id}, {"expected", Id_AssetMap}});
        }
        else if (!strcmp(Item_Name, "IssueDate"))
            IssueDate_IsPresent=true;
        else if (!strcmp(Item_Name, "CompositionPlaylistId"))
        {
            CompositionPlaylistId_IsPresent=true;
            CompositionPlaylistId=Cpl_Uuid(Item);
        }
        else if (!strcmp(Item_Name, "AliasList"))
        {
            AliasList_IsPresent=true;
            for (const auto* Alias=Item->FirstChildElement(); Alias; Alias=Alias->NextSiblingElement())
            {
                if (!MatchQName(Alias, "Alias", NameSpace))
                    continue;
                Aliases.push_back({Cpl_Text(Alias), Alias->Attribute("handle")?Alias->Attribute("handle"):string()});
                if (!Alias->Attribute("handle"))
                    Errors.Add(conformance::DcpCpl_OplAliasHandle_Missing);
            }
        }
        else if (!strcmp(Item_Name, "MacroList"))
        {
            MacroList_IsPresent=true;
            for (const auto* Macro=Item->FirstChildElement(); Macro; Macro=Macro->NextSiblingElement())
            {
                if (!MatchQName(Macro, "Macro", NameSpace))
                    continue;
                Macros.emplace_back();
                auto& Macro_Item=Macros.back();
                if (const auto* Type=Macro->Attribute("xsi:type"))
                {
                    const auto* Type_Name=strchr(Type, ':');
                    Macro_Item.IsPreset=!strcmp(Type_Name?Type_Name+1:Type, "PresetMacroType");
                }
                //Name, and input Handles of any depth (defined by the specification of the Macro)
                vector<const XMLElement*> Stack;
                for (const auto* Macro_Element=Macro->FirstChildElement(); Macro_Element; Macro_Element=Macro_Element->NextSiblingElement())
                {
                    if (MatchQName(Macro_Element, "Name", NameSpace))
                        Macro_Item.Name=Cpl_Text(Macro_Element);
                    else
                    {
                        if (!strcmp(LocalName(Macro_Element), "Preset"))
                            Macro_Item.Presets++;
                        Stack.push_back(Macro_Element);
                    }
                }
                while (!Stack.empty())
                {
                    const auto* Element=Stack.back();
                    Stack.pop_back();
                    if (!strcmp(LocalName(Element), "Handle"))
                        Macro_Item.Inputs.push_back(Cpl_Text(Element));
                    for (const auto* Child=Element->FirstChildElement(); Child; Child=Child->NextSiblingElement())
                        Stack.push_back(Child);
                }
            }
        }
    }

    //Required elements (5.2)
    if (!Id_IsPresent)
        Errors.Add(conformance::DcpCpl_OplId_Missing);
    if (!IssueDate_IsPresent)
        Errors.Add(conformance::DcpCpl_OplIssueDate_Missing);
    if (!CompositionPlaylistId_IsPresent)
        Errors.Add(conformance::DcpCpl_OplCompositionPlaylistId_Missing);
    if (!AliasList_IsPresent)
        Errors.Add(conformance::DcpCpl_OplAliasList_Missing);
    if (!MacroList_IsPresent)
        Errors.Add(conformance::DcpCpl_OplMacroList_Missing);
    else if (Macros.empty())
        Errors.Add(conformance::DcpCpl_OplMacroList_Empty);

    //Preset Macro and Simple OPL (Annex B)
    size_t Presets=0;
    for (const auto& Macro : Macros)
        if (Macro.IsPreset)
        {
            Presets++;
            if (Macro.Presets!=1)
                Errors.Add(conformance::DcpCpl_OplPreset_WrongCount, {{"actual", Macro.Presets}});
        }
    if (Presets && Macros.size()>1)
        Errors.Add(conformance::DcpCpl_OplPresetMacro_NotPermittedWithOtherMacros, {{"actual", Macros.size()}});

    //Handles are unique (8.1)
    set<string> Names;
    for (const auto& Macro : Macros)
        if (!Names.insert(Macro.Name).second)
            Errors.Add(conformance::DcpCpl_OplMacroName_Duplicate, {{"actual", Macro.Name}});
    Names.clear();
    for (const auto& Alias : Aliases)
        if (!Names.insert(Alias.Name).second)
            Errors.Add(conformance::DcpCpl_OplAlias_Duplicate, {{"actual", Alias.Name}});

    //Virtual Tracks of the Composition Playlist
    set<string> TrackIds;
    auto Cpl_IsFound=false;
    if (!CompositionPlaylistId.empty() && RelatedFiles_CanBeSearched(File_Name))
    {
        const auto List=Dir::GetAllFileNames(ZenLib::FileName(File_Name).Path_Get(), Dir::Include_Files);
        for (const auto& Name : List)
        {
            if (Cpl_IsFound || Name==File_Name || Name.size()<4 || Ztring(Name.substr(Name.size()-4)).MakeLowerCase()!=__T(".xml") || File::Size_Get(Name)>0x1000000)
                continue;
            XMLDocument Document;
            if (Document.LoadFile(Name.To_Local().c_str())!=XML_SUCCESS)
                continue;
            const auto* Cpl=Document.FirstChildElement();
            const char* Cpl_NameSpace;
            if (!Cpl || strcmp(LocalName(Cpl, Cpl_NameSpace), "CompositionPlaylist") || !IsSmpteSt2067_3(Cpl_NameSpace))
                continue;
            for (const auto* Item=Cpl->FirstChildElement(); Item; Item=Item->NextSiblingElement())
                if (MatchQName(Item, "Id", Cpl_NameSpace) && Cpl_Uuid(Item)==CompositionPlaylistId)
                    Cpl_IsFound=true;
            if (!Cpl_IsFound)
                continue;
            vector<const XMLElement*> Stack(1, Cpl);
            while (!Stack.empty())
            {
                const auto* Element=Stack.back();
                Stack.pop_back();
                if (!strcmp(LocalName(Element), "TrackId"))
                {
                    auto TrackId=Cpl_Uuid(Element);
                    if (!TrackId.rfind("urn:uuid:", 0))
                        TrackId.erase(0, 9);
                    TrackIds.insert(TrackId);
                }
                for (const auto* Child=Element->FirstChildElement(); Child; Child=Child->NextSiblingElement())
                    Stack.push_back(Child);
            }
        }
        if (!Cpl_IsFound)
            Warnings.Add(conformance::DcpCpl_OplCompositionPlaylist_Missing, {{"actual", CompositionPlaylistId}});
    }

    //Handles of Aliases and of the inputs of the Macros (8.2, 7: Macros are executed in order)
    std::function<void(const string&, size_t, const string*, size_t)> Handle_Test;
    Handle_Test=[&](const string& Handle, size_t Macro_Limit, const string* Macro_Name, size_t Depth) { //Macro_Name: Macro for the Handle of one of its inputs, nullptr for the Handle of an Alias
        {
            const auto Handle_Error=[&](conformance::id Alias_Message, conformance::id MacroInput_Message) {
                if (Macro_Name)
                    Errors.Add(MacroInput_Message, {{"macro_name", *Macro_Name}, {"actual", Handle}});
                else
                    Errors.Add(Alias_Message, {{"actual", Handle}});
            };
            if (Handle.empty())
            {
                if (Macro_Name)
                    Errors.Add(conformance::DcpCpl_OplMacroInputHandle_Empty, {{"macro_name", *Macro_Name}});
                else
                    Errors.Add(conformance::DcpCpl_OplAliasHandle_Empty);
                return;
            }
            if (Handle[0]=='/' || Handle.find_first_of("?#")!=string::npos || Handle.find(':')<Handle.find('/'))
            {
                Handle_Error(conformance::DcpCpl_OplAliasHandle_WrongNotRelative, conformance::DcpCpl_OplMacroInputHandle_WrongNotRelative);
                return;
            }
            if (Handle=="cpl")
                return;
            if (!Handle.rfind("cpl/virtual-tracks/", 0))
            {
                auto TrackId=Handle.substr(19);
                TrackId.erase(min(TrackId.find('/'), TrackId.size())); //Other specifications may define Handles in a Virtual Track
                for (auto& Character : TrackId)
                    if (Character>='A' && Character<='Z')
                        Character+='a'-'A';
                if (Cpl_IsFound && TrackIds.find(TrackId)==TrackIds.end())
                    Handle_Error(conformance::DcpCpl_OplAliasHandle_MismatchVirtualTrack, conformance::DcpCpl_OplMacroInputHandle_MismatchVirtualTrack);
                return;
            }
            if (!Handle.rfind("macros/", 0))
            {
                auto Name=Handle.substr(7);
                const auto Slash=Name.find('/');
                const auto IsOutput=Slash!=string::npos && !Name.compare(Slash, 9, "/outputs/");
                Name.erase(min(Slash, Name.size()));
                size_t Pos=0;
                while (Pos<Macros.size() && Macros[Pos].Name!=Name)
                    Pos++;
                if (Pos==Macros.size())
                    Handle_Error(conformance::DcpCpl_OplAliasHandle_MismatchMacro, conformance::DcpCpl_OplMacroInputHandle_MismatchMacro);
                else if (IsOutput && Macros[Pos].IsPreset)
                    Handle_Error(conformance::DcpCpl_OplAliasHandle_NotPermittedPresetMacroOutput, conformance::DcpCpl_OplMacroInputHandle_NotPermittedPresetMacroOutput); //Annex B
                else if (IsOutput && Pos>=Macro_Limit)
                    Handle_Error(conformance::DcpCpl_OplAliasHandle_NotPermittedLaterMacroOutput, conformance::DcpCpl_OplMacroInputHandle_NotPermittedLaterMacroOutput);
                return;
            }
            if (!Handle.rfind("alias/", 0))
            {
                const auto Name=Handle.substr(6);
                const alias* Found=nullptr;
                for (const auto& Alias : Aliases)
                    if (Alias.Name==Name)
                        Found=&Alias;
                if (!Found)
                    Handle_Error(conformance::DcpCpl_OplAliasHandle_MismatchAlias, conformance::DcpCpl_OplMacroInputHandle_MismatchAlias);
                else if (Depth<16)
                    Handle_Test(Found->Handle, Macro_Limit, Macro_Name, Depth+1);
                return;
            }
        }
    };
    for (const auto& Alias : Aliases)
        if (!Alias.Handle.empty())
            Handle_Test(Alias.Handle, Macros.size(), nullptr, 0);
    for (size_t i=0; i<Macros.size(); i++)
        for (const auto& Input : Macros[i].Inputs)
            Handle_Test(Input, i, &Macros[i].Name, 0);

    //Filling
    Fill_Conformance(Errors, {}, Stream_General, 0);
    Fill_Conformance(Warnings, {}, Stream_General, 0);
}
#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// Infos
//***************************************************************************

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_REFERENCES_YES)
void File_DcpCpl::MergeFromAm (File_DcpPkl::streams &StreamsToMerge)
{
    for (File_DcpPkl::streams::iterator StreamToMerge=StreamsToMerge.begin(); StreamToMerge!=StreamsToMerge.end(); ++StreamToMerge)
        if (!StreamToMerge->ChunkList.empty()) // Note: ChunkLists with more than 1 file are not yet supported)
            ReferenceFiles->UpdateFileName(Ztring().From_UTF8(StreamToMerge->Id), Ztring().From_UTF8(StreamToMerge->ChunkList[0].Path));
}
#endif //MEDIAINFO_REFERENCES_YES

} //NameSpace

#endif //MEDIAINFO_DCP_YES
