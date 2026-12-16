// AI assistance: changes to existing parts, listed under "changes" in an AI import file.
// The file format and what each operation leaves to be repaired are described in docs/ai/editing.md.
#include "auaiedit.h"
//
#include "auaianimate.h"
#include "auaiimport.h"
#include "auaiopening.h"
#include "audesign.h"
#include "auscdesign.h"
#include "auscface.h"
#include <QBuffer>
#include <QDataStream>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <algorithm>
#include <cmath>

namespace
{
	const int c_MaxChanges = 512;
	const double c_MaxMove = 5250;		// Feet; the width of the design space.
	const double c_Stale = 0.01;		// Feet an expected extent may differ from the part's.

	bool ReadVec(const QJsonValue& value, AuPoint& out)
	{
		const QJsonArray a = value.toArray();
		if(a.size() != 3)
			return false;
		double v[3];
		for(int i=0; i<3; i++)
		{
			if(!a[i].isDouble() || std::fabs(a[i].toDouble()) > c_MaxMove)
				return false;
			v[i] = a[i].toDouble();
		}
		out = AuPoint(v[0], v[1], v[2]);
		return true;
	}

	bool Near(const AuPoint& a, const AuPoint& b)
	{
		return std::fabs(a.x - b.x) <= c_Stale && std::fabs(a.y - b.y) <= c_Stale && std::fabs(a.z - b.z) <= c_Stale;
	}

	QByteArray Bytes(const AuScPart& part)
	{
		QByteArray bytes;
		QDataStream out(&bytes, QIODevice::WriteOnly);
		part >> out;
		return bytes;
	}

	QString Label(quint16 id, const AuScPart& part)
	{
		return QString("%1 (part %2)").arg(part.TypeName()).arg(id);
	}

	// The file must still describe the part as it is in the design.
	bool CheckExpected(const QJsonObject& change, const AuScPart& part, QString& error)
	{
		const QJsonObject expect = change.value("expect").toObject();
		if(expect.value("type").toString() != part.TypeName())
		{
			error = QString("expects a \"%1\" but the part is a \"%2\". Export the design again")
					.arg(expect.value("type").toString(), part.TypeName());
			return false;
		}
		AuPoint min, max, wantMin, wantMax;
		if(!part.ModelExtents(min, max))
			return true;
		if(!ReadVec(expect.value("min"), wantMin) || !ReadVec(expect.value("max"), wantMax))
		{
			error = "needs the part's \"min\" and \"max\" in \"expect\", as exported";
			return false;
		}
		if(!Near(min, wantMin) || !Near(max, wantMax))
		{
			error = "does not match where the part is now. Export the design again";
			return false;
		}
		return true;
	}

	struct AuAiPaint
	{
		int m_Texture;			// -1 = leave alone, as for the others.
		bool m_SetPaint;
		QColor m_Paint;
		double m_Glow;
		int m_Effect;
	};

	bool ReadPaint(const QJsonObject& change, AuAiPaint& p, QString& error)
	{
		p.m_Texture = -1;
		p.m_SetPaint = false;
		p.m_Glow = -1;
		p.m_Effect = -1;
		if(change.contains("texture"))
		{
			const double t = change.value("texture").toDouble(-1);
			if(t < 0 || t > 14 || t != std::floor(t))
			{
				error = "has a \"texture\" slot outside 0 to 14";
				return false;
			}
			p.m_Texture = int(t);
		}
		if(change.contains("paint"))
		{
			const QString text = change.value("paint").toString();
			p.m_SetPaint = true;
			if(text == "none")
				p.m_Paint = QColor(0, 0, 0, 0);
			else
			{
				p.m_Paint = QColor(text);
				if(!p.m_Paint.isValid())
				{
					error = "has a bad \"paint\" color; use \"#rrggbb\", \"#aarrggbb\" or \"none\"";
					return false;
				}
				// As when painting in the designer, colors may not be nearly black.
				qreal h, s, v;
				p.m_Paint.getHsvF(&h, &s, &v);
				if(v < .05)
				{
					const int alpha = p.m_Paint.alpha();
					p.m_Paint.setHsvF(h, s, .05);
					p.m_Paint.setAlpha(alpha);
				}
			}
		}
		if(change.contains("selfIllumination"))
		{
			p.m_Glow = change.value("selfIllumination").toDouble(-1);
			if(p.m_Glow < 0 || p.m_Glow > 1)
			{
				error = "has a bad \"selfIllumination\"; use a number from 0 to 1";
				return false;
			}
		}
		if(change.contains("effect"))
		{
			const QString name = change.value("effect").toString();
			const int index = AuAiImport::EffectNames().indexOf(name);
			if(name != "none" && index < 0)
			{
				error = "has an unknown \"effect\"; use \"none\" or one of " + AuAiImport::EffectNames().join(", ");
				return false;
			}
			p.m_Effect = index < 0 ? int(EFF_None) : int(EFF_FTLDrive1) + index;
		}
		if(p.m_Texture < 0 && !p.m_SetPaint && p.m_Glow < 0 && p.m_Effect < 0)
		{
			error = "needs at least one of \"texture\", \"paint\", \"selfIllumination\" and \"effect\"";
			return false;
		}
		return true;
	}

	// Applies 'p' to the faces of the part's current state. An empty 'which' means every face.
	void PaintState(AuScPart& part, const AuAiPaint& p, const QList<int>& which)
	{
		AuScFaceList faces;
		part.Faces(faces);
		AuScSelection selection;
		AuScSelectInfo& info = selection[1];		// AuScSelectInfo cannot be assigned, so fill it where it is.
		if(which.isEmpty())
			for(int i=0; i<faces.size(); i++)
				info.m_Faces.insert(quint32(i));
		else
			foreach(int i, which)
				if(i < faces.size())
					info.m_Faces.insert(quint32(i));
		if(info.m_Faces.isEmpty())
			return;
		if(p.m_Texture >= 0)
			part.TextureFaces(info, SC_TEXTURE_INDEX(p.m_Texture));
		if(p.m_SetPaint)
			part.PaintFaces(info, p.m_Paint);
		if(p.m_Glow >= 0)
			part.SetFaceSelfIllumination(info, float(p.m_Glow));
		if(p.m_Effect >= 0)
			part.EffectFaces(info, SURFACE_EFFECT(p.m_Effect));
	}

	bool Repaint(const QJsonObject& change, AuScPart& part, QString& error)
	{
		if(part.Type() == AuScPart::Part_RoomVoid || part.Type() == AuScPart::Part_HullVoid
				|| part.Type() == AuScPart::Part_EnvironmentVoid || part.IsPath())
		{
			error = "cannot repaint a void or a path, which players never see";
			return false;
		}
		AuScFaceList faces;
		part.Faces(faces);
		if(faces.isEmpty())
		{
			error = "names a part with no surfaces to repaint";
			return false;
		}
		QList<int> which;
		if(change.contains("faces"))
		{
			foreach(const QJsonValue& v, change.value("faces").toArray())
			{
				const int i = v.toInt(-1);
				if(i < 0 || i >= faces.size())
				{
					error = QString("has a face number outside 0 to %1").arg(faces.size() - 1);
					return false;
				}
				which.append(i);
			}
			if(which.isEmpty())
			{
				error = "has an empty \"faces\" list; leave it out to repaint every face";
				return false;
			}
		}
		AuAiPaint p;
		if(!ReadPaint(change, p, error))
			return false;
		const QByteArray before = Bytes(part);
		AuScStatePart* stated = dynamic_cast<AuScStatePart*>(&part);
		if(stated)
		{
			// Doors and the like look the same in every state.
			const quint8 current = stated->State();
			foreach(quint8 state, stated->StateNames().keys())
				if(stated->HasState(state))
				{
					stated->AuScStatePart::SetState(state);
					PaintState(part, p, which);
				}
			stated->AuScStatePart::SetState(current);
		}
		else
			PaintState(part, p, which);
		if(Bytes(part) == before)
		{
			error = "changes nothing: the part already looks like that, or cannot be repainted that way";
			return false;
		}
		return true;
	}

