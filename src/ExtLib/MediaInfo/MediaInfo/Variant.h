/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Value of a field in 64 bits: nothing, an integer, a decimal number, a
// fraction, a float, a text, a list of values or a table of values
//
// The 3 lowest bits of the word are the tag:
// 0 Nothing        the whole word is 0 (the other values are reserved)
// 1 Integer        7-bit count of useful bits (0 if it is not given), 54-bit
//                  signed value
// 2 Decimal number 4-bit count of decimals, 57-bit signed mantissa
//                  (23.976 is the mantissa 23976 with 3 decimals)
// 3 Fraction       4-bit count of decimals of its text, 25-bit unsigned
//                  denominator, 32-bit signed numerator
// 4 Short text     3-bit size then up to 7 bytes of UTF-8
// 5 Text           pointer to the size and the bytes, shared
// 6 List           pointer to the count and the items
// 7 Object         pointer to a table (items by position, only the filled
//                  positions are stored), or to a number which does not
//                  fit in the word (integer up to 128 bits, 64-bit float,
//                  fraction with 64-bit terms), shared
//
// A pointer is stored as it is, the tag takes the place of the bits which
// are always 0 due to the alignment of the allocations. Nothing is assumed
// about the upper bits of a pointer, and a pointer of 32 bits fits too.
//
// The word is the same on all platforms: 64 bits also where a pointer has
// 32 bits, same limits, same texts. Only the place of the bytes of a short
// text in the memory of the word depends on the order of the bytes of the
// platform. C++11 is enough and exceptions are not required.
//
// Texts and numbers out of the word do not change after their creation, so
// a copy of the value shares them (count of users, not atomic: a value and
// its copies stay in the same thread or behind the same lock). Lists and
// tables have one owner and their copy is a deep copy.
//
// The text of a number is the one MediaInfo fills today: an integer in base
// 10, a decimal number with its count of decimals. The decimal number made
// from a float is the float rounded as printf("%.*f") does, computed from
// its exact value and without the locale.
//
// An integer can keep the count of useful bits of the field it comes from
// (Int and Bits). This count changes neither the value nor its text, it is
// there for an output which needs it, e.g. the trace for the zeros on the
// left of the value in base 16.
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//---------------------------------------------------------------------------
#ifndef MediaInfo_VariantH
#define MediaInfo_VariantH
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "ZenLib/Ztring.h"
#include <cassert>
#include <cfloat>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <new>
#include <string>
#include <type_traits>
#if __cplusplus >= 201703 || (defined(_MSC_VER) && _MSC_VER >= 1910 && _MSVC_LANG >= 201703)
    //C++17, used if there but not required
    #define MEDIAINFO_VARIANT_CPP17
    #include <string_view>
    #if defined(__has_include)
        #if __has_include(<charconv>)
            #include <charconv>
        #endif
    #endif
#endif
#if !defined(__cpp_lib_to_chars)
    //No conversion of a text to a float in <charconv>
    #include <locale>
    #include <sstream>
#endif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Order of the bytes of an integer in memory, when the compiler tells it
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
    #define MEDIAINFO_VARIANT_LITTLE 1
#elif defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__==__ORDER_BIG_ENDIAN__
    #define MEDIAINFO_VARIANT_LITTLE 0
#elif defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64) || defined(_M_ARM) || defined(_M_ARM64) || defined(_M_ARM64EC))
    #define MEDIAINFO_VARIANT_LITTLE 1
#endif
#if defined(MEDIAINFO_VARIANT_LITTLE)
    #define MEDIAINFO_VARIANT_CONSTEXPR constexpr
    #if defined(__has_builtin)
        #if __has_builtin(__builtin_bit_cast)
            //The compiler can check the place of the bytes in memory
            #define MEDIAINFO_VARIANT_LAYOUTCHECK
        #endif
    #endif
#else
    #define MEDIAINFO_VARIANT_CONSTEXPR
#endif

// A function for a rare case, kept out of its callers
#if defined(_MSC_VER)
    #define MEDIAINFO_VARIANT_NOINLINE __declspec(noinline)
#elif defined(__GNUC__)
    #define MEDIAINFO_VARIANT_NOINLINE __attribute__((noinline))
#else
    #define MEDIAINFO_VARIANT_NOINLINE
#endif
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

using namespace ZenLib;

//***************************************************************************
// Class Variant
//***************************************************************************

class Variant
{
public:
    //Kind of content
    enum type : int8u
    {
        Type_Empty,                 //Nothing
        Type_Int,                   //Integer
        Type_Decimal,               //Decimal number with a fixed count of decimals, e.g. 23.976
        Type_Fraction,              //Numerator and denominator, e.g. 24000/1001, its text is a decimal number
        Type_Float,                 //64-bit float, its text is a decimal number
        Type_String,                //Text
        Type_List,                  //Items one after the other
        Type_Table,                 //Items by position, only the filled positions are stored
    };

    //Limits
    static constexpr size_t Short_Max=7;                        //Bytes of a text stored in the word
    static constexpr int8u  Decimals_Max=15;                    //Decimals of a decimal number or of a fraction in the word
    static constexpr size_t String_Max=(size_t)(sizeof(size_t)>4?0xFFFFFFFEULL:0x7FFFFFFFULL); //Bytes of a text, the end of a longer one is dropped

    //Constructor/Destructor
    constexpr Variant() noexcept : W(0) {}
    Variant(const Variant& v) : W(v.W) {if (IsHeap()) Copy_Heap();}
    Variant(Variant&& v) noexcept : W(v.W) {v.W=0;}
    ~Variant() {if (IsHeap()) Release();}
    Variant& operator=(const Variant& v) {if (this!=&v) {Variant Temp(v); swap(Temp);} return *this;}
    Variant& operator=(Variant&& v) noexcept {if (this!=&v) {if (IsHeap()) Release(); W=v.W; v.W=0;} return *this;}
    void swap(Variant& v) noexcept {int64u Temp=W; W=v.W; v.W=Temp;}
    void clear() {if (IsHeap()) Release(); W=0;}

    //Integer
    template<typename T, typename std::enable_if<std::is_integral<T>::value
                                              && !std::is_same<T, bool>::value
                                              && !std::is_same<T, char>::value
                                              && !std::is_same<T, wchar_t>::value
                                              && !std::is_same<T, char16_t>::value
                                              && !std::is_same<T, char32_t>::value, int>::type=0>
    Variant(T v) {if (std::is_signed<T>::value) Set_Int((int64s)v); else Set_UInt((int64u)v);}

    //Integer with the count of useful bits of the field it comes from (e.g. 12 for 12 bits read in a stream), 0 if it
    //is not known. The count changes neither the value nor its text, it is kept for an output which needs it (zeros
    //on the left of the value in base 16). For ==, integers with the same value and another count are not the same
    template<typename T, typename std::enable_if<std::is_integral<T>::value
                                              && !std::is_same<T, bool>::value
                                              && !std::is_same<T, char>::value
                                              && !std::is_same<T, wchar_t>::value
                                              && !std::is_same<T, char16_t>::value
                                              && !std::is_same<T, char32_t>::value, int>::type=0>
    static Variant Int(T v, int8u Bits) {Variant Result(v); Result.Bits_Set(Bits); return Result;}

    //128-bit integer: the value is Hi x 2^64 + Lo, Hi has the sign if Signed (two's complement). An integer has one
    //form only: a value is the same whatever the size of the integer it comes from
    static Variant Int128(int64u Hi, int64u Lo, bool Signed=false, int8u Bits=0);
    template<typename T, typename std::enable_if<std::is_same<T, int128u>::value, int>::type=0>
    Variant(const T& v) {Set_Int128(v.hi, v.lo, false);}
    template<typename T, typename std::enable_if<std::is_same<T, int128u>::value, int>::type=0>
    static Variant Int(const T& v, int8u Bits) {return Int128(v.hi, v.lo, false, Bits);}

    //Decimal number, e.g. Decimal(23976, 3) for 23.976
    static Variant Decimal(int64s Mantissa, int8u Decimals);

    //Decimal number from a float, with the text Ztring::ToZtring(v, AfterComma) has
    template<typename T, typename std::enable_if<std::is_floating_point<T>::value, int>::type=0>
    Variant(T v, int8u AfterComma=3) {Set_Float((float64)v, AfterComma);}

    //Fraction, its text is the quotient with this count of decimals
    static Variant Fraction(int64s Num, int64u Den, int8u Decimals=3);

    //Float with all its precision, its text has this count of decimals
    static Variant Float(float64 v, int8u Decimals=3);

    //Text, UTF-8
    Variant(const char* S, size_t Size) {Set_Text(S, Size);}
    Variant(const char* S) {Set_Text(S, S?strlen(S):0);}
    Variant(const std::string& S) {Set_Text(S.data(), S.size());}

    //Text, UTF-16 or UTF-32 depending on the platform (lone surrogates are kept, see To_UTF8())
    Variant(const wchar_t* S, size_t Size) {Set_Text(S, Size);}
    Variant(const wchar_t* S) {Set_Text(S, S?wcslen(S):0);}
    Variant(const std::wstring& S) {Set_Text(S.data(), S.size());}

    //Text, stored as a number if it is exactly the text this number has (e.g. "25", "-1.50", but not "025" or "1e3")
    template<typename C>
    static Variant From_Text(const C* S, size_t Size) {Variant v; if (!v.Set_Number(S, Size)) v.Set_Text(S, Size); return v;}
    static Variant From_Text(const std::string& S) {return From_Text(S.data(), S.size());}
    static Variant From_Text(const std::wstring& S) {return From_Text(S.data(), S.size());}

    //List without items; table for this count of positions and this count of items (both grow when needed)
    static Variant List(size_t Capacity=0);
    static Variant Table(size_t Positions=0, size_t Capacity=0);

    //Content
    type Type() const;
    bool empty() const {return !W;}
    bool IsNumber() const {type T=Type(); return T>=Type_Int && T<=Type_Float;}
    static const Variant& None(); //The value which holds nothing

    //Number, with the result Ztring has from the text of the value: the number the text begins with, 0 if there is
    //none or if it is out of range; for an integer, 1 more if the text has a dot and decimals from 0.5.
    //A fraction and a float give their value as a float, not the one of their text
    int64s  To_int64s() const {return (int64s)Integer_Get(Integer_64s);}
    int64u  To_int64u() const {return Integer_Get(Integer_64u);}
    int32s  To_int32s() const {return (int32s)Integer_Get(Integer_32s);}
    int32u  To_int32u() const {return (int32u)Integer_Get(Integer_32u);}
    int16u  To_int16u() const {return (int16u)Integer_Get(Integer_32u);}
    int8u   To_int8u() const {return (int8u)Integer_Get(Integer_32u);}
    float64 To_float64() const;
    float32 To_float32() const;
    int64s  Num() const;            //Numerator, mantissa of a decimal number
    int64u  Den() const;            //Denominator, 1 for an integer, power of 10 for a decimal number, 0 if there is none (text, float, integer out of the range of Num)
    int8u   Decimals() const;       //Count of decimals of the text of the number
    int8u   Bits() const;           //Count of useful bits of an integer, 0 if it is not known

    //Value of an integer on 128 bits, Hi x 2^64 + Lo (two's complement if it is negative); false and 0 if the value
    //is not an integer
    bool    To_int128(int64u& Hi, int64u& Lo) const;
    int128u To_int128u() const {int64u Hi, Lo; To_int128(Hi, Lo); int128u v; v.hi=Hi; v.lo=Lo; return v;}

