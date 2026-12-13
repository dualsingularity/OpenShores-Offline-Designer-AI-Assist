// AI assistance: filling the holes a removed door or window leaves in the walls.
//
// A jig cut leaves a rectangular hole in each wall it passed through, and linings (faces running along the way through)
// from one hole to the other, on one of the walls. A window's pane lies in the plane of one of the holes.
#include "auaiopening.h"
//
#include "auscface.h"
#include <QList>
#include <QMap>
#include <QVector>
#include <algorithm>
#include <array>
#include <cmath>
#include <map>

namespace
{
	const double c_Close = 0.02;	// Feet.
	const double c_Depth = 30;		// Feet; the furthest apart two walls joined by one opening may be.
	const double c_Beside = 0.05;	// Feet outside the hole at which the wall must be found.

	double At(const AuPoint& p, int axis)
	{
		return axis == 0 ? p.x : axis == 1 ? p.y : p.z;
	}

	void Set(AuPoint& p, int axis, double v)
	{
		(axis == 0 ? p.x : axis == 1 ? p.y : p.z) = v;
	}

	// An opening: the way through is axis 't'; the hole spans lo..hi on axes 'u' and 'v'; the part itself lies lo..hi on 't'.
	struct AuAiHole
	{
		int m_T, m_U, m_V;
		AuPoint m_Lo, m_Hi;
	};

	struct AuAiExtent
	{
		AuPoint m_Lo, m_Hi;
	};

	AuAiExtent Box(const AuScFace& face)
	{
		AuAiExtent e;
		for(int k=0; k<face.VertexCount(); k++)
		{
			const AuPoint p = face.Vertex(k);
			for(int a=0; a<3; a++)
			{
				if(!k || At(p, a) < At(e.m_Lo, a))
					Set(e.m_Lo, a, At(p, a));
				if(!k || At(p, a) > At(e.m_Hi, a))
					Set(e.m_Hi, a, At(p, a));
			}
		}
		return e;
	}

	bool Flat(const AuAiExtent& e, int axis)
	{
		return At(e.m_Hi, axis) - At(e.m_Lo, axis) < c_Close;
	}

	bool ReadHole(const AuScPart& part, AuAiHole& h, QString& error, bool& plain)
	{
		AuScFaceList faces;
		part.Faces(faces);
		if(faces.isEmpty())
		{
			error = "has no surfaces to show where its opening is; put the door in its closed state";
			return false;
		}
		plain = true;
		faces.Extents(h.m_Lo, h.m_Hi);
		h.m_T = 0;
		for(int a=1; a<3; a++)
			if(At(h.m_Hi, a) - At(h.m_Lo, a) < At(h.m_Hi, h.m_T) - At(h.m_Lo, h.m_T))
				h.m_T = a;
		h.m_U = h.m_T == 0 ? 1 : 0;
		h.m_V = h.m_T == 2 ? 1 : 2;
		// A rectangle: every face square to an axis, with every corner at a corner of the box.
		for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
		{
			const AuPoint n = (*fi)->FaceNormal();
			if(std::max(std::fabs(n.x), std::max(std::fabs(n.y), std::fabs(n.z))) < 0.999)
			{
				plain = false;		// Handled by FillShaped.
				return true;
			}
			for(int k=0; k<(*fi)->VertexCount(); k++)
			{
				const AuPoint p = (*fi)->Vertex(k);
				for(int a=0; a<3; a++)
					if(std::fabs(At(p, a) - At(h.m_Lo, a)) > c_Close && std::fabs(At(p, a) - At(h.m_Hi, a)) > c_Close)
					{
						plain = false;
						return true;
					}
			}
		}
		return true;
	}

	// A face running from one side of the opening to the other along an edge of the hole.
	bool IsLining(const AuScFace& face, const AuAiHole& h)
	{
		const AuAiExtent e = Box(face);
		if(At(e.m_Lo, h.m_T) < At(h.m_Lo, h.m_T) - c_Depth || At(e.m_Hi, h.m_T) > At(h.m_Hi, h.m_T) + c_Depth || Flat(e, h.m_T))
			return false;
		for(int side=0; side<2; side++)
		{
			const int across = side ? h.m_V : h.m_U, along = side ? h.m_U : h.m_V;
			if(Flat(e, across) && (std::fabs(At(e.m_Lo, across) - At(h.m_Lo, across)) < c_Close
					|| std::fabs(At(e.m_Lo, across) - At(h.m_Hi, across)) < c_Close)
					&& At(e.m_Lo, along) > At(h.m_Lo, along) - c_Close && At(e.m_Hi, along) < At(h.m_Hi, along) + c_Close)
				return true;
		}
		return false;
	}

