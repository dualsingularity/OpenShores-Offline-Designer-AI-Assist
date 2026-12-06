// AI assistance: the in-between steps of a door, for the "animateDoor" change.
// Only the standard door states are added, so the design stays usable where this fork is not.
#include "auaianimate.h"
//
#include "auaiswing.h"
#include "auscface.h"

namespace
{
	AuScFaceList StateFaces(AuScStatePart& part, quint8 state)
	{
		AuScFaceList faces;
		if(part.HasState(state))
		{
			part.AuScStatePart::SetState(state);
			part.Faces(faces);
		}
		return faces;
	}

	AuAiSwing::Shape Shape(const AuScFaceList& faces)
	{
		AuAiSwing::Shape shape;
		for(AuScFaceList::const_iterator fi = faces.cbegin(); fi != faces.cend(); ++fi)
		{
			AuAiSwing::Corners corners;
			for(int v=0; v<(*fi)->VertexCount(); v++)
			{
				const AuPoint p = (*fi)->Vertex(v);
				const AuAiSwing::Corner c = {{p.x, p.y, p.z}};
				corners.push_back(c);
			}
			shape.push_back(corners);
		}
		return shape;
	}

	AuMatrix4x4 Turn(const AuAiSwing::Swing& swing, double part)
	{
		const double* p = swing.m_Pivot;
		AuMatrix4x4 t;
		t.Translate(p[0], p[1], p[2]);
		if(swing.m_Axis == 0)
			t.RotateX(swing.m_Angle * part);
		else if(swing.m_Axis == 1)
			t.RotateY(swing.m_Angle * part);
		else
			t.RotateZ(swing.m_Angle * part);
		t.Translate(-p[0], -p[1], -p[2]);
		return t;
	}
}

bool AuAiAnimate::Swing(AuScPart& part, int steps, QString& description, QString& error)
{
	if(!part.IsDoor())
	{
		error = "can only animate a door or hull door";
		return false;
	}
	AuScStatePart& door = static_cast<AuScStatePart&>(part);
	const quint8 current = door.State();
	const AuScFaceList closed = StateFaces(door, AuScDoor::Closed);
	const AuScFaceList open = StateFaces(door, AuScDoor::Open);
	if(closed.isEmpty() || open.isEmpty())
	{
		error = "needs a door with shapes in both its closed and its open state; an open state with no surfaces cannot be "
				"animated by this change";
		return false;
	}
	for(quint8 state = AuScDoor::Open10; state <= AuScDoor::Open90; state++)
	{
		if(!door.HasState(state))
			continue;
		if(!StateFaces(door, state).isEmpty())
		{
			error = "names a door that already has in-between steps; delete those states in the designer first";
			return false;
		}
		door.DeleteState(state);
	}
	AuAiSwing::Swing swing;
	if(!AuAiSwing::Find(Shape(closed), Shape(open), swing))
	{
		error = swing.m_Match >= AuAiSwing::c_Match
				? QString("names a door that slides, or does not move; only a swinging door can be animated by this change")
				: QString("names a door whose open shape is not its closed shape swung about one hinge (the nearest swing "
						"matches %1% of the corners)").arg(int(swing.m_Match * 100));
		return false;
	}
	for(int i=1; i<=steps; i++)
	{
		const int tenth = qRound(10.0 * i / (steps + 1));
		if(tenth < AuScDoor::Open10 || tenth > AuScDoor::Open90 || !door.AddState(quint8(tenth)))
			continue;
		AuScFaceList between(closed);
		between.Transform(Turn(swing, tenth / 10.0));
		door.AuScStatePart::SetState(quint8(tenth));
		door.AddFaces(between);
	}
	door.AuScStatePart::SetState(current);

	const char axes[] = "xyz";
	const int a = (swing.m_Axis + 1) % 3, b = (swing.m_Axis + 2) % 3;
	description = QString("%1 in-between steps, swinging %2 degrees about a hinge along %3 at %4 %5, %6 %7")
			.arg(steps).arg(swing.m_Angle * 180 / 3.14159265358979323846, 0, 'f', 1).arg(QChar(axes[swing.m_Axis]))
			.arg(QChar(axes[a])).arg(swing.m_Pivot[a], 0, 'f', 2).arg(QChar(axes[b])).arg(swing.m_Pivot[b], 0, 'f', 2);
	return true;
}
