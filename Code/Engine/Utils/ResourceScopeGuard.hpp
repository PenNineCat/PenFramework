// File /Engine/Utils/ResourceScopeGuard.hpp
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

namespace PenFramework::PenEngine
{
	template <typename F>
	class ResourceScopeGuard
	{
	public:
		explicit ResourceScopeGuard(F&& func) : m_func(std::forward<F>(func)), m_active(true) {}
		~ResourceScopeGuard() { if (m_active) m_func(); }

		ResourceScopeGuard(const ResourceScopeGuard&) = delete;
		ResourceScopeGuard& operator=(const ResourceScopeGuard&) = delete;

		ResourceScopeGuard(ResourceScopeGuard&& other) noexcept : m_func(std::move(other.m_func)), m_active(other.m_active)
		{
			other.m_active = false;
		}

		ResourceScopeGuard& operator=(ResourceScopeGuard&& other) noexcept
		{
			if (this != &other)
			{
				if (m_active) m_func();
				m_func = std::move(other.m_func);
				m_active = other.m_active;
				other.m_active = false;
			}
			return *this;
		}

		void Dismiss() { m_active = false; }

	private:
		F m_func;
		bool m_active;
	};
}