	// True if the point (u, v) is strictly within the loop of 'n' corners of a face starting at corner 'first'.
	bool Within(const AuScFace& face, int first, int n, const AuAiHole& h, double u, double v)
	{
		int sign = 0;
		for(int k=0; k<n; k++)
		{
			const AuPoint a = face.Vertex(first + k), b = face.Vertex(first + (k+1)%n);
			const double du = At(b, h.m_U) - At(a, h.m_U), dv = At(b, h.m_V) - At(a, h.m_V);
			const double length = std::sqrt(du*du + dv*dv);
			if(length < 1e-6)
				continue;
			const double side = (du * (v - At(a, h.m_V)) - dv * (u - At(a, h.m_U))) / length;
			if(std::fabs(side) < 1e-4 || (sign && (side > 0) != (sign > 0)))
				return false;
			sign = side > 0 ? 1 : -1;
		}
		return sign != 0;
	}

	// True if the point (u, v) is strictly within a face lying square to 't'.
	bool Covers(const AuScFace& face, const AuAiHole& h, double u, double v)
	{
		const int n = face.VertexCount();
		if(n <= 4)
			return Within(face, 0, n, h, u, v);
		for(int first=0; first+2<n; first+=3)		// A polygon face lists the corners of its triangles.
			if(Within(face, first, 3, h, u, v))
				return true;
		return false;
	}

	// If the faces square to 't' at 'plane' surround an empty hole of this shape, returns the largest of those beside it.
	const AuScFace* Surround(const AuScFaceList& faces, const AuAiHole& h, double plane)
	{
		QList<const AuScFace*> level;
		for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
		{
			const AuAiExtent e = Box(**fi);
			if(Flat(e, h.m_T) && std::fabs(At(e.m_Lo, h.m_T) - plane) < c_Close)
				level.append(*fi);
		}
		const double u0 = At(h.m_Lo, h.m_U), u1 = At(h.m_Hi, h.m_U), v0 = At(h.m_Lo, h.m_V), v1 = At(h.m_Hi, h.m_V);
		foreach(const AuScFace* face, level)		// Nothing may be in the hole already.
			for(int i=1; i<8; i++)
				for(int j=1; j<8; j++)
					if(Covers(*face, h, u0 + (u1 - u0) * (i - 0.013) / 8, v0 + (v1 - v0) * (j - 0.029) / 8))
						return 0;
		const double beside[4][2] = { {u0 - c_Beside, v0 + (v1 - v0) * 0.487}, {u1 + c_Beside, v0 + (v1 - v0) * 0.513},
				{u0 + (u1 - u0) * 0.487, v0 - c_Beside}, {u0 + (u1 - u0) * 0.513, v1 + c_Beside} };
		const AuScFace* best = 0;
		int sides = 0;
		for(int s=0; s<4; s++)
		{
			bool found = false;
			foreach(const AuScFace* face, level)
				if(Covers(*face, h, beside[s][0], beside[s][1]))
				{
					found = true;
					if(!best || face->Area() > best->Area())
						best = face;
				}
			if(found)
				sides++;
		}
		// At a bend in the wall, as where a canopy starts, one side of the hole may have nothing level with it.
		return sides >= 3 ? best : 0;
	}

	// True if a face square to 't' at 'plane' lies over the middle of the hole.
	bool Closed(const AuScFaceList& faces, const AuAiHole& h, double plane)
	{
		for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
		{
			const AuAiExtent e = Box(**fi);
			if(Flat(e, h.m_T) && std::fabs(At(e.m_Lo, h.m_T) - plane) < c_Close
					&& Covers(**fi, h, (At(h.m_Lo, h.m_U) + At(h.m_Hi, h.m_U)) / 2 + 0.0013, (At(h.m_Lo, h.m_V) + At(h.m_Hi, h.m_V)) / 2 + 0.0029))
				return true;
		}
		return false;
	}

