#pragma once
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <type_traits>

namespace bagel
{
	///// may freely change these values to fit your game /////
	constexpr inline int MaxComponents = 35;
	constexpr inline int MaxEntities = 1000;
	///////////////////////////////////////////////////////////

	static_assert(MaxComponents > 0 && MaxComponents <= 64, "Mask supports up to 64 components");
	static_assert(MaxEntities > 0 && MaxEntities <= UINT32_MAX);

	using EntityId = std::conditional_t<
		MaxEntities <= UINT8_MAX, std::uint8_t,
		std::conditional_t<MaxEntities <= UINT16_MAX, std::uint16_t,
			std::uint32_t>>;
	using MaskType = std::conditional_t<
		MaxComponents<=8, std::uint_fast8_t,
		std::conditional_t<MaxComponents<=16, std::uint_fast16_t,
		std::conditional_t<MaxComponents<=32,std::uint_fast32_t,
			std::uint_fast64_t>>>;

	class Mask
	{
	public:
		static MaskType bit(int idx) { return MaskType{1}<<idx; }

		Mask(MaskType m) : _mask(m) {}

		void set(int idx) { _mask |= bit(idx); }

		void clear(int idx) { _mask &= ~bit(idx); }
		void clear() { _mask = 0; }

		bool test(int idx) const { return _mask & bit(idx); }
		bool test(Mask m) const { return (m._mask & _mask) == m._mask; }

		int ctz() const { return _mask ? std::countr_zero(_mask) : -1; }
	private:
		MaskType _mask;
	};

	struct Entity
	{
		EntityId id;
	};

	class NoInstance
	{
	public:
		NoInstance() = delete;
		NoInstance(const NoInstance&) = delete;
		void operator=(const NoInstance&) = delete;
	};

	template <class T, int N>
	class DynamicBag
	{
	public:
		void ensure(int idx) {
			if (idx >= _capacity) {
				_capacity *= 2;
				if (idx >= _capacity)
					_capacity = idx+1;
				_arr = static_cast<T*>(std::realloc(_arr, sizeof(T) * _capacity));
			}
		}
		void push(const T& val)
		{
			if (_size == _capacity) {
				_capacity *= 2;
				_arr = static_cast<T*>(std::realloc(_arr, sizeof(T) * _capacity));
			}
			_arr[_size] = val;
			++_size;
		}
		T pop() {
			return _arr[--_size];
		}
		int size() const {
			return _size;
		}
		T& operator[](int idx) { return _arr[idx]; }
		const T& operator[](int idx) const { return _arr[idx]; }
		void clear() { _size = 0; }
		void remove(int idx) { _arr[idx] = _arr[--_size]; }
	private:
		T*  _arr = static_cast<T*>(std::malloc(sizeof(T) * N));
		int _size = 0;
		int _capacity = N;
	};


	using DeleteFunc = void (*)(Entity);

	template <class T>
	class DenseStore
	{
	public:
		static void add(Entity e, const T& val) {
			_bag.ensure(e.id);
			get(e) = val;
		}
		static T& get(int idx) { return _bag[idx]; }
		static T& get(Entity e) { return _bag[e.id]; }
	private:
		static inline DynamicBag<T, 100> _bag;
	};
	template <class T>
	class TaggedStore
	{
	public:
		static void add(Entity, const T&) {	}
		static T& get(Entity) = delete;
		static T& get(int) = delete;
	};
	template <class T>
	class SparseStore
	{
	public:
		static void add(Entity e, const T& val) {
			_comps.push(val);
			_compToId.push(e);
			_idToComp.ensure(e.id);
			_idToComp[e.id] = _comps.size()-1;
		}
		static void del(Entity e) {
			int idx = _idToComp[e.id];
			const Entity last = _compToId.pop();

			_comps[idx] = _comps.pop();
			_compToId[idx] = last;
			_idToComp[last.id] = idx;
		}
		static T& get(int idx) {
			return _comps[idx];
		}
		static T& get(Entity e) {
			return _comps[_idToComp[e.id]];
		}
	private:
		static inline DynamicBag<T, 100> _comps;
		static inline DynamicBag<Entity, 100> _compToId;
		static inline DynamicBag<int, 100> _idToComp;
	};