    //Text of the value (the items of a list or of a table are separated by " / ")
    //Lone surrogates, e.g. the bytes of a file name kept by Ztring::From_Local() as U+DC80 to U+DCFF, are stored as 3 bytes:
    //they are given back in UTF-16 or UTF-32 and by Append() in UTF-8, To_UTF8() is always valid and has U+FFFD instead
    void Append(std::string& Out) const; //UTF-8
    void Append(std::wstring& Out) const;
    std::string  To_UTF8() const {std::string Out; Append(Out); UTF8_Surrogates_Replace(Out); return Out;}
    std::wstring To_Unicode() const {std::wstring Out; Append(Out); return Out;}
    Ztring To_Ztring() const {Ztring Out; Append(static_cast<tstring&>(Out)); return Out;}

    //Value in the type of the variable which receives it, with the result of the matching To_xxx(), e.g.
    //int64u Width=Retrieve_Value(...); a calculation or a comparison with < or > has no such type and needs To_xxx().
    //Not for bool (is it not empty, or not 0?), characters, std::string and std::wstring
    template<typename T, typename std::enable_if<std::is_integral<T>::value
                                              && !std::is_same<T, bool>::value
                                              && !std::is_same<T, char>::value
                                              && !std::is_same<T, wchar_t>::value
                                              && !std::is_same<T, char16_t>::value
                                              && !std::is_same<T, char32_t>::value, int>::type=0>
    operator T() const {return std::is_signed<T>::value?(sizeof(T)>4?(T)To_int64s():(T)To_int32s()):(sizeof(T)>4?(T)To_int64u():(T)To_int32u());}
    template<typename T, typename std::enable_if<std::is_same<T, float32>::value, int>::type=0>
    operator T() const {return To_float32();}
    template<typename T, typename std::enable_if<std::is_same<T, float64>::value, int>::type=0>
    operator T() const {return To_float64();}
    template<typename T, typename std::enable_if<std::is_same<T, Ztring>::value, int>::type=0>
    operator T() const {return To_Ztring();}

    //Bytes of a text without copy (UTF-8, not followed by a NUL: Size is the only limit), NULL for the other types.
    //They are valid as long as this value does not change and is not moved (a short text is in the value itself)
    const char* Data(size_t& Size) const {return Text_Get(Size);}
    #if defined(MEDIAINFO_VARIANT_CPP17)
    std::string_view View() const {size_t Size; const char* Text=Text_Get(Size); return Text?std::string_view(Text, Size):std::string_view();}
    #endif

    //Comparison
    bool operator==(const Variant& v) const;
    bool operator!=(const Variant& v) const {return !(*this==v);}
    bool operator==(const char* S) const {return Text_IsEqual(S, S?strlen(S):0);}
    bool operator!=(const char* S) const {return !(*this==S);}
    bool operator==(const std::string& S) const {return Text_IsEqual(S.data(), S.size());}
    bool operator!=(const std::string& S) const {return !(*this==S);}
    bool operator==(const wchar_t* S) const {return Text_IsEqual(S, S?wcslen(S):0);}
    bool operator!=(const wchar_t* S) const {return !(*this==S);}
    bool operator==(const std::wstring& S) const {return Text_IsEqual(S.data(), S.size());}
    bool operator!=(const std::wstring& S) const {return !(*this==S);}

    //List and table
    size_t size() const;            //Count of positions: count of items of a list, last filled position of a table + 1
    size_t Count() const;           //Count of items stored
    const Variant& operator[](size_t Pos) const; //Item at this position, the value which holds nothing if there is none
    bool Has(size_t Pos) const;     //Is there a value at this position? For a table, only its index is read (1 bit per position)
    Variant& operator()(size_t Pos); //Item at this position, created if there is none (the references to the other items are no more valid). In a table, it must then receive a value: Set() if this value may hold nothing
    void Set(size_t Pos, Variant v); //Value at this position, removed if v holds nothing
    Variant* Find(size_t Pos);      //Item at this position, NULL if there is none. In a table, it must keep a value: Clear() to remove it
    void Clear(size_t Pos);         //Item at this position holds nothing, the other items keep their position
    template<typename F>
    void ForEach(F&& Function) const; //Function(size_t Pos, const Variant& Item) for each item which holds something, by position

    //List only (a value which is not a list becomes an empty list first)
    void push_back(Variant v);
    void insert(size_t Pos, Variant v); //The items from this position move to the next one
    void erase(size_t Pos);         //The items after this position move to the previous one
    void resize(size_t Size);
    void reserve(size_t Capacity);

    //Bytes allocated for this value (a shared text is counted for each of its users)
    size_t Memory() const;

private:
    int64u W;

    //Tag, in the 3 lowest bits of the word
    enum tag : int
    {
        Tag_Empty,
        Tag_Int,
        Tag_Decimal,
        Tag_Fraction,
        Tag_Short,
        Tag_String,                 //From this one, the word is a pointer
        Tag_List,
        Tag_Object,
        Tag_Mask=7,
    };
    tag Tag() const {return (tag)(W&Tag_Mask);}
    bool IsHeap() const {return Tag()>=Tag_String;}

    //Limits
    static constexpr int    Int_Shift=10;                       //An integer in the word is after the tag (3 bits) and its count of useful bits (7 bits)
    static constexpr int8u  Bits_Max=127;                       //Count of useful bits of an integer in the word
    static constexpr int64s Int_Limit=1LL<<53;                  //Integers in the word are in [-Int_Limit, Int_Limit[
    static constexpr int64s Decimal_Limit=1LL<<56;              //Mantissas in the word are in ]-Decimal_Limit, Decimal_Limit[
    static constexpr int64u Den_Limit=1ULL<<25;                 //Denominators in the word are below it
    static constexpr size_t Items_Max=(size_t)(sizeof(size_t)>4?0x7FFFFFFFULL:0x0FFFFFFFULL); //Items of a list or of a table
    static constexpr size_t Words_Max=0x03FFFFFF;               //Words of the index of a table (the size in bytes of a block fits in size_t)

    //Short text: its bytes are in the memory of the word, in the order of the text, beside the byte which has the tag
    //(the lowest one of the word). So their place depends on the order of the bytes of the platform
    #if defined(MEDIAINFO_VARIANT_LITTLE)
    static constexpr bool Tag_IsFirst() {return MEDIAINFO_VARIANT_LITTLE!=0;} //The tag is in the first byte of the word in memory
    #else
    static bool Tag_IsFirst() {const int64u One=1; return *(const unsigned char*)&One!=0;} //Not known when compiling, a compiler makes a constant of this test
    #endif
    static MEDIAINFO_VARIANT_CONSTEXPR size_t Short_Offset() {return Tag_IsFirst()?1:0;} //First byte of a short text in the memory of the word
    static MEDIAINFO_VARIANT_CONSTEXPR int Short_Shift(size_t Pos) {return (int)(Tag_IsFirst()?8+8*Pos:56-8*Pos);} //Place in the word of the byte at this position of a short text
    #if defined(MEDIAINFO_VARIANT_LAYOUTCHECK)
    //For the check by the compiler, see Text_Get
    struct word_bytes
    {
        unsigned char Byte[8];
    };
    static constexpr int64u Short_Word(size_t Pos) {return Pos<Short_Max?((int64u)('A'+Pos)<<Short_Shift(Pos))|Short_Word(Pos+1):((int64u)Short_Max<<3)|(int64u)Tag_Short;}
    static constexpr bool Short_IsRight(word_bytes Bytes, size_t Pos) {return Pos<Short_Max?((size_t)Bytes.Byte[Short_Offset()+Pos]=='A'+Pos && Short_IsRight(Bytes, Pos+1)):(size_t)Bytes.Byte[Tag_IsFirst()?0:7]==((Short_Max<<3)|(size_t)Tag_Short);}
    #endif

    //Blocks
    struct string_block //Followed by the bytes, without a NUL after them
    {
        int32u  Count;              //Users of this block
        int32u  Size;
    };
    struct list_block //Followed by the items
    {
        int32u  Size;
        int32u  Capacity;
    };
    enum object : int8u
    {
        Object_Table,
        Object_Int64,               //int64s
        Object_UInt64,              //int64u above the maximum of int64s
        Object_Float,               //float64
        Object_Fraction,            //fraction_content
        Object_Int128,              //128-bit signed integer out of the 64-bit ones, low word then high word
        Object_UInt128,             //128-bit unsigned integer above the maximum of the signed one
    };
    struct object_block //Followed by the content
    {
        int32u  Count;              //Users of this block
        int8u   Kind;               //object
        int8u   Decimals;
        int8u   Bits;               //Count of useful bits of an integer
        int8u   Reserved;
    };
    struct fraction_content
    {
        int64s  Num;
        int64u  Den;
    };
    struct table_block //Followed by the index (Words x table_word) then by the items
    {
        int32u  Count;              //Items stored
        int8u   Kind;               //Object_Table
        int8u   Reserved[3];
        int32u  Capacity;           //Items which can be stored without a new block
        int32u  Words;              //Size of the index, 64 positions per word
    };
    struct table_word
    {
        int64u  Bits;               //1 bit per position, set if there is an item
        int64u  Before;             //Count of items in the previous words
    };
    static_assert(sizeof(string_block)==8 && sizeof(list_block)==8 && sizeof(object_block)==8 && sizeof(fraction_content)==16
               && sizeof(table_block)==16 && sizeof(table_word)==16, "The content of a block begins at a multiple of 8 bytes");
    static int64u Word(const void* Block, tag Tag_) {return (int64u)(uintptr_t)Block|(int64u)Tag_;}
    void* Block() const {return (void*)(uintptr_t)(W&~(int64u)Tag_Mask);}
    string_block* String_Block() const {return (string_block*)Block();}
    list_block* List_Block() const {return (list_block*)Block();}
    object_block* Object_Block() const {return (object_block*)Block();}
    table_block* Table_Block() const {return (table_block*)Block();}
    static char* String_Data(const string_block* B) {return (char*)(B+1);}
    static Variant* List_Items(const list_block* B) {return (Variant*)(B+1);}
    static table_word* Table_Index(const table_block* B) {return (table_word*)(B+1);}
    static Variant* Table_Items(const table_block* B) {return (Variant*)(Table_Index(B)+B->Words);}
    bool IsTable() const {return Tag()==Tag_Object && Object_Block()->Kind==Object_Table;}