	// A face over the hole at 'plane', colored as 'model' and with its texture carried straight across.
	AuScFace* Patch(const AuScFace& model, const AuAiHole& h, double plane)
	{
		// Texture coordinates as a straight-line function of (u, v), from three corners of the model.
		const AuScPoint a = model.Vertex(0), b = model.Vertex(1), c = model.Vertex(2);
		const double bu = At(b, h.m_U) - At(a, h.m_U), bv = At(b, h.m_V) - At(a, h.m_V);
		const double cu = At(c, h.m_U) - At(a, h.m_U), cv = At(c, h.m_V) - At(a, h.m_V);
		const double det = bu * cv - bv * cu;
		const AuPoint normal = model.FaceNormal();
		const double u0 = At(h.m_Lo, h.m_U), u1 = At(h.m_Hi, h.m_U), v0 = At(h.m_Lo, h.m_V), v1 = At(h.m_Hi, h.m_V);
		QVector<AuScPoint> p;
		const double corner[4][2] = { {u0, v0}, {u0, v1}, {u1, v1}, {u1, v0} };
		for(int k=0; k<4; k++)
		{
			const double du = corner[k][0] - At(a, h.m_U), dv = corner[k][1] - At(a, h.m_V);
			const double s = std::fabs(det) > 1e-9 ? (du * cv - dv * cu) / det : 0;
			const double t = std::fabs(det) > 1e-9 ? (bu * dv - bv * du) / det : 0;
			AuPoint at(0, 0, 0);
			Set(at, h.m_T, plane);
			Set(at, h.m_U, corner[k][0]);
			Set(at, h.m_V, corner[k][1]);
			p.append(AuScPoint(at.x, at.y, at.z,
					float(a.TexCoord().x() + s * (b.TexCoord().x() - a.TexCoord().x()) + t * (c.TexCoord().x() - a.TexCoord().x())),
					float(a.TexCoord().y() + s * (b.TexCoord().y() - a.TexCoord().y()) + t * (c.TexCoord().y() - a.TexCoord().y())),
					normal));
		}
		AuScFace* face = new AuScFaceQuad(model, p[0], p[1], p[2], p[3]);
		const AuPoint made = face->FaceNormal();
		if(made.x * normal.x + made.y * normal.y + made.z * normal.z < 0)
		{
			delete face;
			face = new AuScFaceQuad(model, p[0], p[3], p[2], p[1]);
		}
		return face;
	}

	bool IsWall(const AuScPart& part)
	{
		return part.Type() == AuScPart::Part_Room || part.Type() == AuScPart::Part_Hull || part.Type() == AuScPart::Part_Mesh;
	}

	bool Overlaps(const AuAiExtent& e, const AuAiHole& h, double from, double to)
	{
		return At(e.m_Hi, h.m_T) > from - c_Close && At(e.m_Lo, h.m_T) < to + c_Close
				&& At(e.m_Hi, h.m_U) > At(h.m_Lo, h.m_U) + c_Close && At(e.m_Lo, h.m_U) < At(h.m_Hi, h.m_U) - c_Close
				&& At(e.m_Hi, h.m_V) > At(h.m_Lo, h.m_V) + c_Close && At(e.m_Lo, h.m_V) < At(h.m_Hi, h.m_V) - c_Close;
	}

	// The corners of every triangle in the faces; a polygon face lists the corners of its triangles.
	QVector<AuPoint> Triangles(const AuScFaceList& faces)
	{
		QVector<AuPoint> t;
		for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
		{
			const int n = (*fi)->VertexCount();
			if(n <= 4)
			{
				for(int k=1; k+1<n; k++)
					t << (*fi)->Vertex(0) << (*fi)->Vertex(k) << (*fi)->Vertex(k+1);
			}
			else
				for(int k=0; k+2<n; k+=3)
					t << (*fi)->Vertex(k) << (*fi)->Vertex(k+1) << (*fi)->Vertex(k+2);
		}
		return t;
	}

	// True if the triangle of 'tri' (three corners) lies in the plane of one of the triangles in 't' and its middle is on it.
	bool Matched(const QVector<AuPoint>& t, const AuPoint* tri)
	{
		const AuPoint n = (tri[1] - tri[0]).Cross(tri[2] - tri[0]);
		const double length = n.Length();
		if(length < 1e-9)
			return true;
		const AuPoint unit = n * (1.0 / length), mid = (tri[0] + tri[1] + tri[2]) * (1.0 / 3);
		for(int i=0; i+2<t.size(); i+=3)
		{
			const AuPoint m = (t[i+1] - t[i]).Cross(t[i+2] - t[i]);
			const double ml = m.Length();
			if(ml < 1e-9 || m.Dot(unit) < 0.99 * ml || std::fabs((mid - t[i]).Dot(unit)) > 0.05)
				continue;
			// Within the triangle: on the inner side of each of its edges.
			bool within = true;
			for(int e=0; e<3 && within; e++)
				within = (t[i+(e+1)%3] - t[i+e]).Cross(mid - t[i+e]).Dot(m) > -1e-6 * ml;
			if(within)
				return true;
		}
		return false;
	}
	typedef std::array<long, 3> Key;

	Key KeyOf(const AuPoint& p)
	{
		return Key{{ std::lround(p.x * 500), std::lround(p.y * 500), std::lround(p.z * 500) }};
	}

