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
#include "MediaInfo/MediaInfo_Conformance.h"
#include "MediaInfo/MediaInfo_Config.h"
#include "ThirdParty/fmt/format.h"
#include <cstring>
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

namespace conformance
{

//***************************************************************************
// Catalog
//***************************************************************************

#if MEDIAINFO_CONFORMANCE
//---------------------------------------------------------------------------
static const message Messages[]=
{
    {"None", Conformance_Error, "", ""},
    #define CONFORMANCE_MESSAGE(_Id, _Level, _Field, _Text) {#_Id, _Level, _Field, _Text},
    #define CONFORMANCE_MESSAGE_ALWAYS(_Id, _Level, _Field, _Text) {#_Id, _Level, _Field, _Text},
    #include "MediaInfo/MediaInfo_Conformance_List.h"
    #undef CONFORMANCE_MESSAGE_ALWAYS
    #undef CONFORMANCE_MESSAGE
};
static_assert(sizeof(Messages)/sizeof(Messages[0])==Max, "");

//---------------------------------------------------------------------------
const message& Message_Get(id Id)
{
    if (Id>=Max)
        return Messages[None];
    return Messages[Id];
}
#else //MEDIAINFO_CONFORMANCE
//---------------------------------------------------------------------------
// Without conformance support, only the messages also filled without it
struct message_always
{
    id                  Id;
    message             Message;
};
static const message_always Messages[]=
{
    {None, {"None", Conformance_Error, "", ""}},
    #define CONFORMANCE_MESSAGE(_Id, _Level, _Field, _Text)
    #define CONFORMANCE_MESSAGE_ALWAYS(_Id, _Level, _Field, _Text) {_Id, {#_Id, _Level, _Field, _Text}},
    #include "MediaInfo/MediaInfo_Conformance_List.h"
    #undef CONFORMANCE_MESSAGE_ALWAYS
    #undef CONFORMANCE_MESSAGE
};

//---------------------------------------------------------------------------
const message& Message_Get(id Id)
{
    //Same order as the identifiers when all messages are in the catalog
    const auto Pos=(size_t)Id-1;
    if (Id && Pos<sizeof(Messages)/sizeof(*Messages) && Messages[Pos].Id==Id)
        return Messages[Pos].Message;
    for (const auto& Item : Messages)
        if (Item.Id==Id)
            return Item.Message;
    return Messages[0].Message;
}
#endif //MEDIAINFO_CONFORMANCE

//***************************************************************************
// Formatting
//***************************************************************************

//---------------------------------------------------------------------------
std::string arg::To_String() const
{
    switch (Type)
    {
        case Type_Signed    : return std::to_string(Signed);
        case Type_Unsigned  : return std::to_string(Unsigned);
        case Type_Float     : return fmt::format("{}", Float);
        default             : return String;
    }
}

//---------------------------------------------------------------------------
static std::string To_String(const arg& Arg, const std::string& Spec)
{
    if (Spec.empty())
        return Arg.To_String();
    const auto Format="{:"+Spec+'}';
    FMT_TRY
    {
        switch (Arg.Type)
        {
            case arg::Type_Signed   : return fmt::format(fmt::runtime(Format), Arg.Signed);
            case arg::Type_Unsigned : return fmt::format(fmt::runtime(Format), Arg.Unsigned);
            case arg::Type_Float    : return fmt::format(fmt::runtime(Format), Arg.Float);
            default                 : return fmt::format(fmt::runtime(Format), Arg.String);
        }
    }
    FMT_CATCH(...)
    {
    }
    return Arg.To_String(); //Format specification not compatible with the value
}

//---------------------------------------------------------------------------
// Value shown as text: not a number, a list of numbers, a time, a hexadecimal code or a UL (e.g. "8 16", "00:00:01.000 UTC", "060E2B34.04010101"),
// not "none" (no value in the file)
static bool Value_IsText(const std::string& Value)
{
    if (Value.empty())
        return true;
    if (Value.front()=='"' || Value=="none")
        return false; //Already quoted, or not a value of the file
    size_t i=0;
    while (i<Value.size())
    {
        //Token, "UTC" after a time
        if (!Value.compare(i, 3, "UTC") && i)
        {
            i+=3;
            continue;
        }
        if (Value[i]=='+' || Value[i]=='-')
            i++;
        if (i>=Value.size() || Value[i]<'0' || Value[i]>'9')
            return true;
        for (; i<Value.size() && Value[i]!=' '; i++)
        {
            const auto C=Value[i];
            if (!((C>='0' && C<='9') || (C>='A' && C<='F') || (C>='a' && C<='f') || C=='.' || C==':' || C=='/' || C=='x' || C=='h' || C=='+' || C=='-'))
                return true;
        }
        while (i<Value.size() && Value[i]==' ')
            i++;
    }
    return false;
}

//---------------------------------------------------------------------------
// Text values between double quotes, each one when the values of a list are separated by " or " (e.g. "1 or 2", "\"A\" or \"B\"")
static std::string Value_Quote(const std::string& Value, bool IsList)
{
    static const char Or[]=" or ";
    std::string Result;
    size_t Begin=0;
    for (;;)
    {
        auto End=IsList?Value.find(Or, Begin):std::string::npos;
        const auto Part=Value.substr(Begin, End==std::string::npos?std::string::npos:End-Begin);
        if (Value_IsText(Part))
            Result+='"'+Part+'"';
        else
            Result+=Part;
        if (End==std::string::npos)
            break;
        Result+=Or;
        Begin=End+sizeof(Or)-1;
    }
    return Result;
}

//---------------------------------------------------------------------------
// Part of a template, returns false if an argument is missing
// Quotes of the values of a detail (actual and expected values)
enum quotes
{
    Quotes_AsIs,
    Quotes_Add,         // Text values given without format specification and without quotes in the template are between double quotes
    Quotes_Add_List,    // Same, each value of a list
    Quotes_Remove,      // Quotes of the template around a value are removed
};
static bool Format(const char* Template, const char* Template_End, const args& Args, std::string& Result, quotes Quotes=Quotes_AsIs)
{
    bool IsComplete=true;
    for (auto C=Template; C<Template_End; C++)
    {
        if (*C=='[' && C+1<Template_End && C[1]=='?')
        {
            //Optional part, kept only if all its arguments are given
            const auto End=(const char*)std::memchr(C, ']', Template_End-C);
            if (End)
            {
                std::string Part;
                if (Format(C+2, End, Args, Part, Quotes))
                    Result+=Part;
                C=End;
                continue;
            }
        }
        if (*C=='{')
        {
            if (C+1<Template_End && C[1]=='{')
            {
                Result+='{';
                C++;
                continue;
            }
            const auto End=(const char*)std::memchr(C, '}', Template_End-C);
            if (!End)
            {
                Result.append(C, Template_End);
                break;
            }
            auto Name_End=(const char*)std::memchr(C, ':', End-C);
            std::string Spec;
            if (Name_End)
                Spec.assign(Name_End+1, End);
            else
                Name_End=End;
            const size_t Name_Size=Name_End-(C+1);
            const arg* Arg=nullptr;
            for (const auto& Item : Args)
                if (Item.Name.size()==Name_Size && !Item.Name.compare(0, Name_Size, C+1, Name_Size))
                {
                    Arg=&Item;
                    break;
                }
            const auto IsQuoted=C>Template && C[-1]=='"' && End+1<Template_End && End[1]=='"'; //Text even if it looks like a number
            if (Arg)
            {
                auto Value=To_String(*Arg, Spec);
                if ((Quotes==Quotes_Add || Quotes==Quotes_Add_List) && !IsQuoted && Spec.empty() && Arg->Type==arg::Type_String)
                    Value=Value_Quote(Value, Quotes==Quotes_Add_List);
                if (Quotes==Quotes_Remove && IsQuoted)
                    Result.pop_back();
                Result+=Value;
            }
            else
            {
                Result.append(C, End+1); //Missing argument, the template is kept as is
                IsComplete=false;
            }
            C=End;
            if (Arg && Quotes==Quotes_Remove && IsQuoted)
                C++;
            continue;
        }
        if (*C=='}' && C+1<Template_End && C[1]=='}')
            C++;
        Result+=*C;
    }
    return IsComplete;
}

//---------------------------------------------------------------------------
std::string Format(const char* Template, const args& Args)
{
    std::string Result;
    if (Template)
        Format(Template, Template+std::strlen(Template), Args, Result);
    return Result;
}

//---------------------------------------------------------------------------
std::string Field_Get(id Id, const args& Args)
{
    const auto Field=Format(Message_Get(Id).Field, Args);

    //Sub-fields are separated by one space, an empty argument does not create an empty sub-field
    std::string Result;
    Result.reserve(Field.size());
    for (const auto C : Field)
    {
        if (C==' ' && (Result.empty() || Result.back()==' '))
            continue;
        Result+=C;
    }
    if (!Result.empty() && Result.back()==' ')
        Result.pop_back();
    return Result;
}

//---------------------------------------------------------------------------
// Presentation of the details of a text: "Sentence (label value, label value)"
static const char Details_Begin[]=" (";
static const char Details_Separator[]=", ";
static const char Details_End=')';
static const char Detail_Label_End=' ';
static const char Label_Actual[]="actual";
static const char Label_Expected[]="expected";

//---------------------------------------------------------------------------
// Parts of a text template, the arguments are kept as is if Args is null
static text Text_Parts_Get(const char* Template, const args* Args, bool Quote)
{
    text Result;
    if (!Template)
        return Result;
    const auto Template_End=Template+std::strlen(Template);
    const auto Part_Get=[&](const char* Begin, const char* End, std::string& Part, quotes Quotes)
    {
        if (Args)
            return Format(Begin, End, *Args, Part, Quotes);
        Part.assign(Begin, End);
        return true;
    };

    auto Part_End=(const char*)std::memchr(Template, '|', Template_End-Template);
    if (!Part_End)
        Part_End=Template_End;
    Part_Get(Template, Part_End, Result.Sentence, Quotes_AsIs);
    while (Part_End<Template_End)
    {
        auto Part_Begin=Part_End+1;
        Part_End=(const char*)std::memchr(Part_Begin, '|', Template_End-Part_Begin);
        if (!Part_End)
            Part_End=Template_End;

        //Label, before ": "
        text::detail Detail;
        auto Label_End=Part_Begin;
        while (Label_End<Part_End && ((*Label_End>='A' && *Label_End<='Z') || (*Label_End>='a' && *Label_End<='z') || (*Label_End>='0' && *Label_End<='9') || *Label_End==' ' || *Label_End=='_'))
            Label_End++;
        if (Label_End>Part_Begin && Label_End+1<Part_End && Label_End[0]==':' && Label_End[1]==' ')
        {
            Detail.Label.assign(Part_Begin, Label_End);
            Part_Begin=Label_End+2;
        }

        const auto IsActual=Detail.Label==Label_Actual;
        if (Part_Get(Part_Begin, Part_End, Detail.Value, IsActual || Detail.Label==Label_Expected?(Quote?(IsActual?Quotes_Add:Quotes_Add_List):Quotes_Remove):Quotes_AsIs))
            Result.Details.push_back(std::move(Detail));
    }
    return Result;
}

//---------------------------------------------------------------------------
std::string text::To_String(size_t* Key_Size) const
{
    auto Result=Sentence;
    auto Actual_Pos=std::string::npos;
    for (const auto& Detail : Details)
    {
        if (Actual_Pos==std::string::npos && Detail.Label==Label_Actual)
            Actual_Pos=Result.size();
        Result+=&Detail==&Details.front()?Details_Begin:Details_Separator;
        if (!Detail.Label.empty())
        {
            Result+=Detail.Label;
            Result+=Detail_Label_End;
        }
        Result+=Detail.Value;
    }
    if (!Details.empty())
        Result+=Details_End;
    if (Key_Size)
        *Key_Size=Actual_Pos==std::string::npos?Result.size():Actual_Pos;
    return Result;
}

//---------------------------------------------------------------------------
std::string text::Value_Get(const char* Label) const
{
    std::string Result;
    for (const auto& Detail : Details)
        if (Detail.Label==Label)
        {
            if (!Result.empty())
                Result+=Details_Separator;
            Result+=Detail.Value;
        }
    return Result;
}

//---------------------------------------------------------------------------
text Text_Parts_Get(id Id, const args& Args, bool Quote)
{
    return Text_Parts_Get(Message_Get(Id).Text, &Args, Quote);
}

//---------------------------------------------------------------------------
std::string Text_Get(id Id, const args& Args, size_t* Key_Size)
{
    return Text_Parts_Get(Id, Args).To_String(Key_Size);
}

//---------------------------------------------------------------------------
void Text_Detail_Add(std::string& Text, const std::string& Detail)
{
    if (!Text.empty() && Text.back()==Details_End)
    {
        Text.pop_back();
        Text+=Details_Separator;
    }
    else
        Text+=Details_Begin;
    Text+=Detail;
    Text+=Details_End;
}

//---------------------------------------------------------------------------
void Text_AdditionalConstraint_Add(std::string& Text, const std::string& Specification)
{
    if (!Specification.empty())
        Text_Detail_Add(Text, "additional constraint from "+Specification);
}

//---------------------------------------------------------------------------
void Text_StreamID_Add(std::string& Text, const std::string& StreamID)
{
    if (!StreamID.empty())
        Text_Detail_Add(Text, "ID "+StreamID);
}

#if MEDIAINFO_CONFORMANCE
//***************************************************************************
// Structured data
//***************************************************************************

//---------------------------------------------------------------------------
// Serialized form: name, then items starting with "\x1E" and a letter: 't' + text, 'v' + actual value, 'e' + expected value,
// 'a' + argument name + "\x1F" + argument value for each argument, 'c' + specification of the additional constraint, 'i' + stream ID,
// 'l' + the values of a location separated by "\x1F" for each location, 'm' if some locations are not listed
// Messages sharing a field are separated by "\x1D"
static const char Separator_Message='\x1D';
static const char Separator_Item='\x1E';
static const char Separator_Value='\x1F';

//---------------------------------------------------------------------------
void Data_Set(data& Data, id Id, const args& Args)
{
    const auto Parts=Text_Parts_Get(Id, Args);
    const auto Parts_Unquoted=Text_Parts_Get(Id, Args, false); //Values without the quotes of the text
    Data.Name=Message_Get(Id).Name;
    Data.Text=Parts.To_String();
    Data.Actual=Parts_Unquoted.Value_Get(Label_Actual);
    Data.Expected=Parts_Unquoted.Value_Get(Label_Expected);
    for (const auto& Arg : Args)
        Data.Args.emplace_back(Arg.Name, Arg.To_String());
}

//---------------------------------------------------------------------------
static void Data_Append(std::string& Result, const std::string& Value)
{
    //Line breaks are replaced as in the field values (see File__Analyze::Fill())
    const auto Begin=Result.size();
    const auto CarriageReturnReplace=MediaInfoLib::Config.CarriageReturnReplace_Get().To_UTF8();
    bool IsReplaced=false;
    for (size_t i=0; i<Value.size(); i++)
    {
        const auto C=Value[i];
        if ((C=='\r' || C=='\n') && !CarriageReturnReplace.empty())
        {
            if (C=='\r' && i+1<Value.size() && Value[i+1]=='\n')
                i++;
            Result+=CarriageReturnReplace;
            IsReplaced=true;
            continue;
        }
        Result+=(C==Separator_Message || C==Separator_Item || C==Separator_Value)?'?':C;
    }
    if (IsReplaced && Result.size()-Begin>=CarriageReturnReplace.size() && !Result.compare(Result.size()-CarriageReturnReplace.size(), CarriageReturnReplace.size(), CarriageReturnReplace))
        Result.resize(Result.size()-CarriageReturnReplace.size());
}

//---------------------------------------------------------------------------
std::string Data_Serialize(const data& Data)
{
    std::string Result;
    Data_Append(Result, Data.Name);
    Result+=Separator_Item;
    Result+='t';
    Data_Append(Result, Data.Text);
    const auto Append=[&](char Kind, const std::string& Value)
    {
        if (Value.empty())
            return;
        Result+=Separator_Item;
        Result+=Kind;
        Data_Append(Result, Value);
    };
    Append('v', Data.Actual);
    Append('e', Data.Expected);
    for (const auto& Arg : Data.Args)
    {
        Result+=Separator_Item;
        Result+='a';
        Data_Append(Result, Arg.first);
        Result+=Separator_Value;
        Data_Append(Result, Arg.second);
    }
    Append('c', Data.AdditionalConstraint);
    Append('i', Data.StreamID);
    for (const auto& Location : Data.Locations)
    {
        Result+=Separator_Item;
        Result+='l';
        Result+=Location.IsConfiguration?'c':'f';
        for (const auto Value : {&Location.Frame, &Location.Frame_Last, &Location.SubFrame, &Location.SubFrame_Last, &Location.Time, &Location.Time_Last, &Location.Offset, &Location.Offset_Last})
        {
            Result+=Separator_Value;
            Data_Append(Result, *Value);
        }
    }
    if (Data.Locations_More)
    {
        Result+=Separator_Item;
        Result+='m';
    }
    return Result;
}

//---------------------------------------------------------------------------
static bool Data_Parse_One(const std::string& Serialized, data& Data)
{
    Data=data();
    if (Serialized.empty())
        return false;
    size_t Begin=0;
    for (;;)
    {
        auto End=Serialized.find(Separator_Item, Begin);
        if (End==std::string::npos)
            End=Serialized.size();
        if (!Begin)
            Data.Name.assign(Serialized, 0, End);
        else if (End>Begin && Serialized[Begin]=='t')
            Data.Text.assign(Serialized, Begin+1, End-(Begin+1));
        else if (End>Begin)
        {
            const auto Kind=Serialized[Begin];
            std::vector<std::string> Values;
            size_t Value_Begin=Begin+1;
            for (;;)
            {
                auto Value_End=Serialized.find(Separator_Value, Value_Begin);
                if (Value_End==std::string::npos || Value_End>End)
                    Value_End=End;
                Values.emplace_back(Serialized, Value_Begin, Value_End-Value_Begin);
                if (Value_End==End)
                    break;
                Value_Begin=Value_End+1;
            }
            switch (Kind)
            {
                case 'a':
                    Values.resize(2);
                    Data.Args.emplace_back(Values[0], Values[1]);
                    break;
                case 'v':
                    Data.Actual=Values[0];
                    break;
                case 'e':
                    Data.Expected=Values[0];
                    break;
                case 'c':
                    Data.AdditionalConstraint=Values[0];
                    break;
                case 'i':
                    Data.StreamID=Values[0];
                    break;
                case 'l':
                {
                    Values.resize(9);
                    location Location;
                    Location.IsConfiguration=Values[0]=="c";
                    Location.Frame=Values[1];
                    Location.Frame_Last=Values[2];
                    Location.SubFrame=Values[3];
                    Location.SubFrame_Last=Values[4];
                    Location.Time=Values[5];
                    Location.Time_Last=Values[6];
                    Location.Offset=Values[7];
                    Location.Offset_Last=Values[8];
                    Data.Locations.push_back(std::move(Location));
                    break;
                }
                case 'm':
                    Data.Locations_More=true;
                    break;
                default:;
            }
        }
        if (End==Serialized.size())
            break;
        Begin=End+1;
    }
    return !Data.Name.empty();
}

//---------------------------------------------------------------------------
std::vector<data> Data_Parse(const std::string& Serialized)
{
    std::vector<data> Result;
    size_t Begin=0;
    while (Begin<Serialized.size())
    {
        auto End=Serialized.find(Separator_Message, Begin);
        if (End==std::string::npos)
            End=Serialized.size();
        data Data;
        if (Data_Parse_One(Serialized.substr(Begin, End-Begin), Data))
            Result.push_back(std::move(Data));
        Begin=End+1;
    }
    return Result;
}

//***************************************************************************
// Catalog as text
//***************************************************************************

//---------------------------------------------------------------------------
static void Csv_Append(std::string& Result, const char* Value)
{
    if (!std::strpbrk(Value, ",\"\r\n"))
    {
        Result+=Value;
        return;
    }
    Result+='"';
    for (auto C=Value; *C; C++)
    {
        if (*C=='"')
            Result+='"';
        Result+=*C;
    }
    Result+='"';
}

//---------------------------------------------------------------------------
// EBU QC items of the messages
struct ebuqc_line
{
    id                  Id;
    const char*         Item;
    const char*         Argument;   // Empty for all the arguments
    const char*         Value;
};
static const ebuqc_line EbuQc_Lines[]=
{
    #define EBUQC_PLACE(_Stream, _Format, _Item)
    #define EBUQC_MESSAGE(_Id, _Item, _Argument, _Value) {_Id, _Item, _Argument, _Value},
    #define EBUQC_RELATED_FORMAT(_Format, _Item)
    #define EBUQC_RELATED(_Id, _Item)
    #define EBUQC_RELATED_ARG(_Id, _Item, _Argument, _Value)
    #include "MediaInfo/MediaInfo_Conformance_EbuQc.h"
    #undef EBUQC_RELATED_ARG
    #undef EBUQC_RELATED
    #undef EBUQC_RELATED_FORMAT
    #undef EBUQC_MESSAGE
    #undef EBUQC_PLACE
};

//---------------------------------------------------------------------------
// EBU QC items related to the messages, by format (start of the identifier) and by message
struct ebuqc_related_format
{
    const char*         Format;
    const char*         Item;
};
static const ebuqc_related_format EbuQc_RelatedFormats[]=
{
    #define EBUQC_PLACE(_Stream, _Format, _Item)
    #define EBUQC_MESSAGE(_Id, _Item, _Argument, _Value)
    #define EBUQC_RELATED_FORMAT(_Format, _Item) {_Format, _Item},
    #define EBUQC_RELATED(_Id, _Item)
    #define EBUQC_RELATED_ARG(_Id, _Item, _Argument, _Value)
    #include "MediaInfo/MediaInfo_Conformance_EbuQc.h"
    #undef EBUQC_RELATED_ARG
    #undef EBUQC_RELATED
    #undef EBUQC_RELATED_FORMAT
    #undef EBUQC_MESSAGE
    #undef EBUQC_PLACE
};
static const ebuqc_line EbuQc_Related[]=
{
    #define EBUQC_PLACE(_Stream, _Format, _Item)
    #define EBUQC_MESSAGE(_Id, _Item, _Argument, _Value)
    #define EBUQC_RELATED_FORMAT(_Format, _Item)
    #define EBUQC_RELATED(_Id, _Item) {_Id, _Item, "", ""},
    #define EBUQC_RELATED_ARG(_Id, _Item, _Argument, _Value) {_Id, _Item, _Argument, _Value},
    #include "MediaInfo/MediaInfo_Conformance_EbuQc.h"
    #undef EBUQC_RELATED_ARG
    #undef EBUQC_RELATED
    #undef EBUQC_RELATED_FORMAT
    #undef EBUQC_MESSAGE
    #undef EBUQC_PLACE
};

//---------------------------------------------------------------------------
static bool EbuQc_RelatedFormat_Is(const std::string& Name, const char* Format)
{
    const auto Format_Size=std::strlen(Format);
    return Name.size()>Format_Size && Name[Format_Size]=='_' && !Name.compare(0, Format_Size, Format);
}

//---------------------------------------------------------------------------
std::vector<const char*> EbuQc_Related_Get(const std::string& Name, const std::vector<std::pair<std::string, std::string> >& Args)
{
    std::vector<const char*> Result;
    const auto Add=[&](const char* Item)
    {
        for (const auto Item2 : Result)
            if (!std::strcmp(Item, Item2))
                return;
        Result.push_back(Item);
    };
    for (const auto& Line : EbuQc_RelatedFormats)
        if (EbuQc_RelatedFormat_Is(Name, Line.Format))
            Add(Line.Item);
    for (const auto& Line : EbuQc_Related)
    {
        if (Name!=Messages[Line.Id].Name)
            continue;
        if (*Line.Argument)
        {
            auto IsValue=false;
            for (const auto& Arg : Args)
                if (Arg.first==Line.Argument)
                {
                    IsValue=Arg.second==Line.Value;
                    break;
                }
            if (!IsValue)
                continue; // Item for another value of the argument, or the message has not this argument
        }
        Add(Line.Item);
    }
    return Result;
}

//---------------------------------------------------------------------------
// Catalog entry of an item: "Item" for all the arguments, "Argument=Value:Item" for a value of an argument, the value
// between double quotes if it has a space (e.g. a name of an MXF property), entries separated by a space
static void EbuQc_Entry_Append(std::string& Result, const char* Item, const char* Argument, const char* Value)
{
    if (!Result.empty())
        Result+=' ';
    if (*Argument)
    {
        const auto Quoted=std::strchr(Value, ' ')!=nullptr;
        Result+=Argument;
        Result+='=';
        if (Quoted)
            Result+='"';
        Result+=Value;
        if (Quoted)
            Result+='"';
        Result+=':';
    }
    Result+=Item;
}

//---------------------------------------------------------------------------
// "Item" for all the arguments, "Argument=Value:Item" for each value of an argument, nothing for the item of the place
static std::string EbuQc_Get(id Id)
{
    std::string Result;
    for (const auto& Line : EbuQc_Lines)
        if (Line.Id==Id)
            EbuQc_Entry_Append(Result, Line.Item, Line.Argument, Line.Value);
    return Result;
}

//---------------------------------------------------------------------------
// Items related to a message, "Argument=Value:Item" for the ones of a value of an argument
static std::string EbuQc_Related_Text(id Id)
{
    const std::string Name(Messages[Id].Name);
    std::string Result;
    for (const auto& Line : EbuQc_RelatedFormats)
        if (EbuQc_RelatedFormat_Is(Name, Line.Format))
            EbuQc_Entry_Append(Result, Line.Item, "", "");
    for (const auto& Line : EbuQc_Related)
        if (Line.Id==Id)
            EbuQc_Entry_Append(Result, Line.Item, Line.Argument, Line.Value);
    return Result;
}

//---------------------------------------------------------------------------
std::string Catalog_Get()
{
    static const char* Level_Names[]=
    {
        "Error",
        "Warning",
        "Information",
    };
    static_assert(sizeof(Level_Names)/sizeof(Level_Names[0])==Conformance_Max, "");

    std::string Result("Identifier,Level,Field,Text,EBUQC,EBUQCRelated\n");
    for (size_t i=None+1; i<Max; i++)
    {
        const auto& Message=Messages[i];
        Csv_Append(Result, Message.Name);
        Result+=',';
        Csv_Append(Result, Level_Names[Message.Level]);
        Result+=',';
        Csv_Append(Result, Message.Field);
        Result+=',';
        Csv_Append(Result, Text_Parts_Get(Message.Text, nullptr, false).To_String().c_str());
        Result+=',';
        Csv_Append(Result, EbuQc_Get((id)i).c_str());
        Result+=',';
        Csv_Append(Result, EbuQc_Related_Text((id)i).c_str());
        Result+='\n';
    }
    return Result;
}
#endif //MEDIAINFO_CONFORMANCE

} //NameSpace conformance

} //NameSpace
