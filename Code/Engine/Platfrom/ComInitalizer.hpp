// File /Engine/Platform/ComInitializer.hpp
// This file is a part of PenFramework Project
// https://github.com/PenNineCat/PenFramework
// 
// Copyright (C) 2025 - Present PenNineCat. All rights reserved
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "MinDefinedMacro.hpp"
#include <objbase.h>
#include "../DebugTools/Verify.hpp"
#include "../String/Format.hpp"

namespace PenFramework::PenEngine
{
	class ComInitializer
	{
	public:
		explicit ComInitializer(COINIT concurrencyModel = COINIT_APARTMENTTHREADED)
		{
			m_initResult = CoInitializeEx(nullptr, concurrencyModel | COINIT_DISABLE_OLE1DDE);

			DEBUG_VERIFY_REPORT(SUCCEEDED(m_initResult), Format("Failed to initialize COM library. Error code: {}", m_initResult).Data())
		}
		~ComInitializer() noexcept
		{
			if (SUCCEEDED(m_initResult))
				CoUninitialize();
		}
	private:

		HRESULT m_initResult;
	};
}