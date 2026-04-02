// File /Engine/IO/Hardware/WindowsFileDevice.cpp
// This file is a part of PenFramework Project
// https://github.com/PenNineCat/PenFramework
// 
// Copyright (C) 2025 - Present PenNineCat. All rights reserved
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// This is an internally dependent file

#include "../../Platfrom/Windows.h"
#include "../../Platfrom/ComInitalizer.hpp"
#include "../../Utils/ResourceScopeGuard.hpp"
#include "WindowsFileDevice.h"
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>

namespace PenFramework::PenEngine::Internal
{
	class InternalComFileOperationProgressSink : public IFileOperationProgressSink
	{
	public:
		InternalComFileOperationProgressSink() noexcept = default;
		virtual ~InternalComFileOperationProgressSink() noexcept = default;
		virtual HRESULT STDMETHODCALLTYPE QueryInterface(const IID& riid, void** ppvObject) noexcept override
		{
			if (ppvObject == nullptr)
				return E_POINTER;

			if (riid == __uuidof(IUnknown))
			{
				*ppvObject = static_cast<IUnknown*>(this);
				AddRef();
				return S_OK;
			}
			if (riid == __uuidof(IFileOperationProgressSink))
			{
				*ppvObject = static_cast<IFileOperationProgressSink*>(this);
				AddRef();
				return S_OK;
			}
			*ppvObject = nullptr;
			return E_NOINTERFACE;
		}
		virtual ULONG STDMETHODCALLTYPE AddRef() noexcept override
		{
			// 这个接口是单线程使用的，不需要原子操作
			return ++m_refCount;
		}
		virtual ULONG STDMETHODCALLTYPE Release() noexcept override
		{
			if (--m_refCount != 0)
				return m_refCount;

			delete this;
			return 0;
		}
		virtual HRESULT STDMETHODCALLTYPE StartOperations() noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE FinishOperations(HRESULT hrResult) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PreRenameItem(DWORD dwFlags, IShellItem* psiItem, LPCWSTR pszNewName) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PostRenameItem(DWORD dwFlags, IShellItem* psiItem, LPCWSTR pszNewName, HRESULT hrRename,
														 IShellItem* psiNewlyCreated) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PreMoveItem(DWORD dwFlags, IShellItem* psiItem, IShellItem* psiDestinationFolder,
													  LPCWSTR pszNewName) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PostMoveItem(DWORD dwFlags, IShellItem* psiItem, IShellItem* psiDestinationFolder,
													   LPCWSTR pszNewName, HRESULT hrMove, IShellItem* psiNewlyCreated) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PreCopyItem(DWORD dwFlags, IShellItem* psiItem, IShellItem* psiDestinationFolder,
													  LPCWSTR pszNewName) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PostCopyItem(DWORD dwFlags, IShellItem* psiItem, IShellItem* psiDestinationFolder,
													   LPCWSTR pszNewName, HRESULT hrCopy, IShellItem* psiNewlyCreated) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PreDeleteItem(DWORD dwFlags, IShellItem* psiItem) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PostDeleteItem(DWORD dwFlags, IShellItem* psiItem, HRESULT hrDelete,
														 IShellItem* psiNewlyCreated) noexcept override
		{
			m_deleteResult = hrDelete;
			if (psiNewlyCreated)
			{
				Wch* pszName = nullptr;
				psiNewlyCreated->GetDisplayName(SIGDN_FILESYSPATH, &pszName);
				if (pszName)
				{
					m_deleteTargetPath.ConvertDirect(pszName);
					CoTaskMemFree(pszName);
				}
			}
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PreNewItem(DWORD dwFlags, IShellItem* psiDestinationFolder, LPCWSTR pszNewName) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PostNewItem(DWORD dwFlags, IShellItem* psiDestinationFolder, LPCWSTR pszNewName,
													  LPCWSTR pszTemplateName, DWORD dwFileAttributes, HRESULT hrNew, IShellItem* psiNewItem) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE UpdateProgress(UINT iWorkTotal, UINT iWorkSoFar) noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE ResetTimer() noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE PauseTimer() noexcept override
		{
			return S_OK;
		}
		virtual HRESULT STDMETHODCALLTYPE ResumeTimer() noexcept override
		{
			return S_OK;
		}
	
		HRESULT DeleteResult() const noexcept
		{
			return m_deleteResult;
		}
	private:
		Path m_deleteTargetPath;
		HRESULT m_deleteResult = E_FAIL;
		ULONG m_refCount = 1;
	};

