/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Information about JPEG XL files
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_File_JpegXLH
#define MediaInfo_File_JpegXLH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File_JpegXL
//***************************************************************************

class File_JpegXL : public File__Analyze
{
public :
    //In
    bool Codestream_IsPartial{}; //Set by the container while more parts of the codestream may come

    //Constructor/Destructor
    File_JpegXL();

private :
    //Streams management
    void Streams_Finish() override;

    //Buffer - File header
    bool FileHeader_Begin() override;
    void FileHeader_Parse() override;

    //Buffer - Per element
    bool Header_Begin() override;
    void Header_Parse() override;
    void Data_Parse() override;

    //Temp
    std::vector<int32u> ExtraChannels_DimShift;
    int64u Skip_Bytes{};
    int64u Duration_Ticks{};
    int64u Frame_Count_Displayed{};
    int32u Width{};
    int32u Height{};
    int32u Preview_Width{};
    int32u Preview_Height{};
    int32u Tps_Numerator{};
    int32u Tps_Denominator{};
    int32u Duration_Min{ (int32u)-1 };
    int32u Duration_Max{};
    bool Xyb_Encoded{ true };
    bool Have_Animation{};
    bool Have_Timecodes{};
    bool Have_Animation_Frames{ true };
    bool Is_Permuted{};
    bool Preview_IsPending{};
    bool IsLast{};

    //Helpers
    struct U32Dist {
        int8u bits;
        int32u offset;
    };
    inline U32Dist V(int32u v) { return { 0, v }; }
    inline U32Dist B(int8u bits, int32u offset = 0) { return { bits, offset }; }
    int8u Get_Jxl_(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info);
    #if MEDIAINFO_TRACE
        void Get_Jxl(U32Dist d0, U32Dist d1, U32Dist d2, U32Dist d3, int32u& Info, const char* Name);
        #define Info_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME) int32u _INFO; Get_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME)
    #else //MEDIAINFO_TRACE
        #define Get_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME) Get_Jxl_(_D0, _D1, _D2, _D3, _INFO)
        #define Info_Jxl(_D0, _D1, _D2, _D3, _INFO, _NAME) {int32u _INFO; Get_Jxl_(_D0, _D1, _D2, _D3, _INFO);}
    #endif //MEDIAINFO_TRACE
    #define Get_JxlEnum(_INFO, _NAME) Get_Jxl(V(0), V(1), B(4, 2), B(6, 18), _INFO, _NAME)
    #define Info_JxlEnum(_INFO, _NAME) Info_Jxl(V(0), V(1), B(4, 2), B(6, 18), _INFO, _NAME)
    int64u Get_JxlU64(const char* Name);
    void Skip_JxlF16(const char* Name);
    void SizeHeader(int32u& width, int32u& height);
    void PreviewHeader(int32u& width, int32u& height);
    void BitDepth(bool& float_sample, int32u& bits_per_sample);
    void CustomXY(int32s& x, int32s& y, const char* Name);
    void Extensions();
    int32u BlendingInfo(bool is_partial);
    void RestorationFilter(bool is_modular);
    bool MoreData();
};

} //NameSpace

#endif
