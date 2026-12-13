/*
  Stockfish, a UCI chess playing engine derived from Glaurung 2.1
  Copyright (C) 2004-2008 Tord Romstad (Glaurung author)
  Copyright (C) 2008-2015 Marco Costalba, Joona Kiiski, Tord Romstad
  Copyright (C) 2015-2020 Marco Costalba, Joona Kiiski, Gary Linscott, Tord Romstad

  Stockfish is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  Stockfish is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef THREAD_WIN32_OSX_H_INCLUDED
#define THREAD_WIN32_OSX_H_INCLUDED

#include <atomic>
#include <thread>

/// On OSX threads other than the main thread are created with a reduced stack
/// size of 512KB by default, this is too low for deep searches, which require
/// somewhat more than 1MB stack, so adjust it to TH_STACK_SIZE.
/// The implementation calls pthread_create() with the stack size parameter
/// equal to the linux 8MB default, on platforms that support it.

#if defined(__APPLE__) || defined(__MINGW32__) || defined(__MINGW64__)

#include <pthread.h>

static const size_t TH_STACK_SIZE = 8 * 1024 * 1024;

template <class T, class P = std::pair<T*, void(T::*)()>>
void* start_routine(void* ptr)
{
   P* p = reinterpret_cast<P*>(ptr);
   (p->first->*(p->second))(); // Call member function pointer
   delete p;
   return NULL;
}

class NativeThread {

   pthread_t thread;

public:
  template<class T, class P = std::pair<T*, void(T::*)()>>
  explicit NativeThread(void(T::*fun)(), T* obj) {
    pthread_attr_t attr_storage, *attr = &attr_storage;
    pthread_attr_init(attr);
    pthread_attr_setstacksize(attr, TH_STACK_SIZE);
    pthread_create(&thread, attr, start_routine<T>, new P(obj, fun));
  }
  void join() { pthread_join(thread, NULL); }
};
#define SF_ATOMIC64(T) std::atomic<T>

#elif defined(__DJGPP__)

/// DOS (DJGPP): no threads at all -- DJGPP's C++ library has no std::mutex,
/// std::condition_variable or runnable std::thread. Stockfish runs with its
/// one (main) thread, whose search thread.cpp calls directly, so these
/// stand-ins only have to compile and never block.

namespace std {
struct mutex {
  void lock() {}
  void unlock() {}
  bool try_lock() { return true; }
};
struct condition_variable {
  void notify_one() {}
  void notify_all() {}
  // Only ever reached for the calling thread itself (e.g. the main thread
  // "waiting" for all threads at the end of its own search): nothing to wait for.
  template<class Lock, class Pred> void wait(Lock&, Pred) {}
};
}

struct NativeThread {
  template<class F, class T> NativeThread(F, T) {}
  void join() {}
};

/// 64-bit std::atomic compiles to CMPXCHG8B, which DOSBox's emulated Pentium
/// lacks (and one thread needs no atomics): a plain value with the same
/// interface stands in for the 64-bit ones.
template<class T> struct PlainAtomic {
  T v;
  PlainAtomic(T x = T()) : v(x) {}
  T load(std::memory_order = std::memory_order_seq_cst) const { return v; }
  void store(T x, std::memory_order = std::memory_order_seq_cst) { v = x; }
  operator T() const { return v; }
  T operator=(T x) { return v = x; }
  T operator++() { return ++v; }
  T operator++(int) { return v++; }
  T operator+=(T x) { return v += x; }
  T fetch_add(T x, std::memory_order = std::memory_order_seq_cst) { T o = v; v += x; return o; }
};
#define SF_ATOMIC64(T) PlainAtomic<T>

#else // Default case: use STL classes

typedef std::thread NativeThread;
#define SF_ATOMIC64(T) std::atomic<T>

#endif

#endif // #ifndef THREAD_WIN32_OSX_H_INCLUDED