    //Helpers
    [[noreturn]] static void Fail_Size(); //A size which can not be allocated
    static void* Block_New(size_t Size);
    void Copy_Heap();
    void Release();
    void Set_Int(int64s v) {if (v>=-Int_Limit && v<Int_Limit) W=((int64u)v<<Int_Shift)|Tag_Int; else Set_Int_Out(v);}
    void Set_UInt(int64u v) {if (v<(int64u)Int_Limit) W=(v<<Int_Shift)|Tag_Int; else Set_UInt_Out(v);}
    //Integer out of the word, rare: these functions are not put in their callers, which keep only the common case
    MEDIAINFO_VARIANT_NOINLINE void Set_Int_Out(int64s v) {W=Object_New(Object_Int64, 0, &v, sizeof(v));}
    MEDIAINFO_VARIANT_NOINLINE void Set_UInt_Out(int64u v) {W=Object_New((v>>63)?Object_UInt64:Object_Int64, 0, &v, sizeof(v));}
    void Set_Int128(int64u Hi, int64u Lo, bool Signed);
    void Bits_Set(int8u Bits_);
    void Set_Float(float64 v, int8u AfterComma);
    void Set_Text(const char* S, size_t Size);
    void Set_Text(const wchar_t* S, size_t Size);
    void Set_Short(const char* S, size_t Size);
    char* Set_String(size_t Size);
    template<typename C> bool Set_Number(const C* S, size_t Size);
    static int64u Object_New(object Kind, int8u Decimals, const void* Content, size_t Size);
    static bool Object_Is128(int8u Kind) {return Kind==Object_Int128 || Kind==Object_UInt128;}
    static size_t Object_Size(int8u Kind) {return (Kind==Object_Fraction || Object_Is128(Kind))?16:8;}
    int64u Object_Integer() const {int64u v; memcpy(&v, Object_Block()+1, sizeof(v)); return v;} //Content of Object_Int64 or Object_UInt64
    const char* Text_Get(size_t& Size) const; //Bytes of a text, NULL for the other types
    size_t Number_Get(char* Buffer, std::string& Big) const; //Text of a number, in Buffer (32 bytes) or in Big if it does not fit; returns the size, in Big if (size_t)-1
    bool Text_IsEqual(const char* S, size_t Size) const;
    bool Text_IsEqual(const wchar_t* S, size_t Size) const;
    bool Float_Get(float64& v, int8u& Decimals_) const; //Fraction or float
    enum integer
    {
        Integer_64u,
        Integer_64s,
        Integer_32u,
        Integer_32s,
    };
    int64u Integer_Get(integer Kind) const;
    static int64u Integer_FromText(const char* S, size_t Size, integer Kind);
    bool List_IsEqual(const Variant& v) const;
    const Variant* Front() const; //First item of a list or of a table which holds something, NULL if there is none
    static list_block* List_New(size_t Capacity);
    list_block* List_Make(size_t Capacity);
    void List_Copy();
    static table_block* Table_New(size_t Words, size_t Capacity);
    table_block* Table_Grow(size_t Words);
    void Table_Copy();
    const Variant& Table_Get(size_t Pos) const;
    Variant& Table_Ensure(size_t Pos);
    Variant* Table_Find(size_t Pos) const;
    void Table_Clear(size_t Pos);

public:
    //Tools, also usable alone
    static int PopCount(int64u v);
    static void Mul64(int64u A, int64u B, int64u& Hi, int64u& Lo);
    static bool Float_ToDecimal(float64 F, int8u Decimals, int64u& Abs, bool& Negative); //F*10^Decimals rounded as printf does; false if F is not finite or if the result does not fit in 64 bits
    static char* Decimal_Write(char* End, int64u Abs, bool Negative, size_t Decimals); //Text written before End (up to 24 bytes), returns its beginning
    static char* Decimal_Write128(char* End, int64u Hi, int64u Lo, bool Negative); //Text of Hi x 2^64 + Lo written before End (up to 40 bytes), returns its beginning
    static void Float_Write(std::string& Out, float64 F, int8u Decimals);
    static bool Text_ToInt(const char* S, size_t Size, int64u& Abs, bool& Negative);
    template<typename T> static T Text_ToFloat_(const char* S, size_t Size); //T is float32 or float64, the nearest float
    static float64 Text_ToFloat(const char* S, size_t Size) {return Text_ToFloat_<float64>(S, Size);}
    static float64 Decimal_ToFloat(int64s Mantissa, size_t Decimals); //Mantissa/10^Decimals, the nearest float
    static size_t UTF8_Size(const wchar_t* S, size_t Size);
    static void UTF8_Write(const wchar_t* S, size_t Size, char* Out);
    static void Unicode_Append(std::wstring& Out, const char* S, size_t Size);
    static void UTF8_Surrogates_Replace(std::string& S);
};

static_assert(sizeof(Variant)==8, "A value is a 64-bit word");
static_assert(CHAR_BIT==8 && sizeof(void*)<=8, "A pointer fits in the word");
static_assert((-8LL>>3)==-1LL && (int64s)0xFFFFFFFFFFFFFFF8ULL==-8LL, "Signed integers are in two's complement and their shift to the right keeps the sign");
static_assert(FLT_RADIX==2 && sizeof(float64)==8 && DBL_MANT_DIG==53 && DBL_MAX_EXP==1024 && sizeof(float32)==4 && FLT_MANT_DIG==24, "Floats are the IEEE 754 ones");
#if defined(__STDCPP_DEFAULT_NEW_ALIGNMENT__)
static_assert(__STDCPP_DEFAULT_NEW_ALIGNMENT__>=8, "The tag is in the bits of a pointer which the alignment of the allocations keeps at 0");
#endif

//***************************************************************************
// Tools
//***************************************************************************

//---------------------------------------------------------------------------
inline int Variant::PopCount(int64u v)
{
    #if defined(__GNUC__) || defined(__clang__)
        return __builtin_popcountll(v);
    #else
        //No instruction which old processors do not have
        v=v-((v>>1)&0x5555555555555555ULL);
        v=(v&0x3333333333333333ULL)+((v>>2)&0x3333333333333333ULL);
        return (int)((((v+(v>>4))&0x0F0F0F0F0F0F0F0FULL)*0x0101010101010101ULL)>>56);
    #endif
}

//---------------------------------------------------------------------------
inline void Variant::Mul64(int64u A, int64u B, int64u& Hi, int64u& Lo)
{
    int64u A0=(int32u)A, A1=A>>32, B0=(int32u)B, B1=B>>32;
    int64u P00=A0*B0, P01=A0*B1, P10=A1*B0, P11=A1*B1;
    int64u Middle=(P00>>32)+(int32u)P01+(int32u)P10;
    Lo=(Middle<<32)|(int32u)P00;
    Hi=P11+(P01>>32)+(P10>>32)+(Middle>>32);
}

//---------------------------------------------------------------------------
inline bool Variant::Float_ToDecimal(float64 F, int8u Decimals, int64u& Abs, bool& Negative)
{
    static const int64u Pow10[Decimals_Max+1]=
    {
        1ULL, 10ULL, 100ULL, 1000ULL, 10000ULL, 100000ULL, 1000000ULL, 10000000ULL, 100000000ULL, 1000000000ULL,
        10000000000ULL, 100000000000ULL, 1000000000000ULL, 10000000000000ULL, 100000000000000ULL, 1000000000000000ULL,
    };
    if (Decimals>Decimals_Max)
        return false;

    //F = Mantissa * 2^Exponent
    int64u Bits;
    memcpy(&Bits, &F, sizeof(Bits));
    Negative=(Bits>>63)!=0;
    int Exponent=(int)((Bits>>52)&0x7FF);
    int64u Mantissa=Bits&0x000FFFFFFFFFFFFFULL;
    if (Exponent==0x7FF)
        return false; //Infinite or not a number
    if (Exponent)
        Mantissa|=0x0010000000000000ULL;
    else
        Exponent=1; //Subnormal
    Exponent-=1075;

    //Mantissa * 10^Decimals on 128 bits (it fits in 103 bits), then the binary exponent with the remainder for the rounding
    int64u Hi, Lo;
    Mul64(Mantissa, Pow10[Decimals], Hi, Lo);
    if (Exponent>=0)
    {
        if (Hi || Exponent>=64 || (Exponent && Lo>>(64-Exponent)))
            return false;
        Abs=Lo<<Exponent;
        return true;
    }
    int Shift=-Exponent;
    if (Shift>=128)
    {
        Abs=0; //Less than half a unit
        return true;
    }
    bool IsMore, IsHalf; //Remainder compared to half a unit
    if (Shift<64)
    {
        if (Hi>>Shift)
            return false;
        Abs=(Lo>>Shift)|(Shift?Hi<<(64-Shift):0);
        int64u Remainder=Lo&((1ULL<<Shift)-1);
        int64u Half=1ULL<<(Shift-1);
        IsMore=Remainder>Half;
        IsHalf=Remainder==Half;
    }
    else if (Shift==64)
    {
        Abs=Hi;
        IsMore=Lo>0x8000000000000000ULL;
        IsHalf=Lo==0x8000000000000000ULL;
    }
    else
    {
        Shift-=64;
        Abs=Hi>>Shift;
        int64u Remainder=Hi&((1ULL<<Shift)-1);
        int64u Half=1ULL<<(Shift-1);
        IsMore=Remainder>Half || (Remainder==Half && Lo);
        IsHalf=Remainder==Half && !Lo;
    }
    if (IsMore || (IsHalf && (Abs&1))) //Half to even
    {
        if (Abs==(int64u)-1)
            return false;
        Abs++;
    }
    return true;
}

//---------------------------------------------------------------------------
inline char* Variant::Decimal_Write(char* End, int64u Abs, bool Negative, size_t Decimals)
{
    size_t Count=0;
    do
    {
        *--End=(char)('0'+Abs%10);
        Abs/=10;
        if (++Count==Decimals)
            *--End='.';
    }
    while (Abs || Count<=Decimals);
    if (Negative)
        *--End='-';
    return End;
}

//---------------------------------------------------------------------------
inline char* Variant::Decimal_Write128(char* End, int64u Hi, int64u Lo, bool Negative)
{
    //The value, as 4 words of 32 bits, is divided by 10^9: the rest is 9 digits
    int32u Words[4]={(int32u)(Hi>>32), (int32u)Hi, (int32u)(Lo>>32), (int32u)Lo};
    for (;;)
    {
        int64u Rest=0;
        int32u Left=0;
        for (size_t Pos=0; Pos<4; Pos++)
        {
            int64u Current=(Rest<<32)|Words[Pos];
            Words[Pos]=(int32u)(Current/1000000000);
            Rest=Current%1000000000;
            Left|=Words[Pos];
        }
        if (!Left)
        {
            //The first digits of the text, without zeros on the left
            do
            {
                *--End=(char)('0'+Rest%10);
                Rest/=10;
            }
            while (Rest);
            break;
        }
        for (size_t Digit=0; Digit<9; Digit++)
        {
            *--End=(char)('0'+Rest%10);
            Rest/=10;
        }
    }
    if (Negative)
        *--End='-';
    return End;
}

//---------------------------------------------------------------------------
inline void Variant::Float_Write(std::string& Out, float64 F, int8u Decimals)
{
    //Common case
    int64u Abs;
    bool Negative;
    if (Float_ToDecimal(F, Decimals, Abs, Negative))
    {
        char Buffer[40];
        char* Begin=Decimal_Write(Buffer+sizeof(Buffer), Abs, Negative, Decimals);
        Out.append(Begin, Buffer+sizeof(Buffer)-Begin);
        return;
    }

    //Big numbers, values which are not finite, lot of decimals
    char Small[64];
    std::string Big;
    const char* Text=Small;
    int Size=snprintf(Small, sizeof(Small), "%.*f", (int)Decimals, F);
    if (Size<0)
        return;
    if ((size_t)Size>=sizeof(Small))
    {
        Big.resize((size_t)Size+1);
        snprintf(&Big[0], Big.size(), "%.*f", (int)Decimals, F);
        Text=Big.c_str();
    }
    size_t Integer=0;
    while (Integer<(size_t)Size && (Text[Integer]=='-' || (Text[Integer]>='0' && Text[Integer]<='9')))
        Integer++;
    size_t Fraction_Digits=0;
    while (Fraction_Digits<(size_t)Size-Integer && Text[Size-1-Fraction_Digits]>='0' && Text[Size-1-Fraction_Digits]<='9')
        Fraction_Digits++;
    if (Decimals && Integer && Text[Integer-1]!='-' && Fraction_Digits==Decimals && Integer+Decimals<(size_t)Size)
    {
        //The decimal separator is the one of the C locale of the process, not always a dot
        Out.append(Text, Integer);
        Out+='.';
        Out.append(Text+Size-Decimals, Decimals);
    }
    else
        Out.append(Text, (size_t)Size); //Also the values which are not finite
}