	// Faces of a hull, room or mesh are mapped again the way the importer maps its own: one copy of the texture per
	// 8 ft, lined up with the grid, each face by itself. A quad whose halves do not lie in one plane smears one half when
	// it is mapped as a whole, so "split" can first turn quads into two triangles each.
	const double c_RemapTextureSize = 8;
	const double c_BentDegrees = 2;

	QString QuadKey(const AuScFace& face)
	{
		// The corners of a quad in a form that does not depend on which corner is first or which way it winds.
		QStringList corners;
		for(int i=0; i<face.VertexCount(); i++)
		{
			const AuPoint q = face.Vertex(i);
			corners << QString("%1,%2,%3").arg(qRound(q.x * 10000)).arg(qRound(q.y * 10000)).arg(qRound(q.z * 10000));
		}
		corners.sort();
		return corners.join(";");
	}

	double QuadBend(const AuScFace& face, int& diagonal)
	{
		// The smaller bend of the two ways to cut the quad, and which way (0: from corner 0, 1: from corner 1).
		AuPoint v[4];
		for(int i=0; i<4; i++)
			v[i] = face.Vertex(i);
		const AuPoint n[4] = {
			(v[1] - v[0]).Cross(v[2] - v[0]), (v[2] - v[0]).Cross(v[3] - v[0]),
			(v[2] - v[1]).Cross(v[3] - v[1]), (v[3] - v[1]).Cross(v[0] - v[1]) };
		double best = 180;
		diagonal = 0;
		for(int k=0; k<2; k++)
		{
			const AuPoint& a = n[k*2];
			const AuPoint& b = n[k*2 + 1];
			const double la = a.Length(), lb = b.Length();
			if(la < 1e-9 || lb < 1e-9)
				continue;
			const double c = std::min(1.0, std::max(-1.0, a.Dot(b) / (la * lb)));
			const double degrees = std::acos(c) * 180 / 3.14159265358979;
			if(degrees < best)
			{
				best = degrees;
				diagonal = k;
			}
		}
		return best;
	}

	// How the chosen faces are mapped: one of the designer's own texture methods, as its dialogs run them.
	struct MapSpec
	{
		QString m_Method;				// "" keeps the importer's own per-face mapping.
		int m_Texture;					// Palette slot to put on the faces, or -1 to keep each face's own.
		double m_Size;					// Feet per copy of the texture.
		double m_Angle;					// Radians; faces this close to parallel count as facing the same way.
		bool m_GridAlign;
		int m_Axis;
		int m_Repeats;					// Cylindrical and spherical.
		AuMatrix4x4 m_Plane;
		bool m_HaveOrigin;				// "grid" gave an origin; otherwise a cylinder or sphere is centered on its faces.
		AuPoint m_Origin;
		double m_Turn[3];				// Degrees about the grid's X, Y and Z.
		int m_Effect;					// A SURFACE_EFFECT to map in place of the texture, or EFF_None.
		int m_Around;					// Cylindrical and spherical: the axis they go around (0, 1, 2), or -1.
		bool m_Move, m_Rotate, m_Stretch;
		QPointF m_MoveBy, m_Pivot, m_Base;
		double m_Degrees, m_ScaleX, m_ScaleY;
		MapSpec() : m_Texture(-1), m_Size(c_RemapTextureSize), m_Angle(2 * 3.14159265358979 / 180), m_GridAlign(true), m_Axis(1),
				m_Repeats(10), m_HaveOrigin(false), m_Origin(0, 0, 0), m_Effect(EFF_None), m_Around(-1), m_Move(false), m_Rotate(false), m_Stretch(false), m_Degrees(0), m_ScaleX(1), m_ScaleY(1)
		{
			m_Turn[0] = m_Turn[1] = m_Turn[2] = 0;
		}
	};

	bool ReadPair(const QJsonValue& v, QPointF& out)
	{
		const QJsonArray a = v.toArray();
		if(a.size() != 2 || !a[0].isDouble() || !a[1].isDouble())
			return false;
		out = QPointF(a[0].toDouble(), a[1].toDouble());
		return true;
	}

	bool ReadMapping(const QJsonObject& change, MapSpec& m, QString& error)
	{
		m.m_Method = change.value("method").toString();
		const QStringList methods = QStringList() << "" << "byFace" << "byFacing" << "edges" << "horizontal" << "vertical"
				<< "project" << "cylindrical" << "spherical";
		if(!methods.contains(m.m_Method))
		{
			error = "needs \"method\" to be byFace, byFacing, edges, horizontal, vertical, project, cylindrical or spherical";
			return false;
		}
		if(m.m_Method.isEmpty())
			foreach(const QString& key, QStringList() << "texture" << "size" << "angle" << "gridAlign" << "axis" << "repeats" << "grid" << "around" << "effect")
				if(change.contains(key))
				{
					error = "has \"" + key + "\" but no \"method\"; name how the faces are to be mapped";
					return false;
				}
		if(change.contains("effect"))
		{
			// The designer maps a surface effect (an engine glow, a shield shimmer) with the same methods as a texture.
			const int index = AuAiImport::EffectNames().indexOf(change.value("effect").toString());
			if(index < 0 || m.m_Method.isEmpty())
			{
				error = "needs \"effect\" to name one of " + AuAiImport::EffectNames().join(", ") + ", with a \"method\"";
				return false;
			}
			if(change.contains("texture"))
			{
				error = "has both \"effect\" and \"texture\"; map one";
				return false;
			}
			m.m_Effect = EFF_FTLDrive1 + index;
		}
		if(change.contains("texture"))
		{
			m.m_Texture = change.value("texture").toInt(-1);
			if(m.m_Texture < 0 || m.m_Texture > 14)
			{
				error = "needs \"texture\" to be a palette slot from 0 to 14";
				return false;
			}
		}
		if(change.contains("size"))
		{
			m.m_Size = change.value("size").toDouble(0);
			if(m.m_Size < 0.1 || m.m_Size > 1000)
			{
				error = "needs \"size\" (feet per copy of the texture) from 0.1 to 1000";
				return false;
			}
		}
		if(change.contains("angle"))
		{
			const double degrees = change.value("angle").toDouble(-1);
			if(degrees < 0 || degrees > 180)
			{
				error = "needs \"angle\" (degrees) from 0 to 180";
				return false;
			}
			m.m_Angle = degrees * 3.14159265358979 / 180;
		}
		m.m_GridAlign = change.value("gridAlign").toBool(true);
		if(change.contains("axis"))
		{
			const QString axis = change.value("axis").toString();
			m.m_Axis = axis == "x" ? 0 : axis == "y" ? 1 : axis == "z" ? 2 : -1;
			if(m.m_Axis < 0)
			{
				error = "needs \"axis\" to be x, y or z";
				return false;
			}
		}
		if(change.contains("repeats"))
		{
			m.m_Repeats = change.value("repeats").toInt(0);
			if(m.m_Repeats < 1 || m.m_Repeats > 1000)
			{
				error = "needs \"repeats\" from 1 to 1000";
				return false;
			}
		}
		if(change.contains("around"))
		{
			const QString around = change.value("around").toString();
			m.m_Around = around == "x" ? 0 : around == "y" ? 1 : around == "z" ? 2 : -1;
			if(m.m_Around < 0 || (m.m_Method != "cylindrical" && m.m_Method != "spherical"))
			{
				error = "needs \"around\" to be x, y or z, and only goes with the cylindrical and spherical methods";
				return false;
			}
		}
		if(change.contains("grid"))
		{
			// The grid plane the designer's wrapping uses: where its origin is and how it is turned. A cylinder goes around
			// the grid's X axis, a sphere around its Z axis, and a projection goes along its Z axis.
			const QJsonObject g = change.value("grid").toObject();
			if(g.contains("origin"))
			{
				if(!ReadVec(g.value("origin"), m.m_Origin))
				{
					error = "needs \"grid\" \"origin\" to be three distances in feet";
					return false;
				}
				m.m_HaveOrigin = true;
			}
			const QJsonObject r = g.value("rotate").toObject();
			m.m_Turn[0] = r.value("x").toDouble(0);
			m.m_Turn[1] = r.value("y").toDouble(0);
			m.m_Turn[2] = r.value("z").toDouble(0);
			if(m.m_Around >= 0 && (m.m_Turn[0] || m.m_Turn[1] || m.m_Turn[2]))
			{
				error = "has both \"around\" and a \"grid\" \"rotate\"; use one";
				return false;
			}
		}
		if(change.contains("adjust"))
		{
			// What the designer's texture editor does to texture positions, in copies of the texture.
			const QJsonObject a = change.value("adjust").toObject();
			if(a.contains("move"))
			{
				m.m_Move = ReadPair(a.value("move"), m.m_MoveBy);
				if(!m.m_Move)
				{
					error = "needs \"adjust\" \"move\" to be two numbers, across and up, in copies of the texture";
					return false;
				}
			}
			if(a.contains("rotate"))
			{
				const QJsonObject r = a.value("rotate").toObject();
				m.m_Rotate = ReadPair(r.value("pivot"), m.m_Pivot) && r.value("degrees").isDouble();
				if(!m.m_Rotate)
				{
					error = "needs \"adjust\" \"rotate\" to have a \"pivot\" of two numbers and \"degrees\"";
					return false;
				}
				m.m_Degrees = r.value("degrees").toDouble();
			}
			if(a.contains("stretch"))
			{
				const QJsonObject r = a.value("stretch").toObject();
				QPointF scale;
				m.m_Stretch = ReadPair(r.value("base"), m.m_Base) && ReadPair(r.value("scale"), scale) && scale.x() > 0 && scale.y() > 0;
				if(!m.m_Stretch)
				{
					error = "needs \"adjust\" \"stretch\" to have a \"base\" of two numbers and a \"scale\" of two numbers above 0";
					return false;
				}
				m.m_ScaleX = scale.x();
				m.m_ScaleY = scale.y();
			}
			if(!m.m_Move && !m.m_Rotate && !m.m_Stretch)
			{
				error = "needs \"adjust\" to have \"move\", \"rotate\" or \"stretch\"";
				return false;
			}
		}
		return true;
	}