	template <class T>
	struct StoreType
	{
		using Type = DenseStore<T>;
	};

	template <class> struct ComponentInfo;

	class World : public NoInstance
	{
	public:
		class Query
		{
		public:
			explicit Query(int id) : _id(id) {}
			int id() const { return _id; }

			bool hasNext() {
				auto& qd = _queries[_id];
				while (_i < qd.ids.size() && !_masks[qd.ids[_i]].test(qd.mask))
					qd.ids.remove(_i);	// swap-remove moves an unvisited id into _i
				if (_i < qd.ids.size())
					return true;
				_i = 0;
				return false;
			}
			Entity next() { return {_queries[_id].ids[_i++]}; }
		private:
			int _id;
			int _i = 0;
		};

		static Query createQuery(Mask m) {
			int id;
			if (_freeQueries.size() > 0) {
				id = _freeQueries.pop();
				_queries[id].mask = m;
			} else {
				id = _queries.size();
				_queries.push({m, {}});
			}
			for (int e = 0; e < _masks.size(); ++e)
				if (_masks[e].test(m))
					_queries[id].ids.push(static_cast<EntityId>(e));
			return Query{id};
		}
		template <class... Ts>
		static Query createQuery() {
			Mask m{0};
			(m.set(ComponentInfo<Ts>::Index), ...);
			return createQuery(m);
		}
		static void destroyQuery(Query q) {
			_queries[q.id()].mask = Mask{0};
			_queries[q.id()].ids.clear();
			_freeQueries.push(q.id());
		}

		static Entity createEntity() {
			if (_ids.size() > 0)
				return Entity{_ids.pop()};
			_masks.push({0});
			return Entity{static_cast<EntityId>(_masks.size() - 1)};
		}
		static void destroyEntity(Entity entity) {
			int ctz;
			while ((ctz = _masks[entity.id].ctz()) != -1) {
				if (_deleters[ctz])
					_deleters[ctz](entity);
				_masks[entity.id].clear(ctz);
			}
			_ids.push(entity.id);
		}

		template <class T>
		static void addComponent(Entity e, const T& val) {
			const Mask prev = _masks[e.id];
			_masks[e.id].set(ComponentInfo<T>::Index);
			for (int q = 0; q < _queries.size(); ++q) {
				auto& qd = _queries[q];
				if (!prev.test(qd.mask) && _masks[e.id].test(qd.mask))
					qd.ids.push(e.id);
			}
			StoreType<T>::Type::add(e, val);
		}
		template <class T>
		static void delComponent(Entity e) {
			_masks[e.id].clear(ComponentInfo<T>::Index);
			if constexpr (requires { StoreType<T>::Type::del(e); })
				StoreType<T>::Type::del(e);
		}
		template <class T>
		static T& getComponent(Entity e) {
			return StoreType<T>::Type::get(e);
		}

		static Mask mask(Entity e) {
			return _masks[e.id];
		}
		static int numEntities() { return _masks.size(); }

		template <class T>
		static int registerComponent() {
			const int idx = ++_compCounter;
			if constexpr (requires(Entity e) { StoreType<T>::Type::del(e); })
				_deleters[idx] = &StoreType<T>::Type::del;
			else
				_deleters[idx] = nullptr;
			return idx;
		}
	private:
		struct QueryData
		{
			Mask mask;
			DynamicBag<EntityId,50> ids;
		};
		static inline DynamicBag<QueryData,10>	_queries;
		static inline DynamicBag<int,10>		_freeQueries;

		static inline DynamicBag<EntityId,50>	_ids;
		static inline DynamicBag<Mask,50>		_masks;
		static inline int _compCounter = -1;
		static inline DeleteFunc _deleters[MaxComponents];
	};

	template <class T>
	struct ComponentInfo : NoInstance
	{
		static inline const int Index = World::registerComponent<T>();
	};

	class MaskBuilder
	{
	public:
		MaskBuilder& set(int idx) {
			_m.set(idx);
			return *this;
		}
		Mask build() const { return _m; }
	private:
		Mask _m{0};
	};
}
