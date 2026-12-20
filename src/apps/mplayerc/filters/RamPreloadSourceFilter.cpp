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

#include "stdafx.h"
#include <limits>
#include <shlwapi.h>
#include "DSUtil/FileHandle.h"
#include "RamPreloadSourceFilter.h"

namespace RamPreload {

bool IsEligibleFileName(LPCWSTR path)
{
	if (!path || !*path) {
		return false;
	}

	CStringW fn(path);
	fn.Trim();
	if (fn.IsEmpty() || ::PathIsURLW(fn)) {
		return false;
	}

	CStringW normalized(fn);
	normalized.Replace('/', '\\');
	CStringW lower(normalized);
	lower.MakeLower();

	if (StartsWith(lower, L"http://")
			|| StartsWith(lower, L"https://")
			|| StartsWith(lower, L"rtsp://")
			|| StartsWith(lower, L"pipe:")) {
		return false;
	}

	if (::PathIsDirectoryW(fn)) {
		return false;
	}

	const CStringW ext = GetFileExt(fn).MakeLower();
	static constexpr LPCWSTR excludedExts[] = {
		L".cda", L".ifo", L".mpls",
		L".avs", L".vpy",
		L".dvr-ms", L".wtv",
		L".m3u", L".m3u8", L".pls", L".xspf", L".wpl"
	};
	for (const auto excludedExt : excludedExts) {
		if (ext == excludedExt) {
			return false;
		}
	}

	const bool isDvdOrBdPath = lower.Find(L"\\video_ts\\") >= 0
		|| lower.Right(9) == L"\\video_ts"
		|| lower.Find(L"\\bdmv\\") >= 0
		|| lower.Right(5) == L"\\bdmv";
	if (isDvdOrBdPath) {
		return false;
	}

	return true;
}

bool IsSizeWithinLimit(ULONGLONG fileSize, int maxSizeMB)
{
	if (fileSize == 0) {
		return false;
	}

	const int effectiveMaxSizeMB = std::clamp(maxSizeMB, 256, 65536);
	const ULONGLONG maxSize = static_cast<ULONGLONG>(effectiveMaxSizeMB) * 1024ULL * 1024ULL;
	return fileSize <= maxSize;
}

bool HasEnoughPhysicalMemory(ULONGLONG fileSize)
{
	if (fileSize == 0) {
		return false;
	}

	MEMORYSTATUSEX memoryStatus = {};
	memoryStatus.dwLength = sizeof(memoryStatus);
	if (!::GlobalMemoryStatusEx(&memoryStatus)) {
		return false;
	}

	constexpr ULONGLONG reserve = 2ULL * 1024ULL * 1024ULL * 1024ULL;
	return memoryStatus.ullAvailPhys >= reserve && fileSize <= memoryStatus.ullAvailPhys - reserve;
}

} // namespace RamPreload

//
// CRamPreloadStream
//

CRamPreloadStream::~CRamPreloadStream()
{
	Free();
}

void CRamPreloadStream::Free()
{
	if (m_pData) {
		::VirtualFree(m_pData, 0, MEM_RELEASE);
		m_pData = nullptr;
	}
	m_llLength = 0;
	m_llPos = 0;
	m_path.Empty();
}

