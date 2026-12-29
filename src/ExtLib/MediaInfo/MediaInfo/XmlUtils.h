/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Utility methods for TinyXML-2
// Contributor: Peter Chapman, pchapman@vidcheck.com
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_Xml_Utils
#define MediaInfo_Xml_Utils
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "ThirdParty/tfsxml/tfsxml_tinyxml2.h"
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

// Returns the local name (with no namespace prefix) of an XMLElement.
const char* LocalName(const tinyxml2::XMLElement* Elem);
// Returns the local name (with no namespace prefix) of an XMLElement and also
// the the namespace name.
const char* LocalName(const tinyxml2::XMLElement* Elem, const char* &NameSpace /* out */);

// Returns true if the given XMLElement has a local name <Name> and namespace name
// <NameSpace>
bool MatchQName(const tinyxml2::XMLElement* Elem, const char* Name, const char* NameSpace);

// Checks the children of <Parent> in namespace <NameSpace> against an XML Schema sequence: each item is a local name,
// prefixed with '?' if optional (minOccurs 0) and suffixed with '*' if repeatable (maxOccurs unbounded), the problems are added to <Errors>
// Elements of other namespaces are ignored (extensions)
enum xml_sequence_problem
{
    Xml_Sequence_NotExpected,       // Not an element of the sequence
    Xml_Sequence_WrongPosition,     // Not at its place in the sequence, or present more than once
    Xml_Sequence_Missing,           // Required element not present
};
struct xml_sequence_error
{
    xml_sequence_problem Problem;
    std::string         Name;       // Local name of the element
};
void Xml_Sequence_Check(const tinyxml2::XMLElement* Parent, const char* NameSpace, const char* const* Items, size_t Items_Size, std::vector<xml_sequence_error>& Errors);

} //NameSpace

#endif

