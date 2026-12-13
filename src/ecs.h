#pragma once
#include <type_traits>
#include "bagel.h"
#include "components.h"

// Small helpers on top of bagel::World
namespace dave
{
	using bagel::World;
	using bagel::Mask;
	using bagel::ComponentInfo;

	template <class T>
	bool has(Entity e) { return World::mask(e).test(ComponentInfo<T>::Index); }

	template <class T>
	T& get(Entity e) { return World::getComponent<T>(e); }

	// Adds a component, or overwrites it if the entity already has one
	// (adding twice to a SparseStore would corrupt it)
	template <class T>
	void put(Entity e, const T& val = T{}) {
		if (!has<T>(e))
			World::addComponent(e, val);
		else if constexpr (!std::is_empty_v<T>)
			get<T>(e) = val;
	}

	// Removes a component if the entity has it
	template <class T>
	void drop(Entity e) {
		if (has<T>(e))
			World::delComponent<T>(e);
	}

	inline bool alive(Entity e) { return World::mask(e).ctz() != -1; }

	// Creates a query (kept for the whole game) and remembers it for flushQueries()
	int makeQuery(Mask m);

	template <class... Ts>
	int makeQuery() {
		Mask m{0};
		(m.set(ComponentInfo<Ts>::Index), ...);
		return makeQuery(m);
	}

	// Runs f on every entity of the query
	template <class F>
	void forEach(int queryId, F&& f) {
		World::Query q(queryId);
		while (q.hasNext())
			f(q.next());
	}

	// Walks all queries once, so ids of destroyed entities are dropped
	// before the ids get reused (otherwise a query could hold the same id twice)
	void flushQueries();

	// Axis-aligned box of an entity (Position + Collider)
	struct Box {
		float x, y, w, h;
		float right()   const { return x + w; }
		float bottom()  const { return y + h; }
		float centerX() const { return x + w / 2; }
		float centerY() const { return y + h / 2; }
		bool overlaps(const Box& o) const {
			return x < o.right() && o.x < right() && y < o.bottom() && o.y < bottom();
		}
	};
	Box boxOf(Entity e);
}