	// Runs the chosen method on the faces 'chosen' (indexes into 'faces'), once for each texture slot among them so each
	// keeps its own slot unless one was asked for.
	void MapFaces(AuScFaceList& faces, const QSet<quint32>& chosen, MapSpec m)
	{
		// The grid plane: a cylinder or sphere with no origin given is centered on the faces it covers.
		if(!m.m_HaveOrigin && (m.m_Method == "cylindrical" || m.m_Method == "spherical"))
		{
			AuPoint lo(1e30, 1e30, 1e30), hi(-1e30, -1e30, -1e30);
			foreach(quint32 i, chosen)
				for(int k=0; k<faces[i]->VertexCount(); k++)
				{
					const AuPoint q = faces[i]->Vertex(k);
					lo = AuPoint(std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z));
					hi = AuPoint(std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z));
				}
			m.m_Origin = AuPoint((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, (lo.z + hi.z) / 2);
		}
		const double radians = 3.14159265358979 / 180;
		m.m_Plane = AuMatrix4x4();
		m.m_Plane.Translate(m.m_Origin);
		if(m.m_Around >= 0)
		{
			// A cylinder goes around the grid's X axis and a sphere around its Z axis.
			if(m.m_Method == "cylindrical")
			{
				if(m.m_Around == 1)
					m.m_Plane.RotateZ(90 * radians);
				else if(m.m_Around == 2)
					m.m_Plane.RotateY(90 * radians);
			}
			else
			{
				if(m.m_Around == 0)
					m.m_Plane.RotateY(90 * radians);
				else if(m.m_Around == 1)
					m.m_Plane.RotateX(90 * radians);
			}
		}
		else
		{
			m.m_Plane.RotateX(m.m_Turn[0] * radians);
			m.m_Plane.RotateY(m.m_Turn[1] * radians);
			m.m_Plane.RotateZ(m.m_Turn[2] * radians);
		}
		if(m.m_Effect != EFF_None && !m.m_Method.isEmpty())
		{
			AuScSelectInfo sel;
			sel.m_Faces = chosen;
			const SURFACE_EFFECT effect = SURFACE_EFFECT(m.m_Effect);
			if(m.m_Method == "project")
				faces.EffectProject(sel, effect, m.m_Size, m.m_Plane);
			else if(m.m_Method == "cylindrical")
				faces.EffectCylindrical(sel, effect, quint16(m.m_Repeats), m.m_Size, m.m_Plane);
			else if(m.m_Method == "spherical")
				faces.EffectSpherical(sel, effect, quint16(m.m_Repeats), m.m_Plane);
			else
				faces.EffectUnwrap(sel, effect, m.m_Size, m.m_Method == "byFacing" ? AuScFaceList::UNWRAP_ByFacing
						: m.m_Method == "edges" ? AuScFaceList::UNWRAP_Edges : m.m_Method == "horizontal" ? AuScFaceList::UNWRAP_Horizontal
						: m.m_Method == "vertical" ? AuScFaceList::UNWRAP_Vertical : AuScFaceList::UNWRAP_ByFace,
						m.m_Angle, m.m_GridAlign, m.m_Axis, m.m_Plane);
		}
		QMap<int, QSet<quint32> > bySlot;
		if(m.m_Effect == EFF_None)
			foreach(quint32 i, chosen)
			bySlot[m.m_Texture >= 0 ? m.m_Texture : faces[i]->TextureIndex()].insert(i);
		for(QMap<int, QSet<quint32> >::const_iterator si = bySlot.cbegin(); si != bySlot.cend(); ++si)
		{
			AuScSelectInfo sel;
			sel.m_Faces = si.value();
			const quint8 slot = quint8(si.key());
			if(m.m_Method == "byFace")
				faces.TextureUnwrap(sel, slot, m.m_Size, AuScFaceList::UNWRAP_ByFace, m.m_Angle, m.m_GridAlign, m.m_Axis, m.m_Plane);
			else if(m.m_Method == "byFacing")
				faces.TextureUnwrap(sel, slot, m.m_Size, AuScFaceList::UNWRAP_ByFacing, m.m_Angle, m.m_GridAlign, m.m_Axis, m.m_Plane);
			else if(m.m_Method == "edges")
				faces.TextureUnwrap(sel, slot, m.m_Size, AuScFaceList::UNWRAP_Edges, m.m_Angle, m.m_GridAlign, m.m_Axis, m.m_Plane);
			else if(m.m_Method == "horizontal")
				faces.TextureUnwrap(sel, slot, m.m_Size, AuScFaceList::UNWRAP_Horizontal, m.m_Angle, m.m_GridAlign, m.m_Axis, m.m_Plane);
			else if(m.m_Method == "vertical")
				faces.TextureUnwrap(sel, slot, m.m_Size, AuScFaceList::UNWRAP_Vertical, m.m_Angle, m.m_GridAlign, m.m_Axis, m.m_Plane);
			else if(m.m_Method == "project")
				faces.TextureProject(sel, slot, m.m_Size, m.m_Plane);
			else if(m.m_Method == "cylindrical")
				faces.TextureCylindrical(sel, slot, quint16(m.m_Repeats), m.m_Size, m.m_Plane);
			else if(m.m_Method == "spherical")
				faces.TextureSpherical(sel, slot, quint16(m.m_Repeats), m.m_Plane);
		}
		if(m.m_Move || m.m_Rotate || m.m_Stretch)
		{
			AuScSelectInfo sel;
			sel.m_Faces = chosen;
			quint32 vertex = 0;
			for(int i=0; i<faces.size(); i++)
			{
				const int count = faces[i]->VertexCount();
				if(chosen.contains(quint32(i)))
					for(int k=0; k<count; k++)
						sel.m_Vertices.insert(vertex + k);
				vertex += count;
			}
			const bool effect = m.m_Effect != EFF_None;
			if(m.m_Move)
				effect ? faces.EffectMove(sel, m.m_MoveBy) : faces.TextureMove(sel, m.m_MoveBy);
			if(m.m_Rotate)
				effect ? faces.EffectRotate(sel, m.m_Pivot, m.m_Degrees * 3.14159265358979 / 180)
						: faces.TextureRotate(sel, m.m_Pivot, m.m_Degrees * 3.14159265358979 / 180);
			if(m.m_Stretch)
				effect ? faces.EffectStretch(sel, m.m_Base, m.m_ScaleX, m.m_ScaleY)
						: faces.TextureStretch(sel, m.m_Base, m.m_ScaleX, m.m_ScaleY);
		}
	}

	// Lower case letters only, so "fuel_coupling", "Fuel Coupling" and "fuelCoupling" are the same name.
	QString Plain(const QString& name)
	{
		QString plain;
		for(int i=0; i<name.size(); i++)
			if(name.at(i).isLetter())
				plain += name.at(i).toLower();
		return plain;
	}

	// Changes gravity and who and what can reach into a room void: "gravity" (artificial, natural or zero), "up", "holdAccess"
	// and "personnelAccess", whichever are given.
	bool SetVoid(const QJsonObject& change, AuScPart& part, QString& description, QString& error)
	{
		if(part.Type() != AuScPart::Part_RoomVoid)
		{
			error = "can only set the properties of a room void";
			return false;
		}
		if(!change.contains("gravity") && !change.contains("up") && !change.contains("holdAccess")
				&& !change.contains("personnelAccess"))
		{
			error = "needs \"gravity\", \"up\", \"holdAccess\" or \"personnelAccess\"";
			return false;
		}
		if(change.contains("gravity") || change.contains("up"))
		{
			GRAVITY gravity = part.GravityType();
			AuPoint up = part.GravityUp(AuMatrix4x4());
			if(change.contains("gravity"))
			{
				const QString name = Plain(change.value("gravity").toString());
				if(name == "artificial")
					gravity = G_Artificial;
				else if(name == "natural")
					gravity = G_Natural;
				else if(name == "zero")
					gravity = G_Zero;
				else
				{
					error = "has unknown gravity; use artificial, natural or zero";
					return false;
				}
				description += QString("gravity %1").arg(change.value("gravity").toString());
			}
			if(change.contains("up"))
			{
				const QJsonArray a = change.value("up").toArray();
				if(a.size() != 3)
				{
					error = "needs \"up\" to be a direction given as three numbers";
					return false;
				}
				up = AuPoint(a.at(0).toDouble(), a.at(1).toDouble(), a.at(2).toDouble());
				const double len = std::sqrt(up.x*up.x + up.y*up.y + up.z*up.z);
				if(len < 0.1)
				{
					error = "needs \"up\" to be a direction given as three numbers";
					return false;
				}
				up = AuPoint(up.x / len, up.y / len, up.z / len);
				description += (description.isEmpty() ? "" : ", ") + QString("up");
			}
			part.SetGravity(gravity, up);
		}
		return AuAiEdit::ApplyVoidAccess(change, part, description, error);
	}

	bool Retexture(const QJsonObject& change, AuScPart& part, QString& description, QString& error)
	{
		if(!part.IsHullMesh() && !part.IsRoomMesh() && part.Type() != AuScPart::Part_Mesh)
		{
			error = "can only be retextured when it is a hull, a room or a mesh";
			return false;
		}
		const QString split = change.value("split").toString("none");
		if(split != "none" && split != "bent" && split != "all")
		{
			error = "needs \"split\" to be none, bent or all";
			return false;
		}
		MapSpec map;
		if(!ReadMapping(change, map, error))
			return false;
		AuScFaceList faces;
		part.Faces(faces);
		if(faces.isEmpty())
		{
			error = "names a part with no surfaces to retexture";
			return false;
		}
		QSet<int> chosen;
		if(change.contains("faces"))
		{
			foreach(const QJsonValue& v, change.value("faces").toArray())
			{
				const int i = v.toInt(-1);
				if(i < 0 || i >= faces.size())
				{
					error = QString("has a face number outside 0 to %1").arg(faces.size() - 1);
					return false;
				}
				chosen.insert(i);
			}
			if(chosen.isEmpty())
			{
				error = "has an empty \"faces\" list; leave it out to retexture every face";
				return false;
			}
		}
		if(change.contains("box"))
		{
			const QJsonObject box = change.value("box").toObject();
			AuPoint lo, hi;
			if(!ReadVec(box.value("min"), lo) || !ReadVec(box.value("max"), hi))
			{
				error = "needs \"box\" to have \"min\" and \"max\", three numbers each";
				return false;
			}
			for(int i=0; i<faces.size(); i++)
			{
				AuPoint c(0, 0, 0);
				const int count = faces[i]->VertexCount();
				for(int k=0; k<count; k++)
				{
					const AuPoint q = faces[i]->Vertex(k);
					c = AuPoint(c.x + q.x / count, c.y + q.y / count, c.z + q.z / count);
				}
				if(c.x >= lo.x && c.x <= hi.x && c.y >= lo.y && c.y <= hi.y && c.z >= lo.z && c.z <= hi.z
						&& (!change.contains("faces") || chosen.contains(i)))
					chosen.insert(i);
				else
					chosen.remove(i);
			}
			if(chosen.isEmpty())
			{
				error = "has a \"box\" with none of the part's faces in it";
				return false;
			}
		}
		const QByteArray before = Bytes(part);
		AuScFaceList out;
		QSet<quint32> mine;			// Faces of 'out' being mapped.
		const bool legacy = map.m_Method.isEmpty() && change.contains("adjust") == false;
		int split2 = 0, mapped = 0;
		for(int i=0; i<faces.size(); i++)
		{
			const AuScFace& face = *faces[i];
			const bool take = chosen.isEmpty() || chosen.contains(i);
			int diagonal = 0;
			if(take && split != "none" && face.VertexCount() == 4
					&& (split == "all" || QuadBend(face, diagonal) > c_BentDegrees))
			{
				QuadBend(face, diagonal);
				const int a = diagonal;
				const AuScPoint v[4] = { face.Vertex(0), face.Vertex(1), face.Vertex(2), face.Vertex(3) };
				// Keeps the order of the corners, so the winding stays as it was.
				AuScFaceTri t1(face, v[a], v[(a+1)%4], v[(a+2)%4]);
				AuScFaceTri t2(face, v[a], v[(a+2)%4], v[(a+3)%4]);
				for(AuScFaceTri* t : { &t1, &t2 })
				{
					const AuPoint n = t->FaceNormal();
					if(legacy)
						t->TextureUnwrap(t->TextureIndex(), c_RemapTextureSize, true, std::fabs(n.z) > 0.99 ? 1 : 2, AuMatrix4x4());
					out.AddFace(*t);
					mine.insert(quint32(out.size() - 1));
					mapped++;
				}
				split2++;
				continue;
			}
			out.AddFace(face);
			if(take)
			{
				AuScFace* added = out.last();
				const AuPoint n = added->FaceNormal();
				if(legacy)
					added->TextureUnwrap(added->TextureIndex(), c_RemapTextureSize, true, std::fabs(n.z) > 0.99 ? 1 : 2, AuMatrix4x4());
				mine.insert(quint32(out.size() - 1));
				mapped++;
			}
		}
		if(!legacy)
			MapFaces(out, mine, map);
		part.SetFaces(out);
		if(Bytes(part) == before)
		{
			error = "changes nothing: those faces are already mapped that way";
			return false;
		}
		description = QString("map %1 face%2 again").arg(mapped).arg(mapped == 1 ? "" : "s");
		if(!map.m_Method.isEmpty())
			description += " by " + map.m_Method;
		if(change.contains("adjust"))
			description += ", moving the texture";
		if(split2)
			description += QString(", after splitting %1 quad%2 in two").arg(split2).arg(split2 == 1 ? "" : "s");
		return true;
	}

	bool Move(const QJsonObject& change, AuScPart& part, QString& description, QString& error)
	{
		AuPoint by(0, 0, 0), about(0, 0, 0);
		double degrees = 0;
		if(change.contains("by") && !ReadVec(change.value("by"), by))
		{
			error = "needs \"by\" to be three distances in feet";
			return false;
		}
		if(change.contains("rotate"))
		{
			const QJsonObject r = change.value("rotate").toObject();
			degrees = r.value("degrees").toDouble(0);
			if(!ReadVec(r.value("about"), about) || degrees == 0 || std::fabs(degrees) > 360)
			{
				error = "needs \"rotate\" to have \"about\" [x,y,z] and \"degrees\" up to 360 either way";
				return false;
			}
		}
		if(by.x == 0 && by.y == 0 && by.z == 0 && degrees == 0)
		{
			error = "needs \"by\" or \"rotate\"";
			return false;
		}
		// Turned about a vertical axis first, then shifted.
		AuMatrix4x4 t;
		t.Translate(about.x + by.x, about.y + by.y, about.z + by.z);
		if(degrees != 0)
			t.RotateZ(degrees * 3.14159265358979323846 / 180);
		t.Translate(-about.x, -about.y, -about.z);
		const QByteArray before = Bytes(part);
		part.Transform(t);
		if(Bytes(part) == before)
		{
			error = "changes nothing: this part cannot be moved";
			return false;
		}
		AuPoint min, max;
		if(part.ModelExtents(min, max) && (std::max(std::fabs(min.x), std::fabs(max.x)) > c_MaxMove/2
				|| std::max(std::fabs(min.y), std::fabs(max.y)) > c_MaxMove/2
				|| std::max(std::fabs(min.z), std::fabs(max.z)) > c_MaxMove/2))
		{
			error = "would move the part outside the design space";
			return false;
		}
		QStringList what;
		if(degrees != 0)
			what << QString("turned %1 degrees").arg(degrees);
		if(by.x != 0 || by.y != 0 || by.z != 0)
			what << QString("shifted [%1, %2, %3] ft").arg(by.x).arg(by.y).arg(by.z);
		description = what.join(", ");
		return true;
	}

	// Gives an existing room, mesh, hull or room void a new shape, keeping its id and what is linked to it.
	bool Replace(const QJsonObject& change, quint16 id, const AuScParts& parts, const QSet<quint16>& deleted,
			const QSet<quint16>& altered, AuAiEdit::AuAiChangeSet& edit, QString& error)
	{
		const AuScPart& part = *parts.value(id);
		const int type = part.Type();
		const QString kind = type == AuScPart::Part_Room ? "room" : type == AuScPart::Part_Mesh ? "mesh"
				: type == AuScPart::Part_Hull ? "hull" : type == AuScPart::Part_RoomVoid ? "roomVoid" : "";
		if(kind.isEmpty())
		{
			error = "can only replace the shape of a room, mesh, hull or room void";
			return false;
		}
		if(altered.contains(id) || deleted.contains(id))
			error = "replaces a part that the file also changes or deletes";
		if(!error.isEmpty())
			return false;
		QJsonObject shape = change.value("shape").toObject();
		shape.insert("type", kind);
		shape.remove("ref");
		QJsonObject doc;
		doc.insert("format", QString("openshores-ai-import"));
		doc.insert("version", 1);
		doc.insert("parts", QJsonArray() << shape);
		AuScParts made;
		QString why;
		if(!AuAiImport::FromJson(QJsonDocument(doc).toJson(), made, why) || made.count() != 1)
		{
			error = "has a bad \"shape\": " + why;
			return false;
		}
		AuScFaceList faces;
		(*made.cbegin())->Faces(faces);
		AuScPart* copy = part.Clone();
		copy->SetFaces(faces);
		// Doors and windows set in the old walls must still have their hole in the new shape, and fittings must still have a surface under them.
		// A room void has no walls and carries no fittings: a door passing through it is linked to it, not set in it.
		QList<quint16> ids = type == AuScPart::Part_RoomVoid ? QList<quint16>() : parts.keys();
		std::sort(ids.begin(), ids.end());
		foreach(quint16 other, ids)
		{
			const AuScPart* fitting = parts.value(other);
			if(!error.isEmpty() || other == id || deleted.contains(other))
				continue;
			const bool opening = fitting->IsDoor() || fitting->Type() == AuScPart::Part_Window;
			if(!opening && !fitting->IsConsole() && fitting->Type() != AuScPart::Part_Decal
					&& !dynamic_cast<const AuScScreen*>(fitting))
				continue;
			if(opening ? !AuAiOpening::LiesOn(*fitting, part) || AuAiOpening::StaysOpen(*fitting, part, *copy)
					: AuAiOpening::KeepsSupport(*fitting, part, *copy))
				continue;
			error = opening ? QString("closes the opening that %1 is set in; keep a hole there in the new shape, or remove it with removeOpening in the same file")
					.arg(Label(other, *fitting))
					: QString("would leave %1 without the surface it is on; keep that surface, or delete the fitting")
					.arg(Label(other, *fitting));
		}
		if(!error.isEmpty())
		{
			delete copy;
			return false;
		}
		delete edit.m_Changed.take(id);		// A filled opening in the old shape no longer matters.
		edit.m_Changed.insert(id, copy);
		return true;
	}

	// True if the door stands where the lift's car opening comes at this stop. Several lifts may use the same stop names.
	bool AtStop(const AuScPart& door, const AuScPart& lift, const QString& stop)
	{
		AuScPart* drawn = lift.Clone();
		static_cast<AuScLift*>(drawn)->SetStop(QString());
		static_cast<AuScLift*>(drawn)->SetState(AuScLift::DoorJig);
		AuScFaceList jig, faces;
		drawn->Faces(jig);
		delete drawn;
		door.Faces(faces);
		if(jig.isEmpty() || faces.isEmpty())
			return false;
		AuPoint lo, hi, min, max;
		jig.Extents(lo, hi);
		faces.Extents(min, max);
		const AuPoint by = static_cast<const AuScLift&>(lift).StopMatrixAt(stop).Translation();
		return min.x < hi.x + by.x && max.x > lo.x + by.x && min.y < hi.y + by.y && max.y > lo.y + by.y
				&& min.z < hi.z + by.z && max.z > lo.z + by.z;
	}

	// What moving or deleting parts may leave for someone to put right.
	void Warn(const AuScDesign& design, const QSet<quint16>& moved, const QSet<quint16>& deleted, QStringList& warnings)
	{
		QStringList openings, walls, routes, links;
		const AuScParts& parts = design.Parts();
		QList<quint16> ids = (moved + deleted).values();
		std::sort(ids.begin(), ids.end());
		foreach(quint16 id, ids)
		{
			const AuScPart* part = parts.value(id);
			const int type = part->Type();
			if(type == AuScPart::Part_Door || type == AuScPart::Part_Window)
				openings << Label(id, *part);
			else if(type == AuScPart::Part_Room || type == AuScPart::Part_Hull)
				walls << Label(id, *part);
			if(type == AuScPart::Part_Room || type == AuScPart::Part_RoomVoid || part->IsPath() || part->IsDoor()
					|| type == AuScPart::Part_Lift)
				routes << Label(id, *part);
		}
		// A part tied to a moved one stays behind unless it is moved too.
		for(AuScParts::const_iterator pi = parts.cbegin(); pi != parts.cend(); ++pi)
		{
			const quint16 other = (*pi)->AssociatedPartId();
			if(!other || !parts.contains(other) || deleted.contains(pi.key()) || deleted.contains(other))
				continue;
			if(moved.contains(pi.key()) != moved.contains(other))
				links << Label(pi.key(), **pi) + " is linked to " + Label(other, *parts.value(other));
		}
		if(!openings.isEmpty())
			warnings << "Openings cut in walls stay where they were, and none are cut at a new place. Check the walls around: "
					+ openings.join(", ") + ".";
		if(!walls.isEmpty())
			warnings << "Doors, windows and fittings set in these do not follow them: " + walls.join(", ") + ".";
		if(!links.isEmpty())
			warnings << "Only one of each linked pair moves: " + links.join("; ") + ".";
		if(!routes.isEmpty())
			warnings << "Check that crew can still walk their routes after changes to: " + routes.join(", ") + ".";
	}
}

