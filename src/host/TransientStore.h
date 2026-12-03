// ForeverLua host side: the ids of the transient objects (Spell, Aura, AuraEffect, ElunaProcInfo) a host has handed out.
// A transient object belongs to the thread that created it. Host::endLuaCall ends the Lua call of the CALLING thread: it
// must not invalidate the handles of a dispatch running in another map state on another thread (MapStates = 1 gives every
// map its own thread and Lua state). A native hook also opens a scope (TransientScope): its objects die when the hook
// returns, even when an outer handler is still running (a nested cast's stack ProcEventInfo must not outlive the cast).
// Game-free, so the unit tests drive it with two threads and nested scopes.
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
        _objects.emplace(id, Entry{std::this_thread::get_id(), 0, nullptr});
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
    // Erases and returns the ids the calling thread owns: the handles of the call that just ended.
    std::vector<uint32_t> takeThread()
    {
        std::vector<uint32_t> mine;
        std::thread::id const me = std::this_thread::get_id();
        std::lock_guard<std::mutex> lock(_mutex);
        for (auto it = _objects.begin(); it != _objects.end();)
        {
            if (it->second.owner == me)
            {
                mine.push_back(it->first);
                it = _objects.erase(it);
            }
            else
                ++it;
        }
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
        for (auto it = _objects.begin(); it != _objects.end();)
        {
            if (it->second.owner == me && it->second.scope == scope)
                it = _objects.erase(it);
            else
                ++it;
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
