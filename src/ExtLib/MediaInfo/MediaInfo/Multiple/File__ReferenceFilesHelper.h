/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef File__ReferenceFilesHelperH
#define File__ReferenceFilesHelperH
//---------------------------------------------------------------------------

#if defined(MEDIAINFO_REFERENCES_YES)

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include "MediaInfo/MediaInfo_Internal.h"
#include "MediaInfo/Multiple/File__ReferenceFilesHelper_Sequence.h"
#include <vector>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Class File__ReferenceFilesHelper
//***************************************************************************

class File__ReferenceFilesHelper
{
public :
    //Constructor / Destructor
                                    File__ReferenceFilesHelper(File__Analyze* MI, MediaInfo_Config_MediaInfo* Config);
                                    ~File__ReferenceFilesHelper();

    //In
    void                            AddSequence(sequence* NewSequence);
    void                            DetectSameReels(vector<size_t> &ReelCount);
    void                            UpdateFileName(const Ztring& OldFileName, const Ztring& NewFileName);
    void                            UpdateMetaDataFromSourceEncoding(const string& SourceEncoding, const string& Name, const string& Value);
    bool                            TestContinuousFileNames;
    bool                            ContainerHasNoId;
    bool                            NamesAreUris=false; //The names are URI references (percent-encoded), not file names
    int64u                          ID_Max;

    //Streams management
    void ParseReferences();
    size_t Open_Related(MediaInfo_Internal &MI_Related, const Ztring &Name); //A file related to the file, not one of its sequences (e.g. the asset map of a DCP/IMF packing list), as a referenced file

private :
    sequences                       Sequences;
    size_t                          Sequences_Current;

public:
    size_t                          Sequences_Size() {return Sequences.size();}
    void                            Clear();
    bool                            FilesForStorage;
    bool                            HasMainFile;
    bool                            HasMainFile_Filled;
    bool                            DolbyVision_Metadata_Checked=false;

    //Streams management
    bool ParseReference_Init();

    #if MEDIAINFO_SEEK
    size_t Seek (size_t Method, int64u Value, int64u ID);
    #endif //MEDIAINFO_SEEK

private :
    //Streams management
    void ParseReference ();
    void ParseReference_Finalize ();
    void ParseReference_Finalize_PerStream ();
    #if MEDIAINFO_CONFORMANCE
    void ParseReference_Finalize_Conformance (File__Analyze& Source);
    void ParseReference_Finalize_Conformance_Resource (File__Analyze& Source, stream_t Source_StreamKind, size_t Source_StreamPos);
    void ParseReference_Finalize_Conformance_Order ();
    #endif //MEDIAINFO_CONFORMANCE
    void Open_Buffer_Unsynch() {Read_Buffer_Unsynched();}

    //Buffer - Global
    void Read_Buffer_Unsynched();

    //temp
    File__Analyze*                  MI;
    MediaInfo_Config_MediaInfo*     Config;
    bool                            Init_Done;
    bool                            Demux_Interleave;
    size_t                          CountOfReferencesToParse;
    size_t                          CountOfReferences_ForReadSize;
    float64                         FrameRate;
    float64                         Duration;
    stream_t                        StreamKind_Last;
    size_t                          StreamPos_From;
    size_t                          StreamPos_To;
    #if MEDIAINFO_NEXTPACKET
        int64u                      DTS_Minimal;
        int64u                      DTS_Interval;
    #endif //MEDIAINFO_NEXTPACKET

    //Helpers
    size_t Stream_Prepare(stream_t StreamKind, size_t StreamPos=(size_t)-1);
    void   FileSize_Compute();
    void   CountOfReferences_ForReadSize_Run();
    MediaInfo_Internal* MI_Create();
    const ZtringList& Names_Referencing();
    ZtringList                      File_Names_Referencing;
    #if MEDIAINFO_ADVANCED || MEDIAINFO_HASH
        void   List_Compute();
    #endif //MEDIAINFO_ADVANCED || MEDIAINFO_HASH
    #if MEDIAINFO_EVENTS
    void SubFile_Start();
    int64u                          StreamID_Previous;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_DEMUX
        int64u                      Offset_Video_DTS;
    #endif //MEDIAINFO_DEMUX
};

} //NameSpace

#endif //MEDIAINFO_REFERENCES_YES

#endif
