// File /Engine/DebugTools/Verify.hpp
// This file is a part of PenFramework Project
// https://github.com/PenNineCat/PenFramework
// 
// Copyright (C) 2025 - Present PenNineCat. All rights reserved
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.
#pragma once

#include <utility>
#include <crtdbg.h>

#ifdef _DEBUG
#ifndef _MSC_VER
#warning "PenFramework Internal Checker need MSVC Environment in current SDK Version, and now it uses assert."
#define DEBUG_VERIFY_REPORT(cond,message) \
	if(!(cond)) \
		assert(message)
#else
#define DEBUG_VERIFY_REPORT(cond,message) \
	if(!(cond)) \
	{ \
	 	(void) ((1 != _CrtDbgReport(_CRT_ASSERT,__FILE__,__LINE__,nullptr,"%s",message)) || (_CrtDbgBreak(), 0)); \
		__fastfail(5); \
		std::unreachable(); \
	} 
#endif // !_MSC_VER

#else
#define DEBUG_VERIFY_REPORT(cond,message)
#endif // _DEBUG

namespace PenFramework::PenEngine
{

}