int AuAiEdit::SplitDamagedQuads(const AuScFaceList& before, AuScFaceList& after)
{
	// The designer draws a four-cornered face that is not flat as four triangles round the average of its corners, which
	// strays outside the face when a corner points inward. A cut joins triangles into quads without looking at that, so
	// the quads it made, and only those, are split again along the diagonal that stays inside.
	QSet<QString> known;
	for(int i=0; i<before.size(); i++)
		if(before[i]->VertexCount() == 4)
			known.insert(QuadKey(*before[i]));
	AuScFaceList out;
	int split = 0;
	for(int i=0; i<after.size(); i++)
	{
		const AuScFace& face = *after[i];
		int reflex = -1;
		if(face.VertexCount() == 4 && !known.contains(QuadKey(face)))
		{
			AuPoint v[4];
			for(int k=0; k<4; k++)
				v[k] = face.Vertex(k);
			// A quad is drawn as two triangles along one fixed diagonal, or as four round its middle when it is bent, so it
			// is only safe when it is convex. Whether it is flat does not matter: a flat quad with an inward corner or a
			// twist is drawn outside its outline as well.
			AuPoint n(0, 0, 0);
			for(int k=0; k<4; k++)
			{
				const AuPoint c = v[k].Cross(v[(k+1)%4]);
				n = AuPoint(n.x + c.x, n.y + c.y, n.z + c.z);
			}
			const double reach = std::max(1e-9, (v[2] - v[0]).Length() * (v[3] - v[1]).Length());
			bool convex = n.Length() > 1e-6 * reach;
			for(int k=0; convex && k<4; k++)
				convex = (v[(k+1)%4] - v[k]).Cross(v[(k+2)%4] - v[(k+1)%4]).Dot(n) > 0;
			if(!convex)
			{
				// Cut along the diagonal whose two triangles face the same way, as nearly as the corners allow.
				double bestScore = -1e30;
				for(int a=0; a<2; a++)
				{
					const AuPoint n1 = (v[(a+1)%4] - v[a]).Cross(v[(a+2)%4] - v[a]);
					const AuPoint n2 = (v[(a+2)%4] - v[a]).Cross(v[(a+3)%4] - v[a]);
					const double l1 = n1.Length(), l2 = n2.Length();
					if(l1 < 1e-12 || l2 < 1e-12)
						continue;
					const double score = n1.Dot(n2) / (l1 * l2);
					if(score > bestScore)
					{
						bestScore = score;
						reflex = a;
					}
				}
				if(reflex < 0)
					reflex = 0;
			}
		}
		if(reflex < 0)
		{
			out.AddFace(face);
			continue;
		}
		const int a = reflex;
		const AuScPoint v[4] = { face.Vertex(0), face.Vertex(1), face.Vertex(2), face.Vertex(3) };
		AuScFaceTri t1(face, v[a], v[(a+1)%4], v[(a+2)%4]);
		AuScFaceTri t2(face, v[a], v[(a+2)%4], v[(a+3)%4]);
		out.AddFace(t1);
		out.AddFace(t2);
		split++;
	}
	if(split)
		after = out;
	return split;
}

