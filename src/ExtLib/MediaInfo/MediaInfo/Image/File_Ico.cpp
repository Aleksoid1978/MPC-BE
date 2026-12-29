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
#if defined(MEDIAINFO_ICO_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_Ico.h"
#if defined(MEDIAINFO_BMP_YES)
    #include "MediaInfo/Image/File_Bmp.h"
#endif
#if defined(MEDIAINFO_PNG_YES)
    #include "MediaInfo/Image/File_Png.h"
#endif
#include <algorithm>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Ico::File_Ico()
{
    IcoDataSize=0;
    Directory_End=0;
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Ico::Streams_Fill()
{
    Fill(Stream_General, 0, General_Format, Type==1?"ICO":"CUR");

    for (size_t Pos=0; Pos<Streams.size(); Pos++)
    {
        Stream_Prepare(Stream_Image);
        Fill(Stream_Image, StreamPos_Last, Image_Format, Type==1?"ICO":"CUR");
        Fill(Stream_Image, StreamPos_Last, Image_Width, Streams[Pos].Width?Streams[Pos].Width:256);
        Fill(Stream_Image, StreamPos_Last, Image_Height, Streams[Pos].Height?Streams[Pos].Height:256);
        if (Type==1 && Streams[Pos].BitsPerPixel)
            Fill(Stream_Image, StreamPos_Last, Image_BitDepth, Streams[Pos].BitsPerPixel);
        Fill(Stream_Image, StreamPos_Last, Image_StreamSize, Streams[Pos].Size);
        if (Parsers[Pos])
        {
            Merge(*Parsers[Pos], Stream_Image, 0, StreamPos_Last);
            Fill(Stream_Image, StreamPos_Last, Image_StreamSize, Streams[Pos].Size, 10, true); //Whole image data, the image parser may exclude its headers
        }
    }
}

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Ico::FileHeader_Begin()
{
    //Element_Size
    if (Buffer_Size<4)
        return false; //Must wait for more data

    if (CC2(Buffer) || (LittleEndian2int16u(Buffer+2)!=1 && LittleEndian2int16u(Buffer+2)!=2))
    {
        Reject("ICO");
        return false;
    }

    //All should be OK...
    return true;
}

//---------------------------------------------------------------------------
void File_Ico::FileHeader_Parse()
{
    //Parsing
    Skip_L2(                                                    "Reserved");
    Get_L2 (Type,                                               "Type");
    Get_L2 (Count,                                              "Count");

    FILLING_BEGIN();
        if (!Count)
            Reject("ICO");
        Directory_End=6+16*(int32u)Count;
    FILLING_END();
}

//***************************************************************************

// Buffer - Per element
//***************************************************************************
//---------------------------------------------------------------------------
void File_Ico::Header_Parse()
{
    if (Count)
    {
        Header_Fill_Size(16);
        Header_Fill_Code(0, "Directory");
    }
    else if (Images_Pos>=Images.size())
    {
        //All images are parsed but the parsing continues up to the end of the file (e.g. ParseSpeed at 1)
        Header_Fill_Size(Buffer_Size-Buffer_Offset);
        Header_Fill_Code(2, "Data");
    }
    else
    {
        Header_Fill_Size(Streams[Images[Images_Pos]].Size);
        Header_Fill_Code(1, "Image");
    }
}

//---------------------------------------------------------------------------
void File_Ico::Data_Parse()
{
    switch (Element_Code)
    {
        case 0 : Directory(); break;
        case 1 : Image(); break;
        case 2 : Skip_XX(Element_Size,                          "Data"); break;
        default: ;
    }
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Ico::Directory()
{
    //Parsing
    int32u Size, Offset;
    int16u BitsPerPixel;
    int8u Width, Height;
    Get_L1 (Width,                                      "Width");
    Get_L1 (Height,                                     "Height");
    Skip_L1(                                            "Colour count");
    Skip_L1(                                            "Reserved");
    Skip_L2(                                            Type==1?"Colour planes":"X hotspot");
    Get_L2 (BitsPerPixel,                               Type==1?"Bits per pixel":"Y hotspot");
    Get_L4 (Size,                                       "Size of the bitmap data");
    Get_L4 (Offset,                                     "Offset of the bitmap data");

    FILLING_BEGIN_PRECISE();
        stream Stream;
        Stream.Width=Width;
        Stream.Height=Height;
        Stream.BitsPerPixel=BitsPerPixel;
        Stream.Size=Size;
        Stream.Offset=Offset;
        Streams.push_back(Stream);

        IcoDataSize+=Size;
        if (Offset>File_Size || File_Offset+Buffer_Offset+Element_Size+IcoDataSize>File_Size || (File_Size==(int64u)-1 && Offset<Directory_End))
            Reject("ICO");
        Count--;
        if (Count==0)
        {
            int64u Data_End;
            if (File_Size==(int64u)-1)
            {
                //Without the file size, the bitmap data must follow the directory without gap or overlap
                std::vector<stream> Streams_Sorted(Streams);
                std::sort(Streams_Sorted.begin(), Streams_Sorted.end(), [](const stream& A, const stream& B) {return A.Offset<B.Offset;});
                Data_End=Directory_End;
                for (const auto& Stream_Sorted : Streams_Sorted)
                {
                    if (Stream_Sorted.Offset!=Data_End)
                    {
                        Data_End=(int64u)-1;
                        break;
                    }
                    Data_End+=Stream_Sorted.Size;
                }
            }
            else
                Data_End=File_Size;
            if (File_Offset+Buffer_Offset+Element_Size+IcoDataSize!=Data_End)
                Reject("ICO");
            else
            {
                for (size_t Pos=0; Pos<Streams.size(); Pos++)
                    if (Streams[Pos].Size)
                        Images.push_back(Pos);
                std::stable_sort(Images.begin(), Images.end(), [this](size_t A, size_t B) {return Streams[A].Offset<Streams[B].Offset;});
                Parsers.resize(Streams.size());
                Accept("ICO");
                Image_GoTo();
            }
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Ico::Image()
{
    File__Analyze* Parser=nullptr;
    if (Element_Size>=8 && CC8(Buffer+Buffer_Offset)==0x89504E470D0A1A0AULL)
    {
        #if defined(MEDIAINFO_PNG_YES)
            Parser=new File_Png;
        #endif
    }
    else
    {
        #if defined(MEDIAINFO_BMP_YES)
            auto Parser_Bmp=new File_Bmp;
            Parser_Bmp->FromIco=true;
            Parser=Parser_Bmp;
        #endif
    }
    if (Parser)
    {
        Parsers[Images[Images_Pos]].reset(Parser);
        Open_Buffer_Init(Parser, Element_Size);
        Open_Buffer_Continue(Parser);
        Open_Buffer_Finalize(Parser);
    }
    else
        Skip_XX(Element_Size,                                   "Data");

    Images_Pos++;
    Image_GoTo();
}

//---------------------------------------------------------------------------
void File_Ico::Image_GoTo()
{
    if (Images_Pos>=Images.size())
    {
        Finish("ICO");
        return;
    }

    //Images may be in any order, overlap or share their data
    auto Offset=Streams[Images[Images_Pos]].Offset;
    if (Offset!=File_Offset+Buffer_Offset+Element_Size)
        GoTo(Offset);
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
