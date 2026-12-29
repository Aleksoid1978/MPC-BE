/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef MediaInfo_File__AnalyzeMinimizeSizeH
#define MediaInfo_File__AnalyzeMinimizeSizeH
//---------------------------------------------------------------------------

//***************************************************************************
// Class File__Analyze
//***************************************************************************

class File__Analyze : public File__Base
{
public :
    //***************************************************************************
    // Constructor/Destructor
    //***************************************************************************

    File__Analyze();
    virtual ~File__Analyze();

    //***************************************************************************
    // Open
    //***************************************************************************

    void    Open_Buffer_Init        (                    int64u File_Size);
    void    Open_Buffer_Init        (File__Analyze* Sub);
    void    Open_Buffer_Init        (File__Analyze* Sub, int64u File_Size);
    void    Open_Buffer_OutOfBand   (                    const int8u* Buffer, size_t Buffer_Size) {File__Analyze::Buffer=Buffer; File__Analyze::Buffer_Size=Buffer_Size; Element_Offset=0; Element_Size=Buffer_Size; Read_Buffer_OutOfBand(); File__Analyze::Buffer=NULL; File__Analyze::Buffer_Size=0; Element_Offset=0; Element_Size=0;}
    void    Open_Buffer_OutOfBand   (File__Analyze* Sub                     , size_t Buffer_Size);
    void    Open_Buffer_OutOfBand   (File__Analyze* Sub) {Open_Buffer_OutOfBand(Sub, Element_Size-Element_Offset);};
    void    Open_Buffer_Continue    (                    const int8u* Buffer, size_t Buffer_Size);
    void    Open_Buffer_Continue    (File__Analyze* Sub, const int8u* Buffer, size_t Buffer_Size, bool IsNewPacket=true, float64 Ratio=1.0);
    void    Open_Buffer_Continue    (File__Analyze* Sub, size_t Buffer_Size) {if (Element_Offset+Buffer_Size<=Element_Size) Open_Buffer_Continue(Sub, Buffer+Buffer_Offset+(size_t)Element_Offset, Buffer_Size); Element_Offset+=Buffer_Size;}
    void    Open_Buffer_Continue    (File__Analyze* Sub) {if (Element_Offset<=Element_Size) Open_Buffer_Continue(Sub, Buffer+Buffer_Offset+(size_t)Element_Offset, (size_t)(Element_Size-Element_Offset)); Element_Offset=Element_Size;}
    void    Open_Buffer_Position_Set(int64u File_Offset);
    void    Open_Buffer_Size_Set    (int64u File_Size);
    void    Open_Buffer_CheckFileModifications();
    #if MEDIAINFO_SEEK
    size_t  Open_Buffer_Seek        (size_t Method, int64u Value, int64u ID);
    #endif //MEDIAINFO_SEEK
    #if MEDIAINFO_ADVANCED2
    void    Open_Buffer_SegmentChange();
    #endif //MEDIAINFO_ADVANCED2
    void    Open_Buffer_Unsynch     ();
    void    Open_Buffer_Update      ();
    void    Open_Buffer_Update      (File__Analyze* Sub);
    void    Open_Buffer_Finalize    (bool NoBufferModification=false);
    void    Open_Buffer_Finalize    (File__Analyze* Sub);

    //***************************************************************************
    // In/Out (for parsers)
    //***************************************************************************

    //In
    std::string ParserName;
    #if MEDIAINFO_EVENTS
        size_t  StreamIDs_Size;
        int64u  StreamIDs[16];
        int8u   StreamIDs_Width[16];
        int8u   ParserIDs[16];
        void    Event_Prepare (struct MediaInfo_Event_Generic* Event, int32u Event_Code, size_t Event_Size);
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_DEMUX
        int8u   Demux_Level; //bit 0=frame, bit 1=container, bit 2=elementary (eg MPEG-TS), bit 3=ancillary (e.g. DTVCC), default with frame set
        bool    Demux_random_access;
        bool    Demux_UnpacketizeContainer;
        bool    Demux_IntermediateItemFound;
        size_t  Demux_Offset;
        int64u  Demux_TotalBytes;
        File__Analyze* Demux_CurrentParser;
    #endif //MEDIAINFO_DEMUX
    Ztring  File_Name_WithoutDemux;
    bool   PTS_DTS_Needed;
    enum ts_type
    {
        TS_NONE=0,
        TS_PTS=1,
        TS_DTS=2,
        TS_ALL=TS_PTS|TS_DTS,
    };
    void   TS_Clear(ts_type Type=TS_ALL);
    void   TS_Set(int64s Ticks, ts_type Type=TS_ALL);
    void   TS_Set(File__Analyze* Parser, ts_type Type=TS_ALL);
    void   TS_Add(int64s Ticks, ts_type Type=TS_ALL);
    void   TS_Ajust(int64s Ticks);
    int64s Frequency_c; //Frequency of the timestamp of the container (e.g. 90000 for MPEG-PS)
    int64s Frequency_b; //Frequency of the timestamp of the bitstream (e.g. 48000 for AC-3)
    #if MEDIAINFO_ADVANCED2
    static const int64s NoTs=0x8000000000000000LL;
    int64s PTSb; //In 1/Frequency_b if sub, in 1/(Frequency_c*Frequency_b) if in a container
    int64s DTSb; //In 1/Frequency_b if sub, in 1/(Frequency_c*Frequency_b) if in a container
    #endif //MEDIAINFO_ADVANCED2
    struct frame_info
    {
        int64u Buffer_Offset_End;
        int64u PCR; //In nanoseconds
        int64u PTS; //In nanoseconds
        int64u DTS; //In nanoseconds
        int64u DUR; //In nanoseconds
        int64u DTS_Delay; //In nanoseconds, delay of the pictures removed from the DTS by the container e.g. with an edit list
        #if MEDIAINFO_ADVANCED2
        int64s PTSc; //In 1/Frequency_c
        int64s DTSc; //In 1/Frequency_c
        int64u Frame_Count_AfterLastTimeStamp;
        #endif //MEDIAINFO_ADVANCED2

        frame_info()
        {
            Buffer_Offset_End=(int64u)-1;
            PCR=(int64u)-1;
            PTS=(int64u)-1;
            DTS=(int64u)-1;
            DUR=(int64u)-1;
            DTS_Delay=0;
            #if MEDIAINFO_ADVANCED2
            PTSc=NoTs;
            DTSc=NoTs;
            Frame_Count_AfterLastTimeStamp=0;
            #endif //MEDIAINFO_ADVANCED2
        }
    };
    frame_info FrameInfo;
    frame_info FrameInfo_Previous;
    frame_info FrameInfo_Next;
    std::vector<int64u> Offsets_Stream;
    std::vector<int64u> Offsets_Buffer;
    size_t              Offsets_Pos;
    int8u*              OriginalBuffer;
    size_t              OriginalBuffer_Size;
    size_t              OriginalBuffer_Capacity;
    #if defined(MEDIAINFO_EIA608_YES) || defined(MEDIAINFO_EIA708_YES)
        struct servicedescriptor
        {
            string language;
            std::bitset<2> wide_aspect_ratio;
        };
        typedef std::map<int8u, servicedescriptor> servicedescriptors608;
        typedef std::map<int8u, servicedescriptor> servicedescriptors708;
        struct servicedescriptors
        {
            #if defined(MEDIAINFO_EIA608_YES)
                std::map<int8u, servicedescriptor> ServiceDescriptors608;
            #endif
            #if defined(MEDIAINFO_EIA708_YES)
                std::map<int8u, servicedescriptor> ServiceDescriptors708;
            #endif
        };
        servicedescriptors* ServiceDescriptors;
    #endif
    #if defined(MEDIAINFO_TELETEXT_YES)
        struct teletext
        {
            std::map<std::string, Ztring>           Infos;
            stream_t                                StreamKind;
            size_t                                  StreamPos;

            teletext()
                : StreamKind(Stream_Max)
                , StreamPos((size_t)-1)
            {}
        };
        std::map<int16u, teletext>*                 Teletexts; //Key is teletext_magazine_number
    #endif

    //Out
    int64u PTS_Begin;                  //In nanoseconds
    #if MEDIAINFO_ADVANCED2
    int64u PTS_Begin_Segment;          //In nanoseconds
    #endif //MEDIAINFO_ADVANCED2
    int64u PTS_End;                    //In nanoseconds
    int64u DTS_Begin;                  //In nanoseconds
    int64u DTS_End;                    //In nanoseconds
    int64u Frame_Count;
    int64u Frame_Count_Previous;
    int64u Frame_Count_InThisBlock;
    int64u Field_Count;
    int64u Field_Count_Previous;
    int64u Field_Count_InThisBlock;
    int64u Frame_Count_NotParsedIncluded;
    int64u FrameNumber_PresentationOrder;
    bool   FrameIsAlwaysComplete;
    bool   Synched;                    //Data is synched
    bool   UnSynched_IsNotJunk;        //Data is actually synched
    bool   MustExtendParsingDuration;  //Data has some substreams difficult to detect (e.g. captions), must wait a bit before final filling

protected :
    //***************************************************************************
    // Streams management
    //***************************************************************************

    virtual void Streams_Accept()                                               {};
    virtual void Streams_Fill()                                                 {};
    virtual void Streams_Update()                                               {};
    virtual void Streams_Finish()                                               {};

    //***************************************************************************
    // Synchro
    //***************************************************************************

    virtual bool Synchronize()    {Synched=true; return true;}; //Look for the synchro
    virtual bool Synched_Test()   {return true;}; //Test is synchro is OK
    virtual void Synched_Init()   {}; //When synched, we can Init data
    bool Synchro_Manage();
    bool Synchro_Manage_Test();

    //***************************************************************************
    // Buffer
    //***************************************************************************

    //Buffer
    virtual void Read_Buffer_Init ()          {}; //Temp, should be in File__Base caller
    virtual void Read_Buffer_OutOfBand ()     {Open_Buffer_Continue(Buffer, Buffer_Size);} //Temp, should be in File__Base caller
    virtual void Read_Buffer_Continue ()      {}; //Temp, should be in File__Base caller
    virtual void Read_Buffer_CheckFileModifications() {} //Temp, should be in File__Base caller
    virtual void Read_Buffer_AfterParsing ()  {}; //Temp, should be in File__Base caller
    #if MEDIAINFO_SEEK
    virtual size_t Read_Buffer_Seek (size_t, int64u, int64u); //Temp, should be in File__Base caller
    size_t Read_Buffer_Seek_OneFramePerFile (size_t, int64u, int64u);
    #endif //MEDIAINFO_SEEK
    #if MEDIAINFO_ADVANCED2
    virtual void Read_Buffer_SegmentChange () {}; //Temp, should be in File__Base caller
    #endif //MEDIAINFO_ADVANCED2
    virtual void Read_Buffer_Unsynched ()     {}; //Temp, should be in File__Base caller
    void Read_Buffer_Unsynched_OneFramePerFile ();
    virtual void Read_Buffer_Finalize ()      {}; //Temp, should be in File__Base caller
    bool Buffer_Parse();

    //***************************************************************************
    // BitStream init
    //***************************************************************************

    void BS_Begin();
    void BS_Begin_EmulationPrevention(); //Same, the reads skip the emulation_prevention_three_byte (0x03 after 0x0000)
    //Emulation prevention, raw bytes from a byte-aligned Element_Offset
    void   Skip_EmulationPrevention(); //Skips an emulation_prevention_three_byte at Element_Offset
    int64u EmulationPrevention_RawSize(int64u RbspSize, int64u &Count); //Raw size of RbspSize bytes of RBSP, a following emulation_prevention_three_byte excluded, (int64u)-1 if the element is too short; Count: count of emulation_prevention_three_byte in it
    void   Element_Unescape_Begin(int64u RawSize, int64u MinSize=0); //The next RawSize raw bytes are parsed from a copy without emulation_prevention_three_byte (completed with 0x00 bytes up to MinSize bytes), until Element_Unescape_End()
    void   Element_Unescape_End(); //Back to the raw bytes, after the RawSize ones
    void BS_Begin_LE(); //Little Endian version
    void BS_End();
    void BS_End_LE(); //Little Endian version

    //***************************************************************************
    // File Header
    //***************************************************************************

    //File Header - Management
    bool FileHeader_Manage ();

    //File Header - Begin
    virtual bool FileHeader_Begin ()                                            {return true;};

    //File Header - Parse
    virtual void FileHeader_Parse ()                                            {Element_DoNotShow();};

    //***************************************************************************
    // Header
    //***************************************************************************

    //Header - Management
    bool Header_Manage ();

    //Header - Begin
    virtual bool Header_Begin ()                                                {return true;};

    //Header - Parse
    virtual void Header_Parse ();

    //Header - Info
    void Header_Fill_Code (int64u Code);
    inline void Header_Fill_Code (int64u Code, const Ztring &) {Header_Fill_Code(Code);};
    inline void Header_Fill_Code (int64u Code, const char*) {Header_Fill_Code(Code);};
    #define Header_Fill_Code2(A,B) Header_Fill_Code(A)
    void Header_Fill_Size (int64u Size);