	AuPoint Unit(const AuPoint& v)
	{
		const double l = v.Length();
		return l < 1e-12 ? v : v * (1.0 / l);
	}

	// The corner loops of a face: its one loop, or the triangles of a polygon face.
	QList<QVector<int> > CornerLoops(const AuScFace& face)
	{
		QList<QVector<int> > loops;
		const int n = face.VertexCount();
		if(n <= 4)
		{
			QVector<int> l;
			for(int k=0; k<n; k++)
				l << k;
			loops << l;
		}
		else
			for(int k=0; k+2<n; k+=3)
				loops << (QVector<int>() << k << k+1 << k+2);
		return loops;
	}

	// Cuts the polygon of 'loop' (points in order, roughly flat) into triangles, as index triples into 'loop'.
	QList<QVector<int> > Triangulate(const QVector<AuPoint>& loop)
	{
		AuPoint normal(0, 0, 0);
		for(int k=0; k<loop.size(); k++)
		{
			const AuPoint& a = loop[k], b = loop[(k+1) % loop.size()];
			normal += AuPoint((a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y));
		}
		normal = Unit(normal);
		QVector<int> left;
		for(int k=0; k<loop.size(); k++)
			left << k;
		QList<QVector<int> > tris;
		while(left.size() > 3)
		{
			bool cut = false;
			for(int k=0; k<left.size() && !cut; k++)
			{
				const AuPoint& a = loop[left[(k + left.size() - 1) % left.size()]], b = loop[left[k]], c = loop[left[(k+1) % left.size()]];
				if((b - a).Cross(c - b).Dot(normal) <= 1e-9)
					continue;		// A corner turned inward is not an ear.
				bool clear = true;
				for(int j=0; j<left.size() && clear; j++)
				{
					const AuPoint& q = loop[left[j]];
					if(left[j] == left[k] || left[j] == left[(k + left.size() - 1) % left.size()] || left[j] == left[(k+1) % left.size()])
						continue;
					clear = (b - a).Cross(q - a).Dot(normal) < -1e-9 || (c - b).Cross(q - b).Dot(normal) < -1e-9
							|| (a - c).Cross(q - c).Dot(normal) < -1e-9;
				}
				if(clear)
				{
					tris << (QVector<int>() << left[(k + left.size() - 1) % left.size()] << left[k] << left[(k+1) % left.size()]);
					left.removeAt(k);
					cut = true;
				}
			}
			if(!cut)		// Not a clean polygon: fan from the first corner.
			{
				for(int k=1; k+1<left.size(); k++)
					tris << (QVector<int>() << left[0] << left[k] << left[k+1]);
				return tris;
			}
		}
		tris << left;
		return tris;
	}