//---------------------------------------------------------------------------
inline bool Variant::Text_ToInt(const char* S, size_t Size, int64u& Abs, bool& Negative)
{
    size_t Pos=0;
    while (Pos<Size && (S[Pos]==' ' || (S[Pos]>='\t' && S[Pos]<='\r')))
        Pos++;
    Negative=false;
    if (Pos<Size && (S[Pos]=='-' || S[Pos]=='+'))
        Negative=S[Pos++]=='-';
    size_t Begin=Pos;
    Abs=0;
    for (; Pos<Size && S[Pos]>='0' && S[Pos]<='9'; Pos++)
    {
        int64u Digit=(int64u)(S[Pos]-'0');
        if (Abs>((int64u)-1-Digit)/10)
            return false; //Too big
        Abs=Abs*10+Digit;
    }
    return Pos!=Begin;
}

//---------------------------------------------------------------------------
template<typename T>
inline T Variant::Text_ToFloat_(const char* S, size_t Size)
{
    static const float64 Pow10[23]=
    {
        1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22,
    };
    const int64u Mantissa_Limit=1ULL<<(sizeof(T)==sizeof(float32)?24:53); //Below it, an integer is exact in this type
    const int Exponent_Limit=sizeof(T)==sizeof(float32)?10:22; //Up to it, a power of 10 is exact in this type

    //Sign, digits, decimals, exponent
    size_t Pos=0;
    while (Pos<Size && (S[Pos]==' ' || (S[Pos]>='\t' && S[Pos]<='\r')))
        Pos++;
    size_t Begin=Pos;
    bool Negative=false;
    if (Pos<Size && (S[Pos]=='-' || S[Pos]=='+'))
        Negative=S[Pos++]=='-';
    int64u Mantissa=0;
    int Exponent=0;
    size_t Digits=0;
    bool IsExact=true; //All the digits are in Mantissa
    for (; Pos<Size && S[Pos]>='0' && S[Pos]<='9'; Pos++, Digits++)
    {
        if (Mantissa<1000000000000000000ULL)
            Mantissa=Mantissa*10+(int64u)(S[Pos]-'0');
        else
        {
            Exponent++;
            IsExact=false;
        }
    }
    if (Pos<Size && S[Pos]=='.')
    {
        Pos++;
        for (; Pos<Size && S[Pos]>='0' && S[Pos]<='9'; Pos++, Digits++)
        {
            if (Mantissa<1000000000000000000ULL)
            {
                Mantissa=Mantissa*10+(int64u)(S[Pos]-'0');
                Exponent--;
            }
            else
                IsExact=false;
        }
    }
    if (!Digits)
        return 0;
    if (Pos<Size && (S[Pos]=='e' || S[Pos]=='E'))
    {
        size_t Exponent_Pos=Pos+1;
        bool Exponent_Negative=false;
        if (Exponent_Pos<Size && (S[Exponent_Pos]=='-' || S[Exponent_Pos]=='+'))
            Exponent_Negative=S[Exponent_Pos++]=='-';
        if (Exponent_Pos>=Size || S[Exponent_Pos]<'0' || S[Exponent_Pos]>'9')
            return 0; //Not a number for the extraction from a stream, which Ztring uses
        int Value=0;
        for (; Exponent_Pos<Size && S[Exponent_Pos]>='0' && S[Exponent_Pos]<='9'; Exponent_Pos++)
            if (Value<100000)
                Value=Value*10+(S[Exponent_Pos]-'0');
        Exponent+=Exponent_Negative?-Value:Value;
        Pos=Exponent_Pos;
    }

    //Exact with one operation when both the mantissa and the power of 10 are exact in this type
    //(not with the 80-bit registers of old 32-bit x86 builds, which round twice)
    #if !defined(FLT_EVAL_METHOD) || FLT_EVAL_METHOD==0
    if (IsExact && Mantissa<Mantissa_Limit && Exponent>=-Exponent_Limit && Exponent<=Exponent_Limit)
    {
        T F=(T)(int64s)Mantissa;
        if (Exponent<0)
            F/=(T)Pow10[-Exponent];
        else
            F*=(T)Pow10[Exponent];
        return Negative?-F:F;
    }
    #endif

    //Other numbers
    #if defined(__cpp_lib_to_chars)
        T F=0;
        const char* First=S+Begin;
        if (*First=='+')
            First++;
        if (std::from_chars(First, S+Pos, F).ec==std::errc())
            return F;
        return 0; //Out of range
    #else
        std::istringstream Stream(std::string(S+Begin, Pos-Begin));
        Stream.imbue(std::locale::classic()); //Not the locale of the process
        T F=0;
        Stream>>F;
        return Stream.fail()?0:F;
    #endif
}

//---------------------------------------------------------------------------
inline float64 Variant::Decimal_ToFloat(int64s Mantissa, size_t Decimals)
{
    static const float64 Pow10[Decimals_Max+1]={1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15};
    int64u Abs=Mantissa<0?0-(int64u)Mantissa:(int64u)Mantissa;
    #if !defined(FLT_EVAL_METHOD) || FLT_EVAL_METHOD==0
    if (Abs<(1ULL<<53) && Decimals<=Decimals_Max)
        return (float64)Mantissa/Pow10[Decimals]; //Both are exact in a float, so the result is the nearest float
    #endif
    char Buffer[48];
    char* Begin=Decimal_Write(Buffer+sizeof(Buffer), Abs, Mantissa<0, Decimals<=Decimals_Max?Decimals:Decimals_Max);
    return Text_ToFloat(Begin, (size_t)(Buffer+sizeof(Buffer)-Begin));
}

//---------------------------------------------------------------------------
inline size_t Variant::UTF8_Size(const wchar_t* S, size_t Size)
{
    typedef std::make_unsigned<wchar_t>::type uchar;
    size_t Size8=0;
    for (size_t Pos=0; Pos<Size; Pos++)
    {
        int32u C=(int32u)(uchar)S[Pos];
        if (C<0x80)
            Size8++;
        else if (C<0x800)
            Size8+=2;
        else if (sizeof(wchar_t)==2 && C>=0xD800 && C<0xDC00 && Pos+1<Size && (uchar)S[Pos+1]>=0xDC00 && (uchar)S[Pos+1]<0xE000)
        {
            Size8+=4;
            Pos++;
        }
        else if (C<0x10000 || C>=0x110000)
            Size8+=3; //Also the replacement character
        else
            Size8+=4;
    }
    return Size8;
}

//---------------------------------------------------------------------------
inline void Variant::UTF8_Write(const wchar_t* S, size_t Size, char* Out)
{
    typedef std::make_unsigned<wchar_t>::type uchar;
    for (size_t Pos=0; Pos<Size; Pos++)
    {
        int32u C=(int32u)(uchar)S[Pos];
        if (C<0x80)
        {
            *Out++=(char)C;
            continue;
        }
        if (sizeof(wchar_t)==2 && C>=0xD800 && C<0xDC00 && Pos+1<Size && (uchar)S[Pos+1]>=0xDC00 && (uchar)S[Pos+1]<0xE000)
        {
            C=0x10000+((C-0xD800)<<10)+((int32u)(uchar)S[Pos+1]-0xDC00);
            Pos++;
        }
        else if (C>=0x110000)
            C=0xFFFD; //Not a character; a lone surrogate is kept
        if (C<0x800)
        {
            *Out++=(char)(0xC0|(C>>6));
            *Out++=(char)(0x80|(C&0x3F));
        }
        else if (C<0x10000)
        {
            *Out++=(char)(0xE0|(C>>12));
            *Out++=(char)(0x80|((C>>6)&0x3F));
            *Out++=(char)(0x80|(C&0x3F));
        }
        else
        {
            *Out++=(char)(0xF0|(C>>18));
            *Out++=(char)(0x80|((C>>12)&0x3F));
            *Out++=(char)(0x80|((C>>6)&0x3F));
            *Out++=(char)(0x80|(C&0x3F));
        }
    }
}

//---------------------------------------------------------------------------
//Lone surrogates (ED A0 80 to ED BF BF) replaced by U+FFFD, also 3 bytes
inline void Variant::UTF8_Surrogates_Replace(std::string& S)
{
    for (size_t Pos=S.find('\xED'); Pos!=std::string::npos && Pos+2<S.size(); Pos=S.find('\xED', Pos+1))
        if ((int8u)S[Pos+1]>=0xA0 && (int8u)S[Pos+1]<0xC0 && ((int8u)S[Pos+2]&0xC0)==0x80)
            S.replace(Pos, 3, "\xEF\xBF\xBD", 3);
}

//---------------------------------------------------------------------------
inline void Variant::Unicode_Append(std::wstring& Out, const char* S, size_t Size)
{
    //ASCII, the most common case: one character per byte (loops without exit, for the vector instructions)
    const int8u* U=(const int8u*)S;
    int8u Merged=0;
    for (size_t Pos=0; Pos<Size; Pos++)
        Merged|=U[Pos];
    if (Merged<0x80 && Size<=64)
    {
        wchar_t Wide[64];
        for (size_t Pos=0; Pos<Size; Pos++)
            Wide[Pos]=(wchar_t)U[Pos];
        Out.append(Wide, Size);
        return;
    }

    //There are never more characters than bytes
    size_t Old=Out.size();
    Out.resize(Old+Size);
    wchar_t* Begin=&Out[0]+Old;
    if (Merged<0x80)
    {
        for (size_t Pos=0; Pos<Size; Pos++)
            Begin[Pos]=(wchar_t)U[Pos];
        return;
    }
    wchar_t* P=Begin;
    for (size_t Pos=0; Pos<Size;)
    {
        int32u C=U[Pos++];
        if (C>=0x80)
        {
            size_t More;
            int32u Min;
            if ((C&0xE0)==0xC0)
            {
                More=1;
                Min=0x80;
                C&=0x1F;
            }
            else if ((C&0xF0)==0xE0)
            {
                More=2;
                Min=0x800;
                C&=0x0F;
            }
            else if ((C&0xF8)==0xF0)
            {
                More=3;
                Min=0x10000;
                C&=0x07;
            }
            else
            {
                More=0;
                Min=(int32u)-1; //Not the first byte of a character
            }
            size_t i=0;
            for (; i<More && Pos+i<Size && (U[Pos+i]&0xC0)==0x80; i++)
                C=(C<<6)|(U[Pos+i]&0x3F);
            if (i<More || C<Min || C>=0x110000)
                C=0xFFFD; //This byte is not valid, the next ones are read again
            else
                Pos+=More;
        }
        if (sizeof(wchar_t)==2 && C>=0x10000)
        {
            C-=0x10000;
            *P++=(wchar_t)(0xD800+(C>>10));
            *P++=(wchar_t)(0xDC00+(C&0x3FF));
        }
        else
            *P++=(wchar_t)C;
    }
    Out.resize(Old+(size_t)(P-Begin));
}

//***************************************************************************
// Creation and destruction
//***************************************************************************