    //***************************************************************************
    // Data
    //***************************************************************************

    //Header - Management
    bool Data_Manage ();

    //Data - Parse
    virtual void Data_Parse ()                                                  {};

    //Data - Info
    inline void Data_Info (const Ztring &)                                      {};
    inline void Data_Info_From_Milliseconds (int64u)                            {}

    //Data - Get info
    size_t Data_Remain ()                                                       {return (size_t)(Element_Size-(Element_Offset+BS->Offset_Get()));};
    size_t Data_BS_Remain ()                                                    {return (size_t)BS->Remain();};
    size_t Data_BS_Remain_Exact ()                                              {return (size_t)BS->Remain_Exact();}; //BS_Begin_EmulationPrevention(): Data_BS_Remain() counts the emulation_prevention_three_byte

    //Data - Bitstream bookmark: parsing limited to a part of known size, then position after this part whatever its parsing did, errors in it make only this part not valid
    struct bs_bookmark
    {
        BitStream_Fast_Mixed        BS_Save;
        int64u                      Element_Offset;
        int64u                      Element_Size;
        size_t                      Trusted;
        size_t                      NewSize;
        size_t                      End;
        int8u                       BitsNotIncluded;
        bool                        UnTrusted;
        bool                        Synched;
    };
    bs_bookmark BS_Bookmark(size_t NewSize);
    bool        BS_Bookmark(bs_bookmark& B); //Returns true if the part is not valid
    bool        BS_Bookmark_Restore(bs_bookmark& B); //Same without the check of the end of the part, for parsers checking it themselves

    //Data - Loops
    void Loop_CheckValue(int64u& Value, int64u RemainingSize, int64u MinBlockSize, const char* Name);
    template<typename T> void Loop_CheckValue(T& Value, int64u RemainingSize, int64u MinBlockSize, const char* Name) {int64u Value2=Value; Loop_CheckValue(Value2, RemainingSize, MinBlockSize, Name); Value=(T)Value2;}
    template<typename T> void Loop_CheckValue(T& Value, int64u MinBlockSize, const char* Name) {Loop_CheckValue(Value, Element_Size>Element_Offset?(Element_Size-Element_Offset):0, MinBlockSize, Name);}
    template<typename T> void Loop_CheckValue_BS(T& Value, int64u MinBlockSize, const char* Name) {Loop_CheckValue(Value, Data_BS_Remain_Exact(), MinBlockSize, Name);}

    //Data - Detect EOF
    virtual void Detect_EOF ()                                                  {};
    bool EOF_AlreadyDetected;
    bool SubStream_IsEnding; //Sub-parser given no data while the data it holds was given at earlier positions and reaches the end of the stream: its container ends the stream

    //Data - Helpers
    void Data_Accept        (const char* ParserName_Char)                       {Accept(ParserName_Char);}
    void Data_Accept        ()                                                  {Accept();}
    void Data_Reject        (const char*)                                       {Data_Reject();}
    void Data_Reject        ();
    void Data_Finish        (const char*)                                       {Data_Finish();}
    void Data_Finish        ();
    void Data_GoTo          (int64u GoTo_, const char*)                         {Data_GoTo(GoTo_);}
    void Data_GoTo          (int64u GoTo_);
    void Data_GoToFromEnd   (int64u GoToFromEnd_, const char*)                  {Data_GoToFromEnd(GoToFromEnd_);}
    void Data_GoToFromEnd   (int64u GoToFromEnd_);

    //***************************************************************************
    // Elements
    //***************************************************************************

    //Elements - Begin
    void Element_Begin ();
    #define Element_Begin0() Element_Begin()
    void Element_Begin_Named ();
    #define Element_Begin1(_NAME) Element_Begin_Named()
    #define Element_Trace_Begin0() Element_Begin()
    #define Element_Trace_Begin1(_NAME) Element_Begin_Named()

    //Elements - Name
    #define Element_Name(_A) noop()

    //Elements - Info
    #define Element_Info1(_A) noop()
    #define Element_Info2(_A,_B) noop()
    #define Element_Info3(_A,_B,_C) noop()
    #define Element_Info1C(_CONDITION,_A) noop()
    #define Element_Info_From_Milliseconds(_A) noop()
    #define Element_Parser(_A) {}
    inline void Element_Error (const char*) {}
    void Element_Error (const char* Name, conformance::id Id); //Filled as a conformance message
    inline void Param_Error (const char*) {}
    void Param_Error (const char* Name, conformance::id Id); //Filled as a conformance message

    //Elements - End
    inline void Element_End () {Element_End_Common_Flush();}
    #define Element_End0() Element_End()
    #define Element_End1(_NAME) Element_End()
    #define Element_Trace_End0() Element_End()
    #define Element_Trace_End1(_NAME) Element_End()

    //Elements - Preparation of element from external app
    void Element_Prepare (int64u Size);

protected :
    //Element - Common
    bool   Element_Begin_Common();
    void   Element_End_Common_Flush();
public :

    //***************************************************************************
    // Param
    //***************************************************************************

    //Param - Main
    inline void noop() {}
    #define Param1(_A) noop()
    #define Param2(_A,_B) noop()
    #define Param3(_A,_B,_C) noop()

    //Param - Info
    #define Param_Info1(_A) noop()
    #define Param_Info2(_A,_B) noop()
    #define Param_Info3(_A,_B,_C) noop()
    #define Param_Info1C(_CONDITION,_A) noop()
    #define Param_Info2C(_CONDITION,_A,_B) noop()
    #define Param_Info3C(_CONDITION,_A,_B,_C) noop()
    #define Param_Info_From_Milliseconds(A) noop()

    //***************************************************************************
    // Information
    //***************************************************************************

    inline void Info (const std::string&, size_t =0) {}

    //***************************************************************************
    // Big Endian (Integer, Float, Fixed-Point)
    //***************************************************************************

    void Get_B1_   (int8u   &Info);
    void Get_B2_   (int16u  &Info);
    void Get_B3_   (int32u  &Info);
    void Get_B4_   (int32u  &Info);
    void Get_B4S_  (int32s  &Info);
    void Get_B5_   (int64u  &Info);
    void Get_B6_   (int64u  &Info);
    void Get_B7_   (int64u  &Info);
    void Get_B8_   (int64u  &Info);
    void Get_B8S_  (int64s  &Info);
    void Get_B16_  (int128u &Info);
    void Get_BF2_  (float32 &Info);
    void Get_BF4_  (float32 &Info);
    void Get_BF8_  (float64 &Info);
    void Get_BF10_ (float80 &Info);
    void Get_BFP4_ (int8u  Bits, float32 &Info);
    #define Get_B1(Info, Name) Get_B1_(Info)
    #define Get_B2(Info, Name) Get_B2_(Info)
    #define Get_B3(Info, Name) Get_B3_(Info)
    #define Get_B4(Info, Name) Get_B4_(Info)
    #define Get_B4S(Info, Name) Get_B4S_(Info)
    #define Get_B5(Info, Name) Get_B5_(Info)
    #define Get_B6(Info, Name) Get_B6_(Info)
    #define Get_B7(Info, Name) Get_B7_(Info)
    #define Get_B8(Info, Name) Get_B8_(Info)
    #define Get_B8S(Info, Name) Get_B8S_(Info)
    #define Get_B16(Info, Name) Get_B16_(Info)
    #define Get_BF2(Info, Name) Get_BF2_(Info)
    #define Get_BF4(Info, Name) Get_BF4_(Info)
    #define Get_BF8(Info, Name) Get_BF8_(Info)
    #define Get_BF10(Info, Name) Get_BF10_(Info)
    #define Get_BFP4(Bits, Info, Name) Get_BFP4_(Bits, Info)
    void Peek_B1  (int8u   &Info);
    void Peek_B2  (int16u  &Info);
    void Peek_B3  (int32u  &Info);
    void Peek_B4  (int32u  &Info);
    void Peek_B5  (int64u  &Info);
    void Peek_B6  (int64u  &Info);
    void Peek_B7  (int64u  &Info);
    void Peek_B8  (int64u  &Info);
    void Peek_B16 (int128u &Info);
    void Peek_BF4 (float32 &Info);
    void Peek_BF8 (float64 &Info);
    void Peek_BF10(float64 &Info);
    void Peek_BFP4(int8u  Bits, float64 &Info);
    void Skip_Bytes_(int64u Bytes);
    #define Skip_B1(Name) Skip_Bytes_(1)
    #define Skip_B2(Name) Skip_Bytes_(2)
    #define Skip_B3(Name) Skip_Bytes_(3)
    #define Skip_B4(Name) Skip_Bytes_(4)
    #define Skip_B5(Name) Skip_Bytes_(5)
    #define Skip_B6(Name) Skip_Bytes_(6)
    #define Skip_B7(Name) Skip_Bytes_(7)
    #define Skip_B8(Name) Skip_Bytes_(8)
    #define Skip_BF4(Name) Skip_Bytes_(4)
    #define Skip_BF8(Name) Skip_Bytes_(8)
    #define Skip_B16(Name) Skip_Bytes_(16)
    #define Skip_BFP4(Size, Name) Skip_Bytes_(4)
    #define Skip_Hexa(Bytes, Name) Skip_Bytes_(Bytes)
    #define Info_B1(_INFO, _NAME)   Skip_Bytes_(1)
    #define Info_B2(_INFO, _NAME)   Skip_Bytes_(2)
    #define Info_B3(_INFO, _NAME)   Skip_Bytes_(3)
    #define Info_B4(_INFO, _NAME)   Skip_Bytes_(4)
    #define Info_B5(_INFO, _NAME)   Skip_Bytes_(5)
    #define Info_B6(_INFO, _NAME)   Skip_Bytes_(6)
    #define Info_B7(_INFO, _NAME)   Skip_Bytes_(7)
    #define Info_B8(_INFO, _NAME)   Skip_Bytes_(8)
    #define Info_B16(_INFO, _NAME)  Skip_Bytes_(16)
    #define Info_BF4(_INFO, _NAME)  Skip_Bytes_(4)
    #define Info_BF8(_INFO, _NAME)  Skip_Bytes_(8)
    #define Info_BF10(_INFO, _NAME) Skip_Bytes_(10)
    #define Info_BFP4(_BITS, _INFO, _NAME) Skip_Bytes_(4)

    //***************************************************************************
    // Little Endian
    //***************************************************************************

    void Get_L1_   (int8u   &Info);
    void Get_L2_   (int16u  &Info);
    void Get_L3_   (int32u  &Info);
    void Get_L4_   (int32u  &Info);
    void Get_L5_   (int64u  &Info);
    void Get_L6_   (int64u  &Info);
    void Get_L7_   (int64u  &Info);
    void Get_L8_   (int64u  &Info);
    void Get_L16_  (int128u &Info);
    void Get_LF4_  (float32 &Info);
    void Get_LF8_  (float64 &Info);
    void Get_LF10_ (float80 &Info);
    void Get_LFP4_ (int8u  Bits, float32 &Info);
    #define Get_L1(Info, Name) Get_L1_(Info)
    #define Get_L2(Info, Name) Get_L2_(Info)
    #define Get_L3(Info, Name) Get_L3_(Info)
    #define Get_L4(Info, Name) Get_L4_(Info)
    #define Get_L5(Info, Name) Get_L5_(Info)
    #define Get_L6(Info, Name) Get_L6_(Info)
    #define Get_L7(Info, Name) Get_L7_(Info)
    #define Get_L8(Info, Name) Get_L8_(Info)
    #define Get_L16(Info, Name) Get_L16_(Info)
    #define Get_LF4(Info, Name) Get_LF4_(Info)
    #define Get_LF8(Info, Name) Get_LF8_(Info)
    #define Get_LF10(Info, Name) Get_LF10_(Info)
    #define Get_LFP4(Bits, Info, Name) Get_LFP4_(Bits, Info)
    void Peek_L1  (int8u   &Info);
    void Peek_L2  (int16u  &Info);
    void Peek_L3  (int32u  &Info);
    void Peek_L4  (int32u  &Info);
    void Peek_L5  (int64u  &Info);
    void Peek_L6  (int64u  &Info);
    void Peek_L7  (int64u  &Info);
    void Peek_L8  (int64u  &Info);
    void Peek_L16 (int128u &Info);
    void Peek_LF4 (float32 &Info);
    void Peek_LF8 (float64 &Info);
    void Peek_LF10(float64 &Info);
    void Peek_LFP4(int8u  Bits, float64 &Info);
    #define Skip_L1(Name) Skip_Bytes_(1)
    #define Skip_L2(Name) Skip_Bytes_(2)
    #define Skip_L3(Name) Skip_Bytes_(3)
    #define Skip_L4(Name) Skip_Bytes_(4)
    #define Skip_L5(Name) Skip_Bytes_(5)
    #define Skip_L6(Name) Skip_Bytes_(6)
    #define Skip_L7(Name) Skip_Bytes_(7)
    #define Skip_L8(Name) Skip_Bytes_(8)
    #define Skip_LF4(Name) Skip_Bytes_(4)
    #define Skip_LF8(Name) Skip_Bytes_(8)
    #define Skip_L16(Name) Skip_Bytes_(16)
    #define Skip_LFP4(Size, Name) Skip_Bytes_(4)
    #define Info_L1(_INFO, _NAME)   Skip_Bytes_(1)
    #define Info_L2(_INFO, _NAME)   Skip_Bytes_(2)
    #define Info_L3(_INFO, _NAME)   Skip_Bytes_(3)
    #define Info_L4(_INFO, _NAME)   Skip_Bytes_(4)
    #define Info_L5(_INFO, _NAME)   Skip_Bytes_(5)
    #define Info_L6(_INFO, _NAME)   Skip_Bytes_(6)
    #define Info_L7(_INFO, _NAME)   Skip_Bytes_(7)
    #define Info_L8(_INFO, _NAME)   Skip_Bytes_(8)
    #define Info_L16(_INFO, _NAME)  Skip_Bytes_(16)
    #define Info_LF4(_INFO, _NAME)  Skip_Bytes_(4)
    #define Info_LF8(_INFO, _NAME)  Skip_Bytes_(8)
    #define Info_LF10(_INFO, _NAME) Skip_Bytes_(10)
    #define Info_LFP4(_LITS, _INFO, _NAME) Skip_Bytes_(4)

