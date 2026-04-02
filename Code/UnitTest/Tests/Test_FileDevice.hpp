// File /UnitTest/Tests/Test_FileDevice.hpp
// This file is a part of PenFramework Project
// https://github.com/PenNineCat/PenFramework
// 
// Copyright (C) 2025 - Present PenNineCat. All rights reserved
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "../../Engine/IO/FileDevice.h"
#include "../UnitTestFramework.h"
#include <fstream>
#include <iostream>
#include "../../Engine/String/Format.hpp"

namespace PenFramework::UnitTest
{
	UNIT_TEST_AREA_BEGIN(TestWindowsFileDevice)
	{
		using namespace PenEngine;
		UNIT_TEST_MESSAGE("开始测试 WindowsFileDevice")

		// 定义测试用的临时文件路径
			Path test_file = "test_unit_fd.dat";
		Path test_file_txt = "test_unit_fd.txt";
		Path test_file_rename = "test_unit_fd_renamed.dat";

		// ==========================================
		// 1. 基本功能测试
		// ==========================================

		// 1.1 构造与析构
		UNIT_TEST_CHECKPOINT("构造与基本状态")
		{
			FileDevice fd;
		}

		// 1.2 写入与读取 (Binary)
		UNIT_TEST_CHECKPOINT("二进制写入与读取")
		{
			// 准备数据
			std::vector<U8> write_data = { 0x00, 0x01, 0x02, 0xFF, 0xFE };
			std::vector<U8> read_data(5, 0);

			// 写入
			{
				FileDevice fd(test_file, FileDevice::FileDeviceMode::WriteOnly | FileDevice::FileDeviceMode::Binary | FileDevice::FileDeviceMode::NewOnly);
				FileDevice::OperationResult res = fd.Open();
				UNIT_TEST_CONDITION("打开文件成功", res == FileDevice::OperationResult::Success)

					if (res == FileDevice::OperationResult::Success)
					{
						auto write_res = fd.WriteFrom(write_data.data(), write_data.size());
						UNIT_TEST_CONDITION("写入数据成功", write_res == FileDevice::OperationResult::Success)
							fd.Close();
					}
			}

			// 读取
			{
				FileDevice fd(test_file, FileDevice::FileDeviceMode::ReadOnly | FileDevice::FileDeviceMode::Binary);
				FileDevice::OperationResult res = fd.Open();
				UNIT_TEST_CONDITION("打开文件成功", res == FileDevice::OperationResult::Success)

					if (res == FileDevice::OperationResult::Success)
					{
						std::expected<Usize, Internal::WindowsFileDevice::OperationResult> readRes = fd.ReadTo(
							read_data.data(), read_data.size());
						UNIT_TEST_CONDITION("读取操作成功", readRes.has_value() && readRes.value() == read_data.size())
							UNIT_TEST_CONDITION("读取长度正确", readRes.has_value() && readRes.value() == write_data.size())
							UNIT_TEST_CONDITION("数据内容一致", read_data == write_data)
							fd.Close();
					}
			}
		}

		// 1.3 文本模式与追加
		UNIT_TEST_CHECKPOINT("文本模式与追加写入")
		{
			String content = "Hello PenEngine";

			// 首次写入
			{
				FileDevice fd(test_file_txt, FileDevice::FileDeviceMode::WriteOnly | FileDevice::FileDeviceMode::Text | FileDevice::FileDeviceMode::NewOnly);
				UNIT_TEST_CONDITION("创建文本文件", fd.Open() == FileDevice::OperationResult::Success)
					fd.WriteFrom(reinterpret_cast<const U8*>(content.Data()), content.Size());
				fd.Close();
			}

			// 追加写入
			{
				String append_content = " Append";
				FileDevice fd(test_file_txt, FileDevice::FileDeviceMode::WriteOnly | FileDevice::FileDeviceMode::Text | FileDevice::FileDeviceMode::Append);
				UNIT_TEST_CONDITION("以追加模式打开", fd.Open() == FileDevice::OperationResult::Success)
					fd.WriteFrom(reinterpret_cast<const U8*>(append_content.Data()), append_content.Size());
				fd.Close();
			}

			// 验证大小 (Hello PenEngine + Append = 22 chars)
			{
				FileDevice fd(test_file_txt, FileDevice::FileDeviceMode::ReadOnly);
				fd.Open();
				std::expected<Usize, Internal::WindowsFileDevice::OperationResult> size_res = fd.FileSize();
				UNIT_TEST_CONDITION("文件大小正确", size_res.has_value() && size_res.value() == 22)
					fd.Close();
			}
		}

		// 1.4 文件属性与操作
		UNIT_TEST_CHECKPOINT("文件属性与操作 (Exists, Rename, Remove)")
		{
			// 准备文件
			{
				FileDevice fd(test_file_rename, FileDevice::FileDeviceMode::WriteOnly | FileDevice::FileDeviceMode::NewOnly);
				fd.Open();
				fd.Close();
			}

			// 检查存在
			{
				FileDevice fd;
				// 模拟设置路径，或者直接构造测试
				// 这里假设通过构造或 SetPath 后调用 Exists
				// 由于类设计是构造即带路径，我们重新构造一个
				FileDevice check_fd(test_file_rename, FileDevice::FileDeviceMode::ReadOnly);
				UNIT_TEST_CONDITION("文件存在", check_fd.Exists())
			}

			// 重命名
			{
				FileDevice fd(test_file_rename, FileDevice::FileDeviceMode::ReadOnly); // 只需要路径信息
				// 注意：Rename 函数签名是 Rename(StringView name)，通常指文件名
				// 这里假设它处理路径逻辑，或者我们只传文件名
				FileDevice::OperationResult res = fd.Rename("test_unit_fd_renamed_new.dat");
				// 如果 Rename 仅改名为当前目录下的新名字
				UNIT_TEST_CONDITION("重命名成功", res == FileDevice::OperationResult::Success)
			}

			// 删除
			{
				// 构造指向新名字的对象
				FileDevice fd(Path("test_unit_fd_renamed_new.dat"), FileDevice::FileDeviceMode::ReadOnly);
				bool removed = fd.Remove() == FileDevice::OperationResult::Success;
				UNIT_TEST_CONDITION("删除成功", removed)
					UNIT_TEST_CONDITION("文件已不存在", !fd.Exists())
			}
		}

		// ==========================================
		// 2. IO 吞吐量对比测试 (FileDevice vs std::fstream)
		// ==========================================

		UNIT_TEST_CHECKPOINT("IO 性能对比测试")
		{
			const Usize TEST_SIZE = 128ull * 1024ull * 1024ull; // 10MB 数据
			const int ITERATIONS = 10; // 重复测试次数

			// 准备随机数据
			std::vector<U8> buffer(TEST_SIZE);
			for (Usize i = 0; i < TEST_SIZE; ++i) {
				buffer[i] = static_cast<U8>(i & 0xFF);
			}

			double total_fd_time = 0.0;
			double total_fstream_time = 0.0;

			// --- 测试 FileDevice ---
			{
				FileDevice fd("perf_test_fd.dat", FileDevice::FileDeviceMode::WriteOnly | FileDevice::FileDeviceMode::Binary | FileDevice::FileDeviceMode::NewOnly);
				fd.Open();

				std::chrono::time_point<std::chrono::steady_clock> start = std::chrono::high_resolution_clock::now();
				for (int i = 0; i < ITERATIONS; ++i)
				{
					fd.WriteFrom(buffer.data(), buffer.size());
					// 每次写入后移动指针或重新打开，这里简单起见连续写入以测试吞吐
					// 若需测试覆盖写，需 Seek (若支持) 或 重新Open
				}
				std::chrono::time_point<std::chrono::steady_clock> end = std::chrono::high_resolution_clock::now();

				fd.Close();

				std::chrono::duration<double, std::milli> elapsed = end - start;
				total_fd_time = elapsed.count();
			}

			UNIT_TEST_MESSAGE(Format("FileDevice 写入完成，耗时: {:.2f} ms", total_fd_time))

			// --- 测试 std::fstream ---
			{
				std::ofstream ofs("perf_test_fstream.dat", std::ios::binary | std::ios::trunc);

				std::chrono::time_point<std::chrono::steady_clock> start = std::chrono::high_resolution_clock::now();
				for (int i = 0; i < ITERATIONS; ++i)
				{
					ofs.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
				}
				std::chrono::time_point<std::chrono::steady_clock> end = std::chrono::high_resolution_clock::now();

				ofs.close();

				std::chrono::duration<double, std::milli> elapsed = end - start;
				total_fstream_time = elapsed.count();
			}

			double fd_throughput = (TEST_SIZE * ITERATIONS) / 1024.0 / 1024.0 / (total_fd_time / 1000.0); // MB/s
			double fstream_throughput = (TEST_SIZE * ITERATIONS) / 1024.0 / 1024.0 / (total_fstream_time / 1000.0); // MB/s

			String report = Format(
				"性能测试报告:\n"
				"数据量: {} GB x {} 次\n"
				"FileDevice 耗时: {:.2f} ms (吞吐量: {:.2f} MB/s)\n"
				"std::fstream 耗时: {:.2f} ms (吞吐量: {:.2f} MB/s)",
				TEST_SIZE / 1024.0 / 1024.0 ,
				ITERATIONS,
				total_fd_time, fd_throughput,
				total_fstream_time, fstream_throughput
			);

			UNIT_TEST_MESSAGE(report.Data())
		}

		// 清理测试文件
		FileDevice::Remove(Path("test_unit_fd.dat"));
		FileDevice::Remove(Path("test_unit_fd.txt"));
		FileDevice::Remove(Path("perf_test_fd.dat"));
		FileDevice::Remove(Path("perf_test_fstream.dat"));

		UNIT_TEST_MESSAGE("WindowsFileDevice 所有测试通过")
			UNIT_TEST_CHECKPOINT("WindowsFileDevice 单元测试完成")
	}
	UNIT_TEST_AREA_END(TestWindowsFileDevice)

}