//---------------------------------------------------------------------------
// The value which holds nothing: one for the whole program, without a source file and without C++17
template<typename T>
struct Variant_Static
{
    static const Variant None;
};
template<typename T>
const Variant Variant_Static<T>::None;
inline const Variant& Variant::None()
{
    return Variant_Static<void>::None;
}

//---------------------------------------------------------------------------
inline void Variant::Fail_Size()
{
    #if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)
        throw std::bad_alloc();
    #else
        std::abort(); //Build without exceptions, same as an allocation which fails
    #endif
}

//---------------------------------------------------------------------------
inline void* Variant::Block_New(size_t Size)
{
    void* P=::operator new(Size);
    if ((uintptr_t)P&Tag_Mask)
    {
        //The tag would hide bits of this address
        ::operator delete(P);
        Fail_Size();
    }
    return P;
}

//---------------------------------------------------------------------------
inline void Variant::Copy_Heap()
{
    switch (Tag())
    {
        case Tag_String:
            {
            string_block* B=String_Block();
            if (B->Count!=(int32u)-1)
                B->Count++;
            else
                memcpy(Set_String(B->Size), String_Data(B), B->Size); //Too many users for a count, new block
            }
            break;
        case Tag_List:
            List_Copy();
            break;
        default:
            {
            object_block* B=Object_Block();
            if (B->Kind==Object_Table)
                Table_Copy();
            else if (B->Count!=(int32u)-1)
                B->Count++;
            else
            {
                //Too many users for a count, new block
                int8u Bits_=B->Bits;
                W=Object_New((object)B->Kind, B->Decimals, B+1, Object_Size(B->Kind));
                Object_Block()->Bits=Bits_;
            }
            }
    }
}

//---------------------------------------------------------------------------
inline void Variant::Release()
{
    switch (Tag())
    {
        case Tag_String:
            {
            string_block* B=String_Block();
            if (!--B->Count)
                ::operator delete(B);
            }
            break;
        case Tag_List:
            {
            list_block* B=List_Block();
            if (B)
            {
                Variant* Items=List_Items(B);
                for (size_t Pos=0; Pos<B->Size; Pos++)
                    Items[Pos].~Variant();
                ::operator delete(B);
            }
            }
            break;
        default:
            {
            object_block* B=Object_Block();
            if (B->Kind==Object_Table)
            {
                table_block* T=Table_Block();
                Variant* Items=Table_Items(T);
                for (size_t Pos=0; Pos<T->Count; Pos++)
                    Items[Pos].~Variant();
                ::operator delete(T);
            }
            else if (!--B->Count)
                ::operator delete(B);
            }
    }
}

//---------------------------------------------------------------------------
inline int64u Variant::Object_New(object Kind, int8u Decimals, const void* Content, size_t Size)
{
    object_block* B=(object_block*)Block_New(sizeof(object_block)+Size);
    B->Count=1;
    B->Kind=Kind;
    B->Decimals=Decimals;
    B->Bits=0;
    B->Reserved=0;
    memcpy((void*)(B+1), Content, Size);
    return Word(B, Tag_Object);
}

//---------------------------------------------------------------------------
inline void Variant::Set_Int128(int64u Hi, int64u Lo, bool Signed)
{
    //An integer has one form only, the smallest one
    if (!Hi)
        Set_UInt(Lo);
    else if (Signed && Hi==(int64u)-1 && (Lo>>63))
        Set_Int((int64s)Lo);
    else
    {
        int64u Content[2]={Lo, Hi};
        W=Object_New((!Signed && (Hi>>63))?Object_UInt128:Object_Int128, 0, Content, sizeof(Content));
    }
}

//---------------------------------------------------------------------------
inline Variant Variant::Int128(int64u Hi, int64u Lo, bool Signed, int8u Bits)
{
    Variant v;
    v.Set_Int128(Hi, Lo, Signed);
    v.Bits_Set(Bits);
    return v;
}

//---------------------------------------------------------------------------
inline void Variant::Bits_Set(int8u Bits_)
{
    //For an integer which was just made: its block, if it has one, has no other user
    if (!Bits_)
        return;
    if (Tag()==Tag_Int)
    {
        if (Bits_<=Bits_Max)
        {
            W|=(int64u)Bits_<<3;
            return;
        }
        int64s v=(int64s)W>>Int_Shift;
        W=Object_New(Object_Int64, 0, &v, sizeof(v));
    }
    Object_Block()->Bits=Bits_;
}

//---------------------------------------------------------------------------
inline Variant Variant::Decimal(int64s Mantissa, int8u Decimals)
{
    Variant v;
    if (!Decimals)
        v.Set_Int(Mantissa);
    else if (Decimals<=Decimals_Max && Mantissa>-Decimal_Limit && Mantissa<Decimal_Limit)
        v.W=((int64u)Mantissa<<7)|((int64u)Decimals<<3)|Tag_Decimal;
    else
    {
        //Out of the word, the text is kept
        std::string Text(24+(size_t)Decimals, '0');
        char* End=&Text[0]+Text.size();
        char* Begin=Decimal_Write(End, Mantissa<0?0-(int64u)Mantissa:(int64u)Mantissa, Mantissa<0, Decimals);
        v.Set_Text(Begin, (size_t)(End-Begin));
    }
    return v;
}

//---------------------------------------------------------------------------
inline void Variant::Set_Float(float64 v, int8u AfterComma)
{
    //A negative number rounded to 0 keeps its sign in its text (-0.000), so it is not a decimal number
    int64u Abs;
    bool Negative;
    if (Float_ToDecimal(v, AfterComma, Abs, Negative) && Abs<(int64u)Decimal_Limit && (Abs || !Negative))
    {
        int64s Mantissa=Negative?-(int64s)Abs:(int64s)Abs;
        if (AfterComma)
            W=((int64u)Mantissa<<7)|((int64u)AfterComma<<3)|Tag_Decimal;
        else
            Set_Int(Mantissa);
    }
    else
        W=Object_New(Object_Float, AfterComma, &v, sizeof(v));
}

//---------------------------------------------------------------------------
inline Variant Variant::Fraction(int64s Num, int64u Den, int8u Decimals)
{
    Variant v;
    if (Num>=-0x80000000LL && Num<=0x7FFFFFFFLL && Den<Den_Limit && Decimals<=Decimals_Max)
        v.W=((int64u)(int32u)(int32s)Num<<32)|(Den<<7)|((int64u)Decimals<<3)|Tag_Fraction;
    else
    {
        fraction_content Content={Num, Den};
        v.W=Object_New(Object_Fraction, Decimals, &Content, sizeof(Content));
    }
    return v;
}

//---------------------------------------------------------------------------
inline Variant Variant::Float(float64 v, int8u Decimals)
{
    Variant Result;
    Result.W=Object_New(Object_Float, Decimals, &v, sizeof(v));
    return Result;
}

//---------------------------------------------------------------------------
inline void Variant::Set_Short(const char* S, size_t Size)
{
    //The bytes not used are 0, so two equal short texts are two equal words
    int64u Word_=((int64u)Size<<3)|Tag_Short;
    for (size_t Pos=0; Pos<Size; Pos++)
        Word_|=(int64u)(int8u)S[Pos]<<Short_Shift(Pos);
    W=Word_;
}

//---------------------------------------------------------------------------
inline char* Variant::Set_String(size_t Size)
{
    string_block* B=(string_block*)Block_New(sizeof(string_block)+Size);
    B->Count=1;
    B->Size=(int32u)Size;
    W=Word(B, Tag_String);
    return String_Data(B);
}

//---------------------------------------------------------------------------
inline void Variant::Set_Text(const char* S, size_t Size)
{
    if (!Size)
        W=0;
    else if (Size<=Short_Max)
        Set_Short(S, Size);
    else
    {
        if (Size>String_Max)
            Size=String_Max;
        memcpy(Set_String(Size), S, Size);
    }
}

//---------------------------------------------------------------------------
inline void Variant::Set_Text(const wchar_t* S, size_t Size)
{
    if (!Size)
    {
        W=0;
        return;
    }

    if (Size>String_Max/4)
        Size=String_Max/4;

    //ASCII, the most common case: one byte per character (loops without exit, for the vector instructions)
    typedef std::make_unsigned<wchar_t>::type uchar;
    uchar Merged=0;
    if (Size<=Short_Max)
    {
        int64u Word_=((int64u)Size<<3)|Tag_Short;
        for (size_t Pos=0; Pos<Size; Pos++)
        {
            Merged|=(uchar)S[Pos];
            Word_|=(int64u)(int8u)S[Pos]<<Short_Shift(Pos);
        }
        if (Merged<0x80)
        {
            W=Word_;
            return;
        }
    }
    else
    {
        for (size_t Pos=0; Pos<Size; Pos++)
            Merged|=(uchar)S[Pos];
        if (Merged<0x80)
        {
            char* Out=Set_String(Size);
            for (size_t Pos=0; Pos<Size; Pos++)
                Out[Pos]=(char)S[Pos];
            return;
        }
    }

    char Buffer[Short_Max];
    size_t Size8=UTF8_Size(S, Size);
    if (Size8<=Short_Max)
    {
        UTF8_Write(S, Size, Buffer);
        Set_Short(Buffer, Size8);
    }
    else
        UTF8_Write(S, Size, Set_String(Size8));
}

//---------------------------------------------------------------------------
template<typename C>
inline bool Variant::Set_Number(const C* S, size_t Size)
{
    //Sign, up to 18 digits, dot
    if (!Size || Size>20)
        return false;
    bool Negative=S[0]=='-';
    size_t First=Negative?1:0;
    int64u Abs=0;
    size_t Digits=0;
    size_t Dot=Size;
    for (size_t Pos=First; Pos<Size; Pos++)
    {
        C c=S[Pos];
        if (c>='0' && c<='9')
        {
            Abs=Abs*10+(int64u)(c-'0');
            Digits++;
        }
        else if (c=='.' && Dot==Size && Digits)
            Dot=Pos;
        else
            return false;
    }
    if (!Digits || Digits>18)
        return false;
    if (S[First]=='0' && First+1<Size && S[First+1]!='.')
        return false; //A number has no leading 0
    if (Negative && !Abs)
        return false; //0 has no sign
    int64s Value=Negative?-(int64s)Abs:(int64s)Abs;
    if (Dot==Size)
    {
        Set_Int(Value);
        return true;
    }
    size_t Decimals_=Size-Dot-1;
    if (!Decimals_ || Decimals_>Decimals_Max || Abs>=(int64u)Decimal_Limit)
        return false;
    W=((int64u)Value<<7)|((int64u)Decimals_<<3)|Tag_Decimal;
    return true;
}

//---------------------------------------------------------------------------
inline Variant Variant::List(size_t Capacity)
{
    Variant v;
    v.W=Tag_List;
    if (Capacity)
        v.W=Word(List_New(Capacity), Tag_List);
    return v;
}

//---------------------------------------------------------------------------
inline Variant Variant::Table(size_t Positions, size_t Capacity)
{
    Variant v;
    v.W=Word(Table_New(Positions/64+(Positions%64?1:0), Capacity), Tag_Object);
    return v;
}

//***************************************************************************
// Content
//***************************************************************************