HRESULT CRamPreloadStream::LoadFromFile(LPCWSTR path, int maxSizeMB)
{
	Free();

	if (!RamPreload::IsEligibleFileName(path)) {
		return E_FAIL;
	}

	HANDLE hFile = ::CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		return HRESULT_FROM_WIN32(::GetLastError());
	}

	LARGE_INTEGER liSize = {};
	if (!::GetFileSizeEx(hFile, &liSize) || liSize.QuadPart <= 0) {
		::CloseHandle(hFile);
		return E_FAIL;
	}

	const ULONGLONG fileSize = static_cast<ULONGLONG>(liSize.QuadPart);
	if (!RamPreload::IsSizeWithinLimit(fileSize, maxSizeMB)
			|| !RamPreload::HasEnoughPhysicalMemory(fileSize)
			|| fileSize > static_cast<ULONGLONG>(std::numeric_limits<SIZE_T>::max())) {
		::CloseHandle(hFile);
		return E_OUTOFMEMORY;
	}

	void* pMemory = ::VirtualAlloc(nullptr, static_cast<SIZE_T>(fileSize), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (!pMemory) {
		::CloseHandle(hFile);
		return E_OUTOFMEMORY;
	}

	constexpr DWORD kChunkSize = 8 * 1024 * 1024;
	BYTE* pDst = static_cast<BYTE*>(pMemory);
	ULONGLONG totalRead = 0;
	bool readOk = true;

	while (totalRead < fileSize) {
		const DWORD bytesToRead = static_cast<DWORD>(std::min<ULONGLONG>(kChunkSize, fileSize - totalRead));
		DWORD bytesRead = 0;
		if (!::ReadFile(hFile, pDst + totalRead, bytesToRead, &bytesRead, nullptr) || bytesRead == 0) {
			readOk = false;
			break;
		}
		totalRead += bytesRead;
	}

	::CloseHandle(hFile);

	if (!readOk || totalRead != fileSize) {
		::VirtualFree(pMemory, 0, MEM_RELEASE);
		return E_FAIL;
	}

	m_pData = pDst;
	m_llLength = static_cast<LONGLONG>(fileSize);
	m_llPos = 0;
	m_path = path;

	return S_OK;
}

HRESULT CRamPreloadStream::ReadAt(LONGLONG llPos, LONG lLength, BYTE* pBuffer, LONG* pcbActual) const
{
	if (pcbActual) {
		*pcbActual = 0;
	}

	if (llPos < 0 || lLength < 0) {
		return E_INVALIDARG;
	}
	if (lLength == 0) {
		return S_OK;
	}
	if (!pBuffer) {
		return E_POINTER;
	}
	if (!m_pData || llPos >= m_llLength) {
		return S_FALSE;
	}

	const LONGLONG available = m_llLength - llPos;
	const LONG toCopy = static_cast<LONG>(std::min<LONGLONG>(lLength, available));
	memcpy(pBuffer, m_pData + static_cast<size_t>(llPos), static_cast<size_t>(toCopy));
	if (pcbActual) {
		*pcbActual = toCopy;
	}

	return (toCopy == lLength) ? S_OK : S_FALSE;
}

HRESULT CRamPreloadStream::SetPointer(LONGLONG llPos)
{
	if (llPos < 0) {
		return E_INVALIDARG;
	}
	m_llPos = llPos;
	return S_OK;
}

HRESULT CRamPreloadStream::Read(PBYTE pbBuffer, DWORD dwBytesToRead, BOOL bAlign, LPDWORD pdwBytesRead)
{
	UNREFERENCED_PARAMETER(bAlign);

	if (!pdwBytesRead) {
		return E_POINTER;
	}
	*pdwBytesRead = 0;

	LONG actual = 0;
	const HRESULT hr = ReadAt(m_llPos, static_cast<LONG>(dwBytesToRead), pbBuffer, &actual);
	*pdwBytesRead = static_cast<DWORD>(actual);
	m_llPos += actual;
	return hr;
}

LONGLONG CRamPreloadStream::Size(LONGLONG* pSizeAvailable)
{
	if (pSizeAvailable) {
		*pSizeAvailable = m_llLength;
	}
	return m_llLength;
}

//
// CRamPreloadOutputPin
//

CRamPreloadOutputPin::CRamPreloadOutputPin(HRESULT* phr, CRamPreloadSourceFilter* pFilter, CAsyncIo* pIo, CRamPreloadStream* pStream, CCritSec* pLock)
	: CBasePin(NAME("RAM preload output pin"), pFilter, pLock, phr, L"Output", PINDIR_OUTPUT)
	, m_pIo(pIo)
	, m_pStream(pStream)
{
}

CRamPreloadOutputPin::~CRamPreloadOutputPin()
{
}

STDMETHODIMP CRamPreloadOutputPin::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	CheckPointer(ppv, E_POINTER);

	if (riid == IID_IAsyncReader) {
		m_bQueriedForAsyncReader = TRUE;
		return GetInterface(static_cast<IAsyncReader*>(this), ppv);
	}
	if (riid == __uuidof(ISyncReader)) {
		return GetInterface(static_cast<ISyncReader*>(this), ppv);
	}
	if (riid == __uuidof(IFileHandle)) {
		return GetInterface(static_cast<IFileHandle*>(this), ppv);
	}

	return CBasePin::NonDelegatingQueryInterface(riid, ppv);
}

