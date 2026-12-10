/*
 * (C) 2022-2026 see Authors.txt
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
#include "AllocatorPresenterImpl.h"
#include <Version.h>
#include "SubPic/XySubPicQueueImpl.h"
#include "SubPic/XySubPicProvider.h"
#include <dxva2api.h>
#include "Variables.h"

CAllocatorPresenterImpl::CAllocatorPresenterImpl(HWND hWnd, HRESULT& hr, CString *_pError)
	: CUnknown(L"CAllocatorPresenterImpl", nullptr)
	, m_hWnd(hWnd)
{
	if (!IsWindow(m_hWnd)) {
		hr = E_INVALIDARG;
		if (_pError) {
			*_pError += L"Invalid window handle in IAllocatorPresenterImpl\n";
		}
		return;
	}
	GetWindowRect(m_hWnd, &m_windowRect);
	hr = S_OK;
}

CAllocatorPresenterImpl::~CAllocatorPresenterImpl()
{
}

STDMETHODIMP CAllocatorPresenterImpl::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	return
		QI(IAllocatorPresenter)
		QI(ISubRenderOptions)
		QI(ISubRenderConsumer)
		QI(ISubRenderConsumer2)
		__super::NonDelegatingQueryInterface(riid, ppv);
}

void CAllocatorPresenterImpl::InitMaxSubtitleTextureSize(const int maxWidth, const CSize& desktopSize)
{
	switch (maxWidth) {
		case 0:
			m_maxSubtitleTextureSize = desktopSize;
			break;
		case 512:
			m_maxSubtitleTextureSize.SetSize(512, 384);
			break;
		case 640:
			m_maxSubtitleTextureSize.SetSize(640, 480);
			break;
		case 800:
			m_maxSubtitleTextureSize.SetSize(800, 600);
			break;
		case 1024:
			m_maxSubtitleTextureSize.SetSize(1024, 768);
			break;
		case 1280:
		default:
			m_maxSubtitleTextureSize.SetSize(1280, 720);
			break;
		case 1600:
			m_maxSubtitleTextureSize.SetSize(1600, 900);
			break;
		case 1920:
			m_maxSubtitleTextureSize.SetSize(1920, 1080);
			break;
		case 2560:
			m_maxSubtitleTextureSize.SetSize(2560, 1440);
			break;
	}
}

HRESULT CAllocatorPresenterImpl::AlphaBltSubPic(const CRect& windowRect, const CRect& videoRect, int xOffsetInPixels/* = 0*/)
{
	if (m_pSubPicQueue) {
		CComPtr<ISubPic> pSubPic;
		if (m_pSubPicQueue->LookupSubPic(m_rtNow, !IsRendering(), pSubPic)) {

			CRect rcWindow(windowRect);
			CRect rcVideo(videoRect);

			if (m_Stereo3DSets.iMode == SUBPIC_STEREO_SIDEBYSIDE) {
				CRect rcTempWindow(windowRect);
				rcTempWindow.right -= rcTempWindow.Width() / 2;
				CRect rcTempVideo(videoRect);
				rcTempVideo.right -= rcTempVideo.Width() / 2;

				AlphaBlt(rcTempWindow, rcTempVideo, pSubPic, nullptr, -xOffsetInPixels, FALSE);

				rcWindow.left += rcWindow.Width() / 2;
				rcVideo.left += rcVideo.Width() / 2;

			} else if (m_Stereo3DSets.iMode == SUBPIC_STEREO_TOPANDBOTTOM || m_Stereo3DSets.iTransform == STEREO3D_HalfOverUnder_to_Interlace) {
				CRect rcTempWindow(windowRect);
				rcTempWindow.bottom -= rcTempWindow.Height() / 2;
				CRect rcTempVideo(videoRect);
				rcTempVideo.bottom -= rcTempVideo.Height() / 2;

				AlphaBlt(rcTempWindow, rcTempVideo, pSubPic, nullptr, -xOffsetInPixels, FALSE);

				rcWindow.top += rcWindow.Height() / 2;
				rcVideo.top += rcVideo.Height() / 2;

			}

			return AlphaBlt(rcWindow, rcVideo, pSubPic, nullptr, xOffsetInPixels, m_Stereo3DSets.iMode == SUBPIC_STEREO_NONE && m_Stereo3DSets.iTransform != STEREO3D_HalfOverUnder_to_Interlace);
		}
	}

	return E_FAIL;
}