//---------------------------------------------------------------------------
inline Variant::type Variant::Type() const
{
    switch (Tag())
    {
        case Tag_Empty:     return Type_Empty;
        case Tag_Int:       return Type_Int;
        case Tag_Decimal:   return Type_Decimal;
        case Tag_Fraction:  return Type_Fraction;
        case Tag_Short:
        case Tag_String:    return Type_String;
        case Tag_List:      return Type_List;
        default:
            switch (Object_Block()->Kind)
            {
                case Object_Table:      return Type_Table;
                case Object_Float:      return Type_Float;
                case Object_Fraction:   return Type_Fraction;
                default:                return Type_Int;
            }
    }
}

//---------------------------------------------------------------------------
inline const char* Variant::Text_Get(size_t& Size) const
{
    #if defined(MEDIAINFO_VARIANT_LAYOUTCHECK)
    static_assert(Short_IsRight(__builtin_bit_cast(word_bytes, Short_Word(0)), 0), "The bytes of a short text are not where they are read in the memory of the word");
    #endif
    switch (Tag())
    {
        case Tag_Short:
            Size=(size_t)((W>>3)&7);
            return (const char*)&W+Short_Offset();
        case Tag_String:
            Size=String_Block()->Size;
            return String_Data(String_Block());
        default:
            Size=0;
            return NULL;
    }
}

//---------------------------------------------------------------------------
inline bool Variant::Float_Get(float64& v, int8u& Decimals_) const
{
    if (Tag()==Tag_Fraction)
    {
        int64u Den_=(W>>7)&(Den_Limit-1);
        v=Den_?(float64)(int32s)(W>>32)/(float64)Den_:0;
        Decimals_=(int8u)((W>>3)&0xF);
        return true;
    }
    if (Tag()!=Tag_Object)
        return false;
    const object_block* B=Object_Block();
    Decimals_=B->Decimals;
    if (B->Kind==Object_Float)
    {
        memcpy(&v, B+1, sizeof(v));
        return true;
    }
    if (B->Kind==Object_Fraction)
    {
        fraction_content Content;
        memcpy(&Content, B+1, sizeof(Content));
        v=Content.Den?(float64)Content.Num/(float64)Content.Den:0;
        return true;
    }
    return false;
}

//---------------------------------------------------------------------------
// The integer Ztring gives from this text: the integer the text begins with (0 if there is none or if it is out of
// range), 1 more if the text has a dot and decimals from 0.5 (compared as Ztring does, with a 32-bit float most of the time)
inline int64u Variant::Integer_FromText(const char* S, size_t Size, integer Kind)
{
    int64u Abs;
    bool Negative;
    if (!Text_ToInt(S, Size, Abs, Negative))
        return 0;
    int64u I=Negative?0-Abs:Abs;
    switch (Kind)
    {
        case Integer_64s:
            if (Abs>(Negative?0x8000000000000000ULL:0x7FFFFFFFFFFFFFFFULL))
                return 0;
            break;
        case Integer_32u:
            if (Abs>0xFFFFFFFFULL)
                return 0;
            I=(int32u)I;
            break;
        case Integer_32s:
            if (Abs>(Negative?0x80000000ULL:0x7FFFFFFFULL))
                return 0;
            break;
        default:;
    }
    if (!memchr(S, '.', Size))
        return I;
    switch (Kind)
    {
        case Integer_64s:
            {
            float32 F=Text_ToFloat_<float32>(S, Size);
            F-=(float32)(int64s)I;
            return F>0.5f?I+1:I;
            }
        case Integer_32s:
            {
            float64 F=Text_ToFloat_<float64>(S, Size);
            F-=(float64)(int64s)I;
            return F>=0.5?I+1:I;
            }
        default:
            {
            float32 F=Text_ToFloat_<float32>(S, Size);
            F-=(float32)I;
            return F>=0.5f?I+1:I;
            }
    }
}

//---------------------------------------------------------------------------
inline int64u Variant::Integer_Get(integer Kind) const
{
    //Integer, same result as from its text
    if (Tag()==Tag_Int)
    {
        int64s Value=(int64s)W>>Int_Shift;
        switch (Kind)
        {
            case Integer_32u:   return (Value<-0xFFFFFFFFLL || Value>0xFFFFFFFFLL)?0:(int32u)Value;
            case Integer_32s:   return (Value<-0x80000000LL || Value>0x7FFFFFFFLL)?0:(int64u)Value;
            default:            return (int64u)Value;
        }
    }

    //From the text of the value
    size_t Size;
    const char* Text=Text_Get(Size);
    char Buffer[32];
    std::string Big;
    if (!Text)
    {
        if (!IsNumber())
        {
            const Variant* First=Front(); //The text of a list begins with the text of its first item
            return First?First->Integer_Get(Kind):0;
        }
        Size=Number_Get(Buffer, Big);
        Text=Buffer;
        if (Size==(size_t)-1)
        {
            Text=Big.data();
            Size=Big.size();
        }
    }
    return Integer_FromText(Text, Size, Kind);
}

//---------------------------------------------------------------------------
inline float64 Variant::To_float64() const
{
    switch (Tag())
    {
        case Tag_Int:       return (float64)((int64s)W>>Int_Shift);
        case Tag_Decimal:   return Decimal_ToFloat((int64s)W>>7, (size_t)((W>>3)&0xF));
        case Tag_Short:
        case Tag_String:
            {
            size_t Size;
            const char* Text=Text_Get(Size);
            return Text_ToFloat(Text, Size);
            }
        case Tag_Fraction:
        case Tag_Object:
            {
            float64 F;
            int8u Decimals_;
            if (Float_Get(F, Decimals_))
                return F;
            if (IsTable())
                break;
            if (Object_Is128(Object_Block()->Kind))
            {
                //From its text, so rounded once
                char Buffer[32];
                std::string Big;
                Number_Get(Buffer, Big);
                return Text_ToFloat(Big.data(), Big.size());
            }
            return Object_Block()->Kind==Object_UInt64?(float64)Object_Integer():(float64)(int64s)Object_Integer();
            }
        case Tag_List:      break;
        default:            return 0;
    }
    const Variant* First=Front(); //The text of a list begins with the text of its first item
    return First?First->To_float64():0;
}

//---------------------------------------------------------------------------
inline float32 Variant::To_float32() const
{
    switch (Tag())
    {
        case Tag_Int:       return (float32)((int64s)W>>Int_Shift);
        case Tag_Decimal:
            {
            //From the text, to round once
            int64s Value=(int64s)W>>7;
            char Buffer[32];
            char* Begin=Decimal_Write(Buffer+sizeof(Buffer), Value<0?0-(int64u)Value:(int64u)Value, Value<0, (size_t)((W>>3)&0xF));
            return Text_ToFloat_<float32>(Begin, (size_t)(Buffer+sizeof(Buffer)-Begin));
            }
        case Tag_Short:
        case Tag_String:
            {
            size_t Size;
            const char* Text=Text_Get(Size);
            return Text_ToFloat_<float32>(Text, Size);
            }
        case Tag_Object:
            if (Type()==Type_Int)
            {
                //From its text, so rounded once (through a 64-bit float, it would be rounded twice)
                char Buffer[32];
                std::string Big;
                size_t Size=Number_Get(Buffer, Big);
                if (Size==(size_t)-1)
                    return Text_ToFloat_<float32>(Big.data(), Big.size());
                return Text_ToFloat_<float32>(Buffer, Size);
            }
            return (float32)To_float64();
        default:            return (float32)To_float64();
    }
}

//---------------------------------------------------------------------------
inline int64s Variant::Num() const
{
    switch (Tag())
    {
        case Tag_Int:       return (int64s)W>>Int_Shift;
        case Tag_Decimal:   return (int64s)W>>7;
        case Tag_Fraction:  return (int32s)(W>>32);
        case Tag_Object:
            if (Object_Block()->Kind==Object_Fraction)
            {
                fraction_content Content;
                memcpy(&Content, Object_Block()+1, sizeof(Content));
                return Content.Num;
            }
            if (Object_Block()->Kind==Object_Int64)
                return (int64s)Object_Integer();
            return 0;
        default:            return 0;
    }
}

//---------------------------------------------------------------------------
inline int64u Variant::Den() const
{
    switch (Tag())
    {
        case Tag_Int:       return 1;
        case Tag_Decimal:
            {
            int64u Value=1;
            for (int8u Pos=(int8u)((W>>3)&0xF); Pos; Pos--)
                Value*=10;
            return Value;
            }
        case Tag_Fraction:  return (W>>7)&(Den_Limit-1);
        case Tag_Object:
            if (Object_Block()->Kind==Object_Fraction)
            {
                fraction_content Content;
                memcpy(&Content, Object_Block()+1, sizeof(Content));
                return Content.Den;
            }
            return Object_Block()->Kind==Object_Int64?1:0;
        default:            return 0;
    }
}

//---------------------------------------------------------------------------
inline int8u Variant::Decimals() const
{
    switch (Tag())
    {
        case Tag_Decimal:
        case Tag_Fraction:  return (int8u)((W>>3)&0xF);
        case Tag_Object:    return IsTable()?0:Object_Block()->Decimals;
        default:            return 0;
    }
}

//---------------------------------------------------------------------------
inline int8u Variant::Bits() const
{
    switch (Tag())
    {
        case Tag_Int:       return (int8u)((W>>3)&Bits_Max);
        case Tag_Object:    return IsTable()?0:Object_Block()->Bits;
        default:            return 0;
    }
}

//---------------------------------------------------------------------------
inline bool Variant::To_int128(int64u& Hi, int64u& Lo) const
{
    if (Tag()==Tag_Int)
    {
        Lo=(int64u)((int64s)W>>Int_Shift);
        Hi=(Lo>>63)?(int64u)-1:0;
        return true;
    }
    if (Tag()==Tag_Object)
    {
        const object_block* B=Object_Block();
        if (B->Kind==Object_Int64 || B->Kind==Object_UInt64)
        {
            Lo=Object_Integer();
            Hi=(B->Kind==Object_Int64 && (Lo>>63))?(int64u)-1:0;
            return true;
        }
        if (Object_Is128(B->Kind))
        {
            int64u Content[2]; //Low word then high word
            memcpy(Content, B+1, sizeof(Content));
            Lo=Content[0];
            Hi=Content[1];
            return true;
        }
    }
    Lo=0;
    Hi=0;
    return false;
}

//***************************************************************************
// Text
//***************************************************************************

//---------------------------------------------------------------------------
inline size_t Variant::Number_Get(char* Buffer, std::string& Big) const
{
    char* End=Buffer+32;
    char* Begin;
    switch (Tag())
    {
        case Tag_Int:
            {
            int64s Value=(int64s)W>>Int_Shift;
            Begin=Decimal_Write(End, Value<0?0-(int64u)Value:(int64u)Value, Value<0, 0);
            }
            break;
        case Tag_Decimal:
            {
            int64s Value=(int64s)W>>7;
            Begin=Decimal_Write(End, Value<0?0-(int64u)Value:(int64u)Value, Value<0, (size_t)((W>>3)&0xF));
            }
            break;
        default:
            {
            const object_block* B=Tag()==Tag_Object?Object_Block():NULL;
            if (B && B->Kind==Object_UInt64)
                Begin=Decimal_Write(End, Object_Integer(), false, 0);
            else if (B && B->Kind==Object_Int64)
            {
                int64s Value=(int64s)Object_Integer();
                Begin=Decimal_Write(End, Value<0?0-(int64u)Value:(int64u)Value, Value<0, 0);
            }
            else if (B && Object_Is128(B->Kind))
            {
                int64u Content[2]; //Low word then high word
                memcpy(Content, B+1, sizeof(Content));
                bool Negative=B->Kind==Object_Int128 && (Content[1]>>63);
                if (Negative)
                {
                    //Absolute value
                    Content[0]=0-Content[0];
                    Content[1]=~Content[1]+(Content[0]?0:1);
                }
                char Text128[40];
                char* Text128_Begin=Decimal_Write128(Text128+sizeof(Text128), Content[1], Content[0], Negative);
                Big.assign(Text128_Begin, (size_t)(Text128+sizeof(Text128)-Text128_Begin));
                return (size_t)-1;
            }
            else
            {
                float64 F;
                int8u Decimals_;
                if (!Float_Get(F, Decimals_))
                    return 0;
                Float_Write(Big, F, Decimals_);
                return (size_t)-1;
            }
            }
    }
    size_t Size=(size_t)(End-Begin);
    memmove(Buffer, Begin, Size);
    return Size;
}

