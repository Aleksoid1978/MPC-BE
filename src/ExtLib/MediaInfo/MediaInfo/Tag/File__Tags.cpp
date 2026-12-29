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
#include "MediaInfo/Tag/File__Tags.h"
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#if defined(MEDIAINFO_APETAG_YES)
    #include "MediaInfo/Tag/File_ApeTag.h"
#endif //MEDIAINFO_APETAG_YES
#if defined(MEDIAINFO_ID3_YES)
    #include "MediaInfo/Tag/File_Id3.h"
#endif //MEDIAINFO_ID3_YES
#if defined(MEDIAINFO_ID3V2_YES)
    #include "MediaInfo/Tag/File_Id3v2.h"
#endif //MEDIAINFO_ID3V2_YES
#if defined(MEDIAINFO_LYRICS3_YES)
    #include "MediaInfo/Tag/File_Lyrics3.h"
#endif //MEDIAINFO_LYRICS3_YES
#if defined(MEDIAINFO_LYRICS3V2_YES)
    #include "MediaInfo/Tag/File_Lyrics3v2.h"
#endif //MEDIAINFO_LYRICS3V2_YES
    #include "MediaInfo/File_Unknown.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
//ID3v2 header ("ID3", or "ea3" in OpenMG): known major version, revision not 0xFF (the size is not tested, some taggers write its bytes with 8 bits)
static bool Id3v2_Header_IsValid(const int8u* Header)
{
    return Header[3]>=2 && Header[3]<=4
        && Header[4]!=0xFF;
}

//---------------------------------------------------------------------------
size_t Id3v2_SizeFromHeader(const int8u* Header)
{
    int32u ID=CC3(Header);
    if ((ID!=0x494433 && ID!=0x656133) || !Id3v2_Header_IsValid(Header)) //"ID3" and "ea3" (found in OpenMG)
        return 0;
    int32u Size=BigEndian2int32u(Header+6);
    return (((Size>>0)&0x7F)
          | ((Size>>1)&0x3F80)
          | ((Size>>2)&0x1FC000)
          | ((Size>>3)&0x0FE00000))
          +10;
}

