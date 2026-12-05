// ForeverLua host side: the ids of the transient objects (Spell, Aura, AuraEffect, ElunaProcInfo) a host has handed out.
// A transient object belongs to the thread that created it. Host::endLuaCall ends the Lua call of the CALLING thread: it
// must not invalidate the handles of a dispatch running in another map state on another thread (MapStates = 1 gives every
// map its own thread and Lua state). A native hook also opens a scope (TransientScope): its objects die when the hook
// returns, even when an outer handler is still running (a nested cast's stack ProcEventInfo must not outlive the cast).
// Every thread keeps its own id list, so ending a call (takeThread) and closing a hook scope (popScope) walk only that
// thread's ids: with a map thread per map, a full scan under the one mutex would make every Lua call wait behind the
// longest list on the server. Game-free, so the unit tests drive it with two threads and nested scopes.
#pragma once

#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

namespace flh
{
class TransientStore
{
public:
    // A new id for `object`, owned by the calling thread.
    uint32_t add(void* object)
    {
        std::thread::id const me = std::this_thread::get_id();
        std::lock_guard<std::mutex> lock(_mutex);
        uint32_t const id = _nextId++;
        auto const scope = _scopes.find(me);
        Entry entry{me, scope != _scopes.end() && !scope->second.empty() ? scope->second.back() : 0, object};
        _objects[id] = entry;
        _owned[me].push_back(id);
        return id;
    }
    // The object of `id`, or null (the call that created it ended, or the id is not ours).
    void* find(uint32_t id) const
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _objects.find(id);
        return it == _objects.end() ? nullptr : it->second.object;
    }
    // Records `id` as owned by the calling thread when it has no owner yet (a host that learns an id from a handle it did
    // not create itself). An id another thread already owns keeps its owner.
    void own(uint32_t id)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::thread::id const me = std::this_thread::get_id();
        if (_objects.emplace(id, Entry{me, 0, nullptr}).second)
            _owned[me].push_back(id);
    }
    // The owner of `id`, or nothing when it is not registered.
    std::optional<std::thread::id> owner(uint32_t id) const
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto it = _objects.find(id);
        if (it == _objects.end())
            return std::nullopt;
        return it->second.owner;
    }
    // Erases and returns the ids the calling thread owns: the handles of the call that just ended. Only this thread's
    // list is walked, never the ids of the other map threads.
    std::vector<uint32_t> takeThread()
    {
        std::lock_guard<std::mutex> lock(_mutex);
        auto owned = _owned.find(std::this_thread::get_id());
        if (owned == _owned.end())
            return {};
        std::vector<uint32_t> mine = std::move(owned->second);
        _owned.erase(owned);
        for (uint32_t id : mine)
            _objects.erase(id);
        return mine;
    }
    size_t size() const
    {
        std::lock_guard<std::mutex> lock(_mutex);
        return _objects.size();
    }
    void pushScope()
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _scopes[std::this_thread::get_id()].push_back(_nextScope++);
    }
    void popScope()
    {
        std::thread::id const me = std::this_thread::get_id();
        std::lock_guard<std::mutex> lock(_mutex);
        auto stack = _scopes.find(me);
        if (stack == _scopes.end() || stack->second.empty())
            return;
        uint32_t const scope = stack->second.back();
        stack->second.pop_back();
        if (auto owned = _owned.find(me); owned != _owned.end())
        {
            // Only this thread's ids: another map thread's ids are untouchable from here and are never scanned.
            std::vector<uint32_t> kept;
            kept.reserve(owned->second.size());
            for (uint32_t id : owned->second)
            {
                auto const object = _objects.find(id);
                if (object != _objects.end() && object->second.scope == scope)
                    _objects.erase(object);
                else
                    kept.push_back(id);
            }
            owned->second.swap(kept);
            if (owned->second.empty())
                _owned.erase(owned);
        }
        if (stack->second.empty())
            _scopes.erase(stack);
    }

private:
    struct Entry
    {
        std::thread::id owner;
        uint32_t scope = 0;   // 0: the Lua call that is running; otherwise its hook scope
        void* object = nullptr;
    };
    mutable std::mutex _mutex;
    uint32_t _nextId = 1;
    uint32_t _nextScope = 1;
    std::map<std::thread::id, std::vector<uint32_t>> _scopes;
    std::map<std::thread::id, std::vector<uint32_t>> _owned;   // the ids of each thread, in insertion order
    std::map<uint32_t, Entry> _objects;
};

// Opens a store scope for the lifetime of one native hook call.
class TransientScope
{
public:
    explicit TransientScope(TransientStore& store) : _store(store) { _store.pushScope(); }
    ~TransientScope() { _store.popScope(); }
    TransientScope(TransientScope const&) = delete;
    TransientScope& operator=(TransientScope const&) = delete;

private:
    TransientStore& _store;
};
}  // namespace flh
