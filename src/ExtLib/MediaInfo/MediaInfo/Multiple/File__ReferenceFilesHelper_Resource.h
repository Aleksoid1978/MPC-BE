/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef File__ReferenceFilesHelper_ResourceH
#define File__ReferenceFilesHelper_ResourceH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/File__Analyze.h"
#include "MediaInfo/MediaInfo_Internal.h"
#include <vector>
#if MEDIAINFO_EVENTS
    #include <set>
#endif //MEDIAINFO_EVENTS
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

class resource
{
public:
    //Constructor/Desctructor
                                    resource();
                                    ~resource();

    //In
    void                            UpdateFileName(const Ztring& OldFileName, const Ztring& NewFileName);
    ZtringList                      FileNames; //Source file name (relative path)
    #if MEDIAINFO_ADVANCED
    void                            UpdateMetaDataFromSourceEncoding(const string& SourceEncoding, const string& Name, const string& Value);
    std::vector<string>             SourceEncodings; //Source unique IDs, associated to a file name
    std::map<string, string>        MetadataFromPlaylist;
    #endif //MEDIAINFO_ADVANCED
    float64                         EditRate;
    std::map<std::string, Ztring>   Config; //Options of this resource, applied after the ones of the sequence
    int64u                          IgnoreEditsBefore;
    int64u                          IgnoreEditsAfter;

    //Config
    #if MEDIAINFO_NEXTPACKET
        int64u                      Demux_Offset_Frame;
        int64u                      Demux_Offset_DTS;
    #endif //MEDIAINFO_NEXTPACKET

    MediaInfo_Internal*             MI;



    int64u  IgnoreEditsAfterDuration; //temporary value, some formats have duration instead of frame position
    #if MEDIAINFO_DEMUX
        int64u Demux_Offset_FileSize;
    #endif //MEDIAINFO_DEMUX
};

typedef std::vector<resource*> resources;

} //NameSpace

#endif