HRESULT CRamPreloadOutputPin::GetMediaType(int iPosition, CMediaType* pMediaType)
{
	if (iPosition < 0) {
		return E_INVALIDARG;
	}
	if (iPosition > 0) {
		return VFW_S_NO_MORE_ITEMS;
	}

	CheckPointer(pMediaType, E_POINTER);

	pMediaType->InitMediaType();
	pMediaType->majortype = MEDIATYPE_Stream;
	pMediaType->subtype = MEDIASUBTYPE_NULL;
	pMediaType->bFixedSizeSamples = FALSE;
	pMediaType->bTemporalCompression = FALSE;
	pMediaType->lSampleSize = 1;

	return S_OK;
}

HRESULT CRamPreloadOutputPin::CheckMediaType(const CMediaType* pMediaType)
{
	CheckPointer(pMediaType, E_POINTER);

	CAutoLock lock(m_pLock);
	if (pMediaType->majortype == MEDIATYPE_Stream) {
		return S_OK;
	}
	return S_FALSE;
}

HRESULT CRamPreloadOutputPin::CheckConnect(IPin* pPin)
{
	m_bQueriedForAsyncReader = FALSE;
	return CBasePin::CheckConnect(pPin);
}

HRESULT CRamPreloadOutputPin::CompleteConnect(IPin* pReceivePin)
{
	if (!m_bQueriedForAsyncReader) {
#ifdef VFW_E_NO_TRANSPORT
		return VFW_E_NO_TRANSPORT;
#else
		return E_FAIL;
#endif
	}
	return CBasePin::CompleteConnect(pReceivePin);
}

HRESULT CRamPreloadOutputPin::BreakConnect()
{
	m_bQueriedForAsyncReader = FALSE;
	return CBasePin::BreakConnect();
}

HRESULT CRamPreloadOutputPin::PrepareSample(IMediaSample* pSample, LONGLONG& llPos, LONG& lLength, BYTE*& pBuffer)
{
	pBuffer = nullptr;

	REFERENCE_TIME tStart = 0;
	REFERENCE_TIME tStop = 0;
	HRESULT hr = pSample->GetTime(&tStart, &tStop);
	if (FAILED(hr)) {
		return hr;
	}

	if (tStart < 0 || tStop < tStart) {
		return E_INVALIDARG;
	}

	llPos = tStart / UNITS;
	const LONGLONG requestedLength = (tStop - tStart) / UNITS;
	if (requestedLength > LONG_MAX) {
		return E_INVALIDARG;
	}
	lLength = static_cast<LONG>(requestedLength);

	const LONGLONG llTotal = m_pStream ? m_pStream->GetLength() : 0;
	if (!m_pStream || llPos < 0 || llPos >= llTotal) {
		return E_FAIL;
	}

	if (llPos + static_cast<LONGLONG>(lLength) > llTotal) {
		lLength = static_cast<LONG>(llTotal - llPos);
		tStop = llTotal * UNITS;
		pSample->SetTime(&tStart, &tStop);
	}

	BYTE* ptr = nullptr;
	hr = pSample->GetPointer(&ptr);
	if (FAILED(hr)) {
		return hr;
	}

	pBuffer = ptr;
	return S_OK;
}

