/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a zlib-style license that can
 *  be found in the License.txt file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#include "ZenLib/PreComp.h"
#ifdef __BORLANDC__
    #pragma hdrstop
#endif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "ZenLib/Conf_Internal.h"
//---------------------------------------------------------------------------

#include "ZenLib/FileName.h"
//---------------------------------------------------------------------------
#ifdef ZENLIB_USEWX
    #include <wx/file.h>
    #include <wx/filename.h>
    #include <wx/utils.h>
#else //ZENLIB_USEWX
    #ifdef ZENLIB_STANDARD
        #ifdef WINDOWS
        #else
            #include <cstdio>
        #endif
        #include <sys/stat.h>
        #if !defined(WINDOWS)
            #include <unistd.h>
            #include <fcntl.h>
            #include <cerrno>
            #include <cstdlib>
            #include <cstring>
            #include <dirent.h>
            #include <algorithm>
            #ifndef O_DIRECTORY
                #define O_DIRECTORY 0
            #endif
            #ifndef O_CLOEXEC
                #define O_CLOEXEC 0
            #endif
            //openat(), fstatat() and fdopendir(): not before macOS 10.10 (SDK or minimum version of the system)
            #if defined(AT_FDCWD) && defined(AT_SYMLINK_NOFOLLOW) && !(defined(__ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__) && __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__<101000)
                #define ZENLIB_OPENAT
            #endif
            #if defined(LINUX)
                #include <features.h>
                #if defined(__GLIBC__) && defined(__GLIBC_PREREQ)
                    #if __GLIBC_PREREQ(2, 28)
                        #ifndef LINUX_STATX
                            #define LINUX_STATX 1
                         #endif
                        #include <fcntl.h>
                        #include <sys/syscall.h>
                        #include <linux/stat.h>
                    #endif
                #endif
            #endif
        #endif //!defined(WINDOWS)
        #include <fstream>
        using namespace std;
        #ifndef S_ISDIR
            #define S_ISDIR(mode) (((mode)&S_IFMT) == S_IFDIR)
        #endif
        #ifndef S_ISREG
            #define S_ISREG(mode) (((mode)&S_IFMT) == S_IFREG)
        #endif
    #elif defined WINDOWS
        #undef __TEXT
        #include <windows.h>
        #ifdef WINDOWS_UWP
            #include <wrl.h>
            #include <windows.foundation.h>
            #include <windows.storage.h>
            #include <windows.storage.accesscache.h>
            using namespace Microsoft::WRL;
            using namespace Microsoft::WRL::Wrappers;
            using namespace ABI::Windows::Foundation;
            using namespace ABI::Windows::Foundation::Collections;
            using namespace ABI::Windows::Storage;
            using namespace ABI::Windows::Storage::Streams;
            using namespace ABI::Windows::Storage::FileProperties;
        #else //WINDOWS_UWP
            #include <map>
            #ifndef FIND_FIRST_EX_LARGE_FETCH
                #define FIND_FIRST_EX_LARGE_FETCH 0x00000002
            #endif
        #endif //WINDOWS_UWP
    #endif
#endif //ZENLIB_USEWX
#include "ZenLib/OS_Utils.h"
#include "ZenLib/File.h"

//---------------------------------------------------------------------------
#ifdef WINDOWS_UWP
struct WrtFile
{
    ComPtr<IStorageFile> File;
    ComPtr<IRandomAccessStream> Buffer;
};
#endif

//---------------------------------------------------------------------------
namespace ZenLib
{

//---------------------------------------------------------------------------
//Names for the wide functions of Windows, also without Unicode (UTF-8 text), with the extended-length prefix if needed (see FileName_To_Wide())
#if defined(WINDOWS) && !defined(WINDOWS_UWP) && !defined(ZENLIB_USEWX)
    ZENLIB_INTERNAL std::wstring FileName_To_Wide(const Ztring &File_Name, bool Existing); //In OS_Utils.cpp, also the name of the code page of an existing file without Unicode
#endif

//---------------------------------------------------------------------------
//Index of the opened stream storage for the directory test of Size_Get() (0: not tested, 1: not a directory, 2: directory)
#if !defined(ZENLIB_USEWX) && defined(ZENLIB_STANDARD)
    static int File_IsDirectory_Index()
    {
        static const int Index=std::ios_base::xalloc();
        return Index;
    }
#endif

//---------------------------------------------------------------------------
// Debug
#ifdef ZENLIB_DEBUG
    #include <stdio.h>
    #include <windows.h>
    namespace ZenLib_File_Debug
    {
        FILE* F;
        std::string Debug;
        SYSTEMTIME st_In;

        void Debug_Open(bool Out)
        {
            F=fopen("C:\\Temp\\ZenLib_Debug.txt", "a+t");
            Debug.clear();
            SYSTEMTIME st;
            GetLocalTime( &st );

            char Duration[100];
            if (Out)
            {
                FILETIME ft_In;
                if (SystemTimeToFileTime(&st_In, &ft_In))
                {
                    FILETIME ft_Out;
                    if (SystemTimeToFileTime(&st, &ft_Out))
                    {
                        ULARGE_INTEGER UI_In;
                        UI_In.HighPart=ft_In.dwHighDateTime;
                        UI_In.LowPart=ft_In.dwLowDateTime;

                        ULARGE_INTEGER UI_Out;
                        UI_Out.HighPart=ft_Out.dwHighDateTime;
                        UI_Out.LowPart=ft_Out.dwLowDateTime;

                        ULARGE_INTEGER UI_Diff;
                        UI_Diff.QuadPart=UI_Out.QuadPart-UI_In.QuadPart;

                        FILETIME ft_Diff;
                        ft_Diff.dwHighDateTime=UI_Diff.HighPart;
                        ft_Diff.dwLowDateTime=UI_Diff.LowPart;

                        SYSTEMTIME st_Diff;
                        if (FileTimeToSystemTime(&ft_Diff, &st_Diff))
                        {
                            sprintf(Duration, "%02hd:%02hd:%02hd.%03hd", st_Diff.wHour, st_Diff.wMinute, st_Diff.wSecond, st_Diff.wMilliseconds);
                        }
                        else
                            strcpy(Duration, "            ");
                    }
                    else
                        strcpy(Duration, "            ");

                }
                else
                    strcpy(Duration, "            ");
            }
            else
            {
                st_In=st;
                strcpy(Duration, "            ");
            }

            fprintf(F,"                                       %02hd:%02hd:%02hd.%03hd %s", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, Duration);
        }

        void Debug_Close()
        {
            Debug += "\r\n";
            fwrite(Debug.c_str(), Debug.size(), 1, F); \
            fclose(F);
        }
    }
    using namespace ZenLib_File_Debug;

    #define ZENLIB_DEBUG1(_NAME,_TOAPPEND) \
        Debug_Open(false); \
        Debug+=", ";Debug+=_NAME; \
        _TOAPPEND; \
        Debug_Close();

