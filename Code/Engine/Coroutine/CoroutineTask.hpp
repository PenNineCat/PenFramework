// File /Engine/Coroutine/CoroutineTask.hpp
// This file is a part of PenFramework Project
// https://github.com/PenNineCat/PenFramework
// 
// Copyright (C) 2025 - Present PenNineCat. All rights reserved
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include <coroutine>

namespace PenFramework::PenEngine
{
	template <typename Ret>
	class CoroutineTask
	{
	public:
		class Promise
		{
		public:
			CoroutineTask get_return_object()
			{
				return CoroutineTask(std::coroutine_handle<Promise>::from_promise(*this));
			}

			static std::suspend_always initial_suspend() noexcept { return {}; }
			static std::suspend_never final_suspend() noexcept { return {}; }

			void unhandled_exception();

			void return_value(std::conditional_t<sizeof(Ret) <= 16 && std::is_trivially_copyable_v<Ret>, Ret, const Ret&> v)
			{
				m_v = v;
			}

			std::suspend_always yield_value(std::conditional_t<sizeof(Ret) <= 16 && std::is_trivially_copyable_v<Ret>, Ret, const Ret&> v)
			{
				m_v = v;
				return {};
			}

			Ret& Get()
			{
				return m_v;
			}
		private:
			Ret m_v;
		};

		using promise_type = Promise;

		explicit CoroutineTask(std::coroutine_handle<Promise> coroutine) :m_handle(coroutine) {}

		Ret Get()
		{
			m_handle.resume();
			return m_handle.promise().Get();
		}

		explicit operator bool() const noexcept
		{
			return !m_handle.done();
		}

		bool Done() const noexcept
		{
			return m_handle.done();
		}

		void Resume() const { m_handle.resume(); }
	private:
		std::coroutine_handle<Promise> m_handle;
	};

	template <>
	class CoroutineTask<void>
	{
	public:
		class Promise
		{
			CoroutineTask get_return_object()
			{
				return CoroutineTask(std::coroutine_handle<Promise>::from_promise(*this));
			}

			static std::suspend_always initial_suspend() noexcept { return {}; }
			static std::suspend_never final_suspend() noexcept { return {}; }
		};
		using promise_type = Promise;

		explicit CoroutineTask(std::coroutine_handle<Promise> coroutine) :m_handle(coroutine) {}

		void unhandled_exception();

		static void return_void() {}
		static std::suspend_always yield_void() { return {}; }

		explicit operator bool() const noexcept
		{
			return !m_handle.done();
		}

		bool Done() const noexcept
		{
			return m_handle.done();
		}

		void Resume() const { m_handle.resume(); }
	private:
		std::coroutine_handle<Promise> m_handle;
	};
}