//---------------------------------------------------------------------------
//ID3v2 tag of Size bytes: an extended header of a valid size, else padding or a frame ID of A-Z or 0-9 (3 characters in ID3v2.2, else 4); not tested with the compression flag of ID3v2.2
static bool Id3v2_FirstFrame_IsValid(const int8u* Tag, size_t Size)
{
    if (Tag[5]&0x40 && Tag[3]>2)
    {
        if (Tag[3]==3)
        {
            if (Size<10+4+6)
                return false;
            int32u ExtendedHeader_Size=BigEndian2int32u(Tag+10);
            return (ExtendedHeader_Size==6 || ExtendedHeader_Size==10) && Size>=10+4+ExtendedHeader_Size;
        }
        if (Size<10+6 || ((Tag[10]|Tag[11]|Tag[12]|Tag[13])&0x80))
            return false;
        int32u ExtendedHeader_Size=(Tag[10]<<21)|(Tag[11]<<14)|(Tag[12]<<7)|Tag[13];
        return ExtendedHeader_Size>=6 && Size>=10+ExtendedHeader_Size && Tag[14]==1;
    }
    if (Size<=10 || !Tag[10] || Tag[5]&0x40)
        return true;
    size_t ID_Size=Tag[3]==2?3:4;
    if (ID_Size>Size-10)
        ID_Size=Size-10;
    for (size_t Pos=10; Pos<10+ID_Size; Pos++)
        if ((Tag[Pos]<'A' || Tag[Pos]>'Z') && (Tag[Pos]<'0' || Tag[Pos]>'9'))
            return false;
    return true;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File__Tags_Helper::File__Tags_Helper()
{
    //In
    Base=NULL;

    //Out
    TagsSize=0;
    File_BeginTagSize=0;
    File_EndTagSize=0;
    NotZero_Offset=(int64u)-1;
    File_BeginPaddingSize=0;

    //Temp
    Parser=NULL;
    Parser_Format=File__Analyze::Tags_Max;
    Id3v1_Offset=(int64u)-1;
    Lyrics3_Offset=(int64u)-1;
    Lyrics3v2_Offset=(int64u)-1;
    ApeTag_Offset=(int64u)-1;
    Id3v2_Offset=(int64u)-1;
    JumpTo_WantedByParser=(int64u)-1;
    Id3v1_Size=0;
    Lyrics3_Size=0;
    Lyrics3v2_Size=0;
    ApeTag_Size=0;
    Id3v2_Size=0;
    TagSizeIsFinal=false;
    BeginPaddingSizeIsFinal=false;
    SearchingForEndTags=false;
    SkippingUpToEnd=false;
    LastTag_End=0;
    Lyrics_Searched_Offset=(int64u)-1;
    Lyrics_Searched_Size=0;
    ApeTagItems_Offset=(int64u)-1;
    ApeTagItems_Size=0;
}

//---------------------------------------------------------------------------
File__Tags_Helper::~File__Tags_Helper()
{
    delete Parser; //Parser=NULL;
    for (size_t Pos=0; Pos<Parser_Streams_Fill.size(); Pos++)
        delete Parser_Streams_Fill[Pos]; //Parser_Streams_Fill[Pos]=NULL;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File__Tags_Helper::Streams_Fill()
{
    for (size_t Pos=0; Pos<Parser_Streams_Fill.size(); Pos++)
    {
        if (Parser_Streams_Fill[Pos] && Parser_Streams_Fill[Pos]->Status[File__Analyze::IsAccepted])
        {
            Parser_Streams_Fill[Pos]->Read_Buffer_Finalize();
            Parser_Merge(*Parser_Streams_Fill[Pos], Parser_Streams_Fill_Format[Pos]);
        }
        delete Parser_Streams_Fill[Pos]; //Parser_Streams_Fill[Pos]=NULL;
    }
    Parser_Streams_Fill.clear();
    Parser_Streams_Fill_Format.clear();
}

//---------------------------------------------------------------------------
void File__Tags_Helper::Parser_Merge(File__Analyze& MI, File__Analyze::tags_format Format)
{
    if (Base->Count_Get(Stream_Audio)) //The audio part of the tags is for the audio stream of the file
        Base->Merge(MI, Stream_Audio, 0, 0, Format==File__Analyze::Tags_Id3v2);
    auto ImageCount = MI.Count_Get(Stream_Image);
    if (!ImageCount)
        return;
    auto StreamKind_Last = Base->StreamKind_Last;
    auto StreamPos_Last = Base->StreamPos_Last;
    for (size_t i = 0; i < ImageCount; ++i) {
        Base->Stream_Prepare(Stream_Image);
        Base->Merge(MI, Stream_Image, i, Base->StreamPos_Last);
    }
    Base->StreamKind_Last = StreamKind_Last; //The last stream stays the one of the parser, e.g. for the real stream size
    Base->StreamPos_Last = StreamPos_Last;
}

//---------------------------------------------------------------------------
void File__Tags_Helper::Streams_Finish()
{
    Streams_Fill(); //Tags before the stream, if the parser does not merge them when it fills its streams

    if (!Base->IsSub)
    {
        Base->Buffer_NotStreamBytes=TagsSize+File_BeginPaddingSize+Base->Retrieve_Value(Stream_General, 0, General_StreamSize).To_int64u();
        Base->Fill(Stream_General, 0, General_StreamSize, Base->Buffer_NotStreamBytes, 10, true);
        if (Base->File_Size!=(int64u)-1 && Base->Retrieve_IsEmpty(Stream_Audio, 0, Audio_StreamSize))
            Base->Fill(Stream_Audio, 0, Audio_StreamSize, Base->File_Size-TagsSize-File_BeginPaddingSize);
    }
}

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Tags_Helper::Read_Buffer_Continue()
{
    //Tags
    bool Tag_Found;
    if (!File__Tags_Helper::Synchronize(Tag_Found))
    {
        if (Base->File_Offset+Base->Buffer_Offset>=Base->File_Size-File_EndTagSize && Base->File_Offset+Base->Buffer_Size<Base->File_Size)
            Base->Element_WaitForMoreData(); //End tags not complete in the buffer, they are not stream data
        return true;
    }
    if (Tag_Found)
        File__Tags_Helper::Synched_Test();
    return true;
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File__Tags_Helper::Synchronize(bool &Tag_Found, size_t Synchro_Offset)
{
    //Buffer size
    if (Parser)
    {
        Synched_Test();
        if (Parser)
            return false;
    }

    if (SearchingForEndTags)
    {
        GoTo(0, "Tags detected");
        return false;
    }

    if (SkippingUpToEnd)
    {
        Base->Buffer_Offset=Base->Buffer_Size;
        return false;
    }

    if (!Synchro_Offset)
    {
        if (!Synched_Test()) //Handling begin/intermediate Id3v2
            return false;
    }

    //ID
    if (Base->Buffer_Offset+Synchro_Offset+8>Base->Buffer_Size)
        return false;
    if (!Synchro_Offset)
    {
        Tag_Found=false; //The tags here were parsed by Synched_Test(), the bytes it did not take are not a tag
        return true;
    }
    int32u ID3=CC3(Base->Buffer+Base->Buffer_Offset+Synchro_Offset);
    int64u ID8=CC8(Base->Buffer+Base->Buffer_Offset+Synchro_Offset);
    if ((ID3==0x494433 && Id3v2_Header_IsValid(Base->Buffer+Base->Buffer_Offset+Synchro_Offset)) //"ID3"
     || ID8==0x4150455441474558LL //"APETAGEX"
     || ID8==0x4C59524943534245LL //"LYRICSBE"
     || ID3==0x544147) //"TAG" / "TAG+"
        Tag_Found=true;
    else
        Tag_Found=false;

    return true;
}

//---------------------------------------------------------------------------
bool File__Tags_Helper::Synchronize_TagsAndPadding(bool &Tag_Found)
{
    for (;;)
    {
        //Tags
        if (!Synchronize(Tag_Found))
            return false;
        if (Tag_Found)
            return true;

        //Padding
        size_t Buffer_Offset_BeforePadding=Base->Buffer_Offset;
        while (Base->Buffer_Offset<Base->Buffer_Size && Base->Buffer[Base->Buffer_Offset]==0x00)
            Base->Buffer_Offset++;
        if (!BeginPaddingSizeIsFinal)
            File_BeginPaddingSize+=Base->Buffer_Offset-Buffer_Offset_BeforePadding;
        if (Base->Buffer_Offset==Buffer_Offset_BeforePadding)
            break; //Tags after zero bytes are tested as tags at the start, they are neither other data before a single frame nor lost bytes
    }
    if (Base->Buffer_Offset<Base->Buffer_Size)
    {
        if (NotZero_Offset==(int64u)-1)
            NotZero_Offset=Base->File_Offset+Base->Buffer_Offset;
        BeginPaddingSizeIsFinal=true; //The next zero bytes are after other data
    }
    return true;
}

//---------------------------------------------------------------------------
bool File__Tags_Helper::SingleFrame_IsEnough()
{
    return Base->Status[File__Analyze::IsAccepted] || (Base->IsSub && !Base->IsFormatCandidate) || NotZero_Offset==Base->File_Offset+Base->Buffer_Offset; //A container gives one frame per buffer, not data tried as a format
}

//---------------------------------------------------------------------------
bool File__Tags_Helper::Synched_Test()
{
    if (SearchingForEndTags)
        return true;

    //In other data skipped by the synchronization of the parser, tag bytes whose end is after the end of the data, or would make the buffer too large, are not a tag
    bool InOtherData=NotZero_Offset!=(int64u)-1 && NotZero_Offset<Base->File_Offset+Base->Buffer_Offset;
    auto IsNotTag=[&](int64u Size) {return InOtherData && (Base->Config->IsFinishing || Size>Base->Buffer_MaximumSize || Base->File_Offset+Base->Buffer_Offset+Size>Base->File_Size);};
    auto Id3v1_IsValid=[&](size_t Offset) //Ending the file, or title, artist and album without control characters before their NUL, year of digits, spaces or NUL bytes
    {
        if (Base->File_Offset+Base->Buffer_Offset+Offset+128==Base->File_Size)
            return true;
        const int8u* Tag=Base->Buffer+Base->Buffer_Offset+Offset;
        for (size_t Field=3; Field<93; Field+=30)
            for (size_t Pos=Field; Pos<Field+30 && Tag[Pos]; Pos++)
                if (Tag[Pos]<0x20)
                    return false;
        for (size_t Pos=93; Pos<97; Pos++)
            if ((Tag[Pos]<'0' || Tag[Pos]>'9') && Tag[Pos]!=' ' && Tag[Pos])
                return false;
        return true;
    };

    for (;;)
    {
        if (!Parser)
        {
            //Must have enough buffer for having header
            if (Base->Buffer_Offset+8>Base->Buffer_Size)
                return Base->IsSub; //If IsSub, we consider this is a complete block

            //Quick test of synchro
            int32u ID=CC3(Base->Buffer+Base->Buffer_Offset);
            int32u ID4=CC4(Base->Buffer+Base->Buffer_Offset);
            int64u ID8=CC8(Base->Buffer+Base->Buffer_Offset);
            if (ID==0x544147 && InOtherData) //"TAG" in other data: an ID3v1 tag, after its "TAG+" extended part if any, is text with a year, not binary data
            {
                size_t Tag_Offset=ID4==0x5441472B?227:0;
                size_t Test_Size=Tag_Offset+(Base->File_Size==(int64u)-1?128+1:97); //With an unknown size, up to the byte after the tag, to know whether the tag ends the data
                if (Base->Buffer_Offset+Test_Size>Base->Buffer_Size)
                {
                    if (IsNotTag(Test_Size))
                        break;
                    return false;
                }
                if ((Tag_Offset && CC3(Base->Buffer+Base->Buffer_Offset+Tag_Offset)!=0x544147) || !Id3v1_IsValid(Tag_Offset))
                    break;
            }
                 if (Base->File_Offset+Base->Buffer_Offset==ApeTagItems_Offset) //Items of an APE tag without header, after the jump back from its footer
            {
                ApeTagItems_Offset=(int64u)-1;
                Parser_Buffer_Size=ApeTagItems_Size;
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                if (Base->File_Offset_FirstSynched==(int64u)-1)
                    Base->Buffer_TotalBytes_FirstSynched_Max+=Parser_Buffer_Size;
                #ifdef MEDIAINFO_APETAG_YES
                    Parser=new File_ApeTag;
                #else
                    Parser=new File_Unknown;
                #endif
                Parser_Format=File__Analyze::Tags_ApeTag;
                Base->Element_Begin1("ApeTag");
            }
            else if ((ID==0x494433 || ID==0x656133) && Id3v2_Header_IsValid(Base->Buffer+Base->Buffer_Offset)) //"ID3" and "ea3" (found in OpenMG)
            {
                if (Base->Buffer_Offset+10>Base->Buffer_Size)
                {
                    if (IsNotTag(10))
                        break;
                    return false;
                }
                Parser_Buffer_Size=Id3v2_SizeFromHeader(Base->Buffer+Base->Buffer_Offset);
                if (InOtherData) //In other data, an ID3v2 header followed by neither a frame nor padding is not a tag
                {
                    size_t Test_Size=Parser_Buffer_Size<15?Parser_Buffer_Size:15;
                    if (Base->Buffer_Offset+Test_Size>Base->Buffer_Size)
                    {
                        if (IsNotTag(Test_Size))
                            break;
                        return false;
                    }
                    if (!Id3v2_FirstFrame_IsValid(Base->Buffer+Base->Buffer_Offset, Parser_Buffer_Size))
                        break;
                }
                if (ID==0x494433 && Base->Buffer[Base->Buffer_Offset+3]==4 && (Base->Buffer[Base->Buffer_Offset+5]&0x10)) //ID3v2.4 footer present, not in the tag size
                {
                    if (Base->Buffer_Offset+Parser_Buffer_Size+10>Base->Buffer_Size && Base->File_Offset+Base->Buffer_Offset+Parser_Buffer_Size+10<=Base->File_Size && !IsNotTag(Parser_Buffer_Size+10))
                        return false;
                    if (Base->Buffer_Offset+Parser_Buffer_Size+10<=Base->Buffer_Size && CC3(Base->Buffer+Base->Buffer_Offset+Parser_Buffer_Size)==0x334449) //"3DI"
                        Parser_Buffer_Size+=10;
                }
                if (Base->Buffer_Offset+Parser_Buffer_Size>Base->Buffer_Size)
                {
                    if (IsNotTag(Parser_Buffer_Size))
                        break;
                    return false;
                }
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                if (Base->File_Offset_FirstSynched==(int64u)-1)
                    Base->Buffer_TotalBytes_FirstSynched_Max+=Parser_Buffer_Size;
                #ifdef MEDIAINFO_ID3V2_YES
                    Parser=new File_Id3v2;
                #else
                    Parser=new File_Unknown;
                #endif
                Parser_Format=File__Analyze::Tags_Id3v2;
                Base->Element_Begin1("Id3v2");
            }
            else if (ID8==0x4150455441474558LL) //"APETAGEX"
            {
                if (Base->Buffer_Offset+32>Base->Buffer_Size)
                {
                    if (IsNotTag(32))
                        break;
                    return false;
                }
                Parser_Buffer_Size=LittleEndian2int32u(Base->Buffer+Base->Buffer_Offset+12); //Items and footer
                bool IsHeader=(LittleEndian2int32u(Base->Buffer+Base->Buffer_Offset+20)&0x20000000)?true:false;
                if (!IsHeader && LittleEndian2int32u(Base->Buffer+Base->Buffer_Offset+8)!=1000 && Parser_Buffer_Size>=32 && Base->File_Offset+Base->Buffer_Offset+32+Parser_Buffer_Size<=Base->File_Size && !IsNotTag((int64u)Parser_Buffer_Size+16)) //A header without the "is the header" flag has its footer at the end of the tag, APEv1 has no header
                {
                    if ((int64u)Base->Buffer_Offset+Parser_Buffer_Size+16>Base->Buffer_Size)
                        return false;
                    IsHeader=CC8(Base->Buffer+Base->Buffer_Offset+Parser_Buffer_Size)==0x4150455441474558LL && LittleEndian2int32u(Base->Buffer+Base->Buffer_Offset+Parser_Buffer_Size+12)==Parser_Buffer_Size;
                }
                if (IsHeader)
                    Parser_Buffer_Size+=32;
                else
                {
                    //Footer, after the items: the items are in the tag if they were skipped since the first non-zero byte after the last synchronization, and are not in another tag
                    if (Parser_Buffer_Size>32 && NotZero_Offset!=(int64u)-1 && NotZero_Offset+Parser_Buffer_Size-32<=Base->File_Offset+Base->Buffer_Offset && LastTag_End+Parser_Buffer_Size-32<=Base->File_Offset+Base->Buffer_Offset)
                    {
                        int64u Items_Offset=Base->File_Offset+Base->Buffer_Offset-(Parser_Buffer_Size-32);
                        if (Base->Buffer_Offset>=Parser_Buffer_Size-32)
                            Base->Buffer_Offset-=Parser_Buffer_Size-32; //Items still in the buffer, parsed with the footer
                        else if (Base->Status[File__Analyze::IsAccepted] && !Base->IsSub && Base->Config->File_IsSeekable_Get() && !Base->Config->IsFinishing && ApeTagItems_Offset!=Items_Offset) //Items no longer in the buffer, read again, once
                        {
                            ApeTagItems_Offset=Items_Offset;
                            ApeTagItems_Size=Parser_Buffer_Size;
                            Base->GoTo(Items_Offset, "Tags");
                            return false;
                        }
                        else
                        {
                            TagsSize+=Parser_Buffer_Size-32;
                            Parser_Buffer_Size=32;
                        }
                    }
                    else
                        Parser_Buffer_Size=32;
                }
                if (Base->Buffer_Offset+Parser_Buffer_Size>Base->Buffer_Size)
                {
                    if (IsNotTag(Parser_Buffer_Size))
                        break;
                    return false;
                }
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                if (Base->File_Offset_FirstSynched==(int64u)-1)
                    Base->Buffer_TotalBytes_FirstSynched_Max+=Parser_Buffer_Size;
                #ifdef MEDIAINFO_APETAG_YES
                    Parser=new File_ApeTag;
                #else
                    Parser=new File_Unknown;
                #endif
                Parser_Format=File__Analyze::Tags_ApeTag;
                Base->Element_Begin1("ApeTag");
            }
            else if (ID8==0x4C59524943534245LL) //"LYRICSBE"
            {
                if (Base->Buffer_Offset+16>Base->Buffer_Size)
                {
                    if (IsNotTag(16))
                        break;
                    return false;
                }
                //Searching for "LYRICS200", after the bytes already searched when waiting for more data
                size_t Search_Begin=Lyrics_Searched_Offset==Base->File_Offset+Base->Buffer_Offset && Lyrics_Searched_Size>8 && Lyrics_Searched_Size<=Base->Buffer_Size-Base->Buffer_Offset?Lyrics_Searched_Size-8:0;
                std::string Buf((const char*)(Base->Buffer+Base->Buffer_Offset+Search_Begin), Base->Buffer_Size-Base->Buffer_Offset-Search_Begin);
                size_t Pos2=Buf.find("LYRICS200");
                size_t Pos1=std::string::npos;
                if (Pos2==std::string::npos)
                    Pos1=Buf.find("LYRICSEND");
                if (Pos2!=std::string::npos)
                    Parser_Buffer_Size=Search_Begin+Pos2+9;
                else if (Pos1!=std::string::npos)
                    Parser_Buffer_Size=Search_Begin+Pos1+9;
                else
                {
                    if (InOtherData && (Base->Config->IsFinishing || Base->File_Offset+Base->Buffer_Size>=Base->File_Size || Base->Buffer_Size-Base->Buffer_Offset>=999999+15)) //No end marker up to the end of the data or in the largest Lyrics3v2 block (6-digit size and "LYRICS200" after the lyrics)
                        break;
                    Lyrics_Searched_Offset=Base->File_Offset+Base->Buffer_Offset;
                    Lyrics_Searched_Size=Base->Buffer_Size-Base->Buffer_Offset;
                    Parser_Buffer_Size=(size_t)(Base->File_Size-(Base->File_Offset+Base->Buffer_Offset));
                }
                if (Base->Buffer_Offset+Parser_Buffer_Size>Base->Buffer_Size)
                    return false;
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                if (Base->File_Offset_FirstSynched==(int64u)-1)
                    Base->Buffer_TotalBytes_FirstSynched_Max+=Parser_Buffer_Size;
                Parser_Format=File__Analyze::Tags_Lyrics3;
                if (Pos2!=std::string::npos)
                {
                    #ifdef MEDIAINFO_LYRICS3V2_YES
                        Parser=new File_Lyrics3v2;
                        ((File_Lyrics3v2*)Parser)->TotalSize=Parser_Buffer_Size;
                    #else
                        Parser=new File_Unknown;
                    #endif
                    Base->Element_Begin1("Lyrics2");
                }
                else if (Pos1!=std::string::npos)
                {
                    #ifdef MEDIAINFO_LYRICS3_YES
                        Parser=new File_Lyrics3;
                        ((File_Lyrics3*)Parser)->TotalSize=Parser_Buffer_Size;
                    #else
                        Parser=new File_Unknown;
                    #endif
                    Base->Element_Begin1("Lyrics");
                }
                else
                {
                    Parser=new File_Unknown;
                    Base->Element_Begin1("Problem");
                }
            }
            else if (ID4==0x5441472B) //"TAG+"
            {
                #ifdef MEDIAINFO_ID3_YES
                    Parser=new File_Id3;
                #else
                    Parser=new File_Unknown;
                #endif
                Parser_Buffer_Size=227+128;
                Parser_Format=File__Analyze::Tags_Id3v1;
                Base->Element_Begin1("Id3+");
            }
            else if (ID==0x544147) //"TAG"
            {
                #ifdef MEDIAINFO_ID3_YES
                    Parser=new File_Id3;
                #else
                    Parser=new File_Unknown;
                #endif
                Parser_Buffer_Size=128;
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                Parser_Format=File__Analyze::Tags_Id3v1;
                Base->Element_Begin1("Id3");
            }
            else if (Base->File_Offset+Base->Buffer_Offset==Lyrics3_Offset)
            {
                #ifdef MEDIAINFO_LYRICS3_YES
                    Parser=new File_Lyrics3;
                    ((File_Lyrics3*)Parser)->TotalSize=Lyrics3_Size;
                #else
                    Parser=new File__Analyze;
                #endif
                Parser_Buffer_Size=(size_t)Lyrics3_Size;
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                Parser_Format=File__Analyze::Tags_Lyrics3;
                Base->Element_Begin1("Lyrics3");
            }
            else if (Base->File_Offset+Base->Buffer_Offset==Lyrics3v2_Offset)
            {
                #ifdef MEDIAINFO_LYRICS3V2_YES
                    Parser=new File_Lyrics3v2;
                    ((File_Lyrics3v2*)Parser)->TotalSize=Lyrics3v2_Size;
                #else
                    Parser=new File_Unknown;
                #endif
                Parser_Buffer_Size=(size_t)Lyrics3v2_Size;
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                Parser_Format=File__Analyze::Tags_Lyrics3;
                Base->Element_Begin1("Lyrics3v2");
            }
            else if (Base->File_Offset+Base->Buffer_Offset==ApeTag_Offset)
            {
                #ifdef MEDIAINFO_APETAG_YES
                    Parser=new File_ApeTag;
                #else
                    Parser=new File_Unknown;
                #endif
                if (!TagSizeIsFinal)
                    File_BeginTagSize+=Parser_Buffer_Size;
                Parser_Buffer_Size=(size_t)ApeTag_Size;
                Parser_Format=File__Analyze::Tags_ApeTag;
                Base->Element_Begin1("ApeTag");
            }
            else if (Base->File_Offset+Base->Buffer_Offset==Id3v2_Offset)
            {
                Parser=new File_Unknown; //Footer without its header, the content is not trusted
                Parser_Buffer_Size=(size_t)Id3v2_Size;
                Parser_Format=File__Analyze::Tags_Id3v2;
                Base->Element_Begin1("Id3v2");
            }
            else
                break;
            Base->Open_Buffer_Init(Parser);
        }

        //We continue
        if (Parser)
        {
            if (!Parser_Buffer_Size)
            {
                Base->Element_End0();
                delete Parser; Parser=NULL;
                return false; //Probably stuck in a loop, exit
            }
            int64u Size_ToParse=(Parser_Buffer_Size<Base->Buffer_Size-Base->Buffer_Offset)?Parser_Buffer_Size:(Base->Buffer_Size-Base->Buffer_Offset);
            Base->Open_Buffer_Continue(Parser, Base->Buffer+Base->Buffer_Offset, (size_t)Size_ToParse);
            Base->Buffer_Offset+=(size_t)Size_ToParse;
            TagsSize+=Size_ToParse;
            Parser_Buffer_Size-=(size_t)Size_ToParse;
            if (Parser->Status[File__Analyze::IsFinished] || Parser_Buffer_Size==0)
            {
                Base->Merge_Tags(*Parser, Parser_Format); //General part, also when the stream is not yet detected
                if (Base->Status[File__Analyze::IsAccepted] && Parser->Count_Get(Stream_General)>0)
                {
                    if (!Base->Status[File__Analyze::IsFilled])
                        Base->Fill();
                    Parser->Read_Buffer_Finalize();
                    Parser_Merge(*Parser, Parser_Format);
                    delete Parser; Parser=NULL;
                }
                else
                {
                    Parser_Streams_Fill.push_back(Parser);
                    Parser_Streams_Fill_Format.push_back(Parser_Format);
                    Parser=NULL;
                }
                if (Parser_Buffer_Size)
                {
                    Base->Skip_XX(Parser_Buffer_Size,           "Data continued");
                    TagsSize+=Parser_Buffer_Size;
                }
                Base->Element_Show();
                Base->Element_End0();
                LastTag_End=Base->File_Offset+Base->Buffer_Offset;
            }
            else
                break;
        }
    }

    return true;
}

//***************************************************************************
// Streams
//***************************************************************************

//---------------------------------------------------------------------------
size_t File__Tags_Helper::Stream_Prepare(stream_t StreamKind)
{
    if (Base->Count_Get(StreamKind))
        return 1; //Only one is permited
    return Base->Stream_Prepare(StreamKind);
}

//***************************************************************************
// End
//***************************************************************************

//---------------------------------------------------------------------------
void File__Tags_Helper::GoTo (int64u GoTo, const char* ParserName)
{
    //Tags before the stream, if the parser does not merge them when it fills its streams
    if (Base->Status[File__Analyze::IsAccepted] && !Parser_Streams_Fill.empty())
    {
        if (!Base->Status[File__Analyze::IsFilled])
            Base->Fill();
        Streams_Fill();
    }

    if (Base->IsSub)
    {
        Base->GoTo(GoTo, ParserName);
        return;
    }

    //Normal Data_GoTo;

    //Configuring
    bool IsContinued=SearchingForEndTags;
    if (!SearchingForEndTags)
    {
        if (TagSizeIsFinal) //End tags already searched, the parser was already sent to them
        {
            Base->GoTo(GoTo, ParserName);
            return;
        }
        if (GoTo==(int64u)-1)
            JumpTo_WantedByParser=Base->File_Offset+Base->Buffer_Offset;
        else
            JumpTo_WantedByParser=GoTo;
        SearchingForEndTags=true;
    }

    //Trying to parse tags
    while (!TagSizeIsFinal && DetectBeginOfEndTags_Test());

    //If a jump is requested
    if (!TagSizeIsFinal)
    {
        if (Base->File_GoTo==(int64u)-1)
        {
            if (IsContinued)
                Base->Element_WaitForMoreData(); //The bytes to test continue after the end of the buffer
            else
                Base->GoTo(Base->File_Offset, "Tags detection"); //The bytes to test must not be parsed by the parser, starting again from the buffer start
        }
        return;
    }

    //Positionning (if finnished)
    if (TagSizeIsFinal)
    {
        if (JumpTo_WantedByParser!=(int64u)-1)
        {
            if (JumpTo_WantedByParser<Id3v1_Size+Lyrics3_Size+Lyrics3v2_Size+ApeTag_Size+Id3v2_Size)
                Base->GoTo(JumpTo_WantedByParser, ParserName);
            else
                Base->GoTo(JumpTo_WantedByParser-Id3v1_Size-Lyrics3_Size-Lyrics3v2_Size-ApeTag_Size-Id3v2_Size, ParserName);
        }
        SearchingForEndTags=false;
    }
    else
        Base->GoTo(GoTo, ParserName);
}

//---------------------------------------------------------------------------
void File__Tags_Helper::GoToFromEnd (int64u GoToFromEnd, const char* ParserName)
{
    if (Base->File_Size==(int64u)-1 && !Base->IsSub)
    {
        //No position from the end of a stream of unknown size: no jump and no search of the end tags, a finished parser skips the data up to its end, which gives the file size
        if (!GoToFromEnd)
        {
            SkippingUpToEnd=true;
            Base->GoTo(Base->File_Offset+Base->Buffer_Size);
        }
        return;
    }

    if (GoToFromEnd>Base->File_Size)
    {
        if (ParserName)
        {
            bool MustElementBegin=Base->Element_Level?true:false;
            if (Base->Element_Level>0)
                Base->Element_End0(); //Element
            Base->Info(std::string(ParserName)+", wants to go to somewhere, but not valid");
            if (MustElementBegin)
                Base->Element_Level++;
        }
        Finish(ParserName);
        return;
    }

    GoTo(Base->File_Size-GoToFromEnd, ParserName);
}

//---------------------------------------------------------------------------
void File__Tags_Helper::Accept (const char* ParserName)
{
    Base->Accept(ParserName);
}

//---------------------------------------------------------------------------
void File__Tags_Helper::Reject (const char* ParserName)
{
    Base->Reject(ParserName);
}

//---------------------------------------------------------------------------
void File__Tags_Helper::Finish (const char* ParserName)
{
    if (ParserName)
    {
        bool MustElementBegin=Base->Element_Level?true:false;
        if (Base->Element_Level>0)
            Base->Element_End0(); //Element
        Base->Info(std::string(ParserName)+", finished but searching tags");
        if (MustElementBegin)
            Base->Element_Level++;
    }

    GoToFromEnd(0, ParserName);
}

//---------------------------------------------------------------------------
bool File__Tags_Helper::DetectBeginOfEndTags_Test()
{
        TagSizeIsFinal=true;

        //Id3v1
        if (Id3v1_Size==0 && File_EndTagSize==0 && Base->File_Size>=128) //Only one, at the end, larger than 128 bytes
        {
            int64u Begin=Base->File_Size>=128+32?Base->File_Size-128-32:0; //32 to be able to quickly see another tag system
            if (Base->File_Offset>Begin) //Must be at least at the end less 128 bytes
            {
                Base->GoTo(Begin, "Tags detection");
                TagSizeIsFinal=false;
                return false;
            }

            if (Base->File_Offset+Base->Buffer_Size<Base->File_Size) //Must be at least at the end less 128 bytes of tags
            {
                if (Base->File_Offset<Begin)
                    Base->GoTo(Begin, "Tags detection");
                TagSizeIsFinal=false;
                return false;
            }

            if (CC3(Base->Buffer+((size_t)((Base->File_Size-128)-Base->File_Offset)))==CC3("TAG"))
            {
                Id3v1_Size=128;
                File_EndTagSize+=128;
                Id3v1_Offset=Base->File_Size-File_EndTagSize;
                TagSizeIsFinal=false;
            }
        }

        //Lyrics3
        if (Lyrics3_Size==0 && Base->File_Size>=File_EndTagSize+9) //Only one, larger than File_EndTagSize+15 bytes
        {
            if (Base->File_Offset>Base->File_Size-File_EndTagSize-9) //Must be at the end less 15 bytes
            {
                Base->GoTo(Base->File_Size-File_EndTagSize-9, "Tags");
                TagSizeIsFinal=false;
                return false;
            }

            if (Base->File_Offset+Base->Buffer_Size<Base->File_Size-File_EndTagSize) //Must be at the end less File_EndTagSize+9 bytes plus 9 bytes of tags
            {
                TagSizeIsFinal=false;
                return false;
            }

            if (CC8(Base->Buffer+((size_t)((Base->File_Size-File_EndTagSize-9)-Base->File_Offset)))==CC8("LYRICSEN"))
            {
                //Must find the beginning, 5100 bytes before
                int64u Begin=Base->File_Size-File_EndTagSize>=5100?Base->File_Size-File_EndTagSize-5100:0;
                if (Base->File_Offset>Begin) //Must be at the end less 15 bytes
                {
                    Base->GoTo(Begin, "Tags");
                    TagSizeIsFinal=false;
                    return false;
                }

                if (Base->File_Offset+Base->Buffer_Size<Base->File_Size-File_EndTagSize) //Must be at the end less File_EndTagSize
                {
                    TagSizeIsFinal=false;
                    return false;
                }

                //Searching for "LYRICSBEGIN"
                std::string Buf((const char*)(Base->Buffer+Base->Buffer_Offset), Base->Buffer_Size-Base->Buffer_Offset);
                size_t Pos=Buf.find("LYRICSBEGIN");
                if (Pos!=std::string::npos)
                {
                    Lyrics3_Size=Base->File_Size-File_EndTagSize-(Base->File_Offset+Base->Buffer_Offset+Pos);
                    File_EndTagSize+=Lyrics3_Size;
                    Lyrics3_Offset=Base->File_Size-File_EndTagSize;
                    TagSizeIsFinal=false;
                }
            }
        }

        //Lyrics3v2
        if (Lyrics3v2_Size==0 && Base->File_Size>=File_EndTagSize+15) //Only one, larger than File_EndTagSize+15 bytes
        {
            if (Base->File_Offset>Base->File_Size-File_EndTagSize-15) //Must be at the end less 15 bytes
            {
                Base->GoTo(Base->File_Size-File_EndTagSize-15, "Tags");
                TagSizeIsFinal=false;
                return false;
            }

            if (Base->File_Offset+Base->Buffer_Size<Base->File_Size-File_EndTagSize) //Must be at the end less File_EndTagSize
            {
                TagSizeIsFinal=false;
                return false;
            }

            if (CC8(Base->Buffer+((size_t)((Base->File_Size-File_EndTagSize-15+6)-Base->File_Offset)))==CC8("LYRICS20"))
            {
                Lyrics3v2_Size=Ztring((const char*)(Base->Buffer+((size_t)((Base->File_Size-File_EndTagSize-15)-Base->File_Offset))), 6).To_int32u()+15;
                File_EndTagSize+=Lyrics3v2_Size;
                Lyrics3v2_Offset=Base->File_Size-File_EndTagSize;
                TagSizeIsFinal=false;
            }
        }

        //ApeTag
        if (ApeTag_Size==0 && Base->File_Size>=File_EndTagSize+32) //Only one, larger than File_EndTagSize+32 bytes
        {
            if (Base->File_Offset>Base->File_Size-File_EndTagSize-32) //Must be at the end less 32 bytes
            {
                Base->GoTo(Base->File_Size-File_EndTagSize-32, "Tags");
                TagSizeIsFinal=false;
                return false;
            }

            if (Base->File_Offset+Base->Buffer_Size<Base->File_Size-File_EndTagSize) //Must be at the end less File_EndTagSize+15 bytes plus 15 bytes of tags
            {
                if (Base->File_Offset!=Base->File_Size-File_EndTagSize-32)
                    Base->GoTo(Base->File_Size-File_EndTagSize-32, "Tags");
                TagSizeIsFinal=false;
                return false;
            }

            if (CC8(Base->Buffer+((size_t)((Base->File_Size-File_EndTagSize-32)-Base->File_Offset)))==CC8("APETAGEX"))
            {
                ApeTag_Size=LittleEndian2int32u(Base->Buffer+((size_t)((Base->File_Size-File_EndTagSize-32+12)-Base->File_Offset)));
                if (ApeTag_Size<32 || LastTag_End+ApeTag_Size>Base->File_Size-File_EndTagSize)
                    ApeTag_Size=32; //Malformed size, the footer alone
                else if (LittleEndian2int32u(Base->Buffer+((size_t)((Base->File_Size-File_EndTagSize-32+8)-Base->File_Offset)))!=1000 && (LittleEndian2int32u(Base->Buffer+((size_t)((Base->File_Size-File_EndTagSize-32+20)-Base->File_Offset)))&0x80000000) && LastTag_End+ApeTag_Size+32<=Base->File_Size-File_EndTagSize) //Contains a header, not in the tag size, APEv1 has no header
                    ApeTag_Size+=32;
                File_EndTagSize+=ApeTag_Size;
                ApeTag_Offset=Base->File_Size-File_EndTagSize;
                TagSizeIsFinal=false;
            }
        }

        //Id3v2, with a footer
        if (Id3v2_Size==0 && Base->File_Size>=File_EndTagSize+20)
        {
            if (Base->File_Offset>Base->File_Size-File_EndTagSize-10)
            {
                Base->GoTo(Base->File_Size-File_EndTagSize-10, "Tags");
                TagSizeIsFinal=false;
                return false;
            }

            if (Base->File_Offset+Base->Buffer_Size<Base->File_Size-File_EndTagSize)
            {
                if (Base->File_Offset!=Base->File_Size-File_EndTagSize-10)
                    Base->GoTo(Base->File_Size-File_EndTagSize-10, "Tags");
                TagSizeIsFinal=false;
                return false;
            }

            const int8u* Footer=Base->Buffer+(size_t)((Base->File_Size-File_EndTagSize-10)-Base->File_Offset);
            if (CC3(Footer)==0x334449 && Footer[3]==4 && Footer[4]!=0xFF && (Footer[5]&0x10) && !((Footer[6]|Footer[7]|Footer[8]|Footer[9])&0x80)) //"3DI"
            {
                int32u Size=BigEndian2int32u(Footer+6);
                int64u Tag_Size=(((Size>>0)&0x7F)
                               | ((Size>>1)&0x3F80)
                               | ((Size>>2)&0x1FC000)
                               | ((Size>>3)&0x0FE00000))
                               +20;
                if (Tag_Size<=Base->File_Size-File_EndTagSize)
                {
                    Id3v2_Size=Tag_Size;
                    File_EndTagSize+=Id3v2_Size;
                    Id3v2_Offset=Base->File_Size-File_EndTagSize;
                    TagSizeIsFinal=false;
                }
            }
        }

        //Finished
        return true;
}

//***************************************************************************
// C++
//***************************************************************************

} //NameSpace