    //***************************************************************************
    // Little and Big Endian together
    //***************************************************************************

    void Get_D1_   (int8u   &Info);
    void Get_D2_   (int16u  &Info);
    void Get_D3_   (int32u  &Info);
    void Get_D4_   (int32u  &Info);
    void Get_D5_   (int64u  &Info);
    void Get_D6_   (int64u  &Info);
    void Get_D7_   (int64u  &Info);
    void Get_D8_   (int64u  &Info);
    void Get_D16_  (int128u &Info);
    void Get_DF4_  (float32 &Info);
    void Get_DF8_  (float64 &Info);
    void Get_DF10_ (float80 &Info);
    void Get_DFP4_ (int8u  Bits, float32 &Info);
    #define Get_D1(Info, Name) Get_D1_(Info)
    #define Get_D2(Info, Name) Get_D2_(Info)
    #define Get_D3(Info, Name) Get_D3_(Info)
    #define Get_D4(Info, Name) Get_D4_(Info)
    #define Get_D5(Info, Name) Get_D5_(Info)
    #define Get_D6(Info, Name) Get_D6_(Info)
    #define Get_D7(Info, Name) Get_D7_(Info)
    #define Get_D8(Info, Name) Get_D8_(Info)
    #define Get_D16(Info, Name) Get_D16_(Info)
    #define Get_DF4(Info, Name) Get_DF4_(Info)
    #define Get_DF8(Info, Name) Get_DF8_(Info)
    #define Get_DF10(Info, Name) Get_DF10_(Info)
    #define Get_DFP4(Bits, Info, Name) Get_DFP4_(Bits, Info)
    void Peek_D1  (int8u   &Info);
    void Peek_D2  (int16u  &Info);
    void Peek_D3  (int32u  &Info);
    void Peek_D4  (int32u  &Info);
    void Peek_D5  (int64u  &Info);
    void Peek_D6  (int64u  &Info);
    void Peek_D7  (int64u  &Info);
    void Peek_D8  (int64u  &Info);
    void Peek_D16 (int128u &Info);
    void Peek_DF4 (float32 &Info);
    void Peek_DF8 (float64 &Info);
    void Peek_DF10(float64 &Info);
    void Peek_DFP4(int8u  Bits, float64 &Info);
    #define Skip_D1(Name) Skip_Bytes_(2)
    #define Skip_D2(Name) Skip_Bytes_(4)
    #define Skip_D3(Name) Skip_Bytes_(6)
    #define Skip_D4(Name) Skip_Bytes_(8)
    #define Skip_D5(Name) Skip_Bytes_(10)
    #define Skip_D6(Name) Skip_Bytes_(12)
    #define Skip_D7(Name) Skip_Bytes_(14)
    #define Skip_D8(Name) Skip_Bytes_(16)
    #define Skip_DF4(Name) Skip_Bytes_(8)
    #define Skip_DF8(Name) Skip_Bytes_(16)
    #define Skip_D16(Name) Skip_Bytes_(32)
    #define Skip_DFP4(Size, Name) Skip_Bytes_(8)
    #define Info_D1(_INFO, _NAME)   Skip_Bytes_(2)
    #define Info_D2(_INFO, _NAME)   Skip_Bytes_(4)
    #define Info_D3(_INFO, _NAME)   Skip_Bytes_(6)
    #define Info_D4(_INFO, _NAME)   Skip_Bytes_(8)
    #define Info_D5(_INFO, _NAME)   Skip_Bytes_(10)
    #define Info_D6(_INFO, _NAME)   Skip_Bytes_(12)
    #define Info_D7(_INFO, _NAME)   Skip_Bytes_(14)
    #define Info_D8(_INFO, _NAME)   Skip_Bytes_(16)
    #define Info_D16(_INFO, _NAME)  Skip_Bytes_(32)
    #define Info_DF4(_INFO, _NAME)  Skip_Bytes_(8)
    #define Info_DF8(_INFO, _NAME)  Skip_Bytes_(16)
    #define Info_DF10(_INFO, _NAME) Skip_Bytes_(20)
    #define Info_DFP4(_DITS, _INFO, _NAME) Skip_Bytes_(8)

    //***************************************************************************
    // GUID
    //***************************************************************************

