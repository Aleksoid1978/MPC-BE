/*
 * (C) 2014-2026 see Authors.txt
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

class CAPEFile : public CAudioFile
{
	struct APEFrame {
		int64_t pos;
		int nblocks;
		int size;
		int skip;
		int64_t pts;
	};

	size_t m_curentframe = 0;
	std::vector<APEFrame> m_frames;

public:
	CAPEFile();
	~CAPEFile() = default;

	HRESULT Open(CBaseSplitterFile* pFile, const int headerpos) override;
	REFERENCE_TIME Seek(REFERENCE_TIME rt) override;
	int GetAudioFrame(CPacket* packet, REFERENCE_TIME rtStart) override;
	LPCWSTR GetName() const override { return L"APE"; };
};