STDMETHODIMP CRamPreloadOutputPin::RequestAllocator(IMemAllocator* pPreferred, ALLOCATOR_PROPERTIES* pProps, IMemAllocator** ppActual)
{
	CheckPointer(pProps, E_POINTER);
	CheckPointer(ppActual, E_POINTER);

	*ppActual = nullptr;
	if (!m_pIo) {
		return E_UNEXPECTED;
	}

	if (!pProps->cbAlign || !m_pIo->IsAligned(pProps->cbAlign)) {
		LONG alignment = 1;
		m_pIo->Alignment(&alignment);
		pProps->cbAlign = alignment;
	}

	ALLOCATOR_PROPERTIES actual = {};
	if (pPreferred) {
		HRESULT hr = pPreferred->SetProperties(pProps, &actual);
		if (SUCCEEDED(hr) && m_pIo->IsAligned(actual.cbAlign)) {
			pPreferred->AddRef();
			*ppActual = pPreferred;
			return S_OK;
		}
	}

	HRESULT hr = S_OK;
	CMemAllocator* pMemObject = DNew CMemAllocator(NAME("RAM preload memory allocator"), nullptr, &hr);
	if (!pMemObject) {
		return E_OUTOFMEMORY;
	}
	if (FAILED(hr)) {
		delete pMemObject;
		return hr;
	}

	IMemAllocator* pAlloc = nullptr;
	hr = pMemObject->QueryInterface(IID_IMemAllocator, reinterpret_cast<void**>(&pAlloc));
	if (FAILED(hr)) {
		delete pMemObject;
		return E_NOINTERFACE;
	}

	hr = pAlloc->SetProperties(pProps, &actual);
	if (SUCCEEDED(hr) && m_pIo->IsAligned(actual.cbAlign)) {
		*ppActual = pAlloc;
		return S_OK;
	}

	pAlloc->Release();
	if (SUCCEEDED(hr)) {
		hr = VFW_E_BADALIGN;
	}
	return hr;
}

STDMETHODIMP CRamPreloadOutputPin::Request(IMediaSample* pSample, DWORD_PTR dwUser)
{
	CheckPointer(pSample, E_POINTER);
	if (!m_pIo) {
		return E_UNEXPECTED;
	}

	LONGLONG llPos = 0;
	LONG lLength = 0;
	BYTE* pBuffer = nullptr;
	HRESULT hr = PrepareSample(pSample, llPos, lLength, pBuffer);
	if (FAILED(hr)) {
		return hr;
	}

	return m_pIo->Request(llPos, lLength, TRUE, pBuffer, static_cast<LPVOID>(pSample), dwUser);
}

STDMETHODIMP CRamPreloadOutputPin::WaitForNext(DWORD dwTimeout, IMediaSample** ppSample, DWORD_PTR* pdwUser)
{
	CheckPointer(ppSample, E_POINTER);
	CheckPointer(pdwUser, E_POINTER);
	if (!m_pIo) {
		return E_UNEXPECTED;
	}

	IMediaSample* pSample = nullptr;
	LONG cbActual = 0;
	const HRESULT hr = m_pIo->WaitForNext(dwTimeout, reinterpret_cast<LPVOID*>(&pSample), pdwUser, &cbActual);
	if (SUCCEEDED(hr) && pSample) {
		pSample->SetActualDataLength(cbActual);
	}

	*ppSample = pSample;
	return hr;
}

STDMETHODIMP CRamPreloadOutputPin::SyncReadAligned(IMediaSample* pSample)
{
	CheckPointer(pSample, E_POINTER);
	if (!m_pIo) {
		return E_UNEXPECTED;
	}

	LONGLONG llPos = 0;
	LONG lLength = 0;
	BYTE* pBuffer = nullptr;
	HRESULT hr = PrepareSample(pSample, llPos, lLength, pBuffer);
	if (FAILED(hr)) {
		return hr;
	}

	LONG cbActual = 0;
	hr = m_pIo->SyncReadAligned(llPos, lLength, pBuffer, &cbActual, pSample);
	pSample->SetActualDataLength(cbActual);
	return hr;
}

STDMETHODIMP CRamPreloadOutputPin::SyncRead(LONGLONG llPosition, LONG lLength, BYTE* pBuffer)
{
	if (!m_pStream) {
		return E_UNEXPECTED;
	}
	if (llPosition < 0 || lLength < 0) {
		return E_INVALIDARG;
	}
	if (lLength == 0) {
		return S_OK;
	}
	if (!pBuffer) {
		return E_POINTER;
	}

	return m_pStream->ReadAt(llPosition, lLength, pBuffer, nullptr);
}

STDMETHODIMP CRamPreloadOutputPin::Length(LONGLONG* pTotal, LONGLONG* pAvailable)
{
	const LONGLONG length = m_pStream ? m_pStream->GetLength() : 0;
	if (pTotal) {
		*pTotal = length;
	}
	if (pAvailable) {
		*pAvailable = length;
	}
	return S_OK;
}

STDMETHODIMP CRamPreloadOutputPin::BeginFlush()
{
	return m_pIo ? m_pIo->BeginFlush() : E_UNEXPECTED;
}

