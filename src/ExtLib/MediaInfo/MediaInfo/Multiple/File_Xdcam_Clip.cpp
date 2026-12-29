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
#if defined(MEDIAINFO_XDCAM_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Multiple/File_Xdcam_Clip.h"
#include "MediaInfo/MediaInfo.h"
#include "MediaInfo/MediaInfo_Internal.h"
#if defined(MEDIAINFO_REFERENCES_YES)
#include "ZenLib/File.h"
#include "ZenLib/FileName.h"
#endif //defined(MEDIAINFO_REFERENCES_YES)
#include "ThirdParty/tfsxml/tfsxml_tinyxml2.h"
using namespace tinyxml2;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Xdcam_Clip::FileHeader_Begin()
{
    XMLDocument document;
    if (!FileHeader_Begin_XML(document))
       return false;

    {
        XMLElement* Root=document.FirstChildElement("NonRealTimeMeta");
        if (Root)
        {
            Accept("Xdcam_Clip");
            Fill(Stream_General, 0, General_Format, "XDCAM Clip");

            XMLElement* Element;

            //CreationDate
            Element=Root->FirstChildElement("CreationDate");
            if (Element)
                Fill(Stream_General, 0, General_Recorded_Date, Element->Attribute("value"));

            //LastUpdate
            Element=Root->FirstChildElement("LastUpdate");
            if (Element)
                Fill(Stream_General, 0, General_Tagged_Date, Element->Attribute("value"));
            else
                Fill(Stream_General, 0, General_Tagged_Date, Root->Attribute("lastUpdate"));

            //Duration
            Ztring Duration, EditUnit;
            Element=Root->FirstChildElement("Duration");
            if (Element)
                Duration=Element->Attribute("value");
            Element=Root->FirstChildElement("LtcChangeTable");
            if (Element)
                EditUnit=Element->Attribute("tcFps");
            int64u Duration_Frames=Duration.To_int64u();
            int64u EditUnit_Denominator=EditUnit.To_int64u();
            if (Duration_Frames && EditUnit_Denominator)
                Fill(Stream_General, 0, General_Duration, ((float32)Duration_Frames)*1000/EditUnit_Denominator, 0);

            int64u File_Size_Total=File_Size;

            #if defined(MEDIAINFO_REFERENCES_YES)
                if (RelatedFiles_CanBeSearched(File_Name)
                 && FileName::FullName_Get(File_Name).size()>7
                 && !File_Name.compare(File_Name.size()-7, 4, __T("M01."))
                 && Ztring(File_Name.substr(File_Name.size()-3)).MakeLowerCase()==__T("xml"))
                {
                    Ztring MXF_File=File_Name;
                    MXF_File.resize(MXF_File.size()-7);
                    if (File::Exists(MXF_File+__T(".MXF")))
                        MXF_File+=__T(".MXF");
                    else if (File::Exists(MXF_File+__T(".mxf")))
                        MXF_File+=__T(".mxf");
                    else if (File::Exists(MXF_File+__T(".MP4")))
                        MXF_File+=__T(".MP4");
                    else if (File::Exists(MXF_File+__T(".mp4")))
                        MXF_File+=__T(".mp4");

                    //int8u ReadByHuman=Ztring(MediaInfo::Option_Static(__T("ReadByHuman_Get"))).To_int8u();
                    //MediaInfo::Option_Static(__T("ReadByHuman"), __T("0"));
                    MediaInfo_Internal MI;
                    MI.Option(__T("File_IsReferenced"), __T("1"));
                    MI.Option(__T("File_DisplayCaptions"), Config->Option(__T("File_DisplayCaptions_Get"), Ztring()));
                    MI.Option(__T("File_ProbeCaption"), Config->File_ProbeCaption_Get());
                    if (MI.Open(MXF_File))
                    {
                        //MediaInfo::Option_Static(__T("ReadByHuman"), ReadByHuman?__T("1"):__T("0"));
                        Ztring Recorded_Date_Temp=Retrieve(Stream_General, 0, General_Recorded_Date);
                        Ztring Tagged_Date_Temp=Retrieve(Stream_General, 0, General_Tagged_Date);
                        Merge(MI);
                        if (Retrieve_IsEmpty(Stream_General, 0, General_Recorded_Date))
                            Fill(Stream_General, 0, General_Recorded_Date, Recorded_Date_Temp);
                        if (Retrieve_IsEmpty(Stream_General, 0, General_Tagged_Date))
                            Fill(Stream_General, 0, General_Tagged_Date, Tagged_Date_Temp);
                        Fill(Stream_Video, StreamPos_Last, "Source", FileName::FullName_Get(MXF_File)); //From the folder of the file, the essence is next to it
                        File_Size_Total+=Ztring(MI.Get(Stream_General, 0, General_FileSize)).To_int64u();

                        //Commercial names
                        Fill(Stream_General, 0, General_Format_Commercial_IfAny, MI.Get(Stream_General, 0, General_Format_Commercial_IfAny));
                        Ztring Format_Commercial=MI.Get(Stream_General, 0, General_Format_Commercial_IfAny);
                        if (!Format_Commercial.empty())
                        {
                            Format_Commercial.FindAndReplace(__T("XDCAM "), Ztring());
                            Fill(Stream_General, 0, General_Format_Commercial, __T("XDCAM Clip ")+Format_Commercial, true);
                        }
                    }
                    //else
                    //    MediaInfo::Option_Static(__T("ReadByHuman"), ReadByHuman?__T("1"):__T("0"));
                }
            #endif //defined(MEDIAINFO_MXF_YES)

            //Device
            Element=Root->FirstChildElement("Device");
            if (Element)
            {
                const char* manufacturer=Element->Attribute("manufacturer");
                if (manufacturer)
                {
                    Fill(Stream_General, 0, General_Encoded_Hardware_CompanyName, manufacturer, Unlimited, true, true);
                    const char* modelName=Element->Attribute("modelName");
                    if (modelName)
                        Fill(Stream_General, 0, General_Encoded_Hardware_Model, modelName, Unlimited, true, true);
                    const char* serialNo=Element->Attribute("serialNo");
                    if (serialNo)
                        Fill(Stream_General, 0, "SerialNumber", string(serialNo), true, true);
                }
            }

            if (File_Size_Total!=File_Size)
                Fill(Stream_General, 0, General_FileSize, File_Size_Total, 10, true);
        }
        else
        {
            Reject("Xdcam_Clip");
            return false;
        }
    }

    Element_Offset=File_Size;

    //All should be OK...
    return true;
}

} //NameSpace

#endif //MEDIAINFO_XDCAM_YES