//---------------------------------------------------------------------------
inline void Variant::Append(std::string& Out) const
{
    size_t Size;
    const char* Text=Text_Get(Size);
    if (Text)
    {
        Out.append(Text, Size);
        return;
    }
    switch (Type())
    {
        case Type_Empty:
            return;
        case Type_List:
        case Type_Table:
            {
            bool IsNext=false;
            ForEach([&](size_t, const Variant& Item)
            {
                if (IsNext)
                    Out.append(" / ", 3);
                IsNext=true;
                Item.Append(Out);
            });
            }
            return;
        default:
            {
            char Buffer[32];
            std::string Big;
            Size=Number_Get(Buffer, Big);
            if (Size==(size_t)-1)
                Out+=Big;
            else
                Out.append(Buffer, Size);
            }
    }
}

//---------------------------------------------------------------------------
inline void Variant::Append(std::wstring& Out) const
{
    size_t Size;
    const char* Text=Text_Get(Size);
    if (Text)
    {
        Unicode_Append(Out, Text, Size);
        return;
    }
    switch (Type())
    {
        case Type_Empty:
            return;
        case Type_List:
        case Type_Table:
            {
            bool IsNext=false;
            ForEach([&](size_t, const Variant& Item)
            {
                if (IsNext)
                    Out.append(L" / ", 3);
                IsNext=true;
                Item.Append(Out);
            });
            }
            return;
        default:
            {
            //A number has only ASCII characters
            char Buffer[32];
            std::string Big;
            Size=Number_Get(Buffer, Big);
            Text=Buffer;
            if (Size==(size_t)-1)
            {
                Text=Big.data();
                Size=Big.size();
            }
            wchar_t Wide[32];
            if (Size<=sizeof(Wide)/sizeof(*Wide))
            {
                for (size_t Pos=0; Pos<Size; Pos++)
                    Wide[Pos]=(wchar_t)Text[Pos];
                Out.append(Wide, Size);
            }
            else
            {
                size_t Old=Out.size();
                Out.resize(Old+Size);
                for (size_t Pos=0; Pos<Size; Pos++)
                    Out[Old+Pos]=(wchar_t)Text[Pos];
            }
            }
    }
}

//***************************************************************************
// Comparison
//***************************************************************************

//---------------------------------------------------------------------------
inline bool Variant::Text_IsEqual(const char* S, size_t Size) const
{
    size_t Text_Size;
    const char* Text=Text_Get(Text_Size);
    if (Text)
        return Text_Size==Size && !memcmp(Text, S, Size);
    if (!W)
        return !Size;
    if (Tag()!=Tag_List && !IsTable())
    {
        //Number
        char Buffer[32];
        std::string Big;
        Text_Size=Number_Get(Buffer, Big);
        if (Text_Size!=(size_t)-1)
            return Text_Size==Size && !memcmp(Buffer, S, Size);
        return Big.size()==Size && !memcmp(Big.data(), S, Size);
    }
    std::string Temp;
    Append(Temp);
    return Temp.size()==Size && !memcmp(Temp.data(), S, Size);
}

//---------------------------------------------------------------------------
inline bool Variant::Text_IsEqual(const wchar_t* S, size_t Size) const
{
    size_t Text_Size;
    const char* Text=Text_Get(Text_Size);
    if (!W)
        return !Size;
    if (Text)
    {
        //ASCII part without conversion
        if (Size>Text_Size)
            return false; //There are never more characters than bytes
        size_t Pos=0;
        for (; Pos<Size && Pos<Text_Size && (int8u)Text[Pos]<0x80; Pos++)
            if ((wchar_t)Text[Pos]!=S[Pos])
                return false;
        if (Pos==Size || Pos==Text_Size)
            return Size==Text_Size;
        std::wstring Temp;
        Unicode_Append(Temp, Text+Pos, Text_Size-Pos);
        return Temp.size()==Size-Pos && !wmemcmp(Temp.data(), S+Pos, Size-Pos);
    }
    if (Tag()!=Tag_List && !IsTable())
    {
        //Number, it has only ASCII characters
        char Buffer[32];
        std::string Big;
        Text_Size=Number_Get(Buffer, Big);
        Text=Buffer;
        if (Text_Size==(size_t)-1)
        {
            Text=Big.data();
            Text_Size=Big.size();
        }
        if (Text_Size!=Size)
            return false;
        for (size_t Pos=0; Pos<Size; Pos++)
            if ((wchar_t)Text[Pos]!=S[Pos])
                return false;
        return true;
    }
    std::wstring Temp;
    Append(Temp);
    return Temp.size()==Size && !wmemcmp(Temp.data(), S, Size);
}

//---------------------------------------------------------------------------
inline bool Variant::operator==(const Variant& v) const
{
    if (W==v.W)
        return true; //Same content in the word or same block
    if (Tag()!=v.Tag() || Tag()==Tag_List)
        return (Tag()==Tag_List || v.Tag()==Tag_List) && List_IsEqual(v);
    switch (Tag())
    {
        case Tag_String:
            return String_Block()->Size==v.String_Block()->Size && !memcmp(String_Data(String_Block()), String_Data(v.String_Block()), String_Block()->Size);
        case Tag_Object:
            {
            const object_block* A=Object_Block();
            const object_block* B=v.Object_Block();
            if (A->Kind!=B->Kind)
                return false;
            if (A->Kind!=Object_Table)
                return A->Decimals==B->Decimals && A->Bits==B->Bits && !memcmp(A+1, B+1, Object_Size(A->Kind));
            const table_block* TA=Table_Block();
            const table_block* TB=v.Table_Block();
            if (TA->Count!=TB->Count || size()!=v.size())
                return false;
            size_t Words=(size()+63)/64;
            for (size_t Pos=0; Pos<Words; Pos++)
                if (Table_Index(TA)[Pos].Bits!=Table_Index(TB)[Pos].Bits)
                    return false;
            for (size_t Pos=0; Pos<TA->Count; Pos++)
                if (!(Table_Items(TA)[Pos]==Table_Items(TB)[Pos]))
                    return false;
            return true;
            }
        default:
            return false; //In the word
    }
}

//---------------------------------------------------------------------------
// At least one of the values is a list. A list is also equal to its text, and to a list of the same values split in another way
inline bool Variant::List_IsEqual(const Variant& v) const
{
    if (IsTable() || v.IsTable())
        return false;
    if (Tag()==v.Tag() && size()==v.size())
    {
        size_t Pos=0;
        for (; Pos<size(); Pos++)
            if (!((*this)[Pos]==v[Pos]))
                break;
        if (Pos==size())
            return true;
    }
    std::string A, B;
    Append(A);
    v.Append(B);
    return A==B;
}

//***************************************************************************
// List
//***************************************************************************

//---------------------------------------------------------------------------
inline Variant::list_block* Variant::List_New(size_t Capacity)
{
    if (Capacity>Items_Max)
        Fail_Size();
    list_block* B=(list_block*)Block_New(sizeof(list_block)+Capacity*sizeof(Variant));
    B->Size=0;
    B->Capacity=(int32u)Capacity;
    return B;
}

//---------------------------------------------------------------------------
// The block of the list with room for this count of items, the value becomes a list if it is not
inline Variant::list_block* Variant::List_Make(size_t Capacity)
{
    if (Tag()!=Tag_List)
    {
        clear();
        W=Tag_List;
    }
    list_block* B=List_Block();
    if (B && Capacity<=B->Capacity)
        return B;
    if (!B && !Capacity)
        return NULL;

    //Items are moved as bytes: a value does not depend on its address
    size_t Capacity_New=B?(size_t)B->Capacity*2:4;
    if (Capacity_New>Items_Max)
        Capacity_New=Items_Max;
    if (Capacity_New<Capacity)
        Capacity_New=Capacity;
    list_block* New=List_New(Capacity_New);
    if (B)
    {
        New->Size=B->Size;
        memcpy((void*)List_Items(New), (const void*)List_Items(B), B->Size*sizeof(Variant));
        ::operator delete(B);
    }
    W=Word(New, Tag_List);
    return New;
}

//---------------------------------------------------------------------------
inline void Variant::List_Copy()
{
    const list_block* Source=List_Block();
    W=Tag_List;
    if (!Source || !Source->Size)
        return;

    //The new list has each item as soon as it is copied, so all is released if a copy fails
    Variant New;
    list_block* B=List_New(Source->Size);
    New.W=Word(B, Tag_List);
    Variant* Items=List_Items(B);
    for (; B->Size<Source->Size; B->Size++)
        new ((void*)(Items+B->Size)) Variant(List_Items(Source)[B->Size]);
    swap(New);
}

//---------------------------------------------------------------------------
inline void Variant::reserve(size_t Capacity)
{
    list_block* B=Tag()==Tag_List?List_Block():NULL;
    if (!B || Capacity>B->Capacity)
    {
        //Exactly this capacity
        size_t Size=B?B->Size:0;
        if (Capacity<Size)
            Capacity=Size;
        if (Tag()!=Tag_List)
        {
            clear();
            W=Tag_List;
        }
        if (!Capacity)
            return;
        list_block* New=List_New(Capacity);
        if (B)
        {
            New->Size=B->Size;
            memcpy((void*)List_Items(New), (const void*)List_Items(B), B->Size*sizeof(Variant));
            ::operator delete(B);
        }
        W=Word(New, Tag_List);
    }
}

//---------------------------------------------------------------------------
inline void Variant::push_back(Variant v)
{
    size_t Size=Tag()==Tag_List && List_Block()?List_Block()->Size:0;
    list_block* B=List_Make(Size+1);
    List_Items(B)[B->Size++].W=v.W;
    v.W=0;
}

//---------------------------------------------------------------------------
inline void Variant::insert(size_t Pos, Variant v)
{
    size_t Size=Tag()==Tag_List && List_Block()?List_Block()->Size:0;
    if (Pos>Size)
        Pos=Size;
    list_block* B=List_Make(Size+1);
    Variant* Items=List_Items(B);
    memmove((void*)(Items+Pos+1), (const void*)(Items+Pos), (Size-Pos)*sizeof(Variant));
    Items[Pos].W=v.W;
    v.W=0;
    B->Size++;
}

//---------------------------------------------------------------------------
inline void Variant::erase(size_t Pos)
{
    list_block* B=Tag()==Tag_List?List_Block():NULL;
    if (!B || Pos>=B->Size)
        return;
    Variant* Items=List_Items(B);
    Items[Pos].~Variant();
    B->Size--;
    memmove((void*)(Items+Pos), (const void*)(Items+Pos+1), (B->Size-Pos)*sizeof(Variant));
}