    #define ZENLIB_DEBUG2(_NAME,_TOAPPEND) \
        Debug_Open(true); \
        Debug+=", ";Debug+=_NAME; \
        _TOAPPEND; \
        Debug_Close();
#else // ZENLIB_DEBUG
    #define ZENLIB_DEBUG1(_NAME,_TOAPPEND)
    #define ZENLIB_DEBUG2(_NAME,_TOAPPEND)
#endif // ZENLIB_DEBUG

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File::File()
{
    #ifdef ZENLIB_USEWX
        File_Handle=NULL;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            File_Handle=NULL;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                File_Handle=NULL;
            #else
                File_Handle=INVALID_HANDLE_VALUE;
            #endif
        #endif
    #endif //ZENLIB_USEWX
    Position=(int64u)-1;
    Size=(int64u)-1;
}

File::File(Ztring File_Name, access_t Access)
{
    #ifdef ZENLIB_USEWX
        File_Handle=NULL;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            File_Handle=NULL;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                File_Handle=NULL;
            #else
                File_Handle=INVALID_HANDLE_VALUE;
            #endif
        #endif
    #endif //ZENLIB_USEWX
    Position=(int64u)-1;
    Size=(int64u)-1;
    Open(File_Name, Access);
}

//---------------------------------------------------------------------------
File::~File()
{
    Close();
}

//***************************************************************************
// Open/Close
//***************************************************************************

//---------------------------------------------------------------------------
bool File::Open (const tstring &File_Name_, access_t Access)
{
    Close();

    ZENLIB_DEBUG1(      "File Open",
                        Debug+=", File_Name="; Debug +=Ztring(File_Name_).To_UTF8();)

    File_Name=File_Name_;

    if (File_Name.empty())
        return false;

    #ifdef ZENLIB_USEWX
        File_Handle=(void*)new wxFile();
        if (((wxFile*)File_Handle)->Open(File_Name.c_str(), (wxFile::OpenMode)Access)==0)
        {
            //Sometime the file is locked for few milliseconds, we try again later
            wxMilliSleep(1000);
            if (((wxFile*)File_Handle)->Open(File_Name.c_str(), (wxFile::OpenMode)Access)==0)
                //File is not openable
                return false;
        }
        return true;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            /*
            int access;
            switch (Access)
            {
                case Access_Read         : access=O_BINARY|O_RDONLY          ; break;
                case Access_Write        : access=O_BINARY|O_WRONLY|O_CREAT|O_TRUNC  ; break;
                case Access_Read_Write   : access=O_BINARY|O_RDWR  |O_CREAT  ; break;
                case Access_Write_Append : access=O_BINARY|O_WRONLY|O_CREAT|O_APPEND ; break;
                default                  : access=0                          ;
            }
            File_Handle=open(FileName_To_Native(File_Name).c_str(), access);
            return File_Handle!=-1;
            */
            ios_base::openmode mode;
            switch (Access)
            {
                case Access_Write        : mode=ios_base::binary|ios_base::in|ios_base::out; break;
                case Access_Read_Write   : mode=ios_base::binary|ios_base::in|ios_base::out; break;
                case Access_Write_Append : if (!Exists(File_Name))
                                                mode=ios_base::binary|ios_base::out;
                                           else
                                                mode=ios_base::binary|ios_base::out|ios_base::app;
                                           break;
                default                  : mode = ios_base::binary | ios_base::in;
            }
            File_Handle=new fstream(FileName_To_Native(File_Name).c_str(), mode);
            if (!((fstream*)File_Handle)->is_open())
            {
                delete (fstream*)File_Handle; File_Handle=NULL;
                return false;
            }
            return true;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                File_Handle=new WrtFile();

                FileAccessMode Desired_Mode;
                StorageOpenOptions Share_Mode;
                switch (Access)
                {
                    case Access_Read: Desired_Mode=FileAccessMode_Read; Share_Mode=StorageOpenOptions_AllowReadersAndWriters; break;
                    case Access_Write:
                    case Access_Read_Write:
                    case Access_Write_Append: Desired_Mode=FileAccessMode_ReadWrite; Share_Mode=StorageOpenOptions_AllowReadersAndWriters; break;
                    default: Desired_Mode=FileAccessMode_Read; Share_Mode=StorageOpenOptions_None;
                }

                // Ensure all slashs are converted to backslashs (WinRT file API don't like slashs)
                File_Name.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                if (FAILED(Get_File(WinRT_Name(File_Name).Ref(), ((WrtFile*)File_Handle)->File)))
                {
                    if (Access==Access_Write || Access==Access_Read_Write || Access==Access_Write_Append)
                    {
                        if (!Create(File_Name, false))
                        {
                            ZENLIB_DEBUG2("File Open", Debug += ", returns 0";)
                            return false;
                        }

                        if (Access==Access_Write_Append)
                        {
                            Size_Get();
                            if (FAILED(((WrtFile*)File_Handle)->Buffer->Seek(Size)))
                            {
                                ZENLIB_DEBUG2("File Open", Debug += ", returns 0";)
                                return false;
                            }
                        }

                        return true;
                    }

                    ZENLIB_DEBUG2("File Open", Debug += ", returns 0";)
                    return false;
                }

                //IStorageFile don't provide OpenWithOptionsAsync
                ComPtr<IStorageFile2> File2;
                if (FAILED(((WrtFile*)File_Handle)->File->QueryInterface(IID_PPV_ARGS(&File2))) || !File2)
                {
                    ZENLIB_DEBUG2("File Open", Debug += ", returns 0";)
                    return false;
                }

                ComPtr<IAsyncOperation<IRandomAccessStream*> > Async_Open;
                if (FAILED(File2->OpenWithOptionsAsync(Desired_Mode, Share_Mode, &Async_Open)) ||
                    FAILED(Await(Async_Open)) ||
                    FAILED(Async_Open->GetResults(&((WrtFile*)File_Handle)->Buffer))
                    || !((WrtFile*)File_Handle)->Buffer)
                {
                    ZENLIB_DEBUG2("File Open", Debug += ", returns 0";)
                    return false;
                }

                if (Access==Access_Write_Append)
                {
                    Size_Get();
                    if (FAILED(((WrtFile*)File_Handle)->Buffer->Seek(Size)))
                    {
                        ZENLIB_DEBUG2("File Open", Debug += ", returns 0";)
                        return false;
                    }
                }
            #else
                DWORD dwDesiredAccess, dwShareMode, dwCreationDisposition;
                switch (Access)
                {
                    case Access_Read         : dwDesiredAccess=FILE_READ_DATA; dwShareMode=FILE_SHARE_READ|FILE_SHARE_WRITE; dwCreationDisposition=OPEN_EXISTING;   break;
                    case Access_Write        : dwDesiredAccess=GENERIC_WRITE;   dwShareMode=FILE_SHARE_READ|FILE_SHARE_WRITE; dwCreationDisposition=OPEN_ALWAYS;   break;
                    case Access_Read_Write   : dwDesiredAccess=FILE_READ_DATA|GENERIC_WRITE;   dwShareMode=FILE_SHARE_READ|FILE_SHARE_WRITE; dwCreationDisposition=OPEN_ALWAYS;                    break;
                    case Access_Write_Append : dwDesiredAccess = FILE_APPEND_DATA; dwShareMode = FILE_SHARE_READ | FILE_SHARE_WRITE; dwCreationDisposition = OPEN_ALWAYS; break;
                    default                  : dwDesiredAccess=0;               dwShareMode=0;                                 dwCreationDisposition=0;             break;
                }

                File_Handle=CreateFileW(FileName_To_Wide(File_Name, Access==Access_Read).c_str(), dwDesiredAccess, dwShareMode, NULL, dwCreationDisposition, 0, NULL);
                #if 0 //Disabled
                if (File_Handle==INVALID_HANDLE_VALUE)
                {
                    //Sometimes the file is locked for few milliseconds, we try again later
                    DWORD dw = GetLastError();
                    if (dw!=ERROR_FILE_NOT_FOUND)
                    {
                        /*
                        char lpMsgBuf[1000];
                        FormatMessageA(
                        FORMAT_MESSAGE_FROM_SYSTEM,
                        NULL,
                        dw,
                        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                        lpMsgBuf,
                        1000, NULL );
                        */
                        Sleep(1000);
                        File_Handle=CreateFileW(FileName_To_Wide(File_Name).c_str(), dwDesiredAccess, dwShareMode, NULL, dwCreationDisposition, 0, NULL);
                    }
                }
                #endif //0
                if (File_Handle==INVALID_HANDLE_VALUE)
                {
                    ZENLIB_DEBUG2(      "File Open",
                                        Debug+=", returns 0";)

                    //File is not openable
                    return false;
                }

                ZENLIB_DEBUG2(      "File Open",
                                    Debug+=", returns 1";)

                if (Access == Access_Write_Append)
                    Size_Get();
                else
                    Position = 0;
            #endif
            return true;
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
bool File::Create (const Ztring &File_Name_, bool OverWrite)
{
    Close();

    ZENLIB_DEBUG1(      "File Create",
                        Debug+=", File_Name="; Debug +=Ztring(File_Name_).To_UTF8();)

    File_Name=File_Name_;

    #ifdef ZENLIB_USEWX
        File_Handle=(void*)new wxFile();
        if (((wxFile*)File_Handle)->Create(File_Name.c_str(), OverWrite)==0)
        {
            //Sometime the file is locked for few milliseconds, we try again later
            wxMilliSleep(3000);
            if (((wxFile*)File_Handle)->Create(File_Name.c_str(), OverWrite)==0)
                //File is not openable
                return false;
        }
        return true;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            /*
            int access;
            switch (OverWrite)
            {
                case false        : access=O_BINARY|O_CREAT|O_WRONLY|O_EXCL ; break;
                default           : access=O_BINARY|O_CREAT|O_WRONLY|O_TRUNC; break;
            }
            File_Handle=open(FileName_To_Native(File_Name).c_str(), access);
            return  File_Handle!=-1;
            */
            /*ios_base::openmode mode;

            switch (OverWrite)
            {
                //case false         : mode=          ; break;
                default                  : mode=0                            ; break;
            }*/
            ios_base::openmode access;

            if (!OverWrite && Exists(File_Name))
                return false;

            access=ios_base::binary|ios_base::in|ios_base::out|ios_base::trunc;

            File_Handle=new fstream(FileName_To_Native(File_Name).c_str(), access);
            return ((fstream*)File_Handle)->is_open();
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                File_Handle=new WrtFile();

                FileAccessMode Desired_Mode=FileAccessMode_ReadWrite;
                StorageOpenOptions Share_Mode=StorageOpenOptions_AllowReadersAndWriters;
                CreationCollisionOption Collision_Option=CreationCollisionOption_FailIfExists;
                if (OverWrite)
                    Collision_Option=CreationCollisionOption_ReplaceExisting;

                //Ensure all slashs are converted to backslashs (WinRT file API don't like slashs)
                File_Name.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                //Split file and folder
                tstring Destination_Dir=FileName::Path_Get(File_Name);
                tstring Destination_File=FileName::FullName_Get(File_Name);

                //Open dst folder
                ComPtr<IStorageFolder> Folder;
                if (FAILED(Get_Folder(WinRT_Name(Destination_Dir).Ref(), Folder)))
                    return false;

                //Create file
                ComPtr<IAsyncOperation<StorageFile*> > Async_Create;
                ComPtr<IStorageFile> File;
                if (FAILED(Folder->CreateFileAsync(WinRT_Name(Destination_File).Ref().Get(), Collision_Option, &Async_Create)) ||
                    FAILED(Await(Async_Create)) ||
                    FAILED(Async_Create->GetResults(&((WrtFile*)File_Handle)->File)) ||
                    !((WrtFile*)File_Handle)->File)
                    return false;

                //IStorageFile don't provide OpenWithOptionsAsync
                ComPtr<IStorageFile2> File2;
                if (FAILED(((WrtFile*)File_Handle)->File->QueryInterface(IID_PPV_ARGS(&File2))) || !File2)
                    return false;

                ComPtr<IAsyncOperation<IRandomAccessStream*> > Async_Open_File;
                if (FAILED(File2->OpenWithOptionsAsync(Desired_Mode, Share_Mode, &Async_Open_File)) ||
                    FAILED(Await(Async_Open_File)) ||
                    FAILED(Async_Open_File->GetResults(&((WrtFile*)File_Handle)->Buffer)) ||
                    !((WrtFile*)File_Handle)->Buffer)
                    return false;

                return true;
            #else
                DWORD dwDesiredAccess, dwShareMode, dwCreationDisposition;
                if (OverWrite) {
                    dwDesiredAccess=GENERIC_WRITE;
                    dwCreationDisposition=CREATE_ALWAYS;
                } else {
                    dwDesiredAccess=GENERIC_WRITE;
                    dwCreationDisposition=CREATE_NEW;
                }
                dwShareMode=0;

                File_Handle=CreateFileW(FileName_To_Wide(File_Name).c_str(), dwDesiredAccess, dwShareMode, NULL, dwCreationDisposition, 0, NULL);
                #if 0 //Disabled
                if (File_Handle==INVALID_HANDLE_VALUE)
                {
                    //Sometime the file is locked for few milliseconds, we try again later
                    Sleep(3000);
                    File_Handle=CreateFileW(FileName_To_Wide(File_Name).c_str(), dwDesiredAccess, dwShareMode, NULL, dwCreationDisposition, 0, NULL);
                }
                #endif //0
                if (File_Handle==INVALID_HANDLE_VALUE)
                {
                    ZENLIB_DEBUG2(      "File Create",
                                        Debug+=", returns 0";)

                    //File is not openable
                    return false;
                }

                ZENLIB_DEBUG2(      "File Create",
                                    Debug+=", returns 1";)
            #endif
            return true;
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
void File::Close ()
{
    #ifdef ZENLIB_DEBUG
        bool isOpen=false;
        #ifdef ZENLIB_USEWX
            if (File_Handle!=NULL)
        #else //ZENLIB_USEWX
            #ifdef ZENLIB_STANDARD
                if (File_Handle!=NULL)
            #elif defined WINDOWS
                #ifdef WINDOWS_UWP
                    if (File_Handle)
                #else
                    if (File_Handle!=INVALID_HANDLE_VALUE)
                #endif
            #endif
        #endif //ZENLIB_USEWX
            {
                ZENLIB_DEBUG1(      "File Close",
                                    Debug+=", File_Name="; Debug+=Ztring(File_Name).To_UTF8();)
                isOpen=true;
            }
    #endif

    #ifdef ZENLIB_USEWX
        delete (wxFile*)File_Handle; File_Handle=NULL;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            //close(File_Handle); File_Handle=-1;
            delete (fstream*)File_Handle; File_Handle=NULL;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                delete(WrtFile*)File_Handle; File_Handle=NULL;
            #else
                CloseHandle(File_Handle); File_Handle=INVALID_HANDLE_VALUE;
            #endif
        #endif
    #endif //ZENLIB_USEWX
    Position=(int64u)-1;
    Size=(int64u)-1;

    #ifdef ZENLIB_DEBUG
        if (isOpen)
        {
            ZENLIB_DEBUG2(      "File Close",
                                )
        }
    #endif
}

//***************************************************************************
// Read/Write
//***************************************************************************

//---------------------------------------------------------------------------
size_t File::Read (int8u* Buffer, size_t Buffer_Size_Max)
{
    ZENLIB_DEBUG1("File Read",
        Debug += ", File_Name="; Debug += Ztring(File_Name).To_UTF8(); Debug += ", MaxSize="; Debug += Ztring::ToZtring(Buffer_Size_Max).To_UTF8())

#ifdef ZENLIB_USEWX
        if (File_Handle == NULL)
#else //ZENLIB_USEWX
    #ifdef ZENLIB_STANDARD
        if (File_Handle == NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                boolean Can_Read=FALSE;
                if (!File_Handle || !((WrtFile*)File_Handle)->Buffer || FAILED(((WrtFile*)File_Handle)->Buffer->get_CanRead(&Can_Read)) || !Can_Read)
            #else
                if (File_Handle == INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return 0;

    #ifdef ZENLIB_USEWX
        size_t ByteRead=((wxFile*)File_Handle)->Read(Buffer, Buffer_Size_Max);
        Position+=ByteRead;
        return ByteRead;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            //return read((int)File_Handle, Buffer, Buffer_Size_Max);
            if (Position==(int64u)-1)
                Position_Get();
            if (Size==(int64u)-1)
                Size_Get();
            if (Position!=(int64u)-1 && Position+Buffer_Size_Max>Size)
                Buffer_Size_Max=(size_t)(Size-Position); //We don't want to enable eofbit (impossible to seek after)
            ((fstream*)File_Handle)->read((char*)Buffer, Buffer_Size_Max);
            size_t ByteRead=((fstream*)File_Handle)->gcount();
            Position+=ByteRead;
            return ByteRead;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                ComPtr<IInputStream> Stream;
                if (FAILED(((WrtFile*)File_Handle)->Buffer->QueryInterface(IID_PPV_ARGS(&Stream))) || !Stream)
                    return 0;

                ComPtr<IDataReaderFactory> Reader_Factory;
                if (FAILED(GetActivationFactory(HStringReference(RuntimeClass_Windows_Storage_Streams_DataReader).Get(), &Reader_Factory)) || !Reader_Factory)
                    return 0;

                ComPtr<IDataReader> Reader;
                if (FAILED(Reader_Factory->CreateDataReader(*Stream.GetAddressOf(), &Reader)) || !Reader)
                    return 0;

                UINT32 Readed=0;
                ComPtr<IAsyncOperation<UINT32> > Async_Read;
                if (FAILED(Reader->LoadAsync((UINT32)Buffer_Size_Max, &Async_Read)) ||
                    FAILED(Await(Async_Read)) ||
                    FAILED(Async_Read->GetResults(&Readed)))
                    return 0;

                if (FAILED(Reader->ReadBytes(Readed, (BYTE*)Buffer)))
                    return 0;

                Reader->DetachStream(&Stream);

                return (size_t)Readed;
            #else
                DWORD Buffer_Size;
                if (ReadFile(File_Handle, Buffer, (DWORD)Buffer_Size_Max, &Buffer_Size, NULL))
                {
                    if (Position!=(int64u)-1)
                        Position+=Buffer_Size;

                    ZENLIB_DEBUG2(      "File Read",
                                        Debug+=", new position ";Debug+=Ztring::ToZtring(Position).To_UTF8();;Debug+=", returns ";Debug+=Ztring::ToZtring((int64u)Buffer_Size).To_UTF8();)

                    return Buffer_Size;
                }
                else
                {
                    ZENLIB_DEBUG2(      "File Read",
                                        Debug+=", returns 0";)
                    return 0;
                }
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
size_t File::Write (const int8u* Buffer, size_t Buffer_Size)
{
    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                boolean Can_Write=FALSE;
                if (!File_Handle || !((WrtFile*)File_Handle)->Buffer || FAILED(((WrtFile*)File_Handle)->Buffer->get_CanWrite(&Can_Write)) || !Can_Write)
            #else
                if (File_Handle==INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return 0;

    #ifdef ZENLIB_USEWX
        return ((wxFile*)File_Handle)->Write(Buffer, Buffer_Size);
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            //return write(File_Handle, Buffer, Buffer_Size);
            ((fstream*)File_Handle)->write((char*)Buffer, Buffer_Size);
            if (((fstream*)File_Handle)->bad())
            {
                Position=(int64u)-1;
                return 0;
            }
            else
            {
                if (Position!=(int64u)-1)
                    Position+=Buffer_Size;
                return Buffer_Size;
            }
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                ComPtr<IOutputStream> Stream;
                if (FAILED(((WrtFile*)File_Handle)->Buffer->QueryInterface(IID_PPV_ARGS(&Stream))) || !Stream)
                    return 0;

                ComPtr<IDataWriterFactory> Writer_Factory;
                if (FAILED(GetActivationFactory(HStringReference(RuntimeClass_Windows_Storage_Streams_DataWriter).Get(), &Writer_Factory)) || !Writer_Factory)
                    return 0;

                ComPtr<IDataWriter> Writer;
                if (FAILED(Writer_Factory->CreateDataWriter(*Stream.GetAddressOf(), &Writer)) || !Writer)
                    return 0;

                if (FAILED(Writer->WriteBytes((UINT32)Buffer_Size, (BYTE*)Buffer)))
                    return 0;

                UINT32 Written=0;
                ComPtr<IAsyncOperation<UINT32> > Async_Write;
                if (FAILED(Writer->StoreAsync(&Async_Write)) ||
                    FAILED(Await(Async_Write)) ||
                    FAILED(Async_Write->GetResults(&Written)))
                    return 0;

                Writer->DetachStream(&Stream);

                return (size_t)Written;
            #else
                DWORD Buffer_Size_Written;
                if (WriteFile(File_Handle, Buffer, (DWORD)Buffer_Size, &Buffer_Size_Written, NULL))
                {
                    if (Position!=(int64u)-1)
                        Position+=Buffer_Size_Written;
                    return Buffer_Size_Written;
                }
                else
                {
                    Position=(int64u)-1;
                    return 0;
                }
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
bool File::Truncate (int64u Offset)
{
    if (File_Handle==NULL)
        return false;

    #ifdef ZENLIB_USEWX
        return false; //Not supported
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            #if defined(WINDOWS)
                return false; //Not supported
            #else //defined(WINDOWS)
                //Need to close the file, use truncate, reopen it
                #if !defined(__ANDROID_API__) || __ANDROID_API__ >= 21
                if (Offset==(int64u)-1)
                    Offset=Position_Get();
                Ztring File_Name_Sav=File_Name;
                Close();
                if (truncate(FileName_To_Native(File_Name_Sav).c_str(), Offset))
                    return false;
                if (!Open(File_Name_Sav, Access_Read_Write))
                    return false;
                GoTo(0, FromEnd);
                return true;
                #else
                return false; //Not supported
                #endif
            #endif //!defined(WINDOWS)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                boolean Can_Write=FALSE;
                if (!((WrtFile*)File_Handle)->Buffer || FAILED(((WrtFile*)File_Handle)->Buffer->get_CanWrite(&Can_Write)) || !Can_Write)
                    return false;

                ComPtr<IOutputStream> Stream;
                if (FAILED(((WrtFile*)File_Handle)->Buffer->QueryInterface(IID_PPV_ARGS(&Stream))) || !Stream)
                    return false;

                if (Offset==(int64u)-1)
                {
                    if (FAILED(((WrtFile*)File_Handle)->Buffer->put_Size((UINT64)Position_Get())))
                        return false;
                }
                else
                {
                    if (FAILED(((WrtFile*)File_Handle)->Buffer->put_Size((UINT64)Offset)))
                        return false;
                }

                return true;
            #else
                if(Offset!=(int64u)-1 && Offset!=Position_Get())
                    if (!GoTo(Offset))
                        return false;
                SetEndOfFile(File_Handle);
                return true;
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
size_t File::Write (const Ztring &ToWrite)
{
    std::string AnsiString=ToWrite.To_UTF8();
    return Write((const int8u*)AnsiString.c_str(), AnsiString.size());
}

//***************************************************************************
// Moving
//***************************************************************************

//---------------------------------------------------------------------------
bool File::GoTo (int64s Position_ToMove, move_t MoveMethod)
{
    ZENLIB_DEBUG1(      "File GoTo",
                        Debug+=", File_Name="; Debug+=Ztring(File_Name).To_UTF8(); Debug+="File GoTo: "; Debug +=Ztring(File_Name).To_UTF8(); Debug+=", MoveMethod="; Debug +=Ztring::ToZtring(MoveMethod).To_UTF8(); Debug+=", MaxSize="; Debug +=Ztring::ToZtring(Position_ToMove).To_UTF8())

    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (!File_Handle || !((WrtFile*)File_Handle)->File || !((WrtFile*)File_Handle)->Buffer)
            #else
                if (File_Handle==INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return false;

    Position=(int64u)-1; //Disabling memory
    #ifdef ZENLIB_USEWX
        return ((wxFile*)File_Handle)->Seek(Position, (wxSeekMode)MoveMethod)!=wxInvalidOffset; //move_t and wxSeekMode are same
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            /*
            int fromwhere;
            switch (MoveMethod)
            {
                case FromBegin : fromwhere=SEEK_SET; break;
                case FromCurrent : fromwhere=SEEK_CUR; break;
                case FromEnd : fromwhere=SEEK_END; break;
                default : fromwhere=SEEK_CUR; break;
            }
            return lseek(File_Handle, Position, fromwhere)!=-1;
            */
            ios_base::seekdir dir;
            switch (MoveMethod)
            {
                case FromBegin   : dir=ios_base::beg; break;
                case FromCurrent : dir=ios_base::cur; break;
                case FromEnd     : dir=ios_base::end; break;
                default          : dir=ios_base::beg;
            }
            ((fstream*)File_Handle)->seekg((streamoff)Position_ToMove, dir);
            return !((fstream*)File_Handle)->fail();
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                UINT64 New_Position=0;
                switch (MoveMethod)
                {
                    case FromBegin   : New_Position=Position_ToMove; break;
                    case FromCurrent : New_Position=Position_Get()+Position_ToMove; break;
                    case FromEnd     : New_Position=Size_Get()-Position_ToMove; break;
                    default          : New_Position=Position_ToMove;
                }

                if (FAILED(((WrtFile*)File_Handle)->Buffer->Seek(New_Position)))
                    return false;

                return true;
            #else
                LARGE_INTEGER GoTo;
                GoTo.QuadPart=Position_ToMove;
                BOOL i=SetFilePointerEx(File_Handle, GoTo, NULL, MoveMethod);

                #ifdef ZENLIB_DEBUG
                    LARGE_INTEGER Temp; Temp.QuadPart=0;
                    SetFilePointerEx(File_Handle, Temp, &Temp, FILE_CURRENT);
                    ZENLIB_DEBUG2(      "File GoTo",
                                        Debug+=", new position ";Debug+=Ztring::ToZtring(Temp.QuadPart).To_UTF8();Debug+=", returns ";Debug+=i?'1':'0';)
                #endif //ZENLIB_DEBUG

                return i?true:false;
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
int64u File::Position_Get ()
{
    #ifndef WINDOWS_UWP
        if (Position!=(int64u)-1)
            return Position;
    #endif //WINDOWS_UWP

    ZENLIB_DEBUG1(      "File Position_Get",
                        Debug+=", File_Name="; Debug+=Ztring(File_Name).To_UTF8())

    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (!File_Handle || !((WrtFile*)File_Handle)->File || !((WrtFile*)File_Handle)->Buffer)
            #else
                if (File_Handle == INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return (int64u)-1;

    #ifdef ZENLIB_USEWX
        return (int64u)-1;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            Position=((fstream*)File_Handle)->tellg();
            return Position;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (FAILED(((WrtFile*)File_Handle)->Buffer->get_Position((UINT64*)&Position)))
                    return (int64u)-1;
            #else
                LARGE_INTEGER GoTo; GoTo.QuadPart=0;
                GoTo.LowPart=SetFilePointer(File_Handle, GoTo.LowPart, &GoTo.HighPart, FILE_CURRENT);
                Position=GoTo.QuadPart;

                ZENLIB_DEBUG2(      "File GoTo",
                                    Debug+=", new position ";Debug+=Ztring::ToZtring(GoTo.QuadPart).To_UTF8();Debug+=", returns 1";)
            #endif
            return Position;
        #endif
    #endif //ZENLIB_USEWX
}

//***************************************************************************
// Attributes
//***************************************************************************

//---------------------------------------------------------------------------
int64u File::Size_Get()
{
    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (!File_Handle || !((WrtFile*)File_Handle)->File)
            #else
                if (File_Handle==INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return 0;

    #ifdef ZENLIB_USEWX
        if (wxFileName::DirExists(File_Name.c_str()))
            return 0; //A directory has no size, as on Windows where it can not be opened
        return ((wxFile*)File_Handle)->Length();
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            /*
            int CurrentPos=lseek(File_Handle, 0, SEEK_CUR);
            int64u File_Size;
            File_Size=lseek(File_Handle, 0, SEEK_END);
            lseek(File_Handle, CurrentPos, SEEK_SET);
            */
            //A directory has no size, as with Sizes_Get() and on Windows where it can not be opened: the end of a directory is not a size (e.g. 0x7FFFFFFFFFFFFFFF on ext4)
            long& IsDirectory=((fstream*)File_Handle)->iword(File_IsDirectory_Index()); //Tested once per opened file, a stat() may be a round trip to a server
            if (!IsDirectory)
            {
                struct stat Stat;
                IsDirectory=(!stat(FileName_To_Native(File_Name).c_str(), &Stat) && S_ISDIR(Stat.st_mode))?2:1;
            }
            if (IsDirectory==2)
            {
                Size=0;
                return Size;
            }
            fstream::pos_type CurrentPos=((fstream*)File_Handle)->tellg();
            if (CurrentPos!=(fstream::pos_type)-1)
            {
                ((fstream*)File_Handle)->seekg(0, ios_base::end);
                Size=((fstream*)File_Handle)->tellg();
                ((fstream*)File_Handle)->seekg(CurrentPos);
            }
            else
                Size=(int64u)-1;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                ComPtr<IStorageItem> Item;
                if (FAILED(((WrtFile*)File_Handle)->File->QueryInterface(IID_PPV_ARGS(&Item))) || !Item)
                    return (int64u)-1;

                ComPtr<IAsyncOperation<BasicProperties*> > Async_Properties;
                ComPtr<IBasicProperties> Properties;
                if (FAILED(Item->GetBasicPropertiesAsync(&Async_Properties)) ||
                    FAILED(Await(Async_Properties)) ||
                    FAILED(Async_Properties->GetResults(&Properties)) ||
                    !Properties)
                    return (int64u)-1;

                if (FAILED(Properties->get_Size(&Size)))
                    return (int64u)-1;
            #else
                LARGE_INTEGER x = {0};
                BOOL bRet = ::GetFileSizeEx(File_Handle, &x);
                if (bRet == FALSE)
                    return (int64u)-1;
                Size=x.QuadPart;
            #endif
        #endif
            return Size;
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
Ztring File::Created_Get()
{
    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (!File_Handle || !((WrtFile*)File_Handle)->File)
            #else
                if (File_Handle==INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return Ztring();

    #ifdef ZENLIB_USEWX
        return __T(""); //Not implemented
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            #if defined(LINUX) && defined(LINUX_STATX)
                struct statx Stat;
                int Result=statx(AT_FDCWD, FileName_To_Native(File_Name).c_str(), AT_STATX_SYNC_AS_STAT, STATX_BTIME, &Stat);
                if (Result<0)
                    return __T(""); //Error
                Ztring Time; Time.Date_From_Seconds_1970((int64s)Stat.stx_btime.tv_sec);
                return Time;
            #elif defined MACOS || defined MACOSX
                struct stat Stat;
                int Result=stat(FileName_To_Native(File_Name).c_str(), &Stat);
                if (Result<0)
                    return __T(""); //Error
                Ztring Time; Time.Date_From_Seconds_1970((int64s)Stat.st_birthtime);
                return Time;
            #else
                return __T(""); //Not implemented
            #endif //defined(LINUX) && defined(LINUX_STATX)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                ComPtr<IStorageItem> Item;
                if (FAILED(((WrtFile*)File_Handle)->File->QueryInterface(IID_PPV_ARGS(&Item))) || !Item)
                    return __T("");

                DateTime Time;
                if (FAILED(Item->get_DateCreated(&Time)))
                    return __T("");

                return Ztring().Date_From_Milliseconds_1601((int64u)(Time.UniversalTime/10000));
            #else
                FILETIME TimeFT;
                if (GetFileTime(File_Handle, &TimeFT, NULL, NULL))
                {
                    int64u Time64=0x100000000ULL*TimeFT.dwHighDateTime+TimeFT.dwLowDateTime;
                    Ztring Time; Time.Date_From_Milliseconds_1601(Time64/10000);
                    return Time;
                }
                else
                    return __T(""); //There was a problem
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
#if defined WINDOWS
static Ztring Calc_Time(const FILETIME& TimeFT)
{
    int64u Time64 = 0x100000000ULL * TimeFT.dwHighDateTime + TimeFT.dwLowDateTime;
    TIME_ZONE_INFORMATION Info;
    DWORD Result = GetTimeZoneInformation(&Info);
    if (Result != TIME_ZONE_ID_INVALID)
    {
        Time64 -= ((int64s)Info.Bias) * 60 * 1000 * 1000 * 10;
        if (Result == TIME_ZONE_ID_DAYLIGHT)
            Time64 -= ((int64s)Info.DaylightBias) * 60 * 1000 * 1000 * 10;
        else
            Time64 -= ((int64s)Info.StandardBias) * 60 * 1000 * 1000 * 10;
    }
    Ztring Time; Time.Date_From_Milliseconds_1601(Time64 / 10000);
    Time.FindAndReplace(__T("UTC "), __T(""));
    return Time;
}
#endif
//---------------------------------------------------------------------------
Ztring File::Created_Local_Get()
{
    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (!File_Handle || !((WrtFile*)File_Handle)->File)
            #else
                if (File_Handle==INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return Ztring();

    #ifdef ZENLIB_USEWX
        return __T(""); //Not implemented
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            #if defined(LINUX) && defined(LINUX_STATX)
                struct statx Stat;
                int Result=statx(AT_FDCWD, FileName_To_Native(File_Name).c_str(), AT_STATX_SYNC_AS_STAT, STATX_BTIME, &Stat);
                if (Result<0)
                    return __T(""); //Error
                Ztring Time; Time.Date_From_Seconds_1970_Local(Stat.stx_btime.tv_sec);
                return Time;
            #elif defined MACOS || defined MACOSX
                struct stat Stat;
                int Result=stat(FileName_To_Native(File_Name).c_str(), &Stat);
                if (Result<0)
                    return __T(""); //Error
                Ztring Time; Time.Date_From_Seconds_1970_Local((int64s)Stat.st_birthtime);
                return Time;
            #else
                return __T(""); //Not implemented
            #endif //defined(LINUX) && defined(LINUX_STATX)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                ComPtr<IStorageItem> Item;
                if (FAILED(((WrtFile*)File_Handle)->File->QueryInterface(IID_PPV_ARGS(&Item))) || !Item)
                    return __T("");

                DateTime Time;
                if (FAILED(Item->get_DateCreated(&Time)))
                    return __T("");

                FILETIME File_Time;
                ULARGE_INTEGER Time_Union;
                Time_Union.QuadPart=(ULONGLONG)Time.UniversalTime;
                File_Time.dwHighDateTime=Time_Union.HighPart;
                File_Time.dwLowDateTime=Time_Union.LowPart;

                return Calc_Time(File_Time);
            #else
                FILETIME TimeFT;
                if (GetFileTime(File_Handle, &TimeFT, NULL, NULL))
                {
                    return Calc_Time(TimeFT);
                }
                else
                    return __T(""); //There was a problem
           #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
Ztring File::Modified_Get()
{
    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (!File_Handle || !((WrtFile*)File_Handle)->File)
            #else
                if (File_Handle==INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return Ztring();

    #ifdef ZENLIB_USEWX
        return __T(""); //Not implemented
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            struct stat Stat;
            int Result=stat(FileName_To_Native(File_Name).c_str(), &Stat);
            if (Result<0)
                return __T(""); //Error
            Ztring Time; Time.Date_From_Seconds_1970((int64s)Stat.st_mtime);
            return Time;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                ComPtr<IStorageItem> Item;
                if (FAILED(((WrtFile*)File_Handle)->File->QueryInterface(IID_PPV_ARGS(&Item))) || !Item)
                    return __T("");

                ComPtr<IAsyncOperation<BasicProperties*> > Async_Properties;
                ComPtr<IBasicProperties> Properties;
                if (FAILED(Item->GetBasicPropertiesAsync(&Async_Properties)) ||
                    FAILED(Await(Async_Properties)) ||
                    FAILED(Async_Properties->GetResults(&Properties)) ||
                    !Properties)
                    return __T("");

                DateTime Time;
                if (FAILED(Properties->get_DateModified(&Time)) || Time.UniversalTime==0)
                    return __T("");

                return Ztring().Date_From_Milliseconds_1601((int64u)(Time.UniversalTime/10000));
            #else
                FILETIME TimeFT;
                if (GetFileTime(File_Handle, NULL, NULL, &TimeFT))
                {
                    int64u Time64=0x100000000ULL*TimeFT.dwHighDateTime+TimeFT.dwLowDateTime;
                    Ztring Time; Time.Date_From_Milliseconds_1601(Time64/10000);
                    return Time;
                }
                else
                    return __T(""); //There was a problem
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
Ztring File::Modified_Local_Get()
{
    #ifdef ZENLIB_USEWX
        if (File_Handle==NULL)
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            if (File_Handle==NULL)
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                if (!File_Handle || !((WrtFile*)File_Handle)->File)
            #else
                if (File_Handle==INVALID_HANDLE_VALUE)
            #endif
        #endif
    #endif //ZENLIB_USEWX
        return Ztring();

    #ifdef ZENLIB_USEWX
        return __T(""); //Not implemented
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            struct stat Stat;
            int Result=stat(FileName_To_Native(File_Name).c_str(), &Stat);
            if (Result<0)
                return __T(""); //Error
            Ztring Time; Time.Date_From_Seconds_1970_Local(Stat.st_mtime);
            return Time;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                ComPtr<IStorageItem> Item;
                if (FAILED(((WrtFile*)File_Handle)->File->QueryInterface(IID_PPV_ARGS(&Item))) || !Item)
                    return __T("");

                ComPtr<IAsyncOperation<BasicProperties*> > Async_Properties;
                ComPtr<IBasicProperties> Properties;
                if (FAILED(Item->GetBasicPropertiesAsync(&Async_Properties)) ||
                    FAILED(Await(Async_Properties)) ||
                    FAILED(Async_Properties->GetResults(&Properties)) ||
                    !Properties)
                    return __T("");

                DateTime Time;
                if (FAILED(Properties->get_DateModified(&Time)) || Time.UniversalTime==0)
                    return __T("");

                FILETIME File_Time;
                ULARGE_INTEGER Time_Union;
                Time_Union.QuadPart=(ULONGLONG)Time.UniversalTime;
                File_Time.dwHighDateTime=Time_Union.HighPart;
                File_Time.dwLowDateTime=Time_Union.LowPart;

                return Calc_Time(File_Time);
            #else
                FILETIME TimeFT;
                if (GetFileTime(File_Handle, NULL, NULL, &TimeFT))
                {
                    return Calc_Time(TimeFT);
                }
                else
                    return __T(""); //There was a problem
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
bool File::Opened_Get()
{
    #ifdef ZENLIB_USEWX
        return File_Handle!=NULL;
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            //return File_Handle!=-1;
            return File_Handle!=NULL && ((fstream*)File_Handle)->is_open();
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                return File_Handle && ((WrtFile*)File_Handle)->File && ((WrtFile*)File_Handle)->Buffer;
            #else
                return File_Handle!=INVALID_HANDLE_VALUE;
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
int64u File::Size_Get(const Ztring &File_Name)
{
    File F(File_Name);
    return F.Size_Get();
}

//---------------------------------------------------------------------------
#if !defined(ZENLIB_USEWX) && !defined(ZENLIB_STANDARD) && defined(WINDOWS) && !defined(WINDOWS_UWP)
//File names compared as the file system does, without case
struct File_Name_Less
{
    bool operator()(const std::wstring& A, const std::wstring& B) const
    {
        return CompareStringOrdinal(A.c_str(), (int)A.size(), B.c_str(), (int)B.size(), TRUE)==CSTR_LESS_THAN;
    }
};

//---------------------------------------------------------------------------
//The file of a name not in the listing of its directory surely does not exist. Not for a name Windows or the file system may find under
//another form: non-ASCII (Unicode normalization or case, name in the code page), a trailing dot or space, a device name (e.g. NUL)
static bool Sizes_Get_IsNotFound(const std::wstring& Name)
{
    if (Name.empty() || Name[Name.size()-1]==L'.' || Name[Name.size()-1]==L' ')
        return false;
    for (size_t Pos=0; Pos<Name.size(); Pos++)
        if (Name[Pos]<0x20 || Name[Pos]>=0x7F)
            return false;
    size_t Base_Size=Name.find(L'.');
    if (Base_Size==std::wstring::npos)
        Base_Size=Name.size();
    while (Base_Size && Name[Base_Size-1]==L' ')
        Base_Size--;
    static const wchar_t* const Devices[]={L"CON", L"PRN", L"AUX", L"NUL", L"CONIN$", L"CONOUT$", L"COM", L"LPT"};
    for (size_t Pos=0; Pos<sizeof(Devices)/sizeof(*Devices); Pos++)
    {
        size_t Device_Size=wcslen(Devices[Pos]);
        if (Pos>=6) //COM and LPT with a digit
        {
            if (Base_Size!=Device_Size+1 || Name[Device_Size]<L'0' || Name[Device_Size]>L'9')
                continue;
        }
        else if (Base_Size!=Device_Size)
            continue;
        if (CompareStringOrdinal(Name.c_str(), (int)Device_Size, Devices[Pos], (int)Device_Size, TRUE)==CSTR_EQUAL)
            return false;
    }
    return true;
}
#endif

#if !defined(ZENLIB_USEWX) && defined(ZENLIB_STANDARD) && !defined(WINDOWS) && defined(ZENLIB_OPENAT)
//---------------------------------------------------------------------------
//ASCII lower case of a name
static std::string Sizes_Get_Lower(const std::string& Name)
{
    std::string Lower(Name);
    for (size_t Pos=0; Pos<Lower.size(); Pos++)
        if (Lower[Pos]>='A' && Lower[Pos]<='Z')
            Lower[Pos]+='a'-'A';
    return Lower;
}

//---------------------------------------------------------------------------
//The file of a name in the directory surely does not exist as it is not in the sorted listing of the directory (only ASCII names, as a file
//system may find a name under another form with Unicode normalization or case folding). Not for a name the file system may find under another
//form: non-ASCII, characters mapped by some file systems (e.g. CIFS, WSL drives), a short name with a tilde (FAT, NTFS), a trailing dot or space
//(removed by Windows file systems), a sub-directory; the case of the names is ignored if the directory ignores it
static bool Sizes_Get_IsNotListed(int Directory, const std::vector<std::string>& Listed, std::vector<std::string>& Listed_Lower, int& Listed_Case, const char* Name)
{
    size_t Name_Size=strlen(Name);
    if (!Name_Size || Name[Name_Size-1]=='.' || Name[Name_Size-1]==' ')
        return false;
    for (size_t Pos=0; Pos<Name_Size; Pos++)
    {
        unsigned char Value=(unsigned char)Name[Pos];
        if (Value<0x20 || Value>=0x7F || strchr("/\\:*?\"<>|~", Value))
            return false;
    }
    if (std::binary_search(Listed.begin(), Listed.end(), std::string(Name, Name_Size)))
        return false;

    //Case of the names in the directory, from a listed name with its letters in the other case
    if (Listed_Case==-1)
    {
        Listed_Case=2;
        for (size_t Pos=0; Pos<Listed.size(); Pos++)
        {
            std::string Other(Listed[Pos]);
            bool HasLetter=false;
            for (size_t Pos2=0; Pos2<Other.size(); Pos2++)
            {
                if (Other[Pos2]>='a' && Other[Pos2]<='z')
                {
                    Other[Pos2]-='a'-'A';
                    HasLetter=true;
                }
                else if (Other[Pos2]>='A' && Other[Pos2]<='Z')
                {
                    Other[Pos2]+='a'-'A';
                    HasLetter=true;
                }
            }
            if (!HasLetter || std::binary_search(Listed.begin(), Listed.end(), Other))
                continue;
            struct stat Stat;
            if (!fstatat(Directory, Other.c_str(), &Stat, AT_SYMLINK_NOFOLLOW))
                Listed_Case=1;
            else if (errno==ENOENT)
            {
                if (fstatat(Directory, Listed[Pos].c_str(), &Stat, AT_SYMLINK_NOFOLLOW))
                    continue; //Listed name not found anymore (e.g. deleted after the listing), not a test of the case
                Listed_Case=0;
            }
            break;
        }
        if (Listed_Case==1)
        {
            Listed_Lower.reserve(Listed.size());
            for (size_t Pos=0; Pos<Listed.size(); Pos++)
                Listed_Lower.push_back(Sizes_Get_Lower(Listed[Pos]));
            std::sort(Listed_Lower.begin(), Listed_Lower.end());
        }
    }
    switch (Listed_Case)
    {
        case 0 : return true;
        case 1 : return !std::binary_search(Listed_Lower.begin(), Listed_Lower.end(), Sizes_Get_Lower(std::string(Name, Name_Size)));
        default: return false;
    }
}
#endif

//---------------------------------------------------------------------------
std::vector<int64u> File::Sizes_Get(const std::vector<Ztring> &File_Names, std::vector<bool>* NotFound)
{
    std::vector<int64u> Sizes;
    if (NotFound)
        NotFound->assign(File_Names.size(), false);
    if (File_Names.empty())
        return Sizes;
    Sizes.reserve(File_Names.size());

    #if !defined(ZENLIB_USEWX) && !defined(ZENLIB_STANDARD) && defined(WINDOWS) && !defined(WINDOWS_UWP)
        //Sizes from one listing of the directory, much quicker than opening each file (metadata of each file read from the disk or network)
        std::vector<std::wstring> Names;
        Names.reserve(File_Names.size());
        for (size_t Pos=0; Pos<File_Names.size(); Pos++)
            Names.push_back(FileName_To_Wide(File_Names[Pos]));
        const std::wstring& First=Names[0];
        size_t Name_Pos=First.find_last_of(L"\\/");
        Name_Pos=(Name_Pos==std::wstring::npos)?0:(Name_Pos+1);

        //Names in the listing as Windows opens them, without trailing dots and spaces (e.g. "frame0002." for files without extension) except
        //with the \\?\ prefix; names maybe not in the listing (another directory, stream name, drive-relative "C:name", short 8.3 name) use Size_Get()
        bool Name_Trim=First.compare(0, 4, L"\\\\?\\")!=0;
        std::vector<std::wstring> Names_Listed(Names.size()); //Empty if not in the listing
        const std::wstring* Name_Begin=NULL; //Common beginning of the names (numbers may have no leading zeroes), only files beginning with it are listed
        size_t Name_Begin_Size=0;
        for (size_t Pos=0; Pos<Names.size(); Pos++)
        {
            const std::wstring& Name=Names[Pos];
            if (Name.size()<=Name_Pos || Name.compare(0, Name_Pos, First, 0, Name_Pos) || Name.find_first_of(L"\\/:~", Name_Pos)!=std::wstring::npos)
                continue;
            std::wstring& Name_Listed=Names_Listed[Pos];
            Name_Listed=Name.substr(Name_Pos);
            if (Name_Trim)
            {
                size_t Name_Listed_Last=Name_Listed.find_last_not_of(L". ");
                Name_Listed.erase(Name_Listed_Last==std::wstring::npos?0:(Name_Listed_Last+1));
            }
            if (Name_Listed.empty())
                continue;
            if (!Name_Begin)
            {
                Name_Begin=&Name_Listed;
                Name_Begin_Size=Name_Listed.size();
            }
            else
            {
                size_t Size=0;
                while (Size<Name_Begin_Size && Size<Name_Listed.size() && (*Name_Begin)[Size]==Name_Listed[Size])
                    Size++;
                Name_Begin_Size=Size;
            }
        }
        #ifndef UNICODE
            if (Name_Begin && FileName_To_Wide_Existing(File_Names[0])!=First)
                Name_Begin=NULL; //Name in the code page, not as UTF-8 text
        #endif //UNICODE
        if (Name_Begin)
        {
            WIN32_FIND_DATAW FindFileData;
            HANDLE hFind=FindFirstFileExW((First.substr(0, Name_Pos)+Name_Begin->substr(0, Name_Begin_Size)+L'*').c_str(), FindExInfoBasic, &FindFileData, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
            std::map<std::wstring, int64u, File_Name_Less> Listed;
            bool Listed_IsComplete;
            if (hFind!=INVALID_HANDLE_VALUE)
            {
                do
                {
                    size_t Listed_Size=wcslen(FindFileData.cFileName);
                    if (Listed_Size>=Name_Begin_Size && CompareStringOrdinal(FindFileData.cFileName, (int)Name_Begin_Size, Name_Begin->c_str(), (int)Name_Begin_Size, TRUE)==CSTR_EQUAL) //The pattern may also match short (8.3) names
                        Listed.insert(std::make_pair(std::wstring(FindFileData.cFileName, Listed_Size), (((int64u)FindFileData.nFileSizeHigh)<<32)|FindFileData.nFileSizeLow));
                }
                while (FindNextFileW(hFind, &FindFileData));
                Listed_IsComplete=GetLastError()==ERROR_NO_MORE_FILES;
                FindClose(hFind);
            }
            else
                Listed_IsComplete=GetLastError()==ERROR_FILE_NOT_FOUND; //No file beginning with the names, in an existing directory
            if (Listed_IsComplete)
            {
                for (size_t Pos=0; Pos<Names.size(); Pos++)
                {
                    if (Names_Listed[Pos].empty())
                    {
                        Sizes.push_back(Size_Get(File_Names[Pos]));
                        continue;
                    }
                    std::map<std::wstring, int64u, File_Name_Less>::iterator Item=Listed.find(Names_Listed[Pos]);
                    if (Item==Listed.end())
                    {
                        Sizes.push_back(0);
                        if (NotFound)
                            (*NotFound)[Pos]=Sizes_Get_IsNotFound(Names[Pos].substr(Name_Pos));
                    }
                    else
                        Sizes.push_back(Item->second);
                }
                return Sizes;
            }
        }
    #elif !defined(ZENLIB_USEWX) && defined(ZENLIB_STANDARD) && !defined(WINDOWS)
        #ifdef ZENLIB_OPENAT
        //Status of each file from its name relative to the directory opened once, quicker than from the full path (parsed again for each file)
        std::string First=FileName_To_Native(File_Names[0]);
        size_t Name_Pos=First.rfind('/');
        Name_Pos=(Name_Pos==std::string::npos)?0:(Name_Pos+1);
        int Directory=open(Name_Pos?First.substr(0, Name_Pos).c_str():".", O_RDONLY|O_DIRECTORY|O_CLOEXEC);

        //With many files (e.g. a sequence with missing files), names from one listing of the directory: no status for a name not listed, a call
        //per name being slow on some file systems (network, WSL drives); the listing is dropped if the directory has many more names or a
        //non-ASCII name
        std::vector<std::string> Listed;
        std::vector<std::string> Listed_Lower; //ASCII lower case, for a directory where the case is ignored
        bool Listed_IsValid=false;
        int  Listed_Case=-1; //0: case taken into account, 1: case ignored, 2: unknown
        if (Directory!=-1 && File_Names.size()>=32)
        {
            int Directory_Listed=openat(Directory, ".", O_RDONLY|O_DIRECTORY|O_CLOEXEC); //fdopendir() takes the descriptor
            DIR* Dir=Directory_Listed!=-1?fdopendir(Directory_Listed):NULL;
            if (Dir)
            {
                size_t Listed_Max=File_Names.size()*4+64;
                Listed_IsValid=true;
                for (;;)
                {
                    errno=0;
                    struct dirent* Entry=readdir(Dir);
                    if (!Entry)
                    {
                        if (errno)
                            Listed_IsValid=false;
                        break;
                    }
                    if (Listed.size()>=Listed_Max)
                    {
                        Listed_IsValid=false;
                        break;
                    }
                    const char* Name=Entry->d_name;
                    while (*Name && (unsigned char)*Name<0x80)
                        Name++;
                    if (*Name)
                    {
                        Listed_IsValid=false; //A non-ASCII name may be found under an ASCII name (Unicode normalization or case folding)
                        break;
                    }
                    Listed.push_back(Entry->d_name);
                }
                closedir(Dir);
                if (Listed_IsValid)
                    std::sort(Listed.begin(), Listed.end());
                else
                    Listed.clear();
            }
            else if (Directory_Listed!=-1)
                close(Directory_Listed);
        }
        #endif //ZENLIB_OPENAT

        for (size_t Pos=0; Pos<File_Names.size(); Pos++)
        {
            struct stat Stat;
            int Result;
            #ifdef ZENLIB_OPENAT
            std::string Name=Pos?FileName_To_Native(File_Names[Pos]):First;
            if (Directory!=-1 && Name.size()>Name_Pos && Name[Name_Pos]!='/' && !Name.compare(0, Name_Pos, First, 0, Name_Pos))
            {
                if (Listed_IsValid && Sizes_Get_IsNotListed(Directory, Listed, Listed_Lower, Listed_Case, Name.c_str()+Name_Pos))
                {
                    Sizes.push_back(0);
                    if (NotFound)
                        (*NotFound)[Pos]=true;
                    continue;
                }
                Result=fstatat(Directory, Name.c_str()+Name_Pos, &Stat, 0);
            }
            else
                Result=stat(Name.c_str(), &Stat);
            #else //ZENLIB_OPENAT
            Result=stat(FileName_To_Native(File_Names[Pos]).c_str(), &Stat);
            #endif //ZENLIB_OPENAT
            if (Result && errno==EOVERFLOW)
                Sizes.push_back(Size_Get(File_Names[Pos])); //Status not representable (e.g. 32-bit time or size), size from the file
            else
            {
                if (NotFound && Result && (errno==ENOENT || errno==ENOTDIR))
                    (*NotFound)[Pos]=true;
                Sizes.push_back((!Result && S_ISREG(Stat.st_mode))?((int64u)Stat.st_size):0);
            }
        }
        #ifdef ZENLIB_OPENAT
        if (Directory!=-1)
            close(Directory);
        #endif //ZENLIB_OPENAT
        return Sizes;
    #endif

    //Size from each file
    for (size_t Pos=0; Pos<File_Names.size(); Pos++)
        Sizes.push_back(Size_Get(File_Names[Pos]));
    return Sizes;
}

//---------------------------------------------------------------------------
Ztring File::Created_Get(const Ztring &File_Name)
{
    File F(File_Name);
    return F.Created_Get();
}

//---------------------------------------------------------------------------
Ztring File::Modified_Get(const Ztring &File_Name)
{
    File F(File_Name);
    return F.Modified_Get();
}

//---------------------------------------------------------------------------
bool File::Exists(const Ztring &File_Name)
{
    ZENLIB_DEBUG1(      "File Exists",
                        Debug+=", File_Name="; Debug+=Ztring(File_Name).To_UTF8())

    if (File_Name.empty())
        return false;

    #ifdef ZENLIB_USEWX
        wxFileName FN(File_Name.c_str());
        return FN.FileExists();
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            #if defined WINDOWS
                if (File_Name.find(__T('*'))!=std::string::npos || (File_Name.find(__T("\\\\?\\"))!=0 && File_Name.find(__T('?'))!=std::string::npos) || (File_Name.find(__T("\\\\?\\"))==0 && File_Name.find(__T('?'), 4)!=std::string::npos))
                    return false;
            #endif //defined WINDOWS
            struct stat buffer;
            int         status;
            status=stat(FileName_To_Native(File_Name).c_str(), &buffer);
            return status==0 && S_ISREG(buffer.st_mode);
        #elif defined WINDOWS
            if (File_Name.find(__T('*'))!=std::string::npos || (File_Name.find(__T("\\\\?\\"))!=0 && File_Name.find(__T('?'))!=std::string::npos) || (File_Name.find(__T("\\\\?\\"))==0 && File_Name.find(__T('?'), 4)!=std::string::npos))
                return false;
            #ifdef WINDOWS_UWP
                //Ensure all slashs are converted to backslashs (WinRT file API don't like slashs)
                Ztring File_Name_=File_Name;
                File_Name_.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                //Try to access file directly
                ComPtr<IStorageFile> File;
                if (SUCCEEDED(Get_File(WinRT_Name(File_Name_).Ref(), File)))
                    return true;

                //Try directory access methods
                tstring Dir_=FileName::Path_Get(File_Name_);
                tstring File_=FileName::FullName_Get(File_Name_);

                ComPtr<IStorageFolder> Folder;
                if (FAILED(Get_Folder(WinRT_Name(Dir_).Ref(), Folder)))
                    return false;

                //IStorageFolder don't provide TryGetItemAsync
                ComPtr<IStorageFolder2> Folder2;
                if (FAILED(Folder->QueryInterface(IID_PPV_ARGS(&Folder2))) || !Folder2)
                    return false;

                ComPtr<IAsyncOperation<IStorageItem*> > Async_GetItem;
                ComPtr<IStorageItem> Item;
                ComPtr<IStorageFile> AsFile;
                if (SUCCEEDED(Folder2->TryGetItemAsync(WinRT_Name(File_).Ref().Get(), &Async_GetItem)) &&
                    SUCCEEDED(Await(Async_GetItem)) &&
                    SUCCEEDED(Async_GetItem->GetResults(&Item)) &&
                    Item &&
                    SUCCEEDED(Item.As(&AsFile)))
                    return true;

                return false;
            #else
                DWORD FileAttributes=GetFileAttributesW(FileName_To_Wide(File_Name, true).c_str());

                ZENLIB_DEBUG2(      "File Exists",
                                    Debug+=", File_Name="; Debug+=Ztring::ToZtring(((FileAttributes!=INVALID_FILE_ATTRIBUTES) && !(FileAttributes&FILE_ATTRIBUTE_DIRECTORY))?1:0).To_UTF8())

                return ((FileAttributes!=INVALID_FILE_ATTRIBUTES) && !(FileAttributes&FILE_ATTRIBUTE_DIRECTORY));
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
Ztring File::RealName_Get(const Ztring &File_Name)
{
    if (File_Name.empty())
        return Ztring();

    #ifndef ZENLIB_USEWX
        #if defined(WINDOWS)
            #if !defined(ZENLIB_STANDARD) && !defined(WINDOWS_UWP)
                HANDLE Handle=CreateFileW(FileName_To_Wide(File_Name, true).c_str(), 0, FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL); //Also a directory
                if (Handle!=INVALID_HANDLE_VALUE)
                {
                    std::wstring Real(MAX_PATH, L'\0');
                    DWORD Size=GetFinalPathNameByHandleW(Handle, &Real[0], (DWORD)Real.size(), 0);
                    if (Size>Real.size())
                    {
                        Real.resize(Size);
                        Size=GetFinalPathNameByHandleW(Handle, &Real[0], Size, 0);
                    }
                    CloseHandle(Handle);
                    if (Size && Size<Real.size())
                    {
                        //Without the extended-length prefix, added to the long names when they are used (see FileName_To_Wide())
                        Real.resize(Size);
                        if (!Real.compare(0, 8, L"\\\\?\\UNC\\"))
                            Real.erase(2, 6);
                        else if (!Real.compare(0, 4, L"\\\\?\\"))
                            Real.erase(0, 4);
                        return Ztring().From_Unicode(Real);
                    }
                }
            #endif
        #else
            char* Real=realpath(FileName_To_Native(File_Name).c_str(), NULL);
            if (Real)
            {
                Ztring ToReturn=FileName_From_Native(Real);
                free(Real);
                return ToReturn;
            }
        #endif
    #endif //ZENLIB_USEWX
    return FileName::Absolute_Get(File_Name);
}

//---------------------------------------------------------------------------
bool File::Copy(const Ztring &Source, const Ztring &Destination, bool OverWrite)
{
    #ifdef ZENLIB_USEWX
        return wxCopyFile(Source.c_str(), Destination.c_str(), OverWrite);
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            (void)Source;
            (void)Destination;
            (void)OverWrite;
            return false;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                NameCollisionOption Collision_Option=NameCollisionOption_FailIfExists;
                if (OverWrite)
                    Collision_Option=NameCollisionOption_ReplaceExisting;

                //Ensure all slashs are converted to backslashs (WinRT file API don't like slashs)
                Ztring Source_=Source;
                Source_.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                Ztring Destination_=Destination;
                Destination_.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                //Split destination file and folder
                tstring Destination_Dir=FileName::Path_Get(Destination_);
                tstring Destination_File=FileName::FullName_Get(Destination_);

                //Open src file
                ComPtr<IStorageFile> File;
                if (FAILED(Get_File(WinRT_Name(Source_).Ref(), File)))
                    return false;

                //Open dst folder
                ComPtr<IStorageFolder> Folder;
                if (FAILED(Get_Folder(WinRT_Name(Destination_Dir).Ref(), Folder)))
                    return false;

                //Copy file
                ComPtr<IAsyncOperation<StorageFile*> > Async_Copy;
                ComPtr<IStorageFile> New_File;
                if (FAILED(File->CopyOverload(*Folder.GetAddressOf(), WinRT_Name(Destination_File).Ref().Get(), Collision_Option, &Async_Copy)) ||
                    FAILED(Await(Async_Copy)) ||
                    FAILED(Async_Copy->GetResults(&New_File)) ||
                    !New_File)
                    return false;

                return true;
            #else
                return CopyFileW(FileName_To_Wide(Source).c_str(), FileName_To_Wide(Destination).c_str(), !OverWrite)!=0;
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
bool File::Move(const Ztring &Source, const Ztring &Destination, bool OverWrite)
{
    if (OverWrite && Exists(Source))
        Delete(Destination);
    #ifdef ZENLIB_USEWX
        if (OverWrite && Exists(Destination))
            wxRemoveFile(Destination.c_str());
        return wxRenameFile(Source.c_str(), Destination.c_str());
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            return !std::rename(FileName_To_Native(Source).c_str(), FileName_To_Native(Destination).c_str());
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                NameCollisionOption Collision_Option=NameCollisionOption_FailIfExists;
                if (OverWrite)
                    Collision_Option=NameCollisionOption_ReplaceExisting;

                //Ensure all slashs are converted to backslashs (WinRT file API don't like slashs)
                Ztring Source_=Source;
                Source_.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                Ztring Destination_=Destination;
                Destination_.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                //Split destination file and folder
                tstring Destination_Dir=FileName::Path_Get(Destination_);
                tstring Destination_File=FileName::FullName_Get(Destination_);

                //Open src file
                ComPtr<IStorageFile> File;
                if (FAILED(Get_File(WinRT_Name(Source_).Ref(), File)))
                    return false;

                //Open dst folder
                ComPtr<IStorageFolder> Folder;
                if (FAILED(Get_Folder(WinRT_Name(Destination_Dir).Ref(), Folder)))
                    return false;

                //Move file
                ComPtr<IAsyncAction> Async_Move;
                if (FAILED(File->MoveOverload(*Folder.GetAddressOf(), WinRT_Name(Destination_File).Ref().Get(), Collision_Option, &Async_Move)) ||
                    FAILED(Await(Async_Move)) ||
                    FAILED(Async_Move->GetResults()))
                    return false;

                return true;
            #else
                return MoveFileExW(FileName_To_Wide(Source).c_str(), FileName_To_Wide(Destination).c_str(), 0)!=0;
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//---------------------------------------------------------------------------
bool File::Delete(const Ztring &File_Name)
{
    #ifdef ZENLIB_USEWX
        return wxRemoveFile(File_Name.c_str());
    #else //ZENLIB_USEWX
        #ifdef ZENLIB_STANDARD
            return unlink(FileName_To_Native(File_Name).c_str())==0;
        #elif defined WINDOWS
            #ifdef WINDOWS_UWP
                //Ensure all slashs are converted to backslashs (WinRT file API don't like slashs)
                Ztring File_Name_=File_Name;
                File_Name_.FindAndReplace(__T("/"), __T("\\"), 0, Ztring_Recursive);

                ComPtr<IStorageFile> File_;
                if (FAILED(Get_File(WinRT_Name(File_Name_).Ref(), File_)))
                    return false;

                ComPtr<IStorageItem> Item;
                if (FAILED(File_->QueryInterface(IID_PPV_ARGS(&Item))) || !Item)
                    return false;

                ComPtr<IAsyncAction> Async_Delete;
                if (FAILED(Item->DeleteAsync(StorageDeleteOption_Default, &Async_Delete)) ||
                    FAILED(Await(Async_Delete)) ||
                    FAILED(Async_Delete->GetResults()))
                    return false;

                return true;
            #else
                return DeleteFileW(FileName_To_Wide(File_Name).c_str())!=0;
            #endif
        #endif
    #endif //ZENLIB_USEWX
}

//***************************************************************************
//
//***************************************************************************

} //namespace
