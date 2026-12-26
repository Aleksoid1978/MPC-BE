/*
 * (C) 2020-2026 see Authors.txt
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

#include "AudioFile.h"

class CAIFFFile : public CAudioFile
{
protected:
	uint32_t m_version = 0;
	__int64 m_length = 0;

	int  m_block_size = 0;

	std::map<DWORD, CStringW> m_info;

	HRESULT ReadCommonTag(const DWORD chunk_size);
	HRESULT ReadMetadataTag(const DWORD chunk_id, const DWORD chunk_size);

public:
	CAIFFFile();
	virtual ~CAIFFFile() = default;

	void SetProperties(IBaseFilter* pBF) override;

	HRESULT Open(CBaseSplitterFile* pFile, const int headerpos) override;
	REFERENCE_TIME Seek(REFERENCE_TIME rt) override;
	int GetAudioFrame(CPacket* packet, REFERENCE_TIME rtStart) override;
	LPCWSTR GetName() const override { return L"AIFF"; };
};