    void Get_GUID (int128u &Info);
    inline void Get_GUID (int128u &Info, const char*) {Get_GUID(Info);}
    void Peek_GUID(int128u &Info);
    inline void Skip_GUID(               const char*) {if (Element_Offset+16>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=16;}
    #define Info_GUID(_INFO, _NAME) int128u _INFO; Get_GUID(_INFO, _NAME)

    //***************************************************************************
    // UUID
    //***************************************************************************

    inline void Get_UUID (int128u &Info) {Get_B16_(Info);}
    inline void Get_UUID (int128u &Info, const char*) {Get_B16_(Info);}
    inline void Peek_UUID(int128u &Info) {Peek_B16(Info);}
    inline void Skip_UUID(               const char*) {if (Element_Offset+16>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=16;}
    #define Info_UUID(_INFO, _NAME) int128u _INFO; Get_UUID(_INFO, _NAME)

    //***************************************************************************
    // EBML
    //***************************************************************************

    void Get_EB (int64u &Info);
    void Get_ES (int64s &Info);
    inline void Get_EB (int64u &Info, const char*) {Get_EB(Info);}
    inline void Get_ES (int64s &Info, const char*) {Get_ES(Info);}
    void Skip_EB();
    void Skip_ES();
    inline void Skip_EB(              const char*) {Skip_EB();}
    inline void Skip_ES(              const char*) {Skip_ES();}
    #define Info_EB(_INFO, _NAME) int64u _INFO; Get_EB(_INFO, _NAME)
    #define Info_ES(_INFO, _NAME) int64s _INFO; Get_ES(_INFO, _NAME)

    //***************************************************************************
    // Variable Size Value
    //***************************************************************************

    void Get_VS (int64u &Info);
    inline void Get_VS (int64u &Info, const char*) {Get_VS(Info);}
    void Skip_VS();
    inline void Skip_VS(              const char*) {Skip_VS();}
    #define Info_VS(_INFO, _NAME) int64u _INFO; Get_VS(_INFO, _NAME)

    //***************************************************************************
    // Exp-Golomb
    //***************************************************************************

    void Get_UE (int32u &Info);
    void Get_SE (int32s &Info);
    inline void Get_UE (int32u &Info, const char*) {Get_UE(Info);}
    inline void Get_SE (int32s &Info, const char*) {Get_SE(Info);}
    void Skip_UE();
    inline void Skip_SE() {Skip_UE();}
    inline void Skip_UE(              const char*) {Skip_UE();}
    inline void Skip_SE(              const char*) {Skip_SE();}
    #define Info_UE(_INFO, _NAME) int32u _INFO; Get_UE(_INFO, _NAME)
    #define Info_SE(_INFO, _NAME) int32s _INFO; Get_SE(_INFO, _NAME)

    //***************************************************************************
    // Interleaved Exp-Golomb
    //***************************************************************************

    void Get_UI (int32u &Info);
    void Get_SI (int32s &Info);
    inline void Get_UI (int32u &Info, const char*) {Get_UI(Info);}
    inline void Get_SI (int32s &Info, const char*) {Get_SI(Info);}
    void Skip_UI();
    void Skip_SI();
    inline void Skip_UI(              const char*) {Skip_UI();}
    inline void Skip_SI(              const char*) {Skip_SI();}
    #define Info_UI(_INFO, _NAME) int32u _INFO; Get_UI(_INFO, _NAME)
    #define Info_SI(_INFO, _NAME) int32s _INFO; Get_SI(_INFO, _NAME)

    //***************************************************************************
    // Variable Length Code
    //***************************************************************************

    struct vlc
    {
        int32u  value;
        int8u   bit_increment;
        int8s   mapped_to1;
        int8s   mapped_to2;
        int8s   mapped_to3;
    };
    struct vlc_fast
    {
        int8u*      Array;
        int8u*      BitsToSkip;
        const vlc*  Vlc;
        int8u       Size;
    };
    #define VLC_END \
        {(int32u)-1, (int8u)-1, 0, 0, 0}
    static void Get_VL_Prepare(vlc_fast &Vlc);
    void Get_VL_ (const vlc Vlc[], size_t &Info);
    void Get_VL_ (const vlc_fast &Vlc, size_t &Info);
    #define Get_VL(Vlc, Info, Name) Get_VL_(Vlc, Info);
    void Skip_VL_(const vlc Vlc[]);
    void Skip_VL_(const vlc_fast &Vlc);
    #define Skip_VL(Vlc, Name) Skip_VL_(Vlc);
    #define Info_VL(Vlc, Info, Name) Skip_VL_(Vlc)

    //***************************************************************************
    // Characters
    //***************************************************************************

    void Get_C1 (int8u  &Info);
    void Get_C2 (int16u &Info);
    void Get_C3 (int32u &Info);
    void Get_C4 (int32u &Info);
    void Get_C5 (int64u &Info);
    void Get_C6 (int64u &Info);
    void Get_C7 (int64u &Info);
    void Get_C8 (int64u &Info);
    void Get_C12(int128u &Info);
    inline void Get_C1 (int8u  &Info, const char*) {Get_C1(Info);}
    inline void Get_C2 (int16u &Info, const char*) {Get_C2(Info);}
    inline void Get_C3 (int32u &Info, const char*) {Get_C3(Info);}
    inline void Get_C4 (int32u &Info, const char*) {Get_C4(Info);}
    inline void Get_C5 (int64u &Info, const char*) {Get_C5(Info);}
    inline void Get_C6 (int64u &Info, const char*) {Get_C6(Info);}
    inline void Get_C7 (int64u &Info, const char*) {Get_C7(Info);}
    inline void Get_C8 (int64u &Info, const char*) {Get_C8(Info);}
    inline void Get_C12(int128u& Info, const char*) {Get_C12(Info);}
    inline void Skip_C1(              const char*) {if (Element_Offset+1>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=1;}
    inline void Skip_C2(              const char*) {if (Element_Offset+2>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=2;}
    inline void Skip_C3(              const char*) {if (Element_Offset+3>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=3;}
    inline void Skip_C4(              const char*) {if (Element_Offset+4>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=4;}
    inline void Skip_C5(              const char*) {if (Element_Offset+5>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=5;}
    inline void Skip_C6(              const char*) {if (Element_Offset+6>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=6;}
    inline void Skip_C7(              const char*) {if (Element_Offset+7>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=7;}
    inline void Skip_C8(              const char*) {if (Element_Offset+8>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=8;}
    inline void Skip_C12(             const char*) {if (Element_Offset+12>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=12;}
    #define Info_C1(_INFO, _NAME) int8u  _INFO; Get_C1(_INFO, _NAME)
    #define Info_C2(_INFO, _NAME) int16u _INFO; Get_C2(_INFO, _NAME)
    #define Info_C3(_INFO, _NAME) int32u _INFO; Get_C3(_INFO, _NAME)
    #define Info_C4(_INFO, _NAME) int32u _INFO; Get_C4(_INFO, _NAME)
    #define Info_C5(_INFO, _NAME) int64u _INFO; Get_C5(_INFO, _NAME)
    #define Info_C6(_INFO, _NAME) int64u _INFO; Get_C6(_INFO, _NAME)
    #define Info_C7(_INFO, _NAME) int64u _INFO; Get_C7(_INFO, _NAME)
    #define Info_C8(_INFO, _NAME) int64u _INFO; Get_C8(_INFO, _NAME)
    #define Info_C12(_INFO, _NAME) int64u _INFO; Get_C12(_INFO, _NAME)

    //***************************************************************************
    // Text
    //***************************************************************************

    void Get_Local  (int64u Bytes, Ztring      &Info);
    void Get_ISO_6937_2 (int64u Bytes, Ztring  &Info);
    void Get_ISO_8859_1 (int64u Bytes, Ztring  &Info);
    void Get_ISO_8859_2 (int64u Bytes, Ztring  &Info);
    void Get_ISO_8859_5 (int64u Bytes, Ztring  &Info);
    void Get_ISO_8859_9 (int64u Bytes, Ztring  &Info);
    void Get_MacRoman   (int64u Bytes, Ztring  &Info);
    void Get_String (int64u Bytes, std::string &Info);
    void Get_UTF8   (int64u Bytes, Ztring      &Info);
    void Get_UTF16  (int64u Bytes, Ztring      &Info);
    void Get_UTF16B (int64u Bytes, Ztring      &Info);
    void Get_UTF16L (int64u Bytes, Ztring      &Info);
    inline void Get_Local  (int64u Bytes, Ztring      &Info, const char*) {Get_Local(Bytes, Info);}
    inline void Get_ISO_6937_2 (int64u Bytes, Ztring  &Info, const char*) {Get_ISO_6937_2(Bytes, Info);}
    inline void Get_ISO_8859_1 (int64u Bytes, Ztring  &Info, const char*) {Get_ISO_8859_1(Bytes, Info);}
    inline void Get_ISO_8859_2 (int64u Bytes, Ztring  &Info, const char*) {Get_ISO_8859_2(Bytes, Info);}
    inline void Get_ISO_8859_5 (int64u Bytes, Ztring  &Info, const char*) {Get_ISO_8859_5(Bytes, Info);}
    inline void Get_ISO_8859_9 (int64u Bytes, Ztring  &Info, const char*) {Get_ISO_8859_9(Bytes, Info);}
    inline void Get_MacRoman   (int64u Bytes, Ztring  &Info, const char*) {Get_MacRoman(Bytes, Info);}
    inline void Get_String (int64u Bytes, std::string &Info, const char*) {Get_String(Bytes, Info);}
    inline void Get_UTF8   (int64u Bytes, Ztring      &Info, const char*) {Get_UTF8(Bytes, Info);}
    inline void Get_UTF16  (int64u Bytes, Ztring      &Info, const char*) {Get_UTF16(Bytes, Info);}
    inline void Get_UTF16B (int64u Bytes, Ztring      &Info, const char*) {Get_UTF16B(Bytes, Info);}
    inline void Get_UTF16L (int64u Bytes, Ztring      &Info, const char*) {Get_UTF16L(Bytes, Info);}
    void Peek_Local (int64u Bytes, Ztring      &Info);
    void Peek_UTF8  (int64u Bytes, Ztring      & Info);
    void Peek_String(int64u Bytes, std::string &Info);
    void Skip_Local (int64u Bytes,                    const char*) {if (Element_Offset+Bytes>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=(size_t)Bytes;}
    void Skip_ISO_6937_2(int64u Bytes,                const char*) {if (Element_Offset+Bytes>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=(size_t)Bytes;}
    void Skip_ISO_8859_1(int64u Bytes,                const char*) {if (Element_Offset+Bytes>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=(size_t)Bytes;}
    void Skip_String(int64u Bytes,                    const char*) {if (Element_Offset+Bytes>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=(size_t)Bytes;}
    void Skip_UTF8  (int64u Bytes,                    const char*) {if (Element_Offset+Bytes>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=(size_t)Bytes;}
    void Skip_UTF16B(int64u Bytes,                    const char*) {if (Element_Offset+Bytes>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=(size_t)Bytes;}
    void Skip_UTF16L(int64u Bytes,                    const char*) {if (Element_Offset+Bytes>Element_Size) {Trusted_IsNot(); return;} Element_Offset+=(size_t)Bytes;}
    #define Info_Local(_BYTES, _INFO, _NAME)  Ztring _INFO; Get_Local (_BYTES, _INFO, _NAME)
    #define Info_ISO_6937_2(_BYTES, _INFO, _NAME)  Ztring _INFO; Get_ISO_6937_2 (_BYTES, _INFO, _NAME)
    #define Info_UTF8(_BYTES, _INFO, _NAME)   Ztring _INFO; Get_UTF8  (_BYTES, _INFO, _NAME)
    #define Info_UTF16B(_BYTES, _INFO, _NAME) Ztring _INFO; Get_UTF16B(_BYTES, _INFO, _NAME)
    #define Info_UTF16L(_BYTES, _INFO, _NAME) Ztring _INFO; Get_UTF16L(_BYTES, _INFO, _NAME)
    size_t SizeUpTo0(size_t Size=(size_t)-1);

    //***************************************************************************
    // Pascal strings
    //***************************************************************************

    void Get_PA (std::string &Info);
    inline void Get_PA (std::string &Info, const char*) {Get_PA(Info);}
    void Peek_PA(std::string &Info);
    void Skip_PA();
    inline void Skip_PA(                   const char*) {Skip_PA();}
    #define Info_PA(_INFO, _NAME) Ztring _INFO; Get_PA (_INFO, _NAME)

    //***************************************************************************
    // Others, specialized
    //***************************************************************************

    void Attachment(const char* MuxingMode, const Ztring& Description = {}, const Ztring& Type = {}, const Ztring& MimeType = {}, bool IsCover = {});
    #if defined(MEDIAINFO_APV_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_AV2_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_PNG_YES) || defined(MEDIAINFO_VVC_YES)
    // Mastering display color volume as stored by each format: order of the primaries, units, names of the values in the trace
    enum mdcv_format
    {
        MdcvFormat_Hevc,    // G, B, R primaries (suggested order) in 0.00002 units, luminance in 0.0001 cd/m2, trace names of H.265 (H.264, H.265, MPEG-4 mdcv box...)
        MdcvFormat_Av1,     // R, G, B primaries in 0.16 fixed-point, maximum luminance in 24.8 fixed-point, minimum luminance in 18.14 fixed-point, trace names of AV1
        MdcvFormat_Av2,     // Units and suggested order of H.265, trace names of AV1
        MdcvFormat_Apv,     // Units and order of AV1, trace names of AV1 except for the luminance values
        MdcvFormat_Png,     // R, G, B primaries, units and trace names of H.265
    };
    void Get_MasteringDisplayColorVolume(Ztring& MasteringDisplay_ColorPrimaries, Ztring& MasteringDisplay_Luminance, mdcv_format MdcvFormat=MdcvFormat_Hevc);
    void Get_LightLevel(Ztring &MaxCLL, Ztring &MaxFALL, int32u Divisor=1);
    #endif
    #if defined(MEDIAINFO_APV_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_AV2_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MK_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_PNG_YES) || defined(MEDIAINFO_T35_YES) || defined(MEDIAINFO_VVC_YES)
    struct mastering_metadata_2086
    {
        int16u Primaries[8]; // G, B, R, white point (x then y)
        int32u Luminance[2];
    };
    void Get_MasteringDisplayColorVolume(Ztring &MasteringDisplay_ColorPrimaries, Ztring &MasteringDisplay_Luminance, mastering_metadata_2086 &Meta, bool FromAV1=false);
    #endif
    #if defined(MEDIAINFO_APV_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_AV2_YES) || defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MK_YES) || defined(MEDIAINFO_T35_YES) || defined(MEDIAINFO_VVC_YES)
    // HDR formats of a video stream, in display order, from the stream and from the ITU-T T.35 messages it carries
    enum hdr_format
    {
        HdrFormat_SmpteSt209410,
        HdrFormat_SmpteSt209440,
        HdrFormat_SmpteSt209450,
        HdrFormat_EtsiTs103433,
        HdrFormat_HdrVivid,
        HdrFormat_SmpteSt2086,
        HdrFormat_Max,
    };
    typedef std::map<video, Ztring[HdrFormat_Max]> hdr;
    void Fill_HDR(const hdr& HDR, size_t StreamPos=0); //Fills the HDR fields of a video stream from its HDR formats, a value common to all formats is shown once, else the values are aligned with " / "
    #endif
    void Fill_Orientation(stream_t StreamKind, size_t StreamPos, int8u Orientation, bool RotationIfZero=true); //Fills the rotation and mirror fields of a video or image stream from an Exif orientation value (1 to 8)
    bool Fill_HDR_Format(stream_t StreamKind, size_t StreamPos, const std::map<std::string, Ztring>& Values, bool Before=true); //Adds an HDR format (values of HDR_Format and HDR_Format_xxx fields) before or after the HDR formats already in a video or image stream, the values are aligned with " / ", false if the same HDR format with the same values is already there
    Ztring DolbyVision_EL_Layers(File__Analyze& Source, size_t Source_Pos, const std::map<std::string, Ztring>* Container=nullptr); //Dolby Vision layers of a video stream of Source, from the container configuration if any
    bool DolbyVision_EL_IsAlone(File__Analyze& Source, size_t Source_Pos, const std::map<std::string, Ztring>* Container=nullptr); //Dolby Vision enhancement layer without base layer
    void DolbyVision_EL_Merge(File__Analyze& Source, size_t Source_Pos, const std::map<std::string, Ztring>* Container, size_t StreamPos); //Dolby Vision enhancement layer of a video stream of Source merged in the base layer video stream StreamPos
    bool DolbyVision_EL_IsHalfResolution{}; //The stream is a Dolby Vision enhancement layer alone (base layer in another stream) with half the resolution of the base layer, from the RPU
    bool DolbyVision2_FromConfiguration{}; //dv_feature_flags of the Dolby Vision configuration, for the group filled by the stream parser
    #if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_VVC_YES)
    void Get_AmbientViewingEnvironment(float64& AmbientViewingEnvironment_Illuminance, Ztring& AmbientViewingEnvironment_Illuminance_string, Ztring& AmbientViewingEnvironment_Chromaticity);
    #endif
    #if defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_MK_YES) || defined(MEDIAINFO_T35_YES)
    void Get_SMPTE_ST_2094_40(int8u& application_version, bool& IsHDRplus, bool& tone_mapping_flag);
    #endif
    #if defined(MEDIAINFO_MPEGPS_YES) || defined(MEDIAINFO_MPEGTS_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MK_YES)
    void dvcC(bool has_dependency_pid=false, std::map<std::string, Ztring>* Infos=NULL, int16u* dependency_pid=NULL);
    #endif
    #if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_MPEG4_YES) || defined(MEDIAINFO_MXF_YES) || defined(MEDIAINFO_T35_YES)
    // Dolby Vision metadata, from the RPU or from Dolby Vision XML metadata
    struct DV_RPU {
        // Header, from the first RPU
        int16u rpu_format{};
        int8u vdr_rpu_profile{};
        int8u vdr_rpu_level{};
        int8u coefficient_data_type{};
        int8u coefficient_log2_denom{};
        int8u vdr_rpu_normalized_idc{};
        int8u bl_bit_depth{};
        int8u el_bit_depth{};
        int8u vdr_bit_depth{};
        int8u ext_mapping_idc{};
        int8u dm_compression{};
        int8u Profile_First{};
        int16u Profiles{}; // Bit field of the profiles deduced from each RPU header (HEVC rules)
        int8u Profile_Forced{}; // Profile from the codec, not from the RPU: 9 for AVC, 20 for MV-HEVC with 3D reference displays
        int32u Count_use_prev_vdr_rpu{}; // RPUs reusing the previous one (limited metadata compression)
        bool chroma_resampling_explicit_filter_flag{};
        bool BL_video_full_range_flag{};
        bool spatial_resampling_filter_flag{};
        bool el_spatial_resampling_filter_flag{};
        bool disable_residual_flag{};

        // Mapping, from the first RPU having it
        bool Mapping_Present{};
        int8u nlq_method_idc{};
        int32u mapping_color_space{};
        int32u mapping_chroma_format_idc{};
        int32u num_x_partitions_minus1{};
        int32u num_y_partitions_minus1{};

        // Display management, from the first RPU having it
        bool DM_Present{};
        int8u signal_bit_depth{};
        int8u signal_color_space{};
        int8u signal_chroma_format{};
        int8u signal_full_range_flag{};
        int16u signal_eotf{};
        int16u signal_eotf_param0{};
        int16u signal_eotf_param1{};
        int32u signal_eotf_param2{};
        int16u source_diagonal{};
        std::vector<int32u> Sources; // Unique (source_min_PQ<<16)|source_max_PQ values

        // Counts
        int32u Count{}; // RPUs
        int32u Count_Shot{};
        int32u Count_MEL{};
        int32u Count_FEL{};
        int32u Count_EL{}; // Enhancement layer NAL units in the same stream as the RPUs, none if the stream is the enhancement layer itself (e.g. UHD Blu-ray)
        int32u Count_CMv29{};
        int32u Count_CMv40{};
        bool IsFilled{}; // Streams are filled, Streams_Finish() may be called again (e.g. by Matroska) and must not add the same values twice

        // Extension blocks
        struct l5 {
            int16u Offsets[4]; // Left, right, top, bottom
            bool operator==(const l5& b) const { for (int i=0; i<4; i++) if (Offsets[i]!=b.Offsets[i]) return false; return true; }
        };
        struct l6 {
            int16u max_display_mastering_luminance;
            int16u min_display_mastering_luminance;
            float64 max_content_light_level;
            float64 max_frame_average_light_level;
            bool operator==(const l6& b) const { return max_display_mastering_luminance==b.max_display_mastering_luminance && min_display_mastering_luminance==b.min_display_mastering_luminance && max_content_light_level==b.max_content_light_level && max_frame_average_light_level==b.max_frame_average_light_level; }
        };
        struct l9 {
            int8u source_primary_index;
            bool Explicit;
            int16u Primaries[8]; // R, G, B, W pairs
            bool operator==(const l9& b) const { if (source_primary_index!=b.source_primary_index || Explicit!=b.Explicit) return false; for (int i=0; i<8; i++) if (Primaries[i]!=b.Primaries[i]) return false; return true; }
        };
        struct l10 {
            int8u target_display_index;
            int8u target_primary_index;
            int16u target_max_PQ;
            int16u target_min_PQ;
            bool operator==(const l10& b) const { return target_display_index==b.target_display_index && target_primary_index==b.target_primary_index && target_max_PQ==b.target_max_PQ && target_min_PQ==b.target_min_PQ; }
        };
        struct l11 {
            int8u content_type;
            int8u white_point;
            int8u reference_mode; // 0xFF if unknown
            bool operator==(const l11& b) const { return content_type==b.content_type && white_point==b.white_point && reference_mode==b.reference_mode; }
        };
        int16u L1_max_PQ{}; // Maximum of the values
        int16u L1_avg_PQ{}; // Maximum of the values
        int16u L5_First[4]{}; // Left, right, top, bottom
        int16u L5_Min[4]{};
        int16u L5_Max[4]{};
        bool L5_Present{};
        bool L254_Present{};
        bool L15_Present{}; // Dolby Vision 2
        int8u dm_mode{};
        int8u dm_version_index{};
        std::vector<int16u> L2_target_max_PQ;
        std::vector<l5> L5;
        std::vector<l6> L6;
        std::vector<int32u> L8_target_display_index; // Targets of the Level 8 trims (CM 4.0), 8-bit in the RPU, any unsigned integer in the XML
        std::vector<l9> L9;
        std::vector<l10> L10;
        std::vector<l11> L11;

        // From XML metadata only
        struct display { // A display or a color volume defined in the metadata
            int32u ID;
            float64 Luminance_Min; // cd/m2
            float64 Luminance_Max;
            Ztring Name;
            Ztring Gamut;
            Ztring Transfer;
            bool operator==(const display& b) const { return ID==b.ID && Luminance_Min==b.Luminance_Min && Luminance_Max==b.Luminance_Max && Name==b.Name && Gamut==b.Gamut && Transfer==b.Transfer; }
        };
        Ztring CMVersion;
        Ztring TrimVersion; // Second number of the Level 254 CMVersion (version 4.x and more)
        Ztring MasteringDisplay_Name;
        Ztring MasteringDisplay_ID;
        std::vector<int32u> L2_target_display_index; // Targets of the Level 2 trims (CM 2.9)
        std::vector<display> TargetDisplays; // Definitions of the targets (TargetDisplay list or Level 10)
        std::vector<display> L0; // Intended color volume (version 6)
        std::vector<display> SDRDefinitions; // Version 6
        std::vector<display> AnchorTargets; // Version 6
        std::vector<Ztring> CreationProfiles; // Version 6, profile name and variant name
        std::vector<std::pair<float64, float64> > CreativeEnvironments; // Version 6, surround luminance PQ and step out of black PQ, -1 if not present
        std::vector<float64> L11x; // Version 6, de-judder strength (translated value)
        std::vector<float64> Active_DisplayAspectRatios;
        int64u FrameRange_Start{(int64u)-1};
        int64u FrameRange_End{};

        void Merge(const DV_RPU& ToAdd); // Adds the RPUs of ToAdd after the ones already there, the caller provides them in display order
    };
    enum dv_source {
        DV_Source_HEVC,
        DV_Source_AVC,
        DV_Source_AV1,
        DV_Source_AV2,
        DV_Source_XML,
    };
    void DolbyVision_Streams_Fill(DV_RPU& Data, dv_source Source, size_t StreamPos = 0);
    static int16u DolbyVision_Nits_ToPQ12(float64 Nits);
    #endif
    #if defined(MEDIAINFO_AVC_YES) || defined(MEDIAINFO_HEVC_YES) || defined(MEDIAINFO_AV1_YES) || defined(MEDIAINFO_T35_YES)
    // Must be in bitstream before calling this function.
    void Get_DolbyVision_ReferenceProcessingUnit(DV_RPU& data, size_t BitsAfter = 0);
    #endif

    //***************************************************************************
    // Unknown
    //***************************************************************************

    void Skip_XX(int64u Bytes);
    inline void Skip_XX(int64u Bytes, const char*) {Skip_XX(Bytes);}

    //***************************************************************************
    // Flags
    //***************************************************************************

    void Get_Flags_ (int64u Flags, size_t Order, bool  &Info);
    void Get_FlagsM_ (int64u ValueToPut, int8u &Info); //Multiple
    #define Get_Flags(_FLAGS, _ORDER, _INFO, _NAME) Get_Flags_(_FLAGS, _ORDER, _INFO)
    #define Get_FlagsM(_VALUE, _INFO, _NAME) Get_FlagsM_(_VALUE, _INFO)
    #define Skip_Flags(_FLAGS, _ORDER, _NAME) noop()
    #define Skip_FlagsM(_VALUE, _NAME) noop()
    #define Info_Flags(_FLAGS, _ORDER, _INFO, _NAME) noop()

    //***************************************************************************
    // BitStream
    //***************************************************************************

    void Get_BS_ (int8u  Bits, int32u  &Info);
    void Get_SB_ (             bool    &Info);
    bool Get_SB_ ()                                              {bool Temp; Get_SB_(Temp); return Temp;}
    void Get_S1_ (int8u  Bits, int8u   &Info);
    void Get_S2_ (int8u  Bits, int16u  &Info);
    void Get_S3_ (int8u  Bits, int32u  &Info);
    void Get_S4_ (int8u  Bits, int32u  &Info);
    void Get_S5_ (int8u  Bits, int64u  &Info);
    void Get_S6_ (int8u  Bits, int64u  &Info);
    void Get_S7_ (int8u  Bits, int64u  &Info);
    void Get_S8_ (int8u  Bits, int64u  &Info);
    #define Get_BS(Bits, Info, Name) Get_BS_(Bits, Info)
    #define Get_SB(      Info, Name) Get_SB_(      Info)
    #define Get_S1(Bits, Info, Name) Get_S1_(Bits, Info)
    #define Get_S2(Bits, Info, Name) Get_S2_(Bits, Info)
    #define Get_S3(Bits, Info, Name) Get_S3_(Bits, Info)
    #define Get_S4(Bits, Info, Name) Get_S4_(Bits, Info)
    #define Get_S5(Bits, Info, Name) Get_S5_(Bits, Info)
    #define Get_S6(Bits, Info, Name) Get_S6_(Bits, Info)
    #define Get_S7(Bits, Info, Name) Get_S7_(Bits, Info)
    #define Get_S8(Bits, Info, Name) Get_S8_(Bits, Info)
    void Peek_BS(int8u  Bits, int32u  &Info);
    void Peek_SB(              bool    &Info);
    bool Peek_SB()                                              {bool Temp; Peek_SB(Temp); return Temp;}
    void Peek_S1(int8u  Bits, int8u   &Info);
    void Peek_S2(int8u  Bits, int16u  &Info);
    void Peek_S3(int8u  Bits, int32u  &Info);
    void Peek_S4(int8u  Bits, int32u  &Info);
    void Peek_S5(int8u  Bits, int64u  &Info);
    void Peek_S6(int8u  Bits, int64u  &Info);
    void Peek_S7(int8u  Bits, int64u  &Info);
    void Peek_S8(int8u  Bits, int64u  &Info);
    void Skip_BS_(size_t Bits);
    inline void Skip_SB_(           ) {Skip_BS_(1);}
    inline void Skip_S1_(int8u  Bits) {Skip_BS_(Bits);}
    inline void Skip_S2_(int8u  Bits) {Skip_BS_(Bits);}
    inline void Skip_S3_(int8u  Bits) {Skip_BS_(Bits);}
    inline void Skip_S4_(int8u  Bits) {Skip_BS_(Bits);}
    inline void Skip_S5_(int8u  Bits) {Skip_BS_(Bits);}
    inline void Skip_S6_(int8u  Bits) {Skip_BS_(Bits);}
    inline void Skip_S7_(int8u  Bits) {Skip_BS_(Bits);}
    inline void Skip_S8_(int8u  Bits) {Skip_BS_(Bits);}
    #define Skip_BS(Bits, Name) Skip_BS_(Bits)
    #define Skip_SB(      Name) Skip_SB_()
    #define Skip_S1(Bits, Name) Skip_S1_(Bits)
    #define Skip_S2(Bits, Name) Skip_S2_(Bits)
    #define Skip_S3(Bits, Name) Skip_S3_(Bits)
    #define Skip_S4(Bits, Name) Skip_S4_(Bits)
    #define Skip_S5(Bits, Name) Skip_S5_(Bits)
    #define Skip_S6(Bits, Name) Skip_S6_(Bits)
    #define Skip_S7(Bits, Name) Skip_S7_(Bits)
    #define Skip_S8(Bits, Name) Skip_S8_(Bits)
    void Mark_0 ();
    #define Mark_0_NoTrustError() Skip_SB_() //Use it for providing a warning instead of a non-trusting error
    void Mark_1 ();
    #define Mark_1_NoTrustError() Skip_SB_() //Use it for providing a warning instead of a non-trusting error
    #define Info_BS(_BITS, _INFO, _NAME) Skip_BS_(_BITS)
    #define Info_SB(_INFO, _NAME)        Skip_SB_(     )
    #define Info_S1(_BITS, _INFO, _NAME) Skip_S1_(_BITS)
    #define Info_S2(_BITS, _INFO, _NAME) Skip_S2_(_BITS)
    #define Info_S3(_BITS, _INFO, _NAME) Skip_S3_(_BITS)
    #define Info_S4(_BITS, _INFO, _NAME) Skip_S4_(_BITS)
    #define Info_S5(_BITS, _INFO, _NAME) Skip_S5_(_BITS)
    #define Info_S6(_BITS, _INFO, _NAME) Skip_S6_(_BITS)
    #define Info_S7(_BITS, _INFO, _NAME) Skip_S7_(_BITS)
    #define Info_S8(_BITS, _INFO, _NAME) Skip_S8_(_BITS)

    #define TEST_SB_GET(_CODE, _NAME) \
        { \
            Peek_SB(_CODE); \
            if (!_CODE) \
                Skip_SB_(); \
            else \
            { \
                Element_Begin_Named(); \
                Skip_SB_(); \

    #define TEST_SB_SKIP(_NAME) \
        { \
            if (!Peek_SB()) \
                Skip_SB_(); \
            else \
            { \
                Element_Begin_Named(); \
                Skip_SB_(); \

    #define TESTELSE_SB_GET(_CODE, _NAME) \
        { \
            Peek_SB(_CODE); \
            if (_CODE) \
            { \
                Element_Begin_Named(); \
                Skip_SB_(); \

    #define TESTELSE_SB_SKIP(_NAME) \
        { \
            if (Peek_SB()) \
            { \
                Element_Begin_Named(); \
                Skip_SB_(); \

    #define TESTELSE_SB_ELSE(_NAME) \
                Element_End0(); \
            } \
            else \
            { \
                Skip_SB_(); \

    #define TESTELSE_SB_END() \
            } \
        } \

    #define TEST_SB_END() \
                Element_End0(); \
            } \
        } \

    //***************************************************************************
    // BitStream (Little Endian)
    //***************************************************************************

    void Get_BT_ (int8u  Bits, int32u  &Info);
    void Get_TB_ (             bool    &Info);
    bool Get_TB_ ()                                              {bool Temp; Get_TB_(Temp); return Temp;}
    void Get_T1_ (int8u  Bits, int8u   &Info);
    void Get_T2_ (int8u  Bits, int16u  &Info);
    void Get_T4_ (int8u  Bits, int32u  &Info);
    void Get_T8_ (int8u  Bits, int64u  &Info);
    #define Get_BT(Bits, Info, Name) Get_BT_(Bits, Info)
    #define Get_TB(      Info, Name) Get_TB_(      Info)
    #define Get_T1(Bits, Info, Name) Get_T1_(Bits, Info)
    #define Get_T2(Bits, Info, Name) Get_T2_(Bits, Info)
    #define Get_T4(Bits, Info, Name) Get_T4_(Bits, Info)
    #define Get_T8(Bits, Info, Name) Get_T8_(Bits, Info)
    void Peek_BT(int8u  Bits, int32u  &Info);
    void Peek_TB(              bool    &Info);
    bool Peek_TB()                                              {bool Temp; Peek_TB(Temp); return Temp;}
    void Peek_T1(int8u  Bits, int8u   &Info);
    void Peek_T2(int8u  Bits, int16u  &Info);
    void Peek_T4(int8u  Bits, int32u  &Info);
    void Peek_T8(int8u  Bits, int64u  &Info);
    void Skip_BT_(size_t Bits);
    inline void Skip_TB_(           ) {Skip_BT_(1);}
    inline void Skip_T1_(int8u  Bits) {Skip_BT_(Bits);}
    inline void Skip_T2_(int8u  Bits) {Skip_BT_(Bits);}
    inline void Skip_T4_(int8u  Bits) {Skip_BT_(Bits);}
    inline void Skip_T8_(int8u  Bits) {Skip_BT_(Bits);}
    #define Skip_BT(Bits, Name) Skip_BT_(Bits)
    #define Skip_TB(      Name) Skip_TB_()
    #define Skip_T1(Bits, Name) Skip_T1_(Bits)
    #define Skip_T2(Bits, Name) Skip_T2_(Bits)
    #define Skip_T4(Bits, Name) Skip_T4_(Bits)
    #define Skip_T8(Bits, Name) Skip_T8_(Bits)
    #define Info_BT(_BITS, _INFO, _NAME) Skip_BT_(_BITS)
    #define Info_TB(_INFO, _NAME)        Skip_TB_(     )
    #define Info_T1(_BITS, _INFO, _NAME) Skip_T1_(_BITS)
    #define Info_T2(_BITS, _INFO, _NAME) Skip_T2_(_BITS)
    #define Info_T4(_BITS, _INFO, _NAME) Skip_T4_(_BITS)
    #define Info_T8(_BITS, _INFO, _NAME) Skip_T8_(_BITS)

    #define TEST_TB_GET(_CODE, _NAME) \
        { \
            Peek_TB(_CODE); \
            if (!_CODE) \
                Skip_TB_(); \
            else \
            { \
                Element_Begin_Named(); \
                Skip_TB_(); \

    #define TEST_TB_TKIP(_NAME) \
        { \
            if (!Peek_TB()) \
                Skip_TB_(); \
            else \
            { \
                Element_Begin_Named(); \
                Skip_TB_(); \

    #define TESTELSE_TB_GET(_CODE, _NAME) \
        { \
            Peek_TB(_CODE); \
            if (_CODE) \
            { \
                Element_Begin_Named(); \
                Skip_TB_(); \

    #define TESTELSE_TB_TKIP(_NAME) \
        { \
            if (Peek_TB()) \
            { \
                Element_Begin_Named(); \
                Skip_TB_(); \

    #define TESTELSE_TB_ELSE(_NAME) \
                Element_End0(); \
            } \
            else \
            { \
                Skip_TB_(); \

    #define TESTELSE_TB_END() \
            } \
        } \

    #define TEST_TB_END() \
                Element_End0(); \
            } \
        } \

    //***************************************************************************
    // Next code planning
    //***************************************************************************

    void NextCode_Add(int64u Code);
    void NextCode_Clear();
    bool NextCode_Test();

    //***************************************************************************
    // Element trusting
    //***************************************************************************

    void Trusted_IsNot (const char*)                                            {Trusted_IsNot();}
    void Trusted_IsNot ();
    bool Trusted_Get   () {return !Element[Element_Level].UnTrusted;}

    //***************************************************************************
    // Stream filling
    //***************************************************************************

    //Elements - Preparation of element from external app
    size_t Stream_Prepare   (stream_t KindOfStream, size_t StreamPos=(size_t)-1);
    size_t Stream_Erase     (stream_t KindOfStream, size_t StreamPos);

    //Fill with datas (with parameter as a size_t)
    void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, const Ztring  &Value, bool Replace=false);
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, const std::string &Value, bool Replace=false) {Fill(StreamKind, StreamPos, Parameter, Ztring().From_UTF8(Value.c_str(), Value.size()), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, const std::string &Value, bool Utf8, bool Replace) {if (Utf8) Fill(StreamKind, StreamPos, Parameter, Ztring().From_UTF8(Value.c_str(), Value.size()), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring().From_Local(Value.c_str(), Value.size()), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, const char*    Value, size_t Value_Size=Unlimited, bool Utf8=true, bool Replace=false) {if (Utf8) Fill(StreamKind, StreamPos, Parameter, Ztring().From_UTF8(Value, Value_Size), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring().From_Local(Value, Value_Size), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, const wchar_t* Value, size_t Value_Size=Unlimited, bool Replace=false) {Fill(StreamKind, StreamPos, Parameter, Ztring().From_Unicode(Value, Value_Size), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int8u          Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int8s          Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int16u         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int16s         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int32u         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int32s         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int64u         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, int64s         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
           void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, float64        Value, int8u AfterComma=3, bool Replace=false);
    #ifdef SIZE_T_IS_LONG
    inline void Fill (stream_t StreamKind, size_t StreamPos, size_t Parameter, size_t         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    #endif //SIZE_T_IS_LONG
    //Fill with datas
    struct fill_value;
    void Fill_Number (stream_t StreamKind, size_t StreamPos, size_t Parameter, const Variant& Number, bool Replace); //Integer or decimal number, stored without its text if nothing needs this text
    void Fill_Number (stream_t StreamKind, size_t StreamPos, const char* Parameter, const Variant& Number, bool Replace);
    void Fill_More (stream_t StreamKind, size_t StreamPos, const char* Parameter, fill_value& Value, bool Replace);
    void Fill_Same (stream_t StreamKind, size_t StreamPos, size_t Parameter, fill_value& Value, bool Replace=false);
    void Fill_Source (stream_t StreamKind, size_t StreamPos, size_t Parameter);
    void Fill_After (stream_t StreamKind, size_t StreamPos, size_t Parameter, fill_value& Value, bool Replace, const Ztring& Format_Previous);
    void Fill_Dup (stream_t StreamKind, size_t StreamPos, const char* Parameter, const Ztring  &Value, bool Replace=false);
    void Fill_Measure (stream_t StreamKind, size_t StreamPos, const char* Parameter, const Ztring  &Value, const Ztring& Measure, bool Replace=false);
    inline void Fill_Measure(stream_t StreamKind, size_t StreamPos, const char* Parameter, const string&  Value, const Ztring& Measure, bool /*Utf8*/=true, bool Replace=false) {Fill_Measure(StreamKind, StreamPos, Parameter, Ztring().From_UTF8(Value.c_str(), Value.size()), Measure, Replace);}
    inline void Fill_Measure(stream_t StreamKind, size_t StreamPos, const char* Parameter, int            Value, const Ztring& Measure, int8u Radix=10, bool Replace=false) {Fill_Measure(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Measure, Replace);}
    inline void Fill_Measure(stream_t StreamKind, size_t StreamPos, const char* Parameter, float64        Value, const Ztring& Measure, int8u AfterComma=3, bool Replace=false) {Fill_Measure(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, AfterComma), Measure, Replace);}
    void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, const Ztring  &Value, bool Replace=false);
    void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, ZtringList &Value, ZtringList& Id, bool Replace=false);
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, const std::string &Value, bool Replace=false) {Fill(StreamKind, StreamPos, Parameter, Ztring().From_UTF8(Value.c_str(), Value.size()), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, const std::string &Value, bool Utf8, bool Replace) {if (Utf8) Fill(StreamKind, StreamPos, Parameter, Ztring().From_UTF8(Value.c_str(), Value.size()), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring().From_Local(Value.c_str(), Value.size()), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, const char*    Value, size_t Value_Size=Unlimited, bool Utf8=true, bool Replace=false) {if (Utf8) Fill(StreamKind, StreamPos, Parameter, Ztring().From_UTF8(Value, Value_Size), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring().From_Local(Value, Value_Size), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, const wchar_t* Value, size_t Value_Size=Unlimited, bool Replace=false) {Fill(StreamKind, StreamPos, Parameter, Ztring().From_Unicode(Value, Value_Size), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int8u          Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int8s          Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int16u         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int16s         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int32u         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int32s         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int64u         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, int64s         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, float32        Value, int8u AfterComma=3, bool Replace=false) {Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value, AfterComma), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, float64        Value, int8u AfterComma=3, bool Replace=false) {Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value, AfterComma), Replace);}
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, float80        Value, int8u AfterComma=3, bool Replace=false) {Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, AfterComma), Replace);}
    #ifdef SIZE_T_IS_LONG
    inline void Fill (stream_t StreamKind, size_t StreamPos, const char* Parameter, size_t         Value, int8u Radix=10, bool Replace=false) {if (Radix==10) Fill_Number(StreamKind, StreamPos, Parameter, Variant(Value), Replace); else Fill(StreamKind, StreamPos, Parameter, Ztring::ToZtring(Value, Radix).MakeUpperCase(), Replace);}
    #endif //SIZE_T_IS_LONG
    struct fill_temp_item
    {
        Ztring Parameter;
        Ztring Value;
    };
    void Fill_SetOptions(stream_t StreamKind, size_t StreamPos, const char* Parameter, const char* Options);
    void Fill_Rating(stream_t StreamKind, size_t StreamPos, float64 Stars, const Ztring& Value, int16u Scale, const Ztring& Source=Ztring()); //Personal rating
    vector<fill_temp_item> Fill_Temp[Stream_Max+1]; // +1 because Fill_Temp[Stream_Max] is used when StreamKind is unknown
    map<string, string> Fill_Temp_Options[Stream_Max+1]; // +1 because Fill_Temp[Stream_Max] is used when StreamKind is unknown
    #if MEDIAINFO_CONFORMANCE
    map<string, string> Fill_Temp_Conformance[Stream_Max+1]; // Structured data of the conformance fields filled before their stream exists
    #endif //MEDIAINFO_CONFORMANCE
    struct stream_more_index // Positions of unknown parameters per name, in order to avoid scanning all of them for each new value
    {
        struct name // Name of a parameter, or beginning of the names of a group of parameters ("A" and "A B" for "A B C")
        {
            int32u              Hash;
            int32u              Size; // Count of bytes, they are read in the last line
            int32s              First; // First line with exactly this name, -1 if there is none
            int32s              Last; // Last line with a name which is this name or which begins with this name and a space, -1 if there is no more line
        };
        const Variant*          Data=nullptr; // First line of the list
        size_t                  Size=0; // Count of lines of the list, (size_t)-1 if the index must be rebuilt
        vector<name>            Names; // Contiguous for quick update when a line is inserted
        vector<int32u>          Table; // Hash table, content is the position in Names plus 1, 0 if there is none

        stream_more_index() {}
        stream_more_index(stream_more_index&&)=default; // Moved and never copied when there are more streams
        stream_more_index& operator=(stream_more_index&&)=default;
        name* Find(const Variant& List, const char* Name, size_t Name_Size, int32u Hash, size_t& Slot, bool& IsCoherent);
        void Grow();
        void Add(const Variant& List, size_t Pos);
        bool Remove(const Variant& List, size_t Pos);
    };
    vector<stream_more_index> Stream_More_Index[Stream_Max]; // Per stream, may have less items than the count of streams
    stream_more_index& Stream_More_Index_Get(stream_t StreamKind, size_t StreamPos);
    const stream_more_index::name* Stream_More_Index_Find(stream_t StreamKind, size_t StreamPos, const char* Name, size_t Name_Size);
    size_t Stream_More_Find(stream_t StreamKind, size_t StreamPos, const char* Name); // Name is in UTF-8, as it is stored
    void Stream_More_Insert(stream_t StreamKind, size_t StreamPos, size_t Pos, Variant&& Line);
    void Stream_More_Erase(stream_t StreamKind, size_t StreamPos, size_t Pos);
    bool Stream_More_IsEmpty(stream_t StreamKind, size_t StreamPos, const Ztring& Name);
    void Fill_Flush ();
    static size_t Fill_Parameter(stream_t StreamKind, generic StreamPos);

    Ztring Retrieve (stream_t StreamKind, size_t StreamPos, size_t Parameter, info_t KindOfInfo=Info_Text);
    Ztring Retrieve (stream_t StreamKind, size_t StreamPos, const char* Parameter, info_t KindOfInfo=Info_Text);
    Variant Retrieve_Value (stream_t StreamKind, size_t StreamPos, size_t Parameter); //Value as it is stored, a number is not converted to a text
    Variant Retrieve_Value (stream_t StreamKind, size_t StreamPos, const char* Parameter);
    bool Retrieve_IsEmpty (stream_t StreamKind, size_t StreamPos, size_t Parameter); //Is there no value? Without a copy of the value
    bool Retrieve_IsEmpty (stream_t StreamKind, size_t StreamPos, const char* Parameter);
    const Variant* Retrieve_Find (stream_t StreamKind, size_t StreamPos, size_t Parameter);
    const Variant* Retrieve_Find (stream_t StreamKind, size_t StreamPos, const char* Parameter);

    void Clear (stream_t StreamKind, size_t StreamPos, size_t Parameter);
    void Clear (stream_t StreamKind, size_t StreamPos, const char* Parameter);
    void Clear (stream_t StreamKind, size_t StreamPos);
    void Clear (stream_t StreamKind);
    inline void Clear () {File__Base::Clear();}

    //***************************************************************************
    // Filling
    //***************************************************************************

    //Actions
    void Accept        (const char* ParserName=NULL);
    void Accept        (File__Analyze* Parser);
    void Reject        (const char*)                                            {Reject();}
    void Reject        ();
    void Reject        (File__Analyze* Parser);
    void Fill          (const char* ParserName=NULL);
    void Fill          (File__Analyze* Parser);
    void Update        (const char*)                                            {Fill();}
    void Update        ();
    void Update        (File__Analyze* Parser);
    void Finish        (const char*)                                            {Finish();}
    void Finish        ();
    void Finish        (File__Analyze* Parser);
    void ForceFinish   (const char* ParserName=NULL);
    void ForceFinish   (File__Analyze* Parser);
    void GoTo          (int64u GoTo_, const char*)                              {GoTo(GoTo_);}
    void GoTo          (int64u GoTo);
    void GoToFromEnd   (int64u GoToFromEnd_, const char*)                       {GoToFromEnd(GoToFromEnd_);}
    void GoToFromEnd   (int64u GoToFromEnd);
    int64u Element_Code_Get (size_t Level);
    int64u Element_TotalSize_Get (size_t LevelLess=0);
    bool Element_IsComplete_Get ();
    void Element_ThisIsAList ();
    void Element_WaitForMoreData ();
    void Element_DoNotTrust (const char*)                                       {Element_DoNotTrust();}
    void Element_DoNotTrust ();
    inline void Element_DoNotShow () {}
    inline void Element_Show () {}
    inline bool Element_Show_Get () {return false;}
    inline void Element_Show_Add (const Ztring &) {}

    //Status
    bool Element_IsOK ();
    bool Element_IsNotFinished ();
    bool Element_IsWaitingForMoreData ();

    //***************************************************************************
    // Merging
    //***************************************************************************

    //Utils
public :
    size_t Merge(MediaInfo_Internal &ToAdd, bool Erase=true); //Merge 2 File_Base
    size_t Merge(MediaInfo_Internal &ToAdd, stream_t StreamKind, size_t StreamPos_From, size_t StreamPos_To, bool Erase=true); //Merge 2 streams
    size_t Merge(File__Analyze &ToAdd, bool Erase=true); //Merge 2 File_Base
    size_t Merge(File__Analyze &ToAdd, stream_t StreamKind, size_t StreamPos_From, size_t StreamPos_To, bool Erase=true); //Merge 2 streams
    void Merge_HDR(size_t StreamPos_To, const Ztring* Container, const Ztring* ToAdd, const Ztring& ToAdd_colour_range, const Ztring& ToAdd_matrix_coefficients, const Ztring& ToAdd_transfer_characteristics); //Merge HDR formats of a container and of a stream, from Video_HDR_Format to Video_HDR_Format_Compatibility

    //Tags in a format which is not the one of the container, in the order of their priority: audio formats then image formats, the formats with the most limits (size of the fields, no character encoding, no fraction of second) are the last ones
    enum tags_format
    {
        Tags_Id3v2,
        Tags_ApeTag,
        Tags_Lyrics3,
        Tags_Id3v1,
        Tags_Xmp,
        Tags_Exif,
        Tags_Iim,
        Tags_Photoshop,
        Tags_Max
    };
    void Merge_Tags(File__Analyze &ToAdd, tags_format Format); //General part only, merged when the parsing is finished: the tags of the container have priority, then the formats in the order above, a content which is not the same in 2 of them is a conformance error
    struct tags_item
    {
        tags_format Format;
        string Name;
        string Options; //Of a parameter which is not in the list of the parameters of the stream kind
        Ztring Value;
        bool IsFilled=false; //The parameter of this parser is filled from this item
    };
    vector<tags_item> Tags_ToMerge;

    void CodecID_Fill           (const Ztring &Value, stream_t StreamKind, size_t StreamPos, infocodecid_format_t Format, stream_t StreamKind_CodecID=Stream_Max);
    void PixelAspectRatio_Fill  (const fill_value& Value, stream_t StreamKind, size_t StreamPos, size_t Parameter_Width, size_t Parameter_Height, size_t Parameter_PixelAspectRatio, size_t Parameter_DisplayAspectRatio);
    void DisplayAspectRatio_Fill(const fill_value& Value, stream_t StreamKind, size_t StreamPos, size_t Parameter_Width, size_t Parameter_Height, size_t Parameter_PixelAspectRatio, size_t Parameter_DisplayAspectRatio);
    #if MEDIAINFO_EVENTS
    static stream_t Streamkind_Get(int8u* ParserIDs, size_t StreamIDs_Size) {if ((ParserIDs[StreamIDs_Size-1]&0xF0)==0x80) return Stream_Video; if ((ParserIDs[StreamIDs_Size-1]&0xF0)==0xA0) return Stream_Audio; return Stream_Max;}
    stream_t Streamkind_Get() {return Streamkind_Get(ParserIDs, StreamIDs_Size);}
    #endif //MEDIAINFO_EVENTS

    //***************************************************************************
    // Finalize
    //***************************************************************************

    //End
    void Streams_Finish_Tags();
    void Streams_Finish_Global();
    void Streams_Finish_HumanReadable_Prepare(); //Computed now or at the first output
    void Streams_Finish_HumanReadable();

protected :
    void Streams_Finish_Rotation(stream_t StreamKind, size_t StreamPos);
    void Streams_Finish_StreamOnly();
    void Streams_Finish_StreamOnly(stream_t StreamKid, size_t StreamPos);
    void Streams_Finish_StreamOnly_General(size_t StreamPos);
    void Streams_Finish_StreamOnly_General_Curate(size_t StreamPos);
    void Streams_Finish_StreamOnly_Video(size_t StreamPos);
    void Streams_Finish_StreamOnly_Audio(size_t StreamPos);
    void Streams_Finish_StreamOnly_Text(size_t StreamPos);
    void Streams_Finish_StreamOnly_Other(size_t StreamPos);
    void Streams_Finish_StreamOnly_Image(size_t StreamPos);
    void Streams_Finish_StreamOnly_Menu(size_t StreamPos);
    void Streams_Finish_InterStreams();
    void Streams_Finish_Cosmetic();
    void Streams_Finish_Cosmetic(stream_t StreamKid, size_t StreamPos);
    void Streams_Finish_Cosmetic_General(size_t StreamPos);
    void Streams_Finish_Cosmetic_Video(size_t StreamPos);
    void Streams_Finish_Cosmetic_Audio(size_t StreamPos);
    void Streams_Finish_Cosmetic_Text(size_t StreamPos);
    void Streams_Finish_Cosmetic_Chapters(size_t StreamPos);
    void Streams_Finish_Cosmetic_Image(size_t StreamPos);
    void Streams_Finish_Cosmetic_Menu(size_t StreamPos);
    void Streams_Finish_HumanReadable_PerStream(stream_t StreamKind, size_t StreamPos, size_t Parameter);

    void Tags ();
    float64 Video_FrameRate_Rounded (float64 Value);
    void Video_FrameRate_Rounding (stream_t StreamKind, size_t Pos, size_t Parameter);
    void Video_BitRate_Rounding (size_t Pos, video Parameter);
    void Audio_BitRate_Rounding (size_t Pos, audio Parameter);
    bool Video_BitRate_Rounding_Disabled=false; //For an exact video bit rate (e.g. from the size of all elements), not rounded to a well known value

    //Utils - Finalize
    void Duration_Duration123   (stream_t StreamKind, size_t StreamPos, size_t Parameter);
    void FileSize_FileSize123   (stream_t StreamKind, size_t StreamPos, size_t Parameter);
    void Kilo_Kilo123           (stream_t StreamKind, size_t StreamPos, size_t Parameter);
    void Value_Value123         (stream_t StreamKind, size_t StreamPos, size_t Parameter);
    void YesNo_YesNo            (stream_t StreamKind, size_t StreamPos, size_t Parameter);

    //***************************************************************************
    //
    //***************************************************************************

protected :
    //Save for speed improvement
    int8u           Config_Demux;
    Ztring          Config_LineSeparator;
    enum stream_source
    {
        IsContainer,
        IsStream,
        IsContainerExtra,
        StreamSource_Max,
    };
    stream_source   StreamSource;
    bool            StreamSource_IsShared; //Several streams of the same kind (e.g. programs) share the stream, its size is not the one of the first stream

    //Configuration
    bool DataMustAlwaysBeComplete;  //Data must always be complete, else wait for more data
    bool MustUseAlternativeParser;  //Must use the second parser (example: for Data part)

    //Synchro
    bool MustParseTheHeaderFile;    //There is an header part, must parse it
    size_t Trusted;
    size_t Trusted_Multiplier;

    //Elements
    size_t Element_Level;           //Current level
    size_t Element_Level_Overflow;  //Begins beyond the element stack capacity
    bool   Element_WantNextLevel;   //Want to go to the next leavel instead of the same level

    //Element
    int64u Element_Code;            //Code filled in the file, copy of Element[Element_Level].Code
    int64u Element_Offset;          //Position in the Element (without header)
    int64u Element_Size;            //Size of the Element (without header)

private :
    //***************************************************************************
    // Buffer
    //***************************************************************************

    void Buffer_Clear(); //Clear the buffer
    int64u File_Size_Real; //Real file size while Open_Buffer_Finalize() parses the last data with the end of the data as File_Size, (int64u)-1 outside of it or if unknown
protected :
    //Buffer
    void Open_Buffer_Continue_Parse(const int8u* Buffer, size_t Buffer_Size);
    bool Open_Buffer_Continue_Loop();
    const int8u* Buffer;
public : //TO CHANGE
    size_t Buffer_Size;
    int64u Buffer_TotalBytes;
    int64u Buffer_TotalBytes_FirstSynched;
    int64u Buffer_TotalBytes_LastSynched;
    int64u Buffer_PaddingBytes;
    int64u Buffer_JunkBytes;
    int64u Buffer_NotStreamBytes; //Bytes of the file which are not stream data (tags...), the real stream size is the file size without them
    float64 Stream_BitRateFromContainer;
protected :
    int8u* Buffer_Temp;
    size_t Buffer_Temp_Size;
    size_t Buffer_Temp_Size_Max;
    size_t Buffer_Offset; //Temporary usage in this parser
    size_t Buffer_Offset_Temp; //Temporary usage in this parser
    int64u Buffer_AddedBytes; //Count of the bytes added to the buffer, Buffer[i] is the byte number Buffer_AddedBytes-Buffer_Size+i whatever File_Offset is, a number is never given to 2 bytes (e.g. after a jump)
    size_t Buffer_MinimumSize;
    size_t Buffer_MaximumSize;
    int64u Buffer_TotalBytes_FirstSynched_Max;
    int64u FirstSynched_TagEnd; //End of the ID3v2 tags at the start of the file, the first synchronization of a top-level parser which does not parse them is not searched before it
    int64u Buffer_TotalBytes_Fill_Max;
    friend class File__Tags_Helper;
    friend class File__MultipleParsing;
    friend class File_Usac;
    friend class File_Mk;
    friend class File_Riff;
    friend class File_Mpeg4;
    friend class File_Hevc;

    //***************************************************************************
    // Helpers
    //***************************************************************************

    bool FileHeader_Begin_0x000001();
    bool FileHeader_Begin_XML(tinyxml2::XMLDocument &Document, bool Reject_IfMalformed=true);
    size_t FileHeader_Begin_XML_Start();
    bool Synchronize_0x000001(bool NeedFour = false);
    size_t Search_0x000001(size_t Pos, size_t MinSize); //Next start code with at least MinSize bytes from its beginning, else where the search continues when more data is available
public:
    #if defined(MEDIAINFO_FILE_YES)
    void TestContinuousFileNames(size_t CountOfFiles=24, Ztring FileExtension=Ztring(), bool SkipComputeDelay=false);
    void TestDirectory();
    #else //defined(MEDIAINFO_FILE_YES)
    void TestContinuousFileNames(size_t =24, Ztring =Ztring(), bool =false) {}
    void TestDirectory() {}
    #endif //defined(MEDIAINFO_FILE_YES)
    #if MEDIAINFO_FIXITY
    bool FixFile(int64u FileOffsetForWriting, const int8u* ToWrite, const size_t ToWrite_Size);
    #endif// MEDIAINFO_FIXITY

private :

    //***************************************************************************
    // Elements
    //***************************************************************************

    //Data
    bool   Data_Parse_IsRunning;    //Levels of the element being parsed must not be ended by ForceFinish()

    //Element
public: //TO CHANGE
    BitStream_Fast_Mixed* BS;       //For conversion from bytes to bitstream
    BitStream*      BT;             //For conversion from bytes to bitstream (Little Endian)
    //Emulation prevention, see Element_Unescape_Begin(): the data before each copy, a copy without emulation_prevention_three_byte is parsed if not empty
    struct unescape
    {
        const int8u*    Buffer;
        size_t          Buffer_Offset;
        size_t          Buffer_Size;
        int64u          File_Offset;
        int64u          Element_Size;
        int64u          Element_Offset_End; //Element_Offset after the copy
    };
    std::vector<unescape> Unescapes;
    int64u Header_Size;             //Size of the header of the current element
    bool   Header_IsProblem;        //The header of the current element is not trusted, its data is not parsed
private :

    //Elements
    size_t Element_Level_Base;      //From other parsers

public : //For very quick access, to not use except if you know what you do
    struct element_details
    {
        int64u  Code;               //Code filled in the file
        int64u  Next;               //
        bool    WaitForMoreData;    //This element is not complete, we need more data
        bool    UnTrusted;          //This element has a problem
        bool    IsComplete;         //This element is fully buffered, no need of more
    };
    std::vector<element_details> Element;

private :

    //NextCode
    std::map<int64u, bool> NextCode;

    //BookMarks
    size_t              BookMark_Element_Level;
    int64u              BookMark_GoTo;
    std::vector<int64u> BookMark_Code;
    std::vector<int64u> BookMark_Next;

public :
    void BookMark_Set(size_t Element_Level_ToGet=(size_t)-1);
    void BookMark_Get();
    virtual bool BookMark_Needed()                                              {return false;};

    //Temp
    std::bitset<32> Status;
    enum status
    {
        IsAccepted,
        IsFilled,
        IsUpdated,
        IsFinished,
        Reserved_04,
        Reserved_05,
        Reserved_06,
        Reserved_07,
        Reserved_08,
        Reserved_09,
        Reserved_10,
        Reserved_11,
        Reserved_12,
        Reserved_13,
        Reserved_14,
        Reserved_15,
        User_16,
        User_17,
        User_18,
        User_19,
        User_20,
        User_21,
        User_22,
        User_23,
        User_24,
        User_25,
        User_26,
        User_27,
        User_28,
        User_29,
        User_30,
        User_31,
    };
    bool ShouldContinueParsing;

    //Configuration
    bool MustSynchronize;
    bool CA_system_ID_MustSkipSlices;
    bool FillAllMergedStreams;
    bool Tags_AtStart_AreParsed; //The parser parses the tags at the start of the file itself (File__Tags_Helper)

    //Demux
    enum contenttype
    {
        ContentType_MainStream,
        ContentType_SubStream,
        ContentType_Header,
        ContentType_Synchro
    };
    #if MEDIAINFO_DEMUX
        void Demux (const int8u* Buffer, size_t Buffer_Size, contenttype ContentType, const int8u* OriginalBuffer=NULL, size_t OriginalBuffer_Size=0);
        virtual bool Demux_UnpacketizeContainer_Test() {return true;}
        bool Demux_UnpacketizeContainer_Test_OneFramePerFile();
        void Demux_UnpacketizeContainer_Demux(bool random_access=true);
        void Demux_UnpacketizeContainer_Demux_Clear();
        bool Demux_EventWasSent_Accept_Specific;
    #else //MEDIAINFO_DEMUX
        #define Demux(_A, _B, _C)
    #endif //MEDIAINFO_DEMUX
    #if MEDIAINFO_DECODE
        void Decoded(const int8u* Buffer, size_t Buffer_Size);
    #endif //MEDIAINFO_DECODE

    //Events data
    bool    PES_FirstByte_IsAvailable;
    bool    PES_FirstByte_Value;

    int64u  Unsynch_Frame_Count;

    //AES
    #if MEDIAINFO_AES
        AESdecrypt* AES;
        int8u*      AES_IV;
        int8u*      AES_Decrypted;
        size_t      AES_Decrypted_Size;
    #endif //MEDIAINFO_AES

    //Hash
    #if MEDIAINFO_HASH
        HashWrapper*        Hash;
        int64u              Hash_Offset;
        int64u              Hash_Only_Offset;
        void                Hash_Fill();
        void                Hash_ReadUpToFileEnd(int64u Reader_Offset);
    #endif //MEDIAINFO_HASH

    //Conformance messages: a parser gives the identifier of a message and the values of its arguments, the catalog (MediaInfo_Conformance_List.h) has its level, its field and its text
    //Messages found when testing the compliance with a specification (e.g. a profile or an edition of a standard), filled later
    struct conformance_error
    {
        conformance::id     Id;
        conformance::args   Args;
        string              Value; //Text of the message (empty if conformance is disabled)
        string              StreamID; //ID of the stream the error is about, empty if it is about the whole file
        size_t              Key_Size; //Size of the part of the text before the actual value
    };
    struct conformance_errors : vector<conformance_error>
    {
        bool StopAtFirst=false; //Only the first error is needed, e.g. when testing if a file is a candidate before parsing more data
        string StreamID; //ID of the stream the next errors are about, empty if they are about the whole file
        bool Add(conformance::id Id, conformance::args Args={}); //Adds the error about StreamID if it is not already present for this stream (ignoring the actual and expected values), returns true if the test must stop
    };
    static const int64u Conformance_Offset_Parser=(int64u)-2; //The message is at the position of the parser (frame, time and offset)
    void                Fill_Conformance_Field(stream_t StreamKind, size_t StreamPos, conformance::id Id, const conformance::args& Args = {}, bool Replace = false); //Conformance field filled directly, without the conformance message list (no location); without conformance support, only for the CONFORMANCE_MESSAGE_ALWAYS messages

    #if MEDIAINFO_CONFORMANCE
        void*               Conformance_Data;
        bitset8             ConformanceFlags; //Profiles the stream is checked against, a message filled with flags is kept only if one of them is set here
        void                Fill_Conformance(conformance::id Id, conformance::args Args = {}, bitset8 Flags = {}, stream_t StreamKind = Stream_Max, size_t StreamPos = 0, int64u Offset = Conformance_Offset_Parser); //Flags: profiles the message is for, all if none; stream: last stream if Stream_Max; Offset: offset of the item the message is about instead of the position of the parser (no frame or time), (int64u)-1 if the message is about the whole stream
        void                Fill_Conformance(const conformance_errors& Errors, const string& Profile = {}, stream_t StreamKind = Stream_Max, size_t StreamPos = 0, const char* Field = nullptr); //Messages about a whole stream; Profile: specification adding these constraints to the ones of the format (e.g. "SMPTE_ST_2067-2"), empty for the specification of the format; stream of the messages without stream ID or with an unknown one; Field: field instead of the fields of the catalog, when the same checks are reported at another place
        void                Fill_Conformance_Text(stream_t StreamKind, size_t StreamPos, const string& Field, const string& Text, const string& Data, bool ReplaceYes = false); //Field of a message with its text and its structured data, "Yes" in its empty parent fields; ReplaceYes: the text replaces the "Yes" of a field which is also a parent field
        void                Fill_SetConformance(stream_t StreamKind, size_t StreamPos, const char* Parameter, const string& Data, bool Replace = false); //Structured data of a conformance field, added to the current data if not Replace (empty with Replace: no more data)
        string              Retrieve_Conformance(stream_t StreamKind, size_t StreamPos, const char* Parameter); //Structured data of a conformance field
        void                Merge_Conformance_Data(MediaInfo_Internal &ToAdd, stream_t StreamKind, size_t StreamPos_From, size_t StreamPos_To, size_t Pos); //Structured data of a conformance field of a merged file
        void                Clear_Conformance();
        void                Merge_Conformance(bool FromConfig = false);
        void                Merge_Conformance(File__Analyze& Sub); //Items found by a sub-parser parsing a part of the current element
        void                DolbyVision_Metadata_Check(File__Analyze& Video, size_t Video_Pos, File__Analyze& Metadata, size_t Metadata_Pos, size_t StreamPos); //Dolby Vision metadata (XML) compared with the video it describes, messages in the video stream StreamPos
        void                Streams_Finish_Conformance(stream_t StreamKind = Stream_Max, size_t StreamPos = (size_t)-1);
        void                Conformance_Stream_Move(stream_t StreamKind, size_t StreamPos, size_t StreamPos_Target); //Items about a stream moved to another stream (e.g. merged streams)
        void                Conformance_Stream_Erase(stream_t StreamKind, size_t StreamPos); //Positions of the items about the next streams after the stream is erased
        void                Conformance_Data_Init();
        void                Conformance_Position_Update();
        virtual void        Conformance_Position_Adjust(int64u& /*Frame_Count*/, int64u& /*Frame_Count_NotParsedIncluded*/, int64u& /*SubFramePos*/) {} //For a parser knowing more about the position of its messages than the common computing, e.g. the position inside the frame (index of a frame carried by the frame)
        std::shared_ptr<void> Conformance_Pending_Get(); //Messages not merged yet, for setting them back after a part of the stream is parsed again or rejected
        void                Conformance_Pending_Set(const std::shared_ptr<void>& Pending);
        virtual string      CreateElementName();
        string              Conformance_Prefix(const char* Prefix); //Prefix, or parser name if no prefix, with "_" if ending with a digit
        void                IsTruncated(int64u ExpectedSize = (int64u)-1, bool MoreThan = false, const char* Prefix = nullptr);
        void                DurationIssue(int64u ActualDuration, int64u ExpectedDuration = (int64u)-1, bool MoreThan = false, const char* Prefix = nullptr);
        void                RanOutOfData(const char* Prefix = nullptr);
        void                SynchLost(const char* Prefix = nullptr, int64u CountOfBytes = 0, bool AreZero = false, int64u Offset = (int64u)-1); //Offset of the first lost byte, by default CountOfBytes before the current position
    #else //MEDIAINFO_CONFORMANCE
        void                Fill_Conformance(conformance::id, const conformance::args& = {}, bitset8 = {}, stream_t = Stream_Max, size_t = 0, int64u = Conformance_Offset_Parser) {}
        void                Fill_Conformance(const conformance_errors&, const string& = {}, stream_t = Stream_Max, size_t = 0, const char* = nullptr) {}
        void                Clear_Conformance() {}
        void                Merge_Conformance(bool /*FromConfig*/ = false) {}
        void                Merge_Conformance(File__Analyze&) {}
        void                DolbyVision_Metadata_Check(File__Analyze&, size_t, File__Analyze&, size_t, size_t) {}
        void                Streams_Finish_Conformance(stream_t = Stream_Max, size_t = (size_t)-1) {}
        void                Conformance_Stream_Move(stream_t, size_t, size_t) {}
        void                Conformance_Stream_Erase(stream_t, size_t) {}
        string              CreateElementName() { return {}; }
        string              Conformance_Prefix(const char*) { return {}; }
        void                IsTruncated(int64u /*ExpectedSize*/ = (int64u)-1, bool /*MoreThan*/ = false, const char* = nullptr) {}
        void                DurationIssue(int64u /*ActualDuration*/, int64u /*ExpectedDuration*/ = (int64u)-1, bool /*MoreThan*/ = false, const char* /*Prefix*/ = nullptr) {}
        void                RanOutOfData(const char* = nullptr) { Trusted_IsNot(); }
        void                SynchLost(const char* = nullptr, int64u /*CountOfBytes*/ = 0, bool /*AreZero*/ = false, int64u = (int64u)-1) { Trusted_IsNot(); }
    #endif //MEDIAINFO_CONFORMANCE

    #if MEDIAINFO_SEEK
    private:
        bool Seek_Duration_Detected;
    #endif //MEDIAINFO_SEEK

    #if MEDIAINFO_IBIUSAGE
    public:
        bool    Config_Ibi_Create;
        int64u  Ibi_SynchronizationOffset_Current;
        int64u  Ibi_SynchronizationOffset_BeginOfFrame;
        ibi     Ibi; //If Main only
        ibi::stream* IbiStream; //If sub only
        size_t  Ibi_Read_Buffer_Seek        (size_t Method, int64u Value, int64u ID);
        void    Ibi_Read_Buffer_Unsynched   ();
        void    Ibi_Stream_Finish           ();
        void    Ibi_Stream_Finish           (int64u Numerator, int64u Denominator); //Partial
        void    Ibi_Add                     ();
    #else //MEDIAINFO_IBIUSAGE
        size_t  Ibi_Read_Buffer_Seek        (size_t, int64u, int64u)            {return (size_t)-1;}
        void    Ibi_Read_Buffer_Unsynched   ()                                  {}
        void    Ibi_Stream_Finish           ()                                  {}
        void    Ibi_Stream_Finish           (int64u, int64u)                    {}
        void    Ibi_Add                     ()                                  {}
    #endif //MEDIAINFO_IBIUSAGE
};

//Helpers
#define DETAILS_INFO(_DATA)

#endif
