// File /Engine/IO/Hardware/WindowsFileDevicePlatform.h
// This file is a part of PenFramework Project
// https://github.com/PenNineCat/PenFramework
// 
// Copyright (C) 2025 - Present PenNineCat. All rights reserved
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// This is an internally dependent file

#pragma once

#include <coroutine>
#include <expected>
#include "../Path.h"
#include "../URI.h"
#include "../IInputStream.h"
#include "../IOutputStream.h"
#include "../../Utils/Flag.hpp"
namespace PenFramework::PenEngine::Internal
{
	// @todo Async接口设计
	class WindowsFileDeviceAsyncOperation
	{
	public:
		class Awaiter
		{
			auto await_suspend(std::coroutine_handle<> handle) noexcept
			{

			}
			auto await_ready() const noexcept
			{

			}
			auto await_resume() noexcept
			{

			}
		};

		auto operator co_await() const noexcept
		{

		}
	private:
	};

	class WindowsFileDevice
	{
	public:
		constexpr static uint32_t ChunkSize = 4 * 1024ul; // 4KB
		constexpr static uint64_t MaxBlockSize = 32ull * 1024ull * 1024ull; // 32MB

		//@todo
		//enum class MemoryPolicy : U8
		//{
		//	ImmediatelyAllocate,
		//	LargePoolAllocate,
		//};

		enum class OperationResult : U8
		{
			Success,
			InvalidMode, // 打开模式与操作不匹配，例如尝试以只读模式写入数据
			InvalidPath, // 路径无效，例如路径格式错误或路径长度超过系统限制
			AccessDenied, // 权限不足，例如没有足够的权限访问文件或目录
			TargetAlreadyExists, // 目标已存在，例如尝试创建一个已经存在的文件或目录
			TargetInvalid, // 目标无效，例如目标路径指向一个不存在的文件或目录，或者目标路径格式错误
			TargetNotFound, // 目标未找到，例如尝试访问一个不存在的文件或目录
			TargetNotOpened, // 目标未打开，例如尝试对一个未成功打开的文件进行读写操作
			IOFailure, // 输入输出错误，例如磁盘故障导致的读写失败
			NativeSystemFailure, // 本地系统调用失败，通常无法在应用程序内解决
			Unknown // 未知错误，无法归类到其他错误类型中
		};

		enum class FileDeviceMode : U16
		{
			None = 0,

			WriteOnly = 1 << 0,
			ReadOnly = 1 << 1,

			WriteAndRead = WriteOnly | ReadOnly,

			Text = 1 << 2,
			Binary = 1 << 3,

			Append = 1 << 4,

			NewOnly = 1 << 5,
			ExistingOnly = 1 << 6,
			IgnoreIsExist = NewOnly | ExistingOnly,

			EnableAsyncOperation = 1 << 7,
			Truncate = 1 << 8,
			WithoutBuffer = 1 << 9,
		};

		DECL_ENUM_FLAG_FRIEND_TYPE(FileDeviceMode)

			using HANDLE = void*;
		using DWORD = unsigned long;

		WindowsFileDevice() noexcept = default;

		explicit WindowsFileDevice(FileDeviceModeFlag mode);
		WindowsFileDevice(Path path, FileDeviceModeFlag mode);
		WindowsFileDevice(const URI& uri, FileDeviceModeFlag mode);

		~WindowsFileDevice() noexcept;

		// @todo
		//WindowsFileDevicePlatform& SetMode() noexcept;
		//WindowsFileDevicePlatform& SetPath(const Path& path);
		//WindowsFileDevicePlatform& SetPath(const URI& uri);
		//WindowsFileDevicePlatform& SetMemoryPolicy();
		//WindowsFileDevicePlatform& SetMemoryPool();

		[[nodiscard]] OperationResult Open();
		[[nodiscard]] OperationResult Open(FileDeviceModeFlag mode);
		[[nodiscard]] bool Close();

		[[nodiscard]] OperationResult WriteFrom(const IOutputStream& stream, Usize len);
		[[nodiscard]] OperationResult WriteFrom(const U8* data, Usize len);
		[[nodiscard]] OperationResult WriteAllFrom(const IOutputStream& stream);

		std::expected<Usize, OperationResult> ReadTo(U8* buffer, Usize reqLen);
		std::expected<Usize, OperationResult> ReadTo(IInputStream& stream, Usize reqLen);
		std::expected<Usize, OperationResult> ReadAllTo(IInputStream& stream);

		[[nodiscard]] OperationResult FlushBuffer();

		[[nodiscard]] bool Exists() const;
		[[nodiscard]] bool IsReadOnly() const;
		[[nodiscard]] OperationResult Rename(StringView name);
		[[nodiscard]] OperationResult Move(const Path& target, bool overwrite = false);
		[[nodiscard]] OperationResult Copy(const Path& target, bool overwrite = false) const;

		[[nodiscard]] OperationResult Remove();
		[[nodiscard]] OperationResult MoveToTrash();

		[[nodiscard]] static OperationResult Remove(const Path& path);
		[[nodiscard]] static OperationResult MoveToTrash(const Path& path);

		std::expected<Usize, OperationResult> FileSize() const;

		void Resize(Usize size);
	private:
		OperationResult InternalSyncWrite(const U8* data, Usize len) const;
		std::expected<Usize, OperationResult> InternalSyncRead(U8* buffer, Usize reqLen) const;

		std::vector<U8> m_syncBuffer;

		Path m_path;

		bool m_opening = false;
		FileDeviceModeFlag m_mode = FileDeviceMode::None;
		HANDLE m_handle = nullptr;

		// Memory Object Pool m_pool;
	};
}