//---------------------------------------------------------------------------
inline void Variant::resize(size_t Size)
{
    size_t Old=Tag()==Tag_List && List_Block()?List_Block()->Size:0;
    list_block* B=List_Make(Size>Old?Size:Old);
    if (!B)
        return;
    Variant* Items=List_Items(B);
    for (size_t Pos=Size; Pos<Old; Pos++)
        Items[Pos].~Variant();
    if (Size>Old)
        memset((void*)(Items+Old), 0, (Size-Old)*sizeof(Variant)); //The value which holds nothing is the word 0
    B->Size=(int32u)Size;
}

//***************************************************************************
// Table
//***************************************************************************

//---------------------------------------------------------------------------
inline Variant::table_block* Variant::Table_New(size_t Words, size_t Capacity)
{
    if (Words>Words_Max || Capacity>Items_Max)
        Fail_Size();
    table_block* T=(table_block*)Block_New(sizeof(table_block)+Words*sizeof(table_word)+Capacity*sizeof(Variant));
    T->Count=0;
    T->Kind=Object_Table;
    T->Reserved[0]=0;
    T->Reserved[1]=0;
    T->Reserved[2]=0;
    T->Capacity=(int32u)Capacity;
    T->Words=(int32u)Words;
    memset((void*)Table_Index(T), 0, Words*sizeof(table_word));
    return T;
}

//---------------------------------------------------------------------------
// New block with at least this size of index and room for one more item
inline Variant::table_block* Variant::Table_Grow(size_t Words)
{
    table_block* T=Table_Block();
    if (Words<T->Words)
        Words=T->Words;
    size_t Capacity=T->Capacity;
    if (T->Count==T->Capacity)
    {
        Capacity=Capacity?Capacity*2:8;
        if (Capacity>Items_Max && T->Capacity<Items_Max)
            Capacity=Items_Max;
    }
    table_block* New=Table_New(Words, Capacity);
    New->Count=T->Count;
    memcpy((void*)Table_Index(New), (const void*)Table_Index(T), T->Words*sizeof(table_word));
    for (size_t Pos=T->Words; Pos<Words; Pos++)
        Table_Index(New)[Pos].Before=T->Count;
    memcpy((void*)Table_Items(New), (const void*)Table_Items(T), T->Count*sizeof(Variant));
    ::operator delete(T);
    W=Word(New, Tag_Object);
    return New;
}

//---------------------------------------------------------------------------
inline void Variant::Table_Copy()
{
    //Index as it is, room for the items only
    const table_block* Source=Table_Block();
    W=0;

    //The new table has each item as soon as it is copied, so all is released if a copy fails
    Variant New;
    table_block* T=Table_New(Source->Words, Source->Count);
    New.W=Word(T, Tag_Object);
    memcpy((void*)Table_Index(T), (const void*)Table_Index(Source), Source->Words*sizeof(table_word));
    Variant* Items=Table_Items(T);
    for (; T->Count<Source->Count; T->Count++)
        new ((void*)(Items+T->Count)) Variant(Table_Items(Source)[T->Count]);
    swap(New);
}

//---------------------------------------------------------------------------
inline Variant* Variant::Table_Find(size_t Pos) const
{
    const table_block* T=Table_Block();
    size_t Word_Pos=Pos>>6;
    if (Word_Pos>=T->Words)
        return NULL;
    const table_word& Index=Table_Index(T)[Word_Pos];
    int64u Bit=1ULL<<(Pos&63);
    if (!(Index.Bits&Bit))
        return NULL;
    return Table_Items(T)+(size_t)Index.Before+PopCount(Index.Bits&(Bit-1));
}

//---------------------------------------------------------------------------
inline const Variant& Variant::Table_Get(size_t Pos) const
{
    const Variant* Item=Table_Find(Pos);
    return Item?*Item:None();
}

//---------------------------------------------------------------------------
inline Variant& Variant::Table_Ensure(size_t Pos)
{
    Variant* Item=Table_Find(Pos);
    if (Item)
        return *Item;

    //New item, the items after it move as bytes: a value does not depend on its address
    table_block* T=Table_Block();
    size_t Word_Pos=Pos>>6;
    if (Word_Pos>=T->Words || T->Count==T->Capacity)
        T=Table_Grow(Word_Pos+1);
    table_word* Index=Table_Index(T);
    int64u Bit=1ULL<<(Pos&63);
    size_t Rank=(size_t)Index[Word_Pos].Before+PopCount(Index[Word_Pos].Bits&(Bit-1));
    Variant* Items=Table_Items(T);
    memmove((void*)(Items+Rank+1), (const void*)(Items+Rank), (T->Count-Rank)*sizeof(Variant));
    Items[Rank].W=0;
    Index[Word_Pos].Bits|=Bit;
    for (size_t Next=Word_Pos+1; Next<T->Words; Next++)
        Index[Next].Before++;
    T->Count++;
    return Items[Rank];
}

//---------------------------------------------------------------------------
inline void Variant::Table_Clear(size_t Pos)
{
    Variant* Item=Table_Find(Pos);
    if (!Item)
        return;
    table_block* T=Table_Block();
    table_word* Index=Table_Index(T);
    Variant* Items=Table_Items(T);
    size_t Rank=(size_t)(Item-Items);
    Item->~Variant();
    T->Count--;
    memmove((void*)(Items+Rank), (const void*)(Items+Rank+1), (T->Count-Rank)*sizeof(Variant));
    size_t Word_Pos=Pos>>6;
    Index[Word_Pos].Bits&=~(1ULL<<(Pos&63));
    for (size_t Next=Word_Pos+1; Next<T->Words; Next++)
        Index[Next].Before--;
}

//***************************************************************************
// List and table
//***************************************************************************

//---------------------------------------------------------------------------
inline size_t Variant::size() const
{
    if (Tag()==Tag_List)
        return List_Block()?List_Block()->Size:0;
    if (!IsTable())
        return 0;
    const table_block* T=Table_Block();
    for (size_t Word_Pos=T->Words; Word_Pos--;)
    {
        int64u Bits=Table_Index(T)[Word_Pos].Bits;
        if (Bits)
        {
            size_t Last=0;
            while (Bits>>=1)
                Last++;
            return Word_Pos*64+Last+1;
        }
    }
    return 0;
}

//---------------------------------------------------------------------------
inline const Variant* Variant::Front() const
{
    if (Tag()==Tag_List)
    {
        const list_block* B=List_Block();
        for (size_t Pos=0; B && Pos<B->Size; Pos++)
            if (List_Items(B)[Pos].W)
                return List_Items(B)+Pos;
    }
    else if (IsTable())
    {
        const table_block* T=Table_Block();
        for (size_t Pos=0; Pos<T->Count; Pos++)
            if (Table_Items(T)[Pos].W)
                return Table_Items(T)+Pos;
    }
    return NULL;
}

//---------------------------------------------------------------------------
inline size_t Variant::Count() const
{
    if (Tag()==Tag_List)
        return List_Block()?List_Block()->Size:0;
    return IsTable()?Table_Block()->Count:0;
}

//---------------------------------------------------------------------------
inline const Variant& Variant::operator[](size_t Pos) const
{
    if (Tag()==Tag_List)
    {
        const list_block* B=List_Block();
        return B && Pos<B->Size?List_Items(B)[Pos]:None();
    }
    return IsTable()?Table_Get(Pos):None();
}

//---------------------------------------------------------------------------
inline bool Variant::Has(size_t Pos) const
{
    if (!IsTable())
        return !(*this)[Pos].empty();
    const table_block* T=Table_Block();
    size_t Word_Pos=Pos>>6;
    bool Has_Value=Word_Pos<T->Words && ((Table_Index(T)[Word_Pos].Bits>>(Pos&63))&1);
    assert(Has_Value==!Table_Get(Pos).empty()); //A table has no item which holds nothing
    return Has_Value;
}

//---------------------------------------------------------------------------
inline void Variant::Set(size_t Pos, Variant v)
{
    if (v.empty())
        Clear(Pos);
    else
        (*this)(Pos)=std::move(v);
}

//---------------------------------------------------------------------------
inline Variant& Variant::operator()(size_t Pos)
{
    if (Pos==(size_t)-1)
        Fail_Size(); //Not a position
    if (IsTable())
        return Table_Ensure(Pos);
    if (Tag()!=Tag_List || !List_Block() || Pos>=List_Block()->Size)
        resize(Pos+1);
    return List_Items(List_Block())[Pos];
}

//---------------------------------------------------------------------------
inline Variant* Variant::Find(size_t Pos)
{
    if (Tag()==Tag_List)
    {
        list_block* B=List_Block();
        return B && Pos<B->Size && List_Items(B)[Pos].W?List_Items(B)+Pos:NULL;
    }
    return IsTable()?Table_Find(Pos):NULL;
}

//---------------------------------------------------------------------------
inline void Variant::Clear(size_t Pos)
{
    if (Tag()==Tag_List)
    {
        list_block* B=List_Block();
        if (B && Pos<B->Size)
            List_Items(B)[Pos].clear();
    }
    else if (IsTable())
        Table_Clear(Pos);
}

//---------------------------------------------------------------------------
template<typename F>
inline void Variant::ForEach(F&& Function) const
{
    if (Tag()==Tag_List)
    {
        const list_block* B=List_Block();
        for (size_t Pos=0; B && Pos<B->Size; Pos++)
            if (List_Items(B)[Pos].W)
                Function(Pos, List_Items(B)[Pos]);
    }
    else if (IsTable())
    {
        const table_block* T=Table_Block();
        const Variant* Item=Table_Items(T);
        for (size_t Word_Pos=0; Word_Pos<T->Words; Word_Pos++)
            for (int64u Bits=Table_Index(T)[Word_Pos].Bits; Bits; Bits&=Bits-1, Item++)
                if (Item->W)
                    Function(Word_Pos*64+(size_t)PopCount((Bits&(0-Bits))-1), *Item);
    }
}

//---------------------------------------------------------------------------
inline size_t Variant::Memory() const
{
    switch (Tag())
    {
        case Tag_String:
            return sizeof(string_block)+String_Block()->Size;
        case Tag_List:
            {
            const list_block* B=List_Block();
            if (!B)
                return 0;
            size_t Size=sizeof(list_block)+B->Capacity*sizeof(Variant);
            for (size_t Pos=0; Pos<B->Size; Pos++)
                Size+=List_Items(B)[Pos].Memory();
            return Size;
            }
        case Tag_Object:
            {
            if (!IsTable())
                return sizeof(object_block)+Object_Size(Object_Block()->Kind);
            const table_block* T=Table_Block();
            size_t Size=sizeof(table_block)+T->Words*sizeof(table_word)+T->Capacity*sizeof(Variant);
            for (size_t Pos=0; Pos<T->Count; Pos++)
                Size+=Table_Items(T)[Pos].Memory();
            return Size;
            }
        default:
            return 0;
    }
}

} //NameSpace

//---------------------------------------------------------------------------
#undef MEDIAINFO_VARIANT_CPP17
#undef MEDIAINFO_VARIANT_LITTLE
#undef MEDIAINFO_VARIANT_CONSTEXPR
#undef MEDIAINFO_VARIANT_NOINLINE
#undef MEDIAINFO_VARIANT_LAYOUTCHECK
//---------------------------------------------------------------------------

#endif
