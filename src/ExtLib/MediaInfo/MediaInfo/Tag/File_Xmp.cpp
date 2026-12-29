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
#if defined(MEDIAINFO_XMP_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Tag/File_Xmp.h"
#include "ThirdParty/tfsxml/tfsxml.h"
#include "ThirdParty/base64/base64.h"
#include <cmath>
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

#define NS(X) #X ":"

#define XML_XMP_START \
    Result = tfsxml_enter(&p); if (Result > 0) { \
        Reject("XMP"); \
        return false; \
    } \
    Result = tfsxml_next(&p, &n); if (Result != 0) { \
        Reject("XMP"); \
        return false; \
    } \
    if (!tfsxml_strncmp_charp(n, "?xpacket begin=", 15)) { \
        Result = tfsxml_enter(&p); if (Result > 0) { \
            Reject("XMP"); \
            return false; \
        } \
        Result = tfsxml_next(&p, &n); if (Result != 0) { \
            Reject("XMP"); \
            return false; \
        } \
    } \
    if (!tfsxml_strcmp_charp(n, "x:xmpmeta")) { \
        Result = tfsxml_enter(&p); if (Result != 0) { \
            Reject("XMP"); \
            return false; \
        } \
        Result = tfsxml_next(&p, &n); if (Result != 0) { \
            Reject("XMP"); \
            return false; \
        } \
        if (!tfsxml_strcmp_charp(n, "rdf:RDF")) { \
            Accept("XMP"); \

#define XML_XMP_END \
        } \
        else { \
            Reject("XMP"); \
            return false; \
        } \
    } \
    else { \
            Reject("XMP"); \
            return false; \
        } \

#define XML_ELEMENT_START \
    Result = tfsxml_enter(&p); \
    if (Result == 0) { \
        for (;;) { \
            Result = tfsxml_next(&p, &n); \
            if (Result != 0) { \
                break; \
            } \
            if (false) { \

#define XML_ELEMENT(NAME) \
        } \
        else if (!tfsxml_strcmp_charp(n, NAME)) { \

#define XML_ELEMENT_END \
            } \
        } \
    } \

#define XML_VALUE \
        Result = tfsxml_value(&p, &v); \
        if (Result > 0) { \
            return Result; \
        } \
        if (Result < 0) { \
            v.len = 0; /* Element without content, the previous value is not kept */ \
        } \

