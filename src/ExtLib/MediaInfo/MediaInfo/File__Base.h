/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Give common methods for all file types
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo__BaseH
#define MediaInfo__BaseH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/MediaInfo_Config.h"
#include "MediaInfo/Variant.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

class MediaInfo_Config_MediaInfo;

//***************************************************************************
// Class File__Base
//***************************************************************************

class File__Base
{
public :
    //Constructor/Destructor
    File__Base();
    virtual ~File__Base();
    #if MEDIAINFO_TRACE
        void Init(MediaInfo_Config_MediaInfo * Config, string* Details, std::vector<std::vector<Variant> > * Stream_=NULL, std::vector<std::vector<Variant> > * Stream_More=NULL);
    #else //MEDIAINFO_TRACE
        void Init(MediaInfo_Config_MediaInfo * Config, std::vector<std::vector<Variant> > * Stream_=NULL, std::vector<std::vector<Variant> > * Stream_More=NULL);
    #endif //MEDIAINFO_TRACE

    //Save
    int     Save ();

    //Get information
    Ztring Get (stream_t StreamKind, size_t StreamNumber, size_t Parameter, info_t KindOfInfo=Info_Text);
    virtual Ztring Get (stream_t StreamKind, size_t StreamNumber, const Ztring &Parameter, info_t KindOfInfo=Info_Text, info_t KindOfSearch=Info_Name);

    //Set information
    int           Set (stream_t StreamKind, size_t StreamNumber, size_t Parameter, const Ztring &ToSet, const Ztring &OldValue=__T(""));
    int           Set (stream_t StreamKind, size_t StreamNumber, const Ztring &Parameter, const Ztring &ToSet, const Ztring &OldValue=__T(""));

    //Output buffer
    virtual size_t Output_Buffer_Get (const String &) {return 0;};
    virtual size_t Output_Buffer_Get (size_t) {return 0;};

    //Options
    size_t Count_Get (stream_t StreamKind, size_t Pos=Error) const;
    void   Language_Set (); //Update language for an existing File__Base

protected :
    //Read
    virtual void Read_Buffer_Init     () {} //To overload
    virtual void Read_Buffer_Unsynched() {} //To overload
    virtual void Read_Buffer_Continue () {} //To overload
    virtual void Read_Buffer_Finalize () {} //To overload

    //Write
    virtual int Write       (stream_t /*StreamKind*/, size_t /*StreamNumber*/, const Ztring &/*Parameter*/, const Ztring &/*ToSet*/, const Ztring &/*OldValue*/) {return -1;} //Write the value in memory
    virtual int WriteToDisk () {return -1;} //Write modified tags on disk

    //Arrays
public : //TODO:put it as private
    std::vector<std::vector<Variant> > * Stream; //pointer to others listed streams, for each stream a table of the values by parameter
    std::vector<std::vector<Variant> > * Stream_More; //pointer to others listed streams, for each stream a list of lines (extra parameters), for each line a list of values by kind of information
    bool Stream_MustBeDeleted;
    static ZtringList Stream_Texts(const Variant& Stream_Item); //Texts of the values of a stream by parameter, or of a line by kind of information
    static ZtringListList Stream_More_Texts(const Variant& Lines); //Texts of the extra parameters of a stream, by line then by kind of information
    static size_t Stream_More_Line_Find(const Variant& Lines, const Ztring& ToFind, size_t KindOfSearch); //First line with this text for this kind of information, Error if there is none
protected :
    stream_t StreamKind_Last;
    size_t   StreamPos_Last;

    struct stream_payload
    {
        bool   Searching_Payload;

        stream_payload() :Searching_Payload(false)
        {
        }
    };

    struct stream_time : public stream_payload
    {
        bool   Searching_TimeStamp_Start;
        bool   Searching_TimeStamp_End;

        stream_time() :Searching_TimeStamp_Start(false), Searching_TimeStamp_End(false)
        {
        }
        void Init_Stream(bool v)
        {
            Searching_TimeStamp_Start = v;
            Searching_TimeStamp_End = v;
            Searching_Payload = v;
        }
    };

    //Config
    MediaInfo_Config_MediaInfo* Config;

    //Details
    #if MEDIAINFO_TRACE
        string* Details;
    #endif //MEDIAINFO_TRACE

public :
    #if MEDIAINFO_TRACE
        void   Details_Add(const char* Parameter);
    #endif //MEDIAINFO_TRACE
    virtual void Option_Manage() {};

    //File
    Ztring File_Name;
    int64u File_Size;
    int64u File_Offset;
    int64u File_Offset_FirstSynched;
    int64u File_GoTo; //How many byte to skip?
    bool   IsSub;
    bool   IsFormatCandidate=false; //Tested with other parsers by File__MultipleParsing on data given by another parser (cover, attachment...), the format is not given by the container
    bool   MustAdaptSubOffsets=false;

    //Divers
    void Clear();

private :
    //Constructor
    File__Base (const File__Base&);                         // Prevent copy-construction
    File__Base& operator=(const File__Base&);               // Prevent assignment

public :  //A virer
    friend class File__Analyze;
    friend class File__MultipleParsing;
    friend class File__ReferenceFilesHelper;
    friend class resource;
};

} //NameSpace

#endif