HRESULT CAllocatorPresenterImpl::AlphaBlt(const CRect& windowRect, const CRect& videoRect, ISubPic* pSubPic, SubPicDesc* pTarget, int xOffsetInPixels/* = 0*/, const BOOL bUseSpecialCase/* = TRUE*/)
{
	CRect rcSource, rcDest;

	HRESULT hr = pSubPic->GetSourceAndDest(windowRect, videoRect, rcSource, rcDest, m_SubpicSets.iPosRelative, m_SubpicSets.ShiftPos, xOffsetInPixels, bUseSpecialCase);
	if (SUCCEEDED(hr)) {
		return pSubPic->AlphaBlt(rcSource, rcDest, pTarget);
	}

	return hr;
}

bool CAllocatorPresenterImpl::ReadStereoProperties(IBaseFilter* pRenderer)
{
	bool bBaseViewR = false;
	std::vector<int> offset_ids;
	CComQIPtr<IAMStreamSelect> pSS;
	bool bConnected = false;

	if (pRenderer) {
		CComPtr<IBaseFilter> pBF = pRenderer;
		while (pBF = GetUpStreamFilter(pBF)) {
			bConnected = true;
			if (CComQIPtr<IPropertyBag> pPB = pBF.p) {
				CComVariant var;

				if (SUCCEEDED(pPB->Read(L"STEREOSCOPIC3DMODE", &var, nullptr)) && var.vt == VT_BSTR) {
					CString mode(var.bstrVal); mode.MakeLower();
					bBaseViewR = mode == L"mvc_rl";
				}
				var.Clear();

				if (SUCCEEDED(pPB->Read(L"stereo_subtitle_offset_ids", &var, nullptr)) && var.vt == VT_BSTR) {
					const CString ids(var.bstrVal);
					std::list<CString> list;
					Explode(ids, list, L',');
					for (const auto& str : list) {
						offset_ids.emplace_back(_wtoi(str));
					}
				}
			}

			pSS = pBF;
		}
	}

	std::unique_lock<std::mutex> lock(m_mutexOffsetQueue);
	m_bMVC_Base_View_R_flag = bBaseViewR;
	m_stereo_subtitle_offset_ids = std::move(offset_ids);
	m_pSS = pSS;

	return bConnected;
}

void CAllocatorPresenterImpl::UpdateSubtitlesStream()
{
	CComQIPtr<IAMStreamSelect> pSS;
	{
		std::unique_lock<std::mutex> lock(m_mutexOffsetQueue);
		pSS = m_pSS;
	}

	// Get the selected subtitles stream
	DWORD cStreams = 0;
	if (pSS && SUCCEEDED(pSS->Count(&cStreams)) && cStreams > 0) {
		int selectedStream = 0;
		for (long i = 0; i < (long)cStreams; i++) {
			DWORD dwFlags = DWORD_MAX;
			DWORD dwGroup = DWORD_MAX;

			if (FAILED(pSS->Info(i, nullptr, &dwFlags, nullptr, &dwGroup, nullptr, nullptr, nullptr))) {
				continue;
			}

			if (dwGroup != 2) {
				continue;
			}

			if (dwFlags & (AMSTREAMSELECTINFO_ENABLED | AMSTREAMSELECTINFO_EXCLUSIVE)) {
				std::unique_lock<std::mutex> lock(m_mutexOffsetQueue);
				m_nCurrentSubtitlesStream = selectedStream;
				break;
			}

			selectedStream++;
		}
	}
}

void CAllocatorPresenterImpl::UpdateStereoProperties(IBaseFilter* pRenderer)
{
	if (!m_bStereoPropertyGet) {
		m_bStereoPropertyGet = ReadStereoProperties(pRenderer);
	}
	UpdateSubtitlesStream();
}

HRESULT CAllocatorPresenterImpl::AddMediaOffset3D(const BYTE* pData, size_t size)
{
	CheckPointer(pData, E_POINTER);
	if (size != sizeof(MediaOffset3D)) {
		return E_INVALIDARG;
	}

	MediaOffset3D offset3D;
	memcpy(&offset3D, pData, size);
	offset3D.timestamp += g_tSegmentStart;

	std::unique_lock<std::mutex> lock(m_mutexOffsetQueue);
	// Entries that are not earlier than the new one are left from before a seek back
	while (!m_mediaOffsetQueue.empty() && m_mediaOffsetQueue.back().timestamp >= offset3D.timestamp) {
		m_mediaOffsetQueue.pop_back();
	}
	if (m_mediaOffsetQueue.size() >= 1000) {
		m_mediaOffsetQueue.pop_front();
	}
	m_mediaOffsetQueue.push_back(offset3D);

	return S_OK;
}