#define XML_ELEMENT_NAMESPACE(NAMESPACE) \
        } \
        else if (!tfsxml_strncmp_charp(n, NS(NAMESPACE), sizeof(#NAMESPACE))) { \
            XML_VALUE \
            NAMESPACE(tfsxml_decode(n), tfsxml_decode(v)); \

#define XML_ELEMENT_LIST(TYPE) \
        XML_ELEMENT(TYPE) \
            int count{}; \
            (void)count; \
            XML_ELEMENT_START \
            XML_ELEMENT("rdf:li") \

#define XML_ELEMENT_LIST_END \
                ++count; \
            XML_ELEMENT_END \

#define XML_ELEMENT_LIST_NAMESPACE(NAMESPACE, NAME, LISTTYPE) \
        XML_ELEMENT(NAME) \
            XML_ELEMENT_START \
            XML_ELEMENT_LIST(LISTTYPE) \
                XML_VALUE \
                NAMESPACE(NAME, tfsxml_decode(v)); \
            XML_ELEMENT_LIST_END \
            XML_ELEMENT_END \

#define XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(NAMESPACE, NAME, LISTTYPE) \
        XML_ELEMENT(NAME) \
            Result = tfsxml_enter(&p); \
            if (Result == 0) { \
                if (!tfsxml_text(&p, &v)) { \
                    auto Text = tfsxml_decode(v); \
                    auto Text_Begin = Text.find_first_not_of(" \t\r\n"); \
                    if (Text_Begin != string::npos) \
                        NAMESPACE(NAME, Text.substr(Text_Begin, Text.find_last_not_of(" \t\r\n") + 1 - Text_Begin)); \
                } \
                for (;;) { \
                    Result = tfsxml_next(&p, &n); \
                    if (Result != 0) { \
                        break; \
                    } \
                    if (false) { \
            XML_ELEMENT_LIST(LISTTYPE) \
                XML_VALUE \
                NAMESPACE(NAME, tfsxml_decode(v), count); \
            XML_ELEMENT_LIST_END \
            XML_ELEMENT_END \

#define XML_ATTRIBUTE_START \
    for (;;) { \
        Result = tfsxml_attr(&p, &n, &v); \
        if (Result < 0) { \
            break; \
        } \
        if (Result > 0) { \
            return Result; \
        } \
        if (false) { \

#define XML_ATTRIBUTE(NAME) \
        } \
        else if (!tfsxml_strcmp_charp(n, NAME)) { \


#define XML_ATTRIBUTE_NAMESPACE(NAMESPACE) \
        } \
        else if (!tfsxml_strncmp_charp(n, NS(NAMESPACE), sizeof(#NAMESPACE))) { \
            NAMESPACE(tfsxml_decode(n), tfsxml_decode(v)); \
         
#define XML_ATTRIBUTE_END \
        } \
    } \

//***************************************************************************
// Buffer - File header
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Xmp::FileHeader_Begin()
{
    if (Wait || (!IsSub && Buffer_Size < File_Size)) {
        if (FileHeader_Begin_XML_Start() != (size_t)-1) //Rejected as soon as it is not XML
            Element_WaitForMoreData();
        return false;
    }

    auto ParseBase64Image = [this](const char* input_data, const char* muxing_mode, const char* description) -> void {
            if (input_data) {
                std::string Data_Raw(Base64::decode(input_data));
                auto Buffer_Save = Buffer;
                auto Buffer_Offset_Save = Buffer_Offset;
                auto Buffer_Size_Save = Buffer_Size;
                auto Element_Offset_Save = Element_Offset;
                auto Element_Size_Save = Element_Size;
                Buffer = reinterpret_cast<const int8u*>(Data_Raw.c_str());
                Buffer_Offset = 0;
                Buffer_Size = Data_Raw.size();
                Element_Offset = 0;
                Element_Size = Buffer_Size;

                //Filling
                Attachment(muxing_mode, Ztring(), description);

                Buffer = Buffer_Save;
                Buffer_Offset = Buffer_Offset_Save;
                Buffer_Size = Buffer_Size_Save;
                Element_Offset = Element_Offset_Save;
                Element_Size = Element_Size_Save;
            }
        };

    tfsxml_string p{}, n{}, v{};
    auto Result = tfsxml_init(&p, Buffer, static_cast<unsigned>(Buffer_Size), 0);
    XML_XMP_START
        XML_ELEMENT_START
        XML_ELEMENT("rdf:Description")
            XML_ATTRIBUTE_START
            XML_ATTRIBUTE("GCamera:RelitInputImageData")
                ParseBase64Image(tfsxml_decode(v).c_str(), "Extended XMP / GCamera", "Relit Input Image");
            XML_ATTRIBUTE("GDepth:Data")
                ParseBase64Image(tfsxml_decode(v).c_str(), "Extended XMP / GDepth Data", "Depth");
            XML_ATTRIBUTE("GDepth:Confidence")
                ParseBase64Image(tfsxml_decode(v).c_str(), "Extended XMP / GDepth Confidence", "Confidence");
            XML_ATTRIBUTE("GImage:Data")
                ParseBase64Image(tfsxml_decode(v).c_str(), "Extended XMP / GImage Data", "Image");
            XML_ATTRIBUTE("xmlns:pdfaid")
                pdfaid = tfsxml_decode(v);
            XML_ATTRIBUTE("pdfaid:part")
                pdfaid_part = tfsxml_decode(v);
            XML_ATTRIBUTE("pdfaid:conformance")
                pdfaid_conformance = tfsxml_decode(v);
            XML_ATTRIBUTE_NAMESPACE(exif)
            XML_ATTRIBUTE_NAMESPACE(GIMP)
            XML_ATTRIBUTE_NAMESPACE(hdrgm)
            XML_ATTRIBUTE_NAMESPACE(HDRGainMap)
            XML_ATTRIBUTE_NAMESPACE(HDRToneMap)
            XML_ATTRIBUTE_NAMESPACE(pdf)
            XML_ATTRIBUTE_NAMESPACE(photoshop)
            XML_ATTRIBUTE_NAMESPACE(tiff)
            XML_ATTRIBUTE_NAMESPACE(xmp)
            XML_ATTRIBUTE_NAMESPACE(Iptc4xmpCore)
            XML_ATTRIBUTE_NAMESPACE(Iptc4xmpExt)
            XML_ATTRIBUTE_END
            XML_ELEMENT_START
            XML_ELEMENT_LIST_NAMESPACE(dc, "dc:title", "rdf:Alt")
            XML_ELEMENT_LIST_NAMESPACE(dc, "dc:description", "rdf:Alt")
            XML_ELEMENT_LIST_NAMESPACE(dc, "dc:subject", "rdf:Bag")
            XML_ELEMENT_LIST_NAMESPACE(dc, "dc:creator", "rdf:Seq")
            XML_ELEMENT_LIST_NAMESPACE(dc, "dc:rights", "rdf:Alt")
            XML_ELEMENT_LIST_NAMESPACE(photoshop, "photoshop:SupplementalCategories", "rdf:Bag")
            XML_ELEMENT_LIST_NAMESPACE(Iptc4xmpCore, "Iptc4xmpCore:SubjectCode", "rdf:Bag")
            XML_ELEMENT_LIST_NAMESPACE(Iptc4xmpCore, "Iptc4xmpCore:Scene", "rdf:Bag")
            XML_ELEMENT("GDepth:Data")
                XML_VALUE
                ParseBase64Image(tfsxml_decode(v).c_str(), "Extended XMP / GDepth Data", "Depth");
            XML_ELEMENT("GDepth:Confidence")
                XML_VALUE
                ParseBase64Image(tfsxml_decode(v).c_str(), "Extended XMP / GDepth Confidence", "Confidence");
            XML_ELEMENT("GImage:Data")
                XML_VALUE
                ParseBase64Image(tfsxml_decode(v).c_str(), "Extended XMP / GImage Data", "Image");
            XML_ELEMENT("Container:Directory")
                if (GContainerItems) {
                    XML_ELEMENT_START
                    XML_ELEMENT_LIST("rdf:Seq")
                        XML_ELEMENT_START
                        XML_ELEMENT("Container:Item")
                            gc_item GCItem{};
                            XML_ATTRIBUTE_START
                            XML_ATTRIBUTE("Item:Mime")
                                GCItem.Mime = tfsxml_decode(v);
                            XML_ATTRIBUTE("Item:Semantic")
                                GCItem.Semantic = tfsxml_decode(v);
                            XML_ATTRIBUTE("Item:Length")
                                GCItem.Length = Ztring(tfsxml_decode(v).c_str()).To_int32u();
                            XML_ATTRIBUTE("Item:Label")
                                GCItem.Label = tfsxml_decode(v);
                            XML_ATTRIBUTE("Item:Padding")
                                GCItem.Padding = Ztring(tfsxml_decode(v).c_str()).To_int32u();
                            XML_ATTRIBUTE("Item:URI")
                                GCItem.URI = tfsxml_decode(v);
                            XML_ATTRIBUTE_END
                            GContainerItems->push_back(GCItem);
                        XML_ELEMENT_END
                    XML_ELEMENT_LIST_END
                    XML_ELEMENT_END
                }
            XML_ELEMENT("Container_1_:Directory")
                if (GContainerItems) {
                    XML_ELEMENT_START
                    XML_ELEMENT_LIST("rdf:Seq")
                        XML_ELEMENT_START
                        XML_ELEMENT("Container_1_:Item")
                            gc_item GCItem{};
                            XML_ATTRIBUTE_START
                            XML_ATTRIBUTE("Item_1_:Mime")
                                GCItem.Mime = tfsxml_decode(v);
                            XML_ATTRIBUTE("Item_1_:Semantic")
                                GCItem.Semantic = tfsxml_decode(v);
                            XML_ATTRIBUTE("Item_1_:Length")
                                GCItem.Length = Ztring(tfsxml_decode(v).c_str()).To_int32u();
                            XML_ATTRIBUTE("Item_1_:Label")
                                GCItem.Label = tfsxml_decode(v);
                            XML_ATTRIBUTE("Item_1_:Padding")
                                GCItem.Padding = Ztring(tfsxml_decode(v).c_str()).To_int32u();
                            XML_ATTRIBUTE("Item_1_:URI")
                                GCItem.URI = tfsxml_decode(v);
                            XML_ATTRIBUTE_END
                            GContainerItems->push_back(GCItem);
                        XML_ELEMENT_END
                    XML_ELEMENT_LIST_END
                    XML_ELEMENT_END
                }
            XML_ELEMENT("Device:Container")
                if (GContainerItems) {
                    XML_ELEMENT_START
                    XML_ELEMENT("Container_1_:Directory")
                        XML_ELEMENT_START
                        XML_ELEMENT_LIST("rdf:Seq")
                            XML_ELEMENT_START
                            XML_ELEMENT("rdf:value")
                                gc_item GCItem{};
                                XML_ELEMENT_START
                                XML_ELEMENT("Item_1_:Mime")
                                    XML_VALUE
                                    GCItem.Mime = tfsxml_decode(v);
                                XML_ELEMENT("Item_1_:Length")
                                    XML_VALUE
                                    GCItem.Length = Ztring(tfsxml_decode(v).c_str()).To_int32u();
                                XML_ELEMENT("Item_1_:DataURI")
                                    XML_VALUE
                                    auto DataURI = tfsxml_decode(v);
                                    if (DataURI == "primary_image")
                                        GCItem.Semantic = "Primary";
                                    if (DataURI == "android/original_image")
                                        GCItem.Semantic = "Original";
                                    if (DataURI == "android/depthmap")
                                        GCItem.Semantic = "Depth";
                                    if (DataURI == "android/confidencemap")
                                        GCItem.Semantic = "Confidence";
                                XML_ELEMENT_END
                                GContainerItems->push_back(GCItem);
                            XML_ELEMENT_END
                        XML_ELEMENT_LIST_END
                        XML_ELEMENT_END
                    XML_ELEMENT("Container:Directory")
                        XML_ELEMENT_START
                        XML_ELEMENT_LIST("rdf:Seq")
                            XML_ELEMENT_START
                            XML_ELEMENT("Container:Item")
                                gc_item GCItem{};
                                XML_ATTRIBUTE_START
                                XML_ATTRIBUTE("Item:Mime")
                                    GCItem.Mime = tfsxml_decode(v);
                                XML_ATTRIBUTE("Item:Length")
                                    GCItem.Length = Ztring(tfsxml_decode(v).c_str()).To_int32u();
                                XML_ATTRIBUTE("Item:DataURI")
                                    auto DataURI = tfsxml_decode(v);
                                    if (DataURI == "primary_image")
                                        GCItem.Semantic = "Primary";
                                    if (DataURI == "android/original_image")
                                        GCItem.Semantic = "Original";
                                    if (DataURI == "android/depthmap")
                                        GCItem.Semantic = "Depth";
                                    if (DataURI == "android/confidencemap")
                                        GCItem.Semantic = "Confidence";
                                XML_ATTRIBUTE_END
                                GContainerItems->push_back(GCItem);
                            XML_ELEMENT_END
                        XML_ELEMENT_LIST_END
                        XML_ELEMENT_END
                    XML_ELEMENT_END
                }
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(hdrgm, "hdrgm:GainMapMin", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(hdrgm, "hdrgm:GainMapMax", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(hdrgm, "hdrgm:Gamma", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(hdrgm, "hdrgm:OffsetSDR", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(hdrgm, "hdrgm:OffsetHDR", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(HDRToneMap, "HDRToneMap:GainMapMin", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(HDRToneMap, "HDRToneMap:GainMapMax", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(HDRToneMap, "HDRToneMap:Gamma", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(HDRToneMap, "HDRToneMap:OffsetSDR", "rdf:Seq")
            XML_ELEMENT_LIST_OR_VALUE_NAMESPACE_COUNT(HDRToneMap, "HDRToneMap:OffsetHDR", "rdf:Seq")
            XML_ELEMENT_NAMESPACE(hdrgm)
            XML_ELEMENT_NAMESPACE(HDRGainMap)
            XML_ELEMENT_NAMESPACE(HDRToneMap)
            XML_ELEMENT("xmpMM:History")
                XML_ELEMENT_START
                XML_ELEMENT_LIST("rdf:Seq")
                    XML_ATTRIBUTE_START
                    XML_ATTRIBUTE("stEvt:softwareAgent")
                        if (v.len)
                            History_SoftwareAgent = tfsxml_decode(v);
                    XML_ATTRIBUTE_END
                    XML_ELEMENT_START
                    XML_ELEMENT("stEvt:softwareAgent")
                        XML_VALUE
                        if (v.len)
                            History_SoftwareAgent = tfsxml_decode(v);
                    XML_ELEMENT_END
                XML_ELEMENT_LIST_END
                XML_ELEMENT_END
            XML_ELEMENT("pdfaid:part")
                XML_VALUE
                pdfaid_part = tfsxml_decode(v);
            XML_ELEMENT("pdfaid:conformance")
                XML_VALUE
                pdfaid_conformance = tfsxml_decode(v);
            XML_ELEMENT_NAMESPACE(exif)
            XML_ELEMENT_NAMESPACE(GIMP)
            XML_ELEMENT_NAMESPACE(pdf)
            XML_ELEMENT_NAMESPACE(photoshop)
            XML_ELEMENT_NAMESPACE(tiff)
            XML_ELEMENT_NAMESPACE(xmp)
            XML_ELEMENT_NAMESPACE(Iptc4xmpCore)
            XML_ELEMENT_NAMESPACE(Iptc4xmpExt)
            XML_ELEMENT_END
        XML_ELEMENT_END
    XML_XMP_END

    GainMap_Fill();

    auto application = Retrieve(Stream_General, 0, General_Encoded_Application).To_UTF8();
    if (application == "GIMP" && !gimp_version.empty()) {
        application += " " + gimp_version;
        Fill(Stream_General, 0, General_Encoded_Application, application, true, true);
    }

    //Date of the original: photoshop:DateCreated, the date of the content (e.g. of the photo when the file is a scan of it), whatever the order of the elements
    //exif:DateTimeOriginal, a copy of the date of Exif, is used for its time when it is the same day as photoshop:DateCreated without time, or without photoshop:DateCreated
    if (!DateCreated.empty() || !DateTimeOriginal.empty()) {
        const auto UseDateTimeOriginal = DateCreated.empty() || (DateCreated.size() == 10 && !DateTimeOriginal.compare(0, 10, DateCreated));
        Fill(Stream_General, 0, General_Recorded_Date, UseDateTimeOriginal ? DateTimeOriginal : DateCreated, true, true);
    }

    //Keywords: dc:subject is a list of keywords, the same keywords as pdf:Keywords when it is there, whatever the order of the elements
    if (!Subject.empty() && Retrieve_IsEmpty(Stream_General, 0, General_Keywords))
        Fill(Stream_General, 0, General_Keywords, Subject);

    //Leaf: the model is followed by the serial number and the camera, e.g. "Leaf Aptus 75(LI400146   )/Large Format"
    {
        Ztring Model = Retrieve(Stream_General, 0, General_Encoded_Hardware_Model);
        const auto Serial = Model.find(__T('('));
        if (!Model.rfind(__T("Leaf "), 0) && Serial != string::npos) {
            Model.resize(Serial);
            Model.Trim(__T(' '));
            Fill(Stream_General, 0, General_Encoded_Hardware_Model, Model, true);
        }
    }

    //The creator tool is the first known tool, the last tool which wrote the file is in the history: merged with the creator tool and with the application of the container and of the other tag formats, see Streams_Finish_Tags()
    if (!History_SoftwareAgent.empty()) {
        //Name of the company twice, e.g. "Adobe Adobe Media Encoder CC (Macintosh)"
        const auto FirstWord_Size = History_SoftwareAgent.find(' ') + 1;
        if (FirstWord_Size && !History_SoftwareAgent.compare(FirstWord_Size, FirstWord_Size, History_SoftwareAgent, 0, FirstWord_Size)) {
            History_SoftwareAgent.erase(0, FirstWord_Size);
        }
        tags_item Item;
        Item.Format = Tags_Xmp;
        Item.Name = "Encoded_Application_Last";
        Item.Value.From_UTF8(History_SoftwareAgent);
        Tags_ToMerge.push_back(Item);
    }

    if (!pdfaid.empty()) {
        string Profile;
        if (pdfaid != "http://www.aiim.org/pdfa/ns/id/")
            Profile = pdfaid;
        else {
            Profile += "A";
            if (!pdfaid_part.empty()) {
                Profile += '-';
                Profile += pdfaid_part;
                if (!pdfaid_conformance.empty()) {
                    string Conformance{ pdfaid_conformance };
                    if (Conformance.size() == 1 && Conformance[0] >= 'A' && Conformance[0] <= 'Z')
                        Conformance[0] += 0x20; // From "A" to "a"
                    Profile += Conformance;
                }
            }
        }
        Fill(Stream_General, 0, General_Format_Profile, Profile);
    }

    return true;
}

//---------------------------------------------------------------------------
void File_Xmp::dc(const string& name, const string& value)
{
    size_t parameter{};
    if (name == "dc:title")
        parameter = General_Title;
    if (name == "dc:description")
        parameter = General_Description;
    if (name == "dc:subject") {
        if (!Subject.empty())
            Subject += " / ";
        Subject += value; //See after the parsing
    }
    if (name == "dc:creator")
        parameter = General_Performer;
    if (name == "dc:rights")
        parameter = General_Copyright;
    if (parameter)
        Fill(Stream_General, 0, parameter, value);
}

//---------------------------------------------------------------------------
void File_Xmp::exif(const string& name, const string& value)
{
    if (name == "exif:DateTimeOriginal" && DateTimeOriginal.empty())
        DateTimeOriginal = value; //See after the parsing
    if (name == "exif:DateTimeDigitized")
        Fill(Stream_General, 0, General_Mastered_Date, value);
}

//---------------------------------------------------------------------------
void File_Xmp::tiff(const string& name, const string& value)
{
    //Copy of the TIFF tags, e.g. the camera when the TIFF tags have it not (Leaf camera backs)
    if (name == "tiff:Make")
        Fill(Stream_General, 0, General_Encoded_Hardware_CompanyName, value);
    if (name == "tiff:Model")
        Fill(Stream_General, 0, General_Encoded_Hardware_Model, value);
}

//---------------------------------------------------------------------------
void File_Xmp::GIMP(const string& name, const string& value)
{
    if (name == "GIMP:Platform")
        Fill(Stream_General, 0, General_Encoded_OperatingSystem_Name, value);
    if (name == "GIMP:Version")
        gimp_version = value;
}

//---------------------------------------------------------------------------
void File_Xmp::hdrgm(const string& name, const string& value, const int count)
{
    if (GainMap_StreamKind == Stream_Max || count >= 3)
        return;

    auto& GainMap = GainMap_Adobe;
    if (name == "hdrgm:Version") {
        GainMap.Version = value;
        return;
    }
    if (name == "hdrgm:BaseRenditionIsHDR") {
        GainMap.BaseRenditionIsHDR = value == "True" || value == "true" || value == "1";
        return;
    }
    if (name == "hdrgm:BaseRendition") { // Variant used by the first version of the specification
        GainMap.BaseRenditionIsHDR = value == "HDR";
        return;
    }
    if (!count && value.find(',') != string::npos) { // Variant used by the first version of the specification, one value per channel separated by commas
        size_t Begin = 0;
        for (int ch = 0; ch < 3; ++ch) {
            const auto End = value.find(',', Begin);
            hdrgm(name, value.substr(Begin, End == string::npos ? string::npos : End - Begin), ch);
            if (End == string::npos)
                break;
            Begin = End + 1;
        }
        return;
    }
    auto Value = Ztring().From_UTF8(value).To_float32();
    if (name == "hdrgm:HDRCapacityMin") {
        GainMap.HDRCapacityMin = Value;
        GainMap.HasHDRCapacity = true;
    }
    else if (name == "hdrgm:HDRCapacityMax") {
        GainMap.HDRCapacityMax = Value;
        GainMap.HasHDRCapacity = true;
    }
    else if (name == "hdrgm:BaseHeadroom") { // Variant used by Apple
        GainMap.BaseHeadroom = Value;
        GainMap.HasBaseAlternateHeadroom = true;
    }
    else if (name == "hdrgm:AlternateHeadroom") { // Variant used by Apple
        GainMap.AlternateHeadroom = Value;
        GainMap.HasBaseAlternateHeadroom = true;
    }
    else {
        float32* Values;
        if (name == "hdrgm:GainMapMin")
            Values = GainMap.GainMapMin;
        else if (name == "hdrgm:GainMapMax")
            Values = GainMap.GainMapMax;
        else if (name == "hdrgm:Gamma")
            Values = GainMap.Gamma;
        else if (name == "hdrgm:OffsetSDR")
            Values = GainMap.OffsetSDR;
        else if (name == "hdrgm:OffsetHDR")
            Values = GainMap.OffsetHDR;
        else
            return;
        if (count) {
            GainMap.ChannelCount = 3;
            Values[count] = Value;
        }
        else {
            for (int ch = 0; ch < 3; ++ch)
                Values[ch] = Value; // Single value applies to all channels, overwritten by next ones if multichannel
        }
    }
    GainMap.HasValues = true;
}

//---------------------------------------------------------------------------
void File_Xmp::HDRGainMap(const string& name, const string& value)
{
    if (GainMap_StreamKind == Stream_Max)
        return;

    if (name == "HDRGainMap:HDRGainMapVersion")
        GainMap_Apple_Version = value;
    if (name == "HDRGainMap:HDRGainMapHeadroom")
        GainMap_Apple_Headroom = value;
}

//---------------------------------------------------------------------------
void File_Xmp::HDRToneMap(const string& name, const string& value, const int count)
{
    // Prefix used by Apple for the http://ns.adobe.com/hdr-gain-map/1.0/ namespace
    hdrgm("hdrgm" + name.substr(sizeof("HDRToneMap") - 1), value, count);
}

//---------------------------------------------------------------------------
static Ztring GainMap_Value(float32 Value)
{
    Ztring ToReturn = Ztring::ToZtring(Value, 6);
    if (ToReturn.find(__T('.')) != Ztring::npos) {
        ToReturn.TrimRight(__T('0'));
        ToReturn.TrimRight(__T('.'));
    }
    if (ToReturn == __T("-0"))
        ToReturn = __T("0");
    return ToReturn;
}

//---------------------------------------------------------------------------
static Ztring GainMap_Values(const float32* Values, int ChannelCount)
{
    Ztring ToReturn;
    for (int ch = 0; ch < ChannelCount; ++ch) {
        if (ch)
            ToReturn += __T(" / ");
        ToReturn += GainMap_Value(Values[ch]);
    }
    return ToReturn;
}

//---------------------------------------------------------------------------
void File_Xmp::GainMap_Fill()
{
    if (GainMap_StreamKind == Stream_Max)
        return;

    // Adobe XMP, with the same meaning as ISO 21496-1 metadata, base and alternate depending on which rendition is the base one
    const auto& GainMap = GainMap_Adobe;
    if (!GainMap.Version.empty() || GainMap.HasValues) {
        Stream_Prepare(GainMap_StreamKind);
        Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_Format", "Adobe XMP");
        if (GainMap.HasValues) {
            auto BaseIsHDR = GainMap.BaseRenditionIsHDR;
            float32 BaseHeadroom, AlternateHeadroom;
            if (GainMap.HasHDRCapacity || !GainMap.HasBaseAlternateHeadroom) {
                BaseHeadroom = BaseIsHDR ? GainMap.HDRCapacityMax : GainMap.HDRCapacityMin;
                AlternateHeadroom = BaseIsHDR ? GainMap.HDRCapacityMin : GainMap.HDRCapacityMax;
            }
            else {
                BaseHeadroom = GainMap.BaseHeadroom;
                AlternateHeadroom = GainMap.AlternateHeadroom;
            }
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_BaseHeadroom", GainMap_Value(BaseHeadroom));
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_AlternateHeadroom", GainMap_Value(AlternateHeadroom));
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_Min", GainMap_Values(GainMap.GainMapMin, GainMap.ChannelCount));
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_Max", GainMap_Values(GainMap.GainMapMax, GainMap.ChannelCount));
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_Gamma", GainMap_Values(GainMap.Gamma, GainMap.ChannelCount));
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_BaseOffset", GainMap_Values(BaseIsHDR ? GainMap.OffsetHDR : GainMap.OffsetSDR, GainMap.ChannelCount));
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_AlternateOffset", GainMap_Values(BaseIsHDR ? GainMap.OffsetSDR : GainMap.OffsetHDR, GainMap.ChannelCount));
        }
    }

    // Apple XMP, only the headroom is stored (linear in XMP, else from Exif maker notes in stops)
    if (!GainMap_Apple_Version.empty()) {
        Stream_Prepare(GainMap_StreamKind);
        Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_Format", "Apple XMP");
        auto Headroom = Ztring().From_UTF8(GainMap_Apple_Headroom).To_float64();
        if (Headroom > 0)
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_AlternateHeadroom", GainMap_Value((float32)log2(Headroom)));
        else if (GainMap_Apple_Exif_Present && GainMap_Apple_Exif_Headroom > 0)
            Fill(GainMap_StreamKind, StreamPos_Last, "GainMap_AlternateHeadroom", GainMap_Value((float32)GainMap_Apple_Exif_Headroom));
    }
}

//---------------------------------------------------------------------------
void File_Xmp::pdf(const string& name, const string& value)
{
    if (name == "pdf:Description" && Retrieve_IsEmpty(Stream_General, 0, General_Description))
        Fill(Stream_General, 0, General_Description, value);
    if (name == "pdf:Keywords" && Retrieve_IsEmpty(Stream_General, 0, General_Keywords) && value.find_first_not_of(" ,;") != string::npos) //Not only separators, e.g. ", " written by some tools for no keyword
        Fill(Stream_General, 0, General_Keywords, value);
    if (name == "pdf:Producer" && Retrieve_IsEmpty(Stream_General, 0, General_Encoded_Library))
        Fill(Stream_General, 0, General_Encoded_Library, value);
}

//---------------------------------------------------------------------------
void File_Xmp::photoshop(const string& name, const string& value)
{
    if (name == "photoshop:Credit")
        Fill(Stream_General, 0, "Credit", value); //Provider of the content, not the copyright notice
    if (name == "photoshop:Country")
        Fill(Stream_General, 0, General_Country, value);
    if (name == "photoshop:City")
        Fill(Stream_General, 0, "City", value);
    if (name == "photoshop:State")
        Fill(Stream_General, 0, "State", value);
    if (name == "photoshop:Headline")
        Fill(Stream_General, 0, "Headline", value);
    if (name == "photoshop:Category")
        Fill(Stream_General, 0, "Category", value);
    if (name == "photoshop:SupplementalCategories")
        Fill(Stream_General, 0, "SupplementalCategories", value);
    if (name == "photoshop:Urgency" && value != "0") //Not an urgency (1 is the most urgent, 8 the least), written by some cameras when there is none
        Fill(Stream_General, 0, "Urgency", value);
    if (name == "photoshop:Instructions")
        Fill(Stream_General, 0, "Instructions", value);
    if (name == "photoshop:AuthorsPosition")
        Fill(Stream_General, 0, "CreatorJobTitle", value);
    if (name == "photoshop:TransmissionReference")
        Fill(Stream_General, 0, "JobId", value);
    if (name == "photoshop:Source")
        Fill(Stream_General, 0, "Source", value);
    if (name == "photoshop:CaptionWriter")
        Fill(Stream_General, 0, "DescriptionWriter", value);
    if (name == "photoshop:DateCreated" && DateCreated.empty()) {
        //Date of creation of the content, as the IPTC date created, see after the parsing. Some tools write the time 00:00 (without seconds) when there is only a date
        DateCreated = value;
        if (DateCreated.size() >= 16 && !DateCreated.compare(10, 6, "T00:00") && (DateCreated.size() == 16 || DateCreated[16] == '+' || DateCreated[16] == '-' || DateCreated[16] == 'Z'))
            DateCreated.resize(10);
    }
}

//---------------------------------------------------------------------------
void File_Xmp::xmp(const string& name, const string& value)
{
    const bool IsNotSet = !value.compare(0, 10, "1970-01-01"); //Some tools write this date (0 as Unix time) when the date is not known
    if (name == "xmp:CreateDate" && !IsNotSet) {
        Ztring CreateDateT = Ztring().From_UTF8(value);
        if (CreateDateT > CreateDate) CreateDate = CreateDateT;
        if (CreateDate > ModifyDate)
            Fill(Stream_General, 0, General_Encoded_Date, CreateDate, true);
    }
    if (name == "xmp:ModifyDate" && !IsNotSet) {
        ModifyDate = Ztring().From_UTF8(value);
        if (ModifyDate > CreateDate)
            Fill(Stream_General, 0, General_Encoded_Date, ModifyDate, true);
    }
    if (name == "xmp:CreatorTool")
        Fill(Stream_General, 0, General_Encoded_Application, value);
    if (name == "xmp:Description")
        Fill(Stream_General, 0, General_Description, value, true, true);
    if (name == "xmp:Keywords")
        Fill(Stream_General, 0, General_Keywords, value, true, true);
    if (name == "xmp:Producer")
        Fill(Stream_General, 0, General_Encoded_Library, value, true, true);
    if (name == "xmp:Rating") {
        //-1 (rejected) and 0 (not rated) are not shown
        const auto Rating = Ztring().From_UTF8(value);
        const auto Stars = Rating.To_float64();
        if (Stars > 0 && Stars <= 5)
            Fill_Rating(Stream_General, 0, Stars, Rating, 5);
    }
}

//---------------------------------------------------------------------------
void File_Xmp::Iptc4xmpCore(const string& name, const string& value)
{
    if (name == "Iptc4xmpCore:Location")
        Fill(Stream_General, 0, "Sublocation", value);
    if (name == "Iptc4xmpCore:CountryCode")
        Fill(Stream_General, 0, "CountryCode", value);
    if (name == "Iptc4xmpCore:IntellectualGenre")
        Fill(Stream_General, 0, "IntellectualGenre", value);
    if (name == "Iptc4xmpCore:SubjectCode")
        Fill(Stream_General, 0, "SubjectCode", value);
    if (name == "Iptc4xmpCore:Scene")
        Fill(Stream_General, 0, "SceneCode", value);
}

//---------------------------------------------------------------------------
void File_Xmp::Iptc4xmpExt(const string& name, const string& value)
{
    struct DigitalSourceType_mapping {
        const char* URI;
        const char* Name;
    };
    static const DigitalSourceType_mapping DigitalSourceTypes[] = {
        { "http://cv.iptc.org/newscodes/digitalsourcetype/digitalCapture", "Digital capture sampled from real life" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/computationalCapture", "Multi-frame computational capture sampled from real life" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/negativeFilm", "Digitised from a transparent negative" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/positiveFilm", "Digitised from a transparent positive" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/print", "Digitised from a non-transparent medium" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/humanEdits", "Human-edited media" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/compositeWithTrainedAlgorithmicMedia", "Edited using Generative AI" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/algorithmicallyEnhanced", "Algorithmically-altered media" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/digitalCreation", "Digital creation" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/dataDrivenMedia", "Data-driven media" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/trainedAlgorithmicMedia", "Created using Generative AI" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/algorithmicMedia", "Pure algorithmic media" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/screenCapture", "Screen capture" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/virtualRecording", "Virtual event recording" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/composite", "Composite of elements" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/compositeCapture", "Composite of captured elements" },
        { "http://cv.iptc.org/newscodes/digitalsourcetype/compositeSynthetic", "Composite including generative AI elements" },
    };
    static const int8u DigitalSourceTypes_size = sizeof(DigitalSourceTypes) / sizeof(DigitalSourceTypes[0]);

    if (name == "Iptc4xmpExt:DigitalSourceType") {
        string URI{ value };
        auto pos = URI.find("https://");
        if (pos == 0) URI.erase(4, 1); // Some Google generated files have https instead of http
        Fill(Stream_General, 0, "DigitalSourceType", URI);
        Fill_SetOptions(Stream_General, 0, "DigitalSourceType", "N NTY");
        int8u i;
        for (i = 0; i < DigitalSourceTypes_size; ++i) {
            if (URI == DigitalSourceTypes[i].URI)
                break;
        }
        Fill(Stream_General, 0, "DigitalSourceType/String", i < DigitalSourceTypes_size ? DigitalSourceTypes[i].Name : URI.c_str());
        Fill_SetOptions(Stream_General, 0, "DigitalSourceType/String", "Y NTN");
    }
}

//---------------------------------------------------------------------------
void File_Xmp::Read_Buffer_Continue()
{
#if MEDIAINFO_TRACE
    if (Trace_Activated && IsSub && !NoTrace) {
        Skip_UTF8(Element_Size - Element_Offset,                "XMP metadata");
    }
#endif
    Finish();
}

} //NameSpace

#endif //MEDIAINFO_XMP_YES
