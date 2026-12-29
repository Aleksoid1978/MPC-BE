/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about EXR files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_ExrH
#define MediaInfo_File_ExrH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Exr
//***************************************************************************

class File_Exr : public File__Analyze
{
public :
    //In
    stream_t            StreamKind=Stream_Image; //Kind of the stream if parsed in a container

    //Out
    #if MEDIAINFO_CONFORMANCE
    struct header_attribute
    {
        std::string     Name;
        std::string     Type;
        std::string     Value;
    };
    std::vector<header_attribute> Header_Attributes; //Attributes of the header of the first image, in their order
    int32u              Header_Version=0; //Version field of the first image
    bool                Header_IsComplete=false; //The null byte at the end of the header of the first image is parsed
    conformance::id     Header_Error=conformance::None; //Why the header is not parsed until its end, if known
    conformance::args   Header_Error_Args;
    #endif //MEDIAINFO_CONFORMANCE

    //Constructor/Destructor
    File_Exr();

private :
    //Streams management
    void Streams_Accept();

    //Buffer - Demux
    #if MEDIAINFO_DEMUX
    bool Demux_UnpacketizeContainer_Test() {return Demux_UnpacketizeContainer_Test_OneFramePerFile();}
    #endif //MEDIAINFO_DEMUX

    //Buffer - File header
    bool FileHeader_Begin();
    void FileHeader_Parse();

    //Buffer - Global
    void Read_Buffer_Unsynched() {Read_Buffer_Unsynched_OneFramePerFile();}
    #if MEDIAINFO_SEEK
    size_t Read_Buffer_Seek (size_t Method, int64u Value, int64u ID) {return Read_Buffer_Seek_OneFramePerFile(Method, Value, ID);}
    #endif //MEDIAINFO_SEEK

    //Buffer - Per element
    bool Header_Begin();
    void Header_Parse();
    void Data_Parse();

    //Elements
    void ImageData();
    void channels();
    void comments();
    void compression();
    void dataWindow();
    void displayWindow();
    void framesPerSecond();
    void pixelAspectRatio();
    void timeCode();

    //Temp
    std::string         name;
    std::string         type;
    size_t              name_End;
    size_t              type_End;
    int64u              ImageData_End;
    bool                LongName;
    bool                ImageData_IsParsed=false; //In a container, the next element is the file header of the next image
    int64u              DataWindow_Width=0; //Size of the stored image
    int64u              DataWindow_Height=0;
};

} //NameSpace

#endif
