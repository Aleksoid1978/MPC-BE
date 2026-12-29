/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about JPEG files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_JpegH
#define MediaInfo_File_JpegH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include <memory>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_Jpeg
//***************************************************************************

class jp2k_passes;

class File_Jpeg : public File__Analyze
{
public :
    //In
    stream_t StreamKind;
    bool     Interlaced;
    int8u    MxfContentKind;
    #if MEDIAINFO_DEMUX
    float64  FrameRate;
    #endif //MEDIAINFO_DEMUX

    //Out
    #if MEDIAINFO_CONFORMANCE
    std::map<int16u, std::string> Jp2k_MainHeader; //JPEG 2000 main header of the first codestream, key is the marker, value is the content of the marker segment, empty if only the presence is needed
    std::set<int16u> Jp2k_MainHeader_Differences; //Markers whose segment is not the same in the next codestreams
    int64u Jp2k_Codestream_Count = 0; //Count of JPEG 2000 codestreams parsed
    std::vector<std::string> Jp2k_MainHeader_COCs; //COC marker segments of the main header of the first codestream
    std::vector<std::string> Jp2k_MainHeader_QCCs; //QCC marker segments of the main header of the first codestream
    std::set<int16u> Jp2k_TilePartHeader_Markers; //Markers of the tile-part headers of the first codestream
    size_t Jp2k_TileParts_Count = 0; //Count of tile-parts of the first codestream, 0 if they are not all found
    #endif //MEDIAINFO_CONFORMANCE

    //Constructor/Destructor
    File_Jpeg();
    ~File_Jpeg();

private :
    struct seek_item {
        string Type[2];
        string MuxingMode[2];
        string Mime{};
        int64u Size{};
        int64u Padding{};
        int64u DependsOnFileOffset = 0;
        size_t DependsOnStreamPos = 0;
        bool IsParsed = false;
    };

    //Streams management
    void Streams_Accept();
    void Streams_Accept_PerImage(const seek_item& Item);
    void Streams_Finish();
    void Streams_Finish_PerImage();

    //Buffer - File header
    bool FileHeader_Begin();

    //Buffer - Synchro
    bool Synchronize();
    bool Synched_Test();
    void Synched_Init();

    //Buffer - Demux
    #if MEDIAINFO_DEMUX
    bool Demux_UnpacketizeContainer_Test();
    #endif //MEDIAINFO_DEMUX

    //Buffer - Global
    void Read_Buffer_Unsynched();
    void Read_Buffer_Continue();
    #if MEDIAINFO_SEEK
    size_t Read_Buffer_Seek (size_t Method, int64u Value, int64u ID) {return Read_Buffer_Seek_OneFramePerFile(Method, Value, ID);}
    #endif //MEDIAINFO_SEEK

    //Buffer - Per element
    void Header_Parse();
    bool Header_Parser_Fill_Size();
    void Data_Parse();

    //Elements
    void TEM () { Data_Common(); };
    void RE30() { Data_Common(); };
    void RE31() { Data_Common(); };
    void RE32() { Data_Common(); };
    void RE33() { Data_Common(); };
    void RE34() { Data_Common(); };
    void RE35() { Data_Common(); };
    void RE36() { Data_Common(); };
    void RE37() { Data_Common(); };
    void RE38() { Data_Common(); };
    void RE39() { Data_Common(); };
    void RE3A() { Data_Common(); };
    void RE3B() { Data_Common(); };
    void RE3C() { Data_Common(); };
    void RE3D() { Data_Common(); };
    void RE3E() { Data_Common(); };
    void RE3F() { Data_Common(); };
    void RE44() {}
    void SOC () { Data_Common(); };
    void CAP ();
    void SIZ ();
    void COD ();
    void COC ();
    void TLM () { Data_Common(); };
    void PLM () { Data_Common(); };
    void PLT () { Data_Common(); };
    void CPF () { Data_Common(); };
    void QCD ();
    void QCC () { Data_Common(); };
    void RGN () { Data_Common(); };
    void POC () { Data_Common(); };
    void PPM () { Data_Common(); };
    void PPT () { Data_Common(); };
    void CRG () { Data_Common(); };
    void CME ();
    void SEC () { Data_Common(); };
    void EPB () { Data_Common(); };
    void ESD () { Data_Common(); };
    void EPC () { Data_Common(); };
    void RED () { Data_Common(); };
    void SOT () { Jp2k_SOT_Parsed=true; Data_Common(); };
    void SOP () { Data_Common(); };
    void EPH () { Data_Common(); };
    void SOD ();
    void ISEC() { Data_Common(); };
    void SOF_(int8u Encoding);
    void SOF0() {SOF_(0x0);};
    void SOF1() {SOF_(0x1);};
    void SOF2() {SOF_(0x2);};
    void SOF3() {SOF_(0x3);}
    void DHT () { Data_Common(); };
    void SOF5() {SOF_(0x5);}
    void SOF6() {SOF_(0x6);}
    void SOF7() {SOF_(0x7);}
    void JPG () { Data_Common(); };
    void SOF9() {SOF_(0x9);}
    void SOFA() {SOF_(0xA);}
    void SOFB() {SOF_(0xB);}
    void DAC () { Data_Common(); };
    void SOFD() {SOF_(0xD);}
    void SOFE() {SOF_(0xE);}
    void SOFF() {SOF_(0xF);}
    void RST0() { Data_Common(); };
    void RST1() { Data_Common(); };
    void RST2() { Data_Common(); };
    void RST3() { Data_Common(); };
    void RST4() { Data_Common(); };
    void RST5() { Data_Common(); };
    void RST6() { Data_Common(); };
    void RST7() { Data_Common(); };
    void SOI () { Data_Common(); };
    void EOI () { Data_Common(); };
    void SOS ();
    void DQT () { Data_Common(); };
    void DNL () { Data_Common(); };
    void DRI () { Data_Common(); };
    void DHP () { Data_Common(); };
    void EXP () { Data_Common(); };
    void APP0();
    void APP0_AVI1();
    void APP0_JFIF();
    void APP0_JFFF();
    void APP0_JFFF_JPEG();
    void APP0_JFFF_1B();
    void APP0_JFFF_3B();
    void APP1();
    void APP1_EXIF();
    void APP1_XMP();
    void APP1_XMP_Extension();
    void APP2();
    void APP2_ICC_PROFILE();
    void APP2_ISO21496_1();
    void APP2_MPF();
    void APP3() {Skip_XX(Element_Size, "Data");}
    void APP4() {Skip_XX(Element_Size, "Data");}
    void APP5() {Skip_XX(Element_Size, "Data");}
    void APP6() {Skip_XX(Element_Size, "Data");}
    void APP7() {Skip_XX(Element_Size, "Data");}
    void APP8() {Skip_XX(Element_Size, "Data");}
    void APP9() {Skip_XX(Element_Size, "Data");}
    void APPA() {Skip_XX(Element_Size, "Data");}
    void APPB();
    void APPB_JPEGXT();
    void APPB_JPEGXT_JUMB(int16u Instance, int32u SequenceNumber);
    void APPC() {Skip_XX(Element_Size, "Data");}
    void APPD();
    void APPE();
    void APPE_Adobe0();
    void APPF() {Skip_XX(Element_Size, "Data");}
    void JPG0() {Skip_XX(Element_Size, "Data");}
    void JPG1() {Skip_XX(Element_Size, "Data");}
    void JPG2() {Skip_XX(Element_Size, "Data");}
    void JPG3() {Skip_XX(Element_Size, "Data");}
    void JPG4() {Skip_XX(Element_Size, "Data");}
    void JPG5() {Skip_XX(Element_Size, "Data");}
    void JPG6() {Skip_XX(Element_Size, "Data");}
    void JPG7() {Skip_XX(Element_Size, "Data");}
    void JPG8() {Skip_XX(Element_Size, "Data");}
    void JPG9() {Skip_XX(Element_Size, "Data");}
    void JPGA() {Skip_XX(Element_Size, "Data");}
    void JPGB() {Skip_XX(Element_Size, "Data");}
    void JPGC() {Skip_XX(Element_Size, "Data");}
    void JPGD() {Skip_XX(Element_Size, "Data");}
    void COM();
    
