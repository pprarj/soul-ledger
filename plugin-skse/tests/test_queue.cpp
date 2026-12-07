// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#include "TestFramework.h"
#include "soulledger/core/Queue.h"

using namespace SoulLedger::Core;

SL_TEST(Queue_SuccessfulItem_RunsAllFourStepsInOrderAndReachesDone)
{
	EnchantQueue queue(0.1);
	Pairing pairing;
	pairing.targetId = 42;
	const std::size_t id = queue.Enqueue(pairing);

	std::vector<std::string> steps;
	const auto outcome = queue.Tick(
		0.1,
		[&](const Pairing&) { steps.push_back("validate"); return true; },
		[&](const Pairing&) { steps.push_back("apply"); return true; },
		[&](const Pairing&) { steps.push_back("consume"); },
		[&](const Pairing&) { steps.push_back("grantXp"); });

	SL_CHECK(outcome.itemProcessed == true);
	SL_CHECK(outcome.itemFailed == false);
	SL_CHECK(outcome.queueDrained == true);
	SL_CHECK_EQ(steps.size(), std::size_t{ 4 });
	SL_CHECK(steps[0] == "validate");
	SL_CHECK(steps[1] == "apply");
	SL_CHECK(steps[2] == "consume");
	SL_CHECK(steps[3] == "grantXp");

	SL_CHECK(queue.Items()[0].id == id);
	SL_CHECK(queue.Items()[0].state == QueueState::Done);
}

SL_TEST(Queue_FailedValidate_NeverAppliesConsumesOrGrantsXp)
{
	EnchantQueue queue(0.1);
	queue.Enqueue(Pairing{});

	bool applyCalled = false;
	bool consumeCalled = false;
	bool grantXpCalled = false;

	const auto outcome = queue.Tick(
		0.1,
		[](const Pairing&) { return false; },  // validate fails
		[&](const Pairing&) { applyCalled = true; return true; },
		[&](const Pairing&) { consumeCalled = true; },
		[&](const Pairing&) { grantXpCalled = true; });

	SL_CHECK(outcome.itemFailed == true);
	SL_CHECK(applyCalled == false);
	SL_CHECK(consumeCalled == false);
	SL_CHECK(grantXpCalled == false);
	SL_CHECK(queue.Items()[0].state == QueueState::Failed);
}

SL_TEST(Queue_FailedApply_ConsumesNothing_ItemNeverEndsUpEnchantedWithoutGemPaid)
{
	EnchantQueue queue(0.1);
	queue.Enqueue(Pairing{});

	bool consumeCalled = false;

	const auto outcome = queue.Tick(
		0.1,
		[](const Pairing&) { return true; },
		[](const Pairing&) { return false; },  // apply fails
		[&](const Pairing&) { consumeCalled = true; },
		[&](const Pairing&) {});

	SL_CHECK(outcome.itemFailed == true);
	SL_CHECK(consumeCalled == false);
	SL_CHECK(queue.Items()[0].state == QueueState::Failed);
}

SL_TEST(Queue_MultipleItems_ProcessOneAtATimeAsTimeAccumulates)
{
	EnchantQueue queue(1.0);
	queue.Enqueue(Pairing{});
	queue.Enqueue(Pairing{});

	auto alwaysTrue = [](const Pairing&) { return true; };
	auto noop = [](const Pairing&) {};

	const auto first = queue.Tick(1.0, alwaysTrue, alwaysTrue, noop, noop);
	SL_CHECK(first.itemProcessed == true);
	SL_CHECK(first.queueDrained == false);
	SL_CHECK(queue.Items()[0].state == QueueState::Done);
	SL_CHECK(queue.Items()[1].state == QueueState::Pending);

	const auto second = queue.Tick(1.0, alwaysTrue, alwaysTrue, noop, noop);
	SL_CHECK(second.itemProcessed == true);
	SL_CHECK(second.queueDrained == true);
	SL_CHECK(queue.Items()[1].state == QueueState::Done);
}

