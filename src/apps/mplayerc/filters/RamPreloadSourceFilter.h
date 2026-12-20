/*
 * (C) 2026 see Authors.txt
 *
 * This file is part of MPC-BE.
 *
 * MPC-BE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-BE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#pragma once

#include <ExtLib/AsyncReader/asyncio.h>
#include "filters/parser/BaseSplitter/AsyncReader.h"

#define RamPreloadSourceName L"MPC-BE RAM Preload Source"

namespace RamPreload {
	bool IsEligibleFileName(LPCWSTR path);
	bool IsSizeWithinLimit(ULONGLONG fileSize, int maxSizeMB);
	bool HasEnoughPhysicalMemory(ULONGLONG fileSize);
}

class CRamPreloadStream : public CAsyncStream
{
	CCritSec m_csLock;
	BYTE*    m_pData   = nullptr;
	LONGLONG m_llLength = 0;
	LONGLONG m_llPos    = 0;
	CStringW m_path;

public:
	CRamPreloadStream() = default;
	virtual ~CRamPreloadStream();

	HRESULT LoadFromFile(LPCWSTR path, int maxSizeMB);
	void Free();

	LONGLONG GetLength() const { return m_llLength; }
	LPCWSTR GetPath() const { return m_path; }

	HRESULT ReadAt(LONGLONG llPos, LONG lLength, BYTE* pBuffer, LONG* pcbActual = nullptr) const;

	// CAsyncStream
	HRESULT SetPointer(LONGLONG llPos) override;
	HRESULT Read(PBYTE pbBuffer, DWORD dwBytesToRead, BOOL bAlign, LPDWORD pdwBytesRead) override;
	LONGLONG Size(LONGLONG* pSizeAvailable) override;
	DWORD Alignment() override { return 1; }
	void Lock() override { m_csLock.Lock(); }
	void Unlock() override { m_csLock.Unlock(); }
};

class CRamPreloadSourceFilter;

class CRamPreloadOutputPin
	: public IAsyncReader
	, public ISyncReader
	, public IFileHandle
	, public CBasePin
{
	CAsyncIo*         m_pIo;
	CRamPreloadStream* m_pStream;
	BOOL              m_bQueriedForAsyncReader = FALSE;
	HANDLE            m_hBreakEvent = nullptr;

	HRESULT PrepareSample(IMediaSample* pSample, LONGLONG& llPos, LONG& lLength, BYTE*& pBuffer);

public:
	CRamPreloadOutputPin(HRESULT* phr, CRamPreloadSourceFilter* pFilter, CAsyncIo* pIo, CRamPreloadStream* pStream, CCritSec* pLock);
	virtual ~CRamPreloadOutputPin();

	DECLARE_IUNKNOWN
	STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, void** ppv) override;

	// CBasePin
	HRESULT GetMediaType(int iPosition, CMediaType* pMediaType) override;
	HRESULT CheckMediaType(const CMediaType* pMediaType) override;
	HRESULT CheckConnect(IPin* pPin) override;
	HRESULT CompleteConnect(IPin* pReceivePin) override;
	HRESULT BreakConnect() override;

	// IAsyncReader
	STDMETHODIMP RequestAllocator(IMemAllocator* pPreferred, ALLOCATOR_PROPERTIES* pProps, IMemAllocator** ppActual) override;
	STDMETHODIMP Request(IMediaSample* pSample, DWORD_PTR dwUser) override;
	STDMETHODIMP WaitForNext(DWORD dwTimeout, IMediaSample** ppSample, DWORD_PTR* pdwUser) override;
	STDMETHODIMP SyncReadAligned(IMediaSample* pSample) override;
	STDMETHODIMP SyncRead(LONGLONG llPosition, LONG lLength, BYTE* pBuffer) override;
	STDMETHODIMP Length(LONGLONG* pTotal, LONGLONG* pAvailable) override;
	STDMETHODIMP BeginFlush() override;
	STDMETHODIMP EndFlush() override;

	// ISyncReader
	STDMETHODIMP_(void) SetBreakEvent(HANDLE hBreakEvent) override { m_hBreakEvent = hBreakEvent; }
	STDMETHODIMP_(bool) HasErrors() override { return false; }
	STDMETHODIMP_(void) ClearErrors() override {}
	STDMETHODIMP_(void) SetPTSOffset(REFERENCE_TIME* rtPTSOffset) override;
	STDMETHODIMP_(int) GetSourceType() override { return CAsyncFileReader::SourceType::LOCAL; }
	STDMETHODIMP ReOpen(CHdmvClipInfo::CPlaylist& Items) override;

	// IFileHandle
	STDMETHODIMP_(HANDLE) GetFileHandle() override { return INVALID_HANDLE_VALUE; }
	STDMETHODIMP_(LPCWSTR) GetFileName() override;
	STDMETHODIMP_(BOOL) IsValidFileName() override;
};

class __declspec(uuid("C2E1D2A7-6EBA-4EE6-9A50-3E3C6E1A9D4B"))
	CRamPreloadSourceFilter
	: public CBaseFilter
	, public IFileSourceFilter
	, public IAMFilterMiscFlags
{
	CCritSec              m_csFilter;
	CRamPreloadStream     m_stream;
	CAsyncIo              m_Io;
	CRamPreloadOutputPin  m_outputPin;
	CStringW              m_fn;

public:
	CRamPreloadSourceFilter(LPUNKNOWN pUnk, HRESULT* phr);
	virtual ~CRamPreloadSourceFilter();

	DECLARE_IUNKNOWN
	STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, void** ppv) override;

	// CBaseFilter
	int GetPinCount() override;
	CBasePin* GetPin(int n) override;
	STDMETHODIMP QueryFilterInfo(FILTER_INFO* pInfo) override;

	// IFileSourceFilter
	STDMETHODIMP Load(LPCOLESTR pszFileName, const AM_MEDIA_TYPE* pmt) override;
	STDMETHODIMP GetCurFile(LPOLESTR* ppszFileName, AM_MEDIA_TYPE* pmt) override;

	// IAMFilterMiscFlags
	STDMETHODIMP_(ULONG) GetMiscFlags() override { return AM_FILTER_MISC_FLAGS_IS_SOURCE; }
};
