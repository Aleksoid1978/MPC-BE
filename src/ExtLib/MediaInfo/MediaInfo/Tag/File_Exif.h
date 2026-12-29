/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about EXIF tags and MPF tags
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_Exif
#define MediaInfo_File_Exif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include <memory>
#include <set>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//MP Entries
struct mp_entry
{
    int32u ImgAttribute;
    int32u ImgSize;
    int32u ImgOffset;
    int16u DependentImg1EntryNo;
    int16u DependentImg2EntryNo;

    std::string Type() const;
};
typedef std::vector<mp_entry> mp_entries;

//***************************************************************************
// Class File_Exif
//***************************************************************************

class File_Exif : public File__Analyze
{
public:
    //In
    bool FromHeif = false;
    bool IgnoreOrientation = false; //e.g. JPEG XL, the orientation is in the codestream
    mp_entries* MPEntries = nullptr;

    //Out
    bool Apple_HDR_Present = false; //Apple maker note HDRHeadroom (33) or HDRGain (48) present, a missing one is considered as 0
    float64 Apple_HDRHeadroom = 0;
    float64 Apple_HDRGain = 0;

protected :
    //Streams management
    void Streams_Finish() override;

    //Buffer - File header
    void FileHeader_Parse() override;

    //Buffer - Per element
    void Header_Parse() override;
    void Data_Parse() override;

    //Elements
    void Read_Directory();
    void MulticodeString(ZtringList& Info);
    void Thumbnail();
    void Makernote();
    void ICC_Profile();
    void XMP();
    void PhotoshopImageResources();
    void IPTC_NAA();

    //Temp
    struct ifditem
    {
        int16u Tag;
        int16u Type;
        int32u Count;
    };
    typedef std::map<int32u, ifditem> ifditems; //Key is byte offset
    ifditems IfdItems;
    typedef std::map<int16u, ZtringList> infos; //Key is tag value
    std::map<int8u, infos> Infos; // Key is the kind of IFD
    std::map<int32u, int8u> IFD_Offsets; // Value is the kind of IFD
    std::set<int32u> MPF_IFD_Offsets; // MPF IFDs are chained to MPF IFDs
    bool MPF_ImageUIDList_IsParsed = false;
    std::unique_ptr<File__Analyze> ICC_Parser;
    int64u ExpectedFileSize = 0;
    int64s OffsetFromContainer = 0;
    int8u currentIFD = 0;
    bool LittleEndian = false;
    bool IsMakernote = false;
    int32u MakernoteOffset = 0;
    bool HasFooter = false;

    //Helpers
    void Get_X2(int16u& Info, const char* Name);
    void Get_X4(int32u& Info, const char* Name);
    #define Info_X2(_INFO, _NAME)   int16u  _INFO; Get_X2  (_INFO, _NAME)
    #define Info_X4(_INFO, _NAME)   int32u  _INFO; Get_X4  (_INFO, _NAME)
    void Get_IFDOffset(int8u KindOfIFD = (int8u)-1);
    void GetValueOffsetu(ifditem& IfdItem);
    void GoToOffset(int64u GoTo_);
};

} //NameSpace

#endif
