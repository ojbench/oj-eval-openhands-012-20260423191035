/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

// only for std::equal_to<T> and std::hash<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {
    /**
     * In linked_hashmap, iteration ordering is differ from map,
     * which is the order in which keys were inserted into the map.
     * You should maintain a doubly-linked list running through all
     * of its entries to keep the correct iteration order.
     *
     * Note that insertion order is not affected if a key is re-inserted
     * into the map.
     */
    
template<
	class Key,
	class T,
	class Hash = std::hash<Key>, 
	class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
	typedef pair<const Key, T> value_type;

    struct Node {
        value_type *value;
        Node *prev, *next;   // For insertion order
        Node *h_prev, *h_next; // For hash bucket chaining
        
        Node(const value_type &v) : prev(nullptr), next(nullptr), h_prev(nullptr), h_next(nullptr) {
            value = reinterpret_cast<value_type*>(new char[sizeof(value_type)]);
            new (value) value_type(v);
        }
        ~Node() {
            if (value) {
                value->~value_type();
                delete[] reinterpret_cast<char*>(value);
            }
        }
    };

private:
    const size_t DEFAULT_CAPACITY = 16;
    const double LOAD_FACTOR = 0.75;

    Node **buckets;
    size_t capacity;
    size_t _size;
    Node *head, *tail; // Dummy nodes for insertion order
    Hash hash_func;
    Equal equal_func;

    void init() {
        buckets = new Node*[capacity];
        for (size_t i = 0; i < capacity; ++i) buckets[i] = nullptr;
        head = reinterpret_cast<Node*>(new char[sizeof(Node)]);
        tail = reinterpret_cast<Node*>(new char[sizeof(Node)]);
        head->next = tail; head->prev = nullptr;
        tail->prev = head; tail->next = nullptr;
        head->h_prev = head->h_next = nullptr;
        tail->h_prev = tail->h_next = nullptr;
        head->value = nullptr; tail->value = nullptr;
    }

    void move(linked_hashmap &other) {
        buckets = other.buckets;
        capacity = other.capacity;
        _size = other._size;
        head = other.head;
        tail = other.tail;
        other.buckets = nullptr;
        other.head = other.tail = nullptr;
        other._size = 0;
    }

    void double_capacity() {
        size_t old_capacity = capacity;
        Node **old_buckets = buckets;
        capacity *= 2;
        buckets = new Node*[capacity];
        for (size_t i = 0; i < capacity; ++i) buckets[i] = nullptr;

        for (Node *cur = head->next; cur != tail; cur = cur->next) {
            size_t h = hash_func(cur->value->first) % capacity;
            cur->h_next = buckets[h];
            cur->h_prev = nullptr;
            if (buckets[h]) buckets[h]->h_prev = cur;
            buckets[h] = cur;
        }
        delete[] old_buckets;
    }

