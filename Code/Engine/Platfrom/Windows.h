// File /Engine/Environment/Win32Environment.h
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
#include <vector>
#include <Windows.h> // 基本Windows API
#include <windowsx.h> // 扩展Windows API
#include <wrl/client.h> // ComPtr

namespace PenFramework::PenEngine
{
	template <typename T>
	using ComPtr = Microsoft::WRL::ComPtr<T>;

    class Win32HandleGuard
    {
    public:
        explicit Win32HandleGuard(std::initializer_list<HANDLE> handles)
            : m_handles(handles){}

        ~Win32HandleGuard() noexcept
        {
            for (HANDLE h : m_handles)
            {
                if (h != INVALID_HANDLE_VALUE && h != nullptr)
                {
                    CloseHandle(h);
                }
            }
        }

        Win32HandleGuard(const Win32HandleGuard&) = delete;
        Win32HandleGuard& operator=(const Win32HandleGuard&) = delete;

        Win32HandleGuard(Win32HandleGuard&& other) noexcept
            : m_handles(std::move(other.m_handles))
        {
            other.m_handles.clear();
        }

        Win32HandleGuard& operator=(Win32HandleGuard&& other) noexcept
        {
            if (this != &other)
            {
                // 先释放自己当前持有的句柄
                for (HANDLE h : m_handles)
                {
                    if (h != INVALID_HANDLE_VALUE && h != nullptr)
                    {
                        CloseHandle(h);
                    }
                }

                // 接管 other 的句柄
                m_handles = std::move(other.m_handles);
                other.m_handles.clear();
            }
            return *this;
        }

    private:
        std::vector<HANDLE> m_handles;
    };
}