bool AuAiEdit::ApplyVoidAccess(const QJsonObject& obj, AuScPart& part, QString& description, QString& error)
{
	if(obj.contains("holdAccess"))
	{
		static const struct { const char* name; HOLD_ACCESS value; } holds[] = {
			{"inaccessible", HOLD_Inaccessible}, {"none", HOLD_Inaccessible}, {"armory", HOLD_Armory}, {"bar", HOLD_Bar},
			{"feeder", HOLD_Feeder}, {"fuelcoupling", HOLD_FuelCoupling}, {"vehiclebay", HOLD_VehicleBay}, {"garage", HOLD_VehicleBay},
			{"hold", HOLD_Hold}, {"pantry", HOLD_Pantry}, {"pharmacy", HOLD_Pharmacy}, {"wardrobe", HOLD_Wardrobe}};
		const QString name = Plain(obj.value("holdAccess").toString());
		bool found = false;
		for(unsigned i=0; i<sizeof(holds)/sizeof(holds[0]) && !found; i++)
			if(name == holds[i].name)
			{
				part.SetHoldAccess(holds[i].value);
				found = true;
			}
		if(!found)
		{
			error = "has unknown \"holdAccess\"; use inaccessible, armory, bar, feeder, fuelCoupling, garage, hold, "
					"pantry, pharmacy or wardrobe";
			return false;
		}
		description += (description.isEmpty() ? "" : ", ") + QString("hold access %1").arg(obj.value("holdAccess").toString());
	}
	if(obj.contains("personnelAccess"))
	{
		QStringList names;
		if(obj.value("personnelAccess").isArray())
			foreach(const QJsonValue& v, obj.value("personnelAccess").toArray())
				names << Plain(v.toString());
		else
			names << Plain(obj.value("personnelAccess").toString());
		quint8 bits = 0;
		bool everyone = false;
		foreach(const QString& name, names)
		{
			if(name == "command" || name == "officers")
				bits |= PERSONNEL_Command;
			else if(name == "crew")
				bits |= PERSONNEL_Crew;
			else if(name == "passengers")
				bits |= PERSONNEL_Passengers;
			else if(name == "troops")
				bits |= PERSONNEL_Troops;
			else if(name == "everyone")
				everyone = true;
			else
			{
				error = "has unknown \"personnelAccess\"; use everyone, or a list of officers, crew, troops and passengers";
				return false;
			}
		}
		if(names.isEmpty() || (everyone && bits))
		{
			error = "needs \"personnelAccess\" to be everyone, or a list of command, crew, passengers and troops";
			return false;
		}
		part.SetPersonnelAccess(everyone ? quint8(PERSONNEL_Everyone) : bits);
		description += (description.isEmpty() ? "" : ", ") + QString("personnel %1").arg(names.join("+"));
	}
	return true;
}

