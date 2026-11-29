#ifndef PORTABLE_CANVAS_OBSERVER_PTR_2026_11_26_H
#define PORTABLE_CANVAS_OBSERVER_PTR_2026_11_26_H

#include <cstddef>

namespace pc {

// a non-owning pointer; the pointee is guaranteed to outlive the observer
// and is never deleted through this wrapper
template<typename T>
class observer_ptr {
public:
	constexpr observer_ptr() = default;
	constexpr observer_ptr(std::nullptr_t) {}
	constexpr explicit observer_ptr(T * pointer): pointer(pointer) {}

	constexpr auto get() const -> T * { return pointer; }
	constexpr auto operator->() const -> T * { return pointer; }
	constexpr auto operator*() const -> T & { return *pointer; }
	constexpr explicit operator bool() const { return pointer != nullptr; }

	constexpr auto operator=(T * newPointer) -> observer_ptr & {
		pointer = newPointer;
		return *this;
	}
	constexpr auto operator=(std::nullptr_t) -> observer_ptr & {
		pointer = nullptr;
		return *this;
	}

private:
	T * pointer = nullptr;
};

}

#endif
