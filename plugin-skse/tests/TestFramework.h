// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace SoulLedger::Tests
{
	using TestFn = void (*)();

	struct TestCase
	{
		std::string name;
		TestFn fn;
	};

	inline std::vector<TestCase>& Registry()
	{
		static std::vector<TestCase> registry;
		return registry;
	}

	inline int& FailureCount()
	{
		static int failures = 0;
		return failures;
	}

	struct Registrar
	{
		Registrar(const char* name, TestFn fn) { Registry().push_back({ name, fn }); }
	};
}

#define SL_TEST(name)                                                                    \
	static void name();                                                                     \
	static ::SoulLedger::Tests::Registrar registrar_##name(#name, &name);                   \
	static void name()

#define SL_CHECK(cond)                                                                   \
	do {                                                                                     \
		if (!(cond)) {                                                                        \
			std::cerr << "  FAIL: " << #cond << " (" << __FILE__ << ":" << __LINE__ << ")\n";   \
			++::SoulLedger::Tests::FailureCount();                                              \
		}                                                                                      \
	} while (0)

#define SL_CHECK_EQ(a, b)                                                                 \
	do {                                                                                     \
		auto sl_a = (a);                                                                      \
		auto sl_b = (b);                                                                      \
		if (!(sl_a == sl_b)) {                                                                \
			std::cerr << "  FAIL: " << #a << " == " << #b << " (got " << sl_a                   \
			          << ", expected " << sl_b << ") (" << __FILE__ << ":" << __LINE__ << ")\n"; \
			++::SoulLedger::Tests::FailureCount();                                              \
		}                                                                                      \
	} while (0)

#define SL_CHECK_NEAR(a, b, eps)                                                          \
	do {                                                                                     \
		auto sl_a = (a);                                                                      \
		auto sl_b = (b);                                                                      \
		if (std::fabs(static_cast<double>(sl_a) - static_cast<double>(sl_b)) > (eps)) {      \
			std::cerr << "  FAIL: " << #a << " ~= " << #b << " (got " << sl_a                   \
			          << ", expected " << sl_b << ") (" << __FILE__ << ":" << __LINE__ << ")\n"; \
			++::SoulLedger::Tests::FailureCount();                                              \
		}                                                                                      \
	} while (0)