SL_TEST(Queue_PartialTimeDoesNotProcessAnItemYet)
{
	EnchantQueue queue(1.0);
	queue.Enqueue(Pairing{});

	auto alwaysTrue = [](const Pairing&) { return true; };
	auto noop = [](const Pairing&) {};

	const auto outcome = queue.Tick(0.5, alwaysTrue, alwaysTrue, noop, noop);

	SL_CHECK(outcome.itemProcessed == false);
	SL_CHECK(queue.Items()[0].state == QueueState::Pending);
}

SL_TEST(Queue_Paused_NeverProcessesUntilResumed)
{
	EnchantQueue queue(0.1);
	queue.Enqueue(Pairing{});
	queue.Pause();

	auto alwaysTrue = [](const Pairing&) { return true; };
	auto noop = [](const Pairing&) {};

	const auto pausedOutcome = queue.Tick(1.0, alwaysTrue, alwaysTrue, noop, noop);
	SL_CHECK(pausedOutcome.itemProcessed == false);
	SL_CHECK(queue.Items()[0].state == QueueState::Pending);

	queue.Resume();
	const auto resumedOutcome = queue.Tick(1.0, alwaysTrue, alwaysTrue, noop, noop);
	SL_CHECK(resumedOutcome.itemProcessed == true);
}

SL_TEST(Queue_CancelById_MarksOnlyThatItemCancelledAndSkipsIt)
{
	EnchantQueue queue(0.1);
	const std::size_t firstId = queue.Enqueue(Pairing{});
	queue.Enqueue(Pairing{});

	SL_CHECK(queue.Cancel(firstId) == true);
	SL_CHECK(queue.Items()[0].state == QueueState::Cancelled);

	auto alwaysTrue = [](const Pairing&) { return true; };
	auto noop = [](const Pairing&) {};
	const auto outcome = queue.Tick(0.1, alwaysTrue, alwaysTrue, noop, noop);

	SL_CHECK(outcome.itemProcessed == true);
	SL_CHECK(outcome.queueDrained == true);
	SL_CHECK(queue.Items()[1].state == QueueState::Done);
}

SL_TEST(Queue_CancelById_ReturnsFalseForAlreadyTerminalItem)
{
	EnchantQueue queue(0.1);
	const std::size_t id = queue.Enqueue(Pairing{});

	auto alwaysTrue = [](const Pairing&) { return true; };
	auto noop = [](const Pairing&) {};
	queue.Tick(0.1, alwaysTrue, alwaysTrue, noop, noop);

	SL_CHECK(queue.Items()[0].state == QueueState::Done);
	SL_CHECK(queue.Cancel(id) == false);
}

SL_TEST(Queue_CancelRemaining_LeavesAlreadyDoneItemsIntactAndStopsThePendingOnes)
{
	EnchantQueue queue(1.0);
	queue.Enqueue(Pairing{});
	queue.Enqueue(Pairing{});
	queue.Enqueue(Pairing{});

	auto alwaysTrue = [](const Pairing&) { return true; };
	auto noop = [](const Pairing&) {};
	queue.Tick(1.0, alwaysTrue, alwaysTrue, noop, noop);  // finishes item 0

	queue.CancelRemaining();

	SL_CHECK(queue.Items()[0].state == QueueState::Done);
	SL_CHECK(queue.Items()[1].state == QueueState::Cancelled);
	SL_CHECK(queue.Items()[2].state == QueueState::Cancelled);

	const auto outcome = queue.Tick(10.0, alwaysTrue, alwaysTrue, noop, noop);
	SL_CHECK(outcome.itemProcessed == false);
	SL_CHECK(outcome.queueDrained == true);
}

SL_TEST(Queue_EmptyQueue_TickIsANoOp)
{
	EnchantQueue queue(0.1);

	auto alwaysTrue = [](const Pairing&) { return true; };
	auto noop = [](const Pairing&) {};
	const auto outcome = queue.Tick(1.0, alwaysTrue, alwaysTrue, noop, noop);

	SL_CHECK(outcome.itemProcessed == false);
	SL_CHECK(outcome.queueDrained == false);
	SL_CHECK(queue.IsEmpty() == true);
}