    //Helpers
    void Data_Common();
    void GainMap_Merge(size_t StreamPos);
    void Jp2k_SPcod(bool PrecinctUsed, int8u& Transformation);
    void Jp2k_Compression_Mode();
    bool Jp2k_Passes_Parse();
    #if MEDIAINFO_CONFORMANCE
    void Jp2k_MainHeader_Parse();
    void Jp2k_TileParts_Parse();
    #endif //MEDIAINFO_CONFORMANCE

    //Temp
    int64u Data_Size = 0;
    int8u APPE_Adobe0_transform = 0;
    bool  APP0_JFIF_Parsed = false;
    bool  SOS_SOD_Parsed = false;
    bool  Jp2k_SOT_Parsed = false; // After the main header
    bool  Jp2k_COC_IsIrreversible = false; // From at least one COC or tile-part COD
    int8u Jp2k_COD_Transformation = (int8u)-1; // From main header COD
    int16u Jp2k_Components_Count = 0;
    int16u Jp2k_COC_Count = 0; // In main header
    std::unique_ptr<jp2k_passes> Jp2k_Passes; // First codestream, before its data
    bool  CME_Text_Parsed = false;
    #if MEDIAINFO_CONFORMANCE
    std::map<int16u, std::string> Jp2k_MainHeader_Current;
    bool  Jp2k_MainHeader_IsCurrent = false;
    int64u Jp2k_SOT_Offset = (int64u)-1; //Offset of the first SOT marker of the first codestream
    int32u Jp2k_SOT_Psot = 0; //Length of the first tile-part of the first codestream
    #endif //MEDIAINFO_CONFORMANCE
    int64u GContainerItems_Offset = 0;
    size_t Seek_Items_PrimaryStreamPos = 0;
    string Seek_Items_PrimaryImageType;
    std::map<int64u, seek_item> Seek_Items;
    std::map<int64u, seek_item> Seek_Items_WithoutFirstImageOffset;
    std::unique_ptr<File__Analyze> Exif_Parser;
    std::unique_ptr<File__Analyze> PSD_Parser;
    std::unique_ptr<File__Analyze> ICC_Parser;
    std::unique_ptr<File__Analyze> GainMap_Parser;
    std::unique_ptr<File__Analyze> GainMap_Xmp_Parser;
    bool GainMap_Apple_Exif_Present = false;
    float64 GainMap_Apple_Exif_Headroom = 0;
    struct xmpext
    {
        xmpext(File__Analyze* NewParser)
            : Parser(NewParser)
        {
        }

        std::unique_ptr<File__Analyze> Parser;
        uintptr_t GContainerItems = {};
        int32u LastOffset = 0;
    };
    std::map<std::string, xmpext> XmpExt_List;
    struct jpegxtext
    {
        jpegxtext(File__Analyze* NewParser)
            : Parser(NewParser)
        {
        }

        std::unique_ptr<File__Analyze> Parser;
        int32u LastSequenceNumber = 0;
    };
    std::map<int16u, jpegxtext> JpegXtExt_List;
    int64u Parsing_NonJPEG{};
};

} //NameSpace

#endif
