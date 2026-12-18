#pragma once

#include <iterator>
#include <memory>
#include <optional>
#include <stddef.h>
#include <stdexcept>
#include <type_traits>

template <typename T>
class RingBuffer {
private:
	template <bool IsConst>
	class Iterator {
	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = std::conditional_t<IsConst, const T*, T*>;
		using reference = std::conditional_t<IsConst, const T&, T&>;
		using buffer_pointer = std::conditional_t<IsConst, const RingBuffer*, RingBuffer*>;

		Iterator() = default;

		Iterator(buffer_pointer buffer, size_t offset)
			: m_buffer(buffer)
			, m_offset(offset) {
		}

		template <bool OtherConst, typename = std::enable_if_t<IsConst && !OtherConst>>
		Iterator(const Iterator<OtherConst>& other)
			: m_buffer(other.m_buffer)
			, m_offset(other.m_offset) {
		}

		reference operator*() const {
			return m_buffer->m_elements[(m_buffer->m_read_index + m_offset) % m_buffer->m_capacity];
		}

		pointer operator->() const {
			return &**this;
		}

		Iterator& operator++() {
			m_offset += 1;
			return *this;
		}

		Iterator operator++(int) {
			Iterator copy = *this;
			++*this;
			return copy;
		}

		friend bool operator==(const Iterator& lhs, const Iterator& rhs) {
			return lhs.m_buffer == rhs.m_buffer && lhs.m_offset == rhs.m_offset;
		}

		friend bool operator!=(const Iterator& lhs, const Iterator& rhs) {
			return !(lhs == rhs);
		}

	private:
		template <bool>
		friend class Iterator;

		buffer_pointer m_buffer = nullptr;
		size_t m_offset = 0;
	};

public:
	using iterator = Iterator<false>;
	using const_iterator = Iterator<true>;

	RingBuffer() = default;

	RingBuffer(size_t capacity)
		: m_elements(std::make_unique<T[]>(capacity))
		, m_capacity(capacity) {
	}

	size_t capacity() const {
		return m_capacity;
	}

	size_t size() const {
		return m_size;
	}

	bool empty() const {
		return m_size == 0;
	}

	void clear() {
		if (m_elements) {
			for (size_t i = 0; i < m_capacity; i++) {
				m_elements[i] = T {};
			}
		}
		m_size = 0;
		m_read_index = 0;
		m_write_index = 0;
	}

	void push_back(T value) {
		if (m_capacity == 0 || !m_elements) {
			throw std::runtime_error("Pushing to zero capacity RingBuffer");
		}
		if (m_size < m_capacity) {
			m_elements[m_write_index] = std::move(value);
			m_size += 1;
			m_write_index = (m_write_index + 1) % m_capacity;
		}
	}

	std::optional<T> pop_front() {
		if (m_size == 0) {
			return {};
		}

		T value = std::move(m_elements[m_read_index]);
		m_size -= 1;
		m_read_index = (m_read_index + 1) % m_capacity;
		return value;
	}

	iterator begin() {
		return iterator(this, 0);
	}

	iterator end() {
		return iterator(this, m_size);
	}

	const_iterator begin() const {
		return const_iterator(this, 0);
	}

	const_iterator end() const {
		return const_iterator(this, m_size);
	}

	const_iterator cbegin() const {
		return begin();
	}

	const_iterator cend() const {
		return end();
	}

private:
	std::unique_ptr<T[]> m_elements;
	size_t m_capacity = 0;
	size_t m_size = 0;
	size_t m_write_index = 0;
	size_t m_read_index = 0;
};