public:
 
	/**
	 * see BidirectionalIterator at CppReference for help.
	 *
	 * if there is anything wrong throw invalid_iterator.
	 *     like it = linked_hashmap.begin(); --it;
	 *       or it = linked_hashmap.end(); ++end();
	 */
	class const_iterator;
	class iterator {
	private:
		Node *ptr;
		const linked_hashmap *container;
	public:
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = value_type*;
		using reference = value_type&;
		using iterator_category = std::bidirectional_iterator_tag;

		iterator(Node *p = nullptr, const linked_hashmap *c = nullptr) : ptr(p), container(c) {}
		iterator(const iterator &other) : ptr(other.ptr), container(other.container) {}

		iterator operator++(int) {
			if (!ptr || ptr == container->tail) throw invalid_iterator();
			iterator tmp = *this;
			ptr = ptr->next;
			return tmp;
		}
		iterator & operator++() {
			if (!ptr || ptr == container->tail) throw invalid_iterator();
			ptr = ptr->next;
			return *this;
		}
		iterator operator--(int) {
			if (!ptr || ptr->prev == container->head) throw invalid_iterator();
			iterator tmp = *this;
			ptr = ptr->prev;
			return tmp;
		}
		iterator & operator--() {
			if (!ptr || ptr->prev == container->head) throw invalid_iterator();
			ptr = ptr->prev;
			return *this;
		}
		value_type & operator*() const {
			if (!ptr || ptr == container->head || ptr == container->tail) throw invalid_iterator();
			return *(ptr->value);
		}
		bool operator==(const iterator &rhs) const {
			return ptr == rhs.ptr;
		}
		bool operator==(const const_iterator &rhs) const {
			return ptr == rhs.ptr;
		}
		bool operator!=(const iterator &rhs) const {
			return ptr != rhs.ptr;
		}
		bool operator!=(const const_iterator &rhs) const {
			return ptr != rhs.ptr;
		}
		value_type* operator->() const noexcept {
			if (!ptr || ptr == container->head || ptr == container->tail) return nullptr;
			return ptr->value;
		}
		friend class const_iterator;
		friend class linked_hashmap;
	};
 
	class const_iterator {
	private:
		const Node *ptr;
		const linked_hashmap *container;
	public:
		using difference_type = std::ptrdiff_t;
		using value_type = typename linked_hashmap::value_type;
		using pointer = const value_type*;
		using reference = const value_type&;
		using iterator_category = std::bidirectional_iterator_tag;

		const_iterator(const Node *p = nullptr, const linked_hashmap *c = nullptr) : ptr(p), container(c) {}
		const_iterator(const const_iterator &other) : ptr(other.ptr), container(other.container) {}
		const_iterator(const iterator &other) : ptr(other.ptr), container(other.container) {}

		const_iterator operator++(int) {
			if (!ptr || ptr == container->tail) throw invalid_iterator();
			const_iterator tmp = *this;
			ptr = ptr->next;
			return tmp;
		}
		const_iterator & operator++() {
			if (!ptr || ptr == container->tail) throw invalid_iterator();
			ptr = ptr->next;
			return *this;
		}
		const_iterator operator--(int) {
			if (!ptr || ptr->prev == container->head) throw invalid_iterator();
			const_iterator tmp = *this;
			ptr = ptr->prev;
			return tmp;
		}
		const_iterator & operator--() {
			if (!ptr || ptr->prev == container->head) throw invalid_iterator();
			ptr = ptr->prev;
			return *this;
		}
		const value_type & operator*() const {
			if (!ptr || ptr == container->head || ptr == container->tail) throw invalid_iterator();
			return *(ptr->value);
		}
		bool operator==(const iterator &rhs) const {
			return ptr == rhs.ptr;
		}
		bool operator==(const const_iterator &rhs) const {
			return ptr == rhs.ptr;
		}
		bool operator!=(const iterator &rhs) const {
			return ptr != rhs.ptr;
		}
		bool operator!=(const const_iterator &rhs) const {
			return ptr != rhs.ptr;
		}
		const value_type* operator->() const noexcept {
			if (!ptr || ptr == container->head || ptr == container->tail) return nullptr;
			return ptr->value;
		}
		friend class iterator;
		friend class linked_hashmap;
	};
 
	linked_hashmap() : capacity(DEFAULT_CAPACITY), _size(0) {
		init();
	}
	linked_hashmap(const linked_hashmap &other) : capacity(other.capacity), _size(0) {
		init();
		for (Node *cur = other.head->next; cur != other.tail; cur = cur->next) {
			insert(*(cur->value));
		}
	}
 
	linked_hashmap & operator=(const linked_hashmap &other) {
		if (this == &other) return *this;
		clear();
		delete[] buckets;
		delete[] reinterpret_cast<char*>(head);
		delete[] reinterpret_cast<char*>(tail);
		capacity = other.capacity;
		_size = 0;
		init();
		for (Node *cur = other.head->next; cur != other.tail; cur = cur->next) {
			insert(*(cur->value));
		}
		return *this;
	}
 
	~linked_hashmap() {
		clear();
		delete[] buckets;
		delete[] reinterpret_cast<char*>(head);
		delete[] reinterpret_cast<char*>(tail);
	}
 
	T & at(const Key &key) {
		size_t h = hash_func(key) % capacity;
		for (Node *cur = buckets[h]; cur; cur = cur->h_next) {
			if (equal_func(cur->value->first, key)) return cur->value->second;
		}
		throw index_out_of_bound();
	}
	const T & at(const Key &key) const {
		size_t h = hash_func(key) % capacity;
		for (Node *cur = buckets[h]; cur; cur = cur->h_next) {
			if (equal_func(cur->value->first, key)) return cur->value->second;
		}
		throw index_out_of_bound();
	}
 
	T & operator[](const Key &key) {
		size_t h = hash_func(key) % capacity;
		for (Node *cur = buckets[h]; cur; cur = cur->h_next) {
			if (equal_func(cur->value->first, key)) return cur->value->second;
		}
		value_type v(key, T());
		return insert(v).first->second;
	}
 
	const T & operator[](const Key &key) const {
		return at(key);
	}
 
	iterator begin() {
		return iterator(head->next, this);
	}
	const_iterator cbegin() const {
		return const_iterator(head->next, this);
	}
 
	iterator end() {
		return iterator(tail, this);
	}
	const_iterator cend() const {
		return const_iterator(tail, this);
	}
 
	bool empty() const {
		return _size == 0;
	}
 
	size_t size() const {
		return _size;
	}
 
	void clear() {
		Node *cur = head->next;
		while (cur != tail) {
			Node *next = cur->next;
			delete cur;
			cur = next;
		}
		head->next = tail;
		tail->prev = head;
		for (size_t i = 0; i < capacity; ++i) buckets[i] = nullptr;
		_size = 0;
	}
 
	pair<iterator, bool> insert(const value_type &value) {
		size_t h = hash_func(value.first) % capacity;
		for (Node *cur = buckets[h]; cur; cur = cur->h_next) {
			if (equal_func(cur->value->first, value.first)) {
				return pair<iterator, bool>(iterator(cur, this), false);
			}
		}
		if (_size + 1 > capacity * LOAD_FACTOR) {
			double_capacity();
			h = hash_func(value.first) % capacity;
		}
		Node *newNode = new Node(value);
		newNode->h_next = buckets[h];
		if (buckets[h]) buckets[h]->h_prev = newNode;
		buckets[h] = newNode;

		newNode->next = tail;
		newNode->prev = tail->prev;
		tail->prev->next = newNode;
		tail->prev = newNode;

		_size++;
		return pair<iterator, bool>(iterator(newNode, this), true);
	}
 
	void erase(iterator pos) {
		if (pos.container != this || pos.ptr == head || pos.ptr == tail || !pos.ptr) {
			throw invalid_iterator();
		}
		Node *p = pos.ptr;
		size_t h = hash_func(p->value->first) % capacity;
		
		if (p->h_prev) p->h_prev->h_next = p->h_next;
		else buckets[h] = p->h_next;
		if (p->h_next) p->h_next->h_prev = p->h_prev;

		p->prev->next = p->next;
		p->next->prev = p->prev;

		delete p;
		_size--;
	}
 
	size_t count(const Key &key) const {
		size_t h = hash_func(key) % capacity;
		for (Node *cur = buckets[h]; cur; cur = cur->h_next) {
			if (equal_func(cur->value->first, key)) return 1;
		}
		return 0;
	}
 
	iterator find(const Key &key) {
		size_t h = hash_func(key) % capacity;
		for (Node *cur = buckets[h]; cur; cur = cur->h_next) {
			if (equal_func(cur->value->first, key)) return iterator(cur, this);
		}
		return end();
	}
	const_iterator find(const Key &key) const {
		size_t h = hash_func(key) % capacity;
		for (Node *cur = buckets[h]; cur; cur = cur->h_next) {
			if (equal_func(cur->value->first, key)) return const_iterator(cur, this);
		}
		return cend();
	}
};

}

#endif