void CAllocatorPresenterImpl::ClearMediaOffsets()
{
	std::unique_lock<std::mutex> lock(m_mutexOffsetQueue);
	m_mediaOffsetQueue.clear();
}

int CAllocatorPresenterImpl::GetStereoSubtitlesOffset(REFERENCE_TIME rtNow)
{
	std::unique_lock<std::mutex> lock(m_mutexOffsetQueue);

	// Keep the offsets that are not due yet: the same frame may be painted several times
	MediaOffset3D offset3D = { INVALID_TIME };
	auto it = m_mediaOffsetQueue.begin();
	for (; it != m_mediaOffsetQueue.end() && it->timestamp <= rtNow; ++it) {
		offset3D = *it;
	}
	m_mediaOffsetQueue.erase(m_mediaOffsetQueue.begin(), it);

	if (m_Stereo3DSets.iMode != SUBPIC_STEREO_SIDEBYSIDE
			&& m_Stereo3DSets.iMode != SUBPIC_STEREO_TOPANDBOTTOM
			&& m_Stereo3DSets.iTransform != STEREO3D_HalfOverUnder_to_Interlace) {
		return 0;
	}

	if (offset3D.timestamp != INVALID_TIME) {
		int idx = m_nCurrentSubtitlesStream;
		if (!m_stereo_subtitle_offset_ids.empty() && (size_t)m_nCurrentSubtitlesStream < m_stereo_subtitle_offset_ids.size()) {
			idx = m_stereo_subtitle_offset_ids[m_nCurrentSubtitlesStream];
		}
		if (idx >= 0 && idx < offset3D.offset.offset_count && (size_t)idx < std::size(offset3D.offset.offset)
				&& offset3D.offset.offset[idx]) {
			m_nStereoOffsetInPixels = offset3D.offset.offset[idx];
		}
	}

	return (m_bMVC_Base_View_R_flag != m_Stereo3DSets.bSwapLR) ? -m_nStereoOffsetInPixels : m_nStereoOffsetInPixels;
}

// IAllocatorPresenter

STDMETHODIMP_(SIZE) CAllocatorPresenterImpl::GetVideoSize()
{
	return m_nativeVideoSize;
}

STDMETHODIMP_(SIZE) CAllocatorPresenterImpl::GetVideoSizeAR()
{
	SIZE size = m_nativeVideoSize;

	if (m_aspectRatio.cx > 0 && m_aspectRatio.cy > 0) {
		size.cx = MulDiv(size.cy, m_aspectRatio.cx, m_aspectRatio.cy);
	}

	return size;
}

STDMETHODIMP_(void) CAllocatorPresenterImpl::SetPosition(RECT w, RECT v)
{
	const bool bWindowPosChanged  = !!(m_windowRect != w);
	const bool bWindowSizeChanged = !!(m_windowRect.Size() != CRect(w).Size());
	const bool bVideoRectChanged  = !!(m_videoRect != v);

	m_windowRect = w;
	m_videoRect = v;

	if (bWindowSizeChanged || bVideoRectChanged) {
		if (m_pSubPicAllocator) {
			m_pSubPicAllocator->SetCurSize(m_windowRect.Size());
			m_pSubPicAllocator->SetCurVidRect(m_videoRect);
		}

		if (m_pSubPicQueue) {
			m_pSubPicQueue->Invalidate();
		}
	}

	if (bWindowPosChanged || bVideoRectChanged || m_bOtherTransform) {
		Paint(false);
		m_bOtherTransform = false;
	}
}

STDMETHODIMP_(void) CAllocatorPresenterImpl::SetTime(REFERENCE_TIME rtNow)
{
	m_rtNow = rtNow - m_rtSubtitleDelay;

	if (m_pSubPicQueue) {
		m_pSubPicQueue->SetTime(m_rtNow);
	}
}

STDMETHODIMP_(void) CAllocatorPresenterImpl::SetSubtitleDelay(int delay_ms)
{
	m_rtSubtitleDelay = delay_ms * 10000i64;
}