	WindowsFileDevice::WindowsFileDevice(FileDeviceModeFlag mode) : m_mode(mode)
	{
	}

	WindowsFileDevice::WindowsFileDevice(Path path,
										 FileDeviceModeFlag mode) : m_path(std::move(path)), m_mode(mode)
	{
	}

	WindowsFileDevice::WindowsFileDevice(const URI& uri,
										 FileDeviceModeFlag mode) : m_path(uri.ToLocalPath()), m_mode(mode)
	{
	}

	WindowsFileDevice::~WindowsFileDevice() noexcept
	{
		void(Close());
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::Open()
	{
		return Open(m_mode);
	}

	WindowsFileDevice::OperationResult
		WindowsFileDevice::Open(FileDeviceModeFlag mode)
	{
		if (m_mode == FileDeviceMode::None)
			return OperationResult::InvalidMode;

		if (m_path.Empty())
			return OperationResult::InvalidPath;

		if (m_mode & (FileDeviceMode::Append | FileDeviceMode::NewOnly))
			m_mode |= FileDeviceMode::WriteOnly;

		m_mode = mode;

		DWORD sharedMode = FILE_SHARE_READ | FILE_SHARE_WRITE;

		DWORD accessRights = 0;
		if (mode & FileDeviceMode::ReadOnly)
			accessRights |= GENERIC_READ;
		if (mode & FileDeviceMode::WriteOnly)
			accessRights |= GENERIC_WRITE;

		DWORD creation = 0;
		if (mode & FileDeviceMode::NewOnly)
			creation = CREATE_NEW;
		else
		{
			if (mode & FileDeviceMode::WriteOnly && !(mode & FileDeviceMode::ExistingOnly))
				creation = OPEN_ALWAYS;
			else
				creation = OPEN_EXISTING;
		}

		DWORD attribute = FILE_ATTRIBUTE_NORMAL;
		if (mode & FileDeviceMode::EnableAsyncOperation)
			attribute |= FILE_FLAG_OVERLAPPED;

		m_handle = CreateFile(m_path.ToString<Wch>().Data(), accessRights, sharedMode, nullptr, creation, attribute, nullptr);
		if (m_handle == INVALID_HANDLE_VALUE)
			return OperationResult::TargetNotFound;

		if (mode & FileDeviceMode::Truncate)
			Resize(0);

		return OperationResult::Success;
	}

	bool WindowsFileDevice::Close()
	{
		if (!m_opening)
			return true;
		bool res = FlushBuffer() == OperationResult::Success;

		if (m_handle != nullptr && m_handle != INVALID_HANDLE_VALUE)
		{
			bool r1 = CloseHandle(m_handle) == TRUE;
			res = r1 && res;
			m_handle = nullptr;
		}

		m_opening = false;
		return res;
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::WriteFrom(const IOutputStream& stream, Usize len)
	{
		auto [data, size] = stream.ReadBuffer();
		return WriteFrom(data, std::min(size, len));
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::WriteFrom(const U8* data, Usize len)
	{
		bool useBuffer = !(m_mode & FileDeviceMode::WithoutBuffer);
		if (useBuffer && m_syncBuffer.size() + len > ChunkSize)
			if (OperationResult flushResult = FlushBuffer(); flushResult != OperationResult::Success)
				return flushResult;
		if (!useBuffer || len > ChunkSize)
			return InternalSyncWrite(data, len);

		m_syncBuffer.reserve(m_syncBuffer.size() + len);
		m_syncBuffer.insert(m_syncBuffer.end(), data, data + len);
		return OperationResult::Success;
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::WriteAllFrom(const IOutputStream& stream)
	{
		auto [data, size] = stream.ReadBuffer();
		return WriteFrom(data, size);
	}

	std::expected<Usize, WindowsFileDevice::OperationResult> WindowsFileDevice::ReadTo(U8* buffer,
																					   Usize reqLen)
	{
		if (buffer == nullptr || reqLen == 0)
			return std::unexpected(OperationResult::TargetInvalid);
		if (OperationResult flushResult = FlushBuffer(); flushResult != OperationResult::Success)
			return std::unexpected(flushResult);

		return InternalSyncRead(buffer, reqLen);
	}

	std::expected<Usize, WindowsFileDevice::OperationResult> WindowsFileDevice::ReadTo(IInputStream& stream,
																					   Usize reqLen)
	{
		std::expected<Usize, OperationResult> res = ReadTo(stream.PrepareBuffer(reqLen), reqLen);
		if (res.has_value())
			stream.SetActualBufferLen(res.value());
		return res;
	}

	std::expected<Usize, WindowsFileDevice::OperationResult> WindowsFileDevice::ReadAllTo(
		IInputStream& stream)
	{
		std::expected<Usize, OperationResult> res = FileSize();

		if (!res.has_value())
			return res;

		Usize size = res.value();
		return ReadTo(stream.PrepareBuffer(size), size);
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::FlushBuffer()
	{
		if (OperationResult ret = InternalSyncWrite(m_syncBuffer.data(), m_syncBuffer.size()); ret != OperationResult::Success)
			return ret;

		m_syncBuffer.clear();
		return OperationResult::Success;
	}

	bool WindowsFileDevice::Exists() const
	{
		if (m_opening)
			return true;

		return GetFileAttributes(m_path.ToString<Wch>().Data()) != INVALID_FILE_ATTRIBUTES;
	}

	bool WindowsFileDevice::IsReadOnly() const
	{
		if (m_opening)
			return true;

		return GetFileAttributes(m_path.ToString<Wch>().Data()) & FILE_ATTRIBUTE_READONLY;
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::Rename(StringView name)
	{
		Path newPath = m_path;
		newPath.ReplaceFilename(Path(name));

		if (MoveFile(m_path.ToString<Wch>().Data(), newPath.ToString<Wch>().Data()))
		{
			m_path = std::move(newPath);
			return OperationResult::Success;
		}

		switch (GetLastError())
		{
		case ERROR_ACCESS_DENIED:
			return OperationResult::AccessDenied;
		case ERROR_FILE_NOT_FOUND:
		case ERROR_PATH_NOT_FOUND:
			return OperationResult::TargetNotFound;
		case ERROR_ALREADY_EXISTS:
			return OperationResult::TargetAlreadyExists;
		default:
			return OperationResult::Unknown;
		}
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::Move(const Path& target, bool overwrite)
	{
		if (MoveFileEx(m_path.ToString<Wch>().Data(), target.ToString<Wch>().Data(), overwrite ? MOVEFILE_COPY_ALLOWED | MOVEFILE_REPLACE_EXISTING : MOVEFILE_COPY_ALLOWED))
		{
			m_path = target;
			return OperationResult::Success;
		}

		switch (GetLastError())
		{
		case ERROR_ACCESS_DENIED:
			return OperationResult::AccessDenied;
		case ERROR_FILE_NOT_FOUND:
		case ERROR_PATH_NOT_FOUND:
			return OperationResult::TargetNotFound;
		case ERROR_ALREADY_EXISTS:
			return OperationResult::TargetAlreadyExists;
		default:
			return OperationResult::Unknown;
		}
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::Copy(const Path& target, bool overwrite) const
	{
		if (CopyFile(m_path.ToString<Wch>().Data(), target.ToString<Wch>().Data(), !overwrite))
			return OperationResult::Success;

		switch (GetLastError())
		{
		case ERROR_FILE_NOT_FOUND:
			return OperationResult::TargetNotFound;
		case ERROR_ACCESS_DENIED:
			return OperationResult::AccessDenied;
		case ERROR_ENCRYPTION_FAILED:
			return OperationResult::TargetInvalid;
		default:
			return OperationResult::Unknown;
		}
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::Remove()
	{
		// SHFILEOPSTRUCT要求路径以\0\0结尾，因为其设计支持多个路径，例如C:\xxx\xxx\0C:\xxx\xxx\xx\0\0
		BasicString<Wch> from = m_path.ToString<Wch>() + L'\0';

		SHFILEOPSTRUCT desc = {};

		desc.wFunc = FO_DELETE;
		desc.pFrom = from.Data();
		desc.fFlags = FOF_NO_UI;

		// 这个函数的返回值居然是不可信的
		// https://learn.microsoft.com/zh-cn/windows/win32/api/shellapi/nf-shellapi-shfileoperationa\
		// 摘自MSDN：
		// 不要将 GetLastError 用于此函数的返回值。
		// 为了检查非零值以进行故障排除，它们主要映射到 Winerror.h 中定义的值。 
		// 但是，它的几个可能的返回值基于预 Win32 错误代码，在某些情况下，它重叠后面的 Winerror.h 值而不匹配其含义。
		// 此处详细介绍了这些特定值，这些特定值的 仅 这些含义应通过 Winerror.h 代码接受。 但是，这些值随以下警告一起提供：
		//·这些代码是预 Win32 错误代码，在任何公共头文件中不再受支持或定义。 若要使用它们，必须自行定义它们或与数值进行比较。
		//·这些错误代码可能会更改，并且以前已执行此操作。
		//·这些值仅作为调试方面的帮助提供。 不应将其视为明确的。

		// 似乎只有切换到Com接口才能通过HRESULT获得可靠的错误码，但是Com接口的使用又过于繁琐了，目前暂时没有更好的选择了

		//case DE_ACCESSDENIEDSRC:
		//	return OperationResult::AccessDenied;
		//case DE_INVALIDFILES:
		//case DE_ROOTDIR:
		//	return OperationResult::InvalidPath;
		if (!SHFileOperation(&desc))
			return OperationResult::Unknown;

		m_opening = false;
		return OperationResult::Success;
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::MoveToTrash()
	{
		if (Close() == false)
			return OperationResult::IOFailure;

		IFileOperation* fileOperation = nullptr;
		IShellItem* item = nullptr;
		IFileOperationProgressSink* sink = nullptr;

		ResourceScopeGuard resourceReleasor(
			[&]()
			{
				if (fileOperation)
					fileOperation->Release();
				if (item)
					item->Release();
				if(sink)
					sink->Release();
			});

		//  S_OK
		//	已成功创建指定对象类的实例。
		//	REGDB_E_CLASSNOTREG
		//	指定的类未在注册数据库中注册。 还可以指示 在 CLSCTX 枚举中请求的服务器类型未注册，或者注册表中服务器类型的值已损坏。
		//	CLASS_E_NOAGGREGATION
		//	此类不能作为聚合的一部分创建。
		//	E_NOINTERFACE
		//	指定的类不实现请求的接口，或者控制 IUnknown 不公开请求的接口。
		//	E_POINTER
		//	ppv 参数为 NULL。

		// result的理论值应该是S_OK，因为其他错误值都代表系统故障
		HRESULT result = CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&fileOperation));

		if (fileOperation == nullptr || FAILED(result))
			return OperationResult::NativeSystemFailure;

		fileOperation->SetOperationFlags(FOF_ALLOWUNDO | FOF_NO_UI | FOFX_RECYCLEONDELETE);

		result = SHCreateItemFromParsingName(m_path.ToString<Wch>().Data(), nullptr, IID_PPV_ARGS(&item));
		if (item == nullptr)
			return OperationResult::TargetNotFound;

		sink = new InternalComFileOperationProgressSink();

		result = fileOperation->DeleteItem(item,sink);
		if (FAILED(result))
			return OperationResult::IOFailure;

		result = fileOperation->PerformOperations();
		if (FAILED(result))
			return OperationResult::IOFailure;

		if(FAILED(static_cast<InternalComFileOperationProgressSink*>(sink)->DeleteResult()))
			return OperationResult::IOFailure;

		m_opening = false;
		m_path = {};

		return OperationResult::Success;
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::Remove(const Path& path)
	{
		ComInitializer initializer;

		IFileOperation* fileOperation = nullptr;
		IShellItem* item = nullptr;

		ResourceScopeGuard resourceReleasor(
			[&]()
			{
				if (fileOperation)
					fileOperation->Release();
				if (item)
					item->Release();
			});

		HRESULT result = CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&fileOperation));

		if (fileOperation == nullptr || FAILED(result))
			return OperationResult::NativeSystemFailure;

		fileOperation->SetOperationFlags(FOF_NO_UI);

		result = SHCreateItemFromParsingName(path.ToString<Wch>().Data(), nullptr, IID_PPV_ARGS(&item));
		if (item == nullptr)
			return OperationResult::TargetNotFound;

		result = fileOperation->DeleteItem(item, nullptr);
		if (FAILED(result))
			return OperationResult::IOFailure;

		return OperationResult::Success;
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::MoveToTrash(const Path& path)
	{
		IFileOperation* fileOperation = nullptr;
		IShellItem* item = nullptr;

		ResourceScopeGuard resourceReleasor(
			[&]()
			{
				if (fileOperation)
					fileOperation->Release();
				if (item)
					item->Release();
			});

		//  S_OK
		//	已成功创建指定对象类的实例。
		//	REGDB_E_CLASSNOTREG
		//	指定的类未在注册数据库中注册。 还可以指示 在 CLSCTX 枚举中请求的服务器类型未注册，或者注册表中服务器类型的值已损坏。
		//	CLASS_E_NOAGGREGATION
		//	此类不能作为聚合的一部分创建。
		//	E_NOINTERFACE
		//	指定的类不实现请求的接口，或者控制 IUnknown 不公开请求的接口。
		//	E_POINTER
		//	ppv 参数为 NULL。

		// result的理论值应该是S_OK，因为其他错误值都代表系统故障
		HRESULT result = CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&fileOperation));

		if (fileOperation == nullptr || FAILED(result))
			return OperationResult::NativeSystemFailure;

		fileOperation->SetOperationFlags(FOF_ALLOWUNDO | FOF_NO_UI | FOFX_RECYCLEONDELETE);

		result = SHCreateItemFromParsingName(path.ToString<Wch>().Data(), nullptr, IID_PPV_ARGS(&item));
		if (item == nullptr)
			return OperationResult::TargetNotFound;

		result = fileOperation->DeleteItem(item, nullptr);
		if (FAILED(result))
			return OperationResult::IOFailure;

		return OperationResult::Success;
	}

	std::expected<Usize, WindowsFileDevice::OperationResult> WindowsFileDevice::FileSize() const
	{
		if (m_opening)
		{
			LARGE_INTEGER liSize;
			GetFileSizeEx(m_handle, &liSize);

			// 都成功打开文件了，不可能失败
			return liSize.QuadPart;
		}

		WIN32_FILE_ATTRIBUTE_DATA fileInfo = {};

		if (GetFileAttributesEx(m_path.ToString<Wch>().Data(), GetFileExInfoStandard, &fileInfo))
			return  (static_cast<ULONGLONG>(fileInfo.nFileSizeHigh) << 32) | fileInfo.nFileSizeLow;

		switch (GetLastError())
		{
		case ERROR_FILE_NOT_FOUND:
		case ERROR_PATH_NOT_FOUND:
			return std::unexpected(OperationResult::TargetNotFound);
		case ERROR_INVALID_DRIVE:
		case ERROR_INVALID_NAME:
			return std::unexpected(OperationResult::InvalidPath);
		case ERROR_ACCESS_DENIED:
			return std::unexpected(OperationResult::AccessDenied);
		default:
			return std::unexpected(OperationResult::Unknown);
		}
	}

	void WindowsFileDevice::Resize(Usize size)
	{
		m_syncBuffer.resize(size);
	}

	WindowsFileDevice::OperationResult WindowsFileDevice::InternalSyncWrite(const U8* data, Usize len) const
	{
		if (m_handle == nullptr || m_handle == INVALID_HANDLE_VALUE)
			return OperationResult::TargetNotOpened;

		struct OverLapGuard
		{
			~OverLapGuard()
			{
				if (Handle != nullptr && Handle != INVALID_HANDLE_VALUE)
					CloseHandle(Handle);
			}
			HANDLE Handle;
		};

		size_t lenToWrite = len;
		size_t writtenLen = 0;
		if (m_mode & FileDeviceMode::EnableAsyncOperation)
		{
			// 如果当前是一个异步句柄，将其以Event阻塞的形式保持同步
			do
			{
				DWORD currentBlockSize = static_cast<DWORD>(std::min(lenToWrite - writtenLen, MaxBlockSize));
				DWORD bytesWritten = 0;
				OVERLAPPED overlap = {};

				HANDLE event = CreateEvent(nullptr, TRUE, FALSE, nullptr);;
				if (event == nullptr)
					return OperationResult::IOFailure;
				overlap.hEvent = event;

				OverLapGuard guard{ .Handle = overlap.hEvent };

				if (!WriteFile(m_handle, data + writtenLen, currentBlockSize, &bytesWritten, &overlap))
				{
					if (GetLastError() == ERROR_IO_PENDING)
					{
						WaitForSingleObject(overlap.hEvent, INFINITE);
						if (!GetOverlappedResult(m_handle, &overlap, &bytesWritten, FALSE))
							return OperationResult::IOFailure;
					}
					else
						return OperationResult::IOFailure;
				}
				if (bytesWritten == 0) break;
				writtenLen += bytesWritten;
			} while (writtenLen < len);

			return writtenLen == len ? OperationResult::Success : OperationResult::IOFailure;
		}

		do
		{
			DWORD currentBlockSize = static_cast<DWORD>(std::min(lenToWrite - writtenLen, MaxBlockSize));
			DWORD bytesWritten = 0;
			if (!WriteFile(m_handle, data + writtenLen, currentBlockSize, &bytesWritten, nullptr))
				if (writtenLen == 0)
					return OperationResult::IOFailure;
			if (writtenLen == 0)
				break;
			writtenLen += bytesWritten;
			lenToWrite -= bytesWritten;
		} while (writtenLen < len);
		return writtenLen == len ? OperationResult::Success : OperationResult::IOFailure;
	}

	std::expected<Usize, WindowsFileDevice::OperationResult> WindowsFileDevice::InternalSyncRead(U8* buffer, Usize reqLen) const
	{
		if (m_handle == nullptr || m_handle == INVALID_HANDLE_VALUE)
			return std::unexpected(OperationResult::TargetNotOpened);

		struct OverLapGuard
		{
			~OverLapGuard()
			{
				if (Handle != nullptr && Handle != INVALID_HANDLE_VALUE)
					CloseHandle(Handle);
			}
			HANDLE Handle;
		};

		Usize bytesToRead = reqLen;
		Usize totalRead = 0;

		if (m_mode & FileDeviceMode::EnableAsyncOperation)
		{
			do
			{
				DWORD blockSize = static_cast<DWORD>(std::min(bytesToRead, MaxBlockSize));
				DWORD bytesRead;

				OVERLAPPED overlap = {};
				HANDLE event = CreateEvent(nullptr, TRUE, FALSE, nullptr);;
				if (event == nullptr)
					return std::unexpected(OperationResult::IOFailure);
				overlap.hEvent = event;

				OverLapGuard guard{ .Handle = overlap.hEvent };

				if (!ReadFile(m_handle, buffer + totalRead, blockSize, &bytesRead, &overlap))
				{
					if (GetLastError() == ERROR_IO_PENDING)
					{
						WaitForSingleObject(overlap.hEvent, INFINITE);
						if (!GetOverlappedResult(m_handle, &overlap, &bytesRead, FALSE))
							return std::unexpected(OperationResult::IOFailure);
					}
					if (totalRead == 0)
						return std::unexpected(OperationResult::IOFailure);
					break;
				}
				if (bytesRead == 0)
					break;
				totalRead += bytesRead;
				bytesToRead -= bytesRead;
			} while (totalRead < reqLen);
			return totalRead;
		}

		do
		{
			DWORD blockSize = static_cast<DWORD>(std::min(bytesToRead, MaxBlockSize));
			DWORD bytesRead;
			if (!ReadFile(m_handle, buffer + totalRead, blockSize, &bytesRead, nullptr))
			{
				if (totalRead == 0)
					return std::unexpected(OperationResult::IOFailure);;
				break;
			}
			if (bytesRead == 0)
				break;
			totalRead += bytesRead;
			bytesToRead -= bytesRead;
		} while (totalRead < reqLen);
		return totalRead;
	}

}