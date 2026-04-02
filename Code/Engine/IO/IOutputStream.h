// File /Engine/IO/OStream.h
// This file is a part of PenFramework Project
// https://github.com/PenNineCat/PenFramework
// 
// Copyright (C) 2025 - Present PenNineCat. All rights reserved
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include "../Common/Type.hpp"
#include <utility>

namespace PenFramework::PenEngine
{
	struct BufferStruct
	{
		const U8* Buffer;
		Usize Length;
	};
	class IOutputStream
	{
	public:
		virtual ~IOutputStream() noexcept = default;
		virtual BufferStruct ReadBuffer() const = 0;
	};
}
