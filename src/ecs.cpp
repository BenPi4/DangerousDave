#include "ecs.h"
#include <vector>

namespace dave
{
	namespace
	{
		std::vector<int> allQueries;
	}

	int makeQuery(Mask m)
	{
		const int id = World::createQuery(m).id();
		allQueries.push_back(id);
		return id;
	}

	void flushQueries()
	{
		for (int id : allQueries) {
			World::Query q(id);
			while (q.hasNext())
				q.next();
		}
	}

	Box boxOf(Entity e)
	{
		const Position& p = get<Position>(e);
		const Collider& c = get<Collider>(e);
		return {p.x + c.ox, p.y + c.oy, c.w, c.h};
	}
}