bool AuAiEdit::MapShape(const QJsonObject& mapping, AuScFaceList& faces, QString& error)
{
	MapSpec map;
	if(!ReadMapping(mapping, map, error))
		return false;
	if(map.m_Method.isEmpty() && !mapping.contains("adjust"))
	{
		error = "needs a \"method\" (byFace, byFacing, edges, horizontal, vertical, project, cylindrical or spherical) or an \"adjust\"";
		return false;
	}
	const int only = mapping.contains("onlyTexture") ? mapping.value("onlyTexture").toInt(-1) : -1;
	if(mapping.contains("onlyTexture") && (only < 0 || only > 14))
	{
		error = "needs \"onlyTexture\" to be a palette slot from 0 to 14";
		return false;
	}
	// "facing": "x", "y" or "z" keeps to the faces that look mostly along that ship axis.
	const QString facing = mapping.value("facing").toString();
	if(mapping.contains("facing") && facing != "x" && facing != "y" && facing != "z")
	{
		error = "needs \"facing\" to be \"x\", \"y\" or \"z\"";
		return false;
	}
	QSet<quint32> chosen;
	for(int i=0; i<faces.size(); i++)
	{
		if(only >= 0 && faces[i]->TextureIndex() != only)
			continue;
		if(!facing.isEmpty())
		{
			const AuPoint n = faces[i]->FaceNormal();
			const double x = std::fabs(n.x), y = std::fabs(n.y), z = std::fabs(n.z);
			const QString axis = x >= y && x >= z ? "x" : y >= z ? "y" : "z";
			if(axis != facing)
				continue;
		}
		chosen.insert(quint32(i));
	}
	if(chosen.isEmpty())
	{
		error = "has an \"onlyTexture\" or \"facing\" that none of the faces match";
		return false;
	}
	MapFaces(faces, chosen, map);
	return true;
}