	// A triangle covering part of a hole, colored as 'model' with its texture carried across the model's own plane.
	AuScFace* PatchTriangle(const AuScFace& model, const AuPoint& p0, const AuPoint& p1, const AuPoint& p2)
	{
		const AuScPoint a = model.Vertex(0), b = model.Vertex(1), c = model.Vertex(2);
		const AuPoint v1 = AuPoint(b) - AuPoint(a), v2 = AuPoint(c) - AuPoint(a);
		const double g11 = v1.Dot(v1), g12 = v1.Dot(v2), g22 = v2.Dot(v2), det = g11 * g22 - g12 * g12;
		const AuPoint normal = model.FaceNormal();
		const AuPoint at[3] = { p0, p1, p2 };
		AuScPoint made[3];
		for(int k=0; k<3; k++)
		{
			const AuPoint d = at[k] - AuPoint(a);
			double s = 0, t = 0;
			if(std::fabs(det) > 1e-12)
			{
				const double d1 = d.Dot(v1), d2 = d.Dot(v2);
				s = (d1 * g22 - d2 * g12) / det;
				t = (d2 * g11 - d1 * g12) / det;
			}
			made[k] = AuScPoint(at[k].x, at[k].y, at[k].z,
					float(a.TexCoord().x() + s * (b.TexCoord().x() - a.TexCoord().x()) + t * (c.TexCoord().x() - a.TexCoord().x())),
					float(a.TexCoord().y() + s * (b.TexCoord().y() - a.TexCoord().y()) + t * (c.TexCoord().y() - a.TexCoord().y())),
					normal);
		}
		AuScFace* face = new AuScFaceTri(model, made[0], made[1], made[2]);
		if(face->FaceNormal().Dot(normal) < 0)
		{
			delete face;
			face = new AuScFaceTri(model, made[0], made[2], made[1]);
		}
		return face;
	}
	// Fills the hole of a door or window whose way through is not square to the axes, or whose outline is not a plain
	// rectangle. The way through is the normal of the fitting's biggest surface. The linings are the wall faces that run
	// along it within the outline; once they are taken out, each ring of edges they leave is covered over.
	bool FillShaped(quint16 id, const AuScParts& parts, const QSet<quint16>& removed, AuScParts& changed, QList<quint16>& walls,
			QString& error)
	{
		AuScFaceList mine;
		parts.value(id)->Faces(mine);
		const AuScFace* widest = 0;
		for(AuScFaceList::const_iterator mi = mine.cbegin(); mi != mine.cend(); ++mi)
			if(!widest || (*mi)->Area() > widest->Area())
				widest = *mi;
		const AuPoint t = Unit(widest->FaceNormal());
		const AuPoint helper = std::fabs(t.x) < 0.9 ? AuPoint(1, 0, 0) : AuPoint(0, 1, 0);
		const AuPoint e1 = Unit(t.Cross(helper)), e2 = t.Cross(e1);
		double lo[3] = {1e30, 1e30, 1e30}, hi[3] = {-1e30, -1e30, -1e30};		// Along t, e1, e2.
		auto project = [&](const AuPoint& p, double out[3])
		{
			out[0] = p.Dot(t);
			out[1] = p.Dot(e1);
			out[2] = p.Dot(e2);
		};
		for(AuScFaceList::const_iterator mi = mine.cbegin(); mi != mine.cend(); ++mi)
			for(int k=0; k<(*mi)->VertexCount(); k++)
			{
				double at[3];
				project((*mi)->Vertex(k), at);
				for(int a=0; a<3; a++)
				{
					lo[a] = std::min(lo[a], at[a]);
					hi[a] = std::max(hi[a], at[a]);
				}
			}
		const double lateral = 0.3;
		QList<quint16> ids = parts.keys();
		std::sort(ids.begin(), ids.end());

		// Another opening in the same place would be left hanging.
		foreach(quint16 other, ids)
		{
			const AuScPart* part = parts.value(other);
			if(other == id || removed.contains(other) || (!part->IsDoor() && part->Type() != AuScPart::Part_Window))
				continue;
			AuScFaceList faces;
			part->Faces(faces);
			double olo[3] = {1e30, 1e30, 1e30}, ohi[3] = {-1e30, -1e30, -1e30};
			for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
				for(int k=0; k<(*fi)->VertexCount(); k++)
				{
					double at[3];
					project((*fi)->Vertex(k), at);
					for(int a=0; a<3; a++)
					{
						olo[a] = std::min(olo[a], at[a]);
						ohi[a] = std::max(ohi[a], at[a]);
					}
				}
			if(!faces.isEmpty() && ohi[0] > lo[0] - c_Depth && olo[0] < hi[0] + c_Depth && ohi[1] > lo[1] + 0.05 && olo[1] < hi[1] - 0.05
					&& ohi[2] > lo[2] + 0.05 && olo[2] < hi[2] - 0.05)
			{
				error = QString("shares its opening with %1 (part %2); remove that as well").arg(part->TypeName()).arg(other);
				return false;
			}
		}

		QMap<quint16, AuScPart*> pending;
		struct Discard { QMap<quint16, AuScPart*>& m_List; ~Discard() { qDeleteAll(m_List); } } discard = { pending };
		foreach(quint16 wall, ids)
		{
			const AuScPart* part = changed.contains(wall) ? changed.value(wall) : parts.value(wall);
			if(removed.contains(wall) || !IsWall(*part))
				continue;
			AuScFaceList faces, kept;
			part->Faces(faces);
			// Linings: faces running along the way through, lying within the outline.
			QList<const AuScFace*> linings, rest;
			for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
			{
				bool within = std::fabs(Unit((*fi)->FaceNormal()).Dot(t)) < 0.2;
				for(int k=0; k<(*fi)->VertexCount() && within; k++)
				{
					double at[3];
					project((*fi)->Vertex(k), at);
					within = at[0] > lo[0] - c_Depth && at[0] < hi[0] + c_Depth && at[1] > lo[1] - lateral && at[1] < hi[1] + lateral
							&& at[2] > lo[2] - lateral && at[2] < hi[2] + lateral;
				}
				(within ? linings : rest).append(*fi);
			}
			if(linings.isEmpty())
				continue;
			// Edges of the faces left, and the edges of the linings, both as the faces list them.
			std::map<std::array<Key, 2>, const AuScFace*> kept_edges;
			foreach(const AuScFace* face, rest)
				foreach(const QVector<int>& loop, CornerLoops(*face))
					for(int k=0; k<loop.size(); k++)
						kept_edges[std::array<Key, 2>{{KeyOf(face->Vertex(loop[k])), KeyOf(face->Vertex(loop[(k+1)%loop.size()]))}}] = face;
			// The mouth: each lining edge whose far side is a face that stays, from the way the staying face runs it.
			std::map<Key, std::pair<AuPoint, std::pair<Key, const AuScFace*> > > next;		// Start of a patch edge -> its end.
			bool branched = false;
			foreach(const AuScFace* lining, linings)
				foreach(const QVector<int>& loop, CornerLoops(*lining))
					for(int k=0; k<loop.size(); k++)
					{
						const AuPoint a = lining->Vertex(loop[k]), b = lining->Vertex(loop[(k+1)%loop.size()]);
						const std::map<std::array<Key, 2>, const AuScFace*>::const_iterator it
								= kept_edges.find(std::array<Key, 2>{{KeyOf(b), KeyOf(a)}});
						if(it == kept_edges.end())
							continue;
						if(next.count(KeyOf(a)))
							branched = true;
						next[KeyOf(a)] = std::make_pair(a, std::make_pair(KeyOf(b), it->second));
						(void) b;
					}
			if(next.empty() || branched)
			{
				error = QString("has linings in %1 (part %2) that do not leave a clean ring of edges to cover").arg(part->TypeName()).arg(wall);
				return false;
			}
			QList<AuScFace*> patches;
			std::map<Key, std::pair<AuPoint, std::pair<Key, const AuScFace*> > > left = next;
			while(!left.empty())
			{
				QVector<AuPoint> ring;
				const AuScFace* model = 0;
				const Key first = left.begin()->first;
				Key at = first;
				bool closed = false;
				for(int steps=0; steps<4096; steps++)
				{
					const std::map<Key, std::pair<AuPoint, std::pair<Key, const AuScFace*> > >::iterator it = left.find(at);
					if(it == left.end())
						break;
					ring << it->second.first;
					if(!model || it->second.second.second->Area() > model->Area())
						model = it->second.second.second;
					at = it->second.second.first;
					left.erase(it);
					if(at == first)
					{
						closed = true;
						break;
					}
				}
				if(!closed || ring.size() < 3)
				{
					qDeleteAll(patches);
					error = QString("leaves an edge ring in %1 (part %2) that does not close").arg(part->TypeName()).arg(wall);
					return false;
				}
				foreach(const QVector<int>& tri, Triangulate(ring))
					patches.append(PatchTriangle(*model, ring[tri[0]], ring[tri[1]], ring[tri[2]]));
			}
			if(part->IsLocked() || part->IsHidden())
			{
				error = QString("is set in %1 (part %2), which is locked or hidden").arg(part->TypeName()).arg(wall);
				qDeleteAll(patches);
				return false;
			}
			foreach(const AuScFace* face, rest)
				kept.AddFace(*face);
			foreach(AuScFace* patch, patches)
				kept.AddFace(*patch);
			qDeleteAll(patches);
			AuScPart* made = part->Clone();
			made->SetFaces(kept);
			pending.insert(wall, made);
		}
		if(pending.isEmpty())
		{
			error = "has no hole in any wall that this can recognize";
			return false;
		}
		for(QMap<quint16, AuScPart*>::iterator pi = pending.begin(); pi != pending.end(); ++pi)
		{
			delete changed.take(pi.key());
			changed.insert(pi.key(), pi.value());
			if(!walls.contains(pi.key()))
				walls.append(pi.key());
		}
		pending.clear();
		return true;
	}
}

