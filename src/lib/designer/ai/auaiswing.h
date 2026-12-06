// AI assistance: finding the swing that carries one shape onto another. Plain geometry, used by auaianimate.cpp.
#ifndef AUAISWING_H
#define AUAISWING_H

#include <algorithm>
#include <cmath>
#include <vector>

namespace AuAiSwing
{
	struct Corner
	{
		double v[3];
	};
	typedef std::vector<Corner> Corners;
	typedef std::vector<Corners> Shape;		// The corners of each face.

	struct Swing
	{
		int m_Axis;			// 0, 1 or 2: the axis turned about is parallel to x, y or z.
		double m_Angle;		// Radians, right handed about the axis.
		double m_Pivot[3];	// A point on the axis; zero along it.
		double m_Match;		// Share of the corners that land on a corner of the other shape.
		double m_Move;		// Distance the least moved corner travels, as at a hinge.
	};

	const double c_Close = 0.05;		// Feet.
	const double c_Match = 0.9;
	const double c_LeastAngle = 3 * 3.14159265358979323846 / 180;

	inline double Gap(const Corner& a, const Corner& b)
	{
		double sum = 0;
		for(int i=0; i<3; i++)
			sum += (a.v[i] - b.v[i]) * (a.v[i] - b.v[i]);
		return std::sqrt(sum);
	}

	inline Corners Unique(const Shape& shape)
	{
		Corners out;
		for(const Corners& face : shape)
			for(const Corner& p : face)
				if(std::none_of(out.begin(), out.end(), [&](const Corner& q) { return Gap(p, q) < c_Close / 5; }))
					out.push_back(p);
		return out;
	}

	// The turn 'angle' in the plane across 'axis', followed by the shift (ta, tb).
	inline Corner Turned(const Corner& p, int axis, double angle, double ta, double tb)
	{
		const int a = (axis + 1) % 3, b = (axis + 2) % 3;
		Corner q = p;
		q.v[a] = std::cos(angle) * p.v[a] - std::sin(angle) * p.v[b] + ta;
		q.v[b] = std::sin(angle) * p.v[a] + std::cos(angle) * p.v[b] + tb;
		return q;
	}

	inline double Share(const Corners& from, const Corners& to)
	{
		if(from.empty())
			return 0;
		int found = 0;
		for(const Corner& p : from)
			if(std::any_of(to.begin(), to.end(), [&](const Corner& q) { return Gap(p, q) <= c_Close; }))
				found++;
		return double(found) / from.size();
	}

	inline Swing Try(const Corners& closed, const Corners& open, int axis, double angle, double ta, double tb)
	{
		const double pi = 3.14159265358979323846;
		angle = std::remainder(angle, 2 * pi);
		Swing s = {axis, angle, {0, 0, 0}, 0, 0};
		Corners moved;
		double least = -1;
		for(const Corner& p : closed)
		{
			moved.push_back(Turned(p, axis, angle, ta, tb));
			const double d = Gap(p, moved.back());
			if(least < 0 || d < least)
				least = d;
		}
		s.m_Move = least;
		s.m_Match = std::min(Share(moved, open), Share(open, moved));
		const double c = std::cos(angle), n = std::sin(angle), det = 2 - 2 * c;
		if(det > 1e-9)
		{
			s.m_Pivot[(axis + 1) % 3] = ((1 - c) * ta - n * tb) / det;
			s.m_Pivot[(axis + 2) % 3] = (n * ta + (1 - c) * tb) / det;
		}
		return s;
	}

