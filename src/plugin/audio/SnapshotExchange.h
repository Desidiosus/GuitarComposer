// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <utility>

namespace guitarcomposer::plugin
{

/// The message thread calls publish() and collectGarbage(). The audio thread calls acceptNew() and
/// current(). The audio thread never allocates, frees or locks.
template <typename Snapshot> class SnapshotExchange
{
  public:
    SnapshotExchange() = default;

    ~SnapshotExchange()
    {
        delete pending_.exchange(nullptr);
        delete current_;
        collectGarbage();
    }

    SnapshotExchange(const SnapshotExchange&) = delete;
    SnapshotExchange& operator=(const SnapshotExchange&) = delete;

    void publish(Snapshot snapshot) { delete pending_.exchange(new Node{.snapshot = std::move(snapshot)}); }

    [[nodiscard]] const Snapshot* acceptNew()
    {
        auto* incoming = pending_.exchange(nullptr);
        if (incoming == nullptr)
        {
            return nullptr;
        }

        retire(current_);
        current_ = incoming;
        return &current_->snapshot;
    }

    [[nodiscard]] const Snapshot* current() const { return current_ == nullptr ? nullptr : &current_->snapshot; }

    void collectGarbage()
    {
        for (auto* node = retired_.exchange(nullptr); node != nullptr;)
        {
            delete std::exchange(node, node->nextRetired);
        }
    }

  private:
    struct Node
    {
        Snapshot snapshot;
        Node* nextRetired = nullptr;
    };
    static_assert(std::atomic<Node*>::is_always_lock_free);

    void retire(Node* node)
    {
        if (node == nullptr)
        {
            return;
        }

        node->nextRetired = retired_.load();
        while (!retired_.compare_exchange_weak(node->nextRetired, node))
        {
        }
    }

    std::atomic<Node*> pending_{nullptr};
    std::atomic<Node*> retired_{nullptr};
    Node* current_ = nullptr;
};

} // namespace guitarcomposer::plugin