bool AuAiOpening::LiesOn(const AuScPart& fitting, const AuScPart& wall)
{
	AuScFaceList mine, faces;
	fitting.Faces(mine);
	wall.Faces(faces);
	for(AuScFaceList::const_iterator mi = mine.cbegin(); mi != mine.cend(); ++mi)
		for(int k=0; k<(*mi)->VertexCount(); k++)
		{
			const AuPoint p = (*mi)->Vertex(k);
			for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
			{
				const AuPoint n = (*fi)->FaceNormal(), q = (*fi)->Vertex(0);
				const AuAiExtent e = Box(**fi);
				const double reach = 0.3;
				if(std::fabs((p.x - q.x) * n.x + (p.y - q.y) * n.y + (p.z - q.z) * n.z) < reach
						&& p.x > e.m_Lo.x - reach && p.x < e.m_Hi.x + reach && p.y > e.m_Lo.y - reach && p.y < e.m_Hi.y + reach
						&& p.z > e.m_Lo.z - reach && p.z < e.m_Hi.z + reach)
					return true;
			}
		}
	return false;
}

bool AuAiOpening::StaysOpen(const AuScPart& fitting, const AuScPart& before, const AuScPart& after)
{
	AuScFaceList mine, old, made;
	fitting.Faces(mine);
	before.Faces(old);
	after.Faces(made);
	if(mine.isEmpty())
		return true;
	AuPoint lo, hi;
	mine.Extents(lo, hi);
	const double reach = 0.5;
	// What the old shape had around the fitting must still be there, by area: the hole is the gap in it.
	const QVector<AuPoint> theirs = Triangles(made), earlier = Triangles(old);
	double all = 0, kept = 0;
	for(int i=0; i+2<earlier.size(); i+=3)
	{
		const AuPoint* tri = &earlier[i];
		bool closeBy = true;
		for(int a=0; a<3 && closeBy; a++)
		{
			const double low = std::min(At(tri[0], a), std::min(At(tri[1], a), At(tri[2], a)));
			const double high = std::max(At(tri[0], a), std::max(At(tri[1], a), At(tri[2], a)));
			closeBy = high > At(lo, a) - reach && low < At(hi, a) + reach;
		}
		if(!closeBy)
			continue;
		const double area = (tri[1] - tri[0]).Cross(tri[2] - tri[0]).Length() / 2;
		all += area;
		if(Matched(theirs, tri))
			kept += area;
	}
	return kept >= all * 0.95;
}