STDMETHODIMP CRamPreloadOutputPin::EndFlush()
{
	return m_pIo ? m_pIo->EndFlush() : E_UNEXPECTED;
}

STDMETHODIMP_(void) CRamPreloadOutputPin::SetPTSOffset(REFERENCE_TIME* rtPTSOffset)
{
	if (rtPTSOffset) {
		*rtPTSOffset = 0;
	}
}

STDMETHODIMP CRamPreloadOutputPin::ReOpen(CHdmvClipInfo::CPlaylist& Items)
{
	if (!m_pStream || Items.size() != 1) {
		return E_FAIL;
	}

	const CStringW fileName(m_pStream->GetPath());
	if (fileName.IsEmpty()) {
		return E_FAIL;
	}

	return Items.front().m_strFileName.CompareNoCase(fileName) == 0 ? S_OK : E_FAIL;
}

STDMETHODIMP_(LPCWSTR) CRamPreloadOutputPin::GetFileName()
{
	return m_pStream ? m_pStream->GetPath() : L"";
}

STDMETHODIMP_(BOOL) CRamPreloadOutputPin::IsValidFileName()
{
	return m_pStream && m_pStream->GetLength() > 0 && m_pStream->GetPath()[0] != 0;
}

//
// CRamPreloadSourceFilter
//

CRamPreloadSourceFilter::CRamPreloadSourceFilter(LPUNKNOWN pUnk, HRESULT* phr)
	: CBaseFilter(RamPreloadSourceName, pUnk, &m_csFilter, __uuidof(this))
	, m_Io(&m_stream)
	, m_outputPin(phr, this, &m_Io, &m_stream, &m_csFilter)
{
	if (phr) {
		*phr = S_OK;
	}
}

CRamPreloadSourceFilter::~CRamPreloadSourceFilter()
{
}

STDMETHODIMP CRamPreloadSourceFilter::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	CheckPointer(ppv, E_POINTER);

	return
		QI(IFileSourceFilter)
		QI(IAMFilterMiscFlags)
		__super::NonDelegatingQueryInterface(riid, ppv);
}

int CRamPreloadSourceFilter::GetPinCount()
{
	return 1;
}

CBasePin* CRamPreloadSourceFilter::GetPin(int n)
{
	return n == 0 ? &m_outputPin : nullptr;
}

STDMETHODIMP CRamPreloadSourceFilter::QueryFilterInfo(FILTER_INFO* pInfo)
{
	CheckPointer(pInfo, E_POINTER);
	ValidateReadWritePtr(pInfo, sizeof(FILTER_INFO));

	wcscpy_s(pInfo->achName, RamPreloadSourceName);
	pInfo->pGraph = m_pGraph;
	if (m_pGraph) {
		m_pGraph->AddRef();
	}

	return S_OK;
}

STDMETHODIMP CRamPreloadSourceFilter::Load(LPCOLESTR pszFileName, const AM_MEDIA_TYPE* pmt)
{
	UNREFERENCED_PARAMETER(pmt);
	CheckPointer(pszFileName, E_POINTER);

	CAutoLock lock(&m_csFilter);
	if (m_stream.GetLength() > 0) {
		return VFW_E_ALREADY_CONNECTED;
	}

	int maxSizeMB = 4096;
	if (AfxGetApp()) {
		maxSizeMB = std::clamp(AfxGetAppSettings().nPreloadFileMaxSizeMB, 256, 65536);
	}

	const HRESULT hr = m_stream.LoadFromFile(pszFileName, maxSizeMB);
	if (FAILED(hr)) {
		return hr;
	}

	m_fn = m_stream.GetPath();
	return S_OK;
}

STDMETHODIMP CRamPreloadSourceFilter::GetCurFile(LPOLESTR* ppszFileName, AM_MEDIA_TYPE* pmt)
{
	UNREFERENCED_PARAMETER(pmt);
	CheckPointer(ppszFileName, E_POINTER);

	const size_t nCount = m_fn.GetLength() + 1;
	*ppszFileName = static_cast<LPOLESTR>(CoTaskMemAlloc(nCount * sizeof(WCHAR)));
	CheckPointer(*ppszFileName, E_OUTOFMEMORY);

	wcscpy_s(*ppszFileName, nCount, m_fn);
	return S_OK;
}