STDMETHODIMP_(int) CAllocatorPresenterImpl::GetSubtitleDelay()
{
	return (int)(m_rtSubtitleDelay / 10000);
}

STDMETHODIMP_(double) CAllocatorPresenterImpl::GetFPS()
{
	return m_fps;
}

STDMETHODIMP_(void) CAllocatorPresenterImpl::SetSubPicProvider(ISubPicProvider* pSubPicProvider)
{
	CAutoLock cAutoLock(&m_csSubPicProvider);

	m_pSubPicProvider = pSubPicProvider;

	// Reset the default state to be sure text subtitles will be displayed right.
	// Subtitles with specific requirements will adapt those values later.
	if (m_pSubPicAllocator) {
		m_pSubPicAllocator->SetMaxTextureSize(m_maxSubtitleTextureSize);
		m_pSubPicAllocator->SetCurSize(m_windowRect.Size());
		m_pSubPicAllocator->SetCurVidRect(m_videoRect);
		m_pSubPicAllocator->Reset();
	}

	if (m_pSubPicQueue) {
		m_pSubPicQueue->SetSubPicProvider(pSubPicProvider);
	}

	Paint(false);
}

STDMETHODIMP_(void) CAllocatorPresenterImpl::Invalidate(REFERENCE_TIME rtInvalidate)
{
	if (m_pSubPicQueue) {
		m_pSubPicQueue->Invalidate(rtInvalidate);
	}
}

STDMETHODIMP_(void) CAllocatorPresenterImpl::SetSubpicSettings(SubpicSettings* pSubpicSets)
{
	if (pSubpicSets) {
		m_SubpicSets = *pSubpicSets;
	}
}

STDMETHODIMP_(void) CAllocatorPresenterImpl::SetStereo3DSettings(Stereo3DSettings* pStereo3DSets)
{
	if (pStereo3DSets) {
		m_Stereo3DSets = *pStereo3DSets;
	}
}

// ISubRenderOptions