bool AuAiOpening::KeepsSupport(const AuScPart& fitting, const AuScPart& before, const AuScPart& after)
{
	AuScFaceList mine, old, made;
	fitting.Faces(mine);
	before.Faces(old);
	after.Faces(made);
	auto against = [](const AuScFace& face, const AuPoint& p, const AuPoint& facing)
	{
		const AuPoint n = face.FaceNormal(), q = face.Vertex(0);
		const AuAiExtent e = Box(face);
		const double reach = 0.3;
		return std::fabs(n.x * facing.x + n.y * facing.y + n.z * facing.z) > 0.95
				&& std::fabs((p.x - q.x) * n.x + (p.y - q.y) * n.y + (p.z - q.z) * n.z) < reach
				&& p.x > e.m_Lo.x - reach && p.x < e.m_Hi.x + reach && p.y > e.m_Lo.y - reach && p.y < e.m_Hi.y + reach
				&& p.z > e.m_Lo.z - reach && p.z < e.m_Hi.z + reach;
	};
	for(AuScFaceList::const_iterator mi = mine.cbegin(); mi != mine.cend(); ++mi)
		for(int k=0; k<(*mi)->VertexCount(); k++)
		{
			const AuPoint p = (*mi)->Vertex(k), facing = (*mi)->FaceNormal();
			for(AuScFaceList::const_iterator oi = old.cbegin(); oi != old.cend(); ++oi)
			{
				if(!against(**oi, p, facing))
					continue;
				const AuPoint n = (*oi)->FaceNormal(), q = (*oi)->Vertex(0);
				bool still = false;
				for(AuScFaceList::const_iterator ni = made.cbegin(); !still && ni != made.cend(); ++ni)
				{
					const AuPoint m = (*ni)->FaceNormal(), r = (*ni)->Vertex(0);
					still = m.x * n.x + m.y * n.y + m.z * n.z > 0.999
							&& std::fabs((r.x - q.x) * n.x + (r.y - q.y) * n.y + (r.z - q.z) * n.z) < 0.05
							&& against(**ni, p, facing);
				}
				if(!still)
					return false;
			}
		}
	return true;
}