bool AuAiEdit::UsesExisting(const QByteArray& json)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	return !root.value("changes").toArray().isEmpty() || root.contains("refs");
}

bool AuAiEdit::Read(const QByteArray& json, const AuScDesign& design, const AuId& viewerId, AuAiChangeSet& edit, QString& error)
{
	const QJsonObject root = QJsonDocument::fromJson(json).object();
	if(root.value("format").toString() != "openshores-ai-import" || root.value("version").toInt() != 1)
	{
		error = "This is not a version 1 AI import file.";
		return false;
	}
	const QJsonArray changes = root.value("changes").toArray();
	if(changes.size() > c_MaxChanges)
	{
		error = QString("The file may hold up to %1 changes.").arg(c_MaxChanges);
		return false;
	}
	const AuScParts& parts = design.Parts();
	QSet<quint16> moved, deleted, repainted, filled;
	QList<int> replacements;
	QList<int> afterwards;				// Retextures of parts the file also replaces: made on the new shape.
	QSet<quint16> reshaped;
	for(int i=0; i<changes.size(); i++)
		if(changes[i].toObject().value("op").toString() == "replace")
			reshaped.insert(quint16(changes[i].toObject().value("id").toDouble(0)));
	QList<quint16> openings;
	QSet<quint16> landings;				// Doors of removed lift stops.
	QSet<quint16> lifts;
	for(int i=0; i<changes.size(); i++)
	{
		const QJsonObject change = changes[i].toObject();
		const QString op = change.value("op").toString();
		const double number = change.value("id").toDouble(0);
		const quint16 id = number >= 1 && number <= 0xffff && number == std::floor(number) ? quint16(number) : 0;
		const AuScPart* part = id ? parts.value(id) : 0;
		QString why;
		if(op != "repaint" && op != "move" && op != "delete" && op != "removeOpening" && op != "replace"
				&& op != "removeStop" && op != "animateDoor" && op != "retexture" && op != "setVoid")
			why = "needs \"op\" to be repaint, move, delete, removeOpening, replace, removeStop, animateDoor, retexture or "
					"setVoid";
		else if(!part)
			why = "names a part \"id\" that is not in the design";
		else if(part->IsSealed() && !part->ArchId().IsNull() && part->ArchId() != viewerId)
			why = "names a part sealed by another architect";
		else if(part->IsLocked() || part->IsHidden())
			why = "names a locked or hidden part; unlock and show it first";
		else if(deleted.contains(id) || (op == "delete" && (moved.contains(id) || repainted.contains(id))))
			why = "changes a part that the file also deletes";
		else if(CheckExpected(change, *part, why))		// Always against the part as exported.
		{
			if(op == "removeStop")
			{
				const QString stop = change.value("stop").toString();
				if(!part->IsTurboLiftMesh())
					why = "can only remove a stop from a turbo lift";
				else if(moved.contains(id))
					why = "moves a lift it also removes a stop from";
				else
				{
					const bool had = edit.m_Changed.contains(id);
					AuScPart* copy = had ? edit.m_Changed.value(id) : part->Clone();
					if(!copy->DeleteStop(stop))
						why = QString("names a \"stop\" the lift does not have; it has %1").arg(part->StopNames().join(", "));
					if(had)
						;
					else if(why.isEmpty())
						edit.m_Changed.insert(id, copy);
					else
						delete copy;
				}
				if(why.isEmpty())
				{
					lifts.insert(id);
					edit.m_Summary << QString("Remove stop \"%1\" from %2").arg(stop, Label(id, *part));
					int doors = 0;
					for(AuScParts::const_iterator pi = parts.cbegin(); pi != parts.cend(); ++pi)
						if((*pi)->IsTurboLiftDoor() && (*pi)->StopName() == stop && AtStop(**pi, *part, stop))
						{
							if((*pi)->IsLocked() || (*pi)->IsHidden())
								why = "removes a stop whose door is locked or hidden";
							else if((*pi)->IsSealed() && !(*pi)->ArchId().IsNull() && (*pi)->ArchId() != viewerId)
								why = "removes a stop whose door is sealed by another architect";
							openings.append(pi.key());
							landings.insert(pi.key());
							doors++;
						}
					if(!doors)
						edit.m_Warnings << QString("No landing door was found for stop \"%1\"; check the walls there.").arg(stop);
				}
			}
			else if(op == "replace")
				replacements.append(i);		// Made after the other changes, when what is on the part is known.
			else if(op == "retexture" && reshaped.contains(id))
				afterwards.append(i);		// Face numbers and places mean the new shape, so it waits for it.
			else if(op == "removeOpening")
			{
				if(!part->IsDoor() && part->Type() != AuScPart::Part_Window)
					why = "can only remove the opening of a door, hull door or window";
				else if(part->IsDoor() && part->IsTurboLiftDoor())
					why = "names a turbolift door; use removeStop on its lift";
				else if(moved.contains(id) || repainted.contains(id))
					why = "changes a part that the file also deletes";
				else
					openings.append(id);
			}
			else if(op == "delete")
			{
				deleted.insert(id);
				edit.m_Deleted.append(id);
				edit.m_Summary << "Delete " + Label(id, *part);
			}
			else
			{
				const bool had = edit.m_Changed.contains(id);
				AuScPart* copy = had ? edit.m_Changed.value(id) : part->Clone();
				QString description;
				bool ok = false;
				if(op == "animateDoor")
				{
					const double steps = change.value("steps").toDouble(change.contains("steps") ? 0 : 4);
					if(steps < 1 || steps > 9 || steps != std::floor(steps))
						why = "needs \"steps\" from 1 to 9";
					else
						ok = AuAiAnimate::Swing(*copy, int(steps), description, why);
				}
				else if(op == "retexture")
					ok = Retexture(change, *copy, description, why);
				else if(op == "setVoid")
					ok = SetVoid(change, *copy, description, why);
				else
					ok = op == "move" ? Move(change, *copy, description, why) : Repaint(change, *copy, why);
				if(!had)
				{
					if(ok)
						edit.m_Changed.insert(id, copy);
					else
						delete copy;
				}
				if(ok && op == "move")
				{
					moved.insert(id);
					edit.m_Summary << "Move " + Label(id, *part) + ": " + description;
				}
				else if(ok && op == "animateDoor")
					edit.m_Summary << "Animate " + Label(id, *part) + ": " + description;
				else if(ok && op == "retexture")
				{
					repainted.insert(id);
					edit.m_Summary << "Retexture " + Label(id, *part) + ": " + description;
				}
				else if(ok && op == "setVoid")
				{
					repainted.insert(id);
					edit.m_Summary << "Set " + Label(id, *part) + ": " + description;
				}
				else if(ok)
				{
					repainted.insert(id);
					edit.m_Summary << "Repaint " + Label(id, *part);
				}
			}
		}
		if(!why.isEmpty())
		{
			error = QString("Change %1 %2.").arg(i).arg(why);
			return false;
		}
	}
	// The openings to remove go, with everything linked to them, and the walls around are closed up.
	QSet<quint16> going = deleted;
	foreach(quint16 id, openings)
		going.insert(id);
	for(bool grew = true; grew && !openings.isEmpty();)
	{
		grew = false;
		for(AuScParts::const_iterator pi = parts.cbegin(); pi != parts.cend(); ++pi)
		{
			const quint16 other = (*pi)->AssociatedPartId();
			if(!other || going.contains(pi.key()) || !openings.contains(other))
				continue;
			if((*pi)->IsLocked() || (*pi)->IsHidden() || edit.m_Changed.contains(pi.key()))
			{
				error = QString("%1 goes with a removed opening, but is locked, hidden or also changed.")
						.arg(Label(pi.key(), **pi));
				return false;
			}
			going.insert(pi.key());
			openings.append(pi.key());
			grew = true;
		}
	}
	foreach(quint16 id, openings)
	{
		const AuScPart* part = parts.value(id);
		if(!deleted.contains(id))
		{
			deleted.insert(id);
			edit.m_Deleted.append(id);
		}
		if(!part->IsDoor() && part->Type() != AuScPart::Part_Window)
		{
			edit.m_Summary << "Delete " + Label(id, *part);
			continue;
		}
		QList<quint16> walls;
		QString why;
		if(!AuAiOpening::Fill(id, parts, going, edit.m_Changed, walls, why, landings.contains(id) ? 1 : 2))
		{
			error = QString("%1 %2.").arg(Label(id, *part), why);
			return false;
		}
		QStringList names;
		foreach(quint16 wall, walls)
		{
			const AuScPart* w = parts.value(wall);
			if(w->IsSealed() && !w->ArchId().IsNull() && w->ArchId() != viewerId)
			{
				error = QString("%1 is sealed by another architect.").arg(Label(wall, *w));
				return false;
			}
			filled.insert(wall);
			names << Label(wall, *w);
		}
		edit.m_Summary << (names.isEmpty() ? "Remove " + Label(id, *part)
				: QString("Remove %1 and fill the opening in %2").arg(Label(id, *part), names.join(", ")));
	}
	foreach(int i, replacements)
	{
		const QJsonObject change = changes[i].toObject();
		const quint16 id = quint16(change.value("id").toDouble(0));
		QString why;
		if(!Replace(change, id, parts, deleted, moved + repainted, edit, why))
		{
			error = QString("Change %1 %2.").arg(i).arg(why);
			return false;
		}
		filled.remove(id);
		edit.m_Summary << "Replace the shape of " + Label(id, *parts.value(id));
		edit.m_Warnings << "Check lights, furniture, voids and walk paths around the reshaped " + Label(id, *parts.value(id)) + ".";
	}
	foreach(int i, afterwards)
	{
		const QJsonObject change = changes[i].toObject();
		const quint16 id = quint16(change.value("id").toDouble(0));
		QString description, why;
		if(!edit.m_Changed.contains(id) || !Retexture(change, *edit.m_Changed.value(id), description, why))
		{
			error = QString("Change %1 %2.").arg(i).arg(why.isEmpty() ? QString("needs its part replaced first") : why);
			return false;
		}
		edit.m_Summary << "Retexture the new shape of " + Label(id, *parts.value(id)) + ": " + description;
	}
	// A part left linked to a deleted one would point at nothing, or later at an unrelated new part.
	for(AuScParts::const_iterator pi = parts.cbegin(); pi != parts.cend(); ++pi)
	{
		const quint16 other = (*pi)->AssociatedPartId();
		if(other && deleted.contains(other) && !deleted.contains(pi.key()))
		{
			error = QString("%1 is linked to %2. Delete it as well.").arg(Label(pi.key(), **pi),
					Label(other, *parts.value(other)));
			return false;
		}
	}
	// A lift needs two stops to be any use, counting those the file adds.
	foreach(quint16 id, lifts)
	{
		int stops = edit.m_Changed.value(id)->StopNames().size();
		foreach(const QJsonValue& v, root.value("parts").toArray())
		{
			const QJsonObject added = v.toObject();
			if(added.value("type").toString() == "liftStop" && quint16(root.value("refs").toObject()
					.value(added.value("lift").toString()).toObject().value("id").toInt()) == id)
				stops++;
		}
		if(stops < 2)
		{
			error = QString("%1 would be left with fewer than two stops. Add another, or delete the whole lift.")
					.arg(Label(id, *parts.value(id)));
			return false;
		}
		edit.m_Warnings << "Check walk paths on the decks " + Label(id, *parts.value(id)) + " serves.";
	}
	// "refs": {"name": {"id": n, "expect": {...}}}
	const QJsonObject refs = root.value("refs").toObject();
	for(QJsonObject::const_iterator ri = refs.constBegin(); ri != refs.constEnd(); ++ri)
	{
		const QJsonObject ref = ri.value().toObject();
		const double number = ref.value("id").toDouble(0);
		const quint16 id = number >= 1 && number <= 0xffff && number == std::floor(number) ? quint16(number) : 0;
		const AuScPart* part = id ? parts.value(id) : 0;
		QString why;
		if(!part)
			why = "names a part \"id\" that is not in the design";
		else if(part->IsSealed() && !part->ArchId().IsNull() && part->ArchId() != viewerId)
			why = "names a part sealed by another architect";
		else if(part->IsLocked() || part->IsHidden())
			why = "names a locked or hidden part; unlock and show it first";
		else if(deleted.contains(id))
			why = "names a part that the file deletes";
		else
			CheckExpected(ref, *part, why);
		if(!why.isEmpty())
		{
			error = QString("Ref \"%1\" %2.").arg(ri.key(), why);
			return false;
		}
		edit.m_Refs.insert(ri.key(), id);
	}
	// Openings that were filled in need no warning; the paths that led to them do.
	QSet<quint16> gone = deleted;
	foreach(quint16 id, openings)
		gone.remove(id);
	Warn(design, moved, gone, edit.m_Warnings);
	if(!openings.isEmpty())
		edit.m_Warnings << "Walk paths that led through a removed door are left where they are; check them. Seams may show "
				"where holes were filled.";
	return true;
}

void AuAiEdit::Apply(const AuAiChangeSet& edit, AuScDesign& design)
{
	AuScParts swap(edit.m_Changed);
	design.UndoRedoSwap(swap);
	AuScParts gone;
	foreach(quint16 id, edit.m_Deleted)
		design.PartDelete(id, gone);
}

void AuAiEdit::AddCuts(const AuScParts& altered, const AuScDesign& design, AuAiChangeSet& edit)
{
	QList<quint16> ids = altered.keys();
	std::sort(ids.begin(), ids.end());
	foreach(quint16 id, ids)
	{
		const AuScPart& part = *design.Parts().value(id);
		edit.m_Summary << (part.IsTurboLiftMesh() ? "Add a stop to " : "Cut an opening in ") + Label(id, part);
		const bool had = edit.m_Changed.contains(id);
		if(had)
			delete edit.m_Changed.take(id);		// The cut version already includes any other change.
		edit.m_Changed.insert(id, altered.value(id)->Clone());
	}
}