	// Finds the swing about an axis parallel to x, y or z that turns 'closed' into 'open'. Returns false if there is
	// none; 'best' then holds the nearest found, for the message.
	inline bool Find(const Shape& closed, const Shape& open, Swing& best)
	{
		best = {0, 0, {0, 0, 0}, 0, 0};
		const Corners from = Unique(closed), to = Unique(open);
		if(from.size() < 3 || to.size() < 3)
			return false;
		bool found = false;

		// If the faces correspond one to one, as in a state copied and then turned, that settles which turn it was.
		bool paired = closed.size() == open.size();
		for(size_t f=0; paired && f<closed.size(); f++)
			paired = closed[f].size() == open[f].size();
		for(int axis=0; paired && axis<3; axis++)
		{
			const int a = (axis + 1) % 3, b = (axis + 2) % 3;
			double ca = 0, cb = 0, oa = 0, ob = 0, along = 0;
			int n = 0;
			for(size_t f=0; f<closed.size(); f++)
				for(size_t i=0; i<closed[f].size(); i++, n++)
				{
					ca += closed[f][i].v[a];
					cb += closed[f][i].v[b];
					oa += open[f][i].v[a];
					ob += open[f][i].v[b];
					along = std::max(along, std::fabs(closed[f][i].v[axis] - open[f][i].v[axis]));
				}
			if(along > c_Close || !n)
				continue;
			ca /= n;
			cb /= n;
			oa /= n;
			ob /= n;
			double dot = 0, cross = 0;
			for(size_t f=0; f<closed.size(); f++)
				for(size_t i=0; i<closed[f].size(); i++)
				{
					const double pa = closed[f][i].v[a] - ca, pb = closed[f][i].v[b] - cb;
					const double qa = open[f][i].v[a] - oa, qb = open[f][i].v[b] - ob;
					dot += pa * qa + pb * qb;
					cross += pa * qb - pb * qa;
				}
			const double angle = std::atan2(cross, dot);
			const Swing s = Try(from, to, axis, angle, oa - (std::cos(angle) * ca - std::sin(angle) * cb),
					ob - (std::sin(angle) * ca + std::cos(angle) * cb));
			if(s.m_Match >= c_Match)
			{
				best = s;
				return std::fabs(s.m_Angle) >= c_LeastAngle;		// Otherwise it slides, or does not move.
			}
		}

		// Otherwise match the corners as two sets. A symmetrical shape fits more than one turn; the real one is taken to
		// be that with a hinge, where some corner hardly moves.
		for(int axis=0; axis<3; axis++)
		{
			const int a = (axis + 1) % 3, b = (axis + 2) % 3;
			double ca = 0, cb = 0, oa = 0, ob = 0;
			for(const Corner& p : from)
			{
				ca += p.v[a] / from.size();
				cb += p.v[b] / from.size();
			}
			for(const Corner& p : to)
			{
				oa += p.v[a] / to.size();
				ob += p.v[b] / to.size();
			}
			const Corner* farthest = &from[0];
			for(const Corner& p : from)
				if(std::hypot(p.v[a] - ca, p.v[b] - cb) > std::hypot(farthest->v[a] - ca, farthest->v[b] - cb))
					farthest = &p;
			const double radius = std::hypot(farthest->v[a] - ca, farthest->v[b] - cb);
			for(const Corner& q : to)
			{
				if(std::fabs(q.v[axis] - farthest->v[axis]) > c_Close || std::fabs(std::hypot(q.v[a] - oa, q.v[b] - ob) - radius) > 2 * c_Close)
					continue;
				const double angle = std::atan2(q.v[b] - ob, q.v[a] - oa) - std::atan2(farthest->v[b] - cb, farthest->v[a] - ca);
				const Swing s = Try(from, to, axis, angle, oa - (std::cos(angle) * ca - std::sin(angle) * cb),
						ob - (std::sin(angle) * ca + std::cos(angle) * cb));
				if(std::fabs(s.m_Angle) < c_LeastAngle)
					continue;
				const bool good = s.m_Match >= c_Match;
				if(good ? !found || s.m_Move < best.m_Move - c_Close
						|| (s.m_Move < best.m_Move + c_Close && std::fabs(s.m_Angle) < std::fabs(best.m_Angle))
						: !found && s.m_Match > best.m_Match)
					best = s;
				found = found || good;
			}
		}
		return found;
	}
}

#endif
