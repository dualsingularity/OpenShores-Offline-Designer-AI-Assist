// AI assistance: a turbo lift car that turns as well as moves at a stop, for "turn" in a stop.
#ifndef AUAILIFT_H
#define AUAILIFT_H

#include "auscface.h"
#include "auscparts.h"
#include <cmath>

namespace AuAiLift
{
	// The middle, in plan, of the car where it was drawn. A turn is about the vertical line through it.
	inline bool CarCentre(const AuScLift& lift, AuPoint& centre)
	{
		AuScPart* drawn = lift.Clone();
		static_cast<AuScLift*>(drawn)->SetStop(QString());
		static_cast<AuScLift*>(drawn)->SetState(AuScLift::Car);
		AuScFaceList faces;
		drawn->Faces(faces);
		const bool usable = !faces.isEmpty();
		if(usable)
		{
			AuPoint lo, hi;
			faces.Extents(lo, hi);
			centre = AuPoint((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, 0);
		}
		delete drawn;
		return usable;
	}

	// The stop matrix: the car turned counterclockwise (seen from above) by 'turn' degrees about 'centre', then moved by
	// 'offset'.
	inline AuMatrix4x4 StopMatrix(const AuPoint& offset, double turn, const AuPoint& centre)
	{
		AuMatrix4x4 m;
		m.Translate(offset);
		m.Translate(centre);
		m.RotateZ(turn * 3.14159265358979323846 / 180);
		m.Translate(AuPoint(-centre.x, -centre.y, -centre.z));
		return m;
	}

	// The turn, in degrees, and the offset, of a stop matrix made by StopMatrix().
	inline void Split(const AuMatrix4x4& m, const AuPoint& centre, double& turn, AuPoint& offset)
	{
		const AuPoint x = m.ProjectVector(AuPoint(1, 0, 0));
		turn = std::atan2(x.y, x.x) * 180 / 3.14159265358979323846;
		if(std::fabs(turn) < 0.05)
			turn = 0;
		offset = m.Project(centre) - centre;
	}
}

#endif
