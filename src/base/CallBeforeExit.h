#ifndef PORTABLE_CANVAS_CALL_BEFORE_EXIT_2026_11_27_H
#define PORTABLE_CANVAS_CALL_BEFORE_EXIT_2026_11_27_H

#include <functional>
#include <type_traits>
#include <utility>

namespace pc {

// executes a callable when it goes out of scope, for cleanup on every exit
// path of a function. Deduce it from a lambda: auto guard = CallBeforeExit([&](){ ... });
template<typename F>
class CallBeforeExit {
	F f;
	bool dismissed = false;

	public:
	explicit CallBeforeExit(F && f): f(std::forward<F>(f)) {}
	CallBeforeExit(CallBeforeExit const &) = delete;
	CallBeforeExit & operator=(CallBeforeExit const &) = delete;
	// skip the callable for the rest of this guard's lifetime
	void dismiss() { dismissed = true; }
	~CallBeforeExit() {
		if( ! dismissed ) {
			std::invoke(f);
		}
	}
};

template<typename F>
CallBeforeExit(F &&) -> CallBeforeExit<std::remove_reference_t<F>>;

}

#endif