bool AuAiOpening::Fill(quint16 id, const AuScParts& parts, const QSet<quint16>& removed, AuScParts& changed,
		QList<quint16>& walls, QString& error, int holes)
{
	const AuScPart* opening = parts.value(id);
	AuAiHole h;
	bool plain = true;
	if(!ReadHole(*opening, h, error, plain))
		return false;
	QString shapedError;
	if(!plain)
	{
		// Try the way through, then the box the fitting fills, as a hole with ragged edges in the wall can still be a box.
		if(FillShaped(id, parts, removed, changed, walls, shapedError))
			return true;
	}

	// How far the opening reaches along the way through: the part itself and the linings beside it.
	double from = At(h.m_Lo, h.m_T), to = At(h.m_Hi, h.m_T);
	QList<quint16> ids = parts.keys();
	std::sort(ids.begin(), ids.end());
	for(bool grew = true; grew;)
	{
		grew = false;
		foreach(quint16 wall, ids)
		{
			const AuScPart* part = changed.contains(wall) ? changed.value(wall) : parts.value(wall);
			if(removed.contains(wall) || !IsWall(*part))
				continue;
			AuScFaceList faces;
			part->Faces(faces);
			for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
			{
				const AuAiExtent e = Box(**fi);
				if(!IsLining(**fi, h) || At(e.m_Lo, h.m_T) > to + c_Close || At(e.m_Hi, h.m_T) < from - c_Close)
					continue;
				if(At(e.m_Lo, h.m_T) < from - c_Close || At(e.m_Hi, h.m_T) > to + c_Close)
					grew = true;
				from = std::min(from, At(e.m_Lo, h.m_T));
				to = std::max(to, At(e.m_Hi, h.m_T));
			}
		}
	}
	if(to - from > c_Depth)
	{
		error = "has linings running further than a doorway should";
		return false;
	}

	// Another opening sharing these linings would be left hanging.
	foreach(quint16 other, ids)
	{
		const AuScPart* part = parts.value(other);
		if(other == id || removed.contains(other) || (!part->IsDoor() && part->Type() != AuScPart::Part_Window))
			continue;
		AuScFaceList faces;
		part->Faces(faces);
		if(faces.isEmpty())
			continue;
		AuAiExtent e;
		faces.Extents(e.m_Lo, e.m_Hi);
		if(Overlaps(e, h, from, to))
		{
			error = QString("shares its opening with %1 (part %2); remove that as well").arg(part->TypeName()).arg(other);
			return false;
		}
	}

	int filled = 0;
	bool closed = false;
	foreach(quint16 wall, ids)
	{
		const AuScPart* part = changed.contains(wall) ? changed.value(wall) : parts.value(wall);
		if(removed.contains(wall) || !IsWall(*part))
			continue;
		AuScFaceList faces, kept;
		part->Faces(faces);
		QList<AuScFace*> patches;
		for(int end=0; end<2; end++)
		{
			const double plane = end ? to : from;
			if(end && to - from < c_Close)
				break;
			const AuScFace* model = Surround(faces, h, plane);
			if(model)
				patches.append(Patch(*model, h, plane));
		}
		// A slanted or ragged opening can have the wall's skin partway along it rather than at either end.
		bool lined = false;
		for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend() && !lined; ++fi)
		{
			const AuAiExtent e = Box(**fi);
			lined = IsLining(**fi, h) && At(e.m_Lo, h.m_T) >= from - c_Close && At(e.m_Hi, h.m_T) <= to + c_Close;
		}
		if(!plain && patches.isEmpty() && lined && to - from > c_Close)
		{
			QList<double> planes;
			for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
			{
				const AuAiExtent e = Box(**fi);
				const double at = At(e.m_Lo, h.m_T);
				if(Flat(e, h.m_T) && at > from + c_Close && at < to - c_Close)
				{
					bool known = false;
					foreach(double other, planes)
						known = known || std::fabs(other - at) < c_Close;
					if(!known)
						planes.append(at);
				}
			}
			std::sort(planes.begin(), planes.end());
			foreach(double plane, planes)
			{
				const AuScFace* model = Surround(faces, h, plane);
				if(model)
				{
					patches.append(Patch(*model, h, plane));
					break;
				}
			}
		}
		for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
		{
			const AuAiExtent e = Box(**fi);
			if(!IsLining(**fi, h) || At(e.m_Lo, h.m_T) < from - c_Close || At(e.m_Hi, h.m_T) > to + c_Close)
				kept.AddFace(**fi);
		}
		// Already closed, as when the pane of a pair between two rooms was removed just before.
		if(to - from < c_Close && patches.isEmpty() && changed.contains(wall) && Closed(faces, h, from))
			closed = true;
		if(patches.isEmpty())
			continue;		// Linings are only taken from a wall that has one of the holes.
		if(part->IsLocked() || part->IsHidden())
		{
			error = QString("is set in %1 (part %2), which is locked or hidden").arg(part->TypeName()).arg(wall);
			qDeleteAll(patches);
			return false;
		}
		filled += patches.size();
		foreach(AuScFace* patch, patches)
			kept.AddFace(*patch);
		qDeleteAll(patches);
		AuScPart* made = part->Clone();
		made->SetFaces(kept);
		delete changed.take(wall);
		changed.insert(wall, made);
		if(!walls.contains(wall))
			walls.append(wall);
	}
	if(to - from > c_Close ? filled < (plain ? holes : 1) : !filled && !closed)
	{
		error = !shapedError.isEmpty() ? shapedError : "has no hole in any wall that this can recognize; only rectangular openings in flat walls can be filled";
		return false;
	}
	return true;
}