STDMETHODIMP CAllocatorPresenterImpl::GetBool(LPCSTR field, bool* value)
{
	CheckPointer(value, E_POINTER);
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::GetInt(LPCSTR field, int* value)
{
	CheckPointer(value, E_POINTER);
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::GetSize(LPCSTR field, SIZE* value)
{
	CheckPointer(value, E_POINTER);
	if (!strcmp(field, "originalVideoSize")) {
		*value = GetVideoSize();
		return S_OK;
	} else if (!strcmp(field, "arAdjustedVideoSize")) {
		*value = GetVideoSizeAR();
		return S_OK;
	}

	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::GetRect(LPCSTR field, RECT* value)
{
	CheckPointer(value, E_POINTER);
	if (!strcmp(field, "videoOutputRect") || !strcmp(field, "subtitleTargetRect")) {
		if (m_videoRect.IsRectEmpty()) {
			*value = m_windowRect;
		} else {
			value->left = 0;
			value->top = 0;
			value->right = m_videoRect.Width();
			value->bottom = m_videoRect.Height();
		}
		return S_OK;
	}

	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::GetUlonglong(LPCSTR field, ULONGLONG* value)
{
	CheckPointer(value, E_POINTER);
	if (!strcmp(field, "frameRate")) {
		*value = (REFERENCE_TIME)(10000000.0 / m_fps);
		return S_OK;
	}

	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::GetDouble(LPCSTR field, double* value)
{
	CheckPointer(value, E_POINTER);
	if (!strcmp(field, "refreshRate")) {
		*value = 1000.0 / m_dRefreshRate;
		// hmm, calculate Refresh Time in milliseconds (not Refresh Rate)
		return S_OK;
	}

	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::GetString(LPCSTR field, LPWSTR* value, int* chars)
{
	CheckPointer(value, E_POINTER);
	CheckPointer(chars, E_POINTER);
	CString ret;

	if (!strcmp(field, "name")) {
		ret = L"MPC-BE";
	} else if (!strcmp(field, "version")) {
		ret = MPC_VERSION_FULL_WSTR;
	} else if (!strcmp(field, "yuvMatrix")) {
		ret = L"TV.709";

		if (m_inputMediaType.IsValid() && m_inputMediaType.formattype == FORMAT_VideoInfo2) {
			const VIDEOINFOHEADER2* pVIH2 = (VIDEOINFOHEADER2*)m_inputMediaType.pbFormat;

			if (pVIH2->dwControlFlags & (AMCONTROL_USED | AMCONTROL_COLORINFO_PRESENT)) {
				const DXVA2_ExtendedFormat& flags = (DXVA2_ExtendedFormat&)pVIH2->dwControlFlags;

				ret = (flags.NominalRange == DXVA2_NominalRange_Normal) ? L"PC." : L"TV.";

				switch (flags.VideoTransferMatrix) {
					case DXVA2_VideoTransferMatrix_BT601:
						ret.Append(L"601");
						break;
					default:
					case DXVA2_VideoTransferMatrix_BT709:
						ret.Append(L"709");
						break;
					case DXVA2_VideoTransferMatrix_SMPTE240M:
						ret.Append(L"240M");
						break;
				}
			}
		}
	}

	if (!ret.IsEmpty()) {
		const int len = ret.GetLength();
		const size_t sz = (len + 1) * sizeof(WCHAR);
		LPWSTR buf = (LPWSTR)LocalAlloc(LPTR, sz);

		if (!buf) {
			return E_OUTOFMEMORY;
		}

		wcscpy_s(buf, len + 1, ret);
		*chars = len;
		*value = buf;

		return S_OK;
	}

	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::GetBin(LPCSTR field, LPVOID* value, int* size)
{
	CheckPointer(value, E_POINTER);
	CheckPointer(size, E_POINTER);
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetBool(LPCSTR field, bool value)
{
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetInt(LPCSTR field, int value)
{
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetSize(LPCSTR field, SIZE value)
{
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetRect(LPCSTR field, RECT value)
{
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetUlonglong(LPCSTR field, ULONGLONG value)
{
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetDouble(LPCSTR field, double value)
{
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetString(LPCSTR field, LPWSTR value, int chars)
{
	return E_INVALIDARG;
}

STDMETHODIMP CAllocatorPresenterImpl::SetBin(LPCSTR field, LPVOID value, int size)
{
	return E_INVALIDARG;
}

// ISubRenderConsumer

STDMETHODIMP CAllocatorPresenterImpl::GetMerit(ULONG* plMerit)
{
	CheckPointer(plMerit, E_POINTER);
	*plMerit = 4 << 16;
	return S_OK;
}

STDMETHODIMP CAllocatorPresenterImpl::Connect(ISubRenderProvider* subtitleRenderer)
{
	HRESULT hr = E_FAIL;

	if (m_pSubPicProvider) {
		return hr;
	}

	hr = subtitleRenderer->SetBool("combineBitmaps", true);
	if (FAILED(hr)) {
		return hr;
	}

	if (CComQIPtr<ISubRenderConsumer> pSubConsumer = m_pSubPicQueue.p) {
		hr = pSubConsumer->Connect(subtitleRenderer);
	} else {
		CComPtr<ISubPicProvider> pSubPicProvider = (ISubPicProvider*)DNew CXySubPicProvider(subtitleRenderer);
		CComPtr<ISubPicQueue> pSubPicQueue = (ISubPicQueue*)DNew CXySubPicQueueNoThread(m_pSubPicAllocator, &hr);

		if (SUCCEEDED(hr)) {
			CAutoLock cAutoLock(this);
			pSubPicQueue->SetSubPicProvider(pSubPicProvider);
			m_pSubPicProvider = pSubPicProvider;
			m_pSubPicQueue = pSubPicQueue;

			m_pSubPicAllocator->SetInverseAlpha(true);
		}
	}

	return hr;
}

STDMETHODIMP CAllocatorPresenterImpl::Disconnect()
{
	m_pSubPicProvider.Release();
	return m_pSubPicQueue->SetSubPicProvider(m_pSubPicProvider);
}

STDMETHODIMP CAllocatorPresenterImpl::DeliverFrame(REFERENCE_TIME start, REFERENCE_TIME stop, LPVOID context, ISubRenderFrame* subtitleFrame)
{
	HRESULT hr = E_FAIL;

	if (CComQIPtr<IXyCompatProvider> pXyProvider = m_pSubPicProvider.p) {
		hr = pXyProvider->DeliverFrame(start + m_rtSubtitleDelay, stop + m_rtSubtitleDelay, context, subtitleFrame);
	}

	return hr;
}

// ISubRenderConsumer2

STDMETHODIMP CAllocatorPresenterImpl::Clear(REFERENCE_TIME clearNewerThan /* = 0 */)
{
	return m_pSubPicQueue->Invalidate(clearNewerThan);
}
