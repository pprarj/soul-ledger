// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra



#pragma once

#include "Pairing.h"

#include <cstddef>
#include <deque>
#include <functional>
#include <optional>

namespace SoulLedger::Core
{
	enum class QueueState : std::uint8_t
	{
		Pending = 0,
		Running = 1,
		Done = 2,
		Failed = 3,
		Cancelled = 4,
	};

	struct QueueItem
	{
		std::size_t id = 0;
		Pairing pairing;
		QueueState state = QueueState::Pending;
	};

	class EnchantQueue
	{
	public:
		// Item and gem still exist in the inventory in the quantity/kind the
		// pairing expects.
		using ValidateFn = std::function<bool(const Pairing&)>;



		using ApplyFn = std::function<bool(const Pairing&)>;

		// Consumes the soul gem. Only called after Apply returned true.
		using ConsumeFn = std::function<void(const Pairing&)>;

		// Grants Enchanting XP. Only called after Apply returned true.
		using GrantXpFn = std::function<void(const Pairing&)>;

		explicit EnchantQueue(double a_secondsPerItem = 0.35);

		void SetSecondsPerItem(double a_secondsPerItem) { m_secondsPerItem = a_secondsPerItem; }

		// Adds a pending item to the back of the queue. Returns its stable
		// id (independent of queue position), used by Cancel and by the UI.
		std::size_t Enqueue(Pairing a_pairing);



		bool Cancel(std::size_t a_itemId);



		void CancelRemaining();

		void Pause();
		void Resume();
		bool IsPaused() const { return m_paused; }
		bool IsEmpty() const { return m_items.empty(); }

		// Exposed for the UI panel (progress display).
		const std::deque<QueueItem>& Items() const { return m_items; }

		struct TickOutcome
		{
			bool itemProcessed = false;
			bool itemFailed = false;
			bool queueDrained = false;
		};



		TickOutcome Tick(double a_deltaSeconds,
			const ValidateFn& a_validate,
			const ApplyFn& a_apply,
			const ConsumeFn& a_consume,
			const GrantXpFn& a_grantXp);

		// One outstanding native task. nullopt keeps Running and polls on
		// a later frame; completion never invokes the crafting task twice.
		using AsyncApplyFn = std::function<std::optional<bool>(const Pairing&)>;
		TickOutcome TickAsync(double a_deltaSeconds, const AsyncApplyFn& a_apply);

	private:
		void ProcessFront(const ValidateFn& a_validate,
			const ApplyFn& a_apply,
			const ConsumeFn& a_consume,
			const GrantXpFn& a_grantXp,
			TickOutcome& a_outcome);

		double m_secondsPerItem;
		double m_accumulated = 0.0;
		bool m_paused = false;
		std::deque<QueueItem> m_items;
		std::size_t m_nextItemId = 1;

		// Index of the first still-Pending item. Monotonically increasing:
		// items are never reordered or removed, only skipped once they
		// reach a terminal state, so re-scanning from here each Tick() never
		// revisits an already-terminal item.
		std::size_t m_cursor = 0;
	};
}
