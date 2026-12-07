// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 Awrawra
// Queue.cpp
// Soul Ledger - Core layer (pure logic).

#include "soulledger/core/Queue.h"

namespace SoulLedger::Core
{
	EnchantQueue::EnchantQueue(double a_secondsPerItem) :
		m_secondsPerItem(a_secondsPerItem > 0.0 ? a_secondsPerItem : 0.001)
	{}

	std::size_t EnchantQueue::Enqueue(Pairing a_pairing)
	{
		QueueItem item;
		item.id = m_nextItemId++;
		item.pairing = std::move(a_pairing);
		item.state = QueueState::Pending;

		const std::size_t id = item.id;
		m_items.push_back(std::move(item));
		return id;
	}

	bool EnchantQueue::Cancel(std::size_t a_itemId)
	{
		for (auto& item : m_items) {
			if (item.id == a_itemId) {
				if (item.state != QueueState::Pending) {
					return false;
				}
				item.state = QueueState::Cancelled;
				return true;
			}
		}
		return false;
	}

	void EnchantQueue::CancelRemaining()
	{
		for (auto& item : m_items) {
			if (item.state == QueueState::Pending) {
				item.state = QueueState::Cancelled;
			}
		}
	}

	void EnchantQueue::Pause() { m_paused = true; }

	void EnchantQueue::Resume() { m_paused = false; }

	EnchantQueue::TickOutcome EnchantQueue::TickAsync(double a_deltaSeconds, const AsyncApplyFn& a_apply)
	{
		TickOutcome outcome;
		while (m_cursor < m_items.size() && m_items[m_cursor].state != QueueState::Pending &&
		       m_items[m_cursor].state != QueueState::Running) {
			++m_cursor;
		}
		if (m_cursor >= m_items.size()) {
			outcome.queueDrained = !m_items.empty();
			return outcome;
		}
		auto& item = m_items[m_cursor];
		if (item.state == QueueState::Pending) {
			if (m_paused) {
				return outcome;
			}
			m_accumulated += a_deltaSeconds;
			if (m_accumulated < m_secondsPerItem) {
				return outcome;
			}
			m_accumulated = 0.0;
			item.state = QueueState::Running;
		}
		const auto result = a_apply(item.pairing);
		if (!result) {
			return outcome;
		}
		item.state = *result ? QueueState::Done : QueueState::Failed;
		outcome.itemProcessed = true;
		outcome.itemFailed = !*result;
		++m_cursor;
		outcome.queueDrained = m_cursor >= m_items.size();
		return outcome;
	}

	void EnchantQueue::ProcessFront(const ValidateFn& a_validate,
		const ApplyFn& a_apply,
		const ConsumeFn& a_consume,
		const GrantXpFn& a_grantXp,
		TickOutcome& a_outcome)
	{
		QueueItem& item = m_items[m_cursor];
		item.state = QueueState::Running;

		bool ok = a_validate ? a_validate(item.pairing) : true;
		if (ok) {
			ok = a_apply ? a_apply(item.pairing) : true;
		}

		if (ok) {


			if (a_consume) {
				a_consume(item.pairing);
			}
			if (a_grantXp) {
				a_grantXp(item.pairing);
			}
			item.state = QueueState::Done;
		} else {
			item.state = QueueState::Failed;
			a_outcome.itemFailed = true;
		}

		a_outcome.itemProcessed = true;
		++m_cursor;
	}

	EnchantQueue::TickOutcome EnchantQueue::Tick(double a_deltaSeconds,
		const ValidateFn& a_validate,
		const ApplyFn& a_apply,
		const ConsumeFn& a_consume,
		const GrantXpFn& a_grantXp)
	{
		TickOutcome outcome;

		if (m_paused || m_items.empty()) {
			return outcome;
		}

		while (m_cursor < m_items.size() && m_items[m_cursor].state != QueueState::Pending) {
			++m_cursor;
		}

		if (m_cursor >= m_items.size()) {
			outcome.queueDrained = true;
			return outcome;
		}

		m_accumulated += a_deltaSeconds;

		while (m_accumulated >= m_secondsPerItem) {
			while (m_cursor < m_items.size() && m_items[m_cursor].state != QueueState::Pending) {
				++m_cursor;
			}

			if (m_cursor >= m_items.size()) {
				outcome.queueDrained = true;
				break;
			}

			ProcessFront(a_validate, a_apply, a_consume, a_grantXp, outcome);
			m_accumulated -= m_secondsPerItem;

			if (m_cursor >= m_items.size()) {
				outcome.queueDrained = true;
				break;
			}
		}

		return outcome;
